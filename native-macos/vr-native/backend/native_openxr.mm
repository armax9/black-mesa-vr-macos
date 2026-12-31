#include <simd/simd.h>
#import <Metal/Metal.h>
#define XR_USE_GRAPHICS_API_METAL
#include "openxr.h"
#include "openxr_platform.h"
#include "native_math.h"
#include <vector>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <chrono>
#include <dispatch/dispatch.h>
#include <cmath>
#include <atomic>
#include "pacing49.h"
#include "optic56.h"
#include "gaze118.h"
#include "fingers231.h"
static std::atomic<bool> offCenter56{true};
extern "C" __attribute__((visibility("default"))) void BMVROptic56(int asymmetric){
 offCenter56.store(asymmetric!=0,std::memory_order_relaxed);
}
static bmvr49::Pacer pace49;
static std::atomic<int> mode49{},limit49{};
extern "C" __attribute__((visibility("default"))) void BMVRPace49(int mode,int half){
 mode49.store((mode==1||mode==2?mode:0)|(half?4:0),std::memory_order_relaxed);
}
extern "C" __attribute__((visibility("default"))) int BMVRLimit49(){
 return limit49.load(std::memory_order_relaxed);
}
static void reset49(){pace49={};limit49.store(0,std::memory_order_relaxed);}
#include "../../bms_osx/public/sourcevr/bmvr_scaled48.h"
#include "../../bms_osx/public/sourcevr/bmvr_video48.h"
static char game48[256]="bms";
static std::atomic<int> mirror48{},log48{};
extern "C" __attribute__((visibility("default"))) void BMVRGame48(const char *game){
 bmvr117::leaf(game?game:"bms",game48);
}
extern "C" __attribute__((visibility("default"))) int BMVRMirrorEye48(){return mirror48.load(std::memory_order_relaxed);}
extern "C" __attribute__((visibility("default"))) void BMVRVideo48(int eye,int perf){
 mirror48.store(eye==2?2:int(eye!=0),std::memory_order_relaxed);log48.store(perf!=0,std::memory_order_relaxed);
}
#ifdef BMVR_UPSTREAM_INPUT
#include "tracking.h"
void controllerName120(const char *name);
#include "profile170.h"
static bool enabled84[11]={};
#include "hold42.h"
static bmvr42::Config config42;
static std::mutex configLock42;
static bmvr42::Lock lock42;
static std::atomic<bool> freeze85{false};
static std::atomic<int> pickup202{-1};
extern "C" __attribute__((visibility("default"))) int BMVRPickupV202(int allow){
 if(allow==0 || allow==1)pickup202.store(allow,std::memory_order_relaxed);
 return pickup202.load(std::memory_order_relaxed);
}
extern "C" __attribute__((visibility("default"))) void BMVRFreezeV85(int enable){
 freeze85.store(enable!=0,std::memory_order_relaxed);
}
static bmvr42::EuroPose smooth42[2][2];
static bool derived42[2]{};
extern "C" __attribute__((visibility("default"))) void BMVRFilterV42(float strength,float degrees,float mm){
 std::lock_guard<std::mutex> guard(configLock42);
 config42={strength>=0 && strength<=1?strength:-1,degrees>=0 && degrees<=1?degrees:0,mm>=0 && mm<=20?mm:0};
}
#include "../../bms_osx/public/sourcevr/bmvr_contact.h"
#include <mutex>
#include "pose146.h"
static bmvr146::Poses poses146;
extern "C" __attribute__((visibility("default"))) void BMVRPose146(int enable){
 poses146.mode(enable!=0);
}
static uint32_t generation;
#include "vr_button_map.h"
#include "openxr_bridge_protocol.h"
#endif
#include "capture75.inc"
#include "hints82.inc"
#include "glow88.inc"
#include "cpu143.inc"
#include "session162.inc"
#include "lifecycle167.h"
#include "threads168.h"
namespace {
struct Eye { XrSwapchain chain{};std::vector<XrSwapchainImageMetalKHR> images;bool copied{},pending{};uint32_t slot{}; };
struct State {
 bmvr167::Lifecycle lifecycle;
 XrInstance instance{};XrSystemId system{};XrSession session{};XrSpace space{},headSpace{},stage{};
 XrFrameState frame{XR_TYPE_FRAME_STATE};XrView views[2]{{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
 bmvr48::Video config94;bool box94=false;
 bmvr48::Size render{};id<MTLRenderPipelineState> scale;
 bool timings=false;
 Eye eyes[2];uint32_t width{},height{};bool running{},begun{},reset=true,moltenTouch=false;
 XrVector3f zero{};id<MTLDevice> device;id<MTLCommandQueue> queue;
 char system120[64]{};
 char error[256]{};uint64_t submitted{};
} g;
enum Stage { WaitFrame, BeginFrame, LocateViews, LocateHead, Acquire, WaitImage, Release, EndFrame, LeftReady, RightReady, CopySubmit, StageCount };
struct Perf {
 double total[StageCount]{},peak[StageCount]{};unsigned calls[StageCount]{};
 double start=now(),poseTime=0;
 static double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
 void add(Stage s,double ms){total[s]+=ms;peak[s]=std::max(peak[s],ms);++calls[s];}
 void report(){
  if(now()-start<5)return;
  bmvr168::request(now());
  const char* names[]={"waitFrame","beginFrame","views","head","acquire","waitImage","release","endFrame","poseToLeft","poseToRight","copySubmit"};
  fprintf(stderr,"[BMVR timing] 5s stages avg/max ms:");
  for(int s=0;s<StageCount;++s)if(calls[s])fprintf(stderr," %s=%.2f/%.2f(n=%u)",names[s],total[s]/calls[s],peak[s],calls[s]);
  fprintf(stderr,"\n");for(int s=0;s<StageCount;++s){total[s]=peak[s]=0;calls[s]=0;}start=now();
 }
} perf;
template<class F> XrResult timed(Stage stage,F f){if(!g.timings)return f();double t=Perf::now();auto r=f();perf.add(stage,(Perf::now()-t)*1000);return r;}
bool ok(XrResult r,const char* op){
 if(XR_SUCCEEDED(r))return true;
 bmvr162::errors.fetch_add(1,std::memory_order_relaxed);
 snprintf(g.error,sizeof(g.error),"%s failed: %d",op,int(r));fprintf(stderr,"[BMVR native] %s\n",g.error);return false;
}
#include "gaze118.inc"
Gaze118 gaze118;
bmvr231::Hands fingers231;
bool joints231=false;
#include "menu_input.inc"
void endFrame(bool projection){
 if(!g.begun)return;
 XrCompositionLayerProjectionView views[2]{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
 for(int e=0;e<2;++e){views[e].pose=g.views[e].pose;views[e].fov=g.views[e].fov;views[e].subImage.swapchain=g.eyes[e].chain;views[e].subImage.imageRect.extent={int32_t(g.width),int32_t(g.height)};}
 XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};layer.space=g.space;layer.viewCount=2;layer.views=views;
 const XrCompositionLayerBaseHeader* layers[]={reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer)};
 XrFrameEndInfo info{XR_TYPE_FRAME_END_INFO};info.displayTime=g.frame.predictedDisplayTime;info.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
 info.layerCount=projection?1:0;info.layers=projection?layers:nullptr;
 bmvr88::frame('P',projection,g.submitted+1);
 const bool sent=ok(timed(EndFrame,[&]{return xrEndFrame(g.session,&info);}),"xrEndFrame");g.begun=false;
 if(g.timings){if(sent&&projection)++bmvr168::frames;perf.report();}
 if(g.timings)bmvr162::window.end(sent&&projection,Perf::now(),g.frame.predictedDisplayPeriod);
 if(bmvr95::exposed)bmvr95::finish95(sent&&projection);
 if(bmvr93::armed)bmvr93::finish(sent&&projection,g.queue);
 if(bmvr75::taking)bmvr75::finish(sent&&projection);
 bmvr250history::finish(sent&&projection,g.queue);
 if(sent&&projection){
  int flags=mode49.load(std::memory_order_relaxed);
  int cap=flags?pace49.publish(Perf::now()*1000,g.frame.predictedDisplayPeriod,flags&3,flags&4):0;
  if(!flags && pace49.previous)pace49={};
  if(limit49.exchange(cap,std::memory_order_relaxed)!=cap&&g.timings)
   fprintf(stderr,"[BMVR pacing] target=%d Hz, limit=%d, half=%d\n",pace49.stable,cap,int(pace49.half));
 }else reset49();
 bmvr88::frame('U',sent&&projection,g.submitted+1);
 if(sent&&projection&&++g.submitted%300==0&&g.timings)fprintf(stderr,"[BMVR native] stereo submitted=%llu %ux%u\n",g.submitted,g.width,g.height);
}
#include "loading249.inc"
int initialize(){
 if(g.instance&&g.system)return 1;
 if(g.instance){xrDestroyInstance(g.instance);g.instance={};}
 g.system={};
 // Publish the system only when both view descriptions are usable.
 struct Init169 {
  bool ready=false;
  ~Init169(){
   if(ready)return;
   if(g.instance)xrDestroyInstance(g.instance);
   g.instance={};g.system={};g.width=g.height=0;g.render={};
  }
 } init169;
 uint32_t count=0;if(!ok(xrEnumerateInstanceExtensionProperties(nullptr,0,&count,nullptr),"extensions"))return 0;
 std::vector<XrExtensionProperties> exts(count,{XR_TYPE_EXTENSION_PROPERTIES});
 if(!count||!ok(xrEnumerateInstanceExtensionProperties(nullptr,count,&count,exts.data()),"extension list")||count>exts.size())return 0;
 exts.resize(count);
 bool metal=false;for(auto& x:exts)if(!strcmp(x.extensionName,XR_KHR_METAL_ENABLE_EXTENSION_NAME))metal=true;
 if(!metal){snprintf(g.error,sizeof(g.error),"Runtime lacks XR_KHR_metal_enable");return 0;}
 std::vector<const char*> names{XR_KHR_METAL_ENABLE_EXTENSION_NAME};
#ifdef BMVR_UPSTREAM_INPUT
 gaze118.extension=false;
 for(auto &x:exts)if(!strcmp(x.extensionName,XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME)){
  gaze118.extension=true;names.push_back(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME);break;
 }
 for(int i=0;i<11;++i){
  auto ext=bmvr84::extension(i);enabled84[i]=!*ext;
  for(auto &x:exts)if(!strcmp(ext,x.extensionName)){enabled84[i]=true;names.push_back(ext);break;}
 }
#endif
 joints231=false;
#ifdef BMVR_UPSTREAM_INPUT
 if(bmvr231::requested(getenv("BMVR_NATIVE_SETTINGS")))
  for(auto &x:exts)if(!strcmp(x.extensionName,XR_EXT_HAND_TRACKING_EXTENSION_NAME)){
   names.push_back(XR_EXT_HAND_TRACKING_EXTENSION_NAME);joints231=true;break;
  }
#endif
 XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
 strcpy(ci.applicationInfo.applicationName,"Black Mesa native VR");ci.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);ci.enabledExtensionCount=names.size();ci.enabledExtensionNames=names.data();
 XrResult created=xrCreateInstance(&ci,&g.instance);
 if(XR_FAILED(created) && joints231){
  joints231=false;names.pop_back();
  ci.enabledExtensionCount=names.size();ci.enabledExtensionNames=names.data();
  created=xrCreateInstance(&ci,&g.instance);
 }
 if(XR_FAILED(created) && gaze118.extension){
  gaze118.extension=false;names.erase(names.begin()+1);
  ci.enabledExtensionCount=names.size();ci.enabledExtensionNames=names.data();
  created=xrCreateInstance(&ci,&g.instance);
 }
 if(XR_FAILED(created) && names.size()>1){
#ifdef BMVR_UPSTREAM_INPUT
  for(int k=0;k<11;k++)enabled84[k]=!*bmvr84::extension(k);
#endif
  ci.enabledExtensionCount=1;created=xrCreateInstance(&ci,&g.instance);
 }
 if(!ok(created,"xrCreateInstance"))return 0;
 XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};si.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
 if(!ok(xrGetSystem(g.instance,&si,&g.system),"xrGetSystem"))return 0;
#ifdef BMVR_UPSTREAM_INPUT
 XrSystemProperties identity{XR_TYPE_SYSTEM_PROPERTIES};
 if(xrGetSystemProperties(g.instance,g.system,&identity)!=XR_SUCCESS)identity.systemName[0]=0;
 snprintf(g.system120,sizeof g.system120,"%.63s",identity.systemName);
 controllerName120(g.system120);
#endif
 count=0;if(!ok(xrEnumerateViewConfigurationViews(g.instance,g.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,0,&count,nullptr),"view count")||count!=2)return 0;
 XrViewConfigurationView views[2]{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};
 if(!ok(xrEnumerateViewConfigurationViews(g.instance,g.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&count,views),"view config")||count!=2)return 0;
 for(const auto& v:views)if(!v.recommendedImageRectWidth||!v.recommendedImageRectHeight){
  snprintf(g.error,sizeof g.error,"Missing stereo view dimensions");return 0;
 }
 g.width=std::max(views[0].recommendedImageRectWidth,views[1].recommendedImageRectWidth);
 g.height=std::max(views[0].recommendedImageRectHeight,views[1].recommendedImageRectHeight);
 bmvr48::Video config;config.read(getenv("BMVR_NATIVE_SETTINGS"));
 BMVRVideo48(config.scene242.both?2:config.eye,config.perf);
 g.config94=config;g.render=config.scene({g.width,g.height},{0,0},game48);
 g.box94=config.filter(g.render,{g.width,g.height});
 XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};xrGetInstanceProperties(g.instance,&props);
 const char* mode=std::getenv("BMVR_QUEST_SHARED_POSE");
 g.moltenTouch=!strcmp(props.runtimeName,"MoltenVR") && (!mode||strcmp(mode,"0"));
 init169.ready=true;
 fprintf(stderr,"[BMVR native] runtime=%s eye=%ux%u render=%ux%u Metal\n",props.runtimeName,g.width,g.height,g.render.w,g.render.h);return 1;
}
int attach(void* device,void* queue){
 if(g.session)return g.space&&g.headSpace&&g.eyes[0].chain&&g.eyes[1].chain&&!g.eyes[0].images.empty()&&!g.eyes[1].images.empty();if(!initialize()||!device||!queue)return 0;
 // Failed attachment must leave a retryable instance with no partial session.
 struct Attach169 {
  bool ready=false;
  ~Attach169(){
   if(ready)return;
   for(auto& eye:g.eyes){if(eye.chain)xrDestroySwapchain(eye.chain);eye={};}
   for(auto space:{g.stage,g.headSpace,g.space})if(space)xrDestroySpace(space);
   if(g.session)xrDestroySession(g.session);
   g.session={};g.stage={};g.headSpace={};g.space={};
   g.queue=nil;g.device=nil;g.scale=nil;
  }
 } attach169;
 PFN_xrGetMetalGraphicsRequirementsKHR requirements=nullptr;
 if(!ok(xrGetInstanceProcAddr(g.instance,"xrGetMetalGraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirements)),"Metal requirements function")||!requirements)return 0;
 XrGraphicsRequirementsMetalKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_METAL_KHR};if(!ok(requirements(g.instance,g.system,&req),"Metal requirements"))return 0;
 g.device=(__bridge id<MTLDevice>)device;g.queue=(__bridge id<MTLCommandQueue>)queue;
 if(req.metalDevice&&[(__bridge id<MTLDevice>)req.metalDevice registryID]!=g.device.registryID){snprintf(g.error,sizeof(g.error),"Runtime/render Metal device mismatch");return 0;}
 if(g.render.w!=g.width||g.render.h!=g.height){
  g.scale=BMVRCreateScale48(g.device,g.box94);
  if(!g.scale){snprintf(g.error,sizeof g.error,"Metal eye scaling unavailable");return 0;}
 }
 XrGraphicsBindingMetalKHR binding{XR_TYPE_GRAPHICS_BINDING_METAL_KHR};binding.commandQueue=queue;
 XrSessionCreateInfo ci{XR_TYPE_SESSION_CREATE_INFO};ci.next=&binding;ci.systemId=g.system;
 if(!ok(xrCreateSession(g.instance,&ci,&g.session),"xrCreateSession"))return 0;
 XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;rs.poseInReferenceSpace.orientation.w=1;
 if(!ok(xrCreateReferenceSpace(g.session,&rs,&g.space),"local space"))return 0;
 rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;if(!ok(xrCreateReferenceSpace(g.session,&rs,&g.headSpace),"head space"))return 0;
 // Optional. A seated-only runtime continues in LOCAL space.
 rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;
 XrSpace room{};
 if(XR_SUCCEEDED(xrCreateReferenceSpace(g.session,&rs,&room)))g.stage=room;
 uint32_t count=0;
 if(!ok(xrEnumerateSwapchainFormats(g.session,0,&count,nullptr),"format count")||!count)return 0;
 std::vector<int64_t> formats(count);
 if(!ok(xrEnumerateSwapchainFormats(g.session,count,&count,formats.data()),"formats")||count>formats.size())return 0;
 formats.resize(count);
 bool bgra=false;for(auto f:formats)if(f==int64_t(MTLPixelFormatBGRA8Unorm))bgra=true;
 if(!bgra){snprintf(g.error,sizeof(g.error),"Runtime lacks BGRA8Unorm Metal swapchains");return 0;}
 for(auto& eye:g.eyes){XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};sc.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT;sc.format=MTLPixelFormatBGRA8Unorm;sc.sampleCount=1;sc.width=g.width;sc.height=g.height;sc.faceCount=sc.arraySize=sc.mipCount=1;
  if(!ok(xrCreateSwapchain(g.session,&sc,&eye.chain),"swapchain"))return 0;
  count=0;
  if(!ok(xrEnumerateSwapchainImages(eye.chain,0,&count,nullptr),"image count")||!count)return 0;
  eye.images.resize(count,{XR_TYPE_SWAPCHAIN_IMAGE_METAL_KHR});
  if(!ok(xrEnumerateSwapchainImages(eye.chain,count,&count,reinterpret_cast<XrSwapchainImageBaseHeader*>(eye.images.data())),"images")||!count||count>eye.images.size())return 0;
  eye.images.resize(count);
  for(auto& image:eye.images)if(!image.texture){snprintf(g.error,sizeof g.error,"Missing Metal swapchain texture");return 0;}
 }
 attach169.ready=true;
 fprintf(stderr,"[BMVR menu] actions=%d\n",int(menu.init()));
 if(joints231)fingers231.open(g.instance,g.system,g.session);
 fprintf(stderr,"[BMVR native] Metal session created; waiting READY\n");return 1;
}
void pose(BmvrPose& out,const XrPosef& in){memcpy(out.q,&in.orientation,16);memcpy(out.p,&in.position,12);}
int begin(BmvrFrame* out){
 if(load249.active.load()){if(out)*out={};return 0;}
 menu.valid=false;
#ifdef BMVR_UPSTREAM_INPUT
 menu.frame={};
 memcpy(menu.frame.systemName,g.system120,sizeof(g.system120));
 bmvr146::Poses::Update publish146(poses146);
 BmvrTracking tracking{};
#endif
 if(!out)return 0;memset(out,0,sizeof(*out));out->width=g.render.w;out->height=g.render.h;if(!g.session)return 0;
 endFrame(false);
 auto suspend167=[](){
  if(g.running && g.timings)bmvr168::stop(false);
  g.running=false;gaze118.focused=false;reset49();
#ifdef BMVR_UPSTREAM_INPUT
  menu.profilesDirty=true;lock42={};
  for(auto &pair:smooth42)for(auto &filter:pair)filter.have=false;
#endif
 };
 if(g.lifecycle.terminal){suspend167();return 0;}
 for(;;){
  XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
  const XrResult poll=xrPollEvent(g.instance,&event);
  if(poll==XR_EVENT_UNAVAILABLE)break;
  if(poll!=XR_SUCCESS){
   if(poll==XR_ERROR_INSTANCE_LOST || poll==XR_ERROR_SESSION_LOST){g.lifecycle.terminal=true;suspend167();}
   ok(poll,"xrPollEvent");return 0;
  }
  if(event.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING){g.lifecycle.terminal=true;suspend167();return 0;}
  if(event.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){
   auto *s=reinterpret_cast<const XrEventDataSessionStateChanged*>(&event);
   const auto action=g.lifecycle.state(g.session,*s,g.running);
   if(action==bmvr167::Lifecycle::Ignore)continue;
   fprintf(stderr,"[BMVR native] session state=%d\n",int(s->state));
   gaze118.focused=g.lifecycle.focused;
   if(action==bmvr167::Lifecycle::Start){
    XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};
    bi.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    if(!ok(xrBeginSession(g.session,&bi),"xrBeginSession"))return 0;
    g.running=true;
    if(g.timings){perf=Perf{};bmvr168::start(Perf::now());}
   }else if(action==bmvr167::Lifecycle::Stop){
    const bool ended=ok(xrEndSession(g.session),"xrEndSession");
    suspend167();
    if(!ended){g.lifecycle.terminal=true;return 0;}
   }else if(action==bmvr167::Lifecycle::Finish){
    suspend167();return 0;
   }
  }
#ifdef BMVR_UPSTREAM_INPUT
  if(event.type==XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED &&
     reinterpret_cast<const XrEventDataInteractionProfileChanged*>(&event)->session==g.session)
      menu.profilesDirty=true;
#endif
  if(event.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING)
   g.lifecycle.schedule(g.session,*reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(&event));
 }
 if(!g.running){reset49();return 0;}
 const bool enabled=log48.load(std::memory_order_relaxed);
 if(enabled!=g.timings){
  g.timings=enabled;perf=Perf{};
  if(enabled)bmvr168::start(Perf::now());else bmvr168::stop(false);
  if(enabled)bmvr162::openSession(game48,g.config94.scale(game48),g.render.w,g.render.h,g.width,g.height);
  else bmvr162::closeSession(false);
 }
 if(enabled)bmvr162::window.waiting(Perf::now());
 XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO};if(!ok(timed(WaitFrame,[&]{return xrWaitFrame(g.session,&wi,&g.frame);}),"xrWaitFrame"))return 0;
 XrFrameBeginInfo bi{XR_TYPE_FRAME_BEGIN_INFO};if(!ok(timed(BeginFrame,[&]{return xrBeginFrame(g.session,&bi);}),"xrBeginFrame"))return 0;g.begun=true;bmvr75::begin();for(auto& eye:g.eyes)eye.copied=false;
 if(g.timings){perf.poseTime=Perf::now();bmvr162::window.begun(perf.poseTime);}
 if(g.lifecycle.due(g.frame.predictedDisplayTime))g.reset=true;
 // Close empty frames before returning control to Source. Never allow an
 // invalid head sample to become the anchor of a visible stereo pair.
 struct Empty167 {
  BmvrFrame *out;
  ~Empty167(){if(!out->valid)endFrame(false);}
 } empty167{out};
 XrViewLocateInfo li{XR_TYPE_VIEW_LOCATE_INFO};li.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;li.displayTime=g.frame.predictedDisplayTime;li.space=g.space;
 XrViewState vs{XR_TYPE_VIEW_STATE};uint32_t count=0;
 if(!ok(timed(LocateViews,[&]{return xrLocateViews(g.session,&li,&vs,2,&count,g.views);}),"xrLocateViews")||count!=2||!(vs.viewStateFlags&XR_VIEW_STATE_ORIENTATION_VALID_BIT)||!(vs.viewStateFlags&XR_VIEW_STATE_POSITION_VALID_BIT))return 0;
 // One matched FOV for Source and xrEndFrame. Preserve runtime angles by default.
 if(!offCenter56.load(std::memory_order_relaxed))bmvr56::center(g.views[0].fov,g.views[1].fov);
 bmvr242::extend(g.views[0].fov,g.views[1].fov,g.config94.scene242.pad);
 XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};if(!ok(timed(LocateHead,[&]{return xrLocateSpace(g.headSpace,g.space,li.displayTime,&head);}),"xrLocateSpace")||!(head.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT)||!(head.locationFlags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))return 0;
 if(g.frame.shouldRender)menu.update(li.displayTime,head.pose);
