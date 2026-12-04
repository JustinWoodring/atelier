// atelier/world.cpp — the site (ground, roof, terrace, camp, cyclorama), the build entry point and the rig.
#include "builders.h"

#include <array>

House g_house;
Content g_content;
const V3 g_firePos{FIRE.x, FIRE.y + 0.75f, FIRE.z};
const V3 g_hearthPos{-3.80f, 0.55f, 1.5f};                            // the foyer hearth
const V3 g_moonDir = norm(V3{-0.646f, 0.407f, 0.646f});               // low in the south-west

static std::map<std::string, PlateRect> g_plates;

// zone 0's box is only the probe volume for the outdoors; zoneAt() decides membership
static const Zone ZONES[5] = {
    {V3{-16, -1.4f, -9.6f}, V3{16, 3.4f, 21}, "THE CAMP", "camp", 0.7f},
    {V3{FX0, 0, FZ0}, V3{FX1, FH, FZ1}, "THE FOYER", "foyer", 0.33f},
    {V3{SX0, 0, SZ0}, V3{SX1, SH, SZ1}, "THE SALON D'HONNEUR", "salon", 0.33f},
    {V3{AX0, 0, AZ0}, V3{AX1, AH, AZ1}, "THE ATELIER", "atelier", 0.33f},
    {V3{LX0, 0, LZ0}, V3{LX1, LH, LZ1}, "THE LIBRARY", "library", 0.30f},
};
static constexpr float HOLIDAY_X = 2.65f, HOLIDAY_Z = 8.65f;
static constexpr float BEDROLL_X = -4.64f, BEDROLL_Z = 15.38f;
const Zone* const g_zones = ZONES;
const int g_nZones = 5;

int zoneAt(V3 p){
    for (int i = 1; i < g_nZones; i++){
        const Zone& z = ZONES[i];
        const float e = WT;                                                // a doorway or a wall line is still the room: the boxes are the probe volumes, not the membership
        if (p.x > z.mn.x - e && p.x < z.mx.x + e && p.y > z.mn.y && p.y < z.mx.y && p.z > z.mn.z - e && p.z < z.mx.z + e) return i;
    }
    return 0;
}
const PlateRect* plateRect(const char* id){ auto it = g_plates.find(id); return it == g_plates.end() ? nullptr : &it->second; }
int paintingMat(const char* prefix){
    for (auto& p : g_house.paintings) if (p.id.compare(0, std::strlen(prefix), prefix) == 0) return p.mat;
    return -1;
}

// ---------------- the ground ----------------
static float campRiverX(float z){
    return 10.f*std::sin(0.082f*z + 1.f) + 4.f*std::sin(0.17f*z - 1.4f);
}
float campH(float x, float z){
    float n = vnoise(x*0.11f, z*0.11f)*0.6f + vnoise(x*0.3f + 7.f, z*0.3f)*0.3f + vnoise(x*0.9f, z*0.9f)*0.1f;
    float h = CAMPS + (n - 0.5f)*0.12f;                           // the clearing, nearly flat
    const float side = std::fabs(x);
    h += smoothf(13.f, 22.f, side) * (n*3.5f + 0.4f);              // rising woods either side
    h += smoothf(-9.5f, -17.f, z) * (n*6.f + 1.f);                // the hill behind the house
    if (side > 16.f) h += smoothf(16.f, 34.f, side) * (1.5f + 4.f*vnoise(x*0.09f, z*0.08f));
    if (z <= 19.f) return h;
    const float brink = 19.8f + 1.25f*(vnoise(x*0.22f, 2.4f) - 0.5f);
    if (z <= brink) return h;
    const float spill = smoothf(brink, brink + 9.f, z);
    const float shelf = -24.f + 8.5f*vnoise(x*0.044f, z*0.041f) + 2.f*vnoise(x*0.13f, z*0.12f);
    const float channel = -23.7f + 0.006f*(z - 28.f);
    const float bank = smoothf(1.6f, 7.f, std::fabs(x - campRiverX(z)));
    return mixf(h, mixf(channel, shelf, bank), spill);
}
static bool shelteredClearing(float x, float z){
    return x > -6.f && x < 7.7f && z > 10.1f && z < 15.2f;
}
// One continuous paint mask shared by the visible ground, bake and footstep selection.
static V2 campPaint(float x, float z){
    const float m = vnoise(x*.61f+7.f,z*.62f)-.5f;
    const float n = .65f*vnoise(x*.245f,z*.22f+3.f)+.35f*vnoise(x*.82f,z*.79f);
    const float tz = clampf(z,6.65f,13.f), tx = -.32f-.21f*(tz-7.f)+.16f*std::sin(tz*.91f);
    const float trail = len(V3{x-tx,0,z-tz}), clearing = len(V3{(x-FIRE.x)*.42f,0,(z-FIRE.z)*.60f});
    const float wear = std::min(trail*.89f,clearing*.77f);
    const float grass = smoothf(.53f,.93f,wear+m*.38f)*smoothf(.20f,.71f,n+.12f);
    const float rock = smoothf(20.5f,23.4f,z+m*3.f)*(1.f-smoothf(26.3f,32.f,z+m*4.f));
    return {grass,rock};
}
static constexpr float CAMP_CELL = 0.8f, CAMP_GRID_Z = -8.8f;
static constexpr int CAMP_STONE_COUNT = 6;
static V3 campStone(int i){ return {-.50f-.16f*i+.16f*std::sin(i*2.8f),0.f,7.23f+.80f*i}; }
static float campStoneYaw(int i){ return .28f*std::sin(i*2.2f); }
static V2 campStoneSize(int i){ return {.26f+.065f*rnd01(1209u+i),.23f+.052f*rnd01(703u+i)}; }
const char* campFootstepAt(float x, float z){
    if (z > 6.9f && z < 11.7f && x > -1.9f && x < .04f){
        for (int i=0; i<CAMP_STONE_COUNT; ++i){
            const V3 p = campStone(i);
            const V2 r = campStoneSize(i);
            const float a=campStoneYaw(i), c=std::cos(a), s=std::sin(a), dx=x-p.x, dz=z-p.z;
            const float u=(c*dx+s*dz)/r.x, v=(c*dz-s*dx)/r.y;
            if (u*u+v*v <= .78f) return "stone";
        }
    }
    const V2 mask=campPaint(x,z);
    if (mask.y >= .55f) return "stone";
    return mask.x >= .52f ? "grass" : "soil";
}
bool inHouse(float x, float z, float m){                      // the four rooms' footprints, each grown by m — not their bounding box, which would take in the ground beside the library
    return (x >= SX0 - m && x <= SX1 + m && z >= SZ0 - m && z <= SZ1 + m) || (x >= FX0 - m && x <= FX1 + m && z >= FZ0 - m && z <= FZ1 + m)
        || (x >= AX0 - m && x <= AX1 + m && z >= AZ0 - m && z <= AZ1 + m) || (x >= LX0 - m && x <= LX1 + m && z >= LZ0 - m && z <= LZ1 + m);
}
float groundY(float x, float z){
    bool foyerWings = std::fabs(x) <= 4.3f && z >= FZ0-.30f && z <= EZ1+.05f;
    bool terrace = std::fabs(x) <= 6.5f && z >= 3.3f && z <= 6.0f;
    if (inHouse(x, z, 0.35f) || foyerWings || terrace) return 0.f;
    if (z > 6.0f && z < 6.9f && std::fabs(x) <= 1.8f){ int k = (int)((z - 6.0f) / 0.3f) + 1; return -0.167f * (float)clampf(k, 1, 3); }
    return campH(x, z);
}

// ---------------- init ----------------
bool atelierWorldInit(const char* assetRoot){
    g_house = House{};
    std::string root(assetRoot); if (root.empty() || root.back() != '/') root += '/';
    // the journals come from the site's markdown: content/journals in the pack, overridable for native tools
    const char* contentRoot = std::getenv("DESSENDRE_CONTENT");
    std::string journals = contentRoot ? std::string(contentRoot) + "/journals" : "/journals";
    std::string honours = contentRoot ? std::string(contentRoot) + "/honours" : "/honours";
    std::string curator = contentRoot ? std::string(contentRoot) + "/curator.md" : "/curator.md";
    atelierLoadContent(journals.c_str(), honours.c_str(), curator.c_str(), g_content);
    const std::string camp = contentRoot ? std::string(contentRoot) + "/camp" : "/camp";
    constexpr std::array notebooks{MdSource{"", "notebook", false}};
    loadMarkdown(camp, notebooks, g_content.entries);
    const std::string exhibits = contentRoot ? std::string(contentRoot) + "/exhibits" : "/exhibits";
    constexpr std::array exhibited{MdSource{"", "exhibit", false}};
    loadMarkdown(exhibits, exhibited, g_content.entries);
    g_plates.clear();
    J atlas; if (jsonParseFile(root + "tex/atlas.json", atlas)){
        if (const J* ps = atlas.find("plates")) for (auto& p : ps->a){
            PlateRect r; r.u0 = (float)p.numOr("u0", 0); r.v0 = (float)p.numOr("v0", 0); r.u1 = (float)p.numOr("u1", 0); r.v1 = (float)p.numOr("v1", 0);
            g_plates[p.strOr("id", "")] = r;
        }
    }
    g_house.paintings.clear();
    J art; jsonParseFile(root + "art/manifest.json", art);
    if (const J* works = art.find("works")){ int i = 0; for (auto& w : works->a){ if (i >= NPAINT) break;
        Painting p; p.mat = M_PAINT_0 + i; p.id = w.strOr("id", ""); p.title = w.strOr("title", ""); p.artist = w.strOr("artist", ""); p.year = w.strOr("year", "");
        if (!matDef(p.mat).albedoFile.empty()) g_house.paintings.push_back(p); i++; } }
    g_house.curatorFire = V3{-3.6f, CAMPS, 12.3f};                   // west of the fire, facing the visitor who comes up the steps
    g_house.curatorDesk = V3{1.08f, 0.f, 1.96f};                 // at the desk's west end, beyond the open east leaf
    return true;
}

