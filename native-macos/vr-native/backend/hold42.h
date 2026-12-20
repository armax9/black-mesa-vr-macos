#pragma once
#include "native_api.h"
#include "euro42.h"
namespace bmvr42 {
struct Config {
    float strength=-1,deg=0,mm=0;
};
struct Lock {
    BmvrPose held{};
    int64_t stamp=0;
    bool frozen=false;
    bool step(BmvrPose &input,int64_t t,Config cfg,bool freeze=false){
        if(freeze && t>0){
            const bool reuse=frozen && t>=stamp && t-stamp<=250000000;
            if(reuse)input=held;else held=input;
            stamp=t;frozen=true;
            return reuse;
        }
        if(frozen){stamp=0;frozen=false;}
        if(t<=0 || !(cfg.deg>0||cfg.mm>0)){stamp=0;return false;}
        bool move=!stamp || t<stamp || t-stamp>250000000;
        stamp=t;
        if(!move){
            float dp=0,dot=0;
            for(int j=0;j<3;j++){float x=input.p[j]-held.p[j];dp+=x*x;}
            for(int j=0;j<4;j++)dot+=held.q[j]*input.q[j];
            const float angle=2*acosf(fminf(1,fabsf(dot)))*57.29578f;
            move=angle>(cfg.deg>0?cfg.deg:.05f)||1000*sqrtf(dp)>(cfg.mm>0?cfg.mm:1.f);
        }
        if(move)held=input;else input=held;
        return !move;
    }
};
// Compose each original eye-to-head pose with the held pose. EndFrame must
// report the cameras actually rendered; changing only the game head would
// leave an inconsistent projection during timewarp.
inline BmvrPose compose(const BmvrPose &h,const BmvrPose &e){
    const float x=h.q[0],y=h.q[1],z=h.q[2],w=h.q[3];
    const auto &r=e.q;
    BmvrPose p{};
    p.q[0]=w*r[0]+x*r[3]+y*r[2]-z*r[1];
    p.q[1]=w*r[1]-x*r[2]+y*r[3]+z*r[0];
    p.q[2]=w*r[2]+x*r[1]-y*r[0]+z*r[3];
    p.q[3]=w*r[3]-x*r[0]-y*r[1]-z*r[2];
    float tx=2*(y*e.p[2]-z*e.p[1]),ty=2*(z*e.p[0]-x*e.p[2]),tz=2*(x*e.p[1]-y*e.p[0]);
    p.p[0]=h.p[0]+e.p[0]+w*tx+y*tz-z*ty;
    p.p[1]=h.p[1]+e.p[1]+w*ty+z*tx-x*tz;
    p.p[2]=h.p[2]+e.p[2]+w*tz+x*ty-y*tx;
    return p;
}
}
