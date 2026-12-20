#include "../../bms_osx/public/sourcevr/bmvr_audit95.h"
namespace bmvr95 {
using namespace bmvr75;
struct EyeState {
    Scene scene{};
    std::vector<Fog> fog;
    BmvrFrame pose{};
    Image image[2];
    unsigned seen=0,overflow=0;
};
struct Bundle {
    int id=0,mode=0;
    std::string root;
    EyeState capture[2];
};
static std::atomic<int> stage{0};
static std::shared_ptr<Bundle> job;
static int pass=0,wait=0;
static bool exposed=false;
static Clock::time_point deadline95;
static bool busy(){return stage==1 || stage==2;}
static bool locked(){return stage==1 && pass!=0;}
static void abandon(int result){
    exposed=false;job.reset();pass=0;stage=result;
}
static int control(int op,const void *ptr){
    if(op==Status)return stage;
    if(op==Active)return exposed;
    if(op==Override)return pass;
    if(op==Cancel){
        if(stage==1)abandon(0);
        return stage;
    }
    if(op==Debug || op==Compare){
        if(busy() || bmvr93::phase==1 || bmvr93::phase==2 || state==1 || state==2)return -1;
        auto root=getenv("BMVR_CAPTURE_PATH");
        if(!root || root[0]!='/')return -1;
        auto bundle=std::make_shared<Bundle>();
        bundle->root=root;bundle->id=int(arc4random_uniform(0x7ffffffe))+1;bundle->mode=op;
        job=std::move(bundle);pass=0;exposed=false;
        deadline95=Clock::now()+std::chrono::milliseconds(1500);
        stage=1;return 1;
    }
    if(!ptr || !exposed || !job)return 0;
    auto &dst=job->capture[pass==2];
    if(op==StoreScene){
        auto &s=*static_cast<const Scene*>(ptr);
        if(s.eye!=1 && s.eye!=2)return 0;
        if(!dst.seen)dst.scene=s;
        if(dst.scene.frame!=s.frame || strncmp(dst.scene.map,s.map,sizeof s.map))return 0;
        dst.seen|=1u<<(s.eye-1);
        return job->id;
    }
    if(op==StoreFog){
        if(dst.fog.size()<256)dst.fog.push_back(*static_cast<const Fog*>(ptr));else ++dst.overflow;
    }
    return 0;
}
static void begin95(const BmvrFrame &out){
    if(stage!=1 || !job || exposed)return;
    const auto now=Clock::now();
    if(now<deadline95)return;
    if(job->mode==Compare && !pass){
        pass=1;wait=0;return;
    }
    if(pass && ++wait<2)return;
    if(pass==2){
        const auto &a=job->capture[0].pose.head;
        bool match=true;
        for(int i=0;i<3;i++)match&=fabsf(a.p[i]-out.head.p[i])<.00001f;
        float dot=0;for(int i=0;i<4;i++)dot+=a.q[i]*out.head.q[i];
        if(!match || !std::isfinite(dot) || fabsf(dot)<.999999f){abandon(-1);return;}
    }
    job->capture[pass==2].pose=out;exposed=true;
}
static bool report(FILE *fp,const EyeState &s,int id){
    if(!fp)return false;
    auto line=[&](const char *name,const float *p,int n){
        fprintf(fp,"%s",name);for(int i=0;i<n;++i)fprintf(fp," %.9g",p[i]);fputc('\n',fp);
    };
    auto &r=s.scene;
    fprintf(fp,"id %08x\nlevel %.127s\nengine_frame %d\nworld_yaw %.9g\n",id,r.map,r.frame,r.yaw);
    line("engine_eye",r.world,3);line("engine_velocity",r.velocity,3);line("engine_angles",r.angles,3);
    line("head_position",s.pose.head.p,3);line("head_orientation",s.pose.head.q,4);
    for(int e=0;e<2;++e){
        auto &a=s.pose.eyes[e];float fov[]={a.left,a.right,a.up,a.down};
        fprintf(fp,"eye %d\n",e);
        line("eye_offset",a.pose.p,3);line("eye_orientation",a.pose.q,4);line("fov",fov,4);
        if(r.valid[e])line("logical_hand",r.hands[e],12);
    }
    fprintf(fp,"fog_calls %zu\noverflow %u\n",s.fog.size(),s.overflow);
    for(auto &f:s.fog){
        fprintf(fp,"fog eye=%d type=%d blend=%d mask=%d emit=%d target=%.0fx%.0f depth=%d:%dx%d\n",
            f.eye,f.type,f.blend,f.mask,f.emit,f.width,f.height,f.depth,f.depthW,f.depthH);
        line("view",f.view,16);line("projection",f.projection,16);
        line("distance",f.dist,4);line("height",f.heightParams,4);
        line("top",f.top,4);line("bottom",f.bottom,4);line("sky",f.sky,4);
    }
    fprintf(fp,"settings %d\n%.*s",r.settingsCount,int(sizeof r.settings),r.settings);
    bool ok=!ferror(fp);return !fclose(fp) && ok;
}
static bool publish(const Bundle &bundle){
    struct stat s{};
    if((mkdir(bundle.root.c_str(),0700)&&errno!=EEXIST)||lstat(bundle.root.c_str(),&s)||!S_ISDIR(s.st_mode))return false;
    auto tmp=bundle.root+"/.scene-XXXXXX";
    if(!mkdtemp(&tmp[0]))return false;
    std::vector<std::string> files;
    auto file=[&](std::string suffix){files.push_back(tmp+"/"+suffix);return files.back();};
    bool ok=true;
    for(int j=0;j<bundle.mode && ok;j++){
        std::string base=bundle.mode==Debug?"scene":j?"off":"on";
        auto &c=bundle.capture[j];
        ok=report(fopen(file(base+".txt").c_str(),"wx"),c,bundle.id);
        for(int i=0;i<2 && ok;++i){
            auto &im=c.image[i];[im.copy waitUntilCompleted];
            ok=im.copy.status==MTLCommandBufferStatusCompleted && bmp(file(base+(i?"-right.bmp":"-left.bmp")),im,1);
        }
    }
    char tag[32];snprintf(tag,sizeof tag,"/%s-%08x",bundle.mode==Debug?"debug":"fog",bundle.id);
    if(ok && !rename(tmp.c_str(),(bundle.root+tag).c_str()))return true;
    for(auto &p:files)unlink(p.c_str());
    rmdir(tmp.c_str());return false;
}
static void read95(unsigned e,id<MTLTexture> tex,id<MTLCommandQueue> queue){
    if(e<2 && exposed && job)bmvr75::copy95(job->capture[pass==2].image[e],tex,queue);
}
static void finish95(bool sent){
    if(!exposed || !job)return;
    exposed=false;
    const auto &c=job->capture[pass==2];
    if(!sent || c.seen!=3 || !c.image[0].copy || !c.image[1].copy ||
       (pass==2 && strncmp(job->capture[0].scene.map,c.scene.map,sizeof c.scene.map))){abandon(-1);return;}
    if(pass==1){pass=2;wait=0;return;}
    auto bundle=std::move(job);stage=2;pass=0;
    dispatch_async(writer(),^{@autoreleasepool{stage=publish(*bundle)?3:-1;}});
}
static void shutdown95(){
    if(stage==2)dispatch_sync(writer(),^{});
    abandon(0);
}
}
extern "C" __attribute__((visibility("default"))) int BMVRAudit95(int op,const void *p){return bmvr95::control(op,p);}
