#pragma once
#include "native_controls.h"
#include "euro42.h"
#include "quest_pose.h"
#include "native_math.h"
#include "openxr_bridge_protocol.h"
#include <cstring>
#include <cmath>

inline BmvrTracking collectTracking(const L4D2VROpenXrInputStateDesc& f,const BmvrPose& head,int64_t time,bool moltenTouch=false,unsigned* mask=nullptr,unsigned touchMask=3,
        float strength=-1,bmvr42::EuroPose (*filter)[2]=nullptr,bool *derived=nullptr,const unsigned *families=nullptr){
 BmvrTracking t{};
 t.time=time;
 if(mask)*mask=0;
 for(int h=0;h<2;h++){
  auto grip=f.controllerPoses[h];
  bool corrected=false;
  const unsigned family=families?families[h]:f.reserved0;
  auto aim=bmvr_touch::resolve(grip,f.controllerAimPoses[h],time,h,
                moltenTouch && (touchMask&(1u<<h)) && family==L4D2VR_OPENXR_CONTROLLER_FAMILY_TOUCH,corrected);
  if(corrected && mask)*mask|=1u<<h;
  auto usable=[&](const auto& p){return bmvr_touch::usable(p,time);};
  if(filter){
   if(strength<0 || (derived && derived[h]!=corrected)){
    filter[h][0].have=filter[h][1].have=false;
   }
   if(derived)derived[h]=corrected;
   if(strength>=0){
    auto apply=[&](auto &v,int k){
     if(!usable(v)){filter[h][k].have=false;return;}
     bmvr42::SmoothControllerPose(v,filter[h][k],strength);
    };
    apply(grip,0);apply(aim,1);
   }
  }
  if(!usable(grip)&&!usable(aim)){
   // OpenXR analog actions can remain active without a located space.
   // Preserve only pressure. Pose validity and trigger stay zero.
   if(f.rawHands[h].valid)t.grip[h]=f.rawHands[h].grip;
   continue;
  }
  const auto& physical=usable(grip)?grip:aim;
  const bool useAim=!family || L4D2VR_ControllerFamilyPrefersAimPose(family);
  const auto& pointing=useAim && usable(aim)?aim:physical;
  BmvrPose p{};
  memcpy(p.q,pointing.orientation,sizeof(p.q));
  for(int i=0;i<3;i++)p.p[i]=physical.position[i]-head.p[i];
  BmvrSourceMatrix(p,t.palm[h]);
  BmvrPose held=p;memcpy(held.q,physical.orientation,sizeof held.q);
  BmvrSourceMatrix(held,t.grip293[h]);
  for(int i=0;i<3;i++)p.p[i]=pointing.position[i]-head.p[i];
  BmvrSourceMatrix(p,t.aim[h]);
  t.trigger[h]=f.rawHands[h].trigger;
  t.grip[h]=f.rawHands[h].grip;
  t.valid[h]=1;
 }
 return t;
}
