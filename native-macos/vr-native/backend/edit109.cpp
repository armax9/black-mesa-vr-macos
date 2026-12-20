#include "../../bms_osx/public/sourcevr/bmvr_edit109.h"
#include "vr_pose_edit.h"
#include "openxr_bridge_protocol.h"
#include <cstring>
#include <mutex>
#include <cmath>
#include <cstdlib>
#include <cstdio>
static std::mutex poseAccess;
static char system120[64]{};
void controllerName120(const char *name){
    std::lock_guard<std::mutex> read(poseAccess);
    std::snprintf(system120,sizeof system120,"%.63s",name?name:"");
}
void controllerSystem174(char (&out)[64]){
    std::lock_guard<std::mutex> read(poseAccess);
    std::memcpy(out,system120,sizeof system120);
}
using namespace bmvr109;
static_assert(int(PoseEdit::kSlotCount)==Count && int(PoseEdit::kPinPulled)==PinPulled);
extern "C" int BMVRResolve109(const char *path,int sum,Edit *out){
    if(!out || !path || !*path)return 0;
    *out={};out->scale=1;
    std::lock_guard<std::mutex> read(poseAccess);
    PoseEdit::NoteViewmodel(path,sum);
    const float zero[3]={},f[3]={1,0,0},r[3]={0,-1,0},u[3]={0,0,1};
    for(int i=0;i<Count;i++){
        Slot &slot=out->slot[i];
        slot.active=PoseEdit::HandDelta(i,zero,f,r,u,1.f,slot.local);
        PoseEdit::Offsets o{};
        if(PoseEdit::Current(i,o)){
            slot.joints=1;
            memcpy(slot.rot,o.rot,sizeof(slot.rot));
        }
    }
    out->scale=PoseEdit::ItemScale();
    PoseEdit::MagPlace place{};
    if(PoseEdit::CurrentMagPlace(place)){
        out->magazine=1;
        memcpy(out->move,place.move,sizeof(place.move));
        memcpy(out->turn,place.turn,sizeof(place.turn));
    }
    return 1;
}
extern "C" void BMVRApply109(const Slot *slot,float **mats){
    if(!slot || !slot->joints || !mats)return;
    PoseEdit::Offsets o{};
    o.any=true;
    memcpy(o.rot,slot->rot,sizeof(o.rot));
    PoseEdit::ApplyChain(o,mats);
}

// Opt-in desktop pose editor feedback. Use the same model for resolution
// and capture even when the detonator is drawn between the two hands.
extern "C" int BMVRFrame111(const char *name,int checksum,int slot,int family,float roll,const float *w,const float *ctl){
    const char* dir=std::getenv("BMVR_FRAME_EXPORT_DIR");
    if(!dir || !*dir || !name || !*name || !w || !ctl || unsigned(slot)>=Count || !std::isfinite(roll))return 0;
    float axes[3][3],wo[3],co[3],f[3],r[3],u[3];
    for(int k=0;k<12;k++)if(!std::isfinite(w[k]) || !std::isfinite(ctl[k]))return 0;
    for(int k=0;k<3;k++){
        wo[k]=w[k*4+3];co[k]=ctl[k*4+3];
        for(int j=0;j<3;j++)axes[j][k]=w[k*4+j];
        f[k]=ctl[k*4];r[k]=-ctl[k*4+1];u[k]=ctl[k*4+2];
    }
    const float unit=std::sqrt(w[0]*w[0]+w[4]*w[4]+w[8]*w[8]);
    if(!(unit>.0001f && unit<100))return 0;
    std::lock_guard<std::mutex> read(poseAccess);
    PoseEdit::NoteViewmodel(name,checksum);
    PoseEdit::NoteControllers(family,system120,L4D2VR_ControllerFamilyPrefersAimPose(family),
        family==L4D2VR_OPENXR_CONTROLLER_FAMILY_KNUCKLES?roll:0.f);
    PoseEdit::NoteHandFrame(slot,slot==Grip,axes,wo,unit,co,f,r,u,39.37007874f);
    return 1;
}
