// atelier/builders.h — the house's dimensions, profiles and the small builders its rooms share.
#pragma once
#include "world.h"
#include "materials.h"
#include <cmath>
#include <functional>
#include <map>
#include <algorithm>

// ---------------- the plan, in metres ----------------
inline constexpr float FX0 = -4.f, FX1 = 4.f, FZ0 = -3.f, FZ1 = 3.f, FH = 4.4f;             // foyer
inline constexpr float FOYER_HEARTH_FACE = -3.55f;
inline constexpr float FOYER_HEARTH_SCONCE_HEIGHT = 2.43f;
inline constexpr float FOYER_HEARTH_SCONCE_Z[] = {0.39f, 2.61f};
inline constexpr float SX0 = -10.25f, SX1 = -4.25f, SZ0 = -2.5f, SZ1 = 2.5f, SH = 3.6f;    // salon d'honneur
inline constexpr float AX0 = 4.25f, AX1 = 10.25f, AZ0 = -2.5f, AZ1 = 2.5f, AH = 3.8f;      // atelier
inline constexpr float LX0 = -2.5f, LX1 = 2.5f, LZ0 = -8.f, LZ1 = -3.25f, LH = 3.2f;       // library
inline constexpr float WT = 0.25f;                                                         // an inside wall
inline constexpr float EAVE = 4.9f, RIDGE = 7.4f;
inline constexpr float CAMPS = -0.5f;                                                     // the camp ground
inline constexpr float EX0 = SX0 - 0.3f, EX1 = AX1 + 0.3f, EZ0 = LZ0 - 0.3f, EZ1 = 3.3f;   // the outside faces
inline const V3 FIRE{-1.6f, -0.5f, 13.0f};                                            // the campfire

// ---------------- moulding profiles (out, up) ----------------
inline const V2 P_BASE[]   = {{0,-0.003f},{0.045f,-0.003f},{0.045f,0.09f},{0.06f,0.12f},{0.025f,0.155f},{0.025f,0.17f},{0,0.17f}};
inline const V2 P_RAIL[]   = {{0,0},{0.03f,0},{0.05f,0.02f},{0.065f,0.045f},{0.05f,0.07f},{0.02f,0.085f},{0,0.085f}};
inline const V2 P_PIC[]    = {{0,0},{0.012f,0},{0.024f,0.03f},{0.024f,0.06f},{0.012f,0.08f},{0,0.08f}};   // 2.4 cm proud: a painting's canvas hangs 3 cm out, and must cover it
inline const V2 P_CROWN[]  = {{0,0},{0.06f,0},{0.06f,0.05f},{0.14f,0.14f},{0.20f,0.20f},{0.22f,0.26f},{0,0.26f}};
inline const V2 P_CASE[]   = {{0,0},{0.03f,0},{0.03f,0.07f},{0.06f,0.10f},{0.075f,0.13f},{0.075f,0.17f},{0,0.17f}};
inline const V2 P_GILT[]   = {{0,0},{0.02f,0},{0.045f,0.02f},{0.06f,0.05f},{0.07f,0.07f},{0.055f,0.09f},{0.035f,0.11f},{0.02f,0.13f},{0,0.13f}};
inline const V2 P_FRAME[]  = {{0,0},{0.012f,0},{0.028f,0.014f},{0.034f,0.026f},{0.018f,0.04f},{0,0.046f}};
inline const V2 P_BEAD[]   = {{0,0},{0.006f,0},{0.014f,0.014f},{0.008f,0.03f},{0,0.042f}};   // a panel's gilt bead: slim, 1.4 cm proud, so a painting hung over it covers it
inline const V2 COLUMN_BASE[] = {{0.30f,0},{0.30f,0.06f},{0.26f,0.09f},{0.29f,0.13f},{0.29f,0.18f}};
inline const V2 COLUMN_SHAFT[] = {{0.235f,0.36f},{0.225f,0.46f},{0.21f,2.80f}};
inline const V2 COLUMN_CAP[] = {{0.24f,0},{0.27f,0.05f},{0.29f,0.10f},{0.27f,0.16f},{0.30f,0.20f},{0.32f,0.26f},{0.32f,0.30f}};
inline const V2 ORRERY_PED[] = {{0.46f,0},{0.46f,0.06f},{0.36f,0.08f},{0.36f,0.14f},{0.16f,0.20f},{0.13f,0.30f},{0.15f,0.36f},{0.065f,0.45f},{0.055f,1.10f},{0.11f,1.14f},{0.14f,1.18f},{0.08f,1.23f},{0.08f,1.30f},{0.0f,1.32f}};
inline const V2 LECTERN_COL[] = {
    {0.135f,0},{0.135f,0.025f},{0.110f,0.045f},{0.110f,0.075f},{0.085f,0.095f},
    {0.070f,0.16f},{0.062f,0.23f},{0.077f,0.27f},{0.077f,0.29f},{0.060f,0.31f},
    {0.053f,0.65f},{0.062f,0.75f},{0.079f,0.78f},{0.079f,0.80f},{0.110f,0.84f},
    {0.095f,0.87f},{0.085f,0.91f}
};
inline const V2 CUP[] = {{0.02f,0},{0.06f,0.01f},{0.065f,0.03f},{0.03f,0.035f},{0.025f,0.05f}};
inline const V2 DISC[] = {{0,0},{0.10f,0},{0.10f,0.018f},{0,0.018f}};
inline const V2 ANDIRON[] = {{0.10f,0},{0.10f,0.02f},{0.03f,0.03f},{0.03f,0.42f},{0.055f,0.44f},{0.065f,0.48f},{0.04f,0.52f},{0.0f,0.58f}};
inline const V2 FINIAL[] = {{0.0f,0},{0.03f,0.02f},{0.035f,0.06f},{0.02f,0.10f},{0.0f,0.13f}};
inline const V2 CANOPY[] = {{0.02f,0},{0.09f,0.04f},{0.11f,0.08f},{0.0f,0.09f}};
inline const V2 MEDALLION[] = {{0.75f,0},{0.75f,-0.03f},{0.62f,-0.03f},{0.62f,-0.06f},{0.5f,-0.06f},{0.5f,-0.09f},{0.3f,-0.09f},{0.3f,-0.11f},{0.0f,-0.11f}};
inline const V2 STAND[] = {{0.13f,0},{0.13f,0.015f},{0.119f,0.021f},{0.039f,0.021f},
                           {0.025f,0.035f},{0.018f,0.085f},{0.016f,0.754f},{0.022f,0.770f},{0.027f,0.777f}};
inline const V2 BOULDER[] = {{0.0f,0},{0.52f,0.02f},{0.72f,0.16f},{0.68f,0.36f},{0.50f,0.56f},{0.24f,0.70f},{0.0f,0.74f}};
inline const V2 POT[]     = {{0.0f,0},{0.16f,0.0f},{0.21f,0.05f},{0.23f,0.14f},{0.20f,0.24f},{0.15f,0.30f},{0.17f,0.32f},{0.0f,0.32f}};
inline const V2 BALUSTER[] = {{0.05f,0},{0.05f,0.04f},{0.03f,0.07f},{0.055f,0.18f},{0.06f,0.30f},{0.04f,0.46f},{0.03f,0.56f},{0.045f,0.62f},{0.045f,0.66f},{0.03f,0.70f},{0.03f,0.73f}};
inline const V2 HORN[]    = {{0.012f,0},{0.014f,0.10f},{0.02f,0.20f},{0.035f,0.30f},{0.065f,0.38f},{0.11f,0.44f},{0.13f,0.47f},{0.14f,0.48f}};
inline const V2 SHADE[]   = {{0.03f,0.14f},{0.05f,0.12f},{0.09f,0.06f},{0.16f,0.0f},{0.165f,0.0f},{0.095f,0.065f},{0.055f,0.125f},{0.035f,0.145f}};
#define NP(a) (int)(sizeof(a)/sizeof(a[0]))

inline MeshBuilder T, T2;                       // scratch for templated parts
inline const V3 UP{0,1,0};

// ---------------- the shared state the rooms fill ----------------
inline std::vector<V3> g_sconces;               // the tips of the sconces' candles, where their flames burn
inline std::vector<V3> g_lanternGlows;          // lantern lights that get a halo every frame
inline std::vector<V3> g_blossoms;              // the night blossoms, drawn as sprites every frame
inline V3 g_orreryC{7.2f, 1.9f, 0.f};           // the orrery's centre
inline const V3 kCipherDial{5.26f, 0.83f, AZ0 + 0.30f};
inline constexpr float PIANO_X = 2.60f, PIANO_BENCH_Z = -1.84f, PIANO_LID_Y = 1.325f;
inline const V3 PIANO_CANDLE{2.10f, PIANO_LID_Y, -2.76f};
V3 campCoffeeLamp();
struct Spine { V3 c; V3 dir; float w, h; };
inline std::vector<Spine> g_spines;             // one per journal entry, for the read stamps

