#include "curator_scene.h"
#include "curator_ledger.h"
#include <bit>

namespace {
using namespace curatorScene;
constexpr float MaskY = 1.787f, StepCycle = .98f, WalkSpeed = 1.16f;
constexpr float SideStep = .58f, SideDuration = .78f;
constexpr float PivotDuration = .235f;
constexpr float StancePhase = .58f, PhaseLead = .11f;
const V3 SoleToAnkle{0,.140f,-.012f};

enum Joint : uint8_t {
    Root, Pelvis, Chest, Neck, MantleHem, RightSkirt, LeftSkirt,
    RightShoulder, RightElbow, RightWrist, LeftShoulder, LeftElbow, LeftWrist,
    RightHip, RightKnee, RightFoot, LeftHip, LeftKnee, LeftFoot, JointCount
};
struct Bind { Joint parent; V3 origin; };
const Bind rig[]{
    {Root,{}}, {Root,{0,.99f,0}}, {Pelvis,{0,1.21f,0}}, {Chest,{0,1.63f,-.004f}}, {Chest,{0,1.37f,-.08f}},
    {Pelvis,{-.104f,.934f,0}}, {Pelvis,{.104f,.934f,0}},
    {Chest,{-.205f,1.501f,.006f}}, {RightShoulder,{-.205f,1.227f,.006f}}, {RightElbow,{-.205f,.960f,.006f}},
    {Chest,{.205f,1.501f,.006f}}, {LeftShoulder,{.205f,1.227f,.006f}}, {LeftElbow,{.205f,.960f,.006f}},
    {Pelvis,{-.106f,.985f,0}}, {RightHip,{-.115f,.538f,.019f}}, {RightKnee,{-.124f,.140f,-.049f}},
    {Pelvis,{.106f,.985f,0}}, {LeftHip,{.115f,.538f,.019f}}, {LeftKnee,{.124f,.140f,-.049f}},
};
static_assert(NP(rig) == JointCount);
struct Leg { Joint hip, knee, foot; };
constexpr Leg legs[]{ {RightHip,RightKnee,RightFoot}, {LeftHip,LeftKnee,LeftFoot} };

struct PackedVertex {
    int16_t x,y,z,nx,ny,nz;
    uint16_t u,v;
    Joint joints[4];
    uint8_t blend[3];  // entries 1–3; the largest weight is the remainder
};
struct ModelBatch { size_t start, count; int mat; };
#include "curator_mesh.inc"

#include "curator_actions.inc"
static_assert(NP(curatorActions) == static_cast<int>(CuratorAction::Count));

struct Adjust { V3 shift, turn; };
using Pose = Adjust[JointCount];

const CuratorActionClip& clip(CuratorAction action){ return curatorActions[static_cast<int>(action)]; }

void blendAction(Pose& pose,CuratorAction action,float phase,float weight,float mirror=1.f){
    if (weight <= 0.f) return;
    const auto& c = clip(action);
    const float frame = clampf(phase,0.f,1.f)*(c.frames-1);
    const int lo = std::min((int)frame,(int)c.frames-2);
    unsigned unmatched=(1u<<RightHip)-2u;
    for (int n=0;n<c.trackCount;++n){
        const auto& track = c.tracks[n];
        if (track.joint==Root || track.joint>=RightHip) continue;  // navigation and planted legs take precedence
        Joint joint = track.joint;
        if (mirror < 0.f){
            if (joint==RightSkirt || joint==LeftSkirt) joint = joint==RightSkirt ? LeftSkirt : RightSkirt;
            if (joint>=RightShoulder && joint<=LeftWrist) joint = Joint(joint+(joint<LeftShoulder ? 3 : -3));
        }
        const int width = std::popcount((unsigned)track.channels);
        const float* a = track.samples+lo*width;
        float values[6]{};
        int i=0;
        for (int k=0;k<6;++k) if (track.channels & (1u<<k)){
            values[k]=mixf(a[i],a[i+width],frame-lo);
            ++i;
        }
        auto& jointPose=pose[joint];
        jointPose.shift=mix(jointPose.shift,{values[0]*mirror,values[1],values[2]},weight);
        jointPose.turn=mix(jointPose.turn,{values[3],values[4]*mirror,values[5]*mirror},weight);
        unmatched &= ~(1u<<joint);
    }
    while (unmatched){
        const int i=std::countr_zero(unmatched);
        pose[i].shift=pose[i].shift*(1.f-weight);
        pose[i].turn=pose[i].turn*(1.f-weight);
        unmatched &= unmatched-1;
    }
}

struct Vertex { V3 p,n; float u,v; Joint joints[4]; float blend[3]; };
Vertex bindMesh[NP(modelVertices)];
struct Shaded { V3 p,n; };
Shaded skinnedMesh[NP(modelVertices)];
V3 bindOffset[JointCount];
struct LegBind { M4 hipRotation, kneeRotation; float hipLength, kneeLength; };
LegBind legBind[2];

struct Foot { V3 sole; float heading, pitch, roll; };
struct Station { V3 origin; float heading; Foot feet[2]; };
Station desk, camp;
Route route;
Sight sight;
constexpr size_t NoActor = size_t(-1);
size_t actorIndex = NoActor;

struct Travel {
    V3 pos;
    float distance = 0.f, heading = 0.f, speed = 0.f, walk = 0.f, cadence = 0.f;
    int direction = 1, portalDirection = 0;
    bool returningToCamp = true, retreating = false;
    bool deskGreeting = false;
    enum class Step { Idle, Start, Walk, Stop };
    Step step = Step::Idle;
    float transition=0.f, strideOut=0.f;
    float turnPhase=0.f, turnAmount=0.f, turnSign=1.f;
    float pivotClock=0.f;
    int pivotFoot=0;
    Foot pivotFeet[2], pivotLanding;
    bool pivoting=false;
    float sideTime=0.f, sideSign=0.f, sideBlend=0.f;
    bool sidingOut=false;
} travel;

struct Motion {
    float last = -1.f, gaze = 0.f, turn = 0.f, pitch = .131f, focus = 0.f, listen = 0.f, reply = 0.f, bowAt = -10.f;
    bool noticed = false, conversing = false;
    float elapsed=0.f, noticeAge=0.f;
    float stationTime=0.f, activityPhase=0.f, activityWeight=0.f;
    float nextDeskActivity=0.f, nextCampActivity=0.f;
    float page=0.f, pageStart=0.f, handHold=0.f;
    enum class Activity { None, Desk, Camp };
    Activity activity=Activity::None;
    bool active=false;
} motion;

M4 placed(M4 frame,V3 origin){
    frame.m[12] = origin.x; frame.m[13] = origin.y; frame.m[14] = origin.z;
    return frame;
}

M4 translated(M4 frame,V3 offset){
    return placed(frame,frame.point(offset));
}

M4 articulate(M4 frame,V3 offset,V3 angle){
    frame = translated(frame,offset);
    if (angle.y != 0.f) frame = M4::mul(frame,M4::rotY(angle.y));
    if (angle.x != 0.f) frame = M4::mul(frame,M4::rotX(angle.x));
    if (angle.z != 0.f) frame = M4::mul(frame,M4::rotZ(angle.z));
    return frame;
}

float floorAt(V3 p){ return groundY(p.x,p.z); }
float toeOut(Leg leg){ return leg.hip==RightHip ? -.083f : .083f; }

Foot plant(V3 p,float heading,Leg leg,float stagger=0.f){
    const V3 offset = rig[leg.foot].origin-SoleToAnkle;
    const M4 frame = M4::rotY(heading);
    p += frame.dir({offset.x,0,offset.z+stagger});
    heading += toeOut(leg);
    const V3 front = M4::rotY(heading).dir({0,0,.101f}), across = frame.dir({.054f,0,0});
    float pitch = 0.f, roll = 0.f;
    if (p.z > 5.93f && p.z < 6.96f && std::fabs(p.x) < 1.55f){
        // Set the whole contact patch on a tread, not across a riser.
        const bool outbound = std::cos(heading) >= 0.f;
        const float sample = p.z + (outbound ? .048f : -.048f);
        const float tread = std::floor((sample-6.f)/.3f);
        const float middle = 6.15f+.3f*tread;
        p.z = middle+(outbound ? -.05f : .05f);
        p.y = floorAt({p.x,0,middle});
    } else {
        p.y = floorAt(p);
        pitch = std::atan((floorAt(p-front)-floorAt(p+front))/.202f);
        roll = std::atan((floorAt(p+across)-floorAt(p-across))/.108f);
    }
    p.y -= .001f;
    return {p,heading,clampf(pitch,-.28f,.28f),clampf(roll,-.24f,.24f)};
}

Station station(V3 p,float heading){
    p.y = floorAt(p);
    return {p,heading,{plant(p,heading,legs[0],.031f),plant(p,heading,legs[1],-.026f)}};
}

Foot mixFeet(const Foot& a,const Foot& b,float t){
    return {mix(a.sole,b.sole,t),a.heading+turn(a.heading,b.heading)*t,
            mixf(a.pitch,b.pitch,t),mixf(a.roll,b.roll,t)};
}

void rollFoot(Foot& foot,float angle,float pivot){
    if (angle == 0.f) return;
    const V3 contact{0,0,pivot};
    const V3 delta = M4::rotX(foot.pitch).dir(contact)-M4::rotX(foot.pitch+angle).dir(contact);
    foot.sole += M4::rotY(foot.heading).dir(delta);
    foot.pitch += angle;
}

bool onSteps(float z){ return z > 5.88f && z < 7.04f; }

float bodyFloor(V3 p){
    const float y = floorAt(p);
    if (!onSteps(p.z)) return y;
    return (2.f*y+floorAt(p-V3{0,0,.155f})+floorAt(p+V3{0,0,.155f}))*.25f;
}

float routeHeading(float s,int direction){
    s = clampf(s,0.f,route.length());
    const float h = route.heading(s,direction);
    const float facing = direction > 0 ? camp.heading : travel.deskGreeting ? -2.62f : desk.heading;
    const float left = direction > 0 ? route.length()-s : s;
    return h+turn(h,facing)*(1.f-smoothf(0.f,.57f,left));
}

float cycle(float time,float duration){ return std::fmod(time/duration,1.f); }

bool atDesk(){ return travel.distance < .009f; }
bool atCamp(){ return travel.distance > route.length()-.009f; }

V3 restTarget(){
    if (atDesk() && !travel.deskGreeting) return curatorLedgerGrip(motion.page);
    if (atCamp() && motion.active) return FIRE+V3{0,.39f,0};
    if (atDesk()) return {-1.f,1.5f,.9f};   // the visitor's side of the desk
    if (atCamp()) return mix(FIRE+V3{0,.42f,0},{0,1.47f,6.45f},smoothf(.3f,.94f,std::sin(motion.elapsed*.52f)));
    const V3 ahead=route.at(travel.distance+travel.direction*.8f);
    return ahead+V3{0,travel.pos.y+1.40f,0};
}

Foot walkFoot(int i);
Foot stationFoot(int i,float heading);
M4 boneFrame(V3 a,V3 b,V3 forward);

float proximity(V3 to,const DynState& st){
    const V3 d=st.eye-to;
    const float d2=dot(d,d);
    if (d2>=maxSight*maxSight || !sight.clear(to,st.eye,theWorld())) return 0.f;
    return 1.f-smoothf(7.f,maxSight*maxSight,d2);
}

void updateActivity(float dt,const DynState& st){
    auto& m=motion;
    m.elapsed+=dt;
    const auto desired=atDesk() ? Motion::Activity::Desk : atCamp() ? Motion::Activity::Camp : Motion::Activity::None;
    const bool approachingDesk=!travel.returningToCamp && travel.distance < .57f;
    const bool atFire=atCamp() && travel.returningToCamp;
    bool engaged=false;
    if (approachingDesk || atFire){
        const V3 mask=travel.pos+V3{0,MaskY-.037f,0};
        const V3 visitor=st.eye-mask;
        const float engageRange=approachingDesk && travel.deskGreeting ? 1.65f : 1.55f;
        const bool nearby=dot(visitor,visitor)<engageRange*engageRange;
        if (nearby || st.guideConversation) engaged=proximity(mask,st)>(nearby ? .5f : .1f);
    }
    // A visitor can change the stance; starting and finishing a page turn cannot.
    travel.deskGreeting=approachingDesk && engaged;
    const bool stationary=(atFire || (atDesk() && approachingDesk)) && travel.speed<.01f && travel.sideSign==0.f;
    if (!stationary || engaged){
        m.active=false;
        m.stationTime=0.f;
    } else if (!m.active){
        m.stationTime+=dt;
        const bool reading=desired==Motion::Activity::Desk;
        float& next=reading ? m.nextDeskActivity : m.nextCampActivity;
        const float dwell=reading ? 8.f : 10.f;
        if (m.stationTime>=dwell && m.elapsed>=next){
            // Cooldown survives interruptions and trips between the two stations.
            next=m.elapsed+(reading ? 40.f : 55.f);
            m.activity=desired;
            m.active=true;
            m.stationTime=0.f;
            m.activityPhase=0.f;
            m.pageStart=m.page;
        }
    }
    const bool aligned=m.activity!=Motion::Activity::Desk || std::fabs(turn(travel.heading,desk.heading)) < .22f;
    const float target=m.active && aligned ? 1.f : 0.f;
    m.activityWeight=mixf(m.activityWeight,target,1.f-std::exp(-dt*(target>0.f ? 5.f : 10.f)));
    if (target>0.f){
        const auto action=m.activity==Motion::Activity::Desk ? CuratorAction::Desk : CuratorAction::Camp;
        m.activityPhase=std::min(1.f,m.activityPhase+dt/clip(action).duration);
        if (m.activity==Motion::Activity::Desk)
            m.page=mixf(m.pageStart,1.f-m.pageStart,smoothf(.42f,.64f,m.activityPhase));
        if (m.activityPhase>=1.f){ m.active=false; m.stationTime=0.f; }
    } else if (std::fabs(m.page-std::round(m.page))>.0001f) {
        const float endpoint=std::round(m.page);
        m.page+=clampf(endpoint-m.page,-2.2f*dt,2.2f*dt);
    } else m.page=std::round(m.page);
    const float hold=m.active && m.activity==Motion::Activity::Desk && aligned
        ? smoothf(.14f,.23f,m.activityPhase)*(1.f-smoothf(.66f,.83f,m.activityPhase)) : 0.f;
    m.handHold=mixf(m.handHold,hold,1.f-std::exp(-12.f*dt));
}

void updateStride(float dt,float ds,float angle,float targetHeading){
    auto& m=travel;
    using Step=Travel::Step;
    const float speed=ds/(dt*WalkSpeed);
    const float prev=m.walk;
    m.walk=mixf(m.walk,clampf(speed,0.f,1.f),1.f-std::exp(-8.5f*dt));
    if (speed>.12f && (m.step==Step::Idle || m.step==Step::Stop)){
        m.step=Step::Start; m.transition=0.f;
    } else if (speed<.17f && (m.step==Step::Walk || (m.step==Step::Start && m.transition>.20f))){
        m.step=Step::Stop; m.transition=0.f; m.strideOut=prev;
    }
    if (m.step==Step::Start || m.step==Step::Stop){
        const bool start=m.step==Step::Start;
        const auto action=start ? CuratorAction::Start : CuratorAction::Stop;
        m.transition+=dt/clip(action).duration;
        if (m.transition>=1.f) m.step=start ? Step::Walk : Step::Idle;
    }
    const float pivot=std::fabs(angle)>1e-5f ? 1.f : 0.f;
    m.turnAmount=mixf(m.turnAmount,pivot,1.f-std::exp(-10.f*dt));
    if (pivot){
        m.turnSign=std::copysign(1.f,angle);
        m.turnPhase=std::fmod(m.turnPhase+std::fabs(angle)/.93f,1.f);
    }
    if (speed>.20f || m.sideSign!=0.f){
        m.pivoting=false;
        m.pivotClock=0.f;
        return;
    }
    if (!m.pivoting && !pivot) return;
    if (!m.pivoting){
        m.pivoting=true;
        m.pivotFoot=angle>0.f ? 0 : 1;
        for (int i=0;i<2;++i) m.pivotFeet[i]=stationFoot(i,m.heading-angle);
    }
    if (m.pivotClock==0.f){
        // A planted boot has toe-out relative to the body, not a heading error.
        const auto stanceHeading=[&](int foot){ return m.pivotFeet[foot].heading-toeOut(legs[foot]); };
        int foot=m.pivotFoot;
        if (std::fabs(turn(stanceHeading(foot),targetHeading))<.04f) foot=1-foot;
        const float heading=stanceHeading(foot);
        const float change=turn(heading,targetHeading);
        if (std::fabs(change)<.04f){
            m.pivoting=false;
            return;
        }
        m.pivotFoot=foot;
        m.pivotLanding=stationFoot(foot,heading+clampf(change,-1.20f,1.20f));
    }
    m.pivotClock+=dt;
    if (m.pivotClock>=PivotDuration){
        m.pivotFeet[m.pivotFoot]=m.pivotLanding;
        m.pivotFoot=1-m.pivotFoot;
        m.pivotClock=0.f;
    }
}

bool yieldOnPorch(float dt,int direction,const DynState& st){
    auto& m=travel;
    const auto origin=route.at(m.distance);
    const V3 ahead=route.at(m.distance+direction*.95f);
    const V3 visitor=st.player-origin;
    const bool porch=origin.z>4.20f && origin.z<5.40f && std::fabs(origin.x)<.65f;
    const bool inLane=direction>0 ? visitor.z>=-.07f : visitor.z<=.07f;
    const bool approaching=porch && st.player.z>portalOut+.28f && inLane && horizontal2(visitor)<1.48f*1.48f &&
        horizontal2(st.player-ahead)<.85f*.85f && proximity(m.pos+V3{0,MaskY-.04f,0},st)>.25f;
    const auto clear=[&](V3 pos){ return !staticBlocked(theWorld(),pos) && !visitorBlocks(pos,st); };
    if (!m.sideSign){
        if (!approaching || m.retreating) return false;
        for (const float sign : {visitor.x<=0.f ? 1.f : -1.f, visitor.x<=0.f ? -1.f : 1.f}){
            if (!clear(origin+V3{sign*SideStep*.5f,0,0}) || !clear(origin+V3{sign*SideStep,0,0})) continue;
            m.sideSign=sign; m.sidingOut=true; break;
        }
        if (!m.sideSign) return false;
    }
    if (m.sideTime>=1.f && !approaching && clear(origin) && clear(ahead)) m.sidingOut=false;
    const float p=clampf(m.sideTime+(m.sidingOut ? dt : -dt)/SideDuration,0.f,1.f);
    V3 pos=origin+V3{m.sideSign*SideStep*smoothf(0.f,1.f,p),0,0};
    if (clear(pos)){
        pos.y=floorAt(pos);
        m.pos=pos;
        theWorld().actors[actorIndex].feet=pos;
        m.sideTime=p;
    } else if (m.sidingOut && m.sideTime<.5f) m.sidingOut=false;
    if (m.sideTime<=0.f && !m.sidingOut) m.sideSign=0.f;
    m.sideBlend=smoothf(0.f,.19f,m.sideTime)*(1.f-.45f*smoothf(.78f,1.f,m.sideTime));
    m.speed=0.f;
    return true;
}

void reachLedger(M4 (&pose)[JointCount],float amount,float page){
    if (amount < .002f) return;
    const V3 hand=curatorLedgerGrip(page), shoulder=pose[LeftShoulder].point({});
    const V3 finger=norm(V3{.14f,-.59f,.81f});
    const V3 desired=hand-finger*.083f;
    const V3 rest=pose[LeftWrist].point({});
    const V3 target=mix(rest,desired,amount);
    constexpr float upper=.274f, lower=.267f;
    const V3 ray=norm(target-shoulder);
    const float reach=clampf(len(target-shoulder),.098f,upper+lower-.001f);
    const V3 wrist=shoulder+ray*reach;
    const V3 restElbow=pose[LeftElbow].point({})-shoulder;
    const V3 pole=restElbow+V3{.12f,-.16f,0};
    const V3 bend=norm(pole-ray*dot(pole,ray));
    const float along=(reach*reach+upper*upper-lower*lower)/(2.f*reach);
    const V3 elbow=shoulder+ray*along+bend*std::sqrt(std::max(0.f,upper*upper-along*along));
    const V3 front=pose[Chest].dir({0,0,1});
    pose[LeftShoulder]=boneFrame(shoulder,elbow,front);
    pose[LeftElbow]=boneFrame(elbow,wrist,front);
    const V3 reaching=norm(mix(-pose[LeftWrist].dir({0,1,0}),finger,amount));
    pose[LeftWrist]=boneFrame(wrist,wrist+reaching,{0,0,1});
}
Foot positionFoot(int i){
    const auto& m=travel;
    if (m.sideSign != 0.f){
        const float p=clampf(m.sideTime,0.f,1.f);
        const bool leading=(i==0)==(m.sideSign*std::cos(m.heading)<0.f);
        const float step=leading ? clampf(p/.58f,0.f,1.f) : clampf((p-.42f)/.58f,0.f,1.f);
        V3 pos=route.at(m.distance);
        pos.x+=m.sideSign*SideStep*smoothf(0.f,1.f,step);
        Foot f=plant(pos,m.heading,legs[i]);
        f.sole.y+=.060f*std::sin(PI*step);
        return f;
    }
    if (m.pivoting){
        if (i!=m.pivotFoot || m.pivotClock==0.f) return m.pivotFeet[i];
        const float t=smoothf(0.f,PivotDuration,m.pivotClock);
        Foot f=mixFeet(m.pivotFeet[i],m.pivotLanding,t);
        f.sole.y+=.050f*std::sin(PI*t);
        return f;
    }
    return walkFoot(i);
}

Foot stationFoot(int i,float heading){
    if (!atDesk() && !atCamp()) return plant(travel.pos,heading,legs[i]);
    const auto& stand=atDesk() ? desk : camp;
    return heading==stand.heading ? stand.feet[i] :
        plant(stand.origin,heading,legs[i],i==0 ? .031f : -.026f);
}

Foot walkFoot(int i){
    const auto& m = travel;
    const float edge = std::min(m.distance,route.length()-m.distance);
    const float amount = m.walk*smoothf(0.f,.44f,edge);
    if (edge < .0001f || amount < .002f) return stationFoot(i,m.heading);
    const float phase = std::fmod(m.cadence/StepCycle+i*.5f+PhaseLead,1.f);
    const float t = clampf((phase-StancePhase)/(1.f-StancePhase),0.f,1.f);
    const float strike = m.distance + m.direction*(StancePhase*.5f-phase)*StepCycle;
    const int facing = m.retreating ? -m.direction : m.direction;
    const auto contact = [&](float s){ return plant(route.at(s),routeHeading(s,facing),legs[i]); };
    Foot f = contact(strike);
    const bool stairs = onSteps(f.sole.z) || onSteps(m.pos.z);
    if (t > 0.f){
        const Foot landing = contact(strike+m.direction*StepCycle);
        f = mixFeet(f,landing,smoothf(0.f,1.f,t));
        f.sole.y += (stairs ? .106f : .067f)*std::sin(PI*t);
        if (!stairs && !m.retreating)
            rollFoot(f,.23f*(1.f-smoothf(0.f,.42f,t))-.08f*smoothf(.50f,1.f,t),t < .45f ? .14f : -.072f);
    } else if (!stairs && !m.retreating){
        const float toeOff = .23f*smoothf(.43f,StancePhase,phase);
        const float heelStrike = -.08f*(1.f-smoothf(0.f,.14f,phase));
        rollFoot(f,toeOff+heelStrike,toeOff > 0.f ? .14f : -.072f);
    }
    if (amount < .997f) f = mixFeet(plant(m.pos,m.heading,legs[i]),f,amount);
    // On a tight bend, the path's upcoming tangent can otherwise send an inside
    // step across the opposite leg. Keep each sole on its own side of the hips.
    const V3 lateral = M4::rotY(m.heading).dir({i==0 ? -1.f : 1.f,0,0});
    const float correction = .085f-dot(f.sole-m.pos,lateral);
    if (correction > 0.f){
        const float ground = floorAt(f.sole);
        f.sole += lateral*correction;
        f.sole.y += std::max(0.f,floorAt(f.sole)-ground);
    }
    return f;
}

M4 boneFrame(V3 a,V3 b,V3 forward){
    const V3 y = norm(a-b), x = norm(cross(y,forward)), z = cross(x,y);
    M4 m;
    m.m[0]=x.x; m.m[1]=x.y; m.m[2]=x.z;
    m.m[4]=y.x; m.m[5]=y.y; m.m[6]=y.z;
    m.m[8]=z.x; m.m[9]=z.y; m.m[10]=z.z;
    m.m[12]=a.x; m.m[13]=a.y; m.m[14]=a.z;
    return m;
}

M4 inverseBind(V3 a,V3 b){
    M4 m = boneFrame(a,b,{0,0,1});
    std::swap(m.m[1],m.m[4]); std::swap(m.m[2],m.m[8]); std::swap(m.m[6],m.m[9]);
    m.m[12]=m.m[13]=m.m[14]=0.f;
    return m;
}

void poseLeg(M4 (&pose)[JointCount],int i,V3 forward){
    const Leg leg = legs[i];
    const LegBind& bind = legBind[i];
    const V3 a = pose[Pelvis].point(bindOffset[leg.hip]), c = pose[leg.foot].point({});
    const V3 d = c-a, ray = norm(d);
    const float reach = std::min(len(d),bind.hipLength+bind.kneeLength-.001f);
    const float along = (reach*reach+bind.hipLength*bind.hipLength-bind.kneeLength*bind.kneeLength)/(2.f*reach);
    const V3 pole = forward+V3{pose[Root].m[0],0,pose[Root].m[2]}*(i==0 ? -.075f : .075f);
    const V3 bend = norm(pole-ray*dot(pole,ray));
    const V3 b = a+ray*along+bend*std::sqrt(std::max(0.f,bind.hipLength*bind.hipLength-along*along));
    pose[leg.hip] = M4::mul(boneFrame(a,b,forward),bind.hipRotation);
    pose[leg.knee] = M4::mul(boneFrame(b,c,forward),bind.kneeRotation);
}

float beat(float t,float arrive,float hold,float end){
    return smoothf(0.f,arrive,t)*(1.f-smoothf(hold,end,t));
}

void poseCurator(M4 (&pose)[JointCount],const DynState& st,float t){
    const auto& place = travel;
    auto& m = motion;
    const float dt = m.last < 0.f ? 0.f : clampf(t-m.last,0.f,.05f);
    m.last = t;
    const M4 orientation = M4::rotY(place.heading);
    const V3 forward = orientation.dir({0,0,1});
    const V3 idleLook=restTarget()-place.pos-V3{0,MaskY-.045f,0};
    const V3 mask = place.pos + V3{0,MaskY-.045f,0} + M4::rotY(place.heading+m.gaze).dir({0,0,.062f});
    const V3 visitor = st.eye-mask;
    const float d2 = dot(visitor,visitor);
    const float yaw = turn(place.heading,std::atan2(visitor.x,visitor.z));
    const float view=smoothf(.18f,.45f,d2)*(1.f-smoothf(1.46f,2.27f,std::fabs(yaw)));
    const float interest=view>.001f ? view*proximity(mask,st) : 0.f;
    const float attention = interest*(1.f-.37f*place.walk)*(1.f-.65f*m.handHold);
    const float quick=1.f-std::exp(-12.f*dt), slow=1.f-std::exp(-3.1f*dt);
    m.focus += (attention-m.focus)*quick;
    const bool conversing = interest > .34f && place.walk < .32f && st.guideConversation;
    if ((m.focus > .42f && !m.noticed) || (conversing && !m.conversing)) m.bowAt = t;
    if (m.focus > .42f){
        m.noticed=true;
        m.noticeAge=std::min(.7f,m.noticeAge+dt);
    } else if (m.focus < .18f) {
        m.noticed=false;
        m.noticeAge=0.f;
    }
    m.conversing = conversing;

    const float idleYaw=clampf(turn(place.heading,std::atan2(idleLook.x,idleLook.z)),-.68f,.68f);
    const float idlePitch=std::atan2(-idleLook.y,std::sqrt(horizontal2(idleLook)));
    const float aim=mixf(idleYaw,clampf(yaw,-1.49f,1.52f),attention);
    const float pitch=std::atan2(-visitor.y,std::sqrt(horizontal2(visitor)));
    m.gaze += (aim-m.gaze)*quick;
    m.turn += (clampf(yaw,-1.28f,1.28f)*attention*smoothf(.10f,.46f,m.noticeAge)-m.turn)*slow;
    m.pitch += (mixf(clampf(idlePitch,-.22f,.60f),clampf(pitch,-.29f,.25f),attention)-m.pitch)*quick;
    m.listen += ((conversing ? interest : 0.f)-m.listen)*slow;
    const float reply = conversing ? beat(st.guideReplyAge,.29f,.57f,1.34f) : 0.f;
    m.reply += (reply-m.reply)*quick;

    const float bow = beat(t-m.bowAt,.23f,.31f,.95f)*(1.f-place.walk);
    const float lift=std::max(.24f*bow,m.reply);
    const float walkPhase=std::fmod(place.cadence/StepCycle+PhaseLead,1.f);
    Pose local{};
    blendAction(local,CuratorAction::Idle,cycle(t,clip(CuratorAction::Idle).duration),1.f);
    blendAction(local,CuratorAction::Walk,walkPhase,place.walk);
    using Step=Travel::Step;
    if (place.step==Step::Start)
        blendAction(local,CuratorAction::Start,place.transition,1.f-smoothf(.48f,1.f,place.transition));
    if (place.step==Step::Stop)
        blendAction(local,CuratorAction::Stop,place.transition,place.strideOut*(1.f-smoothf(.65f,1.f,place.transition)));
    blendAction(local,CuratorAction::Turn,place.turnPhase,place.turnAmount*(1.f-place.walk),place.turnSign);
    blendAction(local,CuratorAction::Sidestep,place.sideTime,place.sideBlend,-place.sideSign*std::cos(place.heading));
    if (m.activity!=Motion::Activity::None){
        const auto action=m.activity==Motion::Activity::Desk ? CuratorAction::Desk : CuratorAction::Camp;
        blendAction(local,action,m.activityPhase,m.activityWeight);
    }
    if (m.activity==Motion::Activity::Desk){
        // Move over the working edge of the console, not through it.
        local[Pelvis].shift += V3{0,-.145f,.193f}*m.handHold;
        local[Chest].turn.x+=.55f*m.handHold;
    }
    local[Pelvis].turn.y+=.10f*m.turn;
    local[Chest].turn.x+=.058f*bow+.030f*m.listen;
    local[Chest].turn.y+=.29f*m.turn;
    local[Neck].turn.x = .35f*local[Neck].turn.x + m.pitch
        - local[Pelvis].turn.x - local[Chest].turn.x + .118f*bow + .030f*m.reply;
    local[Neck].turn.y+=clampf(m.gaze-local[Pelvis].turn.y-local[Chest].turn.y,-.97f,.97f);
    local[Neck].turn.z-=.041f*m.listen;
    local[LeftShoulder].turn+=V3{-.31f,-.10f,.10f}*lift;
    local[LeftElbow].turn+=V3{-.43f,0,-.10f}*lift;
    local[LeftWrist].turn+=V3{.11f,.45f,-.05f}*lift;

    pose[Root] = placed(orientation,place.pos);
    const M4 pelvis = articulate(pose[Root],bindOffset[Pelvis]+local[Pelvis].shift,local[Pelvis].turn);
    float lowerHip = 0.f;
    for (int i=0; i<2; ++i){
        const Foot f = positionFoot(i);
        pose[legs[i].foot] = translated(articulate(M4::translate(f.sole),{},{f.pitch,f.heading,f.roll}),SoleToAnkle);
        // Keep the supporting leg in reach even at the outward end of a stair step.
        const V3 ankle = pose[legs[i].foot].point({});
        const V3 hip = pelvis.point(bindOffset[legs[i].hip]);
        const float extension = legBind[i].hipLength+legBind[i].kneeLength-.006f;
        const float up = std::sqrt(std::max(0.f,extension*extension-horizontal2(hip-ankle)));
        lowerHip = std::min(lowerHip,ankle.y+up-hip.y);
    }
    local[Pelvis].shift.y += lowerHip;
    for (int i=Pelvis; i<RightHip; ++i)
        pose[i] = articulate(pose[rig[i].parent],bindOffset[i]+local[i].shift,local[i].turn);
    for (int i=0; i<2; ++i) poseLeg(pose,i,forward);
    if (m.activity==Motion::Activity::Desk) reachLedger(pose,m.handHold,m.page);
}

void renderMesh(MeshBuilder& dst,const M4 (&pose)[JointCount]){
    M4 fromBind[JointCount];
    for (int i=Pelvis; i<JointCount; ++i) fromBind[i] = translated(pose[i],-rig[i].origin);
    for (size_t i=0; i<NP(bindMesh); ++i){
        const Vertex& v = bindMesh[i];
        const M4& a = fromBind[v.joints[0]];
        auto& s = skinnedMesh[i];
        s = {a.point(v.p),a.dir(v.n)};
        if (v.blend[0] > 0.f){
            const V3 baseP = s.p, baseN = s.n;
            for (int j=0; j<3 && v.blend[j] > 0.f; ++j){
                const M4& b = fromBind[v.joints[j+1]];
                s.p += (b.point(v.p)-baseP)*v.blend[j];
                s.n += (b.dir(v.n)-baseN)*v.blend[j];
            }
            s.n = norm(s.n);
        }
    }
    for (const ModelBatch& group : modelBatches) for (size_t j=group.start; j<group.start+group.count; ++j){
        const auto i = modelIndices[j];
        dst.vert(skinnedMesh[i].p,skinnedMesh[i].n,bindMesh[i].u,bindMesh[i].v,(float)group.mat);
    }
}
}

