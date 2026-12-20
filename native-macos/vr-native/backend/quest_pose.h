#pragma once
#include "quest_touch_plus/quest_touch_plus_aim.h"
#include "openxr_bridge_protocol.h"
#include <cmath>
#include <cstring>

// Never infer a grip from an aim-only sample, or overwrite distinct native aim.
// This opt-in path is specific to the measured MoltenVR Touch Plus transport.
namespace bmvr_touch {
using Pose = L4D2VROpenXrControllerPoseDesc;
inline bool usable(const Pose& p, int64_t time) {
    if (!p.valid || !p.active || !time || p.displayTime!=time) return false;
    float n=0;
    for(float x:p.orientation) n+=x*x;
    for(float x:p.position) if (!std::isfinite(x)) return false;
    return n>.99f && n<1.01f;
}
inline bool shared(const Pose& g,const Pose& a,int64_t time) {
    if (!usable(g,time) || !usable(a,time)) return false;
    // Equivalent quaternions can have opposite signs. Compare components
    // rather than atan2/acos in the per-frame path.
    float plus=0,minus=0,dist=0;
    for(int k=0;k<4;k++){
        const float u=g.orientation[k],v=a.orientation[k];
        plus+=(u+v)*(u+v); minus+=(u-v)*(u-v);
    }
    for(int k=0;k<3;k++){
        const float d=g.position[k]-a.position[k]; dist+=d*d;
    }
    return (plus<1e-8f || minus<1e-8f) && dist<1e-8f;
}
inline Pose resolve(const Pose& g,const Pose& a,int64_t time,int h,bool moltenTouch,bool &converted){
    converted=false;
    if(!moltenTouch || !usable(g,time)) return a;
    if(usable(a,time) && !shared(g,a,time)) return a;
    XrPosef grip{};
    memcpy(&grip.orientation,g.orientation,sizeof(g.orientation));
    memcpy(&grip.position,g.position,sizeof(g.position));
    auto &q=grip.orientation;
    float n=1.f/std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    q.x*=n; q.y*=n; q.z*=n; q.w*=n;
    // Undo the local -15 deg transport rotation, then apply the measured
    // per-hand Quest transform. No global pitch or change to the head.
    q=quest_touch_plus::multiply(q,{.1305261922f,0,0,.9914448614f});
    auto target=quest_touch_plus::aim_from_grip(grip,h?quest_touch_plus::Hand::Right:quest_touch_plus::Hand::Left);
    auto result=g;
    memcpy(result.position,&target.position,sizeof(result.position));
    memcpy(result.orientation,&target.orientation,sizeof(result.orientation));
    converted=true;
    return result;
}
}
