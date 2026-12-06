// atelier/rooms.cpp — the four rooms: the Foyer, the Salon d'honneur, the Atelier and the Library.
#include "builders.h"
#include "curator_ledger.h"
#include <algorithm>
#include <string_view>

// Only the outside face and exposed reveals are stone. Closed boxes here would add hidden
// end caps at the corners and compete with the floor and ceiling slabs on the facade plane.
static void masonry(MeshBuilder& mb, int axis, float p, float back, float a0, float a1,
                    const Hole* holes = nullptr, int nh = 0, int firstReveal = 0){
    float side = p > back ? 1.f : -1.f;
    wallPieces(a0, a1, -0.69f, EAVE, holes, nh, [&](float s, float e, float y0, float y1, bool){
        mb.rect(axis, p, s, e, y0, y1, side, M_SANDSTONE);
    });
    float lo = std::min(back,p), hi = std::max(back,p);
    for (int i = firstReveal; i < nh; i++){
        const Hole& h = holes[i];
        mb.rect(1 - axis, h.a0, lo, hi, h.y0, h.y1, 1, M_SANDSTONE);
        mb.rect(1 - axis, h.a1, lo, hi, h.y0, h.y1, -1, M_SANDSTONE);
        float x0 = axis == 0 ? lo : h.a0, x1 = axis == 0 ? hi : h.a1;
        float z0 = axis == 0 ? h.a0 : lo, z1 = axis == 0 ? h.a1 : hi;
        mb.rect(2, h.y0, x0, x1, z0, z1, 1, M_SANDSTONE);
        mb.rect(2, h.y1, x0, x1, z0, z1, -1, M_SANDSTONE);
    }
}

static void frontDoor(MeshBuilder& mb){
    float a0 = -0.75f, a1 = 0.75f, h = 2.7f, r = 0.75f, pc = (FZ1 + EZ1)*0.5f;
    boxAxis(mb, 1, FZ1, EZ1, a0, a1, 0.f, 0.012f, M_BRASS);
    // the fanlight: glass in the semicircle, a transom and three radial muntins
    for (int i = 0; i < ARCH_SEG; i++){
        V2 a = archPoint(0.f, r, h, i), b = archPoint(0.f, r, h, i + 1);
        V3 c0{a.x, a.y, pc}, c1{b.x, b.y, pc};
        mb.tri(V3{0, h, pc}, c0, c1, {0,0,1}, M_GLASS);
    }
    boxAxis(mb, 1, pc - 0.03f, pc + 0.03f, a0, a1, h - 0.03f, h + 0.03f, M_WALNUT);
    for (int k = 1; k < 6; ++k){
        const float angle = PI*k/6.f;
        rod(mb,{0,h,pc},{std::cos(angle)*(r-.017f),h+std::sin(angle)*(r-.017f),pc},.0105f,M_WALNUT,6);
    }
    static const V2 glazing[] = {{0,0},{.012f,.003f},{.012f,.014f},{0,.017f}};
    for (int i = 0; i < ARCH_SEG; ++i){
        const V2 a = archPoint(0.f,.44f,h,i), b = archPoint(0.f,.44f,h,i+1);
        const V2 c = archPoint(0.f,.423f,h,i), d = archPoint(0.f,.423f,h,i+1);
        for (float side : {-1.f,1.f})
            mouldedRail(mb,{a.x,a.y,pc},{b.x,b.y,pc},{c.x,c.y,pc},{d.x,d.y,pc},
                        {0,0,side},glazing,NP(glazing),M_WALNUT);
    }
    for (float side : {-1.f,1.f}){
        const float angle = 105.f*PI/180.f;
        doorLeaf(mb,{side*(r-.033f),.022f,FZ1-.041f},
                 std::atan2(std::sin(angle),-side*std::cos(angle)),.715f,h-.061f);
    }
}

// Two curling brass sprigs sit just proud of the walnut, clear of the portrait frames.
static void mantel_inlay(MeshBuilder& mesh, float face){
    const auto triangle = [&](V2 a, V2 b, V2 c, float relief = 0.f) {
        const auto point = [&](V2 p) { return V3{face + relief, 3.01f + p.y, 1.5f + p.x}; };
        if ((b.y - a.y)*(c.x - a.x) < (b.x - a.x)*(c.y - a.y)) std::swap(b, c);
        mesh.tri(point(a), point(b), point(c), {1.f, 0.f, 0.f}, M_BRASS);
    };
    const auto leaf = [&](V2 base, V2 tip, float width) {
        const V2 mid{(base.x + tip.x)*.5f, (base.y + tip.y)*.5f};
        const V2 edge{(tip.y - base.y)*width, (base.x - tip.x)*width};
        const V2 left{mid.x + edge.x, mid.y + edge.y};
        const V2 right{mid.x - edge.x, mid.y - edge.y};
        // Lift the leaves a millimetre where they meet the stems.
        triangle(base, left, tip, .001f);
        triangle(base, tip, right, .001f);
    };
    const auto stem_height = [](float t) { return .046f*std::sin(PI*(t - .17f)); };
    for (float side : {-1.f, 1.f}){
        const auto stem = [&](float t, float offset) {
            return V2{side*(.032f + .43f*t), stem_height(t) + offset*(1.f - .7f*t)};
        };
        for (int i = 0; i < 20; ++i){
            const float start = i/20.f, end = (i + 1)/20.f;
            const V2 a = stem(start, -.006f), b = stem(end, -.006f);
            const V2 c = stem(end, .006f), d = stem(start, .006f);
            triangle(a, b, c);
            triangle(a, c, d);
        }
        for (int i = 0; i < 4; ++i){
            const V2 base = stem(.20f + .19f*i, 0.f);
            leaf(base, {base.x + side*.105f, base.y + (i % 2 == 0 ? .060f : -.054f)}, .13f);
        }
    }
    leaf({0.f, -.032f}, {0.f, .080f}, .21f);
}

static void fireplace(MeshBuilder& mb){
    Room r;
    float bx0 = FX0, bx1 = FOYER_HEARTH_FACE, z0 = 0.25f, z1 = 2.75f;
    mb.box({bx0, 0.f, z0}, {bx1, 0.3f, z1}, M_MARBLE_B);
    mb.box({bx0, 0.f, z0}, {bx1, FH, 0.95f}, M_MARBLE_B);
    mb.box({bx0, 0.f, 2.05f}, {bx1, FH, z1}, M_MARBLE_B);
    mb.box({bx0, 1.3f, z0}, {bx1, FH + 0.01f, z1}, M_MARBLE_B);     // a centimetre into the ceiling's slab
    // the firebox, lined in iron
    mb.box({bx0 + 0.01f, 0.3f, 0.95f}, {bx0 + 0.03f, 1.3f, 2.05f}, M_IRON);
    mb.box({bx0, 0.3f, 0.95f}, {bx1, 0.33f, 2.05f}, M_IRON); mb.box({bx0, 1.27f, 0.95f}, {bx1, 1.3f, 2.05f}, M_IRON);
    mb.box({bx0, 0.3f, 0.95f}, {bx1, 1.3f, 0.98f}, M_IRON); mb.box({bx0, 0.3f, 2.02f}, {bx1, 1.3f, 2.05f}, M_IRON);
    // the hearth slab and the mantel
    mb.box({bx1, 0.f, 0.6f}, {bx1 + 0.65f, 0.03f, 2.4f}, M_MARBLE_B);
    mb.box({bx1, 1.45f, 0.1f}, {bx1 + 0.35f, 1.53f, 2.9f}, M_WALNUT_DARK);
    mb.box({bx1 + 0.33f, 1.445f, 0.101f}, {bx1 + 0.36f, 1.535f, 2.899f}, M_BRASS);   // the brass edge stands half a millimetre proud: flush, it shimmered; a millimetre short of the shelf's ends
    for (float z : {0.3f, 2.5f}) mb.box({bx1, 1.2f, z}, {bx1 + 0.2f, 1.45f, z + 0.2f}, M_WALNUT_DARK);
    // logs on andirons, a bed of coals
    for (float z : {1.15f, 1.85f}) mb.lathe({bx1 - 0.08f, 0.33f, z}, ANDIRON, NP(ANDIRON), 12, M_BRASS);
    for (int k = 0; k < 4; k++){ float zz = 1.25f + 0.16f*k; rod(mb, {bx0 + 0.12f, 0.36f + 0.04f*(k % 2), zz - 0.1f}, {bx1 - 0.12f, 0.38f + 0.04f*(k % 2), zz + 0.1f}, 0.06f, M_WALNUT_DARK, 10); }
    rod(mb, {bx0 + 0.25f, 0.45f, 1.3f}, {bx1 - 0.2f, 0.5f, 1.75f}, 0.055f, M_WALNUT_DARK, 10);
    mb.box({bx0 + 0.05f, 0.33f, 1.1f}, {bx1 - 0.05f, 0.36f, 1.9f}, M_EMBER);
    // a log basket beside it
    mb.lathe({bx1 + 0.25f, 0.f, 0.15f}, POT, NP(POT), 14, M_IRON);
    for (int k = 0; k < 5; k++) rod(mb, {bx1 + 0.1f, 0.2f, 0.02f + 0.06f*k}, {bx1 + 0.4f, 0.42f, 0.1f + 0.05f*k}, 0.045f, M_WALNUT_DARK, 8);
    r.col(bx0, z0, bx1 + 0.36f, z1);
    // Keep the walnut panel low and let the flanking candles light both photographs.
    const float panel_face = bx1 + .026f;
    mb.box({bx1 + .002f, 1.80f, .48f}, {panel_face, 3.17f, 2.52f}, M_WALNUT_DARK);
    frameOn(mb, 0, panel_face, 1.f, 1.5f, 2.485f, 1.94f, 1.27f, .042f,
            P_FRAME, NP(P_FRAME), M_WALNUT, .65f);
    mantel_inlay(mb, panel_face + .003f);
    constexpr float justin_center = 1.95f, dahlia_center = 1.05f;
    const auto mount_portrait = [&](float center, int material, const char* plate, int action,
                                    int argument, const char* prompt) {
        if (!matHasTex(material)) return;
        mountedArt(mb, 0, panel_face, 1.f, center, 2.52f, .74f, .74f, material,
                   .041f, P_BEAD, NP(P_BEAD), M_BRASS, .65f, .013f);
        plateOn(mb, 0, panel_face, 1.f, center, 2.00f, plate, 1.30f);
        r.inter(bx1, 1.91f, center - .42f, panel_face + .08f, 2.94f, center + .42f,
                action, argument, prompt);
    };
    mount_portrait(justin_center, M_PORTRAIT, "portrait", AC_CUSTOM, HA_PORTRAIT,
                   "<b>E</b> &nbsp;·&nbsp; Justin Woodring — the keeper of the house");
    const auto& exhibits = theWorld().exhibits;
    const auto dahlia = std::ranges::find(exhibits, std::string_view{"dahlia-portrait"}, &Exhibit::id);
    if (dahlia != exhibits.end()) {
        mount_portrait(dahlia_center, M_DAHLIA_PORTRAIT, "dahlia-portrait", AC_EXAMINE,
                       static_cast<int>(dahlia - exhibits.begin()),
                       "<b>E</b> &nbsp;·&nbsp; Dahlia Alkadi — biology educator");
    }
}

