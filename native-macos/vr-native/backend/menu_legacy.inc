struct MenuInput {
 XrPath hand{};
 XrActionSet set{};
 XrAction aim{},trigger{};
 XrSpace space{};
 BmvrPose relative{};
 float value{};
 bool valid=false;
 bool init(){
  XrActionSetCreateInfo a{XR_TYPE_ACTION_SET_CREATE_INFO};
  strcpy(a.actionSetName,"menu");strcpy(a.localizedActionSetName,"Menu");
  if(!ok(xrCreateActionSet(g.instance,&a,&set),"menu set"))return false;
  if(!ok(xrStringToPath(g.instance,"/user/hand/right",&hand),"right hand"))return false;
  auto action=[&](XrAction& target,const char* name,XrActionType type){
   XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
   strcpy(info.actionName,name);strcpy(info.localizedActionName,name);info.actionType=type;info.countSubactionPaths=1;info.subactionPaths=&hand;
   return ok(xrCreateAction(set,&info,&target),name);
  };
  if(!action(aim,"aim",XR_ACTION_TYPE_POSE_INPUT)||!action(trigger,"trigger",XR_ACTION_TYPE_FLOAT_INPUT))return false;
  XrActionSuggestedBinding bindings[2]={{aim,0},{trigger,0}};
  XrInteractionProfileSuggestedBinding profile{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
  profile.countSuggestedBindings=2;profile.suggestedBindings=bindings;
  if(!ok(xrStringToPath(g.instance,"/interaction_profiles/oculus/touch_controller",&profile.interactionProfile),"touch")||
     !ok(xrStringToPath(g.instance,"/user/hand/right/input/aim/pose",&bindings[0].binding),"aim path")||
     !ok(xrStringToPath(g.instance,"/user/hand/right/input/trigger/value",&bindings[1].binding),"trigger path")||
     !ok(xrSuggestInteractionProfileBindings(g.instance,&profile),"menu bindings"))return false;
  XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
  attach.countActionSets=1;attach.actionSets=&set;
  if(!ok(xrAttachSessionActionSets(g.session,&attach),"menu attach"))return false;
  XrActionSpaceCreateInfo sc{XR_TYPE_ACTION_SPACE_CREATE_INFO};sc.action=aim;sc.subactionPath=hand;sc.poseInActionSpace.orientation.w=1;
  return ok(xrCreateActionSpace(g.session,&sc,&space),"menu aim space");
 }
 void update(XrTime time,const XrPosef& head){
  valid=false;if(!space)return;
  XrActiveActionSet active{set,XR_NULL_PATH};
  XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&active;
  if(xrSyncActions(g.session,&sync)!=XR_SUCCESS)return;
  XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};get.action=aim;get.subactionPath=hand;
  XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};
  if(xrGetActionStatePose(g.session,&get,&state)!=XR_SUCCESS||!state.isActive)return;
  XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
  constexpr auto flags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
  if(xrLocateSpace(space,g.space,time,&loc)!=XR_SUCCESS||(loc.locationFlags&flags)!=flags)return;
  get.action=trigger;XrActionStateFloat input{XR_TYPE_ACTION_STATE_FLOAT};
  if(xrGetActionStateFloat(g.session,&get,&input)!=XR_SUCCESS||!input.isActive)return;
  memcpy(relative.p,&loc.pose.position,12);memcpy(relative.q,&loc.pose.orientation,16);
  BmvrPose h{};memcpy(h.p,&head.position,12);memcpy(h.q,&head.orientation,16);
  relative=BmvrRelativePose(relative,h);
  value=input.currentState;valid=true;
  static bool once=false;if(!once){once=true;fprintf(stderr,"[BMVR menu] pose and trigger active\n");}
 }
} menu;
