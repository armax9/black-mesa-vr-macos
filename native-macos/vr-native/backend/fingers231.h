#pragma once
#include "openxr.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include "../../bms_osx/public/sourcevr/bmvr_config99.h"

namespace bmvr231 {
inline bool requested(const char *path){
    FILE *f=bmvr99::open(path);
    if(!f)return false;
    bool enabled=false;
    char line[1024];
    bmvr99::Reader reader;
    while(char *v=reader.next(f,line))
        if(!strcmp(line,"OpenXRHelperHandTracking") && bmvr99::flag(v)>=0)enabled=bmvr99::flag(v)==1;
    fclose(f);
    return enabled;
}
// Same segments and normalization as OpenXrInputBridge::ComputeCurl (stable-26768221.8).
inline float angle(XrVector3f a,XrVector3f b){
    auto dot=[](XrVector3f u,XrVector3f v){return u.x*v.x+u.y*v.y+u.z*v.z;};
    float denom=std::sqrt(dot(a,a))*std::sqrt(dot(b,b));
    if(denom<=.000001f)return 0;
    return std::acos(std::clamp(dot(a,b)/denom,-1.f,1.f));
}
inline bool compute(const XrHandJointLocationsEXT& data,float *out){
    if(!data.isActive||!data.jointLocations||data.jointCount!=XR_HAND_JOINT_COUNT_EXT)return false;
    constexpr int start[]={XR_HAND_JOINT_THUMB_METACARPAL_EXT,XR_HAND_JOINT_INDEX_METACARPAL_EXT,
        XR_HAND_JOINT_MIDDLE_METACARPAL_EXT,XR_HAND_JOINT_RING_METACARPAL_EXT,XR_HAND_JOINT_LITTLE_METACARPAL_EXT};
    for(int f=0;f<5;f++){
        XrVector3f prev{},last{};
        float sum=0;
        // The helper repeats the thumb tip. Its last segment adds zero.
        for(int i=0;i<(f?5:4);i++){
            const auto &j=data.jointLocations[start[f]+i];
            auto p=j.pose.position;
            if(!(j.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT)||
               !std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;
            XrVector3f d{p.x-prev.x,p.y-prev.y,p.z-prev.z};
            if(i && !(d.x*d.x+d.y*d.y+d.z*d.z>1e-10f))return false;
            if(i>1)sum+=angle(d,last);
            last=d;prev=p;
        }
        if(!std::isfinite(sum))return false;
        out[f]=std::clamp(sum/3.20f,0.f,1.f);
    }
    return true;
}
class Hands {
    struct Sample {XrTime time{};bool valid[2]{};float curls[2][5]{};};
    Sample frames[16]{};
    unsigned next=0;
    std::mutex lock;
    std::atomic<bool> active{false};
    XrHandTrackerEXT trackers[2]{};
    PFN_xrDestroyHandTrackerEXT destroy{};
    PFN_xrLocateHandJointsEXT locate{};
public:
    // Session and tracker handles belong exclusively to the XR frame thread.
    void close(){
        active.store(false);
        for(auto &t:trackers)if(t){destroy(t);t=XR_NULL_HANDLE;}
        std::lock_guard<std::mutex> guard(lock);
        for(auto &s:frames)s=Sample{};
        next=0;
    }
    void open(XrInstance instance,XrSystemId system,XrSession session){
        XrSystemHandTrackingPropertiesEXT support{XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT};
        XrSystemProperties props{XR_TYPE_SYSTEM_PROPERTIES,&support};
        if(XR_FAILED(xrGetSystemProperties(instance,system,&props))||!support.supportsHandTracking)return;
        auto get=[&](const char *name){
            PFN_xrVoidFunction fn=nullptr;
            return XR_SUCCEEDED(xrGetInstanceProcAddr(instance,name,&fn))?fn:nullptr;
        };
        auto create=(PFN_xrCreateHandTrackerEXT)get("xrCreateHandTrackerEXT");
        destroy=(PFN_xrDestroyHandTrackerEXT)get("xrDestroyHandTrackerEXT");
        locate=(PFN_xrLocateHandJointsEXT)get("xrLocateHandJointsEXT");
        if(!create||!destroy||!locate)return;
        for(int h=0;h<2;h++){
            XrHandTrackerCreateInfoEXT ci{XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};
            ci.hand=h?XR_HAND_RIGHT_EXT:XR_HAND_LEFT_EXT;
            ci.handJointSet=XR_HAND_JOINT_SET_DEFAULT_EXT;
            XrHandTrackerEXT tracker{};
            if(XR_SUCCEEDED(create(session,&ci,&tracker)))trackers[h]=tracker;
        }
        active.store(trackers[0]||trackers[1]);
    }
    void collect(XrSpace space,XrTime time,bool left,bool right){
        if(!active.load()||time<=0)return;
        Sample sample{};sample.time=time;
        XrHandJointsLocateInfoEXT info{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};
        info.baseSpace=space;info.time=time;
        for(int h=0;h<2;h++)if(trackers[h] && (h?right:left)){
            XrHandJointLocationEXT joints[XR_HAND_JOINT_COUNT_EXT]{};
            XrHandJointLocationsEXT data{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};
            data.jointCount=XR_HAND_JOINT_COUNT_EXT;data.jointLocations=joints;
            sample.valid[h]=XR_SUCCEEDED(locate(trackers[h],&info,&data))&&compute(data,sample.curls[h]);
        }
        std::lock_guard<std::mutex> guard(lock);
        frames[next++%16]=sample;
    }
    bool read(XrTime time,int side,float *out){
        if(!active.load()||time<=0||unsigned(side)>1||!out)return false;
        std::lock_guard<std::mutex> guard(lock);
        for(unsigned i=1;i<=16;i++){
            const auto &s=frames[(next-i)%16];
            if(s.time!=time)continue;
            if(!s.valid[side])return false;
            memcpy(out,s.curls[side],sizeof(s.curls[side]));
            return true;
        }
        return false;
    }
};
}