#ifdef BMVR_UPSTREAM_INPUT
 bmvr42::Config cfg;
 {std::lock_guard<std::mutex> guard(configLock42);cfg=config42;}
 if(g.reset||!g.frame.shouldRender){
  if(bmvr95::locked())bmvr95::abandon(-1);
  lock42={};
  for(auto &pair:smooth42)for(auto &filter:pair)filter.have=false;
 }
 BmvrPose h{};pose(h,head.pose);
 bool held42=false;
 if(g.frame.shouldRender){
  held42=lock42.step(h,li.displayTime,cfg,freeze85.load(std::memory_order_relaxed) || bmvr95::locked());
  if(g.timings && menu.frame.reserved0)
    bmvr162::controller(menu.frame.reserved0,L4D2VR_ControllerFamilyName(menu.frame.reserved0),g.system120);
  unsigned mask=0;
  tracking=collectTracking(menu.frame,h,li.displayTime,g.moltenTouch,&mask,menu.profiles.touchMask,
                            cfg.strength,smooth42,derived42,menu.profiles.type);
  if(joints231)fingers231.collect(g.space,li.displayTime,tracking.valid[0],tracking.valid[1]);
  static int seen[2]={-1,-1};
  for(int side=0;side<2;side++) if(tracking.valid[side]){
   auto &grip=menu.frame.controllerPoses[side], &aim=menu.frame.controllerAimPoses[side];
   const bool gv=bmvr_touch::usable(grip,li.displayTime), av=bmvr_touch::usable(aim,li.displayTime);
   const bool fixed=(mask&(1u<<side))!=0;
   int state=gv+2*av+4*fixed;
   if(seen[side]!=state) {
    seen[side]=state;
    fprintf(stderr,"[BMVR] Touch side=%d grip=%d aim=%d shared=%d derived=%d\n",side,int(gv),int(av),
      int(bmvr_touch::shared(grip,aim,li.displayTime)),int(fixed));
   }
  }
  tracking.space=generation+uint32_t(g.reset);
 }
