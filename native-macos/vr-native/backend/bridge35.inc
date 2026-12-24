#include "../../bms_osx/public/sourcevr/bmvr_throw130.h"
namespace {
bmvr130::Throw pulses130[128]{};
void clear130(){for(auto &pulse:pulses130)pulse.command=0;}
bmvr35::Request input35[128]{};
bmvr35::Pair output35[8]{};
void clear35(){
    clear130();
    for(auto &r:input35)r.command=0;
    for(auto &r:output35)r.command=0;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr35::Bridge *BMVRHoldV263(){
    static const bmvr35::Bridge api{
        [](const bmvr35::Request *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)input35[v->command%128]=*v;
            else clear35();
        },
        [](int n,bmvr35::Request *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || input35[n%128].command!=n)return 0;
            *out=input35[n%128];return 1;
        },
        [](const bmvr35::Reply *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0 && unsigned(v->hand)<2){
                auto &frame=output35[v->command%8];
                if(frame.command!=v->command){frame={};frame.command=v->command;}
                frame.hands[v->hand]=*v;
            }
            else if(v && unsigned(v->hand)<2){
                for(auto &frame:output35)frame.hands[v->hand]={};
            }else {clear130();for(auto &r:output35)r.command=0;}
        },
        [](int n,bmvr35::Pair *out)->int{
            if(!out || n<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            for(int j=0;j<=5 && n>j;++j){
                const auto &r=output35[(n-j)%8];
                if(r.command==n-j){*out=r;return 1;}
            }
            return 0;
        }
    };
    return &api;
}

extern "C" __attribute__((visibility("default"))) const bmvr130::Bridge *BMVRThrowV130(){
    static const bmvr130::Bridge api{
        [](const bmvr130::Throw *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(!v)clear130();
            else if(v->command>0)pulses130[v->command%128]=*v;
        },
        [](int n,bmvr130::Throw *out)->int{
            if(n<=0 || !out)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            auto &pulse=pulses130[n%128];
            if(pulse.command!=n)return 0;
            *out=pulse;pulse.command=0;
            return 1;
        }
    };
    return &api;
}
