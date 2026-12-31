#include "../../bms_osx/public/sourcevr/bmvr_hands17.h"
#include "vr_clip_hand_poses.h"
#include "pose114.inc"
#include "vr_pack_grips.h"
extern "C" __attribute__((visibility("default"))) int BMVRClip114(int id,int blue,BmvrClipPose *p){
    if(!p||unsigned(id)>=ClipHandPose::kCount||unsigned(blue)>2)return 0;
    const auto &pose=blue==2 && id==ClipHandPose::kXbowMag?PackGrips::kXbowMag:
        blue==2 && id==ClipHandPose::kRpgRocket?PackGrips::kRpgRocket:
        ClipHandPose::campaignPose(id,blue==1);
    *p={pose.objectBone,pose.object,pose.fingers};return 1;
}
namespace {
BmvrWheel27 wheelFeedback{};
// The server can publish several poses between client samples. Keep one
// undelivered pulse per hand/kind, without delaying the pose or extending
// the five-command freshness window. All access is under shotLock.
int rimPulseAt[6]{};
void clearRimPulses(){for(int &at:rimPulseAt)at=0;}
void publishRim(const BmvrWheel27 *v){
    if(!v || v->command<=0){wheelFeedback={};clearRimPulses();return;}
    for(int i=0;i<6;++i){
        const int h=i&1, bit=1<<h;
        int &at=rimPulseAt[i];
        if(!(v->mask&bit)){at=0;continue;}
        const int events=i<2?v->tick:v->limit;
        if(events&(1<<(i<2?i:i-2)))at=v->command;
        else if(!(wheelFeedback.mask&bit) || wheelFeedback.model[h]!=v->model[h] ||
                v->command-1!=wheelFeedback.command || v->command-at>5)at=0;
    }
    wheelFeedback=*v;
}
void takeRim(int command,BmvrWheel27 &out){
    out=wheelFeedback;
    for(int i=0;i<6;++i){
        if(!rimPulseAt[i] || command-rimPulseAt[i]>5)continue;
        if(i<2)out.tick|=1<<i;
        else out.limit|=1<<(i-2);
    }
    clearRimPulses();
}
void sendWheel(const BmvrWheelReply *v){
    std::lock_guard<std::mutex> lock(shotLock);
    wheelFeedback={};clearRimPulses();
    if(v)static_cast<BmvrWheelReply&>(wheelFeedback)=*v;
}
int readWheel(int command,BmvrWheelReply *out){
    if(!out||command<=0)return 0;
    std::lock_guard<std::mutex> lock(shotLock);
    if(wheelFeedback.command<=0 || command<wheelFeedback.command || command-wheelFeedback.command>5)return 0;
    *out=wheelFeedback;
    return 1;
}
int clipPose(int id,BmvrClipPose *p){
    if(!p||unsigned(id)>=ClipHandPose::kCount)return 0;
    const auto &pose=ClipHandPose::kPoses[id];
    *p={pose.objectBone,pose.object,pose.fingers};
    return 1;
}
}
extern "C" __attribute__((visibility("default"))) const BmvrHandAPI17 *BMVRHandsV17(){
    static const BmvrHandAPI17 api{sendWheel,readWheel,clipPose};
    return &api;
}

extern "C" __attribute__((visibility("default"))) const BmvrRimAPI26 *BMVRRimV26(){
    static const BmvrRimAPI26 api{
        [](const BmvrWheel26 *v){
            std::lock_guard<std::mutex> lock(shotLock);
            wheelFeedback={};clearRimPulses();
            if(v)static_cast<BmvrWheel26&>(wheelFeedback)=*v;
        },
        [](int command,BmvrWheel26 *out)->int{
            if(!out || command<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            if(wheelFeedback.command<=0 || command<wheelFeedback.command || command-wheelFeedback.command>5)return 0;
            *out=wheelFeedback;
            return 1;
        }
    };
    return &api;
}
extern "C" __attribute__((visibility("default"))) const BmvrRimAPI27 *BMVRRimV289(){
    static const BmvrRimAPI27 api{
        [](const BmvrWheel27 *v){
            std::lock_guard<std::mutex> lock(shotLock);
            publishRim(v);
        },
        [](int command,BmvrWheel27 *out)->int{
            if(!out || command<=0)return 0;
            std::lock_guard<std::mutex> lock(shotLock);
            if(wheelFeedback.command<=0 || command<wheelFeedback.command || command-wheelFeedback.command>5)return 0;
            takeRim(command,*out);
            return 1;
        }
    };
    return &api;
}
