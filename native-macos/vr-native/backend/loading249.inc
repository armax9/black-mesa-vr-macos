// SCR_BeginLoadingPlaque has drained Source's render queue and finished the
// last two loading frames. Hand over the XR frame loop exclusively until
// SCR_EndLoadingPlaque. The worker never reads world, menu or controller state.
struct Loading249 {
 std::atomic<bool> active{false};
 dispatch_group_t group=dispatch_group_create();
 id<MTLRenderPipelineState> pso=nil;
 struct Params {
  simd_float4 orientation,slopes,offset,normal;
 };
 simd_float3 centre{},normal{};
 bool anchored=false;
 bool prepare(){
  if(pso)return true;
  static NSString *shader=@R"MSL(
    #include <metal_stdlib>
    using namespace metal;
    struct V {float4 pos [[position]];float2 uv;};
    struct P {float4 q,t,offset,n;};
    vertex V vs(uint i [[vertex_id]]){
      float2 u=float2(i==1?2:0,i==2?2:0);
      return {float4(u.x*2-1,1-u.y*2,0,1),u};
    }
    fragment half4 fs(V v [[stage_in]],constant P& p [[buffer(0)]]){
      float3 a=float3(mix(p.t.x,p.t.y,v.uv.x),mix(p.t.z,p.t.w,v.uv.y),-1.f);
      float3 d=a+2.f*cross(p.q.xyz,cross(p.q.xyz,a)+p.q.w*a);
      float fac=dot(d,p.n.xyz);
      float3 bg=float3(.026,.034,.045)+.017*saturate(.5+d.y*.5);
      if(fac<.4)return half4(half3(bg),1);
      float t=dot(p.offset.xyz,p.n.xyz)/fac;
      if(t<0)return half4(half3(bg),1);
      float3 h=t*d-p.offset.xyz;
      float2 xy=float2(dot(h,float3(-p.n.z,0,p.n.x)),-h.y);
      // A subtle halo and a level, stationary amber LOADING sign.
      bg+=float3(.025,.027,.03)*exp(-9.f*dot(xy,xy));
      float2 g=xy/.019f+float2(23.5,3.5);
      if(g.x>=0 && g.x<47 && g.y>=0 && g.y<7){
        const uchar glyphs[49]={16,16,16,16,16,16,31,14,17,17,17,17,17,14,
          14,17,17,31,17,17,17,30,17,17,17,17,17,30,31,4,4,4,4,4,31,
          17,25,25,21,19,19,17,14,17,16,23,17,17,14};
        int col=int(g.x)%7;
        if(col<5 && (int(glyphs[int(g.x)/7*7+int(g.y)]) & (16>>col)))bg=float3(.93,.65,.31);
      }
      return half4(half3(bg),1);
    }
  )MSL";
  NSError *err=nil;
  auto lib=[g.device newLibraryWithSource:shader options:nil error:&err];
  if(lib){
   auto p=[MTLRenderPipelineDescriptor new];
   p.vertexFunction=[lib newFunctionWithName:@"vs"];p.fragmentFunction=[lib newFunctionWithName:@"fs"];
   p.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
   pso=[g.device newRenderPipelineStateWithDescriptor:p error:&err];
  }
  if(!pso)NSLog(@"BMVR loading view unavailable: %@",err);
  return pso!=nil;
 }
 static simd_float3 pos(const XrView &v){
  auto p=v.pose.position;return {p.x,p.y,p.z};
 }
 bool draw(Eye &eye,const XrView &view){
  XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
  if(!eye.pending){
   if(xrAcquireSwapchainImage(eye.chain,&ai,&eye.slot)!=XR_SUCCESS)return false;
   eye.pending=true;
  }
  XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
  wait.timeout=100000000;
  if(xrWaitSwapchainImage(eye.chain,&wait)!=XR_SUCCESS)return false;
  eye.pending=false;
  bool written=false;
  if(eye.slot<eye.images.size()){
   id<MTLTexture> tex=(__bridge id<MTLTexture>)eye.images[eye.slot].texture;
   auto cmd=[g.queue commandBuffer];
   auto enc=tex?BMVRScalePass48(cmd,tex):nil;
   if(enc){
    auto q=view.pose.orientation;auto a=view.fov;auto delta=centre-pos(view);
    Params p={{q.x,q.y,q.z,q.w},{tanf(a.angleLeft),tanf(a.angleRight),tanf(a.angleUp),tanf(a.angleDown)},
              {delta.x,delta.y,delta.z,0},{normal.x,0,normal.z,0}};
    [enc setRenderPipelineState:pso];[enc setFragmentBytes:&p length:sizeof(p) atIndex:0];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [enc endEncoding];[cmd commit];written=true;
   }
  }
  XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
  return xrReleaseSwapchainImage(eye.chain,&ri)==XR_SUCCESS && written;
 }
 bool frame(unsigned &pairs){
  XrFrameState fs{XR_TYPE_FRAME_STATE};XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO};
  if(xrWaitFrame(g.session,&wi,&fs)!=XR_SUCCESS)return false;
  XrFrameBeginInfo bi{XR_TYPE_FRAME_BEGIN_INFO};
  if(XR_FAILED(xrBeginFrame(g.session,&bi)))return false;
  XrView v[2]{{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
  XrViewState vs{XR_TYPE_VIEW_STATE};uint32_t count=0;
  XrViewLocateInfo li{XR_TYPE_VIEW_LOCATE_INFO};
  li.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
  li.displayTime=fs.predictedDisplayTime;li.space=g.space;
  const auto valid=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
  bool show=fs.shouldRender && XR_SUCCEEDED(xrLocateViews(g.session,&li,&vs,2,&count,v)) &&
      count==2 && (vs.viewStateFlags&valid)==valid;
  if(show && !anchored){
   auto q=v[0].pose.orientation;
   normal={-2.f*(q.x*q.z+q.w*q.y),0,2.f*(q.x*q.x+q.y*q.y)-1.f};
   if(simd_length(normal)<.05f)normal={0,0,-1};
   normal=simd_normalize(normal);centre=.5f*(pos(v[0])+pos(v[1]))+normal*2.4f;
   anchored=true;
  }
  bool ok=true;
  if(show)ok=draw(g.eyes[0],v[0]) && draw(g.eyes[1],v[1]);
  XrCompositionLayerProjectionView views[2]{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
  for(int i=0;i<2;++i){
   views[i].pose=v[i].pose;views[i].fov=v[i].fov;
   views[i].subImage.swapchain=g.eyes[i].chain;views[i].subImage.imageRect.extent={int(g.width),int(g.height)};
  }
  XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
  layer.space=g.space;layer.viewCount=2;layer.views=views;
  const auto *ptr=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
  XrFrameEndInfo info{XR_TYPE_FRAME_END_INFO};info.displayTime=fs.predictedDisplayTime;
  info.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
  if(show && ok){info.layerCount=1;info.layers=&ptr;}
  if(xrEndFrame(g.session,&info)!=XR_SUCCESS || !ok)return false;
  if(show)++pairs;
  return true;
 }
 void start(){
  if(active || !g.running || !g.session || !g.queue || g.lifecycle.terminal)return;
  endFrame(false);reset49();
  anchored=false;active=true;
  dispatch_group_async(group,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
   unsigned pairs=0;
   @autoreleasepool {
    if(prepare())while(active.load()){
     @autoreleasepool {if(!frame(pairs))break;}
    }
    if(g.timings)fprintf(stderr,"[BMVR] loading view: %u pairs\n",pairs);
   }
  });
 }
 void stop(){
  if(!active)return;
  // Do not hand back the swapchains until the worker has ended its frame.
  active=false;
  dispatch_group_wait(group,DISPATCH_TIME_FOREVER);
 }
} load249;
