#include "../../bms_osx/public/sourcevr/bmvr_hands17.h"
#include <chrono>
#include "vr_mag_palm.h"
namespace {
#include "glove_wrap26.inc"
#include "glove_fit289.inc"
}
// The skin cache holds controller-local points, including the glove correction.
// Compute joint positions in Source world space, then return the composed
// transform for the mesh and wrist HUD together. Never modify the cache.
extern "C" __attribute__((visibility("default"))) int BMVRFitV289(int hev,int side,
    const float *palm,const float *target,const float *axis,const float *wheel,
    int fresh,float *result,float roll,float tilt,float knuckles,float wrist,const BmvrFit289 *fit,int64_t stamp,BmvrMesh *mesh){
    if(unsigned(side)>1 || unsigned(hev)>1 || !palm || !target || !axis || !result)return 0;
    auto &hand=handCache[hev][side];
    if(hand.vertices.empty() || hand.palette.empty() || hand.pose!=3)return 0;
    VrHandMatrix4 basis=VrHandMath::Identity();
    for(int i=0;i<3;i++)for(int j=0;j<4;j++)VrHandMath::Set(basis,i,j,palm[4*i+j]);
    auto world=VrHandMath::Multiply(basis,controllerWorld(side));
    Vector p(target[0],target[1],target[2]),dir(axis[0],axis[1],axis[2]),n(0,0,0);
    if(!(VectorNormalize(dir)>.01f))return 0;
    // A non-null zero axis means a lever. SDK VectorNormalize replaces
    // zero with +Z, which would lock the fist to a fictitious wheel.
    if(wheel){
        n=Vector(wheel[0],wheel[1],wheel[2]);
        if(!(VectorNormalize(n)>.01f))n=Vector(0,0,0);
    }
    VrGloveRungXform xf{};
    const auto free=world;
    Vector face[2]{};
    if(fit && (fit->flags&2))for(int j=0;j<2;j++)face[j]=Vector(fit->leaf[3*j],fit->leaf[3*j+1],fit->leaf[3*j+2]);
    WrapGloveOnRung(hand.asset,hand.palette,world,side!=0,p,dir,wheel!=nullptr,roll,tilt,xf,n,knuckles,wrist,fresh!=0,fit && (fit->flags&4),fit && (fit->flags&2)?face:nullptr);
    if(!xf.valid)return 0;
    bool fitted=false;
    auto &state=g_GloveFit[side];
    if(fresh || !fit || !(fit->flags&1))state.held=false;
    if(fit && (fit->flags&1) && mesh && mesh->indices==hand.asset.indices.data() &&
        unsigned(fit->section)<FingerFit::kSectionCount && hand.rig.valid && hand.rig.valveBiped){
        FingerFit::Handle hd{};
        auto vec=[](const float *a){return FingerFit::V3{a[0],a[1],a[2]};};
        hd.o=vec(fit->o);hd.ex=vec(fit->x);hd.ey=vec(fit->y);hd.ez=FingerFit::Cross(hd.ex,hd.ey);
        hd.sx=fit->sx;hd.sy=fit->sy;hd.ring=fit->ring;hd.section=fit->section;
        if(FingerFit::Len(hd.ez)>.99f && fabsf(hd.sx)>.01f && hd.sy>.01f){
            if(fit->stand!=0)FingerFit::AddStand(hd,fit->stand);
            static int64_t epoch=stamp;
            static std::vector<VrHandMatrixRows3x4> adjusted[2];
            static std::vector<BmvrVertex> skinned[2];
            auto &palette=adjusted[side];palette=hand.palette;
            FitGloveToHandle(hand.asset,hand.rig,hd,hd.section==FingerFit::kWheelRim,free,world,palette,xf,float(double(stamp-epoch)*1e-9));
            if(state.held){
                auto &vertices=skinned[side];
                vertices.resize(hand.vertices.size());
                if(!skin289(hand.asset,palette,side,vertices))return 0;
                mesh->vertices=vertices.data();solved291[hev][side]=&palette;fitted=true;
            }
        }
    }
    for(int j=0;j<4;j++){
        Vector q(palm[j],palm[4+j],palm[8+j]);
        q=j==3?xf.Point(q):xf.Dir(q);
        if(!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z))return 0;
        result[j]=q.x;result[j+4]=q.y;result[j+8]=q.z;
    }
    return fitted?2:1;
}
extern "C" __attribute__((visibility("default"))) int BMVRWrapV27(int hev,int side,
    const float *palm,const float *target,const float *axis,const float *wheel,
    int fresh,float *result,float roll,float tilt,float knuckles,float wrist){
    return BMVRFitV289(hev,side,palm,target,axis,wheel,fresh,result,roll,tilt,knuckles,wrist,nullptr,0,nullptr);
}

extern "C" __attribute__((visibility("default"))) int BMVRWrapV26(int hev,int side,
    const float *palm,const float *target,const float *axis,const float *wheel,
    int fresh,float *result){
    return BMVRWrapV27(hev,side,palm,target,axis,wheel,fresh,result,0,0,0,0);
}
