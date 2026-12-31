#include "../../bms_osx/public/sourcevr/bmvr_pick47.h"
namespace {
bmvr47::Request input47[128]{};
bmvr47::Reply output47[8]{};
void clear47(){
    for(auto &r:input47)r.command=0;
    for(auto &r:output47)r.command=0;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr47::Bridge *BMVRPickV338(){
    static const bmvr47::Bridge api{
        [](const bmvr47::Request *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)input47[v->command%128]=*v;
            else clear47();
        },
        [](int n,bmvr47::Request *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || input47[n%128].command!=n)return 0;
            *out=input47[n%128];return 1;
        },
        [](const bmvr47::Reply *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)output47[v->command%8]=*v;
            else for(auto &r:output47)r.command=0;
        },
        [](int n,bmvr47::Reply *out)->int{
            if(!out || n<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            for(int j=0;j<=5 && n>j;++j){
                const auto &r=output47[(n-j)%8];
                if(r.command==n-j){*out=r;return 1;}
            }
            return 0;
        }
    };
    return &api;
}
