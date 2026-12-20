#pragma once
#include <stdint.h>
struct BmvrPose { float q[4];float p[3]; };
struct BmvrView { BmvrPose pose;float left,right,up,down; };
struct BmvrFrame { BmvrPose head;BmvrView eyes[2];uint32_t width,height;uint32_t valid; };
struct BmvrNativeApi {
    uint32_t version;
    int (*initialize)();
    int (*attachMetal)(void* device,void* queue);
    int (*begin)(BmvrFrame*);
    int (*submit)(unsigned eye,void* metalTexture);
    void (*recenter)();
    void (*shutdown)();
    const char* (*error)();
};
extern "C" const BmvrNativeApi* BMVRNativeGetApi(uint32_t version);
