#include "../../bms_osx/public/sourcevr/bmvr_carry34.h"
namespace {
bmvr34::Request input34[128]{};
bmvr34::Reply output34[8]{};
void clear34(){
    for(auto &r:input34)r.command=0;
    for(auto &r:output34)r.command=0;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr34::Bridge *BMVRCarryV250(){
    static const bmvr34::Bridge api{
        [](const bmvr34::Request *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)input34[v->command%128]=*v;
            else clear34();
        },
        [](int n,bmvr34::Request *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || input34[n%128].command!=n)return 0;
            *out=input34[n%128];return 1;
        },
        [](const bmvr34::Reply *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)output34[v->command%8]=*v;
            else for(auto &r:output34)r.command=0;
        },
        [](int n,bmvr34::Reply *out)->int{
            if(!out || n<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            for(int j=0;j<=5 && n>j;++j){
                const auto &r=output34[(n-j)%8];
                if(r.command==n-j){*out=r;return 1;}
            }
            return 0;
        }
    };
    return &api;
}
