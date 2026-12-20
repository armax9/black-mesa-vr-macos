#include <chrono>
namespace {
#include "glove_wrap26.inc"
}
// The skin cache holds controller-local points, including the glove correction.
// Compute joint positions in Source world space, then return the composed
// transform for the mesh and wrist HUD together. Never modify the cache.
extern "C" __attribute__((visibility("default"))) int BMVRWrapV27(int hev,int side,
    const float *palm,const float *target,const float *axis,const float *wheel,
    int fresh,float *result,float roll,float tilt,float knuckles,float wrist){
    if(unsigned(side)>1 || unsigned(hev)>1 || !palm || !target || !axis || !result)return 0;
    auto &hand=handCache[hev][side];
    if(hand.vertices.empty() || hand.palette.empty() || hand.pose!=3)return 0;
    VrHandMatrix4 basis=VrHandMath::Identity();
    for(int i=0;i<3;i++)for(int j=0;j<4;j++)VrHandMath::Set(basis,i,j,palm[4*i+j]);
    auto world=VrHandMath::Multiply(basis,controllerWorld(side));
    Vector p(target[0],target[1],target[2]),dir(axis[0],axis[1],axis[2]),n(0,0,0);
    if(!(VectorNormalize(dir)>.01f))return 0;
    if(wheel){n=Vector(wheel[0],wheel[1],wheel[2]);VectorNormalize(n);}
    VrGloveRungXform xf{};
    WrapGloveOnRung(hand.asset,hand.palette,world,side!=0,p,dir,wheel!=nullptr,roll,tilt,xf,n,knuckles,wrist,fresh!=0);
    if(!xf.valid)return 0;
    for(int j=0;j<4;j++){
        Vector q(palm[j],palm[4+j],palm[8+j]);
        q=j==3?xf.Point(q):xf.Dir(q);
        if(!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z))return 0;
        result[j]=q.x;result[j+4]=q.y;result[j+8]=q.z;
    }
    return 1;
}

extern "C" __attribute__((visibility("default"))) int BMVRWrapV26(int hev,int side,
    const float *palm,const float *target,const float *axis,const float *wheel,
    int fresh,float *result){
    return BMVRWrapV27(hev,side,palm,target,axis,wheel,fresh,result,0,0,0,0);
}