void curator_reserve(){
    for (size_t i=0; i<NP(modelVertices); ++i){
        const PackedVertex& v = modelVertices[i];
        constexpr float mm = .001f, n = 1.f/32767.f, uv = 1.f/65535.f;
        Vertex& out = bindMesh[i];
        out = {{v.x*mm,v.y*mm,v.z*mm},{v.nx*n,v.ny*n,v.nz*n},v.u*uv,v.v*uv,{},{}};
        std::copy_n(v.joints,4,out.joints);
        for (int j=0; j<3; ++j) out.blend[j] = v.blend[j]/255.f;
    }
    for (int i=Pelvis; i<JointCount; ++i) bindOffset[i] = rig[i].origin-rig[rig[i].parent].origin;
    for (int i=0; i<2; ++i){
        const Leg leg = legs[i];
        const V3 a = rig[leg.hip].origin, b = rig[leg.knee].origin, c = rig[leg.foot].origin;
        legBind[i] = {inverseBind(a,b),inverseBind(b,c),len(a-b),len(b-c)};
    }
    const V3 fire = FIRE-g_house.curatorFire;
    camp = station(g_house.curatorFire,std::atan2(fire.x,fire.z));
    const V3 ledger = curatorLedgerGrip(.5f)-g_house.curatorDesk;
    desk = station(g_house.curatorDesk,std::atan2(ledger.x,ledger.z));
    route.build(desk.origin,camp.origin);
    travel = {};
    travel.pos = camp.origin; travel.heading = camp.heading; travel.distance = route.length();
    motion = {};
}

