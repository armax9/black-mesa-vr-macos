#ifndef BMVR_UPSTREAM_INPUT
#include "menu_legacy.inc"
#else
struct MenuInput {
 bmvr84::Profiles170 profiles;
 XrActionSet set{};
 XrPath hands[2]{},touchProfile{};
 bool profilesDirty=true;
 XrSpace spaces[2][2]{};
 enum Input { Aim,GripPose,Trigger,Squeeze,Stick,Click,Lower,Upper,Pause,Third,Fourth,Bumper,Count };
 XrAction actions[Count]{},vibrate{};
 L4D2VROpenXrInputStateDesc frame{};
 BmvrPose relative{};
 float value{};
 bool valid{},ready{};
 bool init(){
  XrActionSetCreateInfo a{XR_TYPE_ACTION_SET_CREATE_INFO};
  strcpy(a.actionSetName,"controls");strcpy(a.localizedActionSetName,"Controls");
  if(!ok(xrCreateActionSet(g.instance,&a,&set),"controls"))return false;
  const char* roots[]={"/user/hand/left","/user/hand/right"};
  for(int h=0;h<2;h++)if(!ok(xrStringToPath(g.instance,roots[h],&hands[h]),"hand"))return false;
  const char* names[]={"aim","grip_pose","trigger","squeeze","stick","click","lower","upper","pause","third","fourth","bumper"};
  for(int i=0;i<Count;i++){
   XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
   strcpy(info.actionName,names[i]);strcpy(info.localizedActionName,names[i]);
   info.actionType=i<=GripPose?XR_ACTION_TYPE_POSE_INPUT:i<=Squeeze?XR_ACTION_TYPE_FLOAT_INPUT:i==Stick?XR_ACTION_TYPE_VECTOR2F_INPUT:XR_ACTION_TYPE_BOOLEAN_INPUT;
   info.countSubactionPaths=2;info.subactionPaths=hands;
   if(!ok(xrCreateAction(set,&info,&actions[i]),names[i]))return false;
  }
  XrActionCreateInfo vibration{XR_TYPE_ACTION_CREATE_INFO};
  vibration.actionType=XR_ACTION_TYPE_VIBRATION_OUTPUT;
  vibration.countSubactionPaths=2;vibration.subactionPaths=hands;
  strcpy(vibration.actionName,"feedback");strcpy(vibration.localizedActionName,"Feedback");
  if(XR_FAILED(xrCreateAction(set,&vibration,&vibrate)))vibrate=XR_NULL_HANDLE;
  static_assert(int(Count)==int(bmvr84::Count),"profile inputs");
  gaze118.bind(g.instance,g.system,set);
  bool accepted=false;
  // Suggest Touch last so a runtime with a single binding table keeps the
  // original Quest paths. Only enable extensions that the runtime advertises.
  for(int k=10;k>=0;k--){
   if(!enabled84[k])continue;
   const auto &layout=bmvr84::kRawProfileLayouts[k];
   XrInteractionProfileSuggestedBinding profile{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
   if(XR_FAILED(xrStringToPath(g.instance,layout.profile,&profile.interactionProfile)))continue;
   if(!k)touchProfile=profile.interactionProfile;
   for(int attempt=0;attempt<(layout.gripAlt?4:3);++attempt){
    std::vector<XrActionSuggestedBinding> bindings;
    bool complete=true;
    auto add=[&](XrAction action,std::string path){
     XrPath id{};
     if(XR_FAILED(xrStringToPath(g.instance,path.c_str(),&id)))complete=false;
     else bindings.push_back({action,id});
    };
    for(int i=0;i<Count;++i)for(int h=0;h<2;h++){
     auto path=bmvr84::source(layout,h,i,attempt!=2,attempt==3);
     if(!path.empty())add(actions[i],std::string(roots[h])+"/input/"+path);
    }
    if(vibrate && !attempt)for(auto root:roots)add(vibrate,std::string(root)+"/output/haptic");
    if(!complete)continue;
    profile.countSuggestedBindings=bindings.size();profile.suggestedBindings=bindings.data();
    if(XR_SUCCEEDED(xrSuggestInteractionProfileBindings(g.instance,&profile))){accepted=true;break;}
   }
  }
  if(!accepted)return false;
  XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
  attach.countActionSets=1;attach.actionSets=&set;
  if(!ok(xrAttachSessionActionSets(g.session,&attach),"controls attach"))return false;
  for(int h=0;h<2;h++)for(int i=0;i<2;i++){
   XrActionSpaceCreateInfo sc{XR_TYPE_ACTION_SPACE_CREATE_INFO};
   sc.action=actions[i];sc.subactionPath=hands[h];sc.poseInActionSpace.orientation.w=1;
   if(!ok(xrCreateActionSpace(g.session,&sc,&spaces[h][i]),"hand space"))return false;
  }
  gaze118.attach(g.session);
  return ready=true;
 }
 void update(XrTime time,const XrPosef& head){
  if(!ready)return;
  XrActiveActionSet active{set,XR_NULL_PATH};
  XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&active;
  bool synced=xrSyncActions(g.session,&sync)==XR_SUCCESS;
  if(gaze118.requested)gaze118.update(g.session,g.headSpace,time,synced,int64_t(Perf::now()*1000));
  if(!synced){profilesDirty=true;return;}
  if(profilesDirty){
   profilesDirty=false;
   for(int h=0;h<2;h++){
    XrInteractionProfileState p{XR_TYPE_INTERACTION_PROFILE_STATE};
    if(xrGetCurrentInteractionProfile(g.session,hands[h],&p)!=XR_SUCCESS){
     profilesDirty=true;continue;
    }
    const auto id=p.interactionProfile;
    char path[XR_MAX_PATH_LENGTH]{};uint32_t count=0;
    const char* name=nullptr;
    if(!id)profilesDirty=true;
    else if(id==touchProfile)name=bmvr84::kRawProfileLayouts[0].profile;
    else if(id==profiles.ids[h])continue;
    else if(xrPathToString(g.instance,id,sizeof(path),&count,path)==XR_SUCCESS&&count&&count<=sizeof(path))name=path;
    else {profilesDirty=true;continue;}
    if(profiles.set(h,id,name)){
     for(auto& filter:smooth42[h])filter.have=false;
    }
   }
  }
  frame.reserved0=profiles.active();
  for(int h=0;h<2;h++){
   auto& raw=frame.rawHands[h];
   XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};get.subactionPath=hands[h];
   for(int i=0;i<Count;i++){

    get.action=actions[i];
    if(i<=GripPose){
     XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};
     if(xrGetActionStatePose(g.session,&get,&state)!=XR_SUCCESS||!state.isActive)continue;
     XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
     constexpr auto flags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
     if(xrLocateSpace(spaces[h][i],g.space,time,&loc)!=XR_SUCCESS||(loc.locationFlags&flags)!=flags)continue;
     auto& p=i==Aim?frame.controllerAimPoses[h]:frame.controllerPoses[h];
     p.valid=p.active=1;p.locationFlags=loc.locationFlags;p.displayTime=time;
     memcpy(p.position,&loc.pose.position,12);memcpy(p.orientation,&loc.pose.orientation,16);
    }else if(i<=Squeeze){
     XrActionStateFloat f{XR_TYPE_ACTION_STATE_FLOAT};
     if(xrGetActionStateFloat(g.session,&get,&f)!=XR_SUCCESS||!f.isActive)continue;
     raw.valid=1;
     f.currentState=std::clamp(f.currentState,0.f,1.f);
     if(i==Trigger)raw.trigger=f.currentState;
     else {raw.grip=f.currentState;if(!profiles.present[h])raw.buttons|=L4D2VR_RAW_BUTTON_GRIP_PRESENT;}
    }else if(i==Stick){
     XrActionStateVector2f s{XR_TYPE_ACTION_STATE_VECTOR2F};
     if(xrGetActionStateVector2f(g.session,&get,&s)==XR_SUCCESS&&s.isActive){
      raw.valid=1;raw.stick[0]=s.currentState.x;raw.stick[1]=s.currentState.y;
     }
    }else{
     XrActionStateBoolean b{XR_TYPE_ACTION_STATE_BOOLEAN};
     if(xrGetActionStateBoolean(g.session,&get,&b)!=XR_SUCCESS||!b.isActive)continue;
     raw.valid=1;
     const uint32_t bits[]={L4D2VR_RAW_BUTTON_STICK_CLICK,L4D2VR_RAW_BUTTON_FACE1,L4D2VR_RAW_BUTTON_FACE2,L4D2VR_RAW_BUTTON_MENU,L4D2VR_RAW_BUTTON_FACE3,L4D2VR_RAW_BUTTON_FACE4,L4D2VR_RAW_BUTTON_BUMPER};
     if(i!=Pause&&!profiles.present[h])raw.buttons|=bits[i-Click]<<16;
     if(b.currentState)raw.buttons|=bits[i-Click];
    }
   }
   raw.buttons|=profiles.present[h];
   if(!raw.valid)continue;
   frame.valid=1;
   auto& p=frame.controllerAimPoses[h];
   if(p.valid){
    BmvrPose hand{},eye{};
    memcpy(hand.p,p.position,12);memcpy(hand.q,p.orientation,16);
    memcpy(eye.p,&head.position,12);memcpy(eye.q,&head.orientation,16);
    relative=BmvrRelativePose(hand,eye);value=raw.trigger;valid=true;
   }
  }
 }
} menu;
#endif