// ================================================================================ the site
namespace {
constexpr float campKeyX = -.08f, campKeyZ = 11.53f, campKeyHeight = 2.24f, campKeyArm = -.30f;
V3 campKeyBase(){ return {campKeyX,campH(campKeyX,campKeyZ),campKeyZ}; }

struct MasonryCorner { V3 p; float u, v; };

void masonryQuad(MeshBuilder& mb, MasonryCorner a, MasonryCorner b, MasonryCorner c, MasonryCorner d, V3 n, int mat){
    if (dot(cross(b.p-a.p,c.p-a.p),n) < 0.f) std::swap(b,d);
    mb.quadN(a.p,n,b.p,n,c.p,n,d.p,n,a.u,a.v,b.u,b.v,c.u,c.v,d.u,d.v,mat);
}

void porchStairs(MeshBuilder& mb){
    constexpr float half = 1.8f, start = 6.f, depth = .30f, rise = .167f, bottom = -.60f;
    const auto edge = [](float x, V2 yz){ return MasonryCorner{{x,yz.x,yz.y},x,yz.y-yz.x}; };
    const auto strip = [&](float left, float right, V2 a, V2 b, V3 n){
        masonryQuad(mb,edge(left,a),edge(right,a),edge(right,b),edge(left,b),n,M_COBBLE_FOLDED);
    };
    // Fold the terrace's XZ texture down the risers, preserving metre scale and phase.
    strip(-6.5f,-half,{0,start},{-.8f,start},{0,0,1});
    strip( half, 6.5f,{0,start},{-.8f,start},{0,0,1});
    const auto step = [&](V2 a, V2 b, V3 n){
        strip(-half,half,a,b,n);
        // Extend each edge diagonally to the buried base of the cheek. This holds
        // V (distance along the folded stair) fixed and adds depth only to U.
        for (float side : {-1.f,1.f}){
            const auto skirt = [&](V2 yz){
                const float drop = yz.x-bottom;
                return MasonryCorner{{side*half,bottom,yz.y-drop},
                                     side*(half+1.41421356f*drop),yz.y-yz.x};
            };
            auto p = edge(side*half,a), q = edge(side*half,b);
            const V3 out{side,0,0};
            auto foot = skirt(a);
            if (b.x > bottom){
                masonryQuad(mb,p,q,skirt(b),foot,out,M_COBBLE_FOLDED);
            } else {
                if (dot(cross(q.p-p.p,foot.p-p.p),out) < 0.f) std::swap(q,foot);
                for (const auto& v : {p,q,foot}) mb.vert(v.p,out,v.u,v.v,M_COBBLE_FOLDED);
            }
        }
    };
    float y = 0.f, z = start;
    for (int i = 1; i <= 3; ++i){
        const float lower = -rise*i, next = start+depth*i;
        step({y,z},{lower,z},{0,0,1});
        step({lower,z},{lower,next},UP);
        y = lower; z = next;
    }
    step({y,z},{bottom,z},{0,0,1});
}

void porchColumnMesh(MeshBuilder& mb, float x, float z, const V2* profile, int count, float top){
    constexpr int segments = 32;
    const int mat = M_SANDSTONE_COLUMN;
    const float baseWidth = .33f, capWidth = .335f;
    const float baseV = profile[0].y+baseWidth-profile[0].x;
    float maxRadius = 0.f;
    for (int i = 0; i < count; ++i) maxRadius = std::max(maxRadius,profile[i].x);
    const float period = 2*PI*maxRadius, uPerTurn = 1.f/matDef(mat).scale;
    const size_t begin = mb.v.size();
    mb.lathe({},profile,count,segments,mat);
    for (size_t i = begin; i < mb.v.size(); ++i){
        auto& v = mb.v[i];
        // Put the periodic join on the rear, out of the porch's main sightline.
        const float px = v.px, nx = v.nx;
        v.px = x+v.pz; v.pz = z-px;
        v.nx = v.nz; v.nz = -nx;
        v.u *= uPerTurn/period;
        v.v += baseV;
    }
    const float capV = mb.v.back().v;
    const auto mount = [&](V2 point, float width, float arc, bool base){
        const float rimV = base ? point.y : arc+width-point.x;
        const auto corner = [&](int i, float y, float radius, float v, bool square){
            const float angle = float(i % segments)/segments*2*PI;
            const float s = std::sin(angle), c = std::cos(angle);
            if (square) radius /= std::max(std::fabs(s),std::fabs(c));
            return MasonryCorner{{x+s*radius,y,z-c*radius},float(i)/segments*uPerTurn,v};
        };
        for (int i=0; i<segments; ++i){
            const auto a = corner(i,point.y,width,rimV,true);
            const auto b = corner(i+1,point.y,width,rimV,true);
            masonryQuad(mb,a,b,corner(i+1,point.y,point.x,arc,false),
                        corner(i,point.y,point.x,arc,false),base ? UP : -UP,mat);
            const float y = base ? 0.f : top;
            const V3 out = norm(cross(UP,b.p-a.p));
            masonryQuad(mb,a,b,corner(i+1,y,width,rimV+y-point.y,true),
                        corner(i,y,width,rimV+y-point.y,true),out,mat);
        }
    };
    mount(profile[0],baseWidth,baseV,true);
    mount(profile[count-1],capWidth,capV,false);
}
}

