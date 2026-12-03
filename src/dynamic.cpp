// atelier/dynamic.cpp — what moves: the orrery, the cipher dial, the flag, the Curator, and
// every flame, glow, ember and blossom. Rebuilt into a scratch mesh every frame, in four ranges:
//   [0, cast)          opaque, casts shadows
//   [cast, blend)      opaque, no shadows (alpha-tested cards, the stamps on read spines)
//   [blend, smoke)     alpha-blended, no depth write (flames, glows, embers)
//   [smoke, end)       smoke, drawn last
#include "builders.h"
#include "siphon.h"

static MeshBuilder T_arm, T_orb, T_dialPtr, T_dialRing, T_ringA, T_ringB;
struct Snowfall { float x, y, z, speed, phase, size; };
static std::vector<Snowfall> snowfield;

static void seedSnow(){
    snowfield.clear();
    // The drift envelope never crosses a facade. Over the shelters flakes end above the roof.
    for (int iz = 0; iz < 25; ++iz) for (int ix = 0; ix < 28; ++ix) for (int layer = 0; layer < 2; ++layer){
        const uint32_t s = 35879u+((iz*28+ix)*2+layer)*7u;
        const float x = -17.f+1.23f*(ix+.86f*rnd01(s)), z = -10.2f+1.20f*(iz+.86f*rnd01(s+1));
        if (inHouse(x,z,1.2f)) continue;
        float y = groundY(x,z);
        if ((z > 13.2f && z < 17.8f && (std::fabs(x+7.f) < 2.15f || std::fabs(x-6.8f) < 2.1f)) ||
            (std::fabs(x-5.4f) < 1.78f && std::fabs(z-11.3f) < 1.54f)) y += 2.38f;
        snowfield.push_back({x,y,z,.11f+.075f*rnd01(s+2),rnd01(s+3),.012f+.024f*rnd01(s+4)});
    }
}

void curator_reserve();
void draw_curator(MeshBuilder& dst,float t,const DynState& st);

void dyn_reserve(){
    seedSnow();
    T_arm.cyl({0,0,0}, 0.011f, 1.f, 8, M_BRASS);
    T_orb.sphere({0,0,0}, 0.06f, 12, 16, M_BRASS);
    T_dialPtr.box({-0.027f, 0.004f, -0.009f}, {0.130f, 0.009f, 0.009f}, M_IRON);
    T_dialPtr.box({0.130f, 0.004f, -0.004f}, {0.188f, 0.009f, 0.004f}, M_IRON);
    T_dialRing.torus({0, 0.003f, 0}, 0.206f, 0.005f, 48, 6, M_IRON);
    T.clear();
    T.box({0.196f, 0.003f, -0.002f}, {0.211f, 0.009f, 0.002f}, M_BRASS);
    for (int i = 0; i < 12; ++i) T_dialRing.add(T, M4::rotY(i*PI/6.f));
    T_ringA.torus({0,0,0}, 0.56f, 0.022f, 56, 8, M_BRASS);
    T_ringB.torus({0,0,0}, 0.60f, 0.016f, 56, 8, M_BRASS);
    curator_reserve();
}

static float snowFade(float life, float d2){
    return tsmooth(0.f,.13f,life)*tsmooth(1.f,.90f,life)*tsmooth(256.f,144.f,d2);
}

// the camp's wind: it blows along the flag, out toward the cliff, in gusts that rise and fall and turn a little
static V3 flagWind(float t){
    float gust = 0.55f + 0.45f*std::sin(t*0.9f)*std::sin(t*0.37f + 1.3f) + 0.25f*std::sin(t*2.3f + 0.4f)*std::sin(t*0.61f);
    float turn = 0.35f*std::sin(t*0.23f + 2.f) + 0.15f*std::sin(t*1.7f);
    float speed = 4.5f + 3.5f*gust;
    return V3{speed*std::cos(turn), 0.4f*std::sin(t*1.9f)*gust, -speed*std::sin(turn) - 1.3f};
}
static void flame(MeshBuilder& dst, V3 p, float s, float ph, float t, float yaw){
    float fl = 0.8f + 0.45f*std::sin(t*11.f + ph) + 0.2f*std::sin(t*27.f + ph*2.f);
    dst.sprite(p, 0.075f*s, 0.24f*s*fl, yaw, M_FLAME);
    dst.sprite(p + V3{0, 0.03f, 0}, 0.045f*s, 0.16f*s*fl, yaw, M_FLAME);
}

