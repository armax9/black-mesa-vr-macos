#include "../../bms_osx/game/client/bmvr_affine17.h"
// Reuse upstream cap extraction. The client draws a small dynamic mesh
// in world space with the same material and depth rules as its own gloves.
extern "C" __attribute__((visibility("default"))) int BMVRCuff62(
 const char *path,int hev,int side,unsigned mask,const float *world,int kind,BmvrMesh *out){
 if(!path || !*path || !world || !out || unsigned(hev)>1 || unsigned(side)>1 || unsigned(kind)>2 || !(mask&1))return 0;
 struct Cache {
  bool tried[2]{},ok[2]{};
  BmHands::ArmCaps arm;
  VrHandMeshAsset wrist;
  std::vector<BmvrVertex> positions[3];
 };
 static Cache cache[2][2];
 auto &s=cache[hev][side];
 const int arm=kind>0;
 if(!s.tried[arm]){
  s.tried[arm]=true;
  bmvr::basePath=path;
  auto variant=hev?BmHands::Variant::Hev:BmHands::Variant::Bare;
  if(arm)s.ok[1]=BmHands::GunArmCaps(variant,side,s.arm);
  else{
   if(!handCache[hev][side].tried){
    BmvrMesh scratch{};
    if(!BMVRHandV27(0,path,hev,side,0,0,&scratch,-1,0))return 0;
   }
   s.ok[0]=BmHands::GunCuffCap(variant,side,s.wrist);
  }
 }
 if(!s.ok[arm] || (arm && (mask&s.arm.usedMask)!=s.arm.usedMask))return 0;
 const auto &mesh=kind==1?s.arm.skin:kind==2?s.arm.cloth:s.wrist;
 if(!mesh.IsValid() || mesh.vertices.size()>32767 || mesh.indices.size()>65535 || mesh.indices.size()%3)return 0;
 auto &p=s.positions[kind];
 if(p.empty()){
  for(auto id:mesh.indices)if(id>=mesh.vertices.size())return 0;
  p.resize(mesh.vertices.size());
 }
 float pal[5][3][4]{};
 for(int j=0;j<5;j++)if(mask&(1u<<j)){
  memcpy(pal[j],world+12*j,sizeof(pal[j]));
  if(arm){
   float inv[3][4];memcpy(inv,s.arm.invBind[j],sizeof(inv));
   bmvr17::MulMatrix3x4(pal[j],inv,pal[j]);
  }
 }
 for(size_t i=0;i<mesh.vertices.size();i++){
  const auto &v=mesh.vertices[i];auto &dst=p[i];
  memcpy(dst.uv,v.uv,sizeof(dst.uv));memset(dst.p,0,sizeof(dst.p));
  for(int n=0;n<4;n++)if(v.weights[n]>0){
   auto j=v.joints[n];if(j>=5 || !(mask&(1u<<j)))return 0;
   for(int r=0;r<3;r++){
    const auto &m=pal[j][r];
    dst.p[r]+=v.weights[n]*(m[0]*v.position[0]+m[1]*v.position[1]+m[2]*v.position[2]+m[3]);
   }
  }
  for(int r=0;r<3;r++)if(!(fabsf(dst.p[r]-world[r*4+3])<24.f))return 0;
 }
 *out={p.data(),mesh.indices.data(),int(p.size()),int(mesh.indices.size())};
 return 1;
}
