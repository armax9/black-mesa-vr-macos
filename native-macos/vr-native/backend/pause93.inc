// vr.cpp m_PauseCapEyes + m_PauseCapHud. The rendering thread queues only
// reduced textures. The serial writer owns all filesystem operations.
namespace bmvr93 {
using namespace bmvr75;
using Pull=void *(*)(int);
static Pull pull=nullptr;
static std::atomic<int> phase{0},counts[3]{},pending{0};
static std::atomic<bool> stop{false};
static std::atomic<bool> failed{false};
static Clock::time_point started;
static bool running=false,armed=false;
static int ticks=0;
static std::string folder;
static id<MTLRenderPipelineState> scale=nil;
struct Frame {
 Image img[3];
 int ms=0,eye=-1,layer=-1;
};
static std::shared_ptr<Frame> frame;
static void done(){
 if(pull)pull(0);
 armed=false;running=false;frame.reset();phase=2;
 dispatch_async(writer(),^{
    @autoreleasepool{
        int result=failed?-1:counts[0]==12 && counts[1]==12?3:4;
        if(!folder.empty()){
            FILE *f=fopen((folder+"/summary.txt").c_str(),"wx");
            if(f){
                fprintf(f,"eye_pairs=%d\nmenu_layers=%d\nskipped=%d\n",counts[0].load(),counts[1].load(),counts[2].load());
                if(fclose(f))result=-1;
            }else result=-1;
        }
        phase=result;
    }
 });
}
static int request(int op){
 if(op>=931 && op<=933)return counts[op-931].load();
 if(op==930)return phase;
 if(op==-93){stop=true;return phase;}
 if(op!=93)return -1;
 std::lock_guard<std::mutex> lock(guard);
 if(phase==1 || phase==2 || state==1 || state==2)return -1;
 auto root=getenv("BMVR_CAPTURE_PATH");
 if(!root || root[0]!='/'){phase=-1;return -1;}
 stop=false;failed=false;for(auto &n:counts)n=0;
 folder.clear();ticks=0;started=Clock::now();phase=1;return 1;
}
static void begin(id<MTLDevice> device){
 if(phase!=1)return;
 if(stop||failed||++ticks>240||Clock::now()-started>std::chrono::seconds(5)){done();return;}
 if(!running){
    if(!pull){
        auto lib=dlopen("libtometal.dylib",RTLD_NOLOAD|RTLD_NOW);
        if(lib){pull=(Pull)dlsym(lib,"BMVRMetalMenu93");dlclose(lib);}
    }
    if(!scale || scale.device!=device)scale=BMVRCreateScale48(device);
    if(!scale){failed=true;done();return;}
    running=true;
    std::string root=getenv("BMVR_CAPTURE_PATH");
    dispatch_async(writer(),^{
        struct stat st{};
        if((mkdir(root.c_str(),0700) && errno!=EEXIST)||lstat(root.c_str(),&st)||!S_ISDIR(st.st_mode)){failed=true;return;}
        std::string temp=root+"/pause-"+std::to_string((long long)time(nullptr))+"-XXXXXX";
        if(!mkdtemp(&temp[0])){failed=true;return;}
        folder=temp;
    });
 }
 if(pending>=5){++counts[2];return;}
 frame=std::make_shared<Frame>();
 frame->ms=int(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-started).count());
 armed=true;
 if(pull && counts[1]<12)pull(1);
}
static bool reduced(Image &image,id<MTLTexture> tex,id<MTLCommandQueue> queue,unsigned k){
 if(!tex || tex.framebufferOnly || tex.sampleCount!=1 || tex.pixelFormat!=MTLPixelFormatBGRA8Unorm ||
    !tex.width || !tex.height || tex.width>4096 || tex.height>4096 || image.copy)return false;
 image.width=std::max(1u,unsigned(tex.width/k));image.height=std::max(1u,unsigned(tex.height/k));
 image.pitch=(image.width*4u+255u)&~255u;
 auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:image.width height:image.height mipmapped:NO];
 desc.usage=MTLTextureUsageRenderTarget;desc.storageMode=MTLStorageModePrivate;
 auto dst=[tex.device newTextureWithDescriptor:desc];
 image.data=[tex.device newBufferWithLength:image.pitch*image.height options:MTLResourceStorageModeShared];
 if(!image.data || !dst)return false;
 auto cmd=[queue commandBuffer];
 auto enc=BMVRScalePass48(cmd,dst);if(!enc)return false;
 BMVRScaleDraw48(enc,tex,scale);[enc endEncoding];
 auto blit=[cmd blitCommandEncoder];if(!blit)return false;
 [blit copyFromTexture:dst sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
    sourceSize:MTLSizeMake(image.width,image.height,1) toBuffer:image.data destinationOffset:0
    destinationBytesPerRow:image.pitch destinationBytesPerImage:image.pitch*image.height];
 [blit endEncoding];[cmd commit];image.copy=cmd;return true;
}
static void read(unsigned e,id<MTLTexture> tex,id<MTLCommandQueue> queue){
 if(e<2 && counts[0]<12)reduced(frame->img[e],tex,queue,3);
}
static bool save93(const Frame &job){
 if(folder.empty())return false;
 for(auto &img:job.img)if(img.copy){
    [img.copy waitUntilCompleted];if(img.copy.status!=MTLCommandBufferStatusCompleted)return false;
 }
 char prefix[80];
 if(job.eye>=0){
    snprintf(prefix,sizeof prefix,"/%05d-eyes-%02d",job.ms,job.eye);
    if(!bmp(folder+prefix+"-left.bmp",job.img[0],1) || !bmp(folder+prefix+"-right.bmp",job.img[1],1))return false;
 }
 if(job.layer>=0){
    snprintf(prefix,sizeof prefix,"/%05d-layer-%02d",job.ms,job.layer);
    if(!bmp(folder+prefix+".bmp",job.img[2],1) || !bmp(folder+prefix+"-alpha.bmp",job.img[2],1,true))return false;
 }
 return true;
}
static void finish(bool sent,id<MTLCommandQueue> queue){
 if(!armed)return;
 armed=false;
 auto job=std::move(frame);
 if(sent && !stop){
    if(counts[0]<12){
        if(job->img[0].copy && job->img[1].copy)job->eye=counts[0]++;
        else ++counts[2];
    }
    if(pull && counts[1]<12){
        auto menu=(__bridge id<MTLTexture>)pull(2);
        if(menu && reduced(job->img[2],menu,queue,2))job->layer=counts[1]++;
    }
 }else ++counts[2];
 if(pull)pull(0);
 if(job->eye>=0 || job->layer>=0){
    ++pending;
    dispatch_async(writer(),^{@autoreleasepool{if(!save93(*job))failed=true;--pending;}});
 }
 if(stop || failed || (counts[0]==12 && (counts[1]==12 || !pull)))done();
}
static void shutdown(){
 if(phase==1)done();
 if(phase==2)dispatch_sync(writer(),^{});
 pull=nullptr;scale=nil;phase=0;
}
}
