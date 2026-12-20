#pragma once
#include "native_api.h"
// OpenXR poses use metres, right/up/back. Source uses inches, forward/left/up.
inline void BmvrSourceMatrix(const BmvrPose& p,float out[16]){
 const float x=p.q[0],y=p.q[1],z=p.q[2],w=p.q[3];
 const float r[3][3]={{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)},{2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)},{2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)}};
 const float b[3][3]={{0,0,-1},{-1,0,0},{0,1,0}};
 for(int i=0;i<16;++i)out[i]=0;out[15]=1;
 for(int i=0;i<3;++i){for(int j=0;j<3;++j)for(int a=0;a<3;++a)for(int c=0;c<3;++c)out[i*4+j]+=b[i][a]*r[a][c]*b[j][c];for(int a=0;a<3;++a)out[i*4+3]+=b[i][a]*p.p[a]*39.3700787f;}
}
inline BmvrPose BmvrRelativePose(const BmvrPose& world,const BmvrPose& head){
 BmvrPose p=world;const float x=world.p[0]-head.p[0],y=world.p[1]-head.p[1],z=world.p[2]-head.p[2];
 const float ix=-head.q[0],iy=-head.q[1],iz=-head.q[2],w=head.q[3];
 const float tx=2*(iy*z-iz*y),ty=2*(iz*x-ix*z),tz=2*(ix*y-iy*x);
 p.p[0]=x+w*tx+iy*tz-iz*ty;p.p[1]=y+w*ty+iz*tx-ix*tz;p.p[2]=z+w*tz+ix*ty-iy*tx;
 p.q[0]=w*world.q[0]+ix*world.q[3]+iy*world.q[2]-iz*world.q[1];p.q[1]=w*world.q[1]-ix*world.q[2]+iy*world.q[3]+iz*world.q[0];p.q[2]=w*world.q[2]+ix*world.q[1]-iy*world.q[0]+iz*world.q[3];p.q[3]=w*world.q[3]-ix*world.q[0]-iy*world.q[1]-iz*world.q[2];return p;
}
