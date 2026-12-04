#include "siphon.h"
#include "builders.h"
#include <array>
#include <limits>

namespace {
constexpr float Scale = 1.30f;
constexpr float Yaw = 12.f;
constexpr float BodyHeight = .663f;  // the bounds asserted by tools/make_siphon.py
const V3 BodyCenter{0,0,.002f};
const V3 Axle{0,.363f,.027f}, Hinge{.150f,.161f,-.003f};
const V3 Valve{.204f,.310f,.150f}, Spout{.204f,.196f,.222f}, Wick{.203f,.171f,-.003f};
const V3 Chamber{-.211f,0,.013f};
constexpr float SnufferOpen = 2.28f;
constexpr float Tipped = .22f;
constexpr float PourStart = .43f, PourEnd = 3.02f;
constexpr float SnufferFalls = .77f, Snuffed = 1.34f, TipEnds = 1.78f;

enum class Stage { Idle, Heating, Filling, Tipping, Infusing, Drawing, Ready, Pouring, Served };
enum PartId { Balance, Snuffer, Tap, PartCount };
struct Part {
    MeshBuilder local, posed;
    float angle = std::numeric_limits<float>::quiet_NaN();
    float parentAngle = 0.f;
};
struct Brewer {
    Stage stage = Stage::Idle;
    float time = 0.f;
    M4 world;
    V3 origin, cup;
    Part parts[PartCount];
    int burnerLight = -1;
    bool placed = false;
} brew;
struct { int water, amber, coffee, grounds, bubbles, porcelain, rim; } finish;

// All radii are inside the handblown chamber. Volume follows the tapered walls,
// so a given transfer rate moves the meniscus faster through the narrow foot.
struct Ring { float y, r; };
constexpr Ring Bowl[] = {{.144f,.041f},{.165f,.066f},{.193f,.081f},
                         {.223f,.087f},{.253f,.086f},{.285f,.078f}};
constexpr float frustumVolume(Ring a, Ring b){ return (b.y-a.y)*(a.r*a.r+a.r*b.r+b.r*b.r)/3.f; }
constexpr auto bowlVolumes(){
    std::array<float,NP(Bowl)> volumes{};
    for (int i=1; i<NP(Bowl); ++i) volumes[i] = volumes[i-1]+frustumVolume(Bowl[i-1],Bowl[i]);
    return volumes;
}
constexpr auto Volume = bowlVolumes();
Ring liquidLevel(float amount){
    const float target = amount*Volume.back();
    for (int i=1; i<NP(Bowl); ++i){
        if (target > Volume[i]) continue;
        const Ring a = Bowl[i-1], b = Bowl[i];
        const auto sample = [&](float x){ return Ring{mixf(a.y,b.y,x),mixf(a.r,b.r,x)}; };
        float lo = 0, hi = 1;
        for (int j=0; j<10; ++j){
            const float m = (lo+hi)*.5f;
            if (Volume[i-1]+frustumVolume(a,sample(m)) < target) lo = m; else hi = m;
        }
        return sample((lo+hi)*.5f);
    }
    return Bowl[NP(Bowl)-1];
}

struct StageInfo { float duration; const char* brewer; const char* tap; const char* toast; };
constexpr StageInfo Stages[] = {
    {0, "<b>E</b> &nbsp;·&nbsp; Light the Belgian balance siphon", "Serving tap · Light the brewer first", nullptr},
    {3.05f, "Belgian siphon · Heating the water", "Serving tap · Water is heating", "The spirit burner is lit."},
    {5.25f, "Belgian siphon · Hot water rises into the glass", "Serving tap · Water is rising", nullptr},
    {TipEnds, "Belgian siphon · The counterweight trips the snuffer", "Serving tap · Burner snuffed by the balance", "The balance tips and caps the burner."},
    {3.2f, "Belgian siphon · Coffee is steeping", "Serving tap · Still steeping", nullptr},
    {5.15f, "Belgian siphon · Vacuum draws coffee back", "Serving tap · Coffee is returning to the boiler", nullptr},
    {0, "Belgian siphon · Ready — look at the brass tap", "<b>E</b> &nbsp;·&nbsp; Open the tap and pour a cup", "Coffee is ready. Aim at the brass tap and press E to pour."},
    {3.45f, "Belgian siphon · Serving a cup", "Serving tap · Pouring", nullptr},
    {0, "<b>E</b> &nbsp;·&nbsp; Reset and brew again", "Coffee served · Look at the brewer to start again", "A fresh cup of coffee."},
};
static_assert(NP(Stages) == static_cast<int>(Stage::Served)+1);
const StageInfo& stageInfo(){ return Stages[static_cast<int>(brew.stage)]; }
bool canBrew(){ return brew.stage == Stage::Idle || brew.stage == Stage::Served; }
bool canPour(){ return brew.stage == Stage::Ready; }
void stageTo(Stage next, Host& host){
    brew.stage = next;
    brew.time = 0;
    const StageInfo& info = stageInfo();
    for (Interact& it : theWorld().inters){
        if (it.type != AC_CUSTOM) continue;
        if (it.arg == HA_SIPHON){ it.label = info.brewer; it.enabled = canBrew(); }
        if (it.arg == HA_SIPHON_TAP){ it.label = info.tap; it.enabled = canPour(); }
    }
    host.refreshPrompt();
    if (info.toast) host.toast(info.toast);
}
float burner(){
    switch (brew.stage){
        case Stage::Heating: return smoothf(.38f,.64f,brew.time);
        case Stage::Filling: return 1.f;
        case Stage::Tipping: return 1.f-smoothf(1.13f,Snuffed,brew.time);
        default: return 0.f;
    }
}
struct BrewingPose { float tilt, lid, valve, bowl, infusion, cup; };
BrewingPose pose(){
    const float t = brew.time;
    BrewingPose p{};
    switch (brew.stage){
        case Stage::Heating:
            p.lid = SnufferOpen*smoothf(0,.55f,t);
            break;
        case Stage::Filling: {
            const float rise = clampf(t/stageInfo().duration,0.f,1.f);
            p.bowl = .94f*rise;
            p.infusion = .81f*smoothf(.05f,1.f,rise);
            p.lid = SnufferOpen;
            break;
        }
        case Stage::Tipping:
            p.bowl = .94f+.06f*smoothf(0,SnufferFalls,t);
            p.infusion = mixf(.81f,1.f,smoothf(0,TipEnds,t));
            p.tilt = Tipped*smoothf(.12f,.91f,t);
            p.lid = SnufferOpen*(1.f-smoothf(SnufferFalls,Snuffed,t));
            break;
        case Stage::Infusing:
            p.tilt = Tipped;
            p.bowl = p.infusion = 1.f;
            break;
        case Stage::Drawing: {
            const float drained = smoothf(0,stageInfo().duration,t);
            p.bowl = 1.f-drained;
            p.infusion = 1.f;
            p.tilt = Tipped*(1.f-smoothf(.33f,.86f,drained));
            break;
        }
        case Stage::Pouring:
            p.valve = 1.34f*smoothf(0,.33f,t)*(1.f-smoothf(2.88f,3.24f,t));
            p.cup = smoothf(PourStart,PourEnd,t);
            break;
        case Stage::Served:
            p.cup = 1.f;
            break;
        default: break;
    }
    return p;
}

M4 around(V3 pivot, const M4& rot){ return M4::mul(M4::translate(pivot),M4::mul(rot,M4::translate(-pivot))); }
void drawPart(MeshBuilder& dst, PartId id, float angle, V3 pivot, const M4& pose, float parentAngle = 0.f){
    Part& part = brew.parts[id];
    if (angle != part.angle || parentAngle != part.parentAngle){
        const M4 rot = id == Tap ? M4::rotY(angle) : M4::rotZ(angle);
        part.posed.clear();
        part.posed.add(part.local,M4::mul(pose,around(pivot,rot)));
        part.angle = angle;
        part.parentAngle = parentAngle;
    }
    dst.v.insert(dst.v.end(),part.posed.v.begin(),part.posed.v.end());
}
void target(V3 lo, V3 hi, HouseAct action, const char* label){
    Room room;
    const V3 a = brew.world.point({lo.x,lo.y,lo.z}), b = brew.world.point({lo.x,lo.y,hi.z});
    const V3 c = brew.world.point({hi.x,hi.y,lo.z}), d = brew.world.point({hi.x,hi.y,hi.z});
    room.inter(std::min({a.x,b.x,c.x,d.x}),a.y,std::min({a.z,b.z,c.z,d.z}),
               std::max({a.x,b.x,c.x,d.x}),c.y,std::max({a.z,b.z,c.z,d.z}),AC_CUSTOM,action,label);
    theWorld().inters.back().enabled = action == HA_SIPHON ? canBrew() : canPour();
}
bool inView(const DynState& st, float range2){
    if (!brew.placed) return false;
    const V3 d = brew.origin+UP*.30f-st.eye;
    const float distance2 = dot(d,d), forward = dot(d,st.look);
    return distance2 < 9.f || (distance2 < range2 && forward > 0.f && forward*forward > .23f*distance2);
}
void bowlLayer(MeshBuilder& mb, Ring low, Ring high, int mat, bool surface){
    if (high.y-low.y < .0002f) return;
    V2 profile[NP(Bowl)+4];
    int n = 0;
    profile[n++] = {low.r*Scale,low.y*Scale};
    for (Ring row : Bowl) if (row.y > low.y && row.y < high.y-.0002f) profile[n++] = {row.r*Scale,row.y*Scale};
    profile[n++] = {high.r*Scale,high.y*Scale};
    if (surface){
        profile[n++] = {(high.r-.002f)*Scale,(high.y+.0011f)*Scale};
        profile[n++] = {(high.r-.005f)*Scale,high.y*Scale};
        profile[n++] = {0,high.y*Scale};
    }
    mb.lathe(brew.world.point(Chamber),profile,n,28,mat);
}
float cupHeight(float fraction){ return .024f+.061f*fraction; }
float cupRadius(float h){
    return h <= .054f ? mixf(.032f,.048f,(h-.024f)/.030f)
         : h <= .084f ? mixf(.048f,.054f,(h-.054f)/.030f)
                      : mixf(.054f,.055f,(h-.084f)/.008f);
}
void drawBubbleSurface(MeshBuilder& mb, Ring top, float t){
    const int count = brew.stage == Stage::Infusing ? 5 : (brew.stage == Stage::Drawing ? 3 : 9);
    for (int i=0; i<count; ++i){
        const float phase = t*(1.4f+.15f*i)+i*.617f;
        const float life = phase-std::floor(phase);
        const float growth = smoothf(0,.6f,life);
        const float theta = i*2.39996f + .55f*t;
        const float r = top.r*(.16f+.12f*(i%5));
        const V3 c = brew.world.point(Chamber+V3{r*std::cos(theta),top.y,r*std::sin(theta)});
        if (life < .67f){
            const float radius = (.0012f+.0048f*growth)*Scale;
            mb.ellipsoid(c+UP*(radius*.16f),{radius,radius*.61f,radius},4,8,finish.bubbles);
        } else {
            const float r = (.0058f+.009f*smoothf(.67f,1.f,life))*Scale;
            const float thick = .00052f*(1.f-smoothf(.83f,1.f,life));
            if (thick > .0001f) mb.torus(c+UP*.00025f,r,thick,12,4,finish.amber);
        }
    }
}
void flowWindow(MeshBuilder& mb, float t){
    const bool rises = brew.stage == Stage::Filling || (brew.stage == Stage::Tipping && brew.time < SnufferFalls);
    const bool returns = brew.stage == Stage::Drawing;
    if (!rises && !returns) return;
    // A short sight glass shows which way the otherwise concealed transfer is going.
    for (int i=0; i<3; ++i){
        const float phase = t*1.27f+i/3.f, f = phase-std::floor(phase);
        const float lead = rises ? -.056f-.074f*f : -.130f+.074f*f;
        const float trail = clampf(lead+(rises ? .016f : -.016f),-.130f,-.056f);
        if (std::fabs(lead-trail) < .0002f) continue;
        const auto point = [&](float x){ return brew.world.point({x,.438f,-.014f}); };
        rod(mb,point(trail),point(lead),.0064f*Scale,rises ? finish.water : finish.amber,8);
        mb.ellipsoid(point(lead),V3{.0026f,.0066f,.0066f}*Scale,3,8,finish.rim);
    }
}
}

