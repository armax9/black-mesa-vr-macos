#pragma once
#include "openxr.h"
#include <algorithm>
#include <vector>
namespace bmvr167 {
// OpenXRHelper64's session guards plus timed LOCAL origin changes. STAGE
// is used only for the live room direction and never drives our local zero.
struct Lifecycle {
    bool terminal=false,focused=false;
    std::vector<XrTime> changes;
    enum Action {Ignore,Start,Stop,Finish,Update};
    Action state(XrSession current,const XrEventDataSessionStateChanged &s,bool running){
        if(!current||current!=s.session||terminal)return Ignore;
        focused=s.state==XR_SESSION_STATE_FOCUSED;
        switch(s.state){
        case XR_SESSION_STATE_READY:return running?Ignore:Start;
        case XR_SESSION_STATE_STOPPING:return running?Stop:Ignore;
        case XR_SESSION_STATE_EXITING:
        case XR_SESSION_STATE_LOSS_PENDING:terminal=true;changes.clear();return Finish;
        default:return Update;
        }
    }
    void schedule(XrSession current,const XrEventDataReferenceSpaceChangePending &s){
        if(!current||current!=s.session||terminal||s.referenceSpaceType!=XR_REFERENCE_SPACE_TYPE_LOCAL)return;
        auto at=std::lower_bound(changes.begin(),changes.end(),s.changeTime);
        if(at==changes.end()||*at!=s.changeTime)changes.insert(at,s.changeTime);
    }
    bool due(XrTime when){
        if(changes.empty()||when<changes.front())return false;
        changes.erase(changes.begin(),std::upper_bound(changes.begin(),changes.end(),when));
        return true;
    }
};
}