// Separate, hand-sized octavos laid flat, with the bindings turned towards the aisle.
static void tableBooks(MeshBuilder& mb, V3 base, float yaw){
    struct Volume { float w, d, h, x, z, turn; int cover; };
    constexpr Volume volumes[] = {
        {0.185f, 0.265f, 0.039f, 0.f, 0.f, 0.f, M_TINT_0},
        {0.170f, 0.243f, 0.031f, 0.008f, -0.010f, 9.f, M_LEATHER_RED},
        {0.153f, 0.221f, 0.026f, -0.008f, -0.012f, -7.f, M_TINT_4},
    };
    const M4 stack = M4::mul(M4::translate(base), M4::rotY(yaw*PI/180.f));
    float height = 0.f;
    for (const Volume& b : volumes){
        constexpr float board = 0.0035f, inset = 0.004f;
        const float u = b.w*0.5f, v = b.d*0.5f;
        T.clear();
        T.box({-u, 0.f, -v}, {u, board, v}, b.cover);
        T.box({-u, b.h - board, -v}, {u, b.h, v}, b.cover);
        T.box({-u+inset, board, -v+inset}, {u-inset, b.h-board, v-inset}, M_BOOK_EDGE);
        T.box({-u, board, v-2.f*inset}, {u, b.h-board, v}, b.cover);
        for (float x : {-u + 0.014f, u - 0.017f}){
            T.box({x, 0.006f, v}, {x + 0.003f, b.h - 0.006f, v + 0.0007f}, M_BRASS);
            T.box({x, b.h, v - 0.024f}, {x + 0.003f, b.h + 0.0005f, v - 0.007f}, M_BRASS);
        }
        const M4 volume = M4::mul(M4::translate({b.x, height, b.z}), M4::rotY(b.turn*PI/180.f));
        mb.add(T, M4::mul(stack, volume));
        height += b.h;
    }
}

static void armchair(Room& r, V3 base, V3 at, int id, const char* label){
    // ArmChair_01 POSITION data: the tall back is at -Z and the cushion opens toward +Z.
    // gltfPlace centers the bounding box; keep the eye just forward of that centre.
    const V3 d = at-base;
    const float modelYaw = std::atan2(d.x,d.z);
    const M4 facing = M4::rotY(modelYaw);
    r.inst(MD_CHAIR_ARM, base, modelYaw*180.f/PI, 1.05f, 0,-1,V3{.42f,.10f,.12f});
    const V3 eye = base+facing.dir({0,1.245f,.054f}), gaze = at-eye;
    const int action = r.seat(eye, std::atan2(gaze.x,-gaze.z)*180.f/PI, id,
                              std::atan2(gaze.y,std::hypot(gaze.x,gaze.z)));
    const float c = std::fabs(std::cos(modelYaw)), s = std::fabs(std::sin(modelYaw));
    const float dx = .419f*c+.378f*s, dz = .419f*s+.378f*c;  // normalized model half-width/depth
    r.inter(base.x-dx,base.y+.3f,base.z-dz,base.x+dx,base.y+1.06f,base.z+dz,AC_CUSTOM,action,label);
}