bool siphonInit(const char* assetRoot){
    std::string path(assetRoot);
    if (!path.empty() && path.back() != '/') path += '/';
    path += "models/";
    path += MODEL_DIRS[MD_SIPHON];
    GCpuModel rig;
    if (!gltfParse(path,"rig",rig)) return false;
    const auto material = [](const char* name, V3 color, float rough, float metal, float glow = 0.f){
        const SynthSet white{[](float, float, float* c){ c[0]=c[1]=c[2]=c[3]=1.f; },nullptr,nullptr,nullptr,4,4,true};
        return matRegister(matDefSynth(name,white,color,rough,metal,1.f,PR_UV,glow ? MM_EMISSIVE : MM_SURF,glow));
    };
    const int porcelain = material("siphon_porcelain",{.86f,.78f,.65f},.33f,0.f);
    const int id[] = {-1, material("siphon_polished_copper",{.82f,.52f,.28f},.32f,.64f),
        material("siphon_brass",{.79f,.59f,.33f},.37f,.60f), material("siphon_patinated",{.19f,.125f,.067f},.52f,.49f),
        -1, porcelain};
    finish = {material("siphon_hot_water",{.72f,.50f,.26f},.22f,0.f),
              material("siphon_amber",{.47f,.193f,.062f},.29f,0.f),
              material("siphon_coffee",{.141f,.049f,.020f},.26f,0.f),
              material("siphon_grounds",{.057f,.022f,.010f},.88f,0.f),
              material("siphon_bubbles",{.84f,.62f,.31f},.20f,0.f,.08f),
              porcelain, material("siphon_wet_edge",{.82f,.67f,.43f},.34f,0.f,.055f)};
    if (rig.mats.size() != static_cast<size_t>(NP(id)) || rig.nodes.size() != PartCount) return false;
    for (Part& part : brew.parts) part.local.clear();
    for (const GCpuPrim& prim : rig.prims){
        if (prim.node < 0 || prim.node >= PartCount || prim.mat < 0 || id[prim.mat] < 0) return false;
        MeshBuilder& out = brew.parts[prim.node].local;
        for (uint32_t i : prim.idx){
            const float* v = prim.v.data()+i*12;
            out.vert(prim.nm.point({v[0],v[1],v[2]}),prim.nm.dir({v[3],v[4],v[5]}),v[6],v[7],id[prim.mat]);
        }
    }
    for (Part& part : brew.parts){
        if (part.local.v.empty()) return false;
        part.posed.reserve(part.local.v.size());
    }
    return true;
}

