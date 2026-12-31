#include "../../bms_osx/public/sourcevr/bmvr_button29.h"
namespace {
bmvr29::Request input29[128]{};
bmvr29::Reply output29[8]{};
void clear29(){
    for(auto &r:input29)r.command=0;
    for(auto &r:output29)r.command=0;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr29::Bridge *BMVRButtonsV351(){
    static const bmvr29::Bridge api{
        [](const bmvr29::Request *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)input29[v->command%128]=*v;
            else clear29();
        },
        [](int n,bmvr29::Request *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || input29[n%128].command!=n)return 0;
            *out=input29[n%128];return 1;
        },
        [](const bmvr29::Reply *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)output29[v->command%8]=*v;
            else for(auto &r:output29)r.command=0;
        },
        [](int n,bmvr29::Reply *out)->int{
            if(!out || n<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            for(int j=0;j<=5 && n>j;++j){
                const auto &r=output29[(n-j)%8];
                if(r.command==n-j){*out=r;return 1;}
            }
            return 0;
        }
    };
    return &api;
}

extern "C" __attribute__((visibility("default"))) float BMVRTilt284(int index){
    std::lock_guard<std::mutex> lock(shotLock);
    const bmvr29::Reply *last=nullptr;
    for(const auto &r:output29)if(r.command>0 && (!last || r.command>last->command))last=&r;
    return index>0 && last && last->rail.index==index?last->rail.pose*44.f-22.f:-22.f;
}