void buildExterior(MeshBuilder& mb){
    Room r;
    auto face = [&](V3 a, V3 b, V3 c, V3 d, V3 out, int mat){
        V3 n = norm(cross(b - a, c - a));
        if (dot(n, out) < 0.f) mb.quad(a, d, c, b, -n, 0,0,1,1, mat);
        else mb.quad(a, b, c, d, n, 0,0,1,1, mat);
    };
    auto hip = [&](V3 a, V3 b, V3 c){
        if (cross(b - a, c - a).y < 0.f) std::swap(a, b);
        mb.tri(a, b, c, V3{}, M_SLATE);
    };

    // Hipped crossbar and library arm. The north slope stops at the two actual valleys.
    constexpr float rx = EX1 + 0.35f, rz = EZ1 + 0.46f, hx = 7.70f;
    constexpr float rearX = LX1 + 0.72f, rearZ = EZ0 - 0.38f, rearHip = -6.50f, rearRidge = 6.34f;
    constexpr float roofEdge = EAVE + 0.18f, pitch = (RIDGE - roofEdge)/rz;
    constexpr float joinZ = (rearRidge - RIDGE)/pitch, rearPitch = (rearRidge - roofEdge)/rearX;
    constexpr float kx0 = 5.8f, kx1 = 7.2f, kz = 1.4f, capW = 0.10f;
    constexpr float ridgeA = -hx + 0.13f, ridgeB = hx - 0.13f;
    constexpr float rearA = rearHip + 0.16f, rearB = joinZ - 0.16f;
    constexpr float apron = 0.15f, hearthW = 0.40f, hearthD = 0.37f, ventW = 0.24f, ventD = 0.22f;
    const V3 vent{9.80f,AH + 0.3f,-0.4f};
    auto mainRoof = [&](float x, float z){ return V3{x, RIDGE - std::fabs(z)*pitch, z}; };
    auto eastRoof = [&](float z, float x){ return V3{x, RIDGE - (x - hx)*(RIDGE - roofEdge)/(rx - hx), z}; };
    auto mainX = [&](float z){ return mixf(hx, rx, std::fabs(z)/rz); };
    auto mainBounds = [&](float z) -> V2 { return {-mainX(z), mainX(z)}; };
    auto rearRoof = [&](float z, float x){ return V3{x, rearRidge - std::fabs(x)*rearPitch, z}; };
    auto strip = [&](float z0, float z1, float a0, float b0, float a1, float b1, int mat){
        face(mainRoof(a0,z0), mainRoof(b0,z0), mainRoof(b1,z1), mainRoof(a1,z1), UP, mat);
    };
    V3 sw{-rx,roofEdge,rz}, se{rx,roofEdge,rz}, nw{-rx,roofEdge,-rz}, ne{rx,roofEdge,-rz};
    V3 west{-hx,RIDGE,0}, rearEnd{0,rearRidge,rearHip};
    V3 valleyW{-rearX,roofEdge,-rz}, valleyE{rearX,roofEdge,-rz};
    V3 libraryW{-rearX,roofEdge,rearZ}, libraryE{rearX,roofEdge,rearZ};
    hip(nw, sw, west);
    hip(libraryE, libraryW, rearEnd);
    strip(-rz, joinZ, -rx, -rearX, -mainX(joinZ), 0, M_SLATE);
    strip(-rz, joinZ, rearX, rx, 0, mainX(joinZ), M_SLATE);

    // The folded caps and chimney aprons replace slate, rather than sitting over a second
    // nearly coplanar roof. Partition each plane into bands at the ends of its openings.
    struct Cut { float u0, u1, v0, v1; };
    auto cover = [&](float v0, float v1, auto bounds, auto point, const auto& cuts){
        float rows[2 + 2*NP(cuts)]{v0,v1};
        int n = 2;
        for (const Cut& cut : cuts){ rows[n++] = cut.v0; rows[n++] = cut.v1; }
        std::sort(rows, rows + n);
        for (int i = 1; i < n; i++){
            float a = rows[i - 1], b = rows[i];
            if (a == b) continue;
            V2 l = bounds(a), r = bounds(b);
            auto panel = [&](float u0, float u1){
                V3 p = point(l.x,a), q = point(u0,a), s = point(u1,b), t = point(r.x,b);
                if (l.x == u0) hip(p, s, t);
                else if (r.x == u1) hip(p, q, s);
                else face(p, q, s, t, UP, M_SLATE);
            };
            // On a given band, cuts are disjoint and listed in u order.
            for (const Cut& cut : cuts){
                if (a < cut.v0 || b > cut.v1) continue;
                panel(cut.u0, cut.u0);
                l.x = r.x = cut.u1;
            }
            panel(l.y, r.y);
        }
    };
    auto chimneyCut = [&](V3 c, float w, float d, bool hipPlane){
        w += apron;
        d += apron;
        return hipPlane ? Cut{c.z - d,c.z + d,c.x - w,c.x + w}
                        : Cut{c.x - w,c.x + w,c.z - d,c.z + d};
    };
    const Cut northCuts[] = {{ridgeA,ridgeB,-capW,0}, {kx0,kx1,-kz,-capW}};
    const Cut southCuts[] = {{ridgeA,ridgeB,0,capW}, chimneyCut(g_hearthPos,hearthW,hearthD,false), {kx0,kx1,capW,kz}};
    const Cut ventCut[] = {chimneyCut(vent,ventW,ventD,true)};
    const Cut rearCut[] = {{rearA,rearB,0,capW}};
    cover(joinZ, 0, mainBounds, mainRoof, northCuts);
    cover(0, rz, mainBounds, mainRoof, southCuts);
    cover(hx, rx, [&](float x) -> V2 {
        float z = rz*(x - hx)/(rx - hx);
        return {-z,z};
    }, eastRoof, ventCut);
    for (float side : {-1.f, 1.f})
        cover(0, rearX, [&](float x) -> V2 {
            return {mixf(rearHip,rearZ,x/rearX), mixf(joinZ,-rz,x/rearX)};
        }, [&](float z, float x){ return rearRoof(z,side*x); }, rearCut);

    // The skylight follows both pitches. Glazing and muntins each own one field of the cutout.
    for (float side : {-1.f, 1.f}){
        float z = side*kz, ridge = side*capW, sill = z - side*0.055f;
        constexpr float left = kx0 + 0.055f, right = kx1 - 0.055f, mid = (kx0 + kx1)*0.5f, mullion = 0.021f;
        // The ridge cap fills the slot between the two sets of muntins.
        strip(z, sill, kx0, kx1, kx0, kx1, M_IRON);
        strip(sill, ridge, kx0, left, kx0, left, M_IRON);
        strip(sill, ridge, mid - mullion, mid + mullion, mid - mullion, mid + mullion, M_IRON);
        strip(sill, ridge, right, kx1, right, kx1, M_IRON);
        strip(sill, ridge, left, mid - mullion, left, mid - mullion, M_GLASS);
        strip(sill, ridge, mid + mullion, right, mid + mullion, right, M_GLASS);
        face({kx0,AH,z}, {kx1,AH,z}, mainRoof(kx1,z), mainRoof(kx0,z), {0,0,-side}, M_PLASTER);
        for (float x : {kx0, kx1})
            face({x,AH,0}, {x,AH,z}, mainRoof(x,z), mainRoof(x,0), {x == kx0 ? 1.f : -1.f,0,0}, M_PLASTER);
    }
    // Thin folded metal, not a horizontal box. Set each end back from the hips and valleys.
    auto ridgeCap = [&](V3 a, V3 b, V3 wing){
        V3 lift = UP*0.05f;
        for (V3 foot : {wing, V3{-wing.x,wing.y,-wing.z}}){
            face(a + foot, b + foot, b + lift, a + lift, UP, M_IRON);
            mb.tri(a, a + foot, a + lift, norm(a - b), M_IRON);
            mb.tri(b, b + lift, b + foot, norm(b - a), M_IRON);
        }
    };
    ridgeCap(mainRoof(ridgeA,0), mainRoof(ridgeB,0), {0,-capW*pitch,capW});
    ridgeCap(rearRoof(rearA,0), rearRoof(rearB,0), {capW,-capW*rearPitch,0});

    // Boxed soffits close the wall heads at EAVE, with the same footprint as the roof and well.
    auto soffit = [&](float a, float b, float c, float d){ mb.rect(2, EAVE, a, b, c, d, -1, M_WALNUT_DARK); };
    soffit(-rx, kx0, -rz, rz);
    soffit(kx1, rx, -rz, rz);
    soffit(kx0, kx1, -rz, -kz);
    soffit(kx0, kx1, kz, rz);
    soffit(-rearX, rearX, rearZ, -rz);
    const V3 outline[] = {sw,se,ne,valleyE,libraryE,libraryW,valleyW,nw};
    for (int i = 0; i < NP(outline); i++){
        V3 a = outline[i], b = outline[(i + 1)%NP(outline)];
        V3 al{a.x,EAVE,a.z}, bl{b.x,EAVE,b.z};
        face(al, bl, b, a, cross(b - a, UP), M_WALNUT_DARK);
    }

    // The returns complete the outside wall line; the room builders provide the longer
    // faces, with their original windows. Each edge of this plan belongs to one wall only.
    constexpr float rearFoyer = FZ0 - WT - 0.1f, libraryWall = LX1 + 0.3f, porchW = 2.06f;
    const V2 cornicePath[] = {
        {-porchW,EZ1}, {FX0 - WT,EZ1}, {SX1,SZ1 + 0.3f}, {EX0,SZ1 + 0.3f},
        {EX0,SZ0 - 0.3f}, {SX1,SZ0 - 0.3f}, {FX0 - WT,rearFoyer}, {-libraryWall,rearFoyer},
        {-libraryWall,EZ0}, {libraryWall,EZ0}, {libraryWall,rearFoyer}, {FX1 + WT,rearFoyer},
        {AX0,AZ0 - 0.3f}, {EX1,AZ0 - 0.3f}, {EX1,AZ1 + 0.3f}, {AX0,AZ1 + 0.3f},
        {FX1 + WT,EZ1}, {porchW,EZ1}
    };
    auto wallPoint = [](V2 p, float y) -> V3 { return {p.x,y,p.y}; };
    auto outside = [](V2 a, V2 b){ return norm(cross(UP,V3{b.x - a.x,0,b.y - a.y})); };
    for (int i : {1,5,6,10,11,15}){
        V2 a = cornicePath[i], b = cornicePath[i + 1];
        face(wallPoint(a,-0.69f), wallPoint(b,-0.69f), wallPoint(b,EAVE), wallPoint(a,EAVE), outside(a,b), M_SANDSTONE);
    }
    // Open-backed stone profiles, with a shared mitre at both convex and re-entrant corners.
    // No trim back lies on the masonry, and no pair of trim boxes intersects at the corner.
    auto stoneCourse = [&](const V2* path, int n, const V2* profile, int count){
        for (int i = 0; i + 1 < n; i++){
            V2 a = path[i], b = path[i + 1];
            V3 out = outside(a,b);
            V3 oa = i > 0 ? out + outside(path[i - 1],a) : out;
            V3 ob = i + 2 < n ? out + outside(b,path[i + 2]) : out;
            for (int j = 1; j < count; j++){
                V2 p = profile[j - 1], q = profile[j];
                V3 ap = wallPoint(a,p.y) + oa*p.x, bp = wallPoint(b,p.y) + ob*p.x;
                V3 aq = wallPoint(a,q.y) + oa*q.x, bq = wallPoint(b,q.y) + ob*q.x;
                V3 direction = out*(q.y - p.y) - UP*(q.x - p.x);
                face(ap, bp, bq, aq, direction, M_SANDSTONE);
                if (p.y == q.y) continue;
                auto end = [&](V2 edge, V3 ep, V3 eq, V3 endOut){
                    V3 low = wallPoint(edge,p.y), high = wallPoint(edge,q.y);
                    if (p.x != 0.f && q.x != 0.f){ face(low, ep, eq, high, endOut, M_SANDSTONE); return; }
                    V3 tip = p.x == 0.f ? eq : ep;
                    if (dot(cross(tip - low, high - low), endOut) < 0.f) std::swap(tip, high);
                    mb.tri(low, tip, high, endOut, M_SANDSTONE);
                };
                V3 along = wallPoint(b,0) - wallPoint(a,0);
                if (i == 0) end(a, ap, aq, -along);
                if (i + 2 == n) end(b, bp, bq, along);
            }
        }
    };
    const V2 plinth[] = {{0,-0.22f},{0.08f,-0.22f},{0.08f,0.20f},{0.10f,0.20f},{0.10f,0.26f},{0,0.26f}};
    const V2 cornice[] = {{0,EAVE - 0.27f},{0.065f,EAVE - 0.27f},{0.065f,EAVE - 0.19f},
                         {0.105f,EAVE - 0.16f},{0.105f,EAVE - 0.09f},{0,EAVE - 0.09f}};
    V2 plinthPath[NP(cornicePath)];
    std::copy(cornicePath, cornicePath + NP(cornicePath), plinthPath);
    plinthPath[0].x = -0.75f;
    plinthPath[NP(plinthPath) - 1].x = 0.75f;
    stoneCourse(plinthPath, NP(plinthPath), plinth, NP(plinth));
    stoneCourse(cornicePath, NP(cornicePath), cornice, NP(cornice));
    const V2 gutter[] = {{0,0},{0,-0.062f},{0.027f,-0.108f},{0.082f,-0.112f},
                        {0.125f,-0.072f},{0.135f,-0.012f},{0.12f,-0.009f},{0.109f,-0.066f},
                        {0.076f,-0.096f},{0.035f,-0.092f},{0.015f,-0.059f},{0.015f,0.018f}};
    mb.sweep({-rearX + 0.02f,EAVE,rearZ}, {1,0,0}, 2*rearX - 0.04f, {0,0,-1}, UP, gutter, NP(gutter), M_IRON);
    for (float side : {-1.f, 1.f}){
        // Corner bond and a rainwater pipe on the windowless wall, clear of the west window.
        for (int i = 0; i < 10; i++){
            float y = 0.26f + i*(EAVE - 0.53f)/10.f, x = side*libraryWall;
            float w = i%2 ? 0.24f : 0.39f, top = y + (EAVE - 0.53f)/10.f - 0.012f;
            V2 alongRear{x - side*w,EZ0}, corner{x,EZ0}, alongSide{x,EZ0 + 0.63f - w};
            V2 bond[] = {alongRear,corner,alongSide};
            if (side < 0) std::swap(bond[0],bond[2]);
            const V2 block[] = {{0,y},{0.046f,y + 0.008f},{0.046f,top - 0.008f},{0,top}};
            stoneCourse(bond, NP(bond), block, NP(block));
        }
        float x = side*2.17f, drain = EZ0 - 0.16f;
        mb.cyl({x,0.02f,drain}, 0.042f, EAVE - 0.29f, 10, M_IRON);
        rod(mb, {x,EAVE - 0.27f,drain}, {x,EAVE - 0.105f,rearZ - 0.054f}, 0.042f, M_IRON);
        rod(mb, {x,0.02f,drain}, {x,-0.14f,drain - 0.12f}, 0.042f, M_IRON);
        for (float y : {0.54f,2.33f,4.11f}){
            mb.cyl({x,y,drain}, 0.054f, 0.034f, 10, M_IRON);
            rod(mb, {x,y + 0.017f,drain}, {x,y + 0.017f,EZ0}, 0.02f, M_IRON);
        }
    }

    // The west chimney rises from the foyer hearth; the narrower east stack vents the studio.
    // Aprons follow the local roof plane (the east vent sits on the hip, not on the main slope).
    const V2 pot[] = {{0.133f,0},{0.133f,0.04f},{0.107f,0.07f},{0.101f,0.26f},{0.129f,0.29f},
                      {0.129f,0.33f},{0.076f,0.33f},{0.076f,0.05f}};
    auto stack = [&](V3 c, float w, float d, float exposed, bool hearth){
        auto roofY = [&](float x, float z){ return hearth ? mainRoof(x,z).y : eastRoof(z,x).y; };
        const V2 corners[] = {{-1,-1},{1,-1},{1,1},{-1,1}};
        V3 foot[4], neck[4];
        float collar = 0.f;
        for (int i = 0; i < 4; i++){
            V2 k = corners[i];
            float x = c.x + k.x*(w + apron), z = c.z + k.y*(d + apron);
            foot[i] = {x, roofY(x,z), z};
            x = c.x + k.x*w;
            z = c.z + k.y*d;
            neck[i] = {x, roofY(x,z) + 0.13f, z};
            collar = std::max(collar, neck[i].y);
        }
        for (int i = 0; i < 4; i++){
            int j = (i + 1)%4;
            face(foot[i], foot[j], neck[j], neck[i], UP, M_IRON);
        }
        float head = collar + exposed;
        mb.box({c.x - w,c.y,c.z - d}, {c.x + w,head,c.z + d}, M_SANDSTONE);
        mb.frustum({c.x,head,c.z}, 2*w, 2*d, 2*w + 0.18f, 2*d + 0.18f, 0.095f, M_SANDSTONE);
        mb.boxFaces({c.x - w - 0.09f,head + 0.095f,c.z - d - 0.09f}, {c.x + w + 0.09f,head + 0.16f,c.z + d + 0.09f},
                    M_SANDSTONE, 1 | 2 | 4 | 8 | 32);
        if (hearth){
            for (float dx : {-0.18f,0.18f}) mb.lathe({c.x + dx,head + 0.16f,c.z}, pot, NP(pot), 16, M_ROCK);
        } else mb.lathe({c.x,head + 0.16f,c.z}, pot, NP(pot), 16, M_ROCK, 0.84f);
    };
    stack({g_hearthPos.x,FH + 0.3f,g_hearthPos.z}, hearthW, hearthD, 0.92f, true);
    stack(vent, ventW, ventD, 0.68f, false);

    // Porch centered on the foyer fanlight. Each complete column meets the plinth and architrave.
    constexpr float colZ = 4.30f, architrave = 3.69f;
    const V2 porchColumn[] = {{0.291f,0.105f},{0.292f,0.145f},{0.256f,0.171f},{0.242f,0.192f},
        {0.269f,0.233f},{0.270f,0.264f},{0.229f,0.30f},{0.218f,0.35f},{0.232f,0.94f},
        {0.224f,1.75f},{0.208f,2.72f},{0.204f,3.17f},{0.218f,3.20f},{0.218f,3.25f},
        {0.239f,3.269f},{0.246f,3.318f},{0.276f,3.381f},{0.295f,3.438f},{0.314f,3.49f},{0.314f,3.58f}};
    for (float x : {-1.34f,1.34f}){
        porchColumnMesh(mb,x,colZ,porchColumn,NP(porchColumn),architrave);
        r.col(x - 0.33f,colZ - 0.33f,x + 0.33f,colZ + 0.33f);
    }
    constexpr float porchFront = 4.77f, rakeZ = 4.89f, pedimentBase = 4.02f, pedimentPeak = 4.72f;
    mb.boxFaces({-1.86f,architrave,EZ1}, {1.86f,3.79f,4.66f}, M_SANDSTONE, 2 | 4 | 8 | 16);
    mb.boxFaces({-1.93f,3.79f,EZ1}, {1.93f,3.94f,4.70f}, M_SANDSTONE, 2 | 4 | 8 | 16);
    mb.boxFaces({-porchW,3.94f,EZ1}, {porchW,pedimentBase,porchFront}, M_SANDSTONE, 2 | 4 | 8 | 16 | 32);
    mb.tri({-porchW,pedimentBase,porchFront}, {porchW,pedimentBase,porchFront}, {0,pedimentPeak,porchFront}, {0,0,1}, M_SANDSTONE);
    for (float side : {-1.f, 1.f}){
        V3 peak{0,pedimentPeak,rakeZ}, corner{side*porchW,pedimentBase,rakeZ};
        V3 back{0,0,EZ1 - rakeZ}, lip = UP*0.07f;
        face(corner + lip, peak + lip, peak + lip + back, corner + lip + back, UP, M_SLATE);
        face(corner, corner + back, peak + back, peak, -UP, M_WALNUT_DARK);
        face(corner, peak, peak + lip, corner + lip, {0,0,1}, M_SANDSTONE);
        face(corner, corner + lip, corner + lip + back, corner + back, {side,0,0}, M_WALNUT_DARK);
    }
    mb.cyl({0,architrave - 0.045f,4.2f}, 0.085f, 0.045f, 16, M_BRASS);
    rod(mb, {0,architrave - 0.045f,4.2f}, {0,3.34f,4.2f}, 0.012f, M_BRASS);
    r.inst(MD_LANTERN, {0.f, 2.9f, 4.2f}, 0.f, 0.46f, 0, -1, V3(1.f,1.f,1.f), false);
    g_lanternGlows.push_back(V3{0, 3.0f, 4.2f});
    // the terrace, the steps, the balustrade
    // The terrace stops at the facade; only its free shoulders need a north face.
    mb.boxFaces({-6.5f, -0.8f, EZ1}, {6.5f, 0.f, 6.0f}, M_COBBLE, 4 | 8 | 16 | 32);
    // A matte stone weather sill catches the last pool under the lantern, before the brass indoors.
    mb.boxFaces({-.75f,0.f,EZ1}, {.75f,.012f,EZ1+.21f}, M_SLATE, 2 | 4 | 8 | 32);
    mb.rect(1, EZ1, -6.5f, FX0 - WT, -0.8f, 0.f, -1, M_COBBLE);
    mb.rect(1, EZ1, FX1 + WT, 6.5f, -0.8f, 0.f, -1, M_COBBLE);
    porchStairs(mb);
    r.col(-6.5f, 5.9f, -1.9f, 6.1f); r.col(1.9f, 5.9f, 6.5f, 6.1f);
    r.col(-6.7f, EZ1, -6.4f, 6.1f); r.col(6.4f, EZ1, 6.7f, 6.1f);
    auto balustrade = [&](V3 a, V3 b, bool endPost){
        float L = len(b - a); V3 d = norm(b - a);
        boxAxis(mb, std::fabs(d.x) > 0.5f ? 1 : 0, std::fabs(d.x) > 0.5f ? a.z - 0.06f : a.x - 0.06f, std::fabs(d.x) > 0.5f ? a.z + 0.06f : a.x + 0.06f,
                std::fabs(d.x) > 0.5f ? std::min(a.x, b.x) : std::min(a.z, b.z), std::fabs(d.x) > 0.5f ? std::max(a.x, b.x) : std::max(a.z, b.z), a.y + 0.83f, a.y + 0.94f, M_SANDSTONE);
        boxAxis(mb, std::fabs(d.x) > 0.5f ? 1 : 0, std::fabs(d.x) > 0.5f ? a.z - 0.06f : a.x - 0.06f, std::fabs(d.x) > 0.5f ? a.z + 0.06f : a.x + 0.06f,
                std::fabs(d.x) > 0.5f ? std::min(a.x, b.x) : std::min(a.z, b.z), std::fabs(d.x) > 0.5f ? std::max(a.x, b.x) : std::max(a.z, b.z), a.y + 0.08f, a.y + 0.16f, M_SANDSTONE);
        int n = (int)(L / 0.28f);
        for (int k = 1; k < n; k++){ V3 p = a + d*(L*k/n); mb.lathe(p + UP*0.1f, BALUSTER, NP(BALUSTER), 8, M_SANDSTONE); }
        for (int k = 0; k < (endPost ? 2 : 1); k++){
            V3 p = k ? b : a;
            mb.box({p.x - 0.16f, p.y, p.z - 0.16f}, {p.x + 0.16f, p.y + 1.05f, p.z + 0.16f}, M_SANDSTONE);
        }
    };
    balustrade({-6.5f, 0, 6.0f}, {-1.9f, 0, 6.0f}, true); balustrade({6.5f, 0, 6.0f}, {1.9f, 0, 6.0f}, true);
    balustrade({-6.5f, 0, EZ1 + 0.1f}, {-6.5f, 0, 6.0f}, false); balustrade({6.5f, 0, EZ1 + 0.1f}, {6.5f, 0, 6.0f}, false);
    // lanterns flanking the steps
    for (float x : {-2.1f, 2.1f}){ V3 l = lanternPost(mb, {x, 0.f, 5.7f}, 2.2f, x > 0.f ? -0.3f : 0.3f); r.inst(MD_LANTERN, l, 0.f, 0.46f, 0, -1, V3(1.f,1.f,1.f), false); g_lanternGlows.push_back(l + V3{0, 0.1f, 0}); }
}

