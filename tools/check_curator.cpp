// Native check; link with the Atelier world sources and Dessendre's material, content and persona units.
#include "../src/curator_scene.h"
#include "gltf.h"
#include <cstdio>
#include <cstdlib>

void draw_curator(MeshBuilder&, float, const DynState&);

namespace {
using namespace curatorScene;
void check(bool ok,const char* why){
    if (!ok){ std::fprintf(stderr,"Curator: %s\n",why); std::exit(1); }
}

DynState visitor(World& w,float x,float z,int zone){
    const V3 p{x,w.groundY(x,z),z};
    return {p,p+V3{0,1.62f,0},{0,0,-1},zone};
}

bool near(V3 p,V3 station){ return horizontal2(p-station) < .0004f; }

void placeNearbyProps(World& w){
    std::vector<GCpuModel> models(w.models.size());
    for (const Prop& p : w.props){
        if (!p.collide || p.pos.x < -5.2f || p.pos.x > 2.f || p.pos.z < 1.1f || p.pos.z > 13.3f) continue;
        auto& model = models[p.model];
        const std::string dir = w.models[p.model].dir;
        if (!model.ok) check(gltfParse("assets/models/"+dir,dir,model),"missing local route prop");
        V3 lo,hi;
        gltfBounds(model,p.pos,p.yaw,p.h,p.roll,p.node,lo,hi);
        w.propBounds.push_back({lo,hi});
        if (hi.x-lo.x < 4.f && hi.z-lo.z < 4.f) w.cols.push_back({lo.x,lo.z,hi.x,hi.z});
    }
}
}

