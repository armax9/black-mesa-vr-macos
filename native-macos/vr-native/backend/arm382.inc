// LoadModelWithClippedArms. Use the same clipper as the standalone gloves.
// Validate the three independently sized engine buffers before handing the
// upstream reader any relative pointers.
#include "vr_arm_clip.h"
#include <memory>
namespace arm382 {
struct Block {
    const uint8_t *p;
    int size;
    int field(int off)const{int n;memcpy(&n,p+off,4);return n;}
    int read(int off)const{
        int n=field(off);
        return n>size || n< -size ? -268435456:n;
    }
    bool range(int pos,int count,int stride)const{
        return pos>=0 && pos<=size && count>=0 && count<=(size-pos)/stride;
    }
    bool name(int offset)const{
        int pos=offset+read(offset);
        return range(pos,1,1) && memchr(p+pos,0,size-pos);
    }
};
// Source uploads every strip slot, even slots removed from the triangle
// list. A newly reused VVD vertex can have different skinning weights.
// Re-point only unused slots to a matching slot from this same strip group.
inline void unusedSlots(uint8_t *g,bmvr::ArmClipUndo &undo){
    auto field=[&](int at){int n;memcpy(&n,g+at,4);return n;};
    int count=field(0),n=field(8),stride=(g[24]&16)?11:9;
    if(count<=0 || count>65536 || !n || n>1000000 || field(16)!=1)return;
    auto slots=g+field(4),idx=g+field(12);
    std::vector<uint8_t> live(count);
    int first=-1;
    for(int i=0;i<n;++i){
        uint16_t k;memcpy(&k,idx+i*2,2);
        if(k>=count)return;
        if(first<0)first=k;
        live[k]=1;
    }
    for(int i=0;i<count;++i)if(!live[i])
        undo.Poke(slots+i*stride,slots+first*stride,stride);
}
static bool valid(Block m,Block v,Block x,std::vector<int> &groups){
    for(auto b:{m,v,x})if(!b.p || b.size<36 || b.size>128*1024*1024)return false;
    if(m.size<408 || v.size<64 || m.read(76)!=m.size)return false;
    int total=v.read(16),bones=m.read(156),parts=m.read(232),tex=m.read(204);
    if(total<1 || total>1000000 || !v.range(v.read(56),total,48) ||
       (v.read(60) && !v.range(v.read(60),total,16)) ||
       bones<1 || bones>256 || !m.range(m.read(160),bones,216) ||
       tex<0 || tex>4096 || !m.range(m.read(208),tex,64) ||
       parts<1 || parts>64 || !m.range(m.read(236),parts,16) || !x.range(x.read(32),parts,8))return false;
    for(int i=0;i<bones;i++)if(!m.name(m.read(160)+216*i))return false;
    for(int i=0;i<tex;i++)if(!m.name(m.read(208)+64*i))return false;
    int budget=65536;
    for(int i=0;i<parts;i++){
        int bp=m.read(236)+16*i,xp=x.read(32)+8*i,n=m.read(bp+4);
        if(n<1 || n>64 || !m.range(bp+m.read(bp+12),n,148) || !x.range(xp+x.read(xp+4),n,8))return false;
        for(int j=0;j<n;j++){
            int md=bp+m.read(bp+12)+148*j,xm=xp+x.read(xp+4)+8*j;
            int lod=xm+x.read(xm+4),nm=m.read(md+72);
            if(!nm)continue;
            if(nm>64 || !x.range(lod,1,12) || !x.range(lod+x.read(lod+4),nm,9) ||
               !m.range(md+m.read(md+76),nm,116))return false;
            for(int k=0;k<nm;k++){
                // vertexindex is a byte offset into the VVD, not into this MDL.
                int ms=md+m.read(md+76)+116*k,offset=m.field(md+84);
                if(offset<0 || offset%48 || offset>total*48)return false;
                int base=offset/48;
                if(m.read(ms+12)<0 || m.read(ms+12)>total-base ||
                   m.read(ms+8)<0 || m.read(ms+8)>total-base-m.read(ms+12))return false;
                int at=lod+x.read(lod+4)+k*9,ng=x.read(at);
                if(ng>64 || !x.range(at+x.read(at+4),ng,25) || (budget-=ng+1)<0)return false;
                for(int l=0;l<ng;l++){
                    int g=at+x.read(at+4)+l*25;
                    groups.push_back(g);
                    if(!x.range(g+x.read(g+4),x.read(g),(x.p[g+24]&16)?11:9) ||
                       !x.range(g+x.read(g+12),x.read(g+8),2) || x.read(g+8)%3 ||
                       !x.range(g+x.read(g+20),x.read(g+16),27))return false;
                }
            }
        }
    }
    return true;
}
}
extern "C" __attribute__((visibility("default"))) void *BMVRArm382(
    const uint8_t *m,int nm,uint8_t *v,int nv,uint8_t *x,int nx,void *restore){
    if(restore){
        std::unique_ptr<bmvr::ArmClipUndo> undo(static_cast<bmvr::ArmClipUndo*>(restore));
        undo->Restore();return nullptr;
    }
    std::vector<int> groups;
    if(!arm382::valid({m,nm},{v,nv},{x,nx},groups))return nullptr;
    std::unique_ptr<bmvr::ArmClipUndo> undo(new bmvr::ArmClipUndo);
    auto r=bmvr::ClipViewmodelArms(m,v,x,bmvr::g_ArmClipCuff,*undo);
    if(!r.arms || r.uncapped || r.why){undo->Restore();return nullptr;}
    for(int g:groups)arm382::unusedSlots(x+g,*undo);
    return undo.release();
}