// a room builder's handles on the world
struct Room {
    World& W = theWorld();
    void col(float x0, float z0, float x1, float z1){ W.cols.push_back({std::min(x0,x1), std::min(z0,z1), std::max(x0,x1), std::max(z0,z1)}); }
    void inter(float x0,float y0,float z0,float x1,float y1,float z1,int type,int arg,std::string l){ W.inters.push_back({std::min(x0,x1),std::min(y0,y1),std::min(z0,z1),std::max(x0,x1),std::max(y0,y1),std::max(z0,z1),type,arg,l}); }
    void inst(int m, V3 pos, float yaw, float h, int roll = 0, int node = -1, V3 dye = V3(1.f, 1.f, 1.f), bool collide = true){ W.props.push_back({m, pos, yaw, h, roll, node, dye, collide}); }
    int seat(V3 eye, float yawDeg, int id, float pitch = 0.f){
        W.seats.push_back({eye, yawDeg, id, pitch});
        return HA_SIT_FIRST + id - 1;
    }
};

// ---------------- small builders ----------------
struct Hole { float a0, a1, y0, y1; };
inline int holeAt(const Hole* h, int n, float s, float e){ for (int i = 0; i < n; i++) if (h[i].a0 <= s + 1e-4f && h[i].a1 >= e - 1e-4f) return i; return -1; }
// the solid pieces of a wall: full-height stretches between holes, and what lies under and over each hole
template<class F> inline void wallPieces(float a0, float a1, float y0, float y1, const Hole* holes, int nh, F emit){
    std::vector<float> bp{a0, a1};
    for (int i = 0; i < nh; i++){ bp.push_back(clampf(holes[i].a0, a0, a1)); bp.push_back(clampf(holes[i].a1, a0, a1)); }
    std::sort(bp.begin(), bp.end()); bp.erase(std::unique(bp.begin(), bp.end()), bp.end());
    for (size_t k = 0; k + 1 < bp.size(); k++){
        float s = bp[k], e = bp[k+1]; if (e - s < 1e-4f) continue;
        int hi = holeAt(holes, nh, s, e);
        if (hi < 0){ emit(s, e, y0, y1, true); continue; }
        if (holes[hi].y0 > y0 + 1e-4f) emit(s, e, y0, holes[hi].y0, false);
        if (holes[hi].y1 < y1 - 1e-4f) emit(s, e, holes[hi].y1, y1, false);
    }
}
// axis 0: the wall runs along z between x = p0 and p1 (its faces look ±x); axis 1: along x between z = p0 and p1
inline void boxAxis(MeshBuilder& mb, int axis, float p0, float p1, float s, float e, float ylo, float yhi, int mat){
    if (axis == 0) mb.box({std::min(p0,p1), ylo, std::min(s,e)}, {std::max(p0,p1), yhi, std::max(s,e)}, mat);
    else mb.box({std::min(s,e), ylo, std::min(p0,p1)}, {std::max(s,e), yhi, std::max(p0,p1)}, mat);
}
inline void quadAxis(MeshBuilder& mb, int axis, float p, float a0, float a1, float y0, float y1, int mat){
    if (axis == 0) mb.quad({p,y0,a0},{p,y0,a1},{p,y1,a1},{p,y1,a0}, {1,0,0}, 0,0,1,1,mat);
    else mb.quad({a0,y0,p},{a1,y0,p},{a1,y1,p},{a0,y1,p}, {0,0,1}, 0,0,1,1,mat);
}
// an upright rectangle on a wall face carrying a material with uv 0..1 (a document, a canvas, a plate region)
inline void hangQuad(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, float h, int mat, const PlateRect* r = nullptr){
    float u0 = 0.f, v0 = 0.f, u1 = 1.f, v1 = 1.f;
    if (r){ u0 = r->u0; v0 = r->v0; u1 = r->u1; v1 = r->v1; }
    V3 n = axis == 0 ? V3{side, 0, 0} : V3{0, 0, side};
    V3 rt = cross(UP, n);                                   // the viewer's right when facing the wall
    V3 c = axis == 0 ? V3{p, yc, ac} : V3{ac, yc, p};
    V3 tl = c - rt*(w*0.5f) + UP*(h*0.5f), tr = tl + rt*w;
    mb.quad(tl, tr, tr - UP*h, tl - UP*h, n, u0, v0, u1, v1, mat);
}
// Follow matching outer and inner edges so adjoining rails share their complete mitre.
inline void mouldedRail(MeshBuilder& mb, V3 a, V3 b, V3 ai, V3 bi, V3 out, const V2* prof, int n, int mat, float relief = 1.f, float lip = 0.f){
    V3 ab = b - a, da = ai - a, db = bi - b;
    float length = len(ab);
    V3 dir = ab*(1.f/length), inset = (da + db)*0.5f;
    inset = inset - dir*dot(inset, dir);
    float width = len(inset);
    V3 in = inset*(1.f/width);
    float t0 = 0.f, d0 = prof[0].x*relief, arc = 0.f;
    for (int k = 1; k < n; k++){
        float t1 = prof[k].y/prof[n - 1].y, d1 = prof[k].x*relief + lip*t1;
        float dd = d1 - d0, dw = (t1 - t0)*width, step = std::sqrt(dd*dd + dw*dw);
        V3 normal = (out*dw - in*dd)*(1.f/step);
        V3 p0 = a + da*t0 + out*d0, p1 = b + db*t0 + out*d0;
        V3 p2 = b + db*t1 + out*d1, p3 = a + da*t1 + out*d1;
        if (dot(cross(dir, in), out) > 0.f) mb.quad(p1, p0, p3, p2, normal, length, arc, 0.f, arc + step, mat);
        else mb.quad(p0, p1, p2, p3, normal, 0.f, arc, length, arc + step, mat);
        t0 = t1; d0 = d1; arc += step;
    }
}
inline void frameOn(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, float h, float fw,
                    const V2* prof, int n, int mat, float relief = 1.f, float lip = 0.f, bool openBottom = false){
    float a0 = ac - w*0.5f, a1 = ac + w*0.5f, y0 = yc - h*0.5f, y1 = yc + h*0.5f;
    V3 out = axis == 0 ? V3{side, 0, 0} : V3{0, 0, side};
    auto P = [&](float a, float y){ return axis == 0 ? V3{p,y,a} : V3{a,y,p}; };
    float base = openBottom ? y0 : y0 - fw;
    V3 bl = P(a0 - fw, base), br = P(a1 + fw, base), tr = P(a1 + fw, y1 + fw), tl = P(a0 - fw, y1 + fw);
    V3 il = P(a0, y0), ir = P(a1, y0), it = P(a1, y1), iu = P(a0, y1);
    if (!openBottom) mouldedRail(mb, bl, br, il, ir, out, prof, n, mat, relief, lip);
    mouldedRail(mb, br, tr, ir, it, out, prof, n, mat, relief, lip);
    mouldedRail(mb, tr, tl, it, iu, out, prof, n, mat, relief, lip);
    mouldedRail(mb, tl, bl, iu, il, out, prof, n, mat, relief, lip);
}
inline void mountedArt(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, float h,
                       int art, float fw, const V2* prof, int n, int frame, float relief, float lip){
    frameOn(mb, axis, p, side, ac, yc, w, h, fw, prof, n, frame, relief, lip);
    hangQuad(mb, axis, p + side*lip, side, ac, yc, w, h, art);
}
inline void plateOn(MeshBuilder& mb, int axis, float p, float side, float ac, float y, const char* id, float scale = 1.f){
    const PlateRect* r = plateRect(id); if (!r) return;
    float w = 0.46f*scale, h = 0.115f*scale;
    boxAxis(mb, axis, p, p + side*0.012f, ac - w*0.5f - 0.012f, ac + w*0.5f + 0.012f, y - h*0.5f - 0.012f, y + h*0.5f + 0.012f, M_BRASS);
    hangQuad(mb, axis, p + side*0.013f, side, ac, y, w, h, M_PLATE, r);
}
// Extend an uncapped upright to the actual underside of its tilted tray.
inline void trayJoint(MeshBuilder& mb, V3 base, float r, float deckY, float thickness, float tilt, int seg, int mat){
    const float intercept = deckY - thickness/std::cos(tilt), slope = std::tan(tilt);
    V3 n0{1,0,0};
    for (int i = 0; i < seg; ++i){
        const float a = (i+1)*2.f*PI/seg;
        const V3 n1 = i+1 == seg ? V3{1,0,0} : V3{std::cos(a),0,std::sin(a)};
        const V3 p0 = base + n0*r, p1 = base + n1*r;
        mb.quadN(p0,n0,p1,n1,p1+UP*(intercept-slope*n1.z*r-base.y),n1,
                 p0+UP*(intercept-slope*n0.z*r-base.y),n0,mat);
        n0 = n1;
    }
}
inline void labelStand(MeshBuilder& mb, V3 pos, float yaw, const char* id){
    const PlateRect* r = plateRect(id); if (!r) return;
    constexpr float top = .83f, thickness = .013f, tilt = .62f;
    const M4 stand = M4::mul(M4::translate(pos), M4::rotY(yaw*PI/180.f));
    T.clear();
    T.lathe({0,0,0}, STAND, NP(STAND), 20, M_BRASS);
    trayJoint(T, UP*STAND[NP(STAND)-1].y, STAND[NP(STAND)-1].x, top, thickness, tilt, 20, M_BRASS);
    mb.add(T, stand);
    T.clear();
    T.box({-.19f,-thickness,-.088f}, {.19f,0,.088f}, M_BRASS);
    T.quad({-.18f,.001f,-.08f}, {.18f,.001f,-.08f}, {.18f,.001f,.08f}, {-.18f,.001f,.08f}, UP, r->u0, r->v0, r->u1, r->v1, M_PLATE);
    mb.add(T, M4::mul(stand, M4::mul(M4::translate(UP*top), M4::rotX(tilt))));
}
// a lathe over an arc: a0..a1 in radians (0 = +z, growing toward +x)
inline void arcLathe(MeshBuilder& mb, V3 base, const V2* prof, int n, int seg, float a0, float a1, int mat){
    for (int k = 0; k + 1 < n; k++){
        float r0=prof[k].x, y0=prof[k].y, r1=prof[k+1].x, y1=prof[k+1].y;
        float dr=r1-r0, dy=y1-y0, L=std::sqrt(dr*dr+dy*dy); if (L < 1e-6f) continue;
        float nx=dy/L, ny=-dr/L;
        for (int i = 0; i < seg; i++){
            float b0 = a0 + (a1 - a0)*i/seg, b1 = a0 + (a1 - a0)*(i+1)/seg, bm = (b0 + b1)*0.5f;
            V3 p0{base.x+std::cos(b0)*r0, base.y+y0, base.z+std::sin(b0)*r0}, p1{base.x+std::cos(b1)*r0, base.y+y0, base.z+std::sin(b1)*r0};
            V3 p2{base.x+std::cos(b1)*r1, base.y+y1, base.z+std::sin(b1)*r1}, p3{base.x+std::cos(b0)*r1, base.y+y1, base.z+std::sin(b0)*r1};
            mb.quad(p0,p1,p2,p3, {std::cos(bm)*nx, ny, std::sin(bm)*nx}, 0,0,1,1,mat);
        }
    }
}
inline void wall(MeshBuilder& mb, int axis, float p0, float p1, float a0, float a1, float y0, float y1, int mat, const Hole* holes, int nh, bool collide = true){
    wallPieces(a0, a1, y0, y1, holes, nh, [&](float s, float e, float ylo, float yhi, bool){
        boxAxis(mb, axis, p0, p1, s, e, ylo, yhi, mat);
        if (collide && ylo < 1.7f && yhi > 0.25f){
            if (axis == 0) theWorld().cols.push_back({std::min(p0,p1), s, std::max(p0,p1), e});
            else theWorld().cols.push_back({s, std::min(p0,p1), e, std::max(p0,p1)});
        }
    });
}
// a moulding along the face at p whose normal points to `side` (+1/-1). It runs wherever the wall is solid
// across the moulding's own height: over doors and windows, but not through a window's sill.
inline void trim(MeshBuilder& mb, int axis, float p, float side, float a0, float a1, float y, const V2* prof, int n, int mat, const Hole* holes, int nh, float scale = 1.f){
    float top = y; for (int k = 0; k < n; k++) top = std::fmax(top, y + prof[k].y*scale);
    wallPieces(a0, a1, 0.f, 12.f, holes, nh, [&](float s, float e, float ylo, float yhi, bool){
        if (ylo > y + 1e-3f || yhi < top - 1e-3f) return;
        V3 base, dir, out;
        if (axis == 0){ base = {p, y, side > 0.f ? s : e}; dir = {0, 0, side > 0.f ? 1.f : -1.f}; out = {side, 0, 0}; }
        else { base = {side > 0.f ? e : s, y, p}; dir = {side > 0.f ? -1.f : 1.f, 0, 0}; out = {0, 0, side}; }
        mb.sweep(base, dir, e - s, out, UP, prof, n, mat, scale);
    });
}
inline void rod(MeshBuilder& dst, V3 a, V3 b, float r, int mat, int seg = 8){
    V3 d = b - a; float length = len(d); if (length < 1e-5f) return;
    V3 axis = d*(1.f/length), u = norm(cross(std::fabs(axis.y) > 0.9f ? V3{1,0,0} : UP, axis)), v = cross(u, axis);
    V3 prev = u;
    for (int i = 0; i < seg; i++){
        float t0 = float(i)/seg, t1 = float(i + 1)/seg, angle = 2.f*PI*t1;
        V3 next = i + 1 == seg ? u : u*std::cos(angle) + v*std::sin(angle);
        V3 p0 = a + prev*r, p1 = a + next*r, p2 = b + next*r, p3 = b + prev*r;
        dst.quadN(p0,prev,p1,next,p2,next,p3,prev,t0,0,t1,0,t1,1,t0,1,mat);
        dst.tri(p1, p0, a, -axis, mat);
        dst.tri(p3, p2, b, axis, mat);
        prev = next;
    }
}
// a picture light over a frame: a brass plate, an arm, and a trough shade lying along the wall with its mouth down
inline void pictureLight(MeshBuilder& mb, int axis, float p, float side, float ac, float y){
    V3 face = axis == 0 ? V3{p, y + 0.07f, ac} : V3{ac, y + 0.07f, p}, out = axis == 0 ? V3{side, 0, 0} : V3{0, 0, side};
    T.clear(); T.lathe({0,0,0}, DISC, NP(DISC), 12, M_BRASS);
    mb.add(T, M4::mul(M4::translate(face), axis == 0 ? M4::rotZ(-side*1.5707963f) : M4::rotX(side*1.5707963f)));   // the lathe's axis turned to point out of the wall
    rod(mb, face, face + out*0.1f, 0.009f, M_BRASS, 8);
    T.clear(); T.lathe({0,0,0}, SHADE, NP(SHADE), 16, M_BRASS);
    V3 sc = axis == 0 ? V3{0.45f, 1.f, 2.4f} : V3{2.4f, 1.f, 0.45f};
    mb.add(T, M4::mul(M4::translate(face + out*0.1f + V3{0, -0.07f, 0}), M4::scale(sc)));
}
inline float vnoise(float x, float z){
    float xi = std::floor(x), zi = std::floor(z), xf = x - xi, zf = z - zi;
    xf = xf*xf*(3.f - 2.f*xf); zf = zf*zf*(3.f - 2.f*zf);
    auto h = [](float i, float k){ float s = std::sin(i*127.1f + k*311.7f) * 43758.5453f; return s - std::floor(s); };
    float a = h(xi, zi), b = h(xi + 1.f, zi), c = h(xi, zi + 1.f), d = h(xi + 1.f, zi + 1.f);
    return a + (b - a)*xf + (c - a)*zf + (a - b - c + d)*xf*zf;
}
float campH(float x, float z);                                                  // the camp ground's height
bool inHouse(float x, float z, float margin);
inline uint32_t hash1(uint32_t x){ x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline float rnd01(uint32_t s){ return (hash1(s) >> 8) * (1.f/16777216.f); }

// ---------------- architecture ----------------
inline void window(MeshBuilder& mb, int axis, float p0, float p1, Hole h, float inSide, bool curtains, int curtainMat){
    float pc = (p0 + p1)*0.5f, f = 0.06f, proud = 0.012f;
    float a0 = h.a0 + f, a1 = h.a1 - f, y0 = h.y0 + f, y1 = h.y1 - f;
    quadAxis(mb, axis, pc, a0, a1, y0, y1, M_GLASS);
    float c0 = p0 - proud, c1 = p1 + proud;
    boxAxis(mb, axis, c0, c1, h.a0 - proud, a0, h.y0 - proud, h.y1 + proud, M_WALNUT);
    boxAxis(mb, axis, c0, c1, a1, h.a1 + proud, h.y0 - proud, h.y1 + proud, M_WALNUT);
    boxAxis(mb, axis, c0, c1, a0, a1, h.y0 - proud, y0, M_WALNUT);
    boxAxis(mb, axis, c0, c1, a0, a1, y1, h.y1 + proud, M_WALNUT);
    float am = (a0 + a1)*0.5f, ym = y0 + (y1 - y0)*0.62f, mw = 0.022f;
    boxAxis(mb, axis, pc - 0.02f, pc + 0.02f, am - mw, am + mw, y0, y1, M_WALNUT);
    boxAxis(mb, axis, pc - 0.02f, pc + 0.02f, a0, am - mw, ym - mw, ym + mw, M_WALNUT);
    boxAxis(mb, axis, pc - 0.02f, pc + 0.02f, am + mw, a1, ym - mw, ym + mw, M_WALNUT);
    float pi = inSide > 0.f ? p1 : p0, po = inSide > 0.f ? p0 : p1;
    boxAxis(mb, axis, pi, pi + inSide*0.07f, h.a0 - 0.12f, h.a1 + 0.12f, h.y0 - 0.07f, h.y0 - 0.01f, M_WALNUT);
    // The masonry already closes the contact plane behind the sill.
    float edge = po - inSide*0.1f, lo = std::min(po,edge), hi = std::max(po,edge);
    float s = h.a0 - 0.1f, e = h.a1 + 0.1f, low = h.y0 - 0.09f, high = h.y0 - 0.01f;
    if (axis == 0) mb.boxFaces({lo,low,s}, {hi,high,e}, M_SANDSTONE, 63 ^ (inSide > 0.f ? 8 : 4));
    else mb.boxFaces({s,low,lo}, {e,high,hi}, M_SANDSTONE, 63 ^ (inSide > 0.f ? 2 : 1));
    if (curtains){
        float pr = pi + inSide*0.16f, yr = h.y1 + 0.14f;
        V3 a = axis == 0 ? V3{pr, yr, h.a0 - 0.26f} : V3{h.a0 - 0.26f, yr, pr}, b = axis == 0 ? V3{pr, yr, h.a1 + 0.26f} : V3{h.a1 + 0.26f, yr, pr};
        rod(mb, a, b, 0.016f, M_BRASS, 8);
        mb.lathe(a, FINIAL, NP(FINIAL), 8, M_BRASS); mb.lathe(b, FINIAL, NP(FINIAL), 8, M_BRASS);
        V3 span = axis == 0 ? V3{0, 0, 1} : V3{1, 0, 0}, out = axis == 0 ? V3{inSide, 0, 0} : V3{0, 0, inSide};
        for (V3 end : {a + span*0.08f, b - span*0.08f}) rod(mb, end - out*0.16f, end, 0.012f, M_BRASS);
        // each panel is cloth in three folds, hanging just under the rod, a little fuller at the hem
        const int n = 18; V3 inDir = axis == 0 ? V3{inSide, 0, 0} : V3{0, 0, inSide};
        for (int s = 0; s < 2; s++){
            float c0 = s ? h.a1 + 0.02f : h.a0 - 0.3f, c1 = s ? h.a1 + 0.3f : h.a0 - 0.02f, sgn = s ? 1.f : -1.f;
            for (int k = 0; k < 4; k++){
                float q = mixf(c0, c1, (k + 0.5f)*0.25f);
                V3 top = axis == 0 ? V3{pr, yr, q} : V3{q, yr, pr};
                rod(mb, top, top + out*(0.005f + 0.03f*std::sin((k + 0.5f)*0.75f*PI)) - UP*0.045f, 0.007f, M_BRASS);
            }
            V3 prevLo, prevHi; bool first = true;
            for (int k = 0; k <= n; k++){
                float t = (float)k/n, a = mixf(c0, c1, t), ph = t*3.f*PI;
                float depth = pi + inSide*(0.165f + 0.03f*std::sin(ph)), yBot = h.y0 - 0.35f + 0.025f*(1.f - std::fabs(std::sin(ph))), yTop = yr - 0.035f;
                V3 lo = axis == 0 ? V3{depth, yBot, a} : V3{a, yBot, depth}, hi = axis == 0 ? V3{depth, yTop, a} : V3{a, yTop, depth};
                if (!first){ V3 nn = norm(cross(V3{0,1,0}, (lo - prevLo)*sgn)); if (dot(nn, inDir) < 0.f) nn = -nn; mb.quad(prevLo, lo, hi, prevHi, nn, 0, 0, 1, 1, curtainMat); }
                prevLo = lo; prevHi = hi; first = false;
            }
        }
    }
}
inline constexpr float DOOR_CASE = .14f, ARCH_CASE = .17f;
inline Hole casingClearance(Hole h, float width){
    h.a0 -= width; h.a1 += width; h.y1 += width;
    return h;
}

// Continuous face joinery: stiles and rails surround bevelled panels rather than overlapping a slab.
inline void doorLeaf(MeshBuilder& mb, V3 hinge, float yaw, float w, float h){
    constexpr float half = .027f, stile = .101f;
    static const V2 panel[] = {{0,0},{.010f,.006f},{.012f,.014f},{.006f,.020f},{-.008f,.041f}};
    const float lower = h*.079f, rail0 = h*.405f, rail1 = h*.468f, upper = h*.947f;
    const float latch = w-stile*.53f, handleY = (rail0+rail1)*.5f;
    T.clear();
    T.boxFaces({0,0,-half},{w,h,half},M_WALNUT,4|8|16|32);
    for (float side : {-1.f,1.f}){
        const float p = side*half;
        auto face = [&](float x0,float x1,float y0,float y1){ T.rect(1,p,x0,x1,y0,y1,side,M_WALNUT); };
        auto inset = [&](float x0,float x1,float y0,float y1){
            constexpr float fw = .041f;
            frameOn(T,1,p,side,(x0+x1)*.5f,(y0+y1)*.5f,x1-x0-2*fw,y1-y0-2*fw,fw,panel,NP(panel),M_WALNUT);
            T.rect(1,p-side*.008f,x0+fw,x1-fw,y0+fw,y1-fw,side,M_WALNUT_DARK);
        };
        face(0,stile,0,h); face(w-stile,w,0,h);
        face(stile,w-stile,0,lower); face(stile,w-stile,rail0,rail1); face(stile,w-stile,upper,h);
        face(w*.5f-.023f,w*.5f+.023f,rail1,upper);
        inset(stile,w-stile,lower,rail0);
        inset(stile,w*.5f-.023f,rail1,upper);
        inset(w*.5f+.023f,w-stile,rail1,upper);
        T.boxFaces({latch-.024f,handleY-.083f,std::min(p,p+side*.006f)},
                   {latch+.024f,handleY+.046f,std::max(p,p+side*.006f)},M_BRASS,60|(side > 0.f ? 2 : 1));
        rod(T,{latch,handleY,p+side*.005f},{latch,handleY,p+side*.053f},.011f,M_BRASS,10);
        T.sphere({latch,handleY,p+side*.064f},.027f,8,12,M_BRASS);
        T.sphere({latch,handleY-.048f,p+side*.008f},.006f,5,8,M_IRON);
    }
    for (float y : {h*.11f,h*.52f,h*.88f}){
        T.box({.003f,y-.04f,half-.006f},{.055f,y+.04f,half+.003f},M_BRASS);
        rod(T,{-.006f,y-.048f,half+.004f},{-.006f,y+.048f,half+.004f},.011f,M_BRASS,8);
    }
    const M4 L = M4::mul(M4::translate(hinge),M4::rotY(yaw));
    mb.add(T,L);
    const V3 c = L.point({w*.5f,0,0});
    const float a = std::fabs(std::cos(yaw)), b = std::fabs(std::sin(yaw));
    const float rx = a*w*.5f+b*half+.02f, rz = b*w*.5f+a*half+.02f;
    theWorld().cols.push_back({c.x-rx,c.z-rz,c.x+rx,c.z+rz});
}

inline void doorway(MeshBuilder& mb, int axis, float p0, float p1, float a0, float a1, float h,
                    int hingeAtA1, float angleDeg, float openSide, bool giltFoyerSide = false){
    constexpr float stop = .016f, proud = .005f, sill = .012f;
    const float lo = a0+stop, hi = a1-stop, top = h-stop;
    for (float side : {-1.f,1.f}){
        const float p = side > 0.f ? p1+proud : p0-proud;
        const bool gilt = giltFoyerSide && side < 0.f;
        frameOn(mb,axis,p,side,(lo+hi)*.5f,(sill+top)*.5f,hi-lo,top-sill,DOOR_CASE+stop,
                gilt ? P_GILT : P_CASE,gilt ? NP(P_GILT) : NP(P_CASE),gilt ? M_BRASS : M_WALNUT,1.f,0.f,true);
    }
    // Thin reveal planes, no box end caps on the wall's plane.
    mb.rect(1-axis,lo,p0-proud,p1+proud,sill,top,1.f,M_WALNUT);
    mb.rect(1-axis,hi,p0-proud,p1+proud,sill,top,-1.f,M_WALNUT);
    if (axis == 0) mb.rect(2,top,p0-proud,p1+proud,lo,hi,-1.f,M_WALNUT);
    else mb.rect(2,top,lo,hi,p0-proud,p1+proud,-1.f,M_WALNUT);
    boxAxis(mb,axis,p0,p1,a0,a1,0.f,sill,M_BRASS);
    const float dx = hingeAtA1 ? -1.f : 1.f, angle = angleDeg*PI/180.f;
    const float ha = (hingeAtA1 ? a1 : a0)+dx*.037f;
    const float hp = (openSide > 0.f ? p1 : p0)+openSide*.026f;
    const V3 hinge = axis == 0 ? V3{hp,.022f,ha} : V3{ha,.022f,hp};
    const float yaw = axis == 0 ? std::atan2(-dx*std::cos(angle),openSide*std::sin(angle))
                                : std::atan2(-openSide*std::sin(angle),dx*std::cos(angle));
    doorLeaf(mb,hinge,yaw,a1-a0-.074f,h-.058f);
}
// Build the infill, reveal and casing from the same arc, without overlapping segment ends.
inline constexpr int ARCH_SEG = 28;
inline V2 archPoint(float ac, float r, float ys, int i){
    if (i == 0) return {ac + r, ys};
    if (i == ARCH_SEG) return {ac - r, ys};
    float angle = PI*i/ARCH_SEG;
    return {ac + r*std::cos(angle), ys + r*std::sin(angle)};
}
inline void archway(MeshBuilder& mb, int axis, float p0, float p1, float ac, float r, float ys, float ytop, int mat0, int mat1){
    constexpr float fw = ARCH_CASE, inset = .014f, proud = .005f;
    auto P = [&](float p, V2 ay){ return axis == 0 ? V3{p,ay.y,ay.x} : V3{ay.x,ay.y,p}; };
    V3 plus = axis == 0 ? V3{1,0,0} : V3{0,0,1};
    for (int i = 0; i < ARCH_SEG; i++){
        const V2 a = archPoint(ac,r-inset,ys,i), b = archPoint(ac,r-inset,ys,i+1);
        const V3 a0 = P(p0-proud,a), b0 = P(p0-proud,b), a1 = P(p1+proud,a), b1 = P(p1+proud,b);
        V3 dn = norm(P(0.f, {ac,ys}) - (P(0.f, a) + P(0.f, b))*0.5f);
        if (axis == 0) mb.quad(a1, b1, b0, a0, dn, 0,0,1,1,M_WALNUT);
        else mb.quad(a0, b0, b1, a1, dn, 0,0,1,1,M_WALNUT);
        for (float side : {-1.f, 1.f}){
            const float skin = side > 0.f ? p1 : p0, p = skin+side*proud;
            const V2 wa = archPoint(ac,r,ys,i), wb = archPoint(ac,r,ys,i+1);
            const V3 fa = P(skin,wa), fb = P(skin,wb);
            const V3 faTop = P(skin,{wa.x,ytop}), fbTop = P(skin,{wb.x,ytop});
            const V3 out = plus*side;
            const int mat = side > 0.f ? mat1 : mat0;
            if ((axis == 0) == (side > 0.f)) mb.quad(fb,fa,faTop,fbTop,out,0,0,1,1,mat);
            else mb.quad(fa,fb,fbTop,faTop,out,0,0,1,1,mat);
            mouldedRail(mb,P(p,archPoint(ac,r+fw,ys,i)),P(p,archPoint(ac,r+fw,ys,i+1)),
                        P(p,a),P(p,b),out,P_CASE,NP(P_CASE),M_WALNUT);
        }
    }
    for (float sign : {-1.f, 1.f}){
        const float j = ac+sign*(r-inset), e = ac+sign*(r+fw);
        mb.rect(1-axis,j,p0-proud,p1+proud,0.f,ys,-sign,M_WALNUT);
        for (float side : {-1.f, 1.f}){
            const float p = (side > 0.f ? p1 : p0)+side*proud;
            mouldedRail(mb, P(p, {e,0}), P(p, {e,ys}), P(p, {j,0}), P(p, {j,ys}),
                        plus*side, P_CASE, NP(P_CASE), M_WALNUT);
        }
    }
}
inline void cofferedCeiling(MeshBuilder& mb, float x0, float x1, float z0, float z1, float H, float pitch){
    mb.box({x0, H, z0}, {x1, H + 0.3f, z1}, M_PLASTER);
    float w = 0.09f, d = 0.26f;
    for (float x = x0 + pitch; x < x1 - 0.01f; x += pitch){
        mb.box({x - w, H - d, z0}, {x + w, H, z1}, M_WALNUT_DARK);
        mb.box({x - w + 0.002f, H - d - 0.008f, z0}, {x - w + 0.018f, H - d + 0.002f, z1}, M_BRASS);
        mb.box({x + w - 0.018f, H - d - 0.008f, z0}, {x + w - 0.002f, H - d + 0.002f, z1}, M_BRASS);
    }
    for (float z = z0 + pitch; z < z1 - 0.01f; z += pitch){
        // The crossbeams sit below the gilding on the main beams, hiding their ends at each joint.
        mb.box({x0, H - d - 0.012f, z - w}, {x1, H, z + w}, M_WALNUT_DARK);
        mb.box({x0, H - d - 0.020f, z - w + 0.002f}, {x1, H - d - 0.010f, z - w + 0.018f}, M_BRASS);
        mb.box({x0, H - d - 0.020f, z + w - 0.018f}, {x1, H - d - 0.010f, z + w - 0.002f}, M_BRASS);
    }
}
inline void beamedCeiling(MeshBuilder& mb, float x0, float x1, float z0, float z1, float H, float pitch){
    mb.box({x0, H, z0}, {x1, H + 0.3f, z1}, M_PLASTER);
    for (float x = x0 + pitch; x < x1 - 0.01f; x += pitch) mb.box({x - 0.1f, H - 0.22f, z0 + 0.005f}, {x + 0.1f, H, z1 - 0.005f}, M_WALNUT_DARK);
}
inline void giltBead(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, float h){ frameOn(mb, axis, p, side, ac, yc, w, h, 0.042f, P_BEAD, NP(P_BEAD), M_BRASS); }
// a painting in a gilt frame: the canvas is `w` wide, its height from the image's proportion
inline bool hangPainting(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, int mat, float fw = 0.07f){
    if (mat < 0 || !matHasTex(mat)) return false;
    const CpuTex& t = matTex(mat).albedo;
    float h = w * (float)t.h / (float)t.w;
    // The gilt surround and the walnut liner meet at one continuous rebate.
    constexpr float liner = 0.014f, shoulder = 0.037f;
    frameOn(mb, axis, p, side, ac, yc, w + 2.f*liner, h + 2.f*liner, fw - liner, P_GILT, NP(P_GILT), M_BRASS, 0.8f, shoulder);
    frameOn(mb, axis, p + side*shoulder, side, ac, yc, w, h, liner, P_FRAME, NP(P_FRAME), M_WALNUT_DARK, 0.18f, -0.007f);
    hangQuad(mb, axis, p + side*0.03f, side, ac, yc, w, h, mat);
    return true;
}
// a document in a gilt frame with its plate: the diploma, the charter, the affiche
inline void hangDocument(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, float h, int mat, const char* plate, int type, int arg, const std::string& label){
    if (!matHasTex(mat)) return;
    float fw = 0.09f;
    mountedArt(mb, axis, p, side, ac, yc, w, h, mat, fw, P_GILT, NP(P_GILT), M_BRASS, 1.65f, 0.025f);
    float y0 = yc - h*0.5f - fw;
    if (plate) plateOn(mb, axis, p, side, ac, y0 - 0.13f, plate);
    float a0 = ac - w*0.5f - 0.25f, a1 = ac + w*0.5f + 0.25f, q0 = p, q1 = p + side*0.8f;
    if (axis == 0) theWorld().inters.push_back({std::min(q0,q1), y0 - 1.0f, a0, std::max(q0,q1), yc + h*0.5f + fw + 0.3f, a1, type, arg, label});
    else theWorld().inters.push_back({a0, y0 - 1.0f, std::min(q0,q1), a1, yc + h*0.5f + fw + 0.3f, std::max(q0,q1), type, arg, label});
}
// A wall sconce with a continuous arm and cup; returns where its flame burns.
inline V3 sconce(MeshBuilder& mb, int axis, float p, float side, float ac, float y){
    V3 face = axis == 0 ? V3{p, y, ac} : V3{ac, y, p}, out = axis == 0 ? V3{side, 0, 0} : V3{0, 0, side};
    M4 rot = axis == 0 ? M4::rotZ(-side*1.5707963f) : M4::rotX(side*1.5707963f);   // the lathe's axis turned to point out of the wall
    T.clear(); T.lathe({0,0,0}, DISC, NP(DISC), 20, M_BRASS); mb.add(T, M4::mul(M4::translate(face), rot));
    V3 cup = face + out*0.2f + V3{0, -0.06f, 0};
    rod(mb, face - UP*0.055f, cup + out*0.004f + UP*0.012f, 0.016f, M_BRASS);
    mb.lathe(cup, CUP, NP(CUP), 16, M_BRASS);
    mb.cyl(cup + V3{0, 0.05f, 0}, 0.019f, 0.22f, 10, M_WAX);
    return cup + V3{0, 0.3f, 0};
}
inline void smallFrame(MeshBuilder& mb, int axis, float p, float side, float ac, float yc, float w, float h, int mat){
    mountedArt(mb, axis, p, side, ac, yc, w, h, mat, 0.028f, P_FRAME, NP(P_FRAME), M_WALNUT, 0.65f, 0.015f);
}

// ---------------- furniture assemblies ----------------
inline void openBook(MeshBuilder& mb, V3 c, float yawDeg, float pw, float ph, int coverMat, float tilt = 0.35f){
    T.clear();
    for (int s = 0; s < 2; s++){
        float sgn = s ? 1.f : -1.f;
        V3 tl{0.f, 0.012f, -ph*0.5f}, tr{pw*sgn, 0.012f - pw*0.10f, -ph*0.5f}, br{pw*sgn, 0.012f - pw*0.10f, ph*0.5f}, bl{0.f, 0.012f, ph*0.5f};
        if (sgn > 0.f) T.quad(tl, tr, br, bl, UP, 0.5f, 0, 1.f, 1, M_PAGES); else T.quad(tr, tl, bl, br, UP, 0.f, 0, 0.5f, 1, M_PAGES);
        T.box({std::min(0.f, pw*sgn), -0.03f, -ph*0.5f - 0.01f}, {std::max(0.f, pw*sgn), -0.005f, ph*0.5f + 0.01f}, M_PAPER);
        T.box({std::min(0.f, (pw + 0.015f)*sgn), -0.045f, -ph*0.5f - 0.02f}, {std::max(0.f, (pw + 0.015f)*sgn), -0.028f, ph*0.5f + 0.02f}, coverMat);
    }
    mb.add(T, M4::mul(M4::translate(c), M4::mul(M4::rotY(yawDeg*0.0174533f), M4::rotX(tilt))));
}
inline void closedBook(MeshBuilder& mb, V3 c, float yawDeg, float w, float d, float th, int coverMat){
    T.clear();
    T.box({-w*0.5f, 0.f, -d*0.5f + 0.01f}, {w*0.5f, th, d*0.5f - 0.01f}, M_PAPER);
    T.box({-w*0.5f - 0.006f, -0.006f, -d*0.5f}, {w*0.5f + 0.006f, 0.f, d*0.5f}, coverMat);
    T.box({-w*0.5f - 0.006f, th, -d*0.5f}, {w*0.5f + 0.006f, th + 0.006f, d*0.5f}, coverMat);
    T.box({-w*0.5f - 0.006f, -0.006f, -d*0.5f}, {-w*0.5f + 0.004f, th + 0.006f, -d*0.5f + 0.012f}, coverMat);
    mb.add(T, M4::mul(M4::translate(c), M4::rotY(yawDeg*0.0174533f)));
}
enum class LecternCopy { Journal, CV };
inline void lectern(MeshBuilder& mb, Room& r, V3 pos, float yawDeg, LecternCopy copy, int arg, const char* label){
    constexpr float halfWidth = 0.34f, halfDepth = 0.25f;
    constexpr float deckY = 1.09f, tilt = 0.50f, deckThickness = .038f, ledgeZ = .208f;
    const M4 stand = M4::mul(M4::translate(pos), M4::rotY(yawDeg*PI/180.f));
    const M4 deck = M4::mul(stand, M4::mul(M4::translate(UP*deckY), M4::rotX(tilt)));
    T.clear();
    T.boxFaces({-.31f,0,-.23f}, {.31f,.026f,.23f}, M_WALNUT_DARK, 15);
    T.frustum({0,.026f,0}, .62f,.46f,.56f,.40f,.036f,M_WALNUT);
    T.lathe(UP*.062f, LECTERN_COL, NP(LECTERN_COL), 24, M_WALNUT);
    const V2 cap = LECTERN_COL[NP(LECTERN_COL)-1];
    trayJoint(T, UP*(.062f+cap.y), cap.x, deckY, deckThickness, tilt, 24, M_WALNUT_DARK);
    mb.add(T, stand);

    // The board and the raised lip meet at one edge, with no overlapping face caps.
    T.clear();
    T.boxFaces({-halfWidth,-deckThickness,-halfDepth}, {halfWidth,0,ledgeZ}, M_WALNUT, 63 ^ 2);
    T.boxFaces({-halfWidth,-deckThickness,ledgeZ}, {halfWidth,.037f,halfDepth}, M_WALNUT_DARK, 63 ^ 1);
    T.rect(1,ledgeZ,-halfWidth,halfWidth,0,.037f,-1,M_WALNUT_DARK);
    for (float x : {-.285f,.285f}) T.cyl({x,.037f,.229f},.006f,.002f,10,M_BRASS);

    if (copy == LecternCopy::Journal){
        constexpr float head = -0.186f, foot = 0.198f, base = 0.008f;
        T.box({-0.287f, 0, -0.196f}, {0.287f, base, 0.208f}, M_TINT_1);
        // The leaves rise out of the binding and flatten towards the fore-edges.
        constexpr float x[] = {-0.276f, -0.204f, -0.064f, 0, 0.066f, 0.207f, 0.276f};
        constexpr float y[] = {0.024f, 0.036f, 0.043f, 0.020f, 0.039f, 0.031f, 0.021f};
        for (int i = 0; i + 1 < NP(x); ++i){
            const V3 a{x[i], y[i], head}, b{x[i+1], y[i+1], head};
            const V3 c{x[i+1], y[i+1], foot}, d{x[i], y[i], foot};
            T.quad(a, b, c, d, norm(cross(d-a, b-a)), 0.5f + x[i]/0.552f, 0, 0.5f + x[i+1]/0.552f, 1, M_PAGES);
            T.quad(a, b, {b.x, base, head}, {a.x, base, head}, {0,0,-1}, 0,0,1,1,M_PAPER);
            T.quad(d, c, {c.x, base, foot}, {d.x, base, foot}, {0,0,1}, 0,0,1,1,M_PAPER);
        }
        T.quad({x[0], base, head}, {x[0], base, foot}, {x[0], y[0], foot}, {x[0], y[0], head}, {-1,0,0}, 0,0,1,1,M_PAPER);
        T.quad({x[6], base, foot}, {x[6], base, head}, {x[6], y[6], head}, {x[6], y[6], foot}, {1,0,0}, 0,0,1,1,M_PAPER);
        // The ribbon follows the inner right leaf and drapes over the foot of the page block.
        const V3 a{0.026f, 0.029f, 0.095f}, b{0.040f, 0.033f, 0.095f};
        const V3 c{0.040f, 0.033f, foot}, d{0.026f, 0.029f, foot};
        T.quad(a, b, c, d, norm(cross(d-a, b-a)), 0,0,1,1,M_TINT_0);
        T.quad(d, c, {c.x, 0.010f, 0.203f}, {d.x, 0.010f, 0.203f}, {0,0,1}, 0,0,1,1,M_TINT_0);
    } else {
        T.boxFaces({-.174f,0,-.194f}, {.174f,.009f,ledgeZ}, M_TINT_5, 63 ^ 16);
        constexpr float width = .139f, depth = .180f, y = .017f;
        T.boxFaces({-width-.004f,.009f,-depth+.006f}, {width+.004f,.013f,depth+.005f}, M_PAPER, 63 ^ 16);
        T.boxFaces({-width,.013f,-depth}, {width,y,depth}, M_PAPER, 63 ^ 16);
        T.quad({-width,y,-depth}, {width,y,-depth}, {width,y,depth}, {-width,y,depth},
               UP, 0,0,1,1, M_DOC_CV);
    }
    mb.add(T, deck);

    // Enclose the plinth and tray on the floor; target only the sloping reading surface.
    const V3 side = stand.dir({halfWidth, 0, 0}), depth = deck.dir({0, 0, halfDepth});
    const V3 edge = deck.dir({0, 0.043f, 0}), baseZ = stand.dir({0, 0, 0.23f});
    const float dx = std::fabs(side.x) + std::max(std::fabs(baseZ.x), std::fabs(depth.x) + std::fabs(edge.x));
    const float dz = std::fabs(side.z) + std::max(std::fabs(baseZ.z), std::fabs(depth.z) + std::fabs(edge.z));
    r.col(pos.x - dx, pos.z - dz, pos.x + dx, pos.z + dz);
    r.inter(pos.x - dx - 0.055f, pos.y + deckY - std::fabs(depth.y) - 0.06f, pos.z - dz - 0.055f,
            pos.x + dx + 0.055f, pos.y + deckY + std::fabs(depth.y) + 0.085f, pos.z + dz + 0.055f,
            copy == LecternCopy::Journal ? AC_INDEX : AC_EXAMINE, arg, label);
}
// a shelf unit: `origin` at the floor at the unit's left end, `dir` along the wall (so that cross(UP, dir) points into the room)
struct ShelfRun { V3 origin; V3 dir; float length; float y; float depth; };
inline void shelfUnit(MeshBuilder& mb, V3 origin, V3 dir, float length, float depth, float height, float shelfGap, std::vector<ShelfRun>& runs, int mat){
    V3 n = cross(UP, dir);
    float yaw = std::atan2(dir.x, dir.z) - 1.5707963f;             // the box's +x runs along dir
    auto B = [&](float a0, float a1, float d0, float d1, float y0, float y1){
        V3 c = origin + dir*((a0 + a1)*0.5f) + n*((d0 + d1)*0.5f) + UP*((y0 + y1)*0.5f);
        T.clear(); T.box({-(a1 - a0)*0.5f, -(y1 - y0)*0.5f, -(d1 - d0)*0.5f}, {(a1 - a0)*0.5f, (y1 - y0)*0.5f, (d1 - d0)*0.5f}, mat);
        mb.add(T, M4::mul(M4::translate(c), M4::rotY(yaw)));
    };
    B(0.f, length, 0.f, depth, 0.f, 0.08f);
    B(0.f, 0.03f, 0.f, depth, 0.08f, height); B(length - 0.03f, length, 0.f, depth, 0.08f, height);
    B(0.03f, length - 0.03f, 0.f, 0.02f, 0.08f, height);
    B(0.f, length, 0.f, depth + 0.02f, height, height + 0.05f);
    for (float y = shelfGap; y < height - 0.05f; y += shelfGap){
        B(0.03f, length - 0.03f, 0.02f, depth, y - 0.03f, y);
        runs.push_back({origin + UP*y, dir, length, y, depth});
    }
}
// books along a stretch of a run: the keeper's own entries first (each with its interactable), then filler spines
inline void fillShelf(MeshBuilder& mb, const ShelfRun& run, int firstEntry, int count, float from, float to){
    V3 n = cross(UP, run.dir);
    float yaw = std::atan2(run.dir.x, run.dir.z) - 1.5707963f;
    float a = from;
    auto spine = [&](float w, float h, float d, int mat, int entry){
        V3 c = run.origin + run.dir*(a + w*0.5f) + n*(run.depth - 0.03f - d*0.5f) + UP*(h*0.5f);
        T.clear(); T.box({-w*0.5f, -h*0.5f, -d*0.5f}, {w*0.5f, h*0.5f, d*0.5f}, mat);
        T.box({-w*0.5f - 0.002f, h*0.12f, -d*0.5f - 0.002f}, {w*0.5f + 0.002f, h*0.12f + 0.012f, d*0.5f + 0.002f}, M_BRASS);
        mb.add(T, M4::mul(M4::translate(c), M4::rotY(yaw)));
        if (entry >= 0 && entry < (int)g_content.entries.size()){
            const JournalEntry& e = g_content.entries[entry];
            V3 lo = c - run.dir*(w*0.5f + 0.03f) - n*(d*0.5f + 0.06f) - UP*(h*0.5f), hi = c + run.dir*(w*0.5f + 0.03f) + n*(d*0.5f + 0.06f) + UP*(h*0.5f);
            theWorld().inters.push_back({std::min(lo.x,hi.x), std::min(lo.y,hi.y), std::min(lo.z,hi.z), std::max(lo.x,hi.x), std::max(lo.y,hi.y), std::max(lo.z,hi.z),
                                      AC_JOURNAL, entry, std::string("<b>E</b> &nbsp;·&nbsp; Read — “") + e.title + "”"});
            g_spines.push_back({c, run.dir, w, h});
        }
        a += w + 0.004f;
    };
    for (int k = 0; k < count; k++) spine(0.034f + 0.012f*rnd01((uint32_t)(firstEntry + k)*7u + 3u), 0.23f + 0.03f*rnd01((uint32_t)(k + firstEntry)*11u + 5u), 0.19f, M_LEATHER, firstEntry + k);
    uint32_t seed = (uint32_t)(std::fabs(from)*100.f) + 17u + (uint32_t)(firstEntry*13u);
    while (a < to - 0.02f){
        float w = 0.02f + 0.03f*rnd01(seed), h = 0.18f + 0.09f*rnd01(seed + 1u);
        if (a + w > to) break;
        spine(w, h, 0.16f + 0.03f*rnd01(seed + 2u), M_TINT_0 + (int)(rnd01(seed + 3u)*6.f), -1);
        seed += 4u;
    }
}
inline void piano(MeshBuilder& mb){
    constexpr float x0 = PIANO_X-.755f, x1 = PIANO_X+.755f, zb = FZ0+.028f, zf = zb+.39f;
    constexpr float bedY = .727f, keyBack = zf+.047f, keyFront = zf+.209f;
    // The key bed projects from a shallow, panelled cabinet; the knee space stays open.
    mb.box({x0,.058f,zb}, {x1,1.281f,zf}, M_WALNUT_DARK);
    mb.boxFaces({x0-.015f,.005f,zb}, {x1+.015f,.058f,zf+.026f}, M_WALNUT, 63 ^ 16);
    mb.box({x0-.022f,.063f,zb}, {x1+.022f,.087f,zf+.034f}, M_WALNUT);
    mb.box({x0-.019f,1.272f,zb-.009f}, {x1+.019f,1.292f,zf+.033f}, M_WALNUT);
    mb.box({x0-.034f,1.292f,zb-.011f}, {x1+.034f,PIANO_LID_Y,zf+.051f}, M_WALNUT_DARK);
    frameOn(mb,1,zf,1,PIANO_X,.365f,1.29f,.452f,.039f,P_FRAME,NP(P_FRAME),M_WALNUT,.62f);
    for (float x : {PIANO_X-.452f,PIANO_X,PIANO_X+.452f}){
        const float w = x == PIANO_X ? .465f : .306f;
        frameOn(mb,1,zf,1,x,1.053f,w,.255f,.031f,P_BEAD,NP(P_BEAD),M_WALNUT,.72f);
    }
    mb.box({x0,.666f,zf}, {x1,bedY,keyFront+.025f}, M_WALNUT_DARK);
    mb.box({x0-.007f,.685f,keyFront+.025f}, {x1+.007f,.711f,keyFront+.036f}, M_WALNUT);
    mb.box({x0+.028f,bedY,zf}, {x1-.028f,.811f,keyBack}, M_WALNUT);
    mb.box({x0+.057f,bedY+.001f,keyBack}, {x1-.057f,bedY+.023f,keyBack+.006f}, M_VELVET_WINE);
    for (float side : {-1.f,1.f}){
        const float x = PIANO_X+side*.704f;
        mb.box({x-.040f,bedY+.001f,zf}, {x+.040f,bedY+.047f,keyFront+.018f}, M_WALNUT_DARK);
        static const V2 leg[] = {{.032f,.005f},{.030f,.041f},{.024f,.09f},{.020f,.22f},
                                  {.029f,.48f},{.050f,.548f},{.047f,.606f},{.039f,.64f},{.041f,.666f}};
        mb.lathe({x,0,keyFront-.035f}, leg, NP(leg), 14, M_WALNUT_DARK);
    }
    // 52 ivories from A0 to C8, with the two- and three-note groups in their proper places.
    constexpr float step = .025f, start = PIANO_X-26*step, whiteTop = bedY+.024f;
    for (int k = 0; k < 52; ++k){
        const float x = start+k*step;
        mb.boxFaces({x+.0008f,bedY,keyBack+.006f}, {x+step-.0008f,whiteTop,keyFront}, M_WAX, 63 ^ 16);
        const int note = k%7;
        if (k == 51 || note == 1 || note == 4) continue; // no sharps after B or E
        const float edge = x+step;
        mb.box({edge-.0073f,whiteTop-.002f,keyBack+.006f}, {edge+.0073f,whiteTop+.014f,keyBack+.103f}, M_OBSIDIAN);
    }
    // Brass escutcheons and three flat, spoon-ended treadles below the key bed.
    for (float x : {PIANO_X-.095f,PIANO_X,PIANO_X+.095f}){
        mb.box({x-.020f,.049f,zf+.025f}, {x+.020f,.083f,zf+.041f}, M_BRASS);
        rod(mb,{x,.062f,zf+.040f},{x,.048f,zf+.193f},.009f,M_BRASS);
        mb.ellipsoid({x,.047f,zf+.218f},{.025f,.008f,.049f},6,12,M_BRASS);
    }
    const float musicZ = zf+.045f;
    T.clear();
    T.box({-.29f,-.014f,-.019f}, {.29f,.195f,.003f}, M_WALNUT);
    T.box({-.31f,-.018f,.003f}, {.31f,0,.040f}, M_WALNUT_DARK);
    T.quad({-.222f,.171f,.004f}, {.222f,.171f,.004f}, {.222f,.007f,.004f}, {-.222f,.007f,.004f},
           {0,0,1},0,0,1,1,M_PAPER);
    constexpr int tune[] = {1,2,4,3,2,0,1,2};
    for (int staff = 0; staff < 3; ++staff){
        const float baseline = .041f+staff*.046f;
        for (int line = 0; line < 5; ++line){
            const float y = baseline+line*.004f;
            T.rect(1,.0045f,-.190f,.190f,y,y+.0007f,1,M_IRON);
        }
        for (int note = 0; note < NP(tune); ++note){
            const float x = -.169f+note*.044f, y = baseline+.002f*tune[(note+staff)%NP(tune)];
            T.quad({x-.004f,y-.001f,.0049f},{x+.002f,y-.002f,.0049f},{x+.004f,y+.001f,.0049f},
                   {x-.002f,y+.002f,.0049f},{0,0,1},0,0,1,1,M_IRON);
            T.rect(1,.0051f,x+.0024f,x+.0033f,y,y+.0145f,1,M_IRON);
        }
    }
    mb.add(T,M4::mul(M4::translate({PIANO_X,.828f,musicZ}),M4::rotX(-.12f)));

    // Four-legged upholstered bench, centred on the same playing line as the keys.
    constexpr float bz = PIANO_BENCH_Z, lx = PIANO_X-.376f, rx = PIANO_X+.376f;
    mb.box({lx,.418f,bz-.183f}, {rx,.460f,bz+.183f}, M_WALNUT_DARK);
    mb.frustum({PIANO_X,.460f,bz}, .735f,.352f,.712f,.333f,.046f,M_VELVET_WINE);
    for (float z : {bz-.148f,bz+.148f})
        mb.box({lx+.051f,.369f,z-.015f}, {rx-.051f,.418f,z+.015f}, M_WALNUT);
    for (float x : {lx+.052f,rx-.052f}){
        mb.box({x-.016f,.369f,bz-.133f}, {x+.016f,.418f,bz+.133f}, M_WALNUT);
        static const V2 foot[] = {{.024f,.005f},{.023f,.038f},{.016f,.079f},{.015f,.29f},
                                   {.024f,.34f},{.030f,.369f},{.025f,.418f}};
        for (float z : {bz-.148f,bz+.148f}) mb.lathe({x,0,z},foot,NP(foot),12,M_WALNUT_DARK);
    }
    theWorld().cols.push_back({x0-.022f,zb,x1+.022f,keyFront+.036f});
    theWorld().cols.push_back({lx,bz-.183f,rx,bz+.183f});
}
// The roof and end panels share their actual edges. Two hemmed flaps
// frame the entrance instead of intersecting a closed front.
inline void tent(MeshBuilder& mb, V3 base, float w, float L, float h, float yawDeg){
    constexpr int lengthCuts=12, slopeCuts=6;
    constexpr float hem=.085f;
    const float hw=w*.5f, hl=L*.5f, slope=len(V3{hw,h-hem,0});
    const M4 m=M4::mul(M4::translate(base),M4::rotY(yawDeg*PI/180.f));
    auto canvas = [&](float side,float s,float t){
        const float wave=std::sin(s*2.f*PI), deflect=std::sin(t*PI), along=std::sin(s*PI);
        const float y=mixf(h-.092f*wave*wave,hem,t)-.077f*deflect*(1.f+.30f*along);
        return V3{side*(hw*t+.047f*along*deflect),y,(s-.5f)*L};
    };
    T.clear();
    for (float side : {-1.f,1.f}){
        V3 p[lengthCuts+1][slopeCuts+1], n[lengthCuts+1][slopeCuts+1];
        for (int i=0;i<=lengthCuts;i++) for (int j=0;j<=slopeCuts;j++){
            const float s=float(i)/lengthCuts,t=float(j)/slopeCuts;
            p[i][j]=canvas(side,s,t);
            const V3 ds=canvas(side,s+.001f,t)-canvas(side,s-.001f,t);
            const V3 dt=canvas(side,s,t+.001f)-canvas(side,s,t-.001f);
            n[i][j]=norm(cross(ds,dt)*side);
        }
        for (int i=0;i<lengthCuts;i++) for (int j=0;j<slopeCuts;j++){
            const float s0=float(i)*L/lengthCuts,s1=float(i+1)*L/lengthCuts,t0=float(j)*slope/slopeCuts,t1=float(j+1)*slope/slopeCuts;
            T.quadN(p[i][j],n[i][j],p[i+1][j],n[i+1][j],p[i+1][j+1],n[i+1][j+1],p[i][j+1],n[i][j+1],
                    s0,t0,s1,t0,s1,t1,s0,t1,M_CANVAS_TENT);
        }
        auto flap = [&](float t,float u){
            V3 q=canvas(side,0.f,t);
            q.x *= mixf(.33f+.07f*std::sin(t*PI),1.f,u);
            q.z += .087f*std::sin(u*PI)*t;
            q.y -= .035f*std::sin(u*PI)*std::sin(t*PI);
            return q;
        };
        auto flapVert = [&](V3 q){ T.vert(q,{0,0,-1},q.x+hw,h-q.y,M_CANVAS_TENT); };
        for (int i=0;i<slopeCuts;i++) for (int j=0;j<3;j++){
            const float t0=float(i)/slopeCuts,t1=float(i+1)/slopeCuts,u0=float(j)/3,u1=float(j+1)/3;
            const V3 a=flap(t0,u0),b=flap(t0,u1),c=flap(t1,u1),d=flap(t1,u0);
            if (i){ flapVert(a); flapVert(b); flapVert(c); }
            flapVert(a); flapVert(c); flapVert(d);
        }
        for (int i=0;i<slopeCuts;i++)
            rod(T,flap(float(i)/slopeCuts,0.f),flap(float(i+1)/slopeCuts,0.f),.008f,M_CANVAS,6);
    }
    // End seams use the same subdivisions as the sagging roof.
    auto rearVert = [&](V3 q){ T.vert(q,{0,0,1},q.x+hw,h-q.y,M_CANVAS_TENT); };
    for (int i=0;i<slopeCuts;i++){
        const float a=float(i)/slopeCuts,b=float(i+1)/slopeCuts;
        if (i){ rearVert(canvas(-1,1,a)); rearVert(canvas(1,1,a)); rearVert(canvas(1,1,b)); }
        rearVert(canvas(-1,1,a)); rearVert(canvas(1,1,b)); rearVert(canvas(-1,1,b));
    }
    for (float z : {-hl,0.f,hl}) T.cyl({0,0,z},.022f,h-.031f,8,M_PLANKS);
    rod(T,{0,h-.121f,-hl-.09f},{0,h-.121f,hl+.09f},.026f,M_PLANKS);
    mb.add(T,m);
    for (float end : {-1.f,1.f}) for (float side : {-1.f,1.f}){
        const V3 attach=m.point(canvas(side,end<0.f ? .04f : .96f,.46f));
        V3 stake=m.point({side*(hw+.69f),0,end*(hl+.45f)});
        stake.y=groundY(stake.x,stake.z);
        rod(mb,stake-UP*.043f,stake+UP*.14f,.014f,M_PLANKS,6);
        rod(mb,attach,stake+UP*.086f,.007f,M_WALNUT,6);
    }
    const float a=yawDeg*PI/180.f, c=std::fabs(std::cos(a)),s=std::fabs(std::sin(a));
    const float rx=hw*c+hl*s, rz=hw*s+hl*c;
    theWorld().cols.push_back({base.x-rx,base.z-rz,base.x+rx,base.z+rz});
}
inline void crate(MeshBuilder& mb, V3 c, float s, float yawDeg){
    T.clear();
    T.box({-s/2, 0.f, -s/2}, {s/2, s, s/2}, M_PLANKS);
    T.box({-s/2 - 0.01f, s*0.78f, -s/2 - 0.01f}, {s/2 + 0.01f, s*0.84f, s/2 + 0.01f}, M_IRON);
    T.box({-s/2 - 0.01f, s*0.1f, -s/2 - 0.01f}, {s/2 + 0.01f, s*0.16f, s/2 + 0.01f}, M_IRON);
    mb.add(T, M4::mul(M4::translate(c), M4::rotY(yawDeg*0.0174533f)));
    theWorld().cols.push_back({c.x - s*0.72f, c.z - s*0.72f, c.x + s*0.72f, c.z + s*0.72f});
}
// a lantern on a post: returns where the lantern hangs
inline V3 lanternPost(MeshBuilder& mb, V3 base, float h, float arm){
    mb.cyl(base, 0.05f, h, 10, M_PLANKS);
    rod(mb, base + V3{0, h - 0.05f, 0}, base + V3{arm, h - 0.05f, 0}, 0.03f, M_PLANKS);
    mb.box({base.x + std::min(0.f, arm) - 0.02f, base.y + h - 0.12f, base.z - 0.07f}, {base.x + std::max(0.f, arm) + 0.02f, base.y + h, base.z + 0.07f}, M_PLANKS);
    theWorld().cols.push_back({base.x - 0.1f, base.z - 0.1f, base.x + 0.1f, base.z + 0.1f});
    return base + V3{arm, h - 0.5f, 0};
}
inline void gramophone(MeshBuilder& mb, V3 c, float yawDeg){
    T.clear();
    T.box({-0.18f, 0.f, -0.18f}, {0.18f, 0.13f, 0.18f}, M_WALNUT);
    T.box({-0.19f, 0.13f, -0.19f}, {0.19f, 0.15f, 0.19f}, M_WALNUT_DARK);
    T.cyl({-.029f,.15f,.025f},.137f,.010f,40,M_OBSIDIAN);
    T.cyl({-.029f,.160f,.025f},.041f,.002f,28,M_LEATHER_RED);
    T.cyl({-.029f,.162f,.025f},.003f,.017f,8,M_BRASS);
    rod(T,{.113f,.15f,-.103f},{.113f,.215f,-.103f},.014f,M_BRASS,12);
    rod(T,{.113f,.213f,-.103f},{.117f,.205f,.060f},.009f,M_BRASS,10);
    rod(T,{.117f,.205f,.060f},{.078f,.171f,.073f},.007f,M_BRASS,10);
    const V3 hornBase{.105f,.303f,-.137f};
    rod(T,{.105f,.15f,-.137f},hornBase,.015f,M_BRASS,12);
    MeshBuilder horn;
    horn.lathe({0,0,0},HORN,NP(HORN),32,M_BRASS);
    const V2 inside[] = {{.132f,.48f},{.122f,.468f},{.102f,.441f},{.058f,.383f},{.027f,.32f},{.009f,.237f},{.001f,.197f}};
    horn.lathe({0,0,0},inside,NP(inside),32,M_BRASS);
    horn.torus({0,.478f,0},.135f,.0045f,32,8,M_BRASS);
    T.add(horn,M4::mul(M4::translate(hornBase),M4::rotX(1.17f)));
    rod(T,{.180f,.075f,.088f},{.241f,.075f,.088f},.006f,M_BRASS,10);
    rod(T,{.241f,.075f,.088f},{.241f,.107f,.102f},.006f,M_BRASS,10);
    rod(T,{.241f,.107f,.102f},{.270f,.107f,.102f},.013f,M_WALNUT_DARK,10);
    mb.add(T, M4::mul(M4::translate(c), M4::rotY(yawDeg*0.0174533f)));
}
inline void boulder(MeshBuilder& mb, float x, float z, float s, float seed){
    std::vector<V2> prof;
    for (int k = 0; k < NP(BOULDER); k++){
        float w = 1.f + 0.18f*std::sin(k*2.3f + seed);
        prof.push_back(V2{BOULDER[k].x*s*w, BOULDER[k].y*s*(0.85f + 0.3f*vnoise(k*1.3f, seed))});
    }
    mb.lathe({x, groundY(x, z) - 0.08f*s, z}, prof.data(), (int)prof.size(), 8, M_ROCK);
}
// the rooms, the site and the dynamics live in rooms.cpp, world.cpp and dynamic.cpp
void buildFoyer(MeshBuilder& mb);
void buildSalon(MeshBuilder& mb);
void buildAtelier(MeshBuilder& mb);
void buildLibrary(MeshBuilder& mb);
void buildExterior(MeshBuilder& mb);
void buildCamp(MeshBuilder& mb);