int main(){
    setenv("DESSENDRE_CONTENT","content",0);
    World& w = theWorld();
    check(w.init("assets"),"could not load the Atelier scene");
    w.dynReserve();
    MeshBuilder house;
    w.buildStatic(house);
    w.prepareActors(house);
    placeNearbyProps(w);
    check(w.actors.size() == 1,"expected one solid actor");
    const ActorBounds& actor = w.actors.front();
    check(near(actor.feet,g_house.curatorFire),"should start at the camp station");

    const auto checkClear = [&](V3 p){
        if (!staticBlocked(w,p)) return;
        std::fprintf(stderr,"Curator: static collision at %.3f, %.3f\n",p.x,p.z);
        std::exit(1);
    };
    Route route;
    route.build(g_house.curatorDesk,g_house.curatorFire);
    for (float s=0.f; s<route.length(); s+=.01f) checkClear(route.at(s));
    checkClear(route.at(route.length()));

    Sight sight;
    sight.prepare(house);
    check(sight.clear({.26f,1.74f,2.60f},{.26f,1.62f,3.80f},w),"gaze should pass through the open doorway");
    check(!sight.clear({1.3f,1.74f,2.60f},{1.3f,1.62f,3.80f},w),"gaze tracked through the solid facade");

    const DynState outdoors = visitor(w,3.8f,8.2f,0), indoors = visitor(w,-.55f,1.24f,1);
    const auto step = [&](const DynState& st){
        const V3 previous = actor.feet;
        w.stepActors(1.f/30.f,st);
        check(horizontal2(actor.feet-previous) < .002f,"actor teleported");
        checkClear(actor.feet);
        check(horizontal2(actor.feet-st.player) >= std::pow(actor.radius+VISITOR_RADIUS,2.f),"actor entered visitor bounds");
    };

    MeshBuilder a,b;
    draw_curator(a,0.f,outdoors);
    draw_curator(b,.2f,outdoors);
    check(!a.v.empty() && a.v.size() == b.v.size(),"indexed model did not emit consistently");
    const auto handHeight = [&]{
        float total=0.f;
        int count=0;
        for (const Vert& v : a.v) if ((int)v.mt==M_CURATOR_LEATHER && v.py>actor.feet.y+.58f){
            total+=v.py;
            ++count;
        }
        check(count>0,"hand geometry missing at the camp");
        return total/count;
    };
    const float relaxed=handHeight();
    bool mask = false, planted = false, sway = false;
    for (size_t i=0; i<a.v.size(); ++i){
        const auto& v = a.v[i]; const auto& next = b.v[i];
        check(std::isfinite(v.px+v.py+v.pz+v.nx+v.ny+v.nz),"invalid skinned vertex");
        const int material = (int)v.mt;
        if (material == M_KINTSUGI && v.py > actor.feet.y+1.65f) mask = true;
        if (material == M_SUIT && std::fabs(v.px-next.px) > .001f) sway = true;
        if (material == M_CURATOR_SOLE && v.py < actor.feet.y+.06f){
            check(v.px == next.px && v.py == next.py && v.pz == next.pz,"idle boots slid");
            planted = true;
        }
    }
    check(mask && planted && sway,"expected porcelain, grounded boots and gentle sway");

    const DynState blockingArrival = visitor(w,.26f,3.18f,1);
    // Sample boot motion throughout the steady walk, not just the two rest poses.
    V3 previous[2]; bool haveBoots=false, stride=false;
    for (int frame=0; frame<480; ++frame){
        step(blockingArrival);
        if (actor.feet.z < 7.3f || actor.feet.z > 9.3f) continue;
        a.clear();
        draw_curator(a,1.f+frame/30.f,indoors);
        V3 feet[2]{};
        int n[2]{};
        // Both soles have the same topology and are emitted consecutively.
        int total=0;
        for (const Vert& v : a.v) if ((int)v.mt==M_CURATOR_SOLE) ++total;
        int index=0;
        for (const Vert& v : a.v) if ((int)v.mt==M_CURATOR_SOLE){
            const int side=index++>=total/2;
            feet[side]+={v.px,v.py,v.pz}; ++n[side];
        }
        check(n[0] && n[1],"both boots should be present during the walk");
        for (int i=0;i<2;++i) feet[i]*=1.f/n[i];
        check(horizontal2(feet[1]-feet[0]) > .016f,"boots crossed during a stride");
        if (haveBoots){
            if (!(len(feet[0]-previous[0])<.17f && len(feet[1]-previous[1])<.17f)){
                std::fprintf(stderr,"Curator: a boot snapped at z %.3f (%.3f m, %.3f m)\n",
                             actor.feet.z,len(feet[0]-previous[0]),len(feet[1]-previous[1]));
                return 1;
            }
            stride |= std::fabs(feet[0].z-feet[1].z)>.28f;
        }
        for (int i=0;i<2;++i) previous[i]=feet[i];
        haveBoots=true;
    }
    check(haveBoots && stride,"expected alternating steps with a visible stride");
    check(actor.feet.z >= portalOut && actor.feet.z < portalOut+.27f,"actor did not wait outside the occupied opening");
    bool crossed=false;
    for (int i=0;i<480 && !near(actor.feet,g_house.curatorDesk);++i){
        step(indoors);
        crossed |= inPortal(actor.feet.z);
    }
    check(crossed && near(actor.feet,g_house.curatorDesk),"actor did not walk to the desk through the door");
    for (int i=0;i<60;++i) step(indoors); // allow the arrival turn to finish before measuring idle

    // The ledger should lift from the desk, then settle even when a visitor interrupts the turn.
    float time=18.f;
    const auto advance = [&](const DynState& st){
        step(st);
        a.clear();
        time+=1.f/30.f;
        draw_curator(a,time,st);
    };
    // Keep the soles fixed through unattended ledger turns and their idle gap.
    const auto rememberSoles = [&](const DynState& st){
        a.clear();
        draw_curator(a,time,st);
        b.clear();
        for (const Vert& v : a.v) if ((int)v.mt==M_CURATOR_SOLE) b.v.push_back(v);
        check(!b.v.empty(),"no soles at the station");
    };
    const auto checkSoles = [&]{
        size_t sole=0;
        for (const Vert& v : a.v) if ((int)v.mt==M_CURATOR_SOLE){
            check(sole<b.v.size(),"sole geometry changed after arrival");
            const Vert& planted=b.v[sole++];
            const V3 d{v.px-planted.px,v.py-planted.py,v.pz-planted.pz};
            if (dot(d,d)>=.001f*.001f){
                std::fprintf(stderr,"Curator: planted sole moved %.3f m at %.2f s, position (%.3f, %.3f)\n",
                             len(d),time,actor.feet.x,actor.feet.z);
                std::exit(1);
            }
        }
        check(sole==b.v.size(),"some soles went missing after arrival");
    };

    const auto pageTop = [&]{
        float y=0.f;
        for (const Vert& v : a.v) if ((int)v.mt==M_PAPER &&
            v.px>1.24f && v.px<1.44f && v.pz>2.68f && v.pz<2.88f && v.py<.94f)
            y=std::max(y,v.py);
        return y;
    };
    rememberSoles(indoors);
    const auto waitForPage = [&]{
        for (int i=0;i<420;++i){
            advance(indoors);
            checkSoles();
            if (pageTop()>.867f) return true;
        }
        return false;
    };
    check(waitForPage(),"waiting at the desk did not turn the ledger page");
    for (int i=0;i<900;++i){
        advance(indoors);
        checkSoles();
        if (i>=150) check(pageTop()<.825f,"the ledger turned again too soon");
    }
    check(waitForPage(),"the ledger did not turn again after the cooldown");
    DynState converse=indoors;
    converse.guideConversation=true;
    for (int i=0;i<70;++i) advance(converse);
    check(pageTop()>.818f && pageTop()<.825f,"the interrupted page did not settle flat");
    rememberSoles(converse);
    for (int i=0;i<45;++i){
        advance(converse);
        checkSoles();
    }

    for (int i=0; i<120 && actor.feet.z < portalIn+.045f; ++i) step(outdoors);
    check(inPortal(actor.feet.z),"actor did not start the return through the opening");
    const DynState blockingExit = visitor(w,actor.feet.x,actor.feet.z+.62f,0);
    for (int i=0; i<120; ++i) step(blockingExit);
    check(actor.feet.z <= portalIn,"actor did not back out to yield the occupied doorway");

    // On the wide porch he can step out of the lane instead of blocking the visitor.
    for (int i=0;i<180 && actor.feet.z<4.31f;++i) step(outdoors);
    const V3 porch=actor.feet;
    check(porch.z>=4.30f && porch.z<4.40f,"the actor did not reach the porch");
    const DynState approaching=visitor(w,porch.x,porch.z+.92f,0);
    for (int i=0;i<32;++i) step(approaching);
    check(std::fabs(actor.feet.x-porch.x)>.42f && std::fabs(actor.feet.z-porch.z)<.07f,
          "the actor did not step aside on the porch");
    for (int i=0;i<480 && !near(actor.feet,g_house.curatorFire);++i) step(outdoors);
    check(near(actor.feet,g_house.curatorFire),"actor did not walk back to camp");
    for (int i=0;i<60;++i) step(outdoors);
    rememberSoles(outdoors);
    bool warming=false;
    for (int i=0;i<430;++i){
        advance(outdoors);
        checkSoles();
        if (handHeight()>relaxed+.105f){ warming=true; break; }
    }
    check(warming,"the Curator did not raise his hands toward the fire");
    DynState campVisitor=visitor(w,-2.50f,12.92f,0);
    campVisitor.guideConversation=true;
    for (int i=0;i<45;++i) advance(campVisitor);
    check(handHeight()<relaxed+.09f,"the Curator kept warming his hands during conversation");
    for (int i=0;i<900;++i){
        advance(outdoors);
        checkSoles();
        check(handHeight()<relaxed+.09f,"hand warming restarted too soon after interruption");
    }
    std::puts("Curator: planted gait and station soles, sight, yielding, and activity cooldowns and interruptions passed");
}
