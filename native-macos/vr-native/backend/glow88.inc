#pragma once
#include "../../bms_osx/public/sourcevr/bmvr_glow88.h"
#include <dispatch/dispatch.h>
#include <pthread.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <tuple>
#include <string>
#include <vector>
namespace bmvr88 {
struct Row:BmvrSample88 {
    long long qpc;
    uint32_t thread;
    bool havePos;
};
constexpr size_t limit=600000;
static long long now(){
 return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct Run {
 std::vector<Row> rows;
 long long start=0,duration=20000000000LL;
 bool flares=false,truncated=false;
 std::string path;
};
static std::mutex guard;
static std::unique_ptr<Run> run;
static std::atomic<int> state{0};
static dispatch_queue_t writer(){static dispatch_queue_t q=dispatch_queue_create("bmvr.trace88",DISPATCH_QUEUE_SERIAL);return q;}
static void report(FILE*f,const char*fmt,...){
 va_list args;va_start(args,fmt);fputs("# ",f);vfprintf(f,fmt,args);fputc('\n',f);va_end(args);
}
#include "pulse88.inc"
static void save(void *context){
 std::unique_ptr<Run> r(static_cast<Run*>(context));
 mkdir(r->path.c_str(),0700);
 std::string leaf="glowtrace-"+std::to_string(time(nullptr))+"-"+std::to_string(r->start)+".csv";
 std::string path=r->path+"/"+leaf;
 int fd=open(path.c_str(),O_WRONLY|O_EXCL|O_CREAT,0600);
 if(fd<0){state=-1;return;}
 FILE *out=fdopen(fd,"wb");
 if(!out){close(fd);unlink(path.c_str());state=-1;return;}
 report(out,"G visibility, F flare, Q final quad, P stereo attempt, U xrEndFrame succeeded. Positions in map units. Flare angles in radians.%s",r->truncated?" Row cap reached.":"");
 fputs("t_ms,kind,thread,eye,view,handle,x,y,z,fade_inv,raw,shown,pitch,yaw,roll,px,py,width,height,shift_x,shift_y,factor,angle\n",out);
 for(const Row& e:r->rows){
    fprintf(out,"%.3f,%c,%u,%u,0x%X,%08X,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f\n",
         (e.qpc-r->start)/1e6,e.kind,e.thread,unsigned(e.eye),unsigned(e.viewId),e.handle,e.pos[0],e.pos[1],e.pos[2],
         e.fadeInv,e.raw,e.shown,e.pitch,e.yaw,e.roll,e.x,e.y,e.w,e.h,e.shiftX,e.shiftY,e.factor,e.angle);
 }
 Summarise(r->rows,1e6,r->start,leaf.c_str(),out);
 bool good=!ferror(out);good=(fclose(out)==0)&&good;
 if(!good)unlink(path.c_str());
 state=good?(r->truncated?4:3):-1;
}
static void finishLocked(){
 state=2;
 dispatch_async_f(writer(),run.release(),save);
}
static void push(const BmvrSample88 &e,long long at){
 if(state.load(std::memory_order_relaxed)!=1)return;
 std::lock_guard<std::mutex> l(guard);
 if(!run||at<run->start)return;
 if(at-run->start>=run->duration){finishLocked();return;}
 if(!run->flares && (e.kind=='F'||e.kind=='Q'))return;
 auto &rows=run->rows;
 if(rows.size()>=limit){run->truncated=true;finishLocked();return;}
 Row r{};static_cast<BmvrSample88&>(r)=e;r.havePos=e.kind=='G';r.qpc=rows.empty()?at:std::max(rows.back().qpc,at);
 uint64_t tid=0;pthread_threadid_np(nullptr,&tid);r.thread=uint32_t(tid);rows.push_back(r);
}
static void frame(char kind,bool projection,uint64_t id){
 if(state.load(std::memory_order_relaxed)!=1)return;
 if(projection){BmvrSample88 e{};e.kind=kind;e.handle=uint32_t(id);push(e,now());}
 else if(kind=='P'){
  std::lock_guard<std::mutex> l(guard);
  if(run && now()-run->start>=run->duration)finishLocked();
 }
}
static int command(int op){
 if(!op && state!=1)return state.load();
 std::lock_guard<std::mutex> l(guard);
 if(run && (op<0||now()-run->start>=run->duration)){finishLocked();return 2;}
 const bool timed=op>=1001 && op<=121000;
 if((op!=1&&op!=2&&!timed)||run||state==2)return state.load();
 const char *path=getenv("BMVR_CAPTURE_PATH");
 if(!path||!*path)return state=-1;
 run.reset(new Run);run->path=path;run->flares=op==2;
 if(timed)run->duration=1000000LL*(op-1000);
 run->rows.reserve(limit);
 run->start=now();
 return state=1;
}
static void shutdown(){
 command(-1);
 if(state==2)dispatch_sync_f(writer(),nullptr,[](void*){});
}
}
extern "C" __attribute__((visibility("default"))) int BMVRTrace88(int op){return bmvr88::command(op);}
extern "C" __attribute__((visibility("default"))) void BMVRLight88(const BmvrSample88 *e){
 if(e)bmvr88::push(*e,bmvr88::now());
}
