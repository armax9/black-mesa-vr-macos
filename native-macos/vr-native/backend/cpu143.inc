#pragma once
// bmvr_sampler.cpp, CpuSampleRun. Native Source runs the stereo game and
// render callbacks synchronously. Restrict sampling to the requesting thread.
// Stack walk follows SampleMainThread_OSX in engine/cmd.cpp.
#include <mach/mach.h>
#include <pthread.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <atomic>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>
namespace bmvr143 {
using Clock=std::chrono::steady_clock;
struct Sample{
    int n=0;
    uintptr_t pc[26]{};
    bool waiting=false;
};
struct Target{
    thread_act_t thread;
    uintptr_t low,high;
    uint64_t id;
    int ms;
    std::string root;
    ~Target(){if(thread!=MACH_PORT_NULL)mach_port_deallocate(mach_task_self(),thread);}
};
static std::atomic<int> state{0};
static std::atomic<bool> stop{false};
static dispatch_queue_t queue(){
    static dispatch_queue_t q=dispatch_queue_create("bmvr.cpu143",DISPATCH_QUEUE_SERIAL);
    return q;
}
static bool capture(const Target &t,Sample &s){
    thread_basic_info_data_t info{};
    mach_msg_type_number_t len=THREAD_BASIC_INFO_COUNT;
    if(thread_info(t.thread,THREAD_BASIC_INFO,(thread_info_t)&info,&len)!=KERN_SUCCESS)return false;
    s.waiting=info.run_state==TH_STATE_WAITING;
    // No dladdr, logging, heap
    // allocations or other operations that can block in the critical section.
#if defined(__arm64__)
    arm_thread_state64_t st{};
    mach_msg_type_number_t count=ARM_THREAD_STATE64_COUNT;
    constexpr int flavor=ARM_THREAD_STATE64;
#else
    x86_thread_state64_t st{};
    mach_msg_type_number_t count=x86_THREAD_STATE64_COUNT;
    constexpr int flavor=x86_THREAD_STATE64;
#endif
    if(thread_suspend(t.thread)!=KERN_SUCCESS)return false;
    if(thread_get_state(t.thread,flavor,(thread_state_t)&st,&count)==KERN_SUCCESS){
#if defined(__arm64__)
        s.pc[s.n++]=arm_thread_state64_get_pc(st);
        auto link=arm_thread_state64_get_lr(st);
        if(link)s.pc[s.n++]=link;
        uintptr_t fp=arm_thread_state64_get_fp(st);
#else
        s.pc[s.n++]=st.__rip;
        uintptr_t fp=st.__rbp;
#endif
        while(s.n<26 && fp>=t.low && fp<=t.high-16 && !(fp&7)){
            auto *p=reinterpret_cast<const uintptr_t*>(fp);
            uintptr_t ret=p[1]&0x0000ffffffffffffull;
            if(!ret)break;
            if(s.pc[s.n-1]!=ret)s.pc[s.n++]=ret;
            if(p[0]<=fp)break;
            fp=p[0];
        }
    }
    const auto rc=thread_resume(t.thread);
    return rc==KERN_SUCCESS && s.n>0;
}
struct Location{
    std::string image="?",symbol="?";
    uintptr_t offset=0;
    bool system=true;
};
static Location resolve(uintptr_t pc){
    Dl_info info{};Location x;
    if(!pc || !dladdr((const void*)pc,&info) || !info.dli_fname)return x;
    auto *path=info.dli_fname;
    auto *slash=strrchr(path,'/');
    x.image=slash?slash+1:path;
    if(info.dli_sname)x.symbol=std::string(info.dli_sname,0,180);
    x.offset=pc-(uintptr_t)info.dli_fbase;
    x.system=!strncmp(path,"/System/",8)||!strncmp(path,"/usr/lib/",9);
    return x;
}
using Counts=std::map<std::string,int>;
static void top(FILE *f,const char *label,const Counts &counts,size_t n){
    std::vector<std::pair<int,std::string>> ranked;
    for(const auto &row:counts)ranked.emplace_back(row.second,row.first);
    std::sort(ranked.rbegin(),ranked.rend());
    for(size_t i=0;i<ranked.size() && i<40;i++)
        fprintf(f,"%s %d %.2f%% %s\n",label,ranked[i].first,ranked[i].first*100./n,ranked[i].second.c_str());
}
static std::string display(const Location &loc,bool bucket){
    char offset[40];
    snprintf(offset,sizeof(offset),"+0x%llx ",(unsigned long long)(bucket?(loc.offset&~uintptr_t(15)):loc.offset));
    return loc.image+offset+loc.symbol;
}
static bool report(const Target &t,const std::vector<Sample>& data,int elapsed,int misses){
    if(data.empty())return false;
    Counts mods,leaf,incl,from,wait;
    int waiting=0;
    std::map<uintptr_t,Location> cache;
    auto get=[&](uintptr_t pc)->const Location&{
        auto it=cache.find(pc);
        if(it==cache.end())it=cache.emplace(pc,resolve(pc)).first;
        return it->second;
    };
    for(const auto &s:data){
        const auto &where=get(s.pc[0]);
        std::string key=display(where,true);
        ++mods[where.image];++leaf[key];
        if(s.waiting){++wait[key];waiting++;}
        int depth=0;
        for(int i=1;i<s.n;i++){
            if(!s.pc[i] || std::find(s.pc+1,s.pc+i,s.pc[i])!=s.pc+i)continue;
            const auto &loc=get(s.pc[i]-1);
            ++incl[display(loc,false)];
            if(where.system && !loc.system && depth<2){key+=" <- "+display(loc,false);depth++;}
        }
        if(where.system)++from[key];
    }
    mkdir(t.root.c_str(),0700);
    std::string path=t.root+"/cpu-"+std::to_string(Clock::now().time_since_epoch().count())+".log";
    int fd=open(path.c_str(),O_WRONLY|O_EXCL|O_CREAT,0600);
    if(fd<0)return false;
    FILE *f=fdopen(fd,"wb");
    if(!f){close(fd);unlink(path.c_str());return false;}
    fprintf(f,"game/render thread %llu, requested %d ms, elapsed %d ms, samples %zu, waiting %d, missed %d\n",
            (unsigned long long)t.id,t.ms,elapsed,data.size(),waiting,misses);
    fputs("Wall samples including waits. Caller percentages may overlap. Offsets relative to loaded images.\n",f);
    top(f,"module",mods,data.size());top(f,"leaf",leaf,data.size());top(f,"waiting",wait,data.size());
    top(f,"syscaller",from,data.size());top(f,"inclusive",incl,data.size());
    bool ok=!ferror(f);ok=fclose(f)==0&&ok;
    if(!ok)unlink(path.c_str());
    return ok;
}
static void run(void *ctx){
    std::unique_ptr<Target> t(static_cast<Target*>(ctx));
    std::vector<Sample> samples;samples.reserve(t->ms/4+2);
    int misses=0;
    auto start=Clock::now(),end=start+std::chrono::milliseconds(t->ms);
    while(!stop.load() && Clock::now()<end){
        Sample s{};
        if(capture(*t,s))samples.push_back(s);
        else if(++misses>=16)break;
        usleep(4000);
    }
    int elapsed=int(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count());
    state=2;
    state=report(*t,samples,elapsed,misses)?3:-1;
}
static int command(int ms){
    if(ms<=0){if(ms<0)stop=true;return state.load();}
    if(ms>120000)return -1;
    auto *path=getenv("BMVR_CAPTURE_PATH");
    if(!path||!*path)return -1;
    int old=state.load();
    do{if(old==1 || old==2)return old;}while(!state.compare_exchange_weak(old,1));
    auto *t=new Target{};
    auto self=pthread_self();
    t->high=(uintptr_t)pthread_get_stackaddr_np(self);
    t->low=t->high-pthread_get_stacksize_np(self);
    t->thread=mach_thread_self();pthread_threadid_np(self,&t->id);
    t->ms=ms;t->root=path;
    stop=false;
    dispatch_async_f(queue(),t,run);
    return 1;
}
static void shutdown(){
    stop=true;
    dispatch_sync_f(queue(),nullptr,[](void*){});
}
}
extern "C" __attribute__((visibility("default"))) int BMVRCpu143(int ms){return bmvr143::command(ms);}
