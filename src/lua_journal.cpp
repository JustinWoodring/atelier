#include "builders.h"

void buildLuaJournal(MeshBuilder& mb){
    // On the unoccupied end of the gramophone bench, in reach from the front.
    const V3 p{5.79f,campH(5.4f,11.3f)+.787f,11.29f};
    constexpr float yaw = 16.f, top = .042f;
    closedBook(mb,p,yaw,.32f,.40f,top-.006f,M_LEATHER_RED);
    const M4 pose = M4::mul(M4::translate(p),M4::rotY(yaw*PI/180.f));
    auto inlay = [&](float x,float z,float a,float b){
        rod(mb,pose.point({x,top+.001f,z}),pose.point({a,top+.001f,b}),.0017f,M_BRASS,6);
    };
    for (float side : {-1.f,1.f}){
        inlay(side*.138f,-.180f,side*.138f,.180f);
        inlay(-.138f,side*.180f,.138f,side*.180f);
        inlay(0,side*.096f,.068f,0);
        inlay(0,side*.096f,-.068f,0);
        inlay(-.032f,side*.050f,.032f,side*.050f);
    }
    inlay(0,-.126f,0,.126f);
    inlay(-.087f,0,.087f,0);
    Room{}.inter(p.x-.19f,p.y-.01f,p.z-.24f,p.x+.19f,p.y+.11f,p.z+.24f,
                 AC_CUSTOM,HA_LUA,"<b>E</b> &nbsp;·&nbsp; Open the Rune Journal — write Lua");
}
