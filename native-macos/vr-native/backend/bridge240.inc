#include "../../bms_osx/public/sourcevr/bmvr_projectile240.h"
static bmvr240::Tube tubes240[128]{};
extern "C" __attribute__((visibility("default"))) const bmvr240::Api *BMVRProjectileV240(){
    static const bmvr240::Api api{
        [](const BmvrShot *s,const bmvr240::Tube *tube){
            if(!s || s->command<=0)return;
            std::lock_guard<std::mutex> lock(shotLock);
            int i=s->command%128;
            shots[i]=*s;
            tubes240[i]=tube && bmvr240::valid(*tube,*s)?*tube:bmvr240::Tube{};
        },
        [](bmvr240::Tube *out)->int{
            if(!out || out->command<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            const auto &slot=tubes240[out->command%128];
            if(out->command!=slot.command || out->weapon!=slot.weapon)return 0;
            *out=slot;return 1;
        }
    };
    return &api;
}
