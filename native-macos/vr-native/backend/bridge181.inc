#include "../../bms_osx/public/sourcevr/bmvr_empty181.h"
#include "../../bms_osx/public/sourcevr/bmvr_new346.h"
namespace {
bmvr346::Notice new346;
bool watch346=false;
}
extern "C" __attribute__((visibility("default"))) const bmvr346::Bridge *BMVRNewGun346(){
    static const bmvr346::Bridge api{
        [](bool enabled){std::lock_guard<std::mutex> l(shotLock);watch346=enabled;},
        [](){std::lock_guard<std::mutex> l(shotLock);return watch346;},
        [](bmvr346::Notice n){std::lock_guard<std::mutex> l(shotLock);if(watch346)new346=n;},
        [](){std::lock_guard<std::mutex> l(shotLock);auto n=new346;new346={};return n;}
    };
    return &api;
}
namespace {
bmvr181::Notice empty181;
void clear181(){empty181={};new346={};watch346=false;}
}
extern "C" __attribute__((visibility("default"))) const bmvr181::Bridge *BMVREmptyV181(){
    static const bmvr181::Bridge api{
        [](const bmvr181::Notice *v){
            std::lock_guard<std::mutex> lock(shotLock);
            if(v && v->command>0)empty181=*v;
            else clear181();
        },
        [](bmvr181::Notice *v)->int{
            std::lock_guard<std::mutex> lock(shotLock);
            if(!v || !empty181.command)return 0;
            *v=empty181;return 1;
        }
    };
    return &api;
}
