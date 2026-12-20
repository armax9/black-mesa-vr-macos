#pragma once
#include <cmath>
#include <cstdint>
// Port of vr.cpp FoveationUpdateGaze. One decision for both eyes. No gaze
// coordinates go into the controller stream, recordings or performance log.
namespace bmvr118 {
struct Filter {
    float x=0,y=0;
    bool active=false,ever=false;
    int64_t last=0;
    void sample(int64_t now,float step,bool good,float qx=0,float qy=0,float qz=0,float qw=0){
        float n=qx*qx+qy*qy+qz*qz+qw*qw;
        float fwd=1-2*(qx*qx+qy*qy);
        if(good && n>.999f && n<1.001f && fwd>.3f){
            float tx=-2*(qx*qz+qw*qy)/fwd,ty=-2*(qy*qz-qw*qx)/fwd;
            float dx=x-tx,dy=y-ty;
            if(!active || dx*dx+dy*dy>step*step){x=tx;y=ty;}
            last=now;ever=active=true;
        }else if(active && (now<last || now-last>300))active=false;
    }
};
}
