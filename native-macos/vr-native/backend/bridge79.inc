#include "../../bms_osx/public/sourcevr/bmvr_push79.h"
namespace {
bmvr79::Packet input79[128]{};
bmvr79::Reply output79[8]{};
bmvr79::MassList masses212{};
void clear79(){
    masses212.command=masses212.count=0;
    for(auto &r:input79)r.command=0;
    for(auto &r:output79)r.command=0;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr79::Bridge *BMVRPushV79(){
    static const bmvr79::Bridge api{
        [](const bmvr79::Packet *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0 && unsigned(v->count)<=12)input79[v->command%128]=*v;
            else clear79();
        },
        [](int n,bmvr79::Packet *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || input79[n%128].command!=n)return 0;
            *out=input79[n%128];return 1;
        },
        [](const bmvr79::Reply *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)output79[v->command%8]=*v;
            else for(auto &r:output79)r.command=0;
        },
        [](int n,bmvr79::Reply *out)->int{
            if(!out || n<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            for(int j=0;j<=5 && n>j;++j){
                const auto &r=output79[(n-j)%8];
                if(r.command==n-j && (r.pulse[0]>0 || r.pulse[1]>0)){*out=r;return 1;}
            }
            return 0;
        }
    };
    return &api;
}

extern "C" __attribute__((visibility("default"))) const bmvr79::MassBridge *BMVRPropMass212(){
    static const bmvr79::MassBridge api{
        [](const bmvr79::MassList *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(!v || v->command<=0 || unsigned(v->count)>bmvr79::MassList::limit){
                masses212.command=masses212.count=0;return;
            }
            masses212=*v;
        },
        [](int command,bmvr79::MassList *out)->int{
            if(!out)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            if(masses212.command<=0 || command<masses212.command || command-masses212.command>5)return 0;
            *out=masses212;return 1;
        }
    };
    return &api;
}