void prepareCuratorScene(const MeshBuilder& mesh){
    sight.prepare(mesh);
    auto& actors = theWorld().actors;
    if (actorIndex >= actors.size()){
        actorIndex = actors.size();
        actors.push_back({travel.pos,radius});
    } else actors[actorIndex] = {travel.pos,radius};
}

void stepCurator(float dt,const DynState& st){
    if (dt <= 0.f) return;
    Travel& m = travel;
    if (st.zone > 0) m.returningToCamp = false;
    else if (st.player.z > 6.93f) m.returningToCamp = true;
    updateActivity(dt,st);

    constexpr float Ramp = 3.1f;
    const auto next = [&](int direction,float speed){ return clampf(m.distance+direction*speed*dt,0.f,route.length()); };
    World& world = theWorld();
    const auto accessible = [&](V3 p){ return !staticBlocked(world,p) && !visitorBlocks(p,st); };
    int direction = m.portalDirection ? m.portalDirection : (m.returningToCamp ? 1 : -1);
    const int forward = direction;
    const bool inDoor = inPortal(m.pos.z);
    if (inDoor && m.portalDirection && (m.retreating || !accessible(route.at(next(direction,WalkSpeed))))){
        // Give the passage back to the visitor. Back out on the side we came from,
        // without turning across the opening or treating it as a destination.
        m.retreating = true;
        direction = -m.portalDirection;
    }
    const float left = direction > 0 ? route.length()-m.distance : m.distance;
    const float targetHeading = m.retreating ? route.heading(m.distance,forward) : routeHeading(m.distance,direction);
    const float angle = turn(m.heading,targetHeading);
    const float turned=clampf(angle,-3.05f*dt,3.05f*dt);
    m.heading += turned;
    if (yieldOnPorch(dt,direction,st)){
        updateStride(dt,0.f,turned,targetHeading);
        return;
    }
    const float aimSpeed = WalkSpeed*(1.f-smoothf(.30f,1.19f,std::fabs(angle)))*
                           (.27f+.73f*smoothf(.0f,.53f,left));
    m.speed += clampf(aimSpeed-m.speed,-Ramp*dt,Ramp*dt);
    const float proposed = next(direction,m.speed);
    float ds = 0.f;
    if (proposed != m.distance){
        V3 p = route.at(proposed);
        const bool entering = !inDoor && inPortal(p.z);
        if (!(entering && visitorAtPortal(st)) && accessible(p)){
            if (entering) m.portalDirection = direction;
            ds = std::fabs(proposed-m.distance);
            m.distance = proposed;
            p.y = bodyFloor(p);
            m.pos = p;
            if (direction != m.direction)
                m.cadence = std::fmod(StepCycle*(1.f+StancePhase-2.f*PhaseLead)-m.cadence,StepCycle);
            m.cadence = std::fmod(m.cadence+ds,StepCycle);
            m.direction = direction;
            world.actors[actorIndex].feet = m.pos;
        }
    }
    if (ds == 0.f) m.speed = 0.f;
    if (!inPortal(m.pos.z)){ m.portalDirection = 0; m.retreating = false; }
    updateStride(dt,ds,turned,targetHeading);
}

void draw_curator(MeshBuilder& dst,float t,const DynState& st){
    drawCuratorLedgerPage(dst,motion.page);
    M4 pose[JointCount];
    poseCurator(pose,st,t);
    renderMesh(dst,pose);
}