#endif
 #ifdef BMVR_UPSTREAM_INPUT
 if(g.reset && g.frame.shouldRender)++generation;
#endif
 if(!g.frame.shouldRender){menu.valid=false;return 0;}
 if(g.reset){g.zero=head.pose.position;g.reset=false;}
 pose(out->head,head.pose);out->head.p[0]-=g.zero.x;out->head.p[1]-=g.zero.y;out->head.p[2]-=g.zero.z;
 for(int e=0;e<2;++e){pose(out->eyes[e].pose,g.views[e].pose);out->eyes[e].left=g.views[e].fov.angleLeft;out->eyes[e].right=g.views[e].fov.angleRight;out->eyes[e].up=g.views[e].fov.angleUp;out->eyes[e].down=g.views[e].fov.angleDown;}
 // Eye offsets/orientations relative to the raw head pose; no guessed IPD.
 const auto& q=head.pose.orientation;
 for(int e=0;e<2;++e){auto& p=out->eyes[e].pose;float x=p.p[0]-head.pose.position.x,y=p.p[1]-head.pose.position.y,z=p.p[2]-head.pose.position.z;
  const float ix=-q.x,iy=-q.y,iz=-q.z,w=q.w;
  float tx=2*(iy*z-iz*y),ty=2*(iz*x-ix*z),tz=2*(ix*y-iy*x);
  p.p[0]=x+w*tx+iy*tz-iz*ty;p.p[1]=y+w*ty+iz*tx-ix*tz;p.p[2]=z+w*tz+ix*ty-iy*tx;
  auto r=g.views[e].pose.orientation;p.q[0]=w*r.x+ix*r.w+iy*r.z-iz*r.y;p.q[1]=w*r.y-ix*r.z+iy*r.w+iz*r.x;p.q[2]=w*r.z+ix*r.y-iy*r.x+iz*r.w;p.q[3]=w*r.w-ix*r.x-iy*r.y-iz*r.z;
 }
