// vr_finger_touch_game.cpp, .12. Both traces and pose generation run on
// Source's client thread here. Keep one contact sample per display time.
namespace Surface291 {
using namespace FingerTouch;
using Trace=int(*)(void*,const float*,const float*,const float*,float*,float*,float*);
struct State {
    std::shared_ptr<const Grip290::Glove> glove;
    bool mirror=false,moving=false;
    int64_t last=0,stamp=0;
    float want[5]{};
    unsigned stiff=0;
    M34 at;
    Reach reach;
    Pose pose;
    Ease ease;
    HandRig rig;
    std::vector<VrHandMatrixRows3x4> palette;
    std::vector<BmvrVertex> vertices;
};
static State cache[2];
static Pose solve(State &s, const float *want, const float *prev,unsigned stiff,const M34 &m,Trace trace,void *user){
    auto &r=s.reach;
    V3 lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
    for(int i=0;i<8;i++){
        V3 q=m.Point({i&1?r.hi.x:r.lo.x,i&2?r.hi.y:r.lo.y,i&4?r.hi.z:r.lo.z});
        lo={std::min(q.x,lo.x),std::min(q.y,lo.y),std::min(q.z,lo.z)};
        hi={std::max(q.x,hi.x),std::max(q.y,hi.y),std::max(q.z,hi.z)};
    }
    auto meets=[&](V3 a,V3 b){
        V3 c=(a+b)*.5f,e=(b-a)*.5f;
        return trace(user,&c.x,&c.x,&e.x,nullptr,nullptr,nullptr)!=0;
    };
    s.moving=false;
    auto sweep=[&](V3 a,V3 b,float half,Hit &hit){
        V3 e{half,half,half};
        float kg=-1;
        int flags=trace(user,&a.x,&b.x,&e.x,&hit.at.x,&hit.n.x,&kg);
        if(!flags)return false;
        hit.inside=(flags&2) || Len(hit.n)<.5f;
        s.moving |= (flags&4)!=0;
        if(kg>=0){
            s.moving=true;
            hit.fold=std::clamp(.15f+(kg-2.f)*(kFoldMost-.15f)/18.f,.15f,kFoldMost);
        }
        return true;
    };
    if(meets(lo,hi))return Settle(r,want,prev,stiff,m,sweep,meets);
    Pose clear{};
    memcpy(clear.curl,want,sizeof clear.curl);memcpy(clear.side,want,sizeof clear.side);
    return clear;
}
}
extern "C" __attribute__((visibility("default"))) int BMVRSurface291(int h,int hev,int side,int64_t stamp,
        const float *transform,Surface291::Trace trace,void *user,BmvrMesh *mesh,float *push){
    using namespace Surface291;
    if(unsigned(side)>1 || unsigned(h)>1 || unsigned(hev)>1 || !mesh || !transform || !trace || !push || stamp<=0)return 0;
    const auto &hand=handCache[hev][side];
    if(hand.pose!=0 || mesh->indices!=hand.asset.indices.data())return 0;
    auto glove=Grip290::make(hev,side);
    if(!glove)return 0;
    auto &s=cache[h];
    if(s.glove!=glove || s.mirror!=(h!=side)){
        s=State{};s.mirror=h!=side;s.glove=glove;
        s.reach.Build(glove->hand,s.mirror);
    }
    if(!s.reach.ok)return 0;
    if(s.stamp!=stamp){
        auto &r=s.reach;
        vr::VRSkeletalSummaryData_t summary{};
        auto &want=summary.flFingerCurl;
        memcpy(want,hand.rig.lastCurl,sizeof want);
        bool recent=s.stamp && stamp>s.stamp && stamp-s.stamp<250000000LL;
        const float *prev=recent?s.pose.side:want;
        unsigned stiff=(want[1]<.3f && want[2]>.6f)?2u:0u;
        for(int i=0;i<5;i++)if(want[i]>=.8f && prev[i]>=.8f)stiff|=1u<<i;
        M34 m;memcpy(m.m,transform,sizeof m.m);
        bool same=recent && !s.moving && stiff==s.stiff && stamp-s.last<100000000LL;
        for(int i=0;i<5 && same;i++)same=fabsf(s.want[i]-want[i])<.005f;
        for(const auto &q:{r.lo,r.hi,V3{}})same=same && Len(m.Point(q)-s.at.Point(q))<.03f;
        if(!same){
            s.pose=solve(s,want,prev,stiff,m,trace,user);
            s.at=m;s.stiff=stiff;s.last=stamp;memcpy(s.want,want,sizeof want);
        }
        static const int64_t epoch=stamp;
        float seconds=float((stamp-epoch)*1.e-9);
        if(!recent)s.ease={};
        s.ease.Step(want,s.pose.curl,seconds);
        for(int i=0;i<5;i++)want[i]=std::clamp(want[i]+s.ease.off[i],kOpen,kFist);
        if(!BuildSummaryCurlPalette(hand.asset,s.rig,summary,s.palette,0,0,0,0,0,0,&r.rest,1.f))return 0;
        s.vertices.resize(hand.vertices.size());
        if(!skin289(hand.asset,s.palette,side,s.vertices))return 0;
        s.stamp=stamp;
    }
    const auto q=s.pose.push;const float len=Len(q),scale=len>3.f?3.f/len:1.f;
    push[0]=q.x*scale;push[1]=q.y*scale;push[2]=q.z*scale;
    mesh->vertices=s.vertices.data();solved291[hev][side]=&s.palette;
    return 1+int(s.pose.touch);
}

// Read only the solution for this hand and this exact rendered frame.
extern "C" __attribute__((visibility("default"))) unsigned BMVRStiff326(int h,int64_t t){
    if(unsigned(h)>1 || !t)return 31;
    const auto &s=Surface291::cache[h];
    return s.stamp==t ? s.stiff:31u;
}
