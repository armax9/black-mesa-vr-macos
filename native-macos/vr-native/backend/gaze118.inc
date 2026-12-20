// Adapted from OpenXRHelper64::OpenXrInputBridge::ReadEyeGaze. The extension,
// system flag, binding and pose space are optional, never required for hands.
struct Gaze118 {
    bool extension=false,focused=false;
    XrAction action{};
    XrSpace space{};
    bool requested=false;
    float step=.02f;
    bmvr118::Filter filter;
    void bind(XrInstance instance,XrSystemId system,XrActionSet set){
        if(!extension)return;
        XrSystemEyeGazeInteractionPropertiesEXT gaze{XR_TYPE_SYSTEM_EYE_GAZE_INTERACTION_PROPERTIES_EXT};
        XrSystemProperties props{XR_TYPE_SYSTEM_PROPERTIES};props.next=&gaze;
        if(xrGetSystemProperties(instance,system,&props)!=XR_SUCCESS || !gaze.supportsEyeGazeInteraction)return;
        XrActionSuggestedBinding input{};
        XrInteractionProfileSuggestedBinding binding{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        if(xrStringToPath(instance,"/user/eyes_ext/input/gaze_ext/pose",&input.binding)!=XR_SUCCESS ||
           xrStringToPath(instance,"/interaction_profiles/ext/eye_gaze_interaction",&binding.interactionProfile)!=XR_SUCCESS)return;
        XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
        strcpy(info.actionName,"eye_gaze");strcpy(info.localizedActionName,"Eye gaze");
        info.actionType=XR_ACTION_TYPE_POSE_INPUT;
        if(xrCreateAction(set,&info,&input.action)!=XR_SUCCESS)return;
        binding.countSuggestedBindings=1;binding.suggestedBindings=&input;
        if(xrSuggestInteractionProfileBindings(instance,&binding)==XR_SUCCESS)action=input.action;
    }
    void attach(XrSession session){
        if(!action)return;
        XrActionSpaceCreateInfo info{XR_TYPE_ACTION_SPACE_CREATE_INFO};
        info.action=action;info.poseInActionSpace.orientation.w=1;
        XrSpace out{};
        if(xrCreateActionSpace(session,&info,&out)==XR_SUCCESS)space=out;
    }
    void update(XrSession session,XrSpace view,XrTime time,bool synced,int64_t now){
        if(!requested || !space)return;
        bool good=false;
        XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
        if(focused && synced && view){
            XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};get.action=action;
            XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};
            XrEyeGazeSampleTimeEXT stamp{XR_TYPE_EYE_GAZE_SAMPLE_TIME_EXT};loc.next=&stamp;
            constexpr XrSpaceLocationFlags required=XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
            good=xrGetActionStatePose(session,&get,&state)==XR_SUCCESS && state.isActive &&
                 xrLocateSpace(space,view,time,&loc)==XR_SUCCESS && (loc.locationFlags&required)==required &&
                 (!stamp.time || (stamp.time>0 && stamp.time>=time-150000000 && stamp.time<=time+150000000));
        }
        auto &q=loc.pose.orientation;
        filter.sample(now,step,good,q.x,q.y,q.z,q.w);
    }
    int read(bool on,float threshold,float *out){
        requested=on && space;
        if(!requested){filter={};return 0;}
        step=threshold>=0 && threshold<=.2f?threshold:.02f;
        if(!filter.active || !out)return filter.ever?-1:0;
        out[0]=filter.x;out[1]=filter.y;return 1;
    }
    void clear(){
        if(space)xrDestroySpace(space);
        *this=Gaze118{};
    }
};