// ================================================================================ the Foyer
void buildFoyer(MeshBuilder& mb){
    Room r;
    Hole hs[3] = {{-0.75f, 0.75f, 0.f, 3.45f}, {-3.6f, -2.4f, 0.9f, 3.1f}, {2.4f, 3.6f, 0.9f, 3.1f}};
    // ---- south: the front door and its fanlight, a window either side, stone to the eaves
    wall(mb, 1, FZ1, FZ1 + 0.2f, FX0, FX1, 0.f, 1.1f, M_WALNUT, hs, 3);
    wall(mb, 1, FZ1, FZ1 + 0.2f, FX0, FX1, 1.1f, FH + 0.3f, M_LACQUER, hs, 3, false);
    masonry(mb, 1, EZ1, FZ1 + 0.2f, FX0 - WT, FX1 + WT, hs, 3, 1);   // the arch has its own walnut reveal
    archway(mb, 1, FZ1, EZ1, 0.f, 0.75f, 2.7f, 3.45f, M_LACQUER, M_SANDSTONE);
    for (int s = 0; s < 2; s++) window(mb, 1, FZ1, EZ1, hs[1 + s], -1.f, true, M_VELVET_WINE);
    frontDoor(mb);
    const Hole southTrim[] = {casingClearance(hs[0],ARCH_CASE),hs[1],hs[2]};
    trim(mb, 1, FZ1, -1.f, FX0, FX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, southTrim, 3);
    trim(mb, 1, FZ1, -1.f, FX0, FX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, southTrim, 3);
    trim(mb, 1, FZ1, -1.f, FX0, FX1, 2.6f, P_PIC, NP(P_PIC), M_WALNUT, southTrim, 3);
    trim(mb, 1, FZ1, -1.f, FX0, FX1, FH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hs, 3);
    // ---- west: the door to the salon
    Hole hw[1] = {{-2.35f, -1.45f, 0.f, 2.3f}};
    wall(mb, 0, SX1 + 0.005f, FX0, FZ0 - WT, FZ1 + 0.2f, 0.f, 1.1f, M_WALNUT, hw, 1);       // short of the salon's skin by its thickness
    wall(mb, 0, SX1 + 0.005f, FX0, FZ0 - WT, FZ1 + 0.2f, 1.1f, FH + 0.3f, M_LACQUER, hw, 1, false);
    doorway(mb, 0, FX0 - WT, FX0, -2.35f, -1.45f, 2.3f, 1, 125.f, -1.f);
    const Hole westTrim = casingClearance(hw[0],DOOR_CASE);
    trim(mb, 0, FX0, 1.f, FZ0, FZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, &westTrim, 1);
    trim(mb, 0, FX0, 1.f, FZ0, FZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, &westTrim, 1);
    trim(mb, 0, FX0, 1.f, FZ0, FZ1, 2.6f, P_PIC, NP(P_PIC), M_WALNUT, hw, 1);
    trim(mb, 0, FX0, 1.f, FZ0, FZ1, FH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hw, 1);
    // ---- east: the door to the atelier, set in the great gilt frame
    Hole he[1] = {{-0.55f, 0.55f, 0.f, 2.5f}};
    wall(mb, 0, FX1, AX0 - 0.005f, FZ0 - WT, FZ1 + 0.2f, 0.f, 1.1f, M_WALNUT, he, 1);          // short of the atelier's skin by its thickness
    wall(mb, 0, FX1, AX0 - 0.005f, FZ0 - WT, FZ1 + 0.2f, 1.1f, FH + 0.3f, M_LACQUER, he, 1, false);
    doorway(mb, 0, FX1, FX1 + WT, -0.55f, 0.55f, 2.5f, 0, 105.f, 1.f, true);
    const Hole eastTrim = casingClearance(he[0],DOOR_CASE);
    trim(mb, 0, FX1, -1.f, FZ0, FZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, &eastTrim, 1);
    trim(mb, 0, FX1, -1.f, FZ0, FZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, &eastTrim, 1);
    trim(mb, 0, FX1, -1.f, FZ0, FZ1, FH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, he, 1);
    // ---- north: the arch to the library; the exposed wings are faced in buildExterior
    Hole hn[1] = {{-1.f, 1.f, 0.f, 3.4f}};
    wall(mb, 1, LZ1 + 0.005f, FZ0, FX0, FX1, 0.f, 1.1f, M_WALNUT, hn, 1);
    wall(mb, 1, LZ1 + 0.005f, FZ0, FX0, FX1, 1.1f, FH + 0.3f, M_LACQUER, hn, 1, false);
    archway(mb, 1, FZ0 - WT, FZ0, 0.f, 1.f, 2.4f, 3.4f, M_VELVET_GREEN, M_LACQUER);
    const Hole northTrim = casingClearance(hn[0],ARCH_CASE);
    trim(mb, 1, FZ0, 1.f, FX0, FX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, &northTrim, 1);
    trim(mb, 1, FZ0, 1.f, FX0, FX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, &northTrim, 1);
    trim(mb, 1, FZ0, 1.f, FX0, FX1, 2.6f, P_PIC, NP(P_PIC), M_WALNUT, &northTrim, 1);
    trim(mb, 1, FZ0, 1.f, FX0, FX1, FH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hn, 1);
    cofferedCeiling(mb, FX0 - 0.12f, FX1 + 0.12f, FZ0 - WT, FZ1 + 0.2f, FH, 1.0f);
    mb.lathe({0, FH - 0.3f, 0}, MEDALLION, NP(MEDALLION), 32, M_WALNUT_DARK);
    // the gilt beads that panel the lacquer above the rail
    float py = 1.1f + (FH - 0.26f - 1.1f)*0.5f, ph = FH - 0.26f - 1.1f - 0.5f;
    // none over an opening or past the wall's end: the beads once crossed the front door, its fanlight and the windows
    auto clear = [&](float a0, float a1, const Hole* holes, int nh, float lo, float hi){
        if (a0 < lo || a1 > hi) return false;
        for (int k = 0; k < nh; k++) if (holes[k].a1 > a0 && holes[k].a0 < a1) return false;
        return true;
    };
    for (float z = -3.f; z < 3.f; z += 1.0f){
        if (clear(z + 0.5f - 0.37f, z + 0.5f + 0.37f, hs, 3, FX0, FX1)) giltBead(mb, 1, FZ1, -1.f, z + 0.5f, py, 0.72f, ph);
    }
    for (float z = -2.4f; z < 3.f; z += 1.2f) if (clear(z + 0.6f - 0.47f, z + 0.6f + 0.47f, he, 1, FZ0, FZ1)) giltBead(mb, 0, FX1, -1.f, z + 0.6f, py, 0.9f, ph);
    fireplace(mb);
    // ---- the hall table: the Now letter, the card tray, a candle the visitor may light
    r.inst(MD_CONSOLE, {-3.1f, 0, -2.78f}, 0.f, 0.80f); r.col(-3.75f, -3.0f, -2.45f, -2.5f);
    T.clear();
    T.box({-0.2f, 0.802f, -0.14f}, {0.2f, 0.806f, 0.14f}, M_LEATHER_RED);
    T.box({-0.13f, 0.806f, -0.09f}, {0.13f, 0.808f, 0.09f}, M_PAPER);
    T.box({-0.13f, 0.808f, -0.09f}, {-0.02f, 0.811f, 0.09f}, M_PAPER);
    T.box({0.26f, 0.8f, -0.1f}, {0.46f, 0.83f, 0.1f}, M_BRASS);
    for (int k = 0; k < 5; k++) T.box({0.29f + 0.004f*k, 0.83f + 0.0015f*k, -0.06f}, {0.43f, 0.832f + 0.0015f*k, 0.06f}, M_PAPER);
    mb.add(T, M4::translate({-3.1f, 0, -2.78f}));
    r.inst(MD_CANDLEHOLDERS, {-3.35f, 0.80f, -2.75f}, 0.f, 0.32f, 0, 1, V3(1.f,1.f,1.f), false);
    // a second candle at the table's other end, always lit
    mb.cyl({-2.85f, 0.80f, -2.75f}, 0.03f, 0.012f, 12, M_BRASS); mb.cyl({-2.85f, 0.812f, -2.75f}, 0.018f, 0.2f, 10, M_WAX);
    g_sconces.push_back(V3{-2.85f, 1.02f, -2.75f});
    r.inter(-3.5f, 0.5f, -3.0f, -2.9f, 1.4f, -2.5f, AC_CUSTOM, HA_CANDLE, "<b>E</b> &nbsp;·&nbsp; Light the candle");
    r.inter(-3.6f, 0.5f, -3.0f, -2.6f, 1.3f, -2.5f, AC_JOURNAL, g_content.entryByFile("now"), "<b>E</b> &nbsp;·&nbsp; Read — “Now”, the keeper's letter");
    plateOn(mb, 1, FZ0, 1.f, -3.1f, 0.62f, "now");
    // ---- the piano
    piano(mb);
    r.inst(MD_CANDLEHOLDERS, PIANO_CANDLE, 0.f,.32f,0,1,V3{1,1,1},false);
    r.inter(1.85f,.62f,-2.85f,3.35f,1.33f,-2.34f,AC_CUSTOM,HA_PIANO,
            "<b>E</b> &nbsp;·&nbsp; Play — the keys 1 to 8 sound the notes; Esc to rise");
    theWorld().seats.push_back({{PIANO_X,1.286f,PIANO_BENCH_Z-.045f},0.f,SEAT_PIANO,-.63f});
    plateOn(mb, 1, FZ0, 1.f, 2.6f, 1.72f, "piano");
    // ---- the Curator's desk
    r.inst(MD_CONSOLE, {1.7f, 0, 2.82f}, 180.f, 0.80f); r.col(1.0f, 2.55f, 2.4f, 3.0f);
    r.inst(MD_CHAIR_GREEN, {1.8f, 0, 2.05f}, 120.f, 1.05f); r.col(1.45f, 1.7f, 2.15f, 2.4f);   // pulled out from the desk and turned to the door; it once stood in the doorway
    r.inst(MD_OIL_LAMP, {2.0f, 0.80f, 2.82f}, 0.f, 0.62f, 0, -1, V3(1.f,1.f,1.f), false);
    buildCuratorLedger(mb);
    T.clear(); T.lathe({0,0,0}, CUP, NP(CUP), 14, M_IRON); mb.add(T, M4::translate({1.6f, 0.80f, 2.95f}));
    rod(mb, {1.62f, 0.84f, 2.95f}, {1.75f, 1.02f, 2.85f}, 0.005f, M_WAX, 6);
    r.inter(0.9f, 0.5f, 2.4f, 2.5f, 1.7f, 3.0f, AC_CURATOR, 0, "<b>E</b> &nbsp;·&nbsp; Consult — The Curator");
    plateOn(mb, 1, FZ1, -1.f, 1.7f, 0.62f, "curator");
    // The stock clock has a closed oak door below the dial; the pendulum is inside.
    r.inst(MD_CLOCK, {-1.45f, 0.f, 2.73f}, 180.f, 2.25f);
    // ---- the lounge by the hearth
    armchair(r, {-2.45f,.012f,.68f}, {-3.80f,.94f,1.5f}, 1, "<b>E</b> &nbsp;·&nbsp; Sit by the fire");
    armchair(r, {-2.45f,.012f,2.40f}, {-3.80f,.94f,1.5f}, 2, "<b>E</b> &nbsp;·&nbsp; Sit by the fire");
    r.inst(MD_TABLE_ROUND, {-1.42f, 0, 1.5f}, 0.f, 0.62f); r.col(-1.82f, 1.1f, -1.02f, 1.9f);
    r.inst(MD_CHESS, {-1.42f, 0.62f, 1.5f}, 20.f, 0.112f, 0, -1, V3(1.f,1.f,1.f), false);
    r.inst(MD_NIGHTSTAND, {-1.75f, 0, -0.2f}, 90.f, 0.70f); r.col(-2.05f, -0.45f, -1.45f, 0.05f);
    tableBooks(mb, {-1.75f, 0.70f, -0.22f}, 14.f);
    // ---- sconces
    g_sconces.push_back(sconce(mb, 0, FX1, -1.f, -1.75f, 2.75f));
    g_sconces.push_back(sconce(mb, 0, FX1, -1.f, 1.75f, 2.75f));
    for (float z : FOYER_HEARTH_SCONCE_Z)
        g_sconces.push_back(sconce(mb, 0, FOYER_HEARTH_FACE, 1.f, z, FOYER_HEARTH_SCONCE_HEIGHT));
    // ---- paintings
    hangPainting(mb, 1, FZ0, 1.f, -2.65f, 2.55f, 0.62f, paintingMat("sargent_madame"), 0.06f);
    hangPainting(mb, 1, FZ0, 1.f, 2.6f, 2.55f, 1.1f, paintingMat("rembrandt_aristotle"), 0.08f);
    hangPainting(mb, 0, FX0, 1.f, -0.7f, 2.35f, 1.05f, paintingMat("bocklin_isle"), 0.07f);
    hangPainting(mb, 1, FZ0, 1.f, -1.6f, 2.45f, 0.6f, paintingMat("friedrich_wanderer"), 0.06f);   // beside the Sargent, left of the arch: on the south wall the clock hid it
    // ---- the chandelier
    mb.lathe({0, FH - 0.3f, 0}, CANOPY, NP(CANOPY), 20, M_BRASS);
    r.inst(MD_CHANDELIER, {0, 2.94f, 0}, 0.f, 1.16f, 0, -1, V3(1.f,1.f,1.f), false);
}

