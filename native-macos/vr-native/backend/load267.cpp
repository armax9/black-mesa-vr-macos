#include "../../bms_osx/public/sourcevr/bmvr_load267.h"
#include "vr_prop_weight.h"
#include "vr_prop_touch.h"
namespace Grip290 {
#ifndef BMVR_TEST327
std::shared_ptr<const PropTouch::Solid> solid327(int,int,int,int,int,bool&);
#else
std::shared_ptr<const PropTouch::Solid> solid327(int,int,int,int,int,bool& wait){wait=false;return {};}
#endif
}
#include <new>
#include <cstring>

namespace {
using namespace bmvr267;
using namespace FingerFit;
V3 point(const float *v){return {v[0],v[1],v[2]};}
M34 matrix(const float (&a)[3][4]){M34 m;std::memcpy(m.m,a,sizeof(a));return m;}
M34 shifted(M34 m,V3 d){m.Move(m.Dir(d));return m;}
struct Weight {
    PropWeight::Swing swing;
    PropWeight::Pair pair;
    float wrung334=0.f;
    int mode=-1;
    M34 last;
    PropTouch::Body body{};
    std::shared_ptr<const PropTouch::Solid> mesh;
    V3 centre,size;
    int previous=0,partner=0,met=0,token=0;
    bool clear=false,box=false,dual=false;
};
void measure(const char* name,float mass,Model *m){
    auto size=point(m->size);
    auto w=PropWeight::Of(name,mass,size);
    m->kg=w.kg;m->hands=w.hands;
    m->room=PropWeight::RoomForTwo(name,size);
    m->permitted=PropWeight::CanCarry(name,mass,35.f);
}
// vr_heavy_props.cpp, UpdatePropWeight. Source supplies post-collision world poses.
int step(void *state,const Model *m,const Motion *f,float *out){
    if(!state || unsigned(f->hand)>1 || !(f->dt>0.f && f->dt<=.1f))return 0;
    auto& w=*static_cast<Weight*>(state);
    const int mode=f->paired?2:f->hand;
    const auto at=matrix(f->prop),hold=matrix(f->hold);
    const M34 hands[]={matrix(f->hands[0]),matrix(f->hands[1])};
    const bool changed=w.mode!=mode;
    if(changed && f->paired)w.pair.Begin(at,hands);
    if(changed)w.wrung334=0;
    if(f->paired && w.pair.Apart(hands)>11.f){w.mode=-1;return -1;}
    const V3 middle=f->paired?w.pair.Middle():V3{};
    const M34 want=f->paired?shifted(w.pair.Prop(hands),middle):hands[mode];
    // Discontinuous tracking (teleport/map transition) is not a throw.
    w.dual=f->dual327 && !f->paired;
    if(changed || Len(want.Origin()-w.last.Origin())>48.f || !w.dual){
        w.previous=w.partner=w.met=0;w.clear=false;
    }
    if(changed || Len(want.Origin()-w.last.Origin())>48.f){
        w.swing.Reset(f->paired?shifted(at,middle):want);
        w.mode=mode;
    }
    w.last=want;
    PropWeight::Load l;
    l.kg=m->kg*std::clamp(f->weight,0.f,2.f);
    l.size=point(m->size);
    l.centre=f->paired?point(m->centre)-middle:hold.Point(point(m->centre));
    if(f->paired)l.apart=std::max(w.pair.Width(),8.f);
    if(!w.dual && !f->paired && f->contact328 && !changed){
        auto &t=l.touch;
        t.on=true;t.where=point(f->at328);t.into=point(f->into328);
        t.at=PropWeight::Inverse(want).Point(t.where);
        t.depth=f->depth328;
        if(f->fresh328 && f->speed328>12.f)
            t.hit=t.into*(1.2f*f->speed328*m->kg*8.f/(m->kg+8.f));
    }
    if(w.dual){
        l.kg=std::max(l.kg,.15f);
        w.body.from=w.swing.Now();
        w.body.hold=hold;
        w.body.kg=l.kg;w.body.inertia=PropWeight::Inertia(l);
        w.centre=point(m->centre);w.size=l.size;
    }
    const auto result=w.swing.Step(want,l,f->dt);
    if(w.dual)w.body.to=result;
    const auto prop=f->paired?shifted(result,middle*-1.f):Mul(result,hold);
    // A wall that holds back a two-handed turn must ultimately free
    // the hands. Compare against the actual physics pose, not raw aim.
    if(f->paired){
        if(Len(PropWeight::TurnBetween(prop,at))>110.f*.01745329252f)w.wrung334+=f->dt;
        else w.wrung334=0;
        if(w.wrung334>.25f){w.mode=-1;return -1;}
    }
    for(const auto& row:prop.m)for(float x:row)if(!std::isfinite(x))return 0;
    std::memcpy(out,prop.m,sizeof(prop.m));return 1;
}
// VR::HeldPropsMeet (vr_held_touch.cpp). Two native player_pickup controllers
// advance independently. Resolve once in hand order before VPhysics steps.
int meet(Body327 *left,Body327 *right,float dt){
    if(!left || !right || !left->state || !right->state || left->state==right->state ||
       !(dt>0 && dt<=.1f) || left->command<1 || left->command!=right->command)return 0;
    Body327 *parts[2]={left,right};
    auto &l=*static_cast<Weight*>(left->state),&r=*static_cast<Weight*>(right->state);
    if(!l.dual || !r.dual || l.mode!=0 || r.mode!=1 || !left->token || !right->token)return 0;
    const int now=left->command;
    if(l.previous==now && r.previous==now)return 0;
    if(l.previous!=now-1 || r.previous!=now-1 || l.partner!=right->token || r.partner!=left->token){
        l.clear=false;l.met=0;
    }
    l.previous=r.previous=now;
    l.partner=right->token;r.partner=left->token;
    for(int h=0;h<2;++h){
        auto &p=*parts[h];auto &w=h?r:l;
        if(w.token!=p.token){w.mesh.reset();w.token=p.token;l.clear=false;}
        if(!w.mesh || w.box){
            bool waiting;
            auto mesh=Grip290::solid327(h,p.token,p.entity,p.serial,p.model,waiting);
            if(mesh){w.mesh=mesh;w.box=false;l.clear=false;}
            else if(!w.mesh && !waiting){
                if(!(w.size.x>0 && w.size.y>0 && w.size.z>0))return 0;
                w.mesh=PropTouch::MakeBox(w.centre,w.size);w.box=true;l.clear=false;
            }
        }
        if(!w.mesh)return 0;
        w.body.solid=w.mesh.get();
    }
    if(!l.clear){
        l.clear=!PropTouch::Inside(l.body,r.body);
        return 0;
    }
    const V3 speed=((l.body.to.Origin()-l.body.from.Origin())-(r.body.to.Origin()-r.body.from.Origin()))*(1.f/dt);
    auto contact=PropTouch::Meet(l.body,r.body);
    if(!contact.on)return 0;
    l.clear=!contact.in && Len(l.body.to.Origin()-l.last.Origin())<8.5f && Len(r.body.to.Origin()-r.last.Origin())<8.5f;
    const bool fresh=!l.met || (now-l.met)*dt>.2f;
    l.met=now;
    const float hit=std::clamp(-Dot(speed,contact.into),0.f,600.f);
    const float amp=fresh?std::clamp(.12f+hit/250.f,.12f,.7f)/.7f:0.f;
    for(int h=0;h<2;++h){
        auto &w=h?r:l;
        const auto prop=Mul(w.body.to,w.body.hold);
        for(const auto& row:prop.m)for(float x:row)if(!std::isfinite(x))return 0;
        std::memcpy(parts[h]->prop,prop.m,sizeof prop.m);
        parts[h]->pulse=amp;
    }
    l.swing.Pushed(l.body.to,dt);r.swing.Pushed(r.body.to,dt);
    return 1+(l.box?0:1)+(r.box?0:2);
}
// .12 vr_heavy_props.cpp. Accumulate impulse pairs in Source's motion
// callback. All outputs are in world axes except yaw (local degrees/s).
void drag332(Grip332 *state,const Drag *d,const float *angular,Forces332 *out){
    auto &g=*state;
    *out={};
    if(!(d->kg>0 && d->dt>0 && d->dt<=.1f))return;
    const auto put=[](float *dest,V3 v){dest[0]=v.x;dest[1]=v.y;dest[2]=v.z;};
    constexpr float kLiftShare = 0.6f;       // of its weight, one hand's pull
    constexpr float kPullFrom = 2.f, kPullTo = 0.7f;   // units: one hand on it, this far from its grip it pulls, until this near
    constexpr float kRisePlay = 4.f;         // units: one hand on it, this far up or down along the way does not lift or press it
    constexpr float kDragHeight = 6.f;       // units above its lowest point: one hand's pull along the floor
    constexpr float kStands = 0.97f;         // cosine: tipped less than this it still stands
    constexpr float kToppled = 0.6f;         // cosine: tipped this far it falls by itself, and slides from then on
    constexpr float kWristPlay = 0.2f;       // radians: one hand on it, turned less does not turn it

    constexpr float rad=0.017453292519943295f;
    const M34 prop=matrix(d->prop),first=matrix(g.start),original=matrix(g.orig);
    const V3 centre=point(d->centre),size=point(d->size);
    const float dt=d->dt,kg=d->kg,feltKg=d->felt;
    V3 hand=point(d->hand),grip=point(d->at);
    const float wrist=PropWeight::TurnBetween(first,matrix(g.hand)).z;
    const float to=PropWeight::TurnBetween(prop,original).z+wrist-std::clamp(wrist,-kWristPlay,kWristPlay);
    const float turnTo=std::clamp(to/.25f,-1.5f,1.5f);
    V3 up=point(g.up),anchor=point(g.foot),footAt=point(g.footAt);
    bool foot=false;
    {
            const float rise = hand.z - grip.z;
            hand.z = grip.z + std::copysign((std::max)(std::fabs(rise) - kRisePlay, 0.f), rise);
            const V3 half = size * 0.5f;
            const float lowest = centre.z - std::fabs(prop.m[2][0]) * half.x - std::fabs(prop.m[2][1]) * half.y - std::fabs(prop.m[2][2]) * half.z;
            // Gripped high for its width it topples (user 2026-12-28), as a real one does.
            
            const V3 pullWay = hand - grip;
            const float high = grip.z - lowest, tip = PropWeight::TipHeight(prop, size, pullWay);
            if (!g.pulling)
                up = PropWeight::Inverse(prop).Dir({ 0.f, 0.f, 1.f });
            const float upright = prop.Dir(up).z;
            const float level = std::hypot(pullWay.x, pullWay.y);
            if (upright > kStands)   // once it goes over it does so to the end
            {
                const bool was = g.topples && g.pulling;
                g.topples = high > tip && level > 1.f;
                if (g.topples && !was)
                {
                    const float out = tip * PropWeight::kFriction / level;   // half its width that way
                    footAt = V3{ centre.x + pullWay.x * out, centre.y + pullWay.y * out, lowest };
                    anchor = PropWeight::Inverse(prop).Point(footAt);
                }
            }
            else if (upright < kToppled)
                g.topples = false;
            foot = g.topples;
            put(g.up,up);put(g.footAt,footAt);put(g.foot,anchor);
            const float down = foot ? 0.f : (std::max)(high - kDragHeight, 0.f);
            hand.z -= down;
            grip.z -= down;
        }
        // It stands by its weight until the hand really pulls: a push smaller than the floor's friction made it creep in the
        // engine, the wrong way at that, so a barrel one hand held still swung round it (measured 2026-12-27).
        auto& pulling = g.pulling;
        const float way = Len(hand - grip);
        // Tipped, it stays in the hand's pull: let go of each time it had come along, it rocked back and walked forward instead.
        pulling = (foot && pulling) || way > (pulling ? kPullTo : kPullFrom) || std::fabs(turnTo) > (pulling ? 0.4f : 1.4f);
        if (!pulling)return;

    const V3 spin=prop.Dir(point(angular)*rad);
    auto speed=[&](V3 p){return point(d->velocity)+Cross(spin,p-centre);};
    out->active=1;
    put(out->at,grip);
    put(out->push,PropWeight::Pull(prop,hand,grip,speed(grip),centre,size,kg,feltKg,kLiftShare,dt));
    if(foot){
        const V3 edge=prop.Point(anchor);
        V3 hold=PropWeight::Pull(prop,footAt,edge,speed(edge),centre,size,kg,feltKg,0.f,dt);
        hold.z=0;
        out->tip=1;put(out->edge,edge);put(out->hold,hold);
    }
    V3 apart;
    const V3 turn=PropWeight::Steady(prop,spin,size,kg,dt,apart);
    if(Len(turn)>.01f){
        out->steady=1;put(out->apart,grip+apart);put(out->turn,turn);
    }
    const V3 more=PropWeight::Inverse(prop).Dir({0.f,0.f,(turnTo-spin.z)*(1.f-std::exp(-dt/.02f))});
    put(out->yaw,more*(1.f/rad));
}
void pull(const Drag *d,float *out){
    const V3 v=PropWeight::Pull(matrix(d->prop),point(d->hand),point(d->at),point(d->velocity),
        point(d->centre),point(d->size),d->kg,d->felt,.6f,d->dt);
    out[0]=v.x;out[1]=v.y;out[2]=v.z;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr267::Api *BMVRLoad332(){
    static const bmvr267::Api api{measure,[]()->void*{return new(std::nothrow) Weight;},
        [](void* p){delete static_cast<Weight*>(p);},step,pull,meet,drag332};
    return &api;
}
