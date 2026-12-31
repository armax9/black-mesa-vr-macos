// Native adapter for stable-26768221.12 vr_prop_grip_game.cpp.
// Source owns the model and bone palette. Give the worker immutable value copies.
#include <thread>
#include <condition_variable>
#include <memory>
#include <mutex>
#include "vr_prop_grip.h"
#include "vr_prop_touch.h"
#include "../../bms_osx/public/sourcevr/bmvr_hold35.h"
namespace Grip290 {
using namespace PropGrip;
using FingerFit::Mul;
        M34 Mirrored(M34 m)
        {
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 4; ++c)
                    if ((r == 1) != (c == 1))
                        m.m[r][c] = -m.m[r][c];
            return m;
        }

struct Glove {
    PropGrip::Hand hand;
    std::vector<M34> inverseBind;
    MagGrip mag;
};
struct Job {
    int side;
    int token,entity,serial,model;
    bool mirror;
    Grab grab;
    std::vector<V3> points;
    std::vector<int> triangles;
    std::shared_ptr<const Glove> glove;
};
struct Slot {
    std::shared_ptr<Job> key;
    std::shared_ptr<const PropTouch::Solid> solid;
    Hold hold;
    bool failed=false, complete=false;
    int revision=0;
};
class Service {
    std::mutex lock;
    std::condition_variable signal;
    bool quitting=false;
    Slot slots[2];
    std::shared_ptr<Job> pending[2];
    std::thread thread;
    void run(){
        int h=0;
        for(;;){
            std::shared_ptr<Job> j;
            {
                std::unique_lock<std::mutex> g(lock);
                signal.wait(g,[&]{return quitting || pending[0] || pending[1];});
                if(quitting)return;
                if(!pending[h])h^=1;
                j=std::move(pending[h]);h^=1;
            }
            auto send=[&](Hold answer,bool final){
                std::lock_guard<std::mutex> g(lock);
                auto &s=slots[j->side];
                if(s.key!=j)return;
                if(answer.ok){
                    if(j->mirror)answer.prop=Mirrored(answer.prop);
                    s.hold=answer;++s.revision;
                }
                s.complete=final;s.failed=final && !s.hold.ok;
            };
            auto mesh=std::make_shared<Mesh>();
            mesh->Build(j->points,j->triangles);
            Hold last;
            if(!mesh->Empty())Fit(j->glove->hand,*mesh,j->grab,last,[&](const Hold &h){send(h,false);});
            auto solid=PropTouch::MakeSolid(mesh,j->mirror);
            {
                std::lock_guard<std::mutex> g(lock);
                auto &s=slots[j->side];
                if(s.key!=j)continue;
                s.solid=std::move(solid);
            }
            send(last,true);
        }
    }
public:
    Service():thread([this]{run();}){}
    ~Service(){
        {std::lock_guard<std::mutex> g(lock);quitting=true;}
        signal.notify_all();thread.join();
    }
    void submit(int side,const std::shared_ptr<Job>& job){
        {std::lock_guard<std::mutex> g(lock);
         slots[side]={};slots[side].key=pending[side]=job;}
        signal.notify_one();
    }
    Slot read(int side){
        std::lock_guard<std::mutex> g(lock);
        return slots[side];
    }
};
static Service &jobs327(){static Service jobs;return jobs;}
std::shared_ptr<const PropTouch::Solid> solid327(int h,int token,int entity,int serial,int model,bool &waiting){
    waiting=false;
    const auto slot=jobs327().read(h);
    const auto &j=slot.key;
    if(!j || j->token!=token || j->entity!=entity || j->serial!=serial || j->model!=model)return {};
    waiting=!slot.complete && !slot.hold.ok;
    return slot.solid;
}
static std::shared_ptr<const Glove> make(int hev,int side){
    struct Cache {unsigned geometry=0;std::shared_ptr<Glove> glove;};
    static Cache cache[2][2];
    auto &c=cache[hev][side];
    if(c.geometry!=geometry43){
        auto &src=handCache[hev][side];
        if(!src.rig.valid || !src.rig.valveBiped || !src.asset.IsValid())return {};
        const auto &asset=src.asset;
        const auto &fingerJoint=src.rig.fingerJoint;
        const bool rightGlove=src.rig.rightHand;
        const M34 gloveToHand=ToFit(controllerWorld(side));
        auto g=std::make_shared<Glove>();
        std::vector<M34> bind;
        for (const VrHandMatrix4& m : asset.bindMatrices)
            bind.push_back(ToFit(m));
        for (const VrHandMatrix4& m : asset.inverseBindMatrices)
            g->inverseBind.push_back(ToFit(m));
        g->hand.Build(rightGlove, fingerJoint, asset.jointParents, bind, gloveToHand, static_cast<int>(asset.vertices.size()), [&](int i, V3& p, int& j) {
            const VrHandVertex& v = asset.vertices[static_cast<size_t>(i)];
            const int b = static_cast<int>(std::max_element(std::begin(v.weights), std::end(v.weights)) - std::begin(v.weights));
            p = { v.position[0], v.position[1], v.position[2] };
            j = v.joints[b];
        }, [&](int i, int* j, float* w) {
            const VrHandVertex& v = asset.vertices[static_cast<size_t>(i)];
            for (int q = 0; q < 4; ++q)
            {
                j[q] = v.joints[q];
                w[q] = v.weights[q];
            }
        });

        c.glove=g->hand.ok?g:nullptr;
        c.geometry=geometry43;
    }
    return c.glove;
}
static bool close(int side,bool carrying,const VrHandMeshAsset& asset,float seconds,
                  std::vector<VrHandMatrixRows3x4>& palette,const Slot& slot){
        struct Anim { float seconds = -1.f, share = 0.f, bend[5][3]{}, swing = 0.f, mag = 0.f; int baked = 1; unsigned id = 0; std::shared_ptr<const Glove> glove; };
        static Anim s_anim[2];   // glove pass only
        Anim& a = s_anim[side];
        // Between the grab and the answer the fingers are open round it: closed at once, they would be a fist in it.
        static const float kOpen[5][3] = { { 0.05f, 0.1f, 0.1f }, { 0.12f, 0.15f, 0.1f }, { 0.12f, 0.15f, 0.1f }, { 0.14f, 0.17f, 0.1f }, { 0.16f, 0.2f, 0.1f } };
        bool hold = false;
        int mag = 0;   // Hold::baked
        float bend[5][3], swing = 12.f;
        std::memcpy(bend, kOpen, sizeof(bend));
        if (carrying)
        {
            hold=slot.key && !slot.failed;
            if(hold){
                a.glove=slot.key->glove;
                if(slot.hold.ok){
                    mag=slot.hold.baked;
                    memcpy(bend,slot.hold.bend,sizeof(bend));
                    swing=slot.hold.swing;
                }
            }
        }
        const float dt = a.seconds < 0.f ? 0.f : seconds - a.seconds;
        a.seconds = seconds;
        if (dt < 0.f || dt > 0.5f)
            a.share = 0.f;
        if (!hold && a.share <= 0.f)
            return false;
        const float k = dt > 0.f && dt <= 0.5f ? 1.f - std::exp(-dt / 0.05f) : 0.f;
        if (hold && a.share <= 0.f)
        {
            std::memcpy(a.bend, bend, sizeof(bend));
            a.swing = swing;
            a.mag = mag ? 1.f : 0.f;
        }
        a.share += ((hold ? 1.f : 0.f) - a.share) * k;
        if (!hold && a.share < 0.01f)
            a.share = 0.f;
        if (mag)
            a.baked = mag;
        if (hold)
        {
            a.share = std::max(a.share, 0.02f);
            for (int f = 0; f < 5; ++f)
                for (int g = 0; g < 3; ++g)
                    a.bend[f][g] += (bend[f][g] - a.bend[f][g]) * k;
            a.swing += (swing - a.swing) * k;
            a.mag += ((mag ? 1.f : 0.f) - a.mag) * k;
        }
        if (a.share <= 0.f || !a.glove || a.glove->inverseBind.size() != asset.inverseBindMatrices.size() || palette.size() != a.glove->inverseBind.size())
            return false;
        const PropGrip::Hand& h = a.glove->hand;
        std::vector<M34> model(h.base.bind);   // wrist and palm stay as they are, in the glove's own space
        const M34 toGlove = FingerFit::Hand::Inverse(h.world);
        for (int f = 0; f < 5; ++f)
        {
            M34 m[3];
            h.Pose(f, M34{}, a.bend[f], f ? 0.f : a.swing, m);
            for (int g = 0; g < 3; ++g)
            {
                M34& o = model[static_cast<size_t>(h.base.joint[f][g])];
                o = Mul(toGlove, m[g]);
                for (int r = 0; r < 3; ++r)   // the inverse of a scaled pose
                    for (int c = 0; c < 4; ++c)
                        o.m[r][c] /= h.size * h.size;
            }
        }
        for (size_t j = 0; j < model.size(); ++j)
            model[j] = Mul(model[j], a.glove->inverseBind[j]);
        for (int q = 0; a.mag > 0.f && a.glove->mag.ok && q < 15; ++q)
        {
            M34& o = model[static_cast<size_t>(h.base.joint[q / 3][q % 3])];
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 4; ++c)
                    o.m[r][c] += (a.glove->mag.skin[a.baked - 1][q / 3][q % 3].m[r][c] - o.m[r][c]) * a.mag;
        }
        for (size_t j = 0; j < model.size(); ++j)
        {
            const M34& m = model[j];
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 4; ++c)
                {
                    float& v = palette[j].v[static_cast<size_t>(r * 4 + c)];
                    v += (m.m[r][c] - v) * a.share;
                }
        }
        return true;
}
struct Live {
    int token=0,entity=0,serial=0,model=0,suit=0,side=0,revision=0;
    unsigned geometry=0;
    int64_t stamp=0;
    M34 start;
    Eased ease;
};
static Live live[2];
static std::mutex resultLock;
static bmvr35::Fit result[2]{};
}
extern "C" __attribute__((visibility("default"))) int BMVRRead290(int side,const bmvr35::Reply *r,bmvr35::Fit* out){
    if(unsigned(side)>1 || !r || !r->token || !out)return 0;
    std::lock_guard<std::mutex> guard(Grip290::resultLock);
    const auto &x=Grip290::result[side];
    if(!x.good(r->token,r->entity,r->serial,r->model))return 0;
    *out=x;return 1;
}
extern "C" __attribute__((visibility("default"))) int BMVRProp290(int h,int hev,int side,int64_t stamp,
        const bmvr35::Reply* r,const bmvr104::Source *s,const float *palette,BmvrMesh *mesh){
    using namespace Grip290;
    if(unsigned(h)>1 || unsigned(hev)>1 || unsigned(side)>1 || !mesh || stamp<=0)return 0;
    auto &hand=handCache[hev][side];
    if(hand.asset.indices.data()!=mesh->indices || !mesh->indicesCount)return 0;
    auto &a=live[h];
    if((!r || !r->token) && !a.token)return 0;
    Service &service=jobs327();
    static int64_t epoch=stamp;
    const double now=1.+(stamp-epoch)*1e-9;
    if(!r || !r->token || r->hand!=h || !s){
        service.submit(h,nullptr);a={};
        std::lock_guard<std::mutex> g(resultLock);result[h]={};return 0;
    }
    if(a.token!=r->token || a.entity!=r->entity || a.serial!=r->serial || a.model!=r->model ||
       a.suit!=hev || a.side!=side || a.geometry!=geometry43 || a.stamp>stamp){
        auto glove=make(hev,side);
        const auto &m=s->shape;
        if(!glove || !m.v || !m.idx || m.n<=0 || m.n>65535 || m.ni<=0 || m.ni>600000 || m.ni%3)return 0;
        auto job=std::make_shared<Job>();
        job->token=r->token;job->entity=r->entity;job->serial=r->serial;job->model=r->model;
        job->side=h;job->mirror=h!=side;job->glove=glove;
        a={};a.token=r->token;a.entity=r->entity;a.serial=r->serial;a.model=r->model;
        a.suit=hev;a.side=side;a.geometry=geometry43;
        memcpy(a.start.m,r->raw,sizeof r->raw);
        job->grab.prop=job->mirror?Mirrored(a.start):a.start;
        // .12 vr_prop_grip_game.cpp. A prop_flare is a single model in
        // entity coordinates; mirror across Y leaves its fuse axis intact.
        if(r->flare){
            job->grab.up={0.f,0.f,1.f};
            job->grab.at={0.f,0.f,-1.5f};
        }
        job->points.reserve(m.n);
        for(int i=0;i<m.n;i++){
            const auto &p=m.v[i];
            V3 v{p.p[0],p.p[1],p.p[2]};
            if(palette && p.bone<s->bones){
                M34 bone;memcpy(bone.m,palette+12*p.bone,sizeof bone.m);
                v=bone.Point(v);
            }
            if(job->mirror)v.y=-v.y;
            job->points.push_back(v);
        }
        job->triangles.assign(m.idx,m.idx+m.ni);
        service.submit(h,job);
        std::lock_guard<std::mutex> g(resultLock);result[h]={};
    }
    a.stamp=stamp;
    const auto slot=service.read(h);
    if(slot.failed || !slot.key)return 0;
    if(slot.hold.ok && slot.revision!=a.revision){
        a.revision=slot.revision;
        a.ease.Add(slot.hold.prop,now);
    }
    if(a.ease.Any()){
        auto position=a.ease.At(a.start,now);
        std::lock_guard<std::mutex> g(resultLock);
        auto &x=result[h];x.id=a.token;x.entity=a.entity;x.serial=a.serial;x.model=a.model;
        memcpy(x.local,position.m,sizeof x.local);
    }
    static std::vector<VrHandMatrixRows3x4> adjusted[2];
    static std::vector<BmvrVertex> skinned[2];
    auto &vertices=skinned[h];vertices.resize(hand.vertices.size());
    auto &joints=adjusted[h];joints=hand.palette;
    if(!close(h,true,hand.asset,float(now),joints,slot) ||
       !skin289(hand.asset,joints,side,vertices))return 0;
    mesh->vertices=vertices.data();solved291[hev][side]=&joints;
    return slot.complete?3:slot.hold.ok?2:1;
}