// ================================================================================ the Salon d'honneur
void buildSalon(MeshBuilder& mb){
    Room r;
    Hole hw[1] = {{-0.7f, 0.7f, 0.9f, 3.0f}};
    Hole hso[1] = {{-8.6f, -7.4f, 0.9f, 3.0f}};
    Hole hd[1] = {{-2.35f, -1.45f, 0.f, 2.3f}};
    // west
    wall(mb, 0, SX0 - 0.2f, SX0, SZ0, SZ1, 0.f, 1.1f, M_WALNUT, hw, 1);
    wall(mb, 0, SX0 - 0.2f, SX0, SZ0, SZ1, 1.1f, SH + 0.3f, M_VELVET_WINE, hw, 1, false);
    masonry(mb, 0, EX0, SX0 - 0.2f, SZ0 - 0.3f, SZ1 + 0.3f, hw, 1);
    window(mb, 0, SX0 - 0.3f, SX0, hw[0], 1.f, true, M_VELVET_WINE);
    // south
    wall(mb, 1, SZ1, SZ1 + 0.2f, SX0, SX1, 0.f, 1.1f, M_WALNUT, hso, 1);
    wall(mb, 1, SZ1, SZ1 + 0.2f, SX0, SX1, 1.1f, SH + 0.3f, M_VELVET_WINE, hso, 1, false);
    masonry(mb, 1, SZ1 + 0.3f, SZ1 + 0.2f, EX0, SX1, hso, 1);
    window(mb, 1, SZ1, SZ1 + 0.3f, hso[0], -1.f, true, M_VELVET_WINE);
    // north
    wall(mb, 1, SZ0 - 0.2f, SZ0, SX0, SX1, 0.f, 1.1f, M_WALNUT, nullptr, 0);
    wall(mb, 1, SZ0 - 0.2f, SZ0, SX0, SX1, 1.1f, SH + 0.3f, M_VELVET_WINE, nullptr, 0, false);
    masonry(mb, 1, SZ0 - 0.3f, SZ0 - 0.2f, EX0, SX1);
    // the shared wall's salon face
    wall(mb, 0, SX1 - 0.005f, SX1, SZ0, SZ1, 0.f, 1.1f, M_WALNUT, hd, 1, false);
    wall(mb, 0, SX1 - 0.005f, SX1, SZ0, SZ1, 1.1f, SH + 0.3f, M_VELVET_WINE, hd, 1, false);
    // trims
    trim(mb, 0, SX0, 1.f, SZ0, SZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, hw, 1);
    trim(mb, 0, SX0, 1.f, SZ0, SZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, hw, 1);
    trim(mb, 0, SX0, 1.f, SZ0, SZ1, SH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hw, 1);
    trim(mb, 1, SZ1, -1.f, SX0, SX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, hso, 1);
    trim(mb, 1, SZ1, -1.f, SX0, SX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, hso, 1);
    trim(mb, 1, SZ1, -1.f, SX0, SX1, SH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hso, 1);
    trim(mb, 1, SZ0, 1.f, SX0, SX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, nullptr, 0);
    trim(mb, 1, SZ0, 1.f, SX0, SX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, nullptr, 0);
    trim(mb, 1, SZ0, 1.f, SX0, SX1, SH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, nullptr, 0);
    const Hole salonDoorTrim = casingClearance(hd[0],DOOR_CASE);
    trim(mb, 0, SX1, -1.f, SZ0, SZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, &salonDoorTrim, 1);
    trim(mb, 0, SX1, -1.f, SZ0, SZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, &salonDoorTrim, 1);
    trim(mb, 0, SX1, -1.f, SZ0, SZ1, SH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hd, 1);
    // ceiling and its chandelier
    mb.boxFaces({SX0, SH, SZ0}, {SX1, SH + 0.3f, SZ1}, M_PLASTER, 16 | 32);
    float cx = (SX0 + SX1)*0.5f;
    mb.lathe({cx, SH, 0.f}, MEDALLION, NP(MEDALLION), 32, M_WALNUT_DARK);
    mb.lathe({cx, SH - 0.11f, 0.f}, CANOPY, NP(CANOPY), 16, M_BRASS);
    mb.cyl({cx, SH - 0.11f, 0.f}, 0.012f, 0.04f, 8, M_BRASS);
    r.inst(MD_CHANDELIER, {cx, 2.3f, 0.f}, 0.f, 1.1f, 0, -1, V3(1.f,1.f,1.f), false);
    // the three diplomas, their picture lights and plates
    const char* deg[3] = {"bs", "ms", "phd"}; int dmat[3] = {M_DOC_BS, M_DOC_MS, M_DOC_PHD};
    float dx[3] = {-8.55f, -7.25f, -5.95f};
    for (int k = 0; k < 3; k++){
        int h = g_content.honourById(deg[k]); if (h < 0) continue;
        hangDocument(mb, 1, SZ0, 1.f, dx[k], 1.62f, 1.0f, 0.75f, dmat[k], deg[k], AC_EXAMINE, h,
                     std::string("<b>E</b> &nbsp;·&nbsp; 04 · Education — ") + g_content.honours[h].title);
        pictureLight(mb, 1, SZ0, 1.f, dx[k], 2.2f);
    }
    // the vitrine with the two mémoires
    float vx = cx, vz = 0.25f;
    mb.box({vx-.8f,.84f,vz-.4f}, {vx+.8f,.88f,vz+.4f}, M_WALNUT);
    for (float sx : {-.72f,.72f}) for (float sz : {-.32f,.32f})
        mb.boxFaces({vx+sx-.03f,.012f,vz+sz-.03f}, {vx+sx+.03f,.84f,vz+sz+.03f}, M_WALNUT, 15);
    // the case: four panes and no top, so the chandelier is not mirrored over the open books
    mb.quad({vx - 0.78f, 0.88f, vz - 0.38f}, {vx + 0.78f, 0.88f, vz - 0.38f}, {vx + 0.78f, 1.24f, vz - 0.38f}, {vx - 0.78f, 1.24f, vz - 0.38f}, {0,0,-1}, 0,0,1,1, M_GLASS);
    mb.quad({vx - 0.78f, 0.88f, vz + 0.38f}, {vx + 0.78f, 0.88f, vz + 0.38f}, {vx + 0.78f, 1.24f, vz + 0.38f}, {vx - 0.78f, 1.24f, vz + 0.38f}, {0,0,1}, 0,0,1,1, M_GLASS);
    mb.quad({vx - 0.78f, 0.88f, vz - 0.38f}, {vx - 0.78f, 0.88f, vz + 0.38f}, {vx - 0.78f, 1.24f, vz + 0.38f}, {vx - 0.78f, 1.24f, vz - 0.38f}, {-1,0,0}, 0,0,1,1, M_GLASS);
    mb.quad({vx + 0.78f, 0.88f, vz - 0.38f}, {vx + 0.78f, 0.88f, vz + 0.38f}, {vx + 0.78f, 1.24f, vz + 0.38f}, {vx + 0.78f, 1.24f, vz - 0.38f}, {1,0,0}, 0,0,1,1, M_GLASS);
    const char* memo[2] = {"roomie3", "privacify"};
    for (int k = 0; k < 2; k++){
        float x = vx + (k ? 0.38f : -0.38f);
        float yaw = (k ? 1.f : -1.f)*0.3f;
        constexpr float pitch = .3f, height = .060f, tray = .018f;
        const M4 rotation = M4::rotY(yaw), tilt = M4::mul(rotation,M4::rotX(pitch));
        const V3 foot{x,.88f,vz}, rest = foot+UP*height;
        T.clear();
        trayJoint(T,{0,0,0},.065f,height,tray,pitch,16,M_WALNUT_DARK);
        mb.add(T,M4::mul(M4::translate(foot),rotation));
        T.clear(); T.box({-.17f,-tray,-.14f}, {.17f,0,.14f}, M_BRASS);
        mb.add(T,M4::mul(M4::translate(rest),tilt));
        openBook(mb, rest + tilt.dir(UP*0.045f), yaw*180.f/PI, 0.15f, 0.22f, k ? M_TINT_4 : M_TINT_0, 0.3f);
        int h = g_content.honourById(memo[k]);
        r.inter(x - 0.25f, 0.8f, vz - 0.3f, x + 0.25f, 1.3f, vz + 0.3f, AC_EXAMINE, h, std::string("<b>E</b> &nbsp;·&nbsp; 01 · Research — “") + (h >= 0 ? g_content.honours[h].title : "") + "”");
    }
    r.col(vx - 0.85f, vz - 0.45f, vx + 0.85f, vz + 0.45f);
    for (int k = 0; k < 2; ++k){
        const float x = vx+(k ? .5f : -.5f), z = vz-.75f;
        labelStand(mb,{x,.012f,z},180.f,memo[k]);
        r.col(x-.13f,z-.13f,x+.13f,z+.13f);
    }
    // the settee facing the frames, its ottoman
    r.inst(MD_SOFA, {vx, 0, 1.95f}, 180.f, 0.9f, 0, -1, V3{0.42f, 0.10f, 0.12f}); r.col(vx - 1.1f, 1.6f, vx + 1.1f, 2.4f);
    r.inst(MD_OTTOMAN, {vx,.012f,1.15f}, 180.f,.45f,0,-1,V3{.42f,.10f,.12f}); r.col(vx-.5f,.8f,vx+.5f,1.5f);
    // Sofa_01 also has a -Z back. Yaw 180 turns its +Z cushion front toward the diploma wall.
    const int settee = r.seat({vx,1.25f,1.89f},0.f,3,.085f);
    r.inter(vx-1.1f,.3f,1.55f,vx+1.1f,1.05f,2.38f,AC_CUSTOM,settee,"<b>E</b> &nbsp;·&nbsp; Sit — the settee faces the frames");
    // the charter and the affiche
    int hc = g_content.honourById("quantumbr"), hq = g_content.honourById("qattack");
    hangDocument(mb, 1, SZ1, -1.f, -9.45f, 1.75f, 0.9f, 0.68f, M_DOC_CHARTER, "quantumbr", AC_EXAMINE, hc, "<b>E</b> &nbsp;·&nbsp; 04 · Community — quantumBR");
    hangDocument(mb, 1, SZ1, -1.f, -5.7f, 1.78f, 0.78f, 1.01f, M_DOC_POSTER, "qattack", AC_EXAMINE, hq, "<b>E</b> &nbsp;·&nbsp; 01 · Research — QATT&CK, the affiche");
    // the CV on its stand
    int hv = g_content.honourById("cv");
    lectern(mb, r, {-4.85f, 0, -0.4f}, -58.f, LecternCopy::CV, hv, "<b>E</b> &nbsp;·&nbsp; The CV — as posted on justinwoodring.com");
    plateOn(mb, 0, SX1, -1.f, -0.4f, 1.25f, "cv");
    // sconces on the shared wall, a chair and a table in the corner
    g_sconces.push_back(sconce(mb, 0, SX1, -1.f, 0.3f, 2.55f));
    g_sconces.push_back(sconce(mb, 0, SX1, -1.f, 1.9f, 2.55f));
    r.inst(MD_CHAIR_GOTHIC, {-9.75f, 0, -1.6f}, 0.f, 1.05f); r.col(-10.1f, -1.95f, -9.4f, -1.25f);   // facing the table beside it, its back to the north wall
    r.inst(MD_TABLE_SMALL, {-9.75f, 0, -0.75f}, -90.f, 0.75f); r.col(-10.1f, -1.1f, -9.4f, -0.4f);
    // This opened survey compass spans a palm across the dial, not across the raised lid.
    r.inst(MD_COMPASS, {-9.65f, 0.75f, -0.71f}, 58.f, 0.137f, 0, -1, V3{1,1,1}, false);
    // paintings
    hangPainting(mb, 0, SX0, 1.f, -1.7f, 2.2f, 0.6f, paintingMat("sargent_carolus"), 0.06f);
    hangPainting(mb, 0, SX0, 1.f, 1.7f, 2.2f, 0.6f, paintingMat("boldini_lady"), 0.06f);
    hangPainting(mb, 1, SZ1, -1.f, -4.8f, 2.1f, 0.55f, paintingMat("monet_sainte"), 0.06f);
}

