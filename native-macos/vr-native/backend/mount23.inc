#include "../../bms_osx/public/sourcevr/bmvr_mount23.h"
static bmvr23::History mountHistory;
extern "C" __attribute__((visibility("default"))) const bmvr23::Hub *BMVRMountV288(){
    static const bmvr23::Hub hub={
        [](const bmvr23::Sample *s){std::lock_guard<std::mutex> l(shotLock);mountHistory.put(s);},
        [](int n,bmvr23::Sample *s){std::lock_guard<std::mutex> l(shotLock);return mountHistory.get(n,s);},
        [](int n,int prop){std::lock_guard<std::mutex> l(shotLock);mountHistory.stamp=n;mountHistory.prop=prop;},
        [](int n){std::lock_guard<std::mutex> l(shotLock);return mountHistory.mount(n);}
    };
    return &hub;
}