void build_dynamic(MeshBuilder& dst, float t, float camYaw, const DynState& st, DynRanges& ranges){
    dst.clear();
    float yaw = camYaw;
    // ---- the orrery: a warm and a cool orb ride the rings on brass arms; it slows when looked at
    {
        const V3 OC = g_orreryC;
        V3 toO = g_orreryC - st.eye; float look = dot(st.look, norm(toO));
        float sp = 1.f - 0.85f*smoothf(0.93f, 0.985f, look)*(dot(toO, toO) < 36.f ? 1.f : 0.f);   // it slows when looked at
        static float orbit = 0.f, lastOrbitT = t;
        orbit += std::fmax(0.f, t - lastOrbitT)*sp;
        lastOrbitT = t;
        auto rider = [&](V3 p){
            V3 d = p - OC;
            float L = len(d), phi = std::atan2(d.x, d.z), inclination = std::acos(d.y/L);
            M4 aim = M4::mul(M4::rotY(phi), M4::rotX(inclination));
            dst.add(T_arm, M4::mul(M4::translate(OC), M4::mul(aim, M4::scale({1.f, L, 1.f}))));
            dst.add(T_orb, M4::translate(p));
        };
        float a1 = orbit*0.85f, ca = std::cos(a1), sa = std::sin(a1), tilt = 0.41f;
        rider(OC + V3{(0.56f*ca)*std::cos(tilt), (0.56f*ca)*std::sin(tilt), 0.56f*sa});
        float a2 = -orbit*0.55f + 2.1f;
        rider(OC + V3{0.60f*std::cos(a2), 0, 0.60f*std::sin(a2)});
        dst.add(T_ringA, M4::mul(M4::translate(OC), M4::rotZ(1.5707963f)));
        dst.add(T_ringA, M4::mul(M4::translate(OC), M4::mul(M4::rotY(1.5707963f), M4::rotZ(1.5707963f))));
        dst.add(T_ringA, M4::mul(M4::translate(OC), M4::rotZ(tilt)));
        dst.add(T_ringB, M4::translate(OC));
        dst.add(T_orb, M4::mul(M4::translate(OC), M4::scale(V3{1.6f, 1.6f, 1.6f})));
    }
    // ---- the cipher dial's pointers
    {
        const M4 dial = M4::translate(kCipherDial);
        dst.add(T_dialPtr, M4::mul(dial, M4::rotY(t*0.3f)));
        dst.add(T_dialRing, M4::mul(dial, M4::rotY(-t*0.17f)));
    }
    // ---- the flag: a cloth hung from the pole's top, in a wind that gusts and turns
    {
        static Cloth cloth; static float lastT = -1.f;
        if (cloth.nx == 0){
            V3 fp{-4.3f, campH(-4.3f, 14.2f), 14.2f};
            cloth.init(28, 16, fp + V3{0.02f, 2.78f, 0.f}, V3{1.2f, 0.f, 0.f}, V3{0.f, 0.72f, 0.f});
            for (int k = 0; k < 180; k++) cloth.step(1.f/60.f, flagWind(k*(1.f/60.f)));   // already flying when the visitor arrives
        }
        float dt = lastT < 0.f || t < lastT ? 1.f/60.f : t - lastT; lastT = t;
        cloth.step(dt, flagWind(t));
        cloth.emit(dst, M_FLAG);
    }
    draw_curator(dst,t,st);
    // ---- the stamps on spines the visitor has read
    for (size_t i = 0; i < g_spines.size() && i < theWorld().readEntries.size(); i++){
        if (!theWorld().readEntries[i]) continue;
        const Spine& s = g_spines[i];
        T.clear(); T.box({-s.w*0.5f - 0.003f, 0.f, -0.11f}, {s.w*0.5f + 0.003f, 0.016f, 0.11f}, M_TINT_6);
        dst.add(T, M4::mul(M4::translate(s.c - UP*(s.h*0.5f) + UP*(s.h*0.32f)), M4::rotY(std::atan2(s.dir.x, s.dir.z) - 1.5707963f)));
    }
    drawSiphon(dst,t,st);
    ranges.cast = (int)dst.v.size();
    // ---- the night blossoms (alpha-tested cards) and the leaves that drift
    for (size_t k = 0; k < g_blossoms.size(); k++){
        V3 p = g_blossoms[k];
        p += V3{0.03f*std::sin(t*0.9f + (float)k), 0.02f*std::sin(t*1.3f + (float)k*0.7f), 0.03f*std::cos(t*0.8f + (float)k*1.3f)};
        dst.sprite(p, 0.26f, 0.26f, yaw, M_BLOSSOM);
    }
    for (int i = 0; i < 10; i++){
        float s = float(i)*2.39f;
        float x = -10.f + std::fmod(s*0.77f + std::sin(t*0.21f + s)*0.6f + 10.f, 20.f);
        float z = 7.f + std::fmod(s*1.31f + std::cos(t*0.17f + s)*0.6f + 7.f, 11.f);
        float y = CAMPS + 0.4f + std::fmod(s*0.53f + t*0.12f, 2.2f);
        float sz = 0.07f;
        T.clear(); T.quad({-sz,0,0},{sz,0,0},{sz,sz*1.4f,0},{-sz,sz*1.4f,0}, {0,0,1}, 0,0,1,1, M_LEAF);
        dst.add(T, M4::mul(M4::translate(V3{x, y, z}), M4::mul(M4::rotY(t*0.7f + s), M4::rotZ(0.4f*std::sin(t + s)))));
    }
    ranges.cards = (int)dst.v.size();
    // ---- flames and their halos
    drawSiphonEffects(dst,t,yaw,st);
    auto halo = [&](V3 p, float s, int mat){ dst.sprite(p - V3{0, s*0.5f, 0}, s, s, yaw, mat); };
    {   // the hearth
        V3 h = g_hearthPos;
        for (int k = 0; k < 11; k++){ float a = k*1.3f + 0.4f; flame(dst, h + V3{0.02f, -0.22f + 0.03f*(k%2), -0.52f + 0.104f*k}, 2.8f + 0.9f*(k%3), 0.7f*(float)k, t, yaw); }
        halo(h + V3{0.25f, 0.0f, 0.f}, 1.2f, M_GLOW_WARM);
    }
    {   // the campfire
        for (int k = 0; k < 13; k++){ float a = k*0.897f + 0.3f, rr = 0.10f + 0.32f*rnd01((uint32_t)k*9u + 1u); flame(dst, FIRE + V3{std::cos(a)*rr, 0.12f, std::sin(a)*rr}, 3.4f + 1.8f*vnoise((float)k, 2.f), 1.1f*(float)k, t, yaw); }
        halo(FIRE + V3{0, 0.45f, 0}, 2.0f, M_GLOW_WARM);
    }
    for (size_t k = 0; k < g_sconces.size(); k++){ flame(dst, g_sconces[k], 0.9f, (float)k*1.7f, t, yaw); halo(g_sconces[k] + V3{0, 0.08f, 0}, 0.22f, M_GLOW_WARM); }
    for (const Candle& c : g_house.candles) if (c.lit){ flame(dst, c.pos + V3{0, 0.16f, 0}, 0.5f, 2.5f + (float)c.light, t, yaw); halo(c.pos + V3{0, 0.22f, 0}, 0.16f, M_GLOW_WARM); }
    for (V3 g : g_lanternGlows) halo(g, 0.24f, M_GLOW_WARM);
    // embers off both fires, fireflies over the camp, the orrery's motes
    for (int i = 0; i < 26; i++){
        float s = float(i)*3.7f, life = std::fmod(t*(0.35f + 0.25f*std::fmod(s, 1.f)) + s, 1.f);
        float y = 0.30f + life*2.4f;
        float x = FIRE.x + std::sin(s*9.1f + t*1.7f)*0.5f*(0.3f + life), z = FIRE.z + std::cos(s*5.3f + t*1.3f)*0.3f*(0.3f + life);
        float sz = 0.018f*(1.f - life*0.6f);
        dst.sprite(V3{x, FIRE.y + y, z}, sz, sz, yaw, M_EMBER);
    }
    for (int i = 0; i < 10; i++){
        float s = float(i)*3.1f, life = std::fmod(t*(0.4f + 0.2f*std::fmod(s, 1.f)) + s, 1.f);
        float sz = 0.014f*(1.f - life*0.6f);
        dst.sprite(g_hearthPos + V3{0.05f + life*0.25f, -0.1f + life*1.1f, 0.3f*std::sin(s + t)}, sz, sz, yaw, M_EMBER);
    }
    for (int i = 0; i < 30; i++){
        float s = float(i)*2.39f;
        float x = -12.f + std::fmod(s*0.77f + std::sin(t*0.21f + s)*0.8f + 12.f, 24.f);
        float z = 7.f + std::fmod(s*1.31f + std::cos(t*0.17f + s)*0.8f + 7.f, 12.f);
        float y = CAMPS + 0.25f + std::fmod(s*0.53f, 1.4f) + 0.10f*std::sin(t*0.9f + s);
        float sz = 0.016f + 0.010f*(0.5f + 0.5f*std::sin(t*1.7f + s));
        dst.sprite(V3{x, y, z}, sz, sz, yaw, M_GLOW_COOL);
    }
    for (int k = 0; k < 3; k++){
        float a = t*1.6f + k*2.094f;
        dst.sprite(g_orreryC + V3{std::cos(a)*0.34f, std::sin(t*2.1f + k)*0.12f, std::sin(a)*0.34f}, 0.026f, 0.026f, yaw, M_CHROMA);
    }
    halo(V3{g_orreryC.x, g_orreryC.y, g_orreryC.z}, 0.34f, M_GLOW_COOL);
    // One snowfall for every outdoor viewpoint, including what the windows look onto.
    for (const Snowfall& f : snowfield){
        const float dx = f.x-st.eye.x, dz = f.z-st.eye.z;
        const float d2 = dx*dx+dz*dz;
        if (d2 >= 256.f) continue;
        const float cycle = t*f.speed+f.phase, life = cycle-std::floor(cycle);
        const float size = f.size*snowFade(life,d2);
        if (size < .005f) continue;
        const float phase = t*.77f+f.phase*23.f;
        dst.sprite({f.x+.47f*life+.14f*std::sin(phase), f.y+.13f+(1.f-life)*5.5f,
                    f.z-.20f*life+.09f*std::cos(phase)},size,size,yaw,M_SNOW);
    }
    ranges.blend = (int)dst.v.size();
    // ---- the smoke: cards rising off the campfire, drifting east
    for (int i = 0; i < 10; i++){
        float s = float(i)*1.37f, life = std::fmod(t*(0.11f + 0.05f*std::fmod(s, 1.f)) + s, 1.f), sz = 0.25f + life*0.8f;
        dst.sprite(V3{FIRE.x + life*0.9f + std::sin(t*0.6f + s*4.f)*0.18f*life, FIRE.y + 1.0f + life*3.4f, FIRE.z + std::cos(t*0.5f + s*3.f)*0.14f*life}, sz, sz*0.85f, yaw, M_SMOKE);
    }
}