#ifdef BMVR_UPSTREAM_INPUT
 if(held42){
  out->head=h;out->head.p[0]-=g.zero.x;out->head.p[1]-=g.zero.y;out->head.p[2]-=g.zero.z;
  for(int eye=0;eye<2;++eye){
   auto p=bmvr42::compose(h,out->eyes[eye].pose);
   memcpy(&g.views[eye].pose.orientation,p.q,sizeof(p.q));
   memcpy(&g.views[eye].pose.position,p.p,sizeof(p.p));
  }
 }
#endif
#ifdef BMVR_UPSTREAM_INPUT
 if(g.frame.shouldRender)publish146.publish(tracking);
#endif
 // Apply the render-only scale after composing the raw submission poses.
 g.config94.eyeSpacing(out->eyes);
 static unsigned snapshots=0;
 if(snapshots++<2){
  fprintf(stderr,"[BMVR geometry] head q=(%.5f %.5f %.5f %.5f) p=(%.4f %.4f %.4f)\n",out->head.q[0],out->head.q[1],out->head.q[2],out->head.q[3],out->head.p[0],out->head.p[1],out->head.p[2]);
  for(int e=0;e<2;++e){const auto& v=out->eyes[e];fprintf(stderr,"[BMVR geometry] eye=%d relative p=(%.4f %.4f %.4f) q=(%.5f %.5f %.5f %.5f) fov=(%.4f %.4f %.4f %.4f)\n",e,v.pose.p[0],v.pose.p[1],v.pose.p[2],v.pose.q[0],v.pose.q[1],v.pose.q[2],v.pose.q[3],v.left,v.right,v.up,v.down);}
 }
 out->valid=g.frame.shouldRender?1:0;if(out->valid){bmvr95::begin95(*out);bmvr93::begin(g.device);}return out->valid;
}
using EncodeCopy=int(*)(void*,void*,void*);
int submitEye(unsigned e,void* texture,void *opaque,EncodeCopy encode){

 if(load249.active.load()||e>=2||!g.begun||!g.frame.shouldRender)return 0;
 id<MTLTexture> src=(__bridge id<MTLTexture>)texture;if(!src||src.width!=g.render.w||src.height!=g.render.h||src.pixelFormat!=MTLPixelFormatBGRA8Unorm){snprintf(g.error,sizeof(g.error),"Eye texture mismatch; expected BGRA8 %ux%u",g.render.w,g.render.h);return 0;}
 auto& eye=g.eyes[e];if(eye.copied)return 0;
 if(g.timings)perf.add(e?RightReady:LeftReady,(Perf::now()-perf.poseTime)*1000);
 // The oldest acquired image remains outstanding after a timeout.
 // Retry the same wait on the next rendered frame. Never project a half-pair.
 if(!eye.pending){
  XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
  if(!ok(timed(Acquire,[&]{return xrAcquireSwapchainImage(eye.chain,&ai,&eye.slot);}),"acquire")){
   endFrame(false);return 0;
  }
  eye.pending=true;
 }
 XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wi.timeout=XR_INFINITE_DURATION;
 const auto waited=timed(WaitImage,[&]{return xrWaitSwapchainImage(eye.chain,&wi);});
 if(waited==XR_TIMEOUT_EXPIRED||!ok(waited,"wait swapchain")){
  endFrame(false);return 0;
 }
 eye.pending=false;
 const uint32_t index=eye.slot;
 const double t=g.timings?Perf::now():0;
 id<MTLTexture> dst=index<eye.images.size()?(__bridge id<MTLTexture>)eye.images[index].texture:nil;
 bool written=false;
 if(dst && encode){
  written=encode(opaque,texture,(__bridge void*)dst)!=0;
 }else if(dst){
  id<MTLCommandBuffer> cmd=[g.queue commandBuffer];
  if(g.scale){
   auto enc=BMVRScalePass48(cmd,dst);
   if(enc){BMVRScaleDraw48(enc,src,g.scale);[enc endEncoding];[cmd commit];written=true;}
  }else{
  id<MTLBlitCommandEncoder> blit=[cmd blitCommandEncoder];
  if(blit){
   [blit copyFromTexture:src sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
     sourceSize:MTLSizeMake(g.width,g.height,1) toTexture:dst destinationSlice:0 destinationLevel:0
     destinationOrigin:MTLOriginMake(0,0,0)];
   [blit endEncoding];[cmd commit];written=true;
  }
 }
 }
 if(g.timings)perf.add(CopySubmit,(Perf::now()-t)*1000);
 // Even if encoding failed, release every acquired, waited image. Never
 // submit a projection containing an unwritten eye or retry a stale pair.
 XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
 if(!ok(timed(Release,[&]{return xrReleaseSwapchainImage(eye.chain,&ri);}),"release") || !written){
  endFrame(false);return 0;
 }
 if(bmvr95::exposed)bmvr95::read95(e,src,g.queue);
 if(bmvr93::armed)bmvr93::read(e,src,g.queue);
 if(bmvr75::taking)bmvr75::read(e,src,g.queue);
 bmvr250history::eye(e,src);
 eye.copied=true;
 if(g.eyes[0].copied && g.eyes[1].copied)endFrame(true);
 return 1;
}
int submit(unsigned e,void* texture){return submitEye(e,texture,nullptr,nullptr);}
void recenter(){g.reset=true;}
void shutdown(){
 load249.stop();load249.pso=nil;
 fingers231.close();joints231=false;
 pickup202.store(-1,std::memory_order_relaxed);
 endFrame(false);
 if(g.queue){auto fence=[g.queue commandBuffer];[fence commit];[fence waitUntilCompleted];}
 bmvr95::shutdown95();bmvr93::shutdown();bmvr250history::shutdown();bmvr75::shutdown();
 bmvr168::stop(true);
 bmvr162::closeSession(true);g.timings=false;
 bmvr143::shutdown();
 bmvr88::shutdown();
 bmvr82io::drain();
 for(auto& e:g.eyes){if(e.chain)xrDestroySwapchain(e.chain);e={};}
#ifdef BMVR_UPSTREAM_INPUT
 poses146.clear();poses146.mode(true);
 freeze85.store(false,std::memory_order_relaxed);lock42={};
 for(auto& row:menu.spaces)for(auto space:row)if(space)xrDestroySpace(space);
#else
 if(menu.space)xrDestroySpace(menu.space);
#endif
 gaze118.clear();
 if(menu.set)xrDestroyActionSet(menu.set);menu={};
 if(g.stage){xrDestroySpace(g.stage);g.stage={};}
 if(g.headSpace)xrDestroySpace(g.headSpace);if(g.space)xrDestroySpace(g.space);if(g.session)xrDestroySession(g.session);if(g.instance)xrDestroyInstance(g.instance);
 g.instance={};g.system={};g.session={};g.space={};g.headSpace={};g.queue=nil;g.device=nil;g.scale=nil;g.submitted=0;reset49();mode49=0;g.running=false;g.reset=true;g.lifecycle={};
}
const char* error(){return g.error;}
const BmvrNativeApi api{1,initialize,attach,begin,submit,recenter,shutdown,error};
}
extern "C" __attribute__((visibility("default"))) const BmvrNativeApi* BMVRNativeGetApi(uint32_t version){return version==1?&api:nullptr;}

