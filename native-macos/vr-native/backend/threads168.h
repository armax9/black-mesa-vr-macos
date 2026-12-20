#pragma once
#include <mach/mach.h>
#include <pthread.h>
#include <dispatch/dispatch.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>
namespace bmvr168 {
// bmvr_prof.cpp ReportThreadCpu. Read only the current process. The render
// thread enqueues a sample per reporting interval and never waits on Mach.
struct Reading { uint64_t id,us; };
using Readings=std::vector<Reading>;
struct Batch {
    uint64_t epoch,frame,render;
    double when;
};
struct OwnedThreads {
    thread_act_array_t ptr=nullptr;
    mach_msg_type_number_t count=0;
    OwnedThreads()=default;
    OwnedThreads(const OwnedThreads&)=delete;
    ~OwnedThreads(){
        if(!ptr)return;
        for(unsigned i=0;i<count;i++)if(MACH_PORT_VALID(ptr[i]))
            mach_port_deallocate(mach_task_self(),ptr[i]);
        vm_deallocate(mach_task_self(),reinterpret_cast<vm_address_t>(ptr),count*sizeof(*ptr));
    }
};
inline uint64_t micros(time_value_t t){return uint64_t(t.seconds)*1000000+t.microseconds;}
inline Readings read(){
    OwnedThreads list;
    Readings out;
    if(task_threads(mach_task_self(),&list.ptr,&list.count)!=KERN_SUCCESS)return out;
    out.reserve(list.count);
    for(unsigned i=0;i<list.count;i++){
        thread_identifier_info_data_t ident{};
        thread_basic_info_data_t times{};
        mach_msg_type_number_t len=THREAD_IDENTIFIER_INFO_COUNT;
        if(thread_info(list.ptr[i],THREAD_IDENTIFIER_INFO,(thread_info_t)&ident,&len)!=KERN_SUCCESS)continue;
        len=THREAD_BASIC_INFO_COUNT;
        if(thread_info(list.ptr[i],THREAD_BASIC_INFO,(thread_info_t)&times,&len)!=KERN_SUCCESS ||
           (times.flags&TH_FLAGS_IDLE))continue;
        out.push_back({ident.thread_id,micros(times.user_time)+micros(times.system_time)});
    }
    return out;
}
struct Report {
    Readings busy;
    uint64_t total=0,frames=0;
    double elapsed=0;
    double perFrame(uint64_t us)const{return frames?double(us)/frames/1000.:0;}
};
struct Counter {
    Readings last;
    Batch previous{};
    Report step(Batch b,Readings now){
        Report r;
        if(b.epoch==previous.epoch && previous.epoch && b.frame>previous.frame &&
           b.when>previous.when && !last.empty() && !now.empty()){
            r.frames=b.frame-previous.frame;
            r.elapsed=b.when-previous.when;
            for(const auto &item:now){
                auto p=std::find_if(last.begin(),last.end(),[&](Reading x){return x.id==item.id;});
                if(p==last.end()||p->us>=item.us)continue;
                r.total+=item.us-p->us;
                r.busy.push_back({item.id,item.us-p->us});
            }
            std::sort(r.busy.begin(),r.busy.end(),[](Reading x,Reading y){
                return x.us!=y.us?x.us>y.us:x.id<y.id;
            });
            if(r.busy.size()>10)r.busy.resize(10);
        }
        last.swap(now);previous=b;
        return r;
    }
};
static std::atomic<bool> pending{false};
static std::atomic<uint64_t> epoch{0};
static uint64_t frames=0;
static dispatch_queue_t queue(){
    static auto q=dispatch_queue_create("bmvr.thread-cpu",DISPATCH_QUEUE_SERIAL);
    return q;
}
static void work(void *arg){
    std::unique_ptr<Batch> b(static_cast<Batch*>(arg));
    static Counter counter;
    const double sampled=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    // Reject delayed samples rather than attributing other frames to this interval.
    if(epoch.load()==b->epoch && sampled>=b->when && sampled-b->when<0.010){
        b->when=sampled;
        auto r=counter.step(*b,read());
        if(r.frames && !r.busy.empty() && epoch.load()==b->epoch){
            char line[768];
            int len=snprintf(line,sizeof line,"[BMVR CPU] %llu frames, wall %.2f ms/frame, sampled threads %.2f ms/frame",
                (unsigned long long)r.frames,1000*r.elapsed/r.frames,r.perFrame(r.total));
            for(auto &t:r.busy){
                if(len<0||size_t(len)>=sizeof line)break;
                len+=snprintf(line+len,sizeof(line)-len," %llu%s=%.2f",(unsigned long long)t.id,
                    t.id==b->render?"/render":"",r.perFrame(t.us));
            }
            fprintf(stderr,"%s\n",line);
        }
    }
    pending.store(false);
}
static void request(double now){
    if(pending.exchange(true))return;
    uint64_t tid=0;pthread_threadid_np(nullptr,&tid);
    dispatch_async_f(queue(),new Batch{epoch.load(),frames,tid,now},work);
}
static void start(double now){
    ++epoch;frames=0;request(now);
}
static void stop(bool drain){
    ++epoch;frames=0;
    if(drain&&pending.load())dispatch_sync_f(queue(),nullptr,[](void*){});
}
}