static void campBedroll(MeshBuilder& mb, Room& r, float x, float z){
    // The foot is still rolled; the spread, head pillow and seams follow the ground.
    const M4 basis = M4::rotY(-.15f);
    auto p = [&](float u,float y,float v){
        V3 out = basis.dir({u,0,v})+V3{x,0,z};
        out.y = groundY(out.x,out.z)+y;
        return out;
    };
    constexpr float rows[] = {-.78f,-.60f,-.33f,-.05f,.24f,.51f,.73f,.86f};
    constexpr float width[] = {.32f,.375f,.389f,.379f,.389f,.381f,.371f,.32f};
    constexpr float crosswise[] = {-1.f,-.89f,-.70f,-.32f,0.f,.32f,.70f,.89f,1.f};
    auto surface = [&](int i,int j){
        const float u = crosswise[j], v = rows[i];
        return p(width[i]*u,.045f+.042f*(1.f-u*u)+.009f*std::sin(14.f*v+5.f*u),v);
    };
    for (int i = 0; i+1 < NP(rows); ++i){
        for (int j = 0; j+1 < NP(crosswise); ++j){
            const V3 a = surface(i,j), b = surface(i,j+1), c = surface(i+1,j+1), d = surface(i+1,j);
            mb.quad(a,b,c,d,norm(cross(d-a,b-a)),crosswise[j]*.5f+.5f,rows[i]+.78f,
                    crosswise[j+1]*.5f+.5f,rows[i+1]+.78f,j == 0 || j == NP(crosswise)-2 ? M_CANVAS_TENT : M_VELVET_WINE);
        }
        for (float side : {-1.f,1.f}){
            const int j = side < 0.f ? 0 : NP(crosswise)-1;
            mb.quad(surface(i,j),surface(i+1,j),p(side*width[i+1],.012f,rows[i+1]),p(side*width[i],.012f,rows[i]),
                    basis.dir({side,0,0}),0,rows[i],1,rows[i+1],M_CANVAS_TENT);
        }
    }
    for (int i : {0,NP(rows)-1}) for (int j = 0; j+1 < NP(crosswise); ++j)
        mb.quad(surface(i,j),surface(i,j+1),p(width[i]*crosswise[j+1],.012f,rows[i]),p(width[i]*crosswise[j],.012f,rows[i]),
                basis.dir({0,0,i == 0 ? -1.f : 1.f}),0,0,1,1,M_CANVAS_TENT);
    for (int j : {1,NP(crosswise)-2}) for (int i = 0; i+1 < NP(rows); ++i)
        rod(mb,surface(i,j)+UP*.002f,surface(i+1,j)+UP*.002f,.004f,M_LEATHER_RED,6);

    const M4 roll = M4::mul(M4::translate(p(0,.143f,-.78f)),M4::mul(basis,M4::rotZ(-PI*.5f)));
    static const V2 canvas[] = {{0,-.357f},{.104f,-.357f},{.128f,-.336f},{.135f,-.29f},
                                {.131f,.28f},{.125f,.333f},{.106f,.356f},{0,.356f}};
    static const V2 strap[] = {{.138f,-.014f},{.142f,-.012f},{.142f,.012f},{.138f,.014f}};
    T.clear();
    T.lathe({0,0,0},canvas,NP(canvas),24,M_CANVAS_TENT);
    for (float u : {-.245f,.245f}) T.lathe({0,u,0},strap,NP(strap),24,M_LEATHER);
    for (float u : {-.245f,.245f}) T.box({-.018f,u-.017f,.134f},{.018f,u+.017f,.146f},M_BRASS);
    for (float end : {-.358f,.357f}) for (int k = 0; k < 35; ++k){
        auto curl = [&](int i){
            const float angle = i*.37f, radius = .009f+i*.0026f;
            return V3{std::cos(angle)*radius,end,std::sin(angle)*radius};
        };
        rod(T,curl(k),curl(k+1),.004f,M_VELVET_WINE,6);
    }
    mb.add(T,roll);
    T.clear();
    T.ellipsoid({0,0,0},{.306f,.103f,.181f},8,20,M_CANVAS_TENT);
    auto piping = [](int i){
        const float a = 2.f*PI*(i%24)/24;
        return V3{.299f*std::cos(a),-.023f,.176f*std::sin(a)};
    };
    for (int i = 0; i < 24; ++i) rod(T,piping(i),piping(i+1),.005f,M_CANVAS,6);
    const V3 pillow = p(-.022f,.163f,.644f);
    mb.add(T,M4::mul(M4::translate(pillow),basis));
    // A low bedroll doesn't block the aisle. Only the bedding, not the nearby flag, is aimable.
    const float floor = groundY(x,z);
    r.inter(x-.47f,floor-.035f,z-.97f,x+.47f,floor+.32f,z+.91f,AC_SLEEP,0,
            "<b>E</b> &nbsp;·&nbsp; Sleep — rest on the bedroll");
}