// ================================================================================ the Atelier
static void languageCabinet(MeshBuilder& mb, Room& r){
    constexpr float face = AX1 - 0.13f, bottom = 1.47f, top = 2.54f, half = 1.30f;
    mb.box({face, bottom, -half}, {AX1, top, half}, M_WALNUT_DARK);
    frameOn(mb, 0, face, -1.f, 0.f, (bottom + top)*0.5f, 2.48f, 0.95f, 0.06f, P_FRAME, NP(P_FRAME), M_WALNUT);
    boxAxis(mb, 0, face - 0.008f, face, -1.24f, 1.24f, bottom + 0.06f, top - 0.06f, M_VELVET_GREEN);
    plateOn(mb, 0, face - 0.008f, -1.f, 0.f, 2.31f, "languages", 2.35f);
    pictureLight(mb,0,AX1,-1.f,0.f,2.70f);

    // Unnumbered cards in two rows; the atlas follows the order of the catalogue.
    constexpr const char* cards[][3] = {
        {"languages-1", "languages-2", "languages-3"},
        {"languages-4", "languages-5", "languages-6"},
    };
    for (int row = 0; row < NP(cards); ++row){
        const float y = 1.99f - 0.29f*row;
        boxAxis(mb, 0, face - 0.075f, face - 0.008f, -1.218f, 1.218f, y - 0.126f, y - 0.108f, M_WALNUT);
        boxAxis(mb, 0, face - 0.077f, face - 0.074f, -1.21f, 1.21f, y - 0.123f, y - 0.118f, M_BRASS);
        for (int col = 0; col < NP(cards[row]); ++col){
            const float z = 0.81f*(col - 1);
            boxAxis(mb, 0, face - 0.054f, face - 0.008f, z - 0.386f, z + 0.386f, y - 0.11f, y + 0.11f, M_WALNUT_DARK);
            boxAxis(mb, 0, face - 0.061f, face - 0.054f, z - 0.377f, z + 0.377f, y - 0.101f, y + 0.101f, M_BRASS);
            if (const PlateRect* card = plateRect(cards[row][col]))
                hangQuad(mb, 0, face - 0.062f, -1.f, z, y, 0.736f, 0.184f, M_PLATE, card);
        }
    }
    if (const int entry = g_content.entryByFile("languages"); entry >= 0)
        r.inter(face - 0.078f, bottom, -half, AX1, top, half, AC_JOURNAL, entry,
                "<b>E</b> &nbsp;·&nbsp; Languages by Affection — read the catalogue");
}

static void dessendreDisplay(MeshBuilder& mb, Room& r){
    // In the band between the spare canvases and the Wright painting.
    constexpr float left = 6.62f, right = 8.86f, bottom = 1.24f, top = 2.015f;
    constexpr float face = AZ0 + 0.042f;
    mb.box({left, bottom, AZ0 + 0.001f}, {right, top, face}, M_WALNUT_DARK);

    // A mounted view of the Parlour; the maker's mark and inscription share the left bay.
    mountedArt(mb, 1, face, 1.f, 8.17f, 1.625f, 1.096f, 0.685f,
               M_DESSENDRE_PARLOUR, 0.026f, P_BEAD, NP(P_BEAD), M_BRASS, 0.65f, 0.002f);
    mountedArt(mb, 1, face, 1.f, 7.13f, 1.70f, 0.388f, 0.388f,
               M_DESSENDRE_MARK, 0.020f, P_BEAD, NP(P_BEAD), M_BRASS, 0.65f, 0.002f);
    if (const PlateRect* inscription = plateRect("dessendre")){
        boxAxis(mb, 1, face, face + 0.012f, 6.83f, 7.43f, 1.30f, 1.46f, M_BRASS);
        hangQuad(mb, 1, face + 0.013f, 1.f, 7.13f, 1.38f, 0.576f, 0.144f, M_DESSENDRE_PLAQUE, inscription);
    }
    // Match the exhibit's warm highlights without adding another scene light.
    pictureLight(mb, 1, face, 1.f, 7.13f, 1.99f);

    if (const int entry = g_content.entryByFile("blog/dessendre"); entry >= 0)
        r.inter(left, bottom, AZ0, right, top, face + 0.014f, AC_JOURNAL, entry,
                "<b>E</b> &nbsp;·&nbsp; Dessendre — read “Dessendre: A Web You Can Walk Through”");
}

