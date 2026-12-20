#pragma once
#include "native_controls.h"
#include <atomic>
#include <mutex>
namespace bmvr146 {
// Adapted from VR::UpdateControllerPoses ClearIfNotPublished. Keep the
// last completed pair available while OpenXR waits or locates new poses.
// The producer never holds the mutex across waits, filtering or callbacks.
class Poses {
    std::mutex guard;
    BmvrTracking last{};
    std::atomic<bool> continuous{true};
public:
    void mode(bool value){continuous.store(value,std::memory_order_relaxed);}
    void clear(){
        std::lock_guard<std::mutex> l(guard);
        last={};
    }
    bool read(BmvrTracking *out){
        if(!out)return false;
        std::lock_guard<std::mutex> l(guard);
        *out=last;return last.time!=0;
    }
    struct Update {
        Poses &owner;
        bool published=false;
        explicit Update(Poses &p):owner(p){
            if(!owner.continuous.load(std::memory_order_relaxed))owner.clear();
        }
        Update(const Update&)=delete;
        Update &operator=(const Update&)=delete;
        ~Update(){if(!published)owner.clear();}
        void publish(const BmvrTracking &next){
            std::lock_guard<std::mutex> l(owner.guard);
            owner.last=next;
            published=true;
        }
    };
};
}