void buildSiphon(MeshBuilder& mb, V3 table){
    brew.stage = Stage::Idle;
    brew.time = 0.f;
    // A shallow, dark drip tray gives the glass and porcelain a common footing.
    mb.boxFaces(table+V3{-.615f,0,-.349f},table+V3{.48f,.007f,.275f},M_IRON,2 | 4 | 8 | 32);
    for (float z : {-.349f,.268f})
        mb.boxFaces(table+V3{-.615f,.007f,z},table+V3{.48f,.019f,z+.007f},M_IRON,2 | 4 | 8 | 32);
    for (float x : {-.615f,.473f})
        mb.boxFaces(table+V3{x,.007f,-.342f},table+V3{x+.007f,.019f,.268f},M_IRON,2 | 4 | 8 | 32);
    const V3 tray = table+UP*.007f;
    brew.origin = tray+V3{-.084f,0,-.108f};
    brew.world = M4::mul(M4::translate(brew.origin),M4::mul(M4::rotY(Yaw*PI/180.f),
                 M4::mul(M4::scale({Scale,Scale,Scale}),M4::translate(-BodyCenter))));
    for (Part& p : brew.parts) p.angle = std::numeric_limits<float>::quiet_NaN();
    brew.placed = true;
    Room room;
    room.inst(MD_SIPHON,brew.origin,Yaw,BodyHeight*Scale,0,-1,{1,1,1},false);
    mb.cyl(brew.world.point(Chamber+V3{0,.138f,0}),.035f*Scale,.007f*Scale,24,finish.grounds);
    const StageInfo& info = stageInfo();
    target({-.353f,.073f,-.12f},{.320f,.632f,.123f},HA_SIPHON,info.brewer);
    target({.150f,.176f,.135f},{.270f,.340f,.252f},HA_SIPHON_TAP,info.tap);
    brew.cup = brew.world.point(Spout);
    brew.cup.y = tray.y;
    static const V2 saucer[] = {{0,0},{.061f,0},{.082f,.002f},{.086f,.006f},{.085f,.010f},
                                {.074f,.013f},{.056f,.009f},{0,.009f}};
    static const V2 cup[] = {{0,.009f},{.034f,.009f},{.041f,.016f},{.057f,.061f},{.061f,.086f},
                             {.060f,.092f},{.055f,.092f},{.054f,.084f},{.048f,.054f},{.032f,.024f},{0,.023f}};
    mb.lathe(brew.cup,saucer,NP(saucer),28,finish.porcelain);
    mb.lathe(brew.cup,cup,NP(cup),32,finish.porcelain);
    for (int i=0; i<12; ++i){
        const float a = -PI*.67f+i*PI/9.f, b = a+PI/9.f;
        rod(mb,brew.cup+V3{.057f+.026f*std::cos(a),.055f+.027f*std::sin(a),0},
               brew.cup+V3{.057f+.026f*std::cos(b),.055f+.027f*std::sin(b),0},.0048f,finish.porcelain,8);
    }
}

