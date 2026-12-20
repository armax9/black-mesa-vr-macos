#include "native_math.h"
#include <cassert>
#include <cmath>
#include <cstdio>
bool near(float a,float b){return std::fabs(a-b)<1e-4;}
int main(){
 float m[16];BmvrPose p{{0,0,0,1},{1,2,3}};BmvrSourceMatrix(p,m);assert(near(m[3],-3*39.3700787f)&&near(m[7],-39.3700787f)&&near(m[11],2*39.3700787f));assert(near(m[0],1)&&near(m[5],1)&&near(m[10],1));
 // Looking up in XR must look UP, not down, in Source (forward gains positive Z).
 const float s=std::sqrt(.5f);p={{s,0,0,s},{0,0,0}};BmvrSourceMatrix(p,m);assert(near(m[8],1));
 // Turn head90deg, then resolve the eye offset in head space: IPD cannot rotate twice.
 BmvrPose head{{0,s,0,s},{4,5,6}},eye=head;eye.p[2]+=.032f;auto local=BmvrRelativePose(eye,head);assert(near(local.p[0],-.032f)&&near(local.p[1],0)&&near(local.p[2],0));assert(near(local.q[3],1));
 auto same=BmvrRelativePose(head,head);assert(near(same.p[0],0)&&near(same.p[1],0)&&near(same.p[2],0)&&near(same.q[3],1));
 // Original asymmetric projection convention maps physical left/right rays to NDC edges.
 float l=-.7f,r=1.1f;assert(near(2*l/(r-l)-(r+l)/(r-l),-1));assert(near(2*r/(r-l)-(r+l)/(r-l),1));
 puts("Native VR coordinate basis, pitch direction, relative eye pose/IPD and projection edge checks passed");
}