void buildAtelier(MeshBuilder& mb){
    Room r;
    Hole hso[1] = {{6.2f, 8.8f, 0.8f, 3.2f}};
    Hole hd[1] = {{-0.55f, 0.55f, 0.f, 2.5f}};
    // south, with the great studio window
    wall(mb, 1, AZ1, AZ1 + 0.2f, AX0, AX1, 0.f, 1.1f, M_WALNUT, hso, 1);
    wall(mb, 1, AZ1, AZ1 + 0.2f, AX0, AX1, 1.1f, AH + 0.3f, M_PLASTER, hso, 1, false);
    masonry(mb, 1, AZ1 + 0.3f, AZ1 + 0.2f, AX0, EX1, hso, 1);
    window(mb, 1, AZ1, AZ1 + 0.3f, hso[0], -1.f, false, M_CANVAS);
    // north
    wall(mb, 1, AZ0 - 0.2f, AZ0, AX0, AX1, 0.f, 1.1f, M_WALNUT, nullptr, 0);
    wall(mb, 1, AZ0 - 0.2f, AZ0, AX0, AX1, 1.1f, AH + 0.3f, M_PLASTER, nullptr, 0, false);
    masonry(mb, 1, AZ0 - 0.3f, AZ0 - 0.2f, AX0, EX1);
    // east
    wall(mb, 0, AX1, AX1 + 0.2f, AZ0, AZ1, 0.f, 1.1f, M_WALNUT, nullptr, 0);
    wall(mb, 0, AX1, AX1 + 0.2f, AZ0, AZ1, 1.1f, AH + 0.3f, M_PLASTER, nullptr, 0, false);
    masonry(mb, 0, EX1, AX1 + 0.2f, AZ0 - 0.3f, AZ1 + 0.3f);
    // the shared wall's atelier face
    wall(mb, 0, AX0 - 0.005f, AX0, AZ0, AZ1, 0.f, 1.1f, M_WALNUT, hd, 1, false);
    wall(mb, 0, AX0 - 0.005f, AX0, AZ0, AZ1, 1.1f, AH + 0.3f, M_PLASTER, hd, 1, false);
    // trims
    trim(mb, 1, AZ1, -1.f, AX0, AX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, hso, 1);
    trim(mb, 1, AZ1, -1.f, AX0, AX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, hso, 1);
    trim(mb, 1, AZ0, 1.f, AX0, AX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, nullptr, 0);
    trim(mb, 1, AZ0, 1.f, AX0, AX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, nullptr, 0);
    trim(mb, 0, AX1, -1.f, AZ0, AZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, nullptr, 0);
    trim(mb, 0, AX1, -1.f, AZ0, AZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, nullptr, 0);
    const Hole atelierDoorTrim = casingClearance(hd[0],DOOR_CASE);
    trim(mb, 0, AX0, 1.f, AZ0, AZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, &atelierDoorTrim, 1);
    trim(mb, 0, AX0, 1.f, AZ0, AZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, &atelierDoorTrim, 1);
    // The four ceiling panels stop at the well; its single continuous lining rises to the roof.
    constexpr float sx0 = 5.8f, sx1 = 7.2f, sz0 = -1.4f, sz1 = 1.4f;
    mb.rect(2, AH, AX0, AX1, AZ0, sz0, -1, M_PLASTER);
    mb.rect(2, AH, AX0, AX1, sz1, AZ1, -1, M_PLASTER);
    mb.rect(2, AH, AX0, sx0, sz0, sz1, -1, M_PLASTER);
    mb.rect(2, AH, sx1, AX1, sz0, sz1, -1, M_PLASTER);
    languageCabinet(mb, r);
    dessendreDisplay(mb, r);
    // Working light from the south window; the east wall display has a clear approach.
    constexpr float bx0 = 6.40f, bx1 = 8.72f, bz0 = 1.74f, bz1 = 2.39f, benchTop = 0.89f;
    mb.box({bx0, 0.83f, bz0}, {bx1, benchTop, bz1}, M_PLANKS_BROWN);
    for (float x : {bx0 + 0.06f, bx1 - 0.14f}) for (float z : {bz0 + 0.06f, bz1 - 0.14f})
        mb.box({x, 0.f, z}, {x + 0.08f, 0.83f, z + 0.08f}, M_WALNUT);
    mb.box({bx0 + 0.06f, 0.69f, bz0 + 0.06f}, {bx1 - 0.06f, 0.83f, bz0 + 0.12f}, M_WALNUT);
    mb.box({bx0 + 0.06f, 0.69f, bz1 - 0.12f}, {bx1 - 0.06f, 0.83f, bz1 - 0.06f}, M_WALNUT);
    for (float x : {bx0 + 0.06f, bx1 - 0.12f}){
        mb.box({x, 0.69f, bz0 + 0.11f}, {x + 0.06f, 0.83f, bz1 - 0.11f}, M_WALNUT);
        mb.box({x, 0.21f, bz0 + 0.11f}, {x + 0.06f, 0.27f, bz1 - 0.11f}, M_WALNUT);
    }
    mb.box({bx0 + 0.12f, 0.21f, bz1 - 0.14f}, {bx1 - 0.12f, 0.27f, bz1 - 0.08f}, M_WALNUT);
    r.col(bx0, bz0, bx1, bz1);

    const V3 bulb{7.50f, 1.44f, 2.03f};
    const V3 lampBase{bulb.x, benchTop, 2.26f};
    mb.lathe(lampBase, DISC, NP(DISC), 16, M_BRASS);
    const V3 elbow = lampBase + UP*0.65f;
    rod(mb, lampBase + UP*0.012f, elbow, 0.016f, M_BRASS);
    rod(mb, elbow, bulb + UP*0.139f, 0.014f, M_BRASS);
    mb.lathe(bulb, SHADE, NP(SHADE), 20, M_ENAMEL);
    mb.cyl(bulb + UP*0.126f, 0.039f, 0.025f, 12, M_BRASS);
    mb.sphere(bulb, 0.026f, 6, 12, M_GLOW_WARM);
    openBook(mb, {7.41f, benchTop + 0.045f, 1.99f}, 168.f, 0.14f, 0.26f, M_TINT_4, 0.f);
    mb.cyl({7.88f, benchTop, 2.16f}, 0.093f, 0.012f, 20, M_PAPER);
    mb.torus({7.88f, benchTop + 0.015f, 2.16f}, 0.084f, 0.010f, 24, 8, M_PAPER);
    rod(mb, {7.73f, benchTop + 0.010f, 2.24f}, {7.97f, benchTop + 0.025f, 2.16f}, 0.009f, M_WALNUT_DARK);
    rod(mb, {7.97f, benchTop + 0.025f, 2.16f}, {8.02f, benchTop + 0.028f, 2.143f}, 0.010f, M_BRASS);
    rod(mb, {8.02f, benchTop + 0.028f, 2.143f}, {8.055f, benchTop + 0.019f, 2.131f}, 0.008f, M_TINT_4);

    // Slatron's optical reader and three slide drawers; the controls face the aisle.
    const V3 st{6.82f, benchTop, 1.76f};
    auto casePart = [&](V3 lo, V3 hi, int mat){ mb.box(st + lo, st + hi, mat); };
    casePart({-.38f, 0.f, -.025f}, {.38f, .038f, .42f}, M_WALNUT_DARK);
    casePart({-.36f, .038f, 0.f}, {.36f, .42f, .40f}, M_WALNUT);
    casePart({-.365f, .42f, -.012f}, {.365f, .448f, .411f}, M_WALNUT_DARK);
    casePart({-.344f, .05f, -.006f}, {.344f, .412f, 0.f}, M_WALNUT_DARK);
    for (float y : {.05f, .401f})
        casePart({-.344f, y, -.010f}, {.344f, y + .006f, -.005f}, M_BRASS);
    for (float x : {-.32f, .32f}) for (float y : {.068f, .385f}){
        const V3 screw = st + V3{x, y, -.006f};
        rod(mb, screw, screw - V3{0, 0, .006f}, .009f, M_BRASS);
    }
    for (int i = 0; i < 3; ++i){
        const float y = .11f + .09f*i;
        casePart({.048f, y, -.021f}, {.295f, y + .066f, -.006f}, M_BRASS);
        casePart({.055f, y + .006f, -.024f}, {.287f, y + .060f, -.021f}, M_IRON);
        const int sleeve[] = {M_VELVET_GREEN, M_TINT_4, M_PAPER};
        casePart({.095f, y + .014f, -.029f}, {.262f, y + .052f, -.024f}, sleeve[i]);
        casePart({.071f, y + .022f, -.036f}, {.132f, y + .044f, -.028f}, M_BRASS);
    }
    const V3 lens = st + V3{-.135f, .233f, -.006f};
    rod(mb, lens, lens - V3{0, 0, .021f}, .131f, M_BRASS, 32);
    rod(mb, lens - V3{0, 0, .020f}, lens - V3{0, 0, .059f}, .112f, M_IRON, 32);
    T.clear();
    T.torus({0, 0, 0}, .103f, .006f, 32, 8, M_BRASS);
    mb.add(T, M4::mul(M4::translate(lens - V3{0, 0, .061f}), M4::rotX(-PI*.5f)));
    rod(mb, lens - V3{0, 0, .058f}, lens - V3{0, 0, .063f}, .091f, M_OBSIDIAN, 32);
    rod(mb, lens - V3{0, 0, .062f}, lens - V3{0, 0, .064f}, .026f, M_GLOW_WARM, 20);
    plateOn(mb, 1, bz0 + .06f, -1.f, st.x, .76f, "station");
    r.inter(st.x - .41f, .72f, st.z - .07f, st.x + .41f, 1.36f, st.z + .47f, AC_CUSTOM, HA_SLATRON,
            "<b>E</b> &nbsp;·&nbsp; Slatron — examine the workbench");

    // Past work lives in two small archival cases at the end of the bench.
    constexpr float archiveX = 8.37f, archiveFront = 1.91f;
    mb.box({8.10f, benchTop, 1.87f}, {8.64f, 0.961f, 2.25f}, M_TINT_5);
    mb.box({8.095f, 0.961f, 1.865f}, {8.645f, 0.979f, 2.255f}, M_TINT_5);
    plateOn(mb, 1, 1.87f, -1.f, archiveX, 0.927f, "autopilotv", 0.40f);
    mb.box({8.17f, 0.979f, archiveFront}, {8.57f, 1.105f, 2.23f}, M_TINT_4);
    mb.box({8.16f, 1.105f, archiveFront - 0.01f}, {8.58f, 1.135f, 2.24f}, M_TINT_4);
    plateOn(mb, 1, archiveFront, -1.f, archiveX, 1.033f, "cardindex", 0.72f);
    if (const int entry = g_content.entryByFile("blog/rewriting-the-capibara-web-api-in-rust"); entry >= 0)
        r.inter(8.14f, 0.979f, 1.884f, 8.60f, 1.15f, 2.255f, AC_JOURNAL, entry,
                "<b>E</b> &nbsp;·&nbsp; Capibara archive — read “In Praise of Shuttle”");
    // the orrery (its rings and orbs turn every frame)
    const V3 OC = g_orreryC;
    mb.frustum({OC.x, 0.f, OC.z}, 1.24f, 1.24f, 1.14f, 1.14f, 0.12f, M_MARBLE_B);
    mb.lathe({OC.x, 0.12f, OC.z}, ORRERY_PED, NP(ORRERY_PED), 28, M_IRON);
    mb.cyl({OC.x, OC.y - 0.4f, OC.z}, 0.035f, 0.45f, 12, M_BRASS);
    r.col(OC.x - 0.6f, OC.z - 0.6f, OC.x + 0.6f, OC.z + 0.6f);
    labelStand(mb, {OC.x + 1.4f, 0, OC.z + 0.9f}, -140.f, "orrery");
    r.inter(OC.x-.63f,.3f,OC.z-.63f,OC.x+.63f,2.65f,OC.z+.63f,AC_JOURNAL,g_content.entryByFile("blog/getting_started_in_quantum_computing"),
            "<b>E</b> &nbsp;·&nbsp; The Qubit Simulator — read “Getting Started in Quantum Computing”");
    // the cipher bureau
    float cz = AZ0 + 0.29f;
    mb.box({4.87f, 0.f, cz - 0.21f}, {6.39f, 0.12f, cz + 0.29f}, M_WALNUT_DARK);
    mb.box({4.92f, 0.12f, cz - 0.19f}, {6.34f, 0.74f, cz + 0.26f}, M_WALNUT);
    mb.box({4.87f, 0.74f, cz - 0.21f}, {6.39f, 0.80f, cz + 0.29f}, M_WALNUT_DARK);
    for (float x : {4.97f, 5.67f}){
        mb.box({x, 0.16f, cz + 0.26f}, {x + 0.62f, 0.58f, cz + 0.28f}, M_WALNUT_DARK);
        V3 handle{x + 0.31f, 0.48f, cz + 0.28f};
        rod(mb, handle, handle + V3{0, 0, 0.025f}, 0.018f, M_BRASS);
    }
    r.col(4.87f, cz - 0.21f, 6.39f, cz + 0.29f);
    plateOn(mb, 1, cz + 0.26f, 1.f, 5.63f, 0.655f, "cipher", 0.8f);
    const V3 dial = kCipherDial;
    mb.cyl(dial - UP*0.03f, 0.244f, 0.03f, 48, M_BRASS);
    mb.torus(dial - UP*0.003f, 0.236f, 0.007f, 48, 6, M_BRASS);
    for (float rr : {0.164f, 0.120f, 0.075f}) mb.torus(dial, rr, 0.002f, 40, 6, M_IRON);
    mb.cyl(dial, 0.016f, 0.014f, 16, M_BRASS);
    mb.box({5.72f, 0.80f, cz - 0.14f}, {6.26f, 0.90f, cz + 0.21f}, M_WALNUT);
    M4 panel = M4::mul(M4::translate({5.99f, 0.88f, cz + 0.05f}), M4::rotX(-0.17f));
    T.clear(); T.box({-0.245f, 0.f, -0.055f}, {0.245f, 0.63f, 0.055f}, M_WALNUT_DARK); mb.add(T, panel);
    for (int k = 0; k < 3; k++){
        V3 face{0.f, 0.13f + 0.18f*k, 0.054f};
        rod(mb, panel.point(face), panel.point(face + V3{0, 0, 0.023f}), 0.065f, M_BRASS, 24);
        rod(mb, panel.point(face + V3{0, 0.025f, 0.075f}), panel.point(face + V3{0, 0.025f, 0.080f}), 0.010f,
            k == 2 ? M_GLOW_COOL : M_IRON);
    }
    r.inter(4.87f, 0.5f, AZ0, 6.39f, 1.6f, cz + 0.31f, AC_JOURNAL, g_content.entryByFile("blog/policed-agency"), "<b>E</b> &nbsp;·&nbsp; aipolctl — the cipher bureau · read “What It Means to Police AI Agency”");

    // The studio's timepiece stands on its own shallow shelf, above the cipher instrument.
    constexpr float clockShelfY = 1.87f, clockShelfX = 5.62f;
    mb.box({clockShelfX - 0.29f, clockShelfY - 0.035f, AZ0},
           {clockShelfX + 0.29f, clockShelfY, AZ0 + 0.24f}, M_WALNUT);
    for (float x : {clockShelfX - 0.19f, clockShelfX + 0.19f}){
        mb.box({x - 0.015f, clockShelfY - 0.19f, AZ0}, {x + 0.015f, clockShelfY - 0.035f, AZ0 + 0.02f}, M_WALNUT_DARK);
        rod(mb, {x, clockShelfY - 0.17f, AZ0 + 0.015f}, {x, clockShelfY - 0.027f, AZ0 + 0.19f}, 0.012f, M_BRASS);
    }
    r.inst(MD_MANTEL_CLOCK, {clockShelfX, clockShelfY, AZ0 + 0.122f}, 0.f, 0.208f, 0, -1, V3{1,1,1}, false);

    // the brevet wall
    for (int rr = 0; rr < 2; rr++) for (int c = 0; c < 4; c++) smallFrame(mb, 1, AZ1, -1.f, 4.72f + 0.42f*c, 1.55f + 0.5f*rr, 0.32f, 0.42f, M_BREVET);   // the wall's only solid stretch, west of the window
    plateOn(mb, 1, AZ1, -1.f, 5.35f, 1.02f, "brevets");
    // The braced tripod, inclined mast and two canvas clamps share one local frame.
    const V3 e{5.16f, 0, 1.54f};
    const M4 easel = M4::mul(M4::translate(e), M4::rotY(2.45f));
    constexpr float tilt = 12.f*PI/180.f, seat = 0.81f;
    const float slope = std::tan(tilt);
    auto legZ = [slope](float y){ return 0.12f - slope*y; };
    T2.clear();
    for (float side : {-1.f, 1.f})
        rod(T2, {side*0.38f, 0.004f, legZ(0.f)}, {side*0.065f, 1.81f, legZ(1.81f)}, 0.034f, M_PLANKS, 4);
    rod(T2, {0.f, 0.004f, -0.68f}, {0.f, 1.79f, legZ(1.79f) - 0.026f}, 0.029f, M_PLANKS, 4);
    T2.box({-0.114f, 1.75f, legZ(1.79f) - 0.055f}, {0.114f, 1.815f, legZ(1.79f) + 0.022f}, M_WALNUT);
    constexpr float braceY = 0.53f;
    T2.box({-0.275f, braceY - 0.025f, legZ(braceY) - 0.023f},
           {0.275f, braceY + 0.025f, legZ(braceY) + 0.023f}, M_WALNUT);
    const float rearZ = mixf(-0.68f, legZ(1.79f) - 0.026f, braceY/1.79f);
    T2.box({-0.017f, braceY - 0.016f, rearZ},
           {0.017f, braceY + 0.016f, legZ(braceY)}, M_WALNUT);
    const float trayZ = legZ(seat);
    T2.box({-0.54f, seat - 0.10f, trayZ - 0.04f}, {0.54f, seat, trayZ + 0.105f}, M_WALNUT);
    T2.box({-0.54f, seat, trayZ + 0.079f}, {0.54f, seat + 0.022f, trayZ + 0.105f}, M_WALNUT);
    plateOn(T2, 1, trayZ + 0.105f, 1.f, 0.f, seat - 0.05f, "bell-study", 0.65f);
    T.clear();
    T.box({-0.03f, -0.42f, -0.044f}, {0.03f, 1.04f, -0.006f}, M_WALNUT);
    T.boxFaces({-0.50f, 0.f, 0.f}, {0.50f, 0.80f, 0.042f}, M_CANVAS, 0x3d);
    hangQuad(T,1,.043f,1.f,0.f,.40f,1.f,.80f,M_WIP);
    T.box({-0.085f, 0.799f, -0.048f}, {0.085f, 0.852f, 0.061f}, M_WALNUT_DARK);
    T.box({-0.067f, 0.774f, 0.041f}, {0.067f, 0.818f, 0.061f}, M_WALNUT_DARK);
    rod(T, {0.f, 0.826f, 0.060f}, {0.f, 0.826f, 0.078f}, 0.018f, M_BRASS);
    T2.add(T, M4::mul(M4::translate({0.f, seat, trayZ + 0.007f}), M4::rotX(-tilt)));
    mb.add(T2, easel);
    r.col(e.x - 0.47f, e.z - 0.43f, e.x + 0.48f, e.z + 0.55f);

    const V3 candle{5.91f, 0.f, 2.14f};
    mb.lathe(candle, STAND, NP(STAND), 16, M_IRON);
    mb.lathe(candle + UP*0.805f, CUP, NP(CUP), 16, M_BRASS);
    mb.cyl(candle + UP*0.854f, 0.022f, 0.259f, 12, M_WAX);
    mb.cyl(candle + UP*1.113f, 0.003f, 0.018f, 6, M_IRON);
    mb.ellipsoid(candle + UP*1.145f, {0.011f, 0.023f, 0.011f}, 8, 12, M_GLOW_WARM);
    r.col(candle.x - 0.13f, candle.z - 0.13f, candle.x + 0.13f, candle.z + 0.13f);
    // The spare canvases rest on the floor and lean against the wall, showing their stretchers.
    constexpr float lean = 0.18f, canvasH = 1.2f;
    for (int k = 0; k < 3; k++){
        float x = 7.63f + 0.96f*k;
        T.clear();
        T.box({-0.44f, 0.f, -0.018f}, {0.44f, canvasH, 0.008f}, M_CANVAS);
        for (float a : {-0.44f, 0.39f}) T.box({a, 0.f, 0.008f}, {a + 0.05f, canvasH, 0.030f}, M_WALNUT);
        for (float y : {0.f, 0.58f, 1.15f}) T.box({-0.39f, y, 0.008f}, {0.39f, y + 0.05f, 0.030f}, M_WALNUT);
        mb.add(T, M4::mul(M4::translate(V3{x, 0.006f, AZ0 + std::sin(lean)*canvasH + 0.018f}), M4::rotX(-lean)));
    }
    g_sconces.push_back(sconce(mb, 0, AX0, 1.f, 1.6f, 2.7f));
    // paintings
    hangPainting(mb, 1, AZ0, 1.f, 7.9f, 2.6f, 1.3f, paintingMat("wright_orrery"), 0.07f);
    hangPainting(mb, 0, AX1, -1.f, -1.9f, 2.45f, 0.7f, paintingMat("wright_air_pump"), 0.06f);
    hangPainting(mb, 1, AZ1, -1.f, 5.35f, 2.86f, 0.75f, paintingMat("redon_cyclops"), 0.06f);   // above the brevets, under the crown: it once hung over their top row
    hangPainting(mb, 1, AZ0, 1.f, 9.5f, 2.6f, 0.8f, paintingMat("tissot_october"), 0.06f);
}

