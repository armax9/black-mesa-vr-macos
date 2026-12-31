#include "vr_finger_touch.h"
#include "native_controls.h"
#include "../../bms_osx/public/sourcevr/bmvr_hand31.h"
#include "../../bms_osx/public/sourcevr/bmvr_button29.h"
#include "native_hand_platform.h"
#include "vr_bm_hands.h"
#include "vr_reload_ghost.h"
#include "vr_reload_parts.inc"
#include "vr_hand_math.h"
namespace vr {
constexpr int VRFinger_Count=5;
struct VRSkeletalSummaryData_t {float flFingerCurl[5];};
}
namespace bmvr {
static thread_local float g_VrGmanFingerStraight=.95f,g_VrGmanThumbCurl=.65f,g_VrGmanThumbSwingDeg=-6;
static thread_local float g_ButtonFlatStraight=.7f,g_ButtonFlatBendDeg=6,g_ButtonFlatSpreadDeg=-5;
static thread_local float g_VrGmanFingerRot[3][3]={{0,-8,4},{6,6,0},{-4,-2,4}};
static thread_local float g_ButtonFingerRot[3][3]={{6,-10,14},{-4,-8,14},{-36,-14,14}};
}
namespace {
#include "vr_finger_palette.inc"
#include "stock31.inc"
struct Hand {
 bool fromTracking231=false;float fingers231[5]{};
 VrHandMeshAsset asset;
 HandRig rig;
 std::vector<VrHandMatrixRows3x4> palette;
 std::vector<BmvrVertex> vertices;
 bool tried=false; int pose=-1,wrist=-1;
 bmvr31::Tune control;bmvr31::Fingers stock{};
 bmvr29::Tune tuning;float amount=-1;
 float trigger=-1,grip=-1,thumb=-1,swing=0;
};
static Hand handCache[2][2];
// Both Source bone substitution and mesh drawing consume the same solved pose.
// Non-owning pointer into static per-side output, invalidated on pose changes.
static const std::vector<VrHandMatrixRows3x4> *solved291[2][2]{};

static float scale43=.8f,roll43=90.f,model191=.85f;
static unsigned geometry43=1;
static float offsets238[3][3]={{0,-.008f,-.1f},{0,-.008f,-.1f},{0,180,0}};
static VrHandMatrix4 controllerWorld(int side){
  const float *pos=offsets238[side],*rot=offsets238[2];
  return VrHandMath::BuildControllerWorld(Vector(0,0,0),QAngle(0,0,side?roll43:-roll43),
                  39.3700787f,model191,Vector(pos[0],pos[1],pos[2]),Vector(rot[0],rot[1],rot[2]));
}
static bool skin289(const VrHandMeshAsset &a,const std::vector<VrHandMatrixRows3x4> &palette,int side,std::vector<BmvrVertex> &vertices){
  auto world=controllerWorld(side);
  for(size_t i=0;i<a.vertices.size();i++){
   const auto& v=a.vertices[i];auto& dest=vertices[i];
   float p[3]={};
   for(int j=0;j<4;j++)if(v.weights[j]>0){
    if(v.joints[j]>=palette.size())return 0;
    auto& m=palette[v.joints[j]].v;
    for(int k=0;k<3;k++){
     const float* row=&m[k*4];
     p[k]+=v.weights[j]*(row[0]*v.position[0]+row[1]*v.position[1]+row[2]*v.position[2]+row[3]);
    }
   }
   for(int k=0;k<3;k++)dest.p[k]=world.m[k]*p[0]+world.m[k+4]*p[1]+world.m[k+8]*p[2]+world.m[k+12];
   memcpy(dest.uv,v.uv,sizeof(dest.uv));
  }
  return true;
}
}
// EffectiveVrHandsPoseOffset and the two per-hand offsets in vr_hands.cpp.
// Frame uses Touch tuning. Preserve the authored palm transform on all paths.
extern "C" __attribute__((visibility("default"))) void BMVRGlovePose238(const float (*p)[3],int family){
 if(!p)return;
 float next[3][3];
 for(int k=0;k<3;k++){
  const float common=p[0][k]+((family==1||family==5)?p[1][k]:0.f);
  next[0][k]=common+p[2][k];next[1][k]=common+p[3][k];next[2][k]=p[4][k];
  for(int j=0;j<3;j++)if(!std::isfinite(next[j][k]))return;
 }
 if(!memcmp(next,offsets238,sizeof next))return;
 memcpy(offsets238,next,sizeof next);
 for(auto &row:handCache)for(auto &h:row)h.pose=-1;
 memset(solved291,0,sizeof solved291);
 ++geometry43;
}
// Called by the client before any mesh/point lookups for the stereo pair.
extern "C" __attribute__((visibility("default"))) void BMVRGlovesV191(float scale,float roll,float model){
 if(!(model>=.2f && model<=2.f))return;
 if(!(scale>=.4f && scale<=1.5f && roll>=-135.f && roll<=135.f))return;
 const bool rebuild=fabsf(scale-scale43)>.0001f;
 if(!rebuild && fabsf(roll-roll43)<.0001f && fabsf(model-model191)<.0001f)return;
 for(auto &row:handCache)for(auto &h:row){
  if(rebuild)h=Hand{};
  else h.pose=-1;
 }
 memset(solved291,0,sizeof solved291);
 ++geometry43;scale43=scale;roll43=roll;model191=model;
}
extern "C" __attribute__((visibility("default"))) void BMVRGlovesV43(float scale,float roll){
 BMVRGlovesV191(scale,roll,.85f);
}
static int buildHand29(int pose,const char* dir,int hev,int side,float trigger,float grip,BmvrMesh* output,float thumb,float swing,
        const bmvr29::Tune &t,float amount,const bmvr31::Tune &t31=bmvr31::Tune{},const bmvr31::Fingers *stock=nullptr,const float *joints231=nullptr){
 if(!dir||!*dir||!output||unsigned(side)>1)return 0;
 auto& h=handCache[!!hev][side];solved291[!!hev][side]=nullptr;
 auto& a=h.asset;
 if(!h.tried){
  h.tried=true;
  bmvr::basePath=dir;
  std::string error;
  if(!BmHands::Build(hev?BmHands::Variant::Hev:BmHands::Variant::Bare,side,scale43,a,error)||!a.IsValid()){
   fprintf(stderr,"[BMVR] hand asset: %s\n",error.c_str());return 0;
  }
  for(auto index:a.indices)if(index>=a.vertices.size())return 0;
  h.vertices.resize(a.vertices.size());
 }
 if(h.vertices.empty())return 0;
 if(h.fromTracking231!=bool(joints231)||(joints231&&memcmp(h.fingers231,joints231,sizeof(h.fingers231)))||
    pose!=h.pose||trigger!=h.trigger||grip!=h.grip||thumb!=h.thumb||swing!=h.swing||amount!=h.amount||memcmp(&t,&h.tuning,sizeof(t))
    || ((pose==bmvr31::Gesture||pose==bmvr31::PinchTuned) && memcmp(&h.control,&t31,sizeof(t31)))
    || (stock && memcmp(&h.stock,stock,sizeof(*stock)))){
  vr::VRSkeletalSummaryData_t summary{};
  auto& c=summary.flFingerCurl;
  c[0]=std::max(.10f,std::max(trigger*.15f,grip*.10f));
  c[1]=std::max(.10f,std::max(trigger,grip*.35f));
  c[2]=c[3]=c[4]=std::max(.10f,grip);
  if(joints231)memcpy(c,joints231,sizeof(h.fingers231));
  if(pose==3)for(float &v:c)v=std::clamp(grip,0.f,1.f);
  if(pose==3 && thumb>=0)c[0]=std::clamp(thumb,0.f,1.f);
  // vr_hands.cpp CarryFlareInHand. Pose 3 remains the generic grip,
  // where negative thumb is the sentinel for a uniform curl.
  if(pose==bmvr31::Flare251){
   c[0]=thumb;c[1]=trigger;c[2]=c[3]=c[4]=grip;
  }
  float index=0,flat=0;
  if(pose==1 || pose==2){
   // vr_hands.cpp 1844-1873. The other fingers fold only in the pointing pose.
   const float target[5]={pose==1?t.thumb:t.flatThumb,0,1,1,1};
   for(int f=0;f<5;f++)c[f]+=((pose==2&&f>0?0:target[f])-c[f])*amount;
   if(pose==1)index=t.point*amount;
   else {flat=t.flat*amount;swing=t.swing*amount;}
  }
  memcpy(bmvr::g_ButtonFingerRot,t.rot,sizeof(t.rot));
  bmvr::g_ButtonFlatStraight=t.flat;bmvr::g_ButtonFlatBendDeg=t.bend;bmvr::g_ButtonFlatSpreadDeg=t.spread;
  float over=0,middle=0;
  bmvr31::curls(pose,grip,t31,c,over,middle);
  bmvr::g_VrGmanFingerStraight=t31.straight;bmvr::g_VrGmanThumbCurl=t31.thumb;
  bmvr::g_VrGmanThumbSwingDeg=t31.swing;
  memcpy(bmvr::g_VrGmanFingerRot,t31.rot,sizeof(t31.rot));
  if(stock){
    h.pose=-1;h.rig.paletteValid=false;
    if(!BuildStockPosePalette(a,h.rig,stock->rel,h.palette))return 0;
    h.stock=*stock;
  }else if(!BuildSummaryCurlPalette(a,h.rig,summary,h.palette,0,over,middle,swing,index,flat))return 0;
  h.control=t31;
  h.amount=amount;h.tuning=t;
  h.fromTracking231=bool(joints231);
  if(joints231)memcpy(h.fingers231,joints231,sizeof(h.fingers231));
  h.pose=pose;
  // Original glove-only roll and correction, expressed in controller space.
  if(!skin289(a,h.palette,side,h.vertices))return 0;
  h.trigger=trigger;h.grip=grip;h.thumb=thumb;h.swing=swing;
 }
 *output={h.vertices.data(),a.indices.data(),int(h.vertices.size()),int(a.indices.size())};
 return 1;
}
int nativeTrackedHand231(const char *dir,int hev,int side,const float *curls,BmvrMesh *out){
 if(!curls||unsigned(hev)>1)return 0;
 for(int i=0;i<5;i++)if(!(curls[i]>=0&&curls[i]<=1))return 0;
 return buildHand29(0,dir,hev,side,0,0,out,-1,0,bmvr29::Tune{},1,bmvr31::Tune{},nullptr,curls);
}
extern "C" __attribute__((visibility("default"))) int BMVRPoseV31(int mode,const char* dir,int hev,int side,
    float trigger,float grip,BmvrMesh *out,const bmvr31::Tune *t,const bmvr31::Fingers *stock){
    if(!t || unsigned(side)>1 || unsigned(hev)>1 || mode<bmvr31::Gesture || mode>bmvr31::PinchTuned ||
       (mode==bmvr31::Stock)!=bool(stock) || !std::isfinite(grip) || !std::isfinite(trigger))return 0;
    if(mode==bmvr31::PinchTuned && !(t->straight>=-.5f && t->straight<=1 && t->fold>=-.5f && t->fold<=1))return 0;
    // The solver expects a left skeleton. Mirror the finished local mesh for a right support hand.
    if(stock)for(const auto &row:stock->rel)for(float v:row)if(!std::isfinite(v))return 0;
    if(!buildHand29(mode,dir,hev,stock?0:side,trigger,grip,out,-1,0,bmvr29::Tune{},1,*t,stock))return 0;
    if(stock && side){
        static thread_local std::vector<BmvrVertex> reflected;
        reflected.assign(out->vertices,out->vertices+out->count);
        for(auto &v:reflected)v.p[1]=-v.p[1];
        out->vertices=reflected.data();
    }
    return 1;
}
extern "C" __attribute__((visibility("default"))) int BMVRHandV27(int pose,const char* dir,int hev,int side,float trigger,float grip,BmvrMesh* output,float thumb,float swing){
 return buildHand29(pose,dir,hev,side,trigger,grip,output,thumb,swing,bmvr29::Tune{},1);
}
extern "C" __attribute__((visibility("default"))) int BMVRHandV14(int pose,const char* dir,int hev,int side,float trigger,float grip,BmvrMesh* output){
 return BMVRHandV27(pose,dir,hev,side,trigger,grip,output,-1,0);
}
int nativeHand(const char* dir,int hev,int side,float trigger,float grip,BmvrMesh* output){
 return BMVRHandV14(0,dir,hev,side,trigger,grip,output);
}
#include "vm_autopose.h"
#include "pose59.inc"
static int classify59(const char* name,BmvrWeaponPose* pose,int mode=0,bool blue=false,int checksum=0,
                      const uint8_t* file=nullptr,size_t bytes=0){
 if(!name||!pose)return 0;
 std::string model(name);
 for(char& c:model)c=std::tolower((unsigned char)c);
 auto has=[&](const char* token){return model.find(token)!=std::string::npos;};
 struct : BmvrWeaponPose {
  const char* numpadKey="";
  bool crowbar=false,glock=false,revolver=false,crossbow=false;
 } out{};
#include "vr_base_weapon_pose.inc"
 if(!strcmp(out.numpadKey,"default"))return 0;
 out.scale=out.crowbar?1.f:has("shotgun")?.64f:.68f*(out.revolver?1.15f:has("grenade")?1.25f:1.f);
 int code=apply59(out.numpadKey,out,mode,blue,checksum,file,bytes);
 *pose=out;
 return code;
}
int nativeWeapon(const char* name,BmvrWeaponPose* pose){
 return classify59(name,pose);
}
extern "C" __attribute__((visibility("default"))) int BMVRWeaponV59(
 const char* name,BmvrWeaponPose* pose,int mode,int blue,int checksum,const uint8_t* file,size_t bytes){
 return classify59(name,pose,mode,blue!=0,checksum,file,bytes);
}

namespace {
#include "vr_weapon_layout.inc"
}
int nativeCell(const char* model,const char* name,BmvrCell* cell){
 if(!cell)return 0;
 auto kind=KindFromNames(model,name);
 int col,row;
 if(!OffsetForKind(kind,col,row))return 0;
 OffsetToPlane(col,row,cell->x,cell->y);
 cell->kind=kind;
 cell->texture=HudVtfNameForKind(kind);
 return cell->texture!=nullptr;
}

#include "native_parts.inc"
#include "native_grip26.inc"
#include "prop290.inc"
#include "surface291.inc"

#include "glove29.inc"

#include "hold30.inc"
#include "engine61.inc"
#include "cuff62.inc"
#include "clip113.inc"

#include "skin166.inc"
#include "wrist268.inc"
#include "arm382.inc"
