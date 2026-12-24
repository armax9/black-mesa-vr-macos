// OpenXRHelper64 FrameCapture for Metal. Opt in by mapping the developer
// gesture. The XR thread owns the ring. Never wait for its GPU work there.
namespace bmvr250history {
using Clock=bmvr75::Clock;
constexpr unsigned Width=768,Height=384,Limit=360;
struct Sample {
    bmvr75::Image image;
    id<MTLTexture> tex=nil;
    Clock::time_point at{};
    uint64_t number=0;
};
static std::atomic<bool> enabled{},mark{},busy{};
static std::atomic<int> result{};
static id<MTLRenderPipelineState> scale=nil;
static id<MTLTexture> eyes[2]{};
static std::vector<Sample> ring;
static size_t index250=0;
static uint64_t number=0;
static std::atomic<bool> failed{};
static int request(int op){
    if(op==250 || op==-250){
        if(enabled.load()!=(op==250)){
            enabled.store(op==250);
            if(op<0)mark.store(false);
        }
    }else if(op==251){
        if(!enabled || failed || busy || mark.load())return -1;
        result.store(1);mark.store(true);
    }
    return result.load();
}
static void reset(){
    ring.clear();index250=0;scale=nil;failed=false;
    eyes[0]=eyes[1]=nil;
}
static void eye(unsigned e,id<MTLTexture> tex){
    if(enabled && e<2 && !busy)eyes[e]=tex;
}
static bool dump(const std::vector<Sample>& frames,const std::string& root,Clock::time_point now){
    if(mkdir(root.c_str(),0700) && errno!=EEXIST)return false;
    struct stat st{};
    if(lstat(root.c_str(),&st) || !S_ISDIR(st.st_mode))return false;
    std::string dir=root+"/frames-XXXXXX";
    if(!mkdtemp(&dir[0]))return false;
    int count=0;
    for(const auto& item:frames){
        auto age=std::chrono::duration_cast<std::chrono::milliseconds>(now-item.at).count();
        if(!item.number || age<0 || age>4000)continue;
        [item.image.copy waitUntilCompleted];
        if(item.image.copy.status!=MTLCommandBufferStatusCompleted)continue;
        char name[96];
        snprintf(name,sizeof name,"/f%010llu_%04lld.bmp",(unsigned long long)item.number,(long long)age);
        if(!bmvr75::bmp(dir+name,item.image,1))return false;
        ++count;
    }
    fprintf(stderr,"[BMVR] saved %d stereo frames in %s\n",count,dir.c_str());
    if(!count)rmdir(dir.c_str());
    return count!=0;
}
static void finish(bool sent,id<MTLCommandQueue> queue){
    if(!enabled){
        if(!ring.empty() || scale || failed || eyes[0] || eyes[1])reset();
        return;
    }
    auto left=eyes[0],right=eyes[1];eyes[0]=eyes[1]=nil;
    if(!sent || busy || failed || !left || !right)return;
    const auto now=Clock::now();
    if(!scale)scale=BMVRCreateScale48(queue.device);
    if(ring.size()<=index250)ring.emplace_back();
    auto &item=ring[index250];
    auto &img=item.image;
    if(!item.tex){
        img.width=Width;img.height=Height;img.pitch=Width*4;
        img.data=[queue.device newBufferWithLength:img.pitch*Height options:MTLResourceStorageModeShared];
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:Width height:Height mipmapped:NO];
        desc.usage=MTLTextureUsageRenderTarget;
        desc.storageMode=MTLStorageModeShared;
        item.tex=[img.data newTextureWithDescriptor:desc offset:0 bytesPerRow:img.pitch];
    }
    if(!scale || !item.tex || left.framebufferOnly || right.framebufferOnly){
        failed=true;result=-1;mark=false;ring.clear();return;
    }
    auto cmd=[queue commandBuffer];
    auto enc=BMVRScalePass48(cmd,item.tex);
    if(!enc){failed=true;result=-1;mark=false;ring.clear();return;}
    for(unsigned e=0;e<2;e++){
        MTLViewport vp={double(e*Width/2),0,double(Width/2),double(Height),0,1};
        [enc setViewport:vp];BMVRScaleDraw48(enc,e?right:left,scale);
    }
    [enc endEncoding];[cmd commit];
    item.at=now;item.number=++number;img.copy=cmd;
    index250=(index250+1)%Limit;
    if(!mark.exchange(false))return;
    const char *path=getenv("BMVR_CAPTURE_PATH");
    if(!path || path[0]!='/'){result=-1;return;}
    std::string root(path);
    auto frozen=std::make_shared<std::vector<Sample>>();
    frozen->swap(ring);index250=0;busy=true;
    dispatch_async(bmvr75::writer(),^{@autoreleasepool{
        result=dump(*frozen,root,now)?3:-1;
        frozen->clear();busy=false;
    }});
}
static void shutdown(){
    enabled=false;mark=false;reset();
    if(busy)dispatch_sync(bmvr75::writer(),^{});
    result=0;
}
}
