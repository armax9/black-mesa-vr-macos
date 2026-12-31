#include "../../bms_osx/public/sourcevr/bmvr_surface166.h"
// Query while the selected hand's current palette is still live. The indices
// identify the source even when the grip transition owns a vertex copy.
extern "C" __attribute__((visibility("default"))) int BMVRGloveSkin166(
 int hev,int side,const BmvrMesh *mesh,bmvr166::Skin *skin,bmvr166::Vertex *out){
 if(unsigned(hev)>1||unsigned(side)>1||!mesh||!skin||!out)return 0;
 auto *source=&handCache[hev][side];
 if(side && mesh->indices==handCache[hev][0].asset.indices.data())source=&handCache[hev][0];
 const auto &asset=source->asset;
 bool mirror=source!=&handCache[hev][side];
 if(!mesh->indices || !mesh->vertices || mesh->indices!=asset.indices.data() || mesh->count<=0 ||
    size_t(mesh->count)!=asset.vertices.size()||size_t(mesh->indicesCount)!=asset.indices.size())return 0;
 const auto &tex=asset.baseColorTextureBytes;
 if(!bmvr166::parse(*skin,tex.data(),tex.size(),geometry43))return 0;
 const auto *custom=solved291[hev][mirror?0:side];
 const auto &palette=(custom && custom->size()==source->palette.size())?*custom:source->palette;
 auto world=controllerWorld(mirror?0:side);
 for(int i=0;i<mesh->count;i++){
  out[i].pad=mirror?2:1;
  const auto &v=asset.vertices[i];
  float n[3]={};
  for(int j=0;j<4;++j)if(v.weights[j]>0){
   if(v.joints[j]>=source->palette.size())return 0;
   const auto &m=palette[v.joints[j]].v;
   for(int k=0;k<3;k++){
    const float *row=&m[4*k];
    n[k]+=v.weights[j]*(row[0]*v.normal[0]+row[1]*v.normal[1]+row[2]*v.normal[2]);
   }
  }
  for(int k=0;k<3;k++){
   float x=world.m[k]*n[0]+world.m[k+4]*n[1]+world.m[k+8]*n[2];
   if(!std::isfinite(x))return 0;
   out[i].n[k]=mirror&&k==1?-x:x;
  }
 }
 return 1;
}