void buildCamp(MeshBuilder& mb){
    Room r;
    // One continuous heightfield, dense on the cliff and walkable shelf, coarser in the valley.
    std::vector<float> xs, zs;
    for (int x = -104; x <= -20; x += 6) xs.push_back((float)x);
    for (int x = -22; x <= 22; x++) xs.push_back(CAMP_CELL*x);
    for (int x = 20; x <= 104; x += 6) xs.push_back((float)x);
    for (float z = -30.f; z < -9.5f; z += 3.f) zs.push_back(z);
    zs.push_back(-9.5f);
    for (int i = 0; i < 36; i++) zs.push_back(CAMP_GRID_Z + CAMP_CELL*i);
    for (int i = 0; i <= 24; i++) zs.push_back(19.6f + 0.52f*i);
    for (float z = 34.f; z <= 138.f; z += 4.f) zs.push_back(z);
    const float e = 0.27f;
    struct LandPoint { V3 p, n; V2 paint; };
    std::vector<LandPoint> row(xs.size()), next(xs.size());
    auto sampleRow = [&](std::vector<LandPoint>& out, float z){
        float river = campRiverX(z)*smoothf(29.f, 36.f, z);
        for (size_t j = 0; j < xs.size(); j++){
            float x = xs[j] + river*(1.f - smoothf(5.f, 48.f, std::fabs(xs[j])));
            out[j] = {{x, campH(x, z), z},
                norm(V3{campH(x-e,z)-campH(x+e,z),2.f*e,campH(x,z-e)-campH(x,z+e)}), campPaint(x,z)};
        }
    };
    /* a cell is left out only when it lies wholly within what is built over it — the house, the terrace, the steps.
       A cell that merely straddles an edge stays: it runs under the solid, where it is hidden. (Judging by the cell's
       centre once left holes beside the terrace and along its south face: the sky showed through the ground.) */
    auto covered = [&](float x0, float x1, float z0, float z1){
        if (x0 >= SX0 - 0.3f && x1 <= SX1 + 0.3f && z0 >= SZ0 - 0.3f && z1 <= SZ1 + 0.3f) return true;   // the salon d'honneur, to its outside faces
        if (x0 >= FX0 - 0.3f && x1 <= FX1 + 0.3f && z0 >= FZ0 - 0.3f && z1 <= EZ1) return true;        // the foyer, which reaches further south than its wings
        if (x0 >= AX0 - 0.3f && x1 <= AX1 + 0.3f && z0 >= AZ0 - 0.3f && z1 <= AZ1 + 0.3f) return true;   // the atelier
        if (x0 >= LX0 - 0.3f && x1 <= LX1 + 0.3f && z0 >= LZ0 - 0.3f && z1 <= FZ0) return true;        // the library's wing, on its own: the ground beside it stays
        if (x0 >= -6.5f && x1 <= 6.5f && z0 >= EZ1 && z1 <= 6.0f) return true;                      // the terrace
        if (x0 >= -1.8f && x1 <= 1.8f && z0 >= 6.0f && z1 <= 6.9f) return true;                     // its steps
        return false;
    };
    sampleRow(row, zs.front());
    for (size_t i = 0; i + 1 < zs.size(); i++){
        sampleRow(next, zs[i+1]);
        for (size_t j = 0; j + 1 < xs.size(); j++){
            if (covered(xs[j], xs[j+1], zs[i], zs[i+1])) continue;
            const auto& a = row[j]; const auto& b = row[j+1]; const auto& c = next[j+1]; const auto& d = next[j];
            const float x = (xs[j] + xs[j+1])*0.5f;
            if (zs[i] >= 34.f && std::fabs(x) < 1.6f){
                auto waterU = [](float z){ return (z - 34.f)*0.0095f; };
                const float v0 = 0.82f + (xs[j] + 1.6f)*0.05f, v1 = 0.82f + (xs[j+1] + 1.6f)*0.05f;
                mb.quadN(a.p,a.n,b.p,b.n,c.p,c.n,d.p,d.n, waterU(a.p.z),v0,waterU(b.p.z),v1,waterU(c.p.z),v1,waterU(d.p.z),v0,M_BACKDROP);
            } else {
                auto emit = [&](const LandPoint& p, const LandPoint& q, const LandPoint& r, const LandPoint& s){
                    mb.quadN(p.p,p.n,q.p,q.n,r.p,r.n,s.p,s.n,
                             p.paint.x,p.paint.y,q.paint.x,q.paint.y,r.paint.x,r.paint.y,s.paint.x,s.paint.y,M_TERRAIN);
                };
                if ((i+j)%2) emit(a,b,c,d); else emit(b,c,d,a);
            }
        }
        row.swap(next);
    }
    // Keep the parapet's collision line; give the weathered coping an irregular silhouette.
    mb.box({-9.f, CAMPS - 0.08f, 18.67f}, {9.f, CAMPS + 0.37f, 18.93f}, M_ROCK);
    for (int k = 0; k < 20; k++){
        float x = -8.55f + k*0.9f, n = rnd01(781u + k);
        mb.frustum({x, CAMPS - 0.07f, 18.8f}, 0.895f, 0.39f, 0.82f, 0.31f, 0.49f + n*0.09f, M_ROCK);
    }
    for (int k = 0; k <= 20; k++){
        float x = -9.f + k*0.9f, w = k == 0 || k == 20 ? 0.44f : 0.89f, n = rnd01(967u + k);
        if (k == 0) x += 0.225f;
        if (k == 20) x -= 0.225f;
        mb.frustum({x, CAMPS + 0.36f, 18.8f + (n - 0.5f)*0.04f}, w, 0.43f, w*0.88f, 0.33f, 0.23f + n*0.15f, M_ROCK);
    }
    r.col(-9.f, 18.5f, 9.f, 19.1f);
    r.col(-40.f, 19.0f, 40.f, 60.f); r.col(-40.f, -60.f, 40.f, -9.4f); r.col(-17.f, -60.f, -16.f, 60.f); r.col(16.f, -60.f, 17.f, 60.f);
    // stepping stones from the steps to the fire
    for (int k=0; k<CAMP_STONE_COUNT; ++k){
        V3 p=campStone(k); p.y=campH(p.x,p.z);
        const V2 r=campStoneSize(k);
        constexpr int sides=9;
        V3 toe[sides], top[sides];
        for (int i=0; i<sides; ++i){
            const float a=2*PI*i/sides, yaw=campStoneYaw(k);
            const float rough=.83f+.27f*rnd01(809u+11u*k+i);
            const V3 edge=M4::rotY(-yaw).dir({std::cos(a)*r.x*rough,0,std::sin(a)*r.y*rough});
            toe[i]=p+edge-UP*.035f;
            top[i]=p+edge*.84f+UP*(.030f+.018f*rnd01(1023u+k*13+i));
        }
        for (int i=0; i<sides; ++i){
            const int j=(i+1)%sides;
            const V3 ni=norm((top[i]-p)*2.f+UP*.78f), nj=norm((top[j]-p)*2.f+UP*.78f);
            mb.quadN(toe[i],ni,toe[j],nj,top[j],nj,top[i],ni,M_SANDSTONE);
            mb.vert(top[i],ni,0,0,M_SANDSTONE); mb.vert(top[j],nj,0,0,M_SANDSTONE);
            mb.vert(p+UP*.054f,UP,0,0,M_SANDSTONE);
        }
    }
    // the bonfire: a ring of stones, logs, a tripod and a pot
    for (int k = 0; k < 13; k++){ float a = k/13.f*6.2832f + 0.2f, rr = 0.76f + 0.08f*vnoise(k*2.7f, 1.f);
        boulder(mb, FIRE.x + std::cos(a)*rr, FIRE.z + std::sin(a)*rr, 0.22f + 0.10f*vnoise(k*1.3f, 5.f), (float)k); }
    T.clear(); T.cyl({0,0,0}, 0.56f, 0.012f, 18, M_EMBER); mb.add(T, M4::translate(FIRE + V3{0, 0.006f, 0}));
    // Small blackened coals break up the bed where the logs meet the ground.
    for (int i = 0; i < 10; i++){
        const float a = i*2.39996f, r = .39f+.20f*rnd01(1873u+i);
        const float x = FIRE.x+r*std::cos(a), z = FIRE.z+r*std::sin(a);
        const float s = .046f+.035f*rnd01(1931u+i);
        mb.frustum({x,campH(x,z)-.01f,z}, 1.8f*s,1.3f*s,s,.83f*s,.58f*s,M_IRON);
    }
    for (int tier=0; tier<3; ++tier){
        const bool across=tier==1;
        for (int i=-1; i<=1; i+=2){
            const float h=.069f+tier*.091f, a=.46f-tier*.062f, s=i*(.158f-tier*.016f);
            const V3 p=across ? V3{s,h,-a} : V3{-a,h,s};
            const V3 q=across ? V3{s+.045f,h+.025f,a} : V3{a,h+.026f,s-.06f};
            rod(mb,FIRE+p,FIRE+q,.067f-tier*.005f,M_BARK,12);
        }
    }
    for (int k = 0; k < 3; k++){ float a = k*2.094f + 0.5f; rod(mb, FIRE + V3{std::cos(a)*1.1f, 0.f, std::sin(a)*1.1f}, FIRE + V3{0, 2.1f, 0}, 0.014f, M_IRON); }
    rod(mb, FIRE + V3{0, 2.1f, 0}, FIRE + V3{0, 1.45f, 0}, 0.008f, M_IRON);
    mb.lathe(FIRE + V3{0, 1.15f, 0}, POT, NP(POT), 16, M_IRON);
    r.col(FIRE.x - 1.0f, FIRE.z - 1.0f, FIRE.x + 1.0f, FIRE.z + 1.0f);
    r.inter(FIRE.x - 1.1f, CAMPS, FIRE.z - 1.1f, FIRE.x + 1.1f, CAMPS + 2.2f, FIRE.z + 1.1f, AC_CURATOR, 1, "<b>E</b> &nbsp;·&nbsp; The fire — speak with the Curator");
    // Dead-tree POSITION data: the trunk runs along local X (4.048 m), with no natural/front Z axis.
    auto logSeat = [&](float x,float z,float yaw,float height,int id){
        const float y = campH(x,z);
        const V3 base{x,y-.034f,z};
        r.inst(MD_FALLEN_LOG,base,yaw,height,0,-1,V3{1,1,1},false);
        const float a = yaw*PI/180.f, s = std::fabs(std::sin(a)), c = std::fabs(std::cos(a));
        const float half = height*1.926f, width = height*.502f, rx = half*c+width*s, rz = half*s+width*c;
        r.col(x-rx,z-rz,x+rx,z+rz);
        const M4 turn = M4::rotY(a);
        const float side = dot(FIRE-base,turn.dir({0,0,1})) < 0.f ? -1.f : 1.f;
        const V3 eye = base+turn.dir({height*.28f,.785f+height*.89f,side*height*.19f});
        const V3 gaze = FIRE+UP*.75f-eye;
        const int action = r.seat(eye,std::atan2(gaze.x,-gaze.z)*180.f/PI,id,
                                  std::atan2(gaze.y,std::hypot(gaze.x,gaze.z)));
        r.inter(x-rx,y-.03f,z-rz,x+rx,y+height+.10f,z+rz,AC_CUSTOM,action,"<b>E</b> &nbsp;·&nbsp; Sit by the fire");
    };
    logSeat(-3.05f,14.85f,-35.f,.38f,5);
    logSeat(.42f,13.50f,-77.f,.40f,6);
    logSeat(-1.34f,15.55f,6.f,.39f,7);
    buildCampStudy(mb);
    // the tents
    tent(mb, {-7.0f, campH(-7.f, 15.5f), 15.5f}, 2.6f, 3.0f, 2.1f, 15.f);
    tent(mb, {6.8f, campH(6.8f, 15.2f), 15.2f}, 2.4f, 2.8f, 2.0f, -20.f);
    // the lean-to with the phonograph
    V3 lt{5.4f, campH(5.4f, 11.3f), 11.3f};
    for (auto p : {V3{-1.1f,0,-0.8f}, V3{1.1f,0,-0.8f}, V3{-1.1f,0,0.8f}, V3{1.1f,0,0.8f}}) mb.cyl(lt + p, 0.05f, p.z < 0.f ? 2.3f : 1.9f, 8, M_PLANKS);
    mb.quad(lt + V3{-1.3f, 2.3f, -1.0f}, lt + V3{1.3f, 2.3f, -1.0f}, lt + V3{1.3f, 1.9f, 1.0f}, lt + V3{-1.3f, 1.9f, 1.0f}, {0,1,0}, 0,0,2.f,2.f, M_CANVAS);
    mb.quad(lt + V3{-1.2f, 0.f, -0.85f}, lt + V3{1.2f, 0.f, -0.85f}, lt + V3{1.2f, 2.3f, -0.95f}, lt + V3{-1.2f, 2.3f, -0.95f}, {0,0,1}, 0,0,2.f,3.f, M_CANVAS);
    mb.box(lt + V3{-0.7f, 0.72f, -0.55f}, lt + V3{0.7f, 0.78f, 0.15f}, M_PLANKS_BROWN);
    for (auto p : {V3{-0.6f,0,-0.45f}, V3{0.6f,0,-0.45f}, V3{-0.6f,0,0.05f}, V3{0.6f,0,0.05f}}) mb.box(lt + p + V3{-0.04f,0,-0.04f}, lt + p + V3{0.04f, 0.72f, 0.04f}, M_PLANKS_BROWN);
    const V3 player = lt+V3{-.18f,.78f,-.12f};
    gramophone(mb,player,-30.f);
    r.inter(player.x-.29f,player.y-.04f,player.z-.29f,player.x+.32f,player.y+.65f,player.z+.50f,
            AC_PHONOGRAPH,0,"<b>E</b> &nbsp;·&nbsp; Gramophone — play or pause lo-fi");
    labelStand(mb, lt + V3{0.9f, 0.f, 0.6f}, -150.f, "phonograph");
    r.col(lt.x - 0.8f, lt.z - 0.6f, lt.x + 0.8f, lt.z + 0.2f);
    // the lantern hangs off a bracket on the front-right post, clear of the roof: under it, its dark top read as a hole in the sky
    rod(mb, lt + V3{1.1f, 1.62f, 0.8f}, lt + V3{1.5f, 1.66f, 1.12f}, 0.012f, M_IRON, 6);
    r.inst(MD_LANTERN, lt + V3{1.5f, 1.2f, 1.12f}, 0.f, 0.46f, 0, -1, V3(1.f,1.f,1.f), false); g_lanternGlows.push_back(lt + V3{1.5f, 1.3f, 1.12f});
    // stores: crates, barrels, and the woodpile
    float gy = campH(-9.0f, 12.5f);
    crate(mb, {-9.0f, gy, 12.5f}, 0.62f, 10.f); crate(mb, {-8.3f, gy, 12.9f}, 0.5f, -20.f); crate(mb, {-9.0f, gy + 0.62f, 12.5f}, 0.46f, 35.f);
    r.inst(MD_WINE_BARREL, {-7.6f, campH(-7.6f,12.f)-.015f, 12.f}, 36.f, .84f);
    r.inst(MD_WINE_BARREL, {-8.18f, campH(-8.18f,11.44f)-.015f, 11.44f}, -58.f, .68f);
    for (auto log : {V3{-5.15f,.30f,13.03f}, V3{-5.23f,.26f,13.46f}, V3{-5.17f,.28f,13.91f}}){
        const float y = campH(log.x,log.z) - .035f;
        r.inst(MD_FALLEN_LOG,{log.x,y,log.z},2.f+(log.z-13.4f)*29.f,log.y,0,-1,V3{1,1,1},false);
    }
    r.col(-5.76f,12.86f,-4.53f,14.14f);
    // lantern posts
    for (float x : {-4.6f, 4.6f}){ V3 l = lanternPost(mb, {x, campH(x, 10.5f), 10.5f}, 2.3f, x > 0.f ? -0.35f : 0.35f); r.inst(MD_LANTERN, l, 0.f, 0.46f, 0, -1, V3(1.f,1.f,1.f), false); g_lanternGlows.push_back(l + V3{0, 0.1f, 0}); }
    // The smaller lantern is off the stone path; its light catches the operator above fire height.
    const V3 keyBase = campKeyBase();
    const V3 key = lanternPost(mb,keyBase,campKeyHeight,campKeyArm);
    mb.cyl(keyBase-UP*.012f,.064f,.152f,10,M_IRON);
    r.inst(MD_LANTERN,key,0.f,.40f,0,-1,{1,1,1},false);
    g_lanternGlows.push_back(key+UP*.09f);
    // The expedition's flag marks a nearby place to rest.
    V3 fp{-4.3f, campH(-4.3f, 14.2f), 14.2f};
    mb.cyl(fp, 0.03f, 3.6f, 8, M_PLANKS); mb.lathe(fp + V3{0, 3.6f, 0}, FINIAL, NP(FINIAL), 8, M_BRASS);
    r.col(fp.x - 0.08f, fp.z - 0.08f, fp.x + 0.08f, fp.z + 0.08f);
    campBedroll(mb,r,BEDROLL_X,BEDROLL_Z);
    labelStand(mb, fp + V3{0.6f, 0.f, 0.5f}, -140.f, "flag");
    for (auto b : {V3{-7.5f, 0, 18.0f}, V3{7.8f, 0, 17.6f}, V3{-12.8f, 0, 8.2f}, V3{12.8f, 0, 8.4f}, V3{-13.2f, 0, 15.0f}, V3{13.4f, 0, 14.4f}})
        boulder(mb, b.x, b.z, 0.9f + 0.4f*vnoise(b.x, b.z), b.x);
    // the night blossoms, in clusters; their positions feed the sprites drawn every frame
    g_blossoms.clear();
    auto cluster = [&](float cx, float cz, int n, uint32_t seed){
        for (int k = 0; k < n; k++){ float a = rnd01(seed + (uint32_t)k*3u)*6.2832f, rad = 0.4f + 2.2f*std::sqrt(rnd01(seed + (uint32_t)k*3u + 1u));
            float x = cx + std::cos(a)*rad, z = cz + std::sin(a)*rad;
            g_blossoms.push_back(V3{x, campH(x, z) + 0.16f + 0.12f*rnd01(seed + (uint32_t)k*3u + 2u), z}); } };
    cluster(-7.0f, 16.5f, 18, 11u); cluster(6.8f, 16.0f, 18, 23u); cluster(-9.5f, 7.6f, 10, 37u); cluster(9.0f, 7.6f, 10, 41u);
    cluster(-3.0f, 17.5f, 8, 53u); cluster(3.2f, 17.2f, 8, 67u); cluster(-11.5f, 12.f, 7, 71u); cluster(11.5f, 12.f, 7, 83u);
    // Low-detail evergreens rooted in the valley make the scale of the drop legible.
    for (uint32_t i = 0; i < 134u; i++){
        uint32_t s = 16249u + i*5u;
        float x = mixf(-67.f, 67.f, rnd01(s)), z = mixf(33.f, 102.f, rnd01(s + 1u));
        if (std::fabs(x - campRiverX(z)) < 4.f || vnoise(x*0.11f, z*0.085f) < 0.46f) continue;
        float h = mixf(1.9f, 5.3f, rnd01(s + 2u)), w = h*0.17f, u = rnd01(s + 3u);
        // The floor is decimated out here; bury the skirting through its interpolated surface.
        V3 b{x, campH(x,z) - 1.02f, z}, upper = b + UP*(h*0.62f);
        for (int k = 0; k < 5; k++){
            float a = k*(2.f*PI/5.f), an = (k + 1)*(2.f*PI/5.f);
            V3 d{std::cos(a),0.f,std::sin(a)}, e{std::cos(an),0.f,std::sin(an)};
            mb.quadN(b + d*(w*0.45f),d,b + e*(w*0.45f),e,b + e*w + UP*(h*0.29f),e,b + d*w + UP*(h*0.29f),d,
                u,0.63f,u,0.63f,u,0.68f,u,0.68f,M_BACKDROP);
            mb.quadN(b + d*w + UP*(h*0.29f),d,b + e*w + UP*(h*0.29f),e,upper + e*(w*0.58f),e,upper + d*(w*0.58f),d,
                u,0.68f,u,0.68f,u,0.72f,u,0.72f,M_BACKDROP);
            mb.vert(upper + d*(w*0.58f),d,u,0.72f,M_BACKDROP);
            mb.vert(upper + e*(w*0.58f),e,u,0.72f,M_BACKDROP);
            mb.vert(b + UP*h,UP,u,0.77f,M_BACKDROP);
        }
    }
    // Each range has its own depth and sloping shoulders. Opaque faces no longer fight on a shared ring.
    constexpr int segments = 192;
    constexpr float radii[] = {83.f, 121.f, 177.f}, heights[] = {1.6f, 12.f, 24.f};
    struct RidgePoint { V3 foot, shoulder, crest; };
    for (int layer = 0; layer < 3; layer++){
        auto ridgePoint = [&](int i){
            float a = (i%segments)*(2.f*PI/segments);
            V3 d{std::sin(a), 0.f, std::cos(a)}, center{0.f,0.f,8.f};
            float s = 14.f + layer*13.f;
            float broad = vnoise(d.x*6.5f + s, d.z*6.5f + s);
            float faults = vnoise(d.x*17.f + s, d.z*17.f - s);
            float crest = heights[layer] + 17.f*(broad - 0.46f) + 9.f*(1.f - std::fabs(2.f*faults - 1.f));
            crest += (layer == 0 ? 2.8f : 1.8f)*(vnoise(d.x*49.f + s, d.z*49.f + s) - 0.5f);
            float rad = radii[layer] + 12.f*(broad - 0.5f);
            return RidgePoint{center + d*(rad - 15.f) - UP*(layer == 0 ? 34.f : 54.f),
                center + d*(rad - 5.f - 4.f*faults) + UP*(crest*0.53f - 12.f - 7.f*faults),
                center + d*rad + UP*crest};
        };
        RidgePoint a = ridgePoint(0);
        float v0 = (layer + 0.06f)*0.2f, v1 = (layer + 0.46f)*0.2f, v2 = (layer + 0.94f)*0.2f;
        for (int i = 0; i < segments; i++){
            RidgePoint b = ridgePoint(i + 1);
            float u0 = i/float(segments), u1 = (i + 1)/float(segments);
            mb.quad(a.foot,b.foot,b.shoulder,a.shoulder,UP,u0,v0,u1,v1,M_BACKDROP);
            mb.quad(a.shoulder,b.shoulder,b.crest,a.crest,UP,u0,v1,u1,v2,M_BACKDROP);
            a = b;
        }
    }
    // the sky dome
    mb.sphere({0, 0, 10}, 220.f, 24, 36, M_SKY);
}