void addSiphonLight() {
    brew.burnerLight = -1;
    if (!brew.placed) {
        return;
    }
    brew.burnerLight = dessendre::add_light(theWorld(), Light{
        .pos = brew.world.point(Wick + V3{0, .014f, .018f}),
        .col = V3{1.f, .57f, .29f},
        .radius = .59f,
        .flicker = true,
        .dynamic = true,
        .name = "siphon spirit burner",
    }).value_or(-1);
}

void siphonAction(bool tap, Host& host){
    if (!tap && canBrew()) stageTo(Stage::Heating,host);
    else if (tap && canPour()) stageTo(Stage::Pouring,host);
}

void siphonTick(float dt, Host& host){
    const float duration = stageInfo().duration;
    if (duration <= 0.f){
        if (brew.stage == Stage::Served) brew.time = std::min(16.f,brew.time+dt);
        return;
    }
    brew.time += dt;
    if (brew.time >= duration){
        const float remaining = brew.time-duration;
        stageTo(static_cast<Stage>(static_cast<int>(brew.stage)+1),host);
        brew.time = remaining;
    }
    if (brew.burnerLight >= 0) host.setLightBase(brew.burnerLight,.87f*burner());
}

void drawSiphon(MeshBuilder& mb, float t, const DynState& st){
    if (!inView(st,225.f)) return;
    const V3 toBench = brew.origin+UP*.3f-st.eye;
    const bool close = dot(toBench,toBench) < 12.25f;
    const BrewingPose p = pose();
    const M4 boiler = p.tilt == 0.f ? brew.world : M4::mul(brew.world,around(Axle,M4::rotZ(p.tilt)));
    drawPart(mb,Balance,p.tilt,Axle,brew.world);
    drawPart(mb,Snuffer,p.lid,Hinge,brew.world);
    // The valve is only operated when the balance is back at its rest stop.
    drawPart(mb,Tap,p.valve,Valve,boiler,p.tilt);

    if (p.bowl > .005f){
        const Ring top = liquidLevel(p.bowl);
        if (p.infusion >= 1.f){
            bowlLayer(mb,Bowl[0],top,finish.coffee,true);
        } else {
            const Ring middle = p.infusion > 0.f ? liquidLevel(p.bowl*p.infusion) : Bowl[0];
            bowlLayer(mb,Bowl[0],middle,finish.coffee,false);
            bowlLayer(mb,middle,top,finish.water,true);
        }
        if (close){
            // The highlight rides the real meniscus in both directions.
            mb.torus(brew.world.point(Chamber+V3{0,top.y+.0016f,0}),
                     (top.r-.003f)*Scale,.0011f*Scale,28,5,finish.rim);
            drawBubbleSurface(mb,top,t);
        }
    }
    if (close) flowWindow(mb,t);
    // Boiler sight gauge is a dark, recessed column bracketed by plumbed fittings.
    const bool infused = brew.stage >= Stage::Drawing;
    const float inBoiler = std::max(0.f,1.f-p.bowl-p.cup*.18f);
    if (inBoiler > .005f){
        const V3 a = boiler.point({.160f,.268f,.094f});
        const V3 b = boiler.point({.160f,.268f+.073f*inBoiler,.094f});
        rod(mb,a,b,.0065f*Scale,infused ? finish.coffee : finish.water,10);
        if (close){
            mb.ellipsoid(b,{.0060f,.0019f,.0060f},3,8,finish.rim);
            if ((brew.stage == Stage::Heating || brew.stage == Stage::Filling) && burner() > .2f){
                for (int i=0; i<2; ++i){
                    const float travel = std::fmod(t*(1.18f+i*.31f)+i*.47f,1.f);
                    const float r = .0012f+.0016f*travel;
                    mb.ellipsoid(a+(b-a)*travel+V3{0,0,.0065f},{r,r,r},3,7,finish.bubbles);
                }
            }
        }
    }
    const float surfaceY = cupHeight(p.cup);
    if (p.cup > 0.f) mb.disc(brew.cup+UP*surfaceY,cupRadius(surfaceY)-.0005f,28,finish.coffee);
    if (brew.stage == Stage::Pouring){
        const float travel = smoothf(.15f,PourStart,brew.time);
        const float flow = smoothf(.15f,.37f,brew.time)*(1.f-smoothf(2.88f,3.13f,brew.time));
        if (flow > .005f){
            const V3 tip = brew.world.point(Spout);
            const V3 surface = brew.cup+UP*surfaceY;
            const V3 end = tip+(surface-tip)*travel;
            const float radius = mixf(.0012f,.0063f,flow)*(.92f+.08f*std::sin(t*29.f));
            const V2 stream[] = {{0,0},{radius*.71f,0},{radius*.76f,(tip.y-end.y)*.38f},
                                 {radius,tip.y-end.y},{0,tip.y-end.y}};
            mb.lathe(end,stream,NP(stream),10,finish.coffee);
            if (travel >= 1.f){
                const float f = std::fmod(t*2.9f,1.f);
                mb.torus(surface+UP*.0007f,.008f+f*.022f,.0009f*flow,20,4,finish.amber);
            }
        }
    }
}