extern "C" __attribute__((visibility("default"))) void BMVRLoading249(int enable){
 if(enable)load249.start();else load249.stop();
}
extern "C" __attribute__((visibility("default"))) int BMVRGaze118(int on,float step,float *out){
 return gaze118.read(on!=0,step,out);
}
extern "C" __attribute__((visibility("default"))) int BMVRSurface94(int w,int h){
 switch(w){
    case -1:return g.scale?(g.box94?2:1):0;
    case -2:return g.render.w;
    case -3:return g.render.h;
    case -4:return g.width;
    case -5:return g.height;
 }
 if(w<=0 || h<=0 || g.session || !g.width || !g.height || g.config94.world)return 0;
 g.render=g.config94.scene({g.width,g.height},{unsigned(w),unsigned(h)},game48);
 g.box94=g.config94.filter(g.render,{g.width,g.height});
 return 1;
}
extern "C" __attribute__((visibility("default"))) void *BMVRScalePipeline48(){return (__bridge void*)g.scale;}
extern "C" int BMVRSubmitEncoded(unsigned eye,void* src,void* opaque,EncodeCopy encode){
 return encode?submitEye(eye,src,opaque,encode):0;
}
// Only query STAGE when a room-front menu is latched. Angles in Source degrees.
extern "C" __attribute__((visibility("default"))) int BMVRStageYaw33(float *degrees){
 if(!degrees || !g.stage || !g.space || !g.running || !g.frame.predictedDisplayTime)return 0;
 XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
 if(XR_FAILED(xrLocateSpace(g.stage,g.space,g.frame.predictedDisplayTime,&loc)) ||
    !(loc.locationFlags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))return 0;
 const auto &q=loc.pose.orientation;
 float x=1-2*(q.x*q.x+q.y*q.y), y=2*(q.x*q.z+q.w*q.y);
 if(!(x*x+y*y>.0001f))return 0;
 *degrees=atan2f(y,x)*57.295779513f;
 return 1;
}
extern "C" int BMVRMenuRay(float* origin,float* direction,float* trigger){
 if(!menu.valid)return 0;
 const auto& p=menu.relative;
 const float x=p.q[0],y=p.q[1],z=p.q[2],w=p.q[3];
 origin[0]=-p.p[2]*39.3700787f;origin[1]=-p.p[0]*39.3700787f;origin[2]=p.p[1]*39.3700787f;
 direction[0]=1-2*(x*x+y*y);direction[1]=2*(x*z+w*y);direction[2]=2*(w*x-y*z);
 *trigger=menu.value;return 1;
}

