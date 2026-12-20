#import <Metal/Metal.h>
#include "native_api.h"
#include <cstdio>
#include <thread>
#include <chrono>
int main(){@autoreleasepool {
 auto api=BMVRNativeGetApi(1);if(!api->initialize()){fprintf(stderr,"%s\n",api->error());api->shutdown();return 1;}
 id<MTLDevice> device=MTLCreateSystemDefaultDevice();id<MTLCommandQueue> queue=[device newCommandQueue];
 if(!api->attachMetal((__bridge void*)device,(__bridge void*)queue)){fprintf(stderr,"%s\n",api->error());api->shutdown();return 2;}
 unsigned frames=0;id<MTLTexture> tex[2];auto start=std::chrono::steady_clock::now();
 while(std::chrono::steady_clock::now()-start<std::chrono::seconds(10)&&frames<120){
  BmvrFrame f{};if(!api->begin(&f)){std::this_thread::sleep_for(std::chrono::milliseconds(10));continue;}
  for(int e=0;e<2;++e){if(!tex[e]){auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:f.width height:f.height mipmapped:NO];desc.usage=MTLTextureUsageRenderTarget;tex[e]=[device newTextureWithDescriptor:desc];}
   auto pass=[MTLRenderPassDescriptor renderPassDescriptor];pass.colorAttachments[0].texture=tex[e];pass.colorAttachments[0].loadAction=MTLLoadActionClear;pass.colorAttachments[0].storeAction=MTLStoreActionStore;pass.colorAttachments[0].clearColor=e?MTLClearColorMake(.15,.25,.5,1):MTLClearColorMake(.1,.45,.2,1);
   auto cmd=[queue commandBuffer];auto enc=[cmd renderCommandEncoderWithDescriptor:pass];[enc endEncoding];[cmd commit];
   if(!api->submit(e,(__bridge void*)tex[e])){fprintf(stderr,"%s\n",api->error());api->shutdown();return 3;}
  }
  if(++frames%30==0)fprintf(stderr,"[probe] frames=%u head=(%.3f %.3f %.3f) %ux%u\n",frames,f.head.p[0],f.head.p[1],f.head.p[2],f.width,f.height);
 }
 api->shutdown();return frames?0:4;
}}