void drawSiphonEffects(MeshBuilder& mb, float t, float yaw, const DynState& st){
    if (!inView(st,49.f)) return;
    const float fire = burner();
    if (fire > .005f){
        const V3 wick = brew.world.point(Wick);
        const float wave = .84f+.16f*std::sin(t*16.f)+.08f*std::sin(t*33.f);
        mb.sprite(wick,.061f*fire,.050f*fire*wave,yaw,M_FLAME);
        const float glow = .12f*fire;
        mb.sprite(wick+UP*(.024f-glow*.5f),glow,glow,yaw,M_GLOW_WARM);
    }
    if (brew.stage == Stage::Tipping && brew.time > Snuffed){
        const float life = smoothf(Snuffed,TipEnds,brew.time);
        const float size = .09f*std::sin(PI*life);
        const V3 cap = brew.world.point(Wick);
        if (size > .003f) mb.sprite(cap+V3{.10f*life,-size*.3f+.052f*life,.034f},size,size*.82f,yaw,M_SMOKE);
    }
    if ((brew.stage == Stage::Pouring && brew.time > PourStart) || (brew.stage == Stage::Served && brew.time < 16.f)){
        const float lifeGate = 1.f-smoothf(8.f,16.f,brew.time);
        for (int i=0; i<3; ++i){
            const float f = t*.69f+i/3.f, life = f-std::floor(f);
            const float size = (.025f+.037f*life)*lifeGate*smoothf(1.f,.76f,life);
            if (size > .003f) mb.sprite(brew.cup+V3{.021f*life*std::sin(t+i),.074f+life*.13f,.007f*i},size,size*1.5f,yaw,M_SMOKE);
        }
    }
}