#ifdef BMVR_UPSTREAM_INPUT
#include "../../bms_osx/public/sourcevr/bmvr_move129.h"
#include "../../bms_osx/public/sourcevr/bmvr_fixed148.h"
static int currentLayout=-1,requestedLayout84=0;
static uint32_t family84=L4D2VR_OPENXR_CONTROLLER_FAMILY_TOUCH;
static bool noFaces84(){return family84==L4D2VR_OPENXR_CONTROLLER_FAMILY_HP_G2||family84==L4D2VR_OPENXR_CONTROLLER_FAMILY_VIVE;}
static int slots84(){return family84==L4D2VR_OPENXR_CONTROLLER_FAMILY_FRAME?18:12;}

// Set immediately before controls(), on the input thread. The mask is physical.
static unsigned gripReserved24=0,fixed148=0;
extern "C" __attribute__((visibility("default"))) void BMVRInputV24(float ms,float cone,float threshold,int blocks,unsigned mask){
 fixed148=mask&bmvr148::Mask;
 gripReserved24=mask&(3u|bmvr129::FireIsUse);
 if(ms>=200 && ms<=1500 && cone>=10 && cone<=45 && threshold>=.3f && threshold<=.95f)
  bmvr::ConfigureStandaloneInput(ms,cone,threshold,blocks!=0);
}
static std::string bindFile(int layout);
static bool canOpenPanel();
static void readBinds(){
 auto file=bindFile(currentLayout);const char* path=file.empty()?nullptr:file.c_str();
 FILE* f=path?fopen(path,"r"):nullptr;
 bool native=f!=nullptr;
 const bool leftSeed236=!native && currentLayout==bmvr::BindPresetLeftHanded();
 if(!f && (currentLayout==0 || leftSeed236))f=bmvr99::open(nullptr);
 if(!f)return;
 char line[1024];
 const std::string prefix=std::string("Bind.")+L4D2VR_ControllerFamilyName(family84)+".";
 bmvr99::Reader reader;
 bool mapped=true,square=false,triangle=true,hold=true,toggle=true;
 // Old Windows binds were stored by role. Only migrate the legacy mirrored
 // layout, never a native file, the default layout, or a modern left preset.
 if(leftSeed236){
  bool left=false,mirrored=false;
  bmvr99::Reader probe;
  while(char *eq=probe.next(f,line)){
   const int v=bmvr99::flag(eq);if(v<0)continue;
   if(!strcasecmp(line,"LeftHanded"))left=v;
   if(!strcasecmp(line,"LeftHandedControls"))mirrored=v;
   if(!strcasecmp(line,"ButtonMapping"))mapped=v;
  }
  if(!left || !mirrored || !mapped || fseek(f,0,SEEK_SET)!=0){fclose(f);return;}
  bmvr::ResetBinds(family84);
 }
 while(char *eq=reader.next(f,line)){
  if(!native){
   int v=bmvr99::flag(eq);
   if(v>=0){
    if(!strcasecmp(line,"ButtonMapping"))mapped=v;
    if(!strcasecmp(line,"FlashlightOnSquare"))square=v;
    if(!strcasecmp(line,"SettingsTriangleHold"))triangle=v;
    if(!strcasecmp(line,"CrouchStickHold"))hold=v;
    if(!strcasecmp(line,"SprintToggle"))toggle=v;
   }
  }
  if(native && (!strcasecmp(line,"BMVR.TouchBase") || !strcasecmp(line,"BMVR.Base")) && !strcasecmp(eq,"default")){
   bmvr::ResetBinds(family84);continue;
  }
  if(strncasecmp(line,prefix.c_str(),prefix.size()))continue;
  bmvr::SetBindFromConfig(line+5,eq);
 }
 fclose(f);
 // Original migration tests slot ownership before changing an old default.
 // Never write a legacy profile or make the only VR settings button inaccessible.
 if(!native && mapped && (square || !triangle || !hold || !toggle)){
  std::vector<std::pair<std::string,std::string>> changes;
  bmvr::MigrateLegacyBindSettings(square,triangle,hold,toggle,changes);
  if(!triangle && !canOpenPanel()){
   for(auto &item:changes){
    if(strncasecmp(item.first.c_str(),prefix.c_str(),prefix.size()) || item.second!="Nothing")continue;
    bmvr::SetBindFromConfig(item.first.c_str()+5,"VrSettings");
   }
  }
 }
 if(leftSeed236){
  std::vector<std::pair<std::string,std::string>> changes;
  std::vector<std::string> drop;
  bmvr::MigrateMirroredControls(changes,drop);
 }
}