// ================================================================================ build
// Irregular, overlapping foliage sprays. LODs share the same crown envelope and branch tips.
static void crown(MeshBuilder& mesh, V3 p, V3 lean, float h, float w, uint32_t seed, int sides, int mat){
    constexpr float shape[] = {.25f,.91f,1.f,.72f,.45f,.23f};
    constexpr int rings = NP(shape);
    const float turn = rnd01(seed)*2.f*PI;
    V3 pos[rings][12], normals[rings][12];
    for (int i = 0; i < rings; ++i) for (int j = 0; j < sides; ++j){
        const float t = i/float(rings), a = turn + 2.f*PI*j/sides + .12f*i;
        const V3 dir{std::cos(a),0,std::sin(a)};
        const float rib = .87f + .13f*std::cos(5.f*a + i*.8f) + .17f*rnd01(seed+i*23+j*7+1);
        pos[i][j] = p+lean*t+dir*(w*shape[i]*rib)+UP*(h*(t+.07f*(rib-1.f)));
        normals[i][j] = norm(dir+UP*(i < 2 ? -.4f : .45f));
    }
    for (int j = 0; j < sides; ++j){
        const int k = (j+1)%sides;
        const float u = j/float(sides), v = (j+1)/float(sides);
        mesh.tri(p+UP*(h*.035f),pos[0][j],pos[0][k],-UP,mat);
        for (int i = 0; i < rings-1; ++i){
            const float s = i/float(rings), t = (i+1)/float(rings);
            mesh.quadN(pos[i][j],normals[i][j],pos[i][k],normals[i][k],pos[i+1][k],normals[i+1][k],
                       pos[i+1][j],normals[i+1][j],u,s,v,s,v,t,u,t,mat);
        }
        mesh.vert(pos[rings-1][j],normals[rings-1][j],u,(rings-1.f)/rings,mat);
        mesh.vert(pos[rings-1][k],normals[rings-1][k],v,(rings-1.f)/rings,mat);
        mesh.vert(p+lean+UP*h,UP,(u+v)*.5f,1.f,mat);
    }
}

