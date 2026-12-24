// Final BGRA eye readback on the same queue as the integrated or split submit.
// No full-frame CPU work, fence waits or buffer allocations without a request.
#include <mutex>
#include <string>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <dispatch/dispatch.h>
namespace bmvr75 {
using Clock=std::chrono::steady_clock;
static std::mutex guard;
static std::atomic<int> state{0}; // -1 error, 0 idle, 1 pending, 2 copying, 3 saved
static Clock::time_point deadline;
static int factor=1;
static bool taking=false;
static dispatch_queue_t writer(){static dispatch_queue_t q=dispatch_queue_create("bmvr.eyes",DISPATCH_QUEUE_SERIAL);return q;}
struct Image {
 id<MTLBuffer> data=nil;
 id<MTLCommandBuffer> copy=nil;
 unsigned width=0,height=0,pitch=0;
};
struct Pair {
 Image eye[2];int scale=1;
 std::string root;
};
static std::shared_ptr<Pair> pair;
static int request(int op){
 if(!op)return state.load();
 std::lock_guard<std::mutex> lock(guard);
 if(op==-1){if(state==1)state=0;return state.load();}
 if((op!=1 && op!=2) || state==1 || state==2)return state.load();
 const char *path=getenv("BMVR_CAPTURE_PATH");
 if(!path || path[0]!='/'){state=-1;return -1;}
 factor=op==1?3:1;
 deadline=Clock::now()+std::chrono::seconds(2);
 state=1;return 1;
}
static void begin(){
 if(state.load()!=1)return;
 std::lock_guard<std::mutex> lock(guard);
 if(state!=1 || Clock::now()<deadline)return;
 const char *path=getenv("BMVR_CAPTURE_PATH");
 if(!path || path[0]!='/'){state=-1;return;}
 pair=std::make_shared<Pair>();pair->scale=factor;pair->root=path;
 state=2;taking=true;
}
static void copy95(Image &p,id<MTLTexture> tex,id<MTLCommandQueue> queue){
 if(!tex || tex.framebufferOnly || tex.sampleCount!=1 ||
    tex.pixelFormat!=MTLPixelFormatBGRA8Unorm || !tex.width || !tex.height || tex.width>4096 || tex.height>4096)return;
 if(p.copy)return;
 p.width=unsigned(tex.width);p.height=unsigned(tex.height);p.pitch=(p.width*4u+255u)&~255u;
 p.data=[tex.device newBufferWithLength:p.pitch*p.height options:MTLResourceStorageModeShared];
 if(!p.data)return;
 auto cmd=[queue commandBuffer];auto blit=[cmd blitCommandEncoder];
 if(!blit)return;
 [blit copyFromTexture:tex sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
    sourceSize:MTLSizeMake(p.width,p.height,1) toBuffer:p.data destinationOffset:0
    destinationBytesPerRow:p.pitch destinationBytesPerImage:p.pitch*p.height];
 [blit endEncoding];[cmd commit];p.copy=cmd;
}
static void read(unsigned e,id<MTLTexture> tex,id<MTLCommandQueue> queue){
 if(taking && e<2)copy95(pair->eye[e],tex,queue);
}
static bool bmp(const std::string &name,const Image &p,unsigned k,bool alpha=false){
 const unsigned w=std::max(1u,p.width/k),h=std::max(1u,p.height/k);
 const auto *pixels=(const unsigned char*)[p.data contents];if(!pixels)return false;
 unsigned char hdr[54]={'B','M'};
 auto put=[&](int i,unsigned v){for(int j=0;j<4;j++)hdr[i+j]=static_cast<unsigned char>(v>>(8*j));};
 put(2,54+w*h*4);put(10,54);put(14,40);put(18,w);put(22,0u-h);put(26,1u+(32u<<16));put(34,w*h*4);
 FILE *f=fopen(name.c_str(),"wbx");if(!f)return false;
 bool ok=fwrite(hdr,1,54,f)==54;
 std::vector<unsigned char> row(w*4);
 for(unsigned y=0;y<h && ok;y++){
    const auto *src=pixels+y*k*p.pitch;
    if(k==1)memcpy(row.data(),src,w*4);
    else for(unsigned x=0;x<w;x++){
        unsigned channels[3]={},n=0;
        for(unsigned j=0;j<k && y*k+j<p.height;j++)for(unsigned i=0;i<k && x*k+i<p.width;i++){
            const auto *px=src+j*p.pitch+(x*k+i)*4;
            for(int c=0;c<3;c++)channels[c]+=px[c];++n;
        }
        for(int c=0;c<3;c++)row[4*x+c]=(channels[c]+n/2)/n;
    }
    if(alpha && k==1)for(unsigned x=0;x<w;x++)row[x*4]=row[x*4+1]=row[x*4+2]=row[x*4+3];
    for(unsigned x=0;x<w;x++)row[x*4+3]=255;
    ok=fwrite(row.data(),1,w*4,f)==w*4;
 }
 return fclose(f)==0 && ok;
}
static bool save(const Pair &job){
 auto &l=job.eye[0];auto &r=job.eye[1];
 if(!l.copy || !r.copy || l.width!=r.width || l.height!=r.height)return false;
 for(const auto &p:job.eye){[p.copy waitUntilCompleted];if(p.copy.status!=MTLCommandBufferStatusCompleted)return false;}
 if(mkdir(job.root.c_str(),0700) && errno!=EEXIST)return false;
 struct stat st{};if(lstat(job.root.c_str(),&st) || !S_ISDIR(st.st_mode))return false;
 std::string tmp=job.root+"/.stereo-XXXXXX";
 if(!mkdtemp(&tmp[0]))return false;
 auto left=tmp+"/left.bmp",right=tmp+"/right.bmp";
 auto name=job.root+"/eyes-"+std::to_string((long long)time(nullptr))+"-"+tmp.substr(tmp.size()-6);
 if(bmp(left,l,job.scale) && bmp(right,r,job.scale) && !rename(tmp.c_str(),name.c_str()))return true;
 unlink(left.c_str());unlink(right.c_str());rmdir(tmp.c_str());return false;
}
static void finish(bool sent){
 if(!taking)return;
 taking=false;auto job=std::move(pair);
 if(!sent || !job->eye[0].copy || !job->eye[1].copy){state=-1;return;}
 dispatch_async(writer(),^{@autoreleasepool{state=save(*job)?3:-1;}});
}
static void shutdown(){
 if(taking)finish(false);
 if(state==2)dispatch_sync(writer(),^{});
 state=0;
}
}
#include <dlfcn.h>
#include "history250.inc"
#include "pause93.inc"
#include "scene95.inc"
extern "C" __attribute__((visibility("default"))) int BMVRCapture75(int op){
 if(op==250 || op==-250 || op==251 || op==252)return bmvr250history::request(op);
 if((op==1 || op==2 || op==93) && bmvr95::busy())return -1;
 if(op>=93 || op==-93)return bmvr93::request(op);
 if(op>0 && (bmvr93::phase==1 || bmvr93::phase==2))return -1;
 return bmvr75::request(op);
}
