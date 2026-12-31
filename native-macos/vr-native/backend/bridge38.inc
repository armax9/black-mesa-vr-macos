#include "../../bms_osx/public/sourcevr/bmvr_feed38.h"
namespace {
bmvr38::Request input38[128]{};
bmvr38::Flight363 last363{};
void clear38(){
    last363={};
    for(auto &r:input38)r.command=0;
}
}
extern "C" __attribute__((visibility("default"))) const bmvr38::Bridge *BMVRFeedV363(){
    static const bmvr38::Bridge api{
        [](const bmvr38::Request *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)input38[v->command%128]=*v;
            else clear38();
        },
        [](int n,bmvr38::Request *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || input38[n%128].command!=n)return 0;
            *out=input38[n%128];return 1;
        },
        [](const bmvr38::Flight363 &n){
            std::lock_guard<std::mutex> lock(shotLock);
            last363=n;
        },
        []()->bmvr38::Flight363{
            std::lock_guard<std::mutex> lock(shotLock);
            return last363;
        },
    };
    return &api;
}