static void cypress(DetailGroup& d, V3 p, float h, float w, uint32_t seed, bool display){
    const V3 lean{(rnd01(seed)-.5f)*w,0,(rnd01(seed+1)-.5f)*w};
    const V3 base = p+UP*(.08f*h);
    d.center = p+UP*(h*.42f); d.switchDistance = 18.f; d.fadeWidth = 6.f;
    static const V2 proxy[] = {{0,0},{.21f,0},{.74f,.20f},{.79f,.38f},{.52f,.68f},{0,1.f}};
    V2 profile[NP(proxy)];
    for (int i = 0; i < NP(proxy); ++i) profile[i] = {proxy[i].x*w,proxy[i].y*h*.92f};
    d.shadow.cyl(p,w*.10f,.24f*h,5,M_BARK,false);
    d.shadow.lathe(base,profile,NP(profile),6,M_CYPRESS);
    if (!display) return;
    d.near.cyl(p,w*.11f,.32f*h,9,M_BARK,false);
    d.far.cyl(p,w*.11f,.27f*h,5,M_BARK,false);
    crown(d.near,base,lean,.92f*h,.73f*w,seed,10,M_CYPRESS);
    crown(d.far,base,lean,.92f*h,.80f*w,seed,7,M_CYPRESS);
    for (int i = 0; i < 16; ++i){
        const float t = i/16.f, a = 2.39996f*i+rnd01(seed+2)*2.f*PI;
        const V3 out{std::cos(a),0,std::sin(a)}, across{-out.z,0,out.x};
        const V3 b = base+UP*(h*(.04f+.67f*t))+out*(w*(.36f-.19f*t))+lean*t;
        const V3 tip = out*(w*(.62f-.39f*t));
        const float lift = h*(.32f-.16f*t), radius = w*(.31f-.20f*t);
        crown(d.near,b,tip,lift,radius,seed+i*107u+193u,6,M_CYPRESS);
        if (i%2 == 0) crown(d.far,b,tip,lift,radius,seed+i*107u+193u,4,M_CYPRESS);
        for (float side : {-1.f,1.f}){
            const V3 twig = b+tip*.75f+UP*(lift*.39f)+across*(radius*.47f*side);
            crown(d.near,twig,tip*.38f+across*(radius*.64f*side),lift*.45f,radius*.46f,
                  seed+i*71u+(side > 0.f ? 7u : 39u),4,M_CYPRESS);
        }
    }
}

void build_camp_details(std::vector<DetailGroup>& groups, DetailPass pass){
    const bool display = pass == DetailPass::Display;
    uint32_t seed = 347u;
    for (V3 p : {V3{-9.6f,0,5.8f}, V3{9.6f,0,5.8f}, V3{-12.5f,0,11.f}, V3{12.5f,0,11.5f}, V3{-8.5f,0,18.2f}, V3{9.f,0,17.8f},
                 V3{-17.8f,0,4.3f}, V3{-20.1f,0,14.8f}, V3{17.6f,0,6.5f}, V3{19.2f,0,15.7f}}){
        p.y = campH(p.x,p.z)-.09f;
        cypress(groups.emplace_back(),p,4.9f+1.85f*rnd01(seed),.83f+.34f*rnd01(seed+1),seed,display);
        seed += 401u;
    }
    if (!display) return;
    // Keep fine meshes out of dynamic-light shadow cache rebuilds. The bake still sees the authored models.
    for (const Prop& p : theWorld().props){
        if (p.model != MD_FALLEN_LOG && p.model != MD_WINE_BARREL) continue;
        DetailGroup& d = groups.emplace_back();
        if (p.model == MD_WINE_BARREL){
            const V2 profile[] = {{0,0},{.33f*p.h,0},{.42f*p.h,.44f*p.h},{.33f*p.h,p.h},{0,p.h}};
            d.shadow.lathe(p.pos,profile,NP(profile),9,M_PLANKS_BROWN);
        } else {
            const float yaw = p.yaw*PI/180.f;
            const V3 a{std::cos(yaw)*1.80f*p.h,0,-std::sin(yaw)*1.80f*p.h};
            const V3 c = p.pos+UP*(.46f*p.h);
            rod(d.shadow,c-a,c+a,.40f*p.h,M_BARK,6);
        }
    }
    // Meadow shoulders in independent 4 m cells. Far cells keep the broad blades and lose the fine ones.
    // The paint mask carries the meadow into the distance; grass doesn't need a hard depth caster.
    constexpr int nx = 98, nz = 56, tile = 12;
    for (int tz = 0; tz < nz; tz += tile) for (int tx = 0; tx < nx; tx += tile){
        DetailGroup d{};
        d.center = {-16.5f+.337f*(tx+tile*.5f),CAMPS,.58f+.337f*(tz+tile*.5f)};
        d.switchDistance = 10.f; d.fadeWidth = 6.f;
        for (int iz = tz; iz < std::min(nz,tz+tile); ++iz) for (int ix = tx; ix < std::min(nx,tx+tile); ++ix){
            const uint32_t s = 7907u+(iz*nx+ix)*73u;
            const float x = -16.5f+.337f*(ix+rnd01(s)), z = .58f+.337f*(iz+rnd01(s+1));
            if (z >= 18.35f || inHouse(x,z,.9f) || (z < 6.7f && std::fabs(x) < 7.f) || shelteredClearing(x,z)) continue;
            if (z > 10.f && z < 16.9f && (std::fabs(x+7.6f) < 2.6f || std::fabs(x-6.8f) < 2.5f)) continue;
            if (std::fabs(x-BEDROLL_X) < .57f && std::fabs(z-BEDROLL_Z) < 1.08f) continue;
            const float dx = x-HOLIDAY_X, dz = z-HOLIDAY_Z;
            if (dx*dx+dz*dz < 1.55f || campPaint(x,z).x < .36f) continue;
            const float patch = vnoise(x*.49f+2.f,z*.40f);
            if (rnd01(s+2) > smoothf(.15f,.57f,patch)*.95f) continue;
            const float size = .65f+.55f*rnd01(s+3)+.21f*patch;
            const V3 root{x,campH(x,z)-.024f,z};
            const int blades = 5+(int)(rnd01(s+4)*4.f);
            for (int k = 0; k < blades; ++k){
                const uint32_t b = s+5u+k*8u;
                const float a = 2.f*PI*rnd01(b), w = (.008f+.013f*rnd01(b+1))*size;
                const float h = (.11f+.27f*rnd01(b+2))*size, reach = (.05f+.18f*rnd01(b+3))*size;
                const V3 out{std::cos(a),0,std::sin(a)}, across{-out.z,0,out.x};
                const V3 p = root+out*(.08f*rnd01(b+4)), mid = p+out*(reach*.32f)+UP*(h*.62f);
                const V3 tip = p+out*reach+UP*h, n = norm(out*.56f+UP*.83f), nt = norm(out*.27f+UP*.96f);
                const float u = .07f+.86f*rnd01(b+5);
                d.near.quadN(p-across*w,n,p+across*w,n,mid+across*(w*.64f),nt,mid-across*(w*.64f),nt,
                             u,0,u,0,u,.62f,u,.62f,M_CAMP_BLADES);
                d.near.vert(mid-across*(w*.64f),nt,u,.62f,M_CAMP_BLADES);
                d.near.vert(mid+across*(w*.64f),nt,u,.62f,M_CAMP_BLADES);
                d.near.vert(tip,nt,u,1.f,M_CAMP_BLADES);
                if (k < 2 && rnd01(s+72) < .76f){
                    d.far.vert(p-across*(w*1.35f),n,u,0,M_CAMP_BLADES);
                    d.far.vert(p+across*(w*1.35f),n,u,0,M_CAMP_BLADES);
                    d.far.vert(tip,nt,u,1.f,M_CAMP_BLADES);
                }
            }
        }
        if (!d.near.v.empty()) groups.push_back(std::move(d));
    }
}

static void firSpray(MeshBuilder& mb, V3 root, V3 tip, V3 across, float width, float depth, int mat){
    const V3 shoulder = root+(tip-root)*.54f;
    const V3 ridge = shoulder+UP*depth, keel = shoulder-UP*(depth*.56f);
    const V3 a = shoulder+across*width, b = shoulder-across*width;
    auto face = [&](V3 p, V3 q, V3 r, float side){
        V3 n = norm(cross(q-p,r-p));
        mb.tri(p,q,r,n.y*side < 0.f ? -n : n,mat);
    };
    face(root,a,ridge,1); face(root,ridge,b,1);
    face(ridge,a,tip,1); face(ridge,tip,b,1);
    face(root,keel,a,-1); face(root,b,keel,-1);
    face(keel,tip,a,-1); face(keel,b,tip,-1);
}

static void buildHoliday(MeshBuilder& mb){
    const V3 base{HOLIDAY_X,campH(HOLIDAY_X,HOLIDAY_Z)-.025f,HOLIDAY_Z};
    constexpr float height = 3.12f;
    Room{}.col(base.x-.39f,base.z-.39f,base.x+.39f,base.z+.39f);
    mb.cyl(base,.095f,height*.90f,10,M_BARK,false);
    crown(mb,base+UP*.34f,{.02f,0,-.035f},height-.34f,.65f,975u,10,M_CYPRESS);
    for (int i = 0; i < 53; ++i){
        const uint32_t s = 12493u+i*11u;
        const float h = (i+.65f*rnd01(s))/53.f, a = i*2.39996f+.29f*rnd01(s+1);
        const float reach = (1.22f*(1.f-h)+.06f)*(.84f+.23f*rnd01(s+2));
        const V3 out{std::cos(a),0,std::sin(a)}, across{-out.z,0,out.x};
        const V3 root = base+UP*(.43f+2.54f*h), tip = root+out*reach-UP*(.095f*reach);
        firSpray(mb,root,tip,across,reach*.24f,reach*.14f,M_CYPRESS);
        for (int k = 0; k < 3; ++k) for (float side : {-1.f,1.f}){
            const V3 p = root+(tip-root)*(.25f+.18f*k);
            const V3 q = p+out*(reach*(.42f-.075f*k))+across*(reach*(.28f-.06f*k)*side)-UP*(reach*.06f);
            firSpray(mb,p,q,across,reach*.084f,reach*.074f,M_CYPRESS);
        }
        if (i%4 == 2){
            const V3 dust = root+out*(reach*.34f)+UP*(reach*.12f);
            firSpray(mb,dust,dust+out*(reach*.51f)-UP*(reach*.11f),across,reach*.116f,reach*.037f,M_HOLIDAY_POWDER);
        }
        if (i%2 == 0){
            const float r = .043f+.022f*rnd01(s+4);
            const V3 c = tip-out*(reach*.06f)-UP*(r+.037f);
            mb.sphere(c,r,6,9,i%4 == 0 ? M_HOLIDAY_RED : M_BRASS);
            mb.cyl(c+UP*(r*.87f),.012f,.018f,6,M_BRASS);
            rod(mb,c+UP*(r+.012f),c+UP*(r+.042f),.0025f,M_BRASS,4);
        }
        for (float side : {-1.f,1.f}){
            const V3 bulb = root+out*(reach*(.78f-.08f*side))+across*(reach*.134f*side)+UP*(reach*.055f+.012f);
            mb.sphere(bulb,.017f,4,6,M_HOLIDAY_BULB);
        }
    }
    const V3 center = base+UP*(height+.17f);
    rod(mb,base+UP*(height-.10f),center,.017f,M_BRASS,8);
    auto point = [&](int j){
        const float a = j*PI*.2f, r = j%2 == 0 ? .216f : .092f;
        return center+V3{r*std::sin(a),r*std::cos(a),0};
    };
    for (int k = 0; k < 10; ++k){
        const V3 a = point(k), b = point((k+1)%10);
        for (float side : {-1.f,1.f}){
            const V3 peak = center+V3{0,0,.048f*side};
            V3 n = norm(cross(a-peak,b-peak));
            mb.tri(peak,a,b,n*(n.z*side > 0.f ? 1.f : -1.f),M_BRASS);
        }
    }
}

