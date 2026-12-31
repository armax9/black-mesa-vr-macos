#include "../../bms_osx/public/sourcevr/bmvr_parts.h"
#include "../../bms_osx/public/sourcevr/bmvr_crossbow151.h"
#include "../../bms_osx/public/sourcevr/bmvr_hologram103.h"
namespace {
struct Weld103 {
 std::vector<bmvr103::Vertex> verts;
 int axis=0;
 void read(const VrHandMeshAsset &a){
    float lo[3]={1e20f,1e20f,1e20f},hi[3]={-1e20f,-1e20f,-1e20f};
    verts.resize(a.vertices.size());
    for(size_t i=0;i<verts.size();i++){
        auto &out=verts[i];auto &v=a.vertices[i];
        out.bone=v.joints[0];
        float n2=0;
        for(int k=0;k<3;k++){
            const float p=v.position[k];
            lo[k]=fminf(lo[k],p);hi[k]=fmaxf(hi[k],p);
            out.p[k]=p;out.sn[k]=v.weights[1+k];n2+=out.sn[k]*out.sn[k];
        }
        // BmHands::GhostPart already calls WeldOutlineNormals, per joint.
        if(n2<1e-8f)for(int k=0;k<3;k++)out.sn[k]=v.normal[k];
    }
    for(int k=1;k<3;k++)if(hi[k]-lo[k]>hi[axis]-lo[axis])axis=k;
 }
};
static Weld103 welded103[10];
int partMesh(const char *dir,int id,BmvrPartMesh *out){
 static_assert(ReloadGhost::kXbowMag==bmvr151::magazine,"part order changed");
 if(!dir||!*dir||!out)return 0;
 if(id==bmvr151::emptyMesh)id=ReloadGhost::kMeshCount;
 else if(unsigned(id)>=ReloadGhost::kCount)return 0;
 struct Part {bool loaded=false;std::vector<BmvrPartVertex> mesh;std::vector<uint16_t> indices;};
 static Part cache[ReloadGhost::kMeshCount+1];
 auto &part=cache[id];
 if(!part.loaded){
  part.loaded=true;
  bmvr::basePath=dir;
  std::string err;
  VrHandMeshAsset a;
  if(!BmHands::GhostPart(id,a,err)||!a.IsValid()||a.indices.size()%3||a.indices.size()>65535||
     a.vertices.empty()||a.vertices.size()>32767)return 0;
  for(auto index:a.indices)if(index>=a.vertices.size())return 0;
  for(auto &v:a.vertices)if(v.joints[0]>=ReloadGhost::kMaxBones)return 0;
  if(id<10)welded103[id].read(a);
  part.mesh.resize(a.vertices.size());
  for(size_t i=0;i<a.vertices.size();i++){
   auto &v=a.vertices[i];auto &d=part.mesh[i];
   memcpy(d.p,v.position,sizeof d.p);memcpy(d.uv,v.uv,sizeof d.uv);d.joint=v.joints[0];
  }
  // vr_hands.cpp LoadReloadGhosts. Shell_New has a displaced pivot.
  if(id==ReloadGhost::kGlockRound){
   double center[3]{};
   for(const auto &v:part.mesh)for(int k=0;k<3;k++)center[k]+=v.p[k];
   for(auto &v:part.mesh)for(int k=0;k<3;k++)v.p[k]-=float(center[k]/part.mesh.size());
  }
  part.indices.swap(a.indices);
 }
 if(part.indices.empty())return 0;
 *out={part.mesh.data(),part.indices.data(),int(part.mesh.size()),int(part.indices.size())};
 return 1;
}
#include "glove_joint.inc"
int glovePoints(const char *dir,int hev,int side,BmvrGlovePoints *out){
 if(!out||!dir||unsigned(side)>1||unsigned(hev)>1)return 0;
 static BmvrGlovePoints closed[2][2];
 static unsigned built[2][2]{};
 auto &points=closed[hev][side];
 if(built[hev][side]!=geometry43){
  BmvrMesh mesh{};
  if(!BMVRHandV14(0,dir,hev,side,1,1,&mesh))return 0;
  auto &hand=handCache[hev][side];
  auto world=controllerWorld(side);
  const char *names[]={"wrist_","finger_middle_0_","finger_middle_1_","finger_middle_2_",
       "finger_thumb_2_","finger_index_2_","finger_index_0_","finger_pinky_0_"};
  for(int i=0;i<8;i++){
   Vector v;
   std::string joint=std::string(names[i])+(side?"r":"l");
   int j=FindNameIndex(hand.asset.jointNames,joint.c_str());
   if(!GloveJointWorld(hand.asset,hand.palette,world,j,v))return 0;
   points.joint[i][0]=v.x;points.joint[i][1]=v.y;points.joint[i][2]=v.z;
  }
  built[hev][side]=geometry43;
 }
 *out=points;return 1;
}
}
extern "C" __attribute__((visibility("default"))) const BmvrParts *BMVRPartsV16(){
 static const BmvrParts api{partMesh,glovePoints};
 return &api;
}

extern "C" __attribute__((visibility("default"))) int BMVRWeld103(const char *dir,int id,bmvr103::Mesh *out){
 BmvrPartMesh m{};
 if(!out||unsigned(id)>=10||!partMesh(dir,id,&m))return 0;
 auto &w=welded103[id];
 if(w.verts.size()!=size_t(m.count))return 0;
 *out={w.verts.data(),m.indices,m.count,m.indicesCount,w.axis};
 return 1;
}

#include "native_pick104.inc"
