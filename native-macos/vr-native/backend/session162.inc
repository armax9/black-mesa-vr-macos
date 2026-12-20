#pragma once
// Original session::Line serializer, plus the 10 s windows from
// bmvr_sampler.cpp. The game and Metal callbacks share a render thread.
// Only the serial writer touches the file. No disk waits on a frame.
#include "../../references/black-mesa-vr/src/bmvr_session_log.h"
#include <dispatch/dispatch.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#include <atomic>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
namespace bmvr162 {
using bmvr::session::Line;
static dispatch_queue_t writer(){
    static auto q=dispatch_queue_create("bmvr.session162",DISPATCH_QUEUE_SERIAL);
    return q;
}
static FILE *record=nullptr;
static bool enabled=false,opened=false;
static unsigned family=0;
static std::atomic<unsigned> errors{0};
static int gameplay=-1;
static char level[128]{};
struct Pending {
    std::mutex guard;
    std::atomic<bool> changed{false};
    int playing=-1;
    char name[128]{};
};
static Pending pending;
// Input and XR callbacks may be driven on separate threads. Only the XR
// side owns window state. The lock is used on level transitions alone.
static void consumeLevel();

static void closeFile(void*){
    if(record)fclose(record);
    record=nullptr;
}
static void openFile(void* arg){
    std::unique_ptr<std::string> dir(static_cast<std::string*>(arg));
    closeFile(nullptr);
    mkdir(dir->c_str(),0700);
    int d=open(dir->c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(d<0)return;
    const char *name="bmvr_session.jsonl";
    std::string temp=".session-"+std::to_string(getpid())+".tmp";
    int fd=openat(d,temp.c_str(),O_WRONLY|O_EXCL|O_CREAT|O_CLOEXEC|O_NOFOLLOW,0600);
    if(fd>=0){
        record=fdopen(fd,"wb");
        if(!record)close(fd);
        if(!record || renameat(d,temp.c_str(),d,name)!=0){
            closeFile(nullptr);unlinkat(d,temp.c_str(),0);
        }
    }
    close(d);
}
static void append(void* arg){
    std::unique_ptr<std::string> line(static_cast<std::string*>(arg));
    if(record && (fwrite(line->data(),1,line->size(),record)!=line->size() ||
        fputc('\n',record)==EOF || fflush(record)!=0))closeFile(nullptr);
}
struct Window {
    double start=0,previous=0,wait=0,pose=0,waitTotal=0,submitTotal=0,cpu0=0;
    int count=0,n=0,hz=0;
    float samples[2048]{};
    static double cpu(){
        timespec t{};
        return clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0?t.tv_sec+t.tv_nsec*1e-9:0;
    }
    void reset(){start=previous=waitTotal=submitTotal=cpu0=0;count=n=hz=0;}
    void waiting(double t){if(pending.changed.load(std::memory_order_acquire))consumeLevel();wait=t;}
    void begun(double t){pose=t;}
    void end(bool stereo,double t,int64_t period){
        if(!enabled)return;
        if(!stereo){reset();return;}
        int rate=period>=4000000 && period<=50000000?int(std::lround(1e9/period)):0;
        if(!start || t<=previous || rate!=hz){
            reset();start=previous=t;hz=rate;cpu0=cpu();return;
        }
        double dt=1000*(t-previous);
        previous=t;
        if(dt<250 && n<2048)samples[n++]=float(dt);
        ++count;
        if(pose>=wait && t>=pose){waitTotal+=pose-wait;submitTotal+=t-pose;}
        if(t-start<10)return;
        const double cpu1=cpu(),elapsed=t-start;
        if(n>=20){
            std::sort(samples,samples+n);
            int ref=hz?hz:90,fast=0;
            const float budget=1000.f/ref*1.044f;
            while(fast<n && samples[fast]<=budget)++fast;
            const double rr=cpu0>0 && cpu1>=cpu0?cpu1-cpu0:NAN;
            Line("frames").Num("seconds",elapsed,1).Int("frames",n)
                .Num("on_time_pct",100.*fast/n,1).Num("on_time_ms",budget).Int("hz",ref).Bool("hz_known",hz>0)
                .Num("p50",samples[n/2]).Num("p95",samples[n*95/100]).Num("p99",samples[n*99/100]).Num("max",samples[n-1],1)
                .Num("fps",count/elapsed,1).Num("render_work_ms",1000*rr/count).Num("render_pct",100*rr/elapsed,1)
                .Num("main_cpu_ms",0).Num("pose_wait_ms",1000*waitTotal/count)
                .Num("begin_to_submit_ms",1000*submitTotal/count).Int("long_intervals",count-n)
                .Bool("shared_thread",true);
        }
        reset();start=previous=t;hz=rate;cpu0=cpu1;
    }
};
static Window window;
static void consumeLevel(){
    std::lock_guard<std::mutex> lock(pending.guard);
    pending.changed.store(false,std::memory_order_release);
    if(pending.playing<0 || (gameplay==pending.playing && !strcmp(level,pending.name)))return;
    snprintf(level,sizeof level,"%s",pending.name);
    gameplay=pending.playing;window.reset();
    Line("level").Str("map",level).Bool("gameplay",gameplay!=0);
}
static void openSession(const char *game,float scale,unsigned w,unsigned h,unsigned rw,unsigned rh){
    const char *path=getenv("BMVR_CAPTURE_PATH");
    if(!path || !*path || enabled)return;
    enabled=true;window.reset();family=0;gameplay=-1;errors.store(0);
    if(!opened){
        dispatch_async_f(writer(),new std::string(path),openFile);opened=true;
        time_t t=time(nullptr);tm local{};localtime_r(&t,&local);
        char stamp[32]{};strftime(stamp,sizeof stamp,"%Y-%m-%dT%H:%M:%S",&local);
        Line("start").Int("format",1).Str("release","stable-26768221.8-macos").Str("commit","c29e4ec")
            .Str("game",game).Str("time",stamp).Num("render_scale",scale).Str("backend","Metal OpenXR");
    }
    pending.changed.store(true,std::memory_order_release);
    Line("eye").Int("width",w).Int("height",h).Int("recommended_width",rw).Int("recommended_height",rh);
}
static void controller(unsigned id,const char *name,const char *system){
    if(!enabled || !id || family==id)return;
    family=id;Line("controller").Str("name",name).Str("system",system);
}
static void closeSession(bool shutdown){
    if(enabled){
        unsigned lost=errors.exchange(0);
        if(lost)Line("error").Int("count",lost);
    }
    enabled=false;window.reset();
    if(shutdown && opened){dispatch_sync_f(writer(),nullptr,closeFile);opened=false;}
}
}
namespace bmvr::session {
void WriteNative(const std::string& line){
    if(bmvr162::enabled)dispatch_async_f(bmvr162::writer(),new std::string(line),bmvr162::append);
}
}
extern "C" __attribute__((visibility("default"))) void BMVRLevel162(const char *name,int playing){
    using namespace bmvr162;
    if(!name)name="";
    for(const char *p=name;*p;++p)if(*p=='/' || *p=='\\')name=p+1;
    static thread_local int last=-1;
    static thread_local char previous[128]{};
    if(last==playing && !strncmp(previous,name,sizeof(previous)-1))return;
    last=playing;
    snprintf(previous,sizeof previous,"%s",name);
    std::lock_guard<std::mutex> lock(pending.guard);
    memcpy(pending.name,previous,sizeof previous);
    pending.playing=playing;
    pending.changed.store(true,std::memory_order_release);
}