void build_static(MeshBuilder& mb){
    theWorld().cols.clear(); theWorld().inters.clear(); theWorld().props.clear(); theWorld().seats.clear(); g_house.candles.clear(); theWorld().nlights = 0;
    g_sconces.clear(); g_spines.clear(); g_lanternGlows.clear(); g_blossoms.clear();
    // tints: spines 0–5, gold 6, slate 7, then the pigment jars 8–14
    matSetTint(M_TINT_0, V3{0.30f, 0.06f, 0.07f}); matSetTint(M_TINT_1, V3{0.06f, 0.08f, 0.20f}); matSetTint(M_TINT_2, V3{0.05f, 0.14f, 0.09f});
    matSetTint(M_TINT_3, V3{0.30f, 0.09f, 0.05f}); matSetTint(M_TINT_4, V3{0.20f, 0.12f, 0.05f}); matSetTint(M_TINT_5, V3{0.07f, 0.07f, 0.08f});
    matSetTint(M_TINT_6, V3{0.70f, 0.52f, 0.16f}); matSetTint(M_TINT_7, V3{0.30f, 0.34f, 0.48f});
    matSetTint(M_TINT_8, V3{0.55f, 0.22f, 0.08f}); matSetTint(M_TINT_9, V3{0.42f, 0.06f, 0.14f}); matSetTint(M_TINT_10, V3{0.60f, 0.06f, 0.08f});
    matSetTint(M_TINT_11, V3{0.32f, 0.12f, 0.48f}); matSetTint(M_TINT_12, V3{0.16f, 0.28f, 0.52f}); matSetTint(M_TINT_13, V3{0.30f, 0.52f, 0.12f}); matSetTint(M_TINT_14, V3{0.10f, 0.36f, 0.80f});
    mb.reserve(600000);
    // floors
    // Outer wall faces continue past grade; footing sides behind them are not render surfaces.
    mb.boxFaces({FX0-WT,-.69f,FZ0-WT}, {FX1+WT,-.026f,EZ1}, M_SANDSTONE, 16 | 32);
    mb.boxFaces({SX0-.3f,-.70f,SZ0-.3f}, {SX1+.3f,-.020f,SZ1+.3f}, M_SANDSTONE, 16 | 32);
    mb.boxFaces({AX0-.3f,-.71f,AZ0-.3f}, {AX1+.3f,-.021f,AZ1+.3f}, M_SANDSTONE, 16 | 32);
    mb.boxFaces({LX0-.3f,-.72f,LZ0-.3f}, {LX1+.3f,-.023f,FZ0-WT}, M_SANDSTONE, 16 | 32);
    mb.box({FX0 - 0.2f, -0.2f, FZ0 - 0.3f}, {FX1 + 0.2f, 0.f, FZ1 + 0.2f}, M_WALNUT_DARK);
    for (int ix = -4; ix < 4; ix++) for (int iz = -3; iz < 3; iz++){
        float g = 0.008f; int mat = ((ix + iz) % 2 == 0) ? M_MARBLE_W : M_MARBLE_STAR;
        mb.quad({(float)ix + g, 0.004f, (float)iz + g}, {(float)ix + 1.f - g, 0.004f, (float)iz + g}, {(float)ix + 1.f - g, 0.004f, (float)iz + 1.f - g}, {(float)ix + g, 0.004f, (float)iz + 1.f - g}, UP, 0,0,1,1, mat);
    }
    mb.quad({-0.7f, 0.016f, FZ0}, {0.7f, 0.016f, FZ0}, {0.7f, 0.016f, FZ1}, {-0.7f, 0.016f, FZ1}, UP, 0,0,1,1, M_RUNNER);
    mb.box({SX0, -0.2f, SZ0}, {SX1, 0.f, SZ1}, M_PARQUET);
    mb.quad({SX0 + 1.0f, 0.012f, SZ0 + 0.9f}, {SX1 - 1.0f, 0.012f, SZ0 + 0.9f}, {SX1 - 1.0f, 0.012f, SZ1 - 0.6f}, {SX0 + 1.0f, 0.012f, SZ1 - 0.6f}, UP, 0,0,1,1, M_RUG);
    mb.box({AX0, -0.2f, AZ0}, {AX1, 0.f, AZ1}, M_WOOD_FLOOR);
    mb.box({LX0, -0.2f, LZ0}, {LX1, 0.f, LZ1}, M_PARQUET);
    mb.quad({-1.3f, 0.012f, LZ0 + 1.02f}, {1.3f, 0.012f, LZ0 + 1.02f}, {1.3f, 0.012f, LZ1 - 0.98f}, {-1.3f, 0.012f, LZ1 - 0.98f}, UP, 0,0,1,1, M_RUG);   // centred on the stand at z -5.6
    mb.quad({-3.45f, 0.012f, 0.35f}, {-.98f, 0.012f, 0.35f}, {-.98f, 0.012f, 2.65f}, {-3.45f, 0.012f, 2.65f}, UP, 0,0,1,1, M_RUG);
    buildFoyer(mb);
    buildSalon(mb);
    buildAtelier(mb);
    buildLibrary(mb);
    buildExterior(mb);
    buildCamp(mb);
    buildHoliday(mb);
    // ---------------------------------------------------------------- the rig
    const auto light = [](V3 position, V3 colour, float radius, float intensity, bool flicker,
                          bool dynamic, int shadow_slot, const char* name,
                          bool directional = false, V3 direction = V3{0, -1, 0}) {
        return dessendre::add_light(theWorld(), Light{
            .pos = position, .col = colour, .radius = radius, .intensity = intensity,
            .flicker = flicker, .dynamic = dynamic, .shadow = shadow_slot,
            .directional = directional, .dir = direction,
            .sideways = std::string_view{name} == "hearth", .name = name,
        }).value_or(-1);
    };
    const V3 WARM{1.f, 0.72f, 0.42f}, CANDLE{1.f, 0.80f, 0.52f};
    light(g_hearthPos, V3{1.f, 0.55f, 0.25f}, 4.5f, 2.3f, true, true, 0, "hearth");                   // 0
    light({0, 3.25f, 0}, V3{1.f, 0.84f, 0.58f}, 4.6f, 1.9f, true, true, 1, "chandelier");            // 1
    light(g_firePos, V3{1.f, 0.62f, 0.30f}, 5.5f, 2.6f, true, true, 2, "campfire");                  // 2
    light({0, 0, 0}, V3{0.50f, 0.62f, 1.f}, 1.f, 0.6f, false, true, 3, "moon", true, g_moonDir);   // 3: the cool fill of the camp's shadows, and the pools on the foyer's floor
    light({g_orreryC.x, g_orreryC.y - 0.15f, g_orreryC.z}, V3{0.45f, 0.72f, 1.f}, 1.7f, 1.1f, false, true, -1, "orrery"); // 4
    g_house.candleLight = light({-3.35f, 1.15f, -2.75f}, CANDLE, 2.2f, 0.f, true, true, -1, "candle"); // 5: lit by the visitor
    for (float dx : {-0.088f, 0.f, 0.088f}) g_house.candles.push_back({V3{-3.35f + dx, 0.94f, -2.75f}, false, g_house.candleLight});   // the three wicks of the small stand, each with its flame
    light({-3.5f, 2.95f, 0.6f}, WARM, 3.0f, 2.8f, true, false, -1, "sconce foyer breast n");        // 6
    light({-3.5f, 2.95f, 2.4f}, WARM, 3.0f, 2.8f, true, false, -1, "sconce foyer breast s");        // 7
    light({3.95f, 2.95f, -1.75f}, WARM, 3.0f, 2.8f, true, false, -1, "sconce foyer east n");        // 8
    light({3.95f, 2.95f, 1.75f}, WARM, 3.0f, 2.8f, true, false, -1, "sconce foyer east s");         // 9
    light({-2.85f, 1.05f, -2.75f}, CANDLE, 2.0f, 0.9f, true, false, -1, "hall table candle");        // 10
    light(PIANO_CANDLE+V3{0,.25f,.23f}, CANDLE, 2.1f, 1.45f, true, false, -1, "piano candle");            // 11
    light({1.95f, 1.25f, 2.75f}, CANDLE, 2.2f, 1.8f, true, false, -1, "curator's lamp");            // 12
    float scx = (SX0 + SX1)*0.5f;
    light({scx, 2.25f, 0.f}, V3{1.f, 0.84f, 0.58f}, 3.5f, 2.4f, true, false, -1, "salon chandelier"); // 13
    light({-8.55f, 2.15f, SZ0 + 0.25f}, V3{1.f, 0.86f, 0.62f}, 1.6f, 1.5f, false, false, -1, "picture light w"); // 14
    light({-7.25f, 2.15f, SZ0 + 0.25f}, V3{1.f, 0.86f, 0.62f}, 1.6f, 1.5f, false, false, -1, "picture light m"); // 15
    light({-5.95f, 2.15f, SZ0 + 0.25f}, V3{1.f, 0.86f, 0.62f}, 1.6f, 1.5f, false, false, -1, "picture light e"); // 16
    light({SX1 + 0.25f, 2.6f, 0.3f}, WARM, 2.6f, 1.8f, true, false, -1, "salon sconce n");          // 17
    light({SX1 + 0.25f, 2.6f, 1.9f}, WARM, 2.6f, 1.8f, true, false, -1, "salon sconce s");          // 18
    light({7.50f,1.44f,2.03f}, V3{1.f,0.90f,0.66f}, 3.0f, 2.8f, false, false, -1, "bench lamp"); // 19
    light({5.91f,1.13f,2.14f}, CANDLE, 1.9f, 2.0f, true, false, -1, "easel candle");                 // 20
    light({AX0 + 0.25f, 2.7f, 1.6f}, WARM, 2.6f, 2.6f, true, false, -1, "atelier sconce");          // 21
    light({0, 2.0f, -5.6f}, CANDLE, 2.8f, 2.6f, true, false, -1, "library pendant");                 // 22
    light({-1.1f, 1.10f, -3.79f}, CANDLE, 2.0f, 1.6f, true, false, -1, "library lamp");              // 23
    // The step lanterns rake across the stair; the pendant holds the door as the primary read.
    light({-1.8f,1.80f,5.7f}, V3{1.f,.78f,.51f}, 2.55f, 1.35f, true, false, -1, "terrace lantern w");
    light({1.8f,1.80f,5.7f}, WARM, 2.6f, 1.65f, true, false, -1, "terrace lantern e");
    light({0,2.90f,4.12f}, V3{1.f,.83f,.58f}, 2.9f, 2.0f, true, false, -1, "portico lantern");
    light({-4.25f,campH(-4.6f,10.5f)+1.9f,10.5f}, WARM, 2.7f, 1.20f, true, false, -1, "camp lantern w");
    light({4.25f,campH(4.6f,10.5f)+1.9f,10.5f}, WARM, 2.7f, 1.20f, true, false, -1, "camp lantern e");
    light({6.9f, CAMPS + 1.3f, 12.42f}, WARM, 2.4f, 1.4f, true, false, -1, "lean-to lantern");
    light({-7.0f, CAMPS + 0.8f, 16.5f}, V3{0.96f, 0.92f, 1.f}, 1.6f, 1.05f, false, false, -1, "blossoms w");
    light({6.8f, CAMPS + 0.8f, 16.0f}, V3{0.96f, 0.92f, 1.f}, 1.6f, 1.05f, false, false, -1, "blossoms e");
    light({-9.5f, CAMPS + 0.6f, 7.6f}, V3{0.96f, 0.92f, 1.f}, 1.5f, .95f, false, false, -1, "blossoms nw");
    light({9.0f, CAMPS + 0.6f, 7.6f}, V3{0.96f, 0.92f, 1.f}, 1.5f, .95f, false, false, -1, "blossoms ne");
    light(campStudyLamp(), V3{1.f,.86f,.64f}, 2.3f, 1.8f, false, false, -1, "field notebook lamp");
    light(campCoffeeLamp(), V3{1.f,.86f,.64f}, 2.0f, 2.35f, false, false, -1, "coffee lamp");
    light({9.64f,2.67f,0.f},V3{1.f,.90f,.73f},1.65f,1.8f,false,false,-1,"languages picture light");
    light({HOLIDAY_X-.45f,1.53f,HOLIDAY_Z-.97f},V3{1.f,.74f,.45f},3.f,1.35f,false,false,-1,"holiday lights");
    light(campKeyBase()+V3{campKeyArm,campKeyHeight-.41f,0}, V3{1.f,.85f,.66f}, 2.75f, 1.20f,
          false, false, -1, "camp portrait lantern");
}