// ================================================================================ the Library
void buildLibrary(MeshBuilder& mb){
    Room r;
    Hole hw[1] = {{-6.4f, -5.2f, 0.9f, 2.9f}};
    Hole ha[1] = {{-1.f, 1.f, 0.f, 3.4f}};
    // west
    wall(mb, 0, LX0 - 0.2f, LX0, LZ0, LZ1, 0.f, 1.1f, M_WALNUT, hw, 1);
    wall(mb, 0, LX0 - 0.2f, LX0, LZ0, LZ1, 1.1f, LH + 0.3f, M_VELVET_GREEN, hw, 1, false);
    masonry(mb, 0, LX0 - 0.3f, LX0 - 0.2f, EZ0, FZ0 - WT - 0.1f, hw, 1);
    window(mb, 0, LX0 - 0.3f, LX0, hw[0], 1.f, true, M_VELVET_GREEN);
    // east
    wall(mb, 0, LX1, LX1 + 0.2f, LZ0, LZ1, 0.f, 1.1f, M_WALNUT, nullptr, 0);
    wall(mb, 0, LX1, LX1 + 0.2f, LZ0, LZ1, 1.1f, LH + 0.3f, M_VELVET_GREEN, nullptr, 0, false);
    masonry(mb, 0, LX1 + 0.3f, LX1 + 0.2f, EZ0, FZ0 - WT - 0.1f);
    // north
    wall(mb, 1, LZ0 - 0.2f, LZ0, LX0, LX1, 0.f, 1.1f, M_WALNUT, nullptr, 0);
    wall(mb, 1, LZ0 - 0.2f, LZ0, LX0, LX1, 1.1f, LH + 0.3f, M_VELVET_GREEN, nullptr, 0, false);
    masonry(mb, 1, EZ0, LZ0 - 0.2f, LX0 - 0.3f, LX1 + 0.3f);
    // the shared wall's library face, around the arch
    wall(mb, 1, LZ1 - 0.005f, LZ1, LX0, LX1, 0.f, 1.1f, M_WALNUT, ha, 1, false);
    wall(mb, 1, LZ1 - 0.005f, LZ1, LX0, LX1, 1.1f, LH + 0.3f, M_VELVET_GREEN, ha, 1, false);
    // trims
    trim(mb, 0, LX0, 1.f, LZ0, LZ1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, hw, 1);
    trim(mb, 0, LX0, 1.f, LZ0, LZ1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, hw, 1);
    trim(mb, 0, LX0, 1.f, LZ0, LZ1, LH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, hw, 1);
    const Hole libraryDoorTrim = casingClearance(ha[0],ARCH_CASE);
    trim(mb, 1, LZ1, -1.f, LX0, LX1, 0.f, P_BASE, NP(P_BASE), M_WALNUT, &libraryDoorTrim, 1);
    trim(mb, 1, LZ1, -1.f, LX0, LX1, 1.1f, P_RAIL, NP(P_RAIL), M_WALNUT, &libraryDoorTrim, 1);
    trim(mb, 1, LZ1, -1.f, LX0, LX1, LH - 0.26f, P_CROWN, NP(P_CROWN), M_WALNUT, &libraryDoorTrim, 1);
    beamedCeiling(mb, LX0, LX1, LZ0, LZ1, LH, 1.15f);
    // shelves: the east wall, the north wall, and two short runs either side of the window
    std::vector<ShelfRun> runs;
    shelfUnit(mb, {LX1, 0, -3.5f}, {0,0,-1}, 4.3f, 0.32f, 2.6f, 0.44f, runs, M_WALNUT_DARK);       // 0..4
    shelfUnit(mb, {2.3f, 0, LZ0}, {-1,0,0}, 4.6f, 0.32f, 2.6f, 0.44f, runs, M_WALNUT_DARK);        // 5..9 (the depth runs along cross(up, dir): into the room)
    shelfUnit(mb, {LX0, 0, -7.8f}, {0,0,1}, 1.3f, 0.32f, 2.6f, 0.44f, runs, M_WALNUT_DARK);        // 10..14
    shelfUnit(mb, {LX0, 0, -5.0f}, {0,0,1}, 1.45f, 0.32f, 2.6f, 0.44f, runs, M_WALNUT_DARK);       // 15..19
    // The physical shelves hold the site's entries; the camp and cabinet readings have their own stations.
    int n = 0, journals = 0, research = 0;
    for (const auto& e : g_content.entries){
        if (e.kind != "journal" && e.kind != "research" && e.kind != "essay") break;
        ++n;
        if (e.kind == "journal") ++journals;
        else if (e.kind == "research") ++research;
    }
    fillShelf(mb, runs[2], journals, research, 0.1f, 4.2f);
    fillShelf(mb, runs[6], journals + research, n - journals - research, 0.1f, 4.5f);
    fillShelf(mb, runs[7], 0, 0, 0.1f, 4.5f);
    fillShelf(mb, runs[11], 0, journals, 0.1f, 1.2f);
    fillShelf(mb, runs[16], 0, 0, 0.1f, 1.35f);
    fillShelf(mb, runs[3], 0, 0, 0.1f, 4.2f);
    fillShelf(mb, runs[8], 0, 0, 0.1f, 4.5f);
    { std::vector<bool> filled(runs.size(), false); for (int i : {2, 6, 7, 11, 16, 3, 8}) filled[i] = true;   // the rest of the shelves hold the house's own books
      for (size_t i = 0; i < runs.size(); i++) if (!filled[i]) fillShelf(mb, runs[i], 0, 0, 0.1f, runs[i].length - 0.3f); }
    r.col(LX1 - 0.36f, -7.85f, LX1, -3.45f); r.col(-2.35f, LZ0, 2.35f, LZ0 + 0.36f);
    r.col(LX0, -7.85f, LX0 + 0.36f, -6.45f); r.col(LX0, -5.05f, LX0 + 0.36f, -3.5f);
    // the reading stand with the open Journal
    lectern(mb, r, {0,.012f,-5.6f}, 0.f, LecternCopy::Journal, 0, "<b>E</b> &nbsp;·&nbsp; The Journal — the writing archive");
    // the pendant lamp over the stand
    mb.cyl({0, 2.08f, -5.6f}, 0.008f, LH - 2.08f, 6, M_BRASS);
    T.clear(); T.lathe({0,0,0}, SHADE, NP(SHADE), 20, M_BRASS); mb.add(T, M4::mul(M4::translate(V3{0, 2.08f, -5.6f}), M4::scale(V3{1.6f,1.6f,1.6f})));
    mb.cyl({0, 2.06f, -5.6f}, 0.03f, 0.01f, 12, M_GLOW_WARM);
    // the reading chair by the window, its side table with the lamp
    armchair(r, {-1.4f,0,-5.0f}, {0,1.10f,-5.6f}, 4, "<b>E</b> &nbsp;·&nbsp; Sit — the reading chair");
    r.inst(MD_NIGHTSTAND, {-1.1f, 0, -3.99f}, 90.f, 0.70f); r.col(-1.45f, -4.34f, -0.75f, -3.64f);
    r.inst(MD_OIL_LAMP, {-1.1f, 0.70f, -3.79f}, 0.f, 0.50f, 0, -1, V3(1.f,1.f,1.f), false);
    tableBooks(mb, {-1.08f, 0.70f, -4.13f}, 64.f);
    // Paintings and the Journal's plate, on the solid wall beside the arch.
    hangPainting(mb, 1, LZ1, -1.f, -1.75f, 1.9f, 0.85f, paintingMat("bocklin_isle"), 0.07f);
    hangPainting(mb, 1, LZ1, -1.f, 1.75f, 1.9f, 0.9f, paintingMat("friedrich_sea"), 0.07f);
    plateOn(mb, 1, LZ1, -1.f, 1.75f, 1.28f, "journal", 1.2f);
}
