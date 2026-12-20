#include "../../bms_osx/public/sourcevr/bmvr_use173.h"
namespace {
bmvr173::Request free173[128]{};
void clear173(){for(auto &slot:free173)slot.command=0;}
}
extern "C" __attribute__((visibility("default"))) const bmvr173::Bridge *BMVRUseV173(){
    static const bmvr173::Bridge api{
        [](const bmvr173::Request *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)free173[v->command%128]=*v;
            else clear173();
        },
        [](int n,bmvr173::Request *out)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!out || n<=0 || free173[n%128].command!=n)return 0;
            *out=free173[n%128];return 1;
        }
    };
    return &api;
}