static bool layoutChanged=false;
static void setLayout(int index){
 if(index<0||index>=bmvr::BindPresetCount())return;
 requestedLayout84=index;
 uint32_t family=menu.frame.reserved0?menu.frame.reserved0:family84;
 if(!bmvr::BindPresetUsable(index,family))index=0;
 if(currentLayout==index && family84==family)return;
 family84=family;
 bmvr::ApplyBindPreset(family,index);
 currentLayout=index;
 readBinds();
 if(!canOpenPanel())bmvr::ApplyBindPreset(family,index);
 layoutChanged=true;
}
#include "vr_controller_models.h"
#include "binding_editor.inc"
static int controls(int blocked,BmvrControls* out,uint32_t* actions){
 *actions=0;
 using A=bmvr::BindAction;
 static bmvr::ButtonMapper mapper;
 if(currentLayout<0 || (menu.frame.reserved0 && menu.frame.reserved0!=family84))setLayout(requestedLayout84);
 static bool duck=false;
 static bmvr129::Sprint sprint;
 static unsigned previousFixed=0;
 if(layoutChanged || previousFixed!=fixed148){
  previousFixed=fixed148;mapper.Suspend();duck=false;sprint={};layoutChanged=false;
 }
 *out={};
 auto& f=menu.frame;
 if(blocked||!f.valid||!g.running){
  previousPanel=previousLeft66=~0u;
  mapper.Suspend();duck=false;sprint={};return 0;
 }
 auto now=std::chrono::steady_clock::now().time_since_epoch();
 bmvr::ButtonMapContext ctx{};ctx.stickBlocked=mapper.Held(A::WeaponMenu);
 ctx.fixed.enabled=fixed148&bmvr148::Fixed;
 ctx.fixed.crouchHold=fixed148&bmvr148::DuckHold;
 ctx.fixed.sprintToggle=fixed148&bmvr148::RunToggle;
 ctx.fixed.squareLight=fixed148&bmvr148::LightX;
 ctx.fixed.triangleSettings=fixed148&bmvr148::MenuY;
 for(int h=0;h<2;h++)ctx.gripInGestureZone[h]=(gripReserved24&(1u<<h))!=0;
 if(panelMode){mapper.Suspend();duck=false;sprint={};}
 else mapper.Update(f,ctx,uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(now).count()));
 auto axis=[](float x){return x>.2f?(x-.2f)/.8f:x<-.2f?(x+.2f)/.8f:0.f;};
 if(panelMode){
  const auto &l=f.rawHands[0],&r=f.rawHands[1];
  if(l.valid){out->sideways=axis(l.stick[0]);out->forward=axis(l.stick[1]);}
  unsigned buttons=r.valid?r.buttons:~0u;
  if(noFaces84() && r.valid){
   if(r.trigger>.65f)buttons|=L4D2VR_RAW_BUTTON_FACE1;
   if(r.grip>.65f)buttons|=L4D2VR_RAW_BUTTON_FACE2;
  }
  const unsigned down=r.valid?(buttons&~previousPanel):0;
  previousPanel=buttons;
  unsigned buttons66=l.valid?l.buttons:~0u;
  if(noFaces84() && l.valid && l.trigger>.65f)buttons66|=L4D2VR_RAW_BUTTON_FACE1;
  const unsigned down66=l.valid?(buttons66&~previousLeft66):0;
  previousLeft66=buttons66;
  if(r.valid)out->turn=r.stick[0];
  if(down&L4D2VR_RAW_BUTTON_FACE2)*actions=BMVR_BACK;
  else if(down&L4D2VR_RAW_BUTTON_FACE1)*actions=BMVR_ACCEPT;
  else if(down66&L4D2VR_RAW_BUTTON_FACE1)*actions=BMVR_INDEX66;
  else if(down&L4D2VR_RAW_BUTTON_STICK_CLICK)*actions=BMVR_FOLD100;
  else if(down66&L4D2VR_RAW_BUTTON_FACE2)*actions=BMVR_SETUP292;
  if(r.valid && r.trigger>.65f && !noFaces84())*actions|=BMVR_RESET292;
  return 1;
 }
 const int move=!ctx.fixed.enabled && bmvr::MoveStickRight(f.reserved0)?1:0;
 if(move)*actions|=BMVR_WALK_RIGHT;
 if(f.rawHands[move].valid){
  out->sideways=axis(f.rawHands[move].stick[0]);
  out->forward=axis(f.rawHands[move].stick[1]);
 }
 if(f.rawHands[1-move].valid)out->turn=f.rawHands[1-move].stick[0];
 if(mapper.Pressed(A::VrSettings))*actions|=BMVR_SETTINGS;
 if(mapper.Pressed(A::QuickSave))*actions|=BMVR_SAVE;
 if(mapper.Pressed(A::QuickLoad))*actions|=BMVR_LOAD;
 if(mapper.Pressed(A::Recenter))*actions|=BMVR_CENTER;
 if(mapper.Pressed(A::Fire)||mapper.Pressed(A::Reload))*actions|=BMVR_ACCEPT;
 if(mapper.Pressed(A::AltFire))*actions|=BMVR_BACK;
 if(mapper.Pressed(A::CrouchToggle))duck=!duck;
 out->duck=duck||mapper.Held(A::CrouchHold);
 out->fire=mapper.Held(A::Fire);out->secondary=mapper.Held(A::AltFire);
 out->sprint=sprint.step(uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(now).count()),
     mapper.Pressed(A::SprintToggle),mapper.Held(A::Sprint),f.rawHands[move].valid,
     out->sideways,out->forward,out->fire && !(gripReserved24&bmvr129::FireIsUse));
 out->reload=mapper.Pressed(A::Reload);out->jump=mapper.Held(A::Jump);
 out->use=mapper.Held(A::Use);out->flashlight=mapper.Pressed(A::Flashlight);
 out->pause=mapper.Pressed(A::Pause);
 if(mapper.Pressed(A::HandsToggle))*actions|=BMVR_TOGGLE;
 if(mapper.Held(A::WeaponMenu)){*actions|=BMVR_WHEEL;out->turn=0;}
 if(*actions&(BMVR_TOGGLE|BMVR_WHEEL))
  *actions|=BmvrWheelBinding(mapper.ActionHand(A::WeaponMenu));
 if(mapper.Pressed(A::PrevWeapon))*actions|=BMVR_PREVIOUS;
 if(mapper.Pressed(A::NextWeapon))*actions|=BMVR_NEXT;
 return 1;
}
#endif
#ifdef BMVR_UPSTREAM_INPUT
extern "C" int BMVRMenuPad(float* x,float* y,unsigned* buttons){
 const auto& f=menu.frame;
 if(!g.running || !f.valid)return 0;
 const auto& left=f.rawHands[0];
 const auto& right=f.rawHands[1];
 *x=left.valid?left.stick[0]:0.f;
 *y=left.valid?left.stick[1]:0.f;
 *buttons=0;
 if(left.valid && ((left.buttons&L4D2VR_RAW_BUTTON_FACE2) || (noFaces84() && left.trigger>.65f)))*buttons|=4;
 if(right.valid) {
  if(right.buttons&L4D2VR_RAW_BUTTON_FACE1)*buttons|=1;
  if(right.buttons&L4D2VR_RAW_BUTTON_FACE2)*buttons|=2;
  if(noFaces84()){if(right.trigger>.65f)*buttons|=1;if(right.grip>.65f)*buttons|=2;}
 }
 return left.valid||right.valid;
}
extern "C" int BMVRMenuStick(float* x,float* y,float* trigger){
 if(!menu.frame.valid)return 0;
 auto& hand=menu.frame.rawHands[1];
 if(!hand.valid)return 0;
 *x=hand.stick[0];*y=hand.stick[1];*trigger=hand.trigger;
 return 1;
}
#endif
#ifdef BMVR_UPSTREAM_INPUT
extern int nativeTrackedHand231(const char*,int,int,const float*,BmvrMesh*);
extern "C" __attribute__((visibility("default"))) int BMVRTrackedHand231(const char *dir,int hev,int side,int64_t time,BmvrMesh *out){
 float curls[5];
 return fingers231.read(time,side,curls)?nativeTrackedHand231(dir,hev,side,curls,out):0;
}
extern int nativeHand(const char*,int,int,float,float,BmvrMesh*);
extern int nativeCell(const char*,const char*,BmvrCell*);
extern int nativeWeapon(const char*,BmvrWeaponPose*);
static int getTracking(BmvrTracking* out){
 return poses146.read(out);
}
static std::mutex shotLock;
#include "hand_bridge17.inc"
#include "mount23.inc"
#include "bridge29.inc"
#include "bridge173.inc"
#include "bridge181.inc"
#include "bridge34.inc"
#include "bridge35.inc"
#include "bridge38.inc"
#include "bridge47.inc"
#include "bridge79.inc"
static BmvrShot shots[128]{};
#include "bridge240.inc"
static BmvrCommandHistory contactHistory;
static void pushContact(const BmvrContact *s){
 std::lock_guard<std::mutex> lock(shotLock);contactHistory.put(s);
}
static int getContact(int n,BmvrContact *s){
 std::lock_guard<std::mutex> lock(shotLock);return contactHistory.get(n,s);
}
static void buzz18(int h,float strength,float ms,float hz){
 if(h<0||h>1||!g.session||!g.running||!menu.ready||!menu.vibrate||strength<=0)return;
 XrHapticActionInfo dst{XR_TYPE_HAPTIC_ACTION_INFO};
 dst.action=menu.vibrate;dst.subactionPath=menu.hands[h];
 XrHapticVibration pulse{XR_TYPE_HAPTIC_VIBRATION};
 pulse.amplitude=std::min(1.f,strength);pulse.frequency=hz>0?hz:XR_FREQUENCY_UNSPECIFIED;
 pulse.duration=int64_t(std::clamp(ms,1.f,500.f)*1e6f);
 xrApplyHapticFeedback(g.session,&dst,reinterpret_cast<XrHapticBaseHeader*>(&pulse));
}
static void haptic(int h,float strength,float ms){buzz18(h,strength,ms,0);}
extern "C" const BmvrWorldApi* BMVRWorldV3(){
 static const BmvrWorldApi world={pushContact,getContact,haptic,setLayout,buzz18};
 return &world;
}
extern "C" int BMVRLeftPreset(){return bmvr::BindPresetLeftHanded();}
static void record(const BmvrShot* shot){
 std::lock_guard<std::mutex> lock(shotLock);
 if(!shot){memset(shots,0,sizeof(shots));memset(tubes240,0,sizeof(tubes240));contactHistory.put(nullptr);mountHistory.put(nullptr);wheelFeedback={};clearRimPulses();clear29();clear173();clear181();clear34();clear35();clear38();clear47();clear79();return;}
 if(shot->command>0){shots[shot->command%128]=*shot;tubes240[shot->command%128].command=0;}
}
static int lookup(BmvrShot* shot){
 if(shot->command<=0)return 0;
 std::lock_guard<std::mutex> lock(shotLock);
 auto& s=shots[shot->command%128];
 if(s.command!=shot->command||s.weapon!=shot->weapon)return 0;
 *shot=s;return 1;
}
extern "C" int BMVRControlsV1(int blocked,BmvrControls* out){
 uint32_t ignored;return controls(blocked,out,&ignored);
}
extern "C" __attribute__((visibility("default"))) float BMVRBodyV281(){
 return g.session && g.space ? g.config94.width281():0;
}
extern "C" const BmvrGameplay* BMVRGameplayV293(){
 static const BmvrGameplay api={getTracking,nativeHand,nativeWeapon,record,lookup,nativeCell,controls};
 return &api;
}
#endif
