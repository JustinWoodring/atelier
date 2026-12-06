#include "builders.h"
#include "siphon.h"

namespace {
V3 benchOrigin(){ return {2.72f, groundY(2.72f, 10.94f), 10.94f}; }
constexpr float COFFEE_Y = .86f;
const V3 COFFEE_LAMP{.55f,COFFEE_Y,-.132f};
V3 coffeeOrigin(){ return {-2.82f,groundY(-2.82f,10.86f),10.86f}; }

// Camp furniture sits on the terrain; the four feet bed into the ground independently.
void fieldTable(MeshBuilder& mb, V3 o, float w, float d, float h){
    const float x = w*0.5f, z = d*0.5f;
    mb.box(o + V3{-x,h-.055f,-z}, o + V3{x,h,z}, M_PLANKS_BROWN);
    for (float sx : {-1.f, 1.f}) for (float sz : {-1.f, 1.f}){
        V3 p = o + V3{sx*(x-.09f), 0, sz*(z-.075f)};
        mb.box({p.x-.036f,groundY(p.x,p.z)-.04f,p.z-.036f}, p + V3{.036f,h-.055f,.036f}, M_WALNUT);
    }
    for (float sz : {-1.f, 1.f}) mb.box(o + V3{-x+.08f,h-.15f,sz*(z-.075f)-.024f}, o + V3{x-.08f,h-.055f,sz*(z-.075f)+.024f}, M_WALNUT);
    theWorld().cols.push_back({o.x-x, o.z-z, o.x+x, o.z+z});
}

void fieldBook(MeshBuilder& mb, V3 p, float angle, float depth, const char* id, int material){
    constexpr float half = .18f, th = .044f;
    const float d = depth*.5f;
    T.clear();
    T.box({-half+.002f,.005f,-d+.007f}, {half-.004f,th-.005f,d-.007f}, M_BOOK_EDGE);
    T.box({-half,-.001f,-d}, {half,.006f,d}, material);
    T.box({-half,th-.006f,-d}, {half,th,d}, material);
    T.box({-half+.0005f,.004f,-d+.002f}, {-half+.011f,th-.004f,d-.002f}, material);
    const PlateRect* r = plateRect(id);
    if (r){
        T.quad({-.153f,th+.002f,-.088f}, {.153f,th+.002f,-.088f}, {.153f,th+.002f,-.0115f}, {-.153f,th+.002f,-.0115f},
               UP, r->u0, r->v0, r->u1, r->v1, M_PLATE);
    }
    T.box({-.134f,th-.001f,.133f}, {.134f,th+.0008f,.135f}, M_BRASS);
    mb.add(T, M4::mul(M4::translate(p), M4::rotY(angle*.0174532925f)));
}

}

V3 campStudyLamp(){ return benchOrigin() + V3{0,1.28f,-.278f}; }
V3 campCoffeeLamp(){ return coffeeOrigin()+COFFEE_LAMP+V3{0,.32f,.12f}; }

void buildCampStudy(MeshBuilder& mb){
    const V3 bench = benchOrigin();
    fieldTable(mb, bench, 2.92f, .87f, .91f);
    struct Book { const char* id; int cover; float yaw; };
    constexpr Book books[] = {
        {"camp-first-visit", M_TINT_1, -4}, {"camp-rendering", M_TINT_0, 4}, {"camp-agents", M_TINT_2, -2},
        {"camp-architecture", M_TINT_3, 3}, {"camp-teaching", M_TINT_4, -3}, {"camp-dissertation", M_TINT_5, 2},
    };
    Room room;
    room.inst(MD_OIL_LAMP, bench + V3{0,.91f,-.278f}, 0.f, .42f, 0, -1, V3{1,1,1}, false);
    for (int i = 0; i < NP(books); ++i){
        const Book& b = books[i];
        const V3 p = bench + V3{.453f*(i-2.5f),.91f,.117f};
        fieldBook(mb, p, b.yaw, i == 2 || i == 5 ? .42f : .45f, b.id, b.cover);
        const int entry = g_content.entryByFile(b.id);
        if (entry >= 0) room.inter(p.x-.211f, p.y, p.z-.24f, p.x+.211f, p.y+.15f, p.z+.24f,
                                   AC_JOURNAL, entry, "<b>E</b> &nbsp;·&nbsp; Read — " + g_content.entries[entry].title);
    }

    const V3 coffee = coffeeOrigin();
    fieldTable(mb,coffee,1.48f,.72f,COFFEE_Y);
    buildSiphon(mb,coffee+UP*COFFEE_Y);
    room.inst(MD_OIL_LAMP,coffee+COFFEE_LAMP,-15.f,.43f,0,-1,V3{1,1,1},false);
}
