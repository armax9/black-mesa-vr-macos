#include "controller_platform174.h"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <cstring>
bool bmvr174::png(const std::string &bytes,int &w,int &h,std::vector<uint32_t>&out){
    if(bytes.size()<24 || memcmp(bytes.data(),"\x89PNG\r\n\x1a\n",8))return false;
    auto data=CFDataCreate(nullptr,(const UInt8*)bytes.data(),bytes.size());
    if(!data)return false;
    auto src=CGImageSourceCreateWithData(data,nullptr);
    CFRelease(data);
    if(!src)return false;
    auto image=CGImageSourceCreateImageAtIndex(src,0,nullptr);
    CFRelease(src);
    if(!image)return false;
    size_t x=CGImageGetWidth(image),y=CGImageGetHeight(image);
    if(!x||!y||x>8192||y>8192||x*y>16777216){CGImageRelease(image);return false;}
    out.resize(x*y);
    auto rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate(out.data(),x,y,8,x*4,rgb,
        uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaPremultipliedFirst));
    CGColorSpaceRelease(rgb);
    if(ctx){
        CGContextSetBlendMode(ctx,kCGBlendModeCopy);
        CGContextDrawImage(ctx,CGRectMake(0,0,x,y),image);
        CGContextRelease(ctx);
    }
    CGImageRelease(image);
    if(!ctx)return false;
    for(auto &c:out){
        unsigned a=c>>24;
        if(a && a!=255){
            auto straight=[&](int n){return std::min(255u,(((c>>n)&255)*255+a/2)/a)<<n;};
            c=(a<<24)|straight(16)|straight(8)|straight(0);
        }
    }
    w=int(x);h=int(y);return true;
}
