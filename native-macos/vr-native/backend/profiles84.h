#pragma once
#include "openxr_bridge_protocol.h"
#include <string>
#include <cstring>
// Original physical component layout, OpenXRHelper64/openxr_helper_main.cpp c29e4ec.
namespace bmvr84 {
        struct RawProfileLayout
        {
            const char* profile;
            const char* stick;      // component name under /input/
            const char* grip;       // squeeze/value, squeeze/click or nullptr
            const char* faceLeft1;  // lower face button, left hand
            const char* faceLeft2;
            const char* faceRight1;
            const char* faceRight2;
            const char* menuLeft;
            const char* menuRight;
            // Steam Frame only: third/fourth face button per hand, bumper.
            const char* faceLeft3 = nullptr;
            const char* faceLeft4 = nullptr;
            const char* faceRight3 = nullptr;
            const char* faceRight4 = nullptr;
            const char* bumper = nullptr;
            const char* gripAlt = nullptr; // second grip name tried (one of the two is dropped)
        };

        const RawProfileLayout kRawProfileLayouts[] =
        {
            { "/interaction_profiles/oculus/touch_controller", "thumbstick", "squeeze/value", "x", "y", "a", "b", "menu", nullptr },
            { "/interaction_profiles/facebook/touch_controller_pro", "thumbstick", "squeeze/value", "x", "y", "a", "b", "menu", nullptr },
            { "/interaction_profiles/meta/touch_controller_plus", "thumbstick", "squeeze/value", "x", "y", "a", "b", "menu", nullptr },
            { "/interaction_profiles/bytedance/pico4_controller", "thumbstick", "squeeze/value", "x", "y", "a", "b", "menu", nullptr },
            { "/interaction_profiles/hp/mixed_reality_controller", "thumbstick", "squeeze/value", "x", "y", "a", "b", "menu", "menu" },
            { "/interaction_profiles/valve/index_controller", "thumbstick", "squeeze/value", "a", "b", "a", "b", "system", "system" },
            { "/interaction_profiles/htc/vive_cosmos_controller", "joystick", "squeeze/click", "x", "y", "a", "b", "menu", nullptr },
            { "/interaction_profiles/htc/vive_focus3_controller", "thumbstick", "squeeze/click", "x", "y", "a", "b", "menu", nullptr },
            { "/interaction_profiles/microsoft/motion_controller", "thumbstick", "squeeze/click", nullptr, nullptr, nullptr, nullptr, "menu", "menu" },
            { "/interaction_profiles/htc/vive_controller", "trackpad", "squeeze/click", nullptr, nullptr, nullptr, nullptr, "menu", "menu" },
            // Steam Frame: left D-pad down/right/left/up mirrors right A/B/X/Y
            // (SteamVR frame_controller_profile.json mirror_mappings); View = left menu.
            // The extension is not in the public registry yet: component names
            // follow SteamVR's paths, SuggestProfile drops any it rejects.
            { "/interaction_profiles/valve/frame_controller", "thumbstick", "squeeze/value",
              "dpad_down", "dpad_right", "a", "b", "view", "menu",
              "dpad_left", "dpad_up", "x", "y", "bumper", "grip/value" },
        };

    inline const char *extension(int i){
        static const char *names[]={"","XR_FB_touch_controller_pro","XR_META_touch_controller_plus",
        "XR_BD_controller_interaction","XR_EXT_hp_mixed_reality_controller","","XR_HTC_vive_cosmos_controller_interaction",
        "XR_HTC_vive_focus3_controller_interaction","","",""};
        static_assert(sizeof(names)/sizeof(*names)==sizeof(kRawProfileLayouts)/sizeof(*kRawProfileLayouts),"profile extension table");
        return names[i];
    }
    enum Input { Aim,GripPose,Trigger,Squeeze,Stick,Click,Lower,Upper,Pause,Third,Fourth,Bumper,Count };
    inline std::string source(const RawProfileLayout &l,int h,int i,bool extra=true,bool alt=false){
        const char *face=nullptr;
        switch(i){
            case Aim:return "aim/pose";
            case GripPose:return "grip/pose";
            case Trigger:return "trigger/value";
            case Squeeze:return alt && l.gripAlt?l.gripAlt:l.grip;
            case Stick:return l.stick;
            case Click:face=l.stick;break;
            case Lower:face=h?l.faceRight1:l.faceLeft1;break;
            case Upper:face=h?l.faceRight2:l.faceLeft2;break;
            case Pause:if(extra)face=h?l.menuRight:l.menuLeft;break;
            case Third:if(extra)face=h?l.faceRight3:l.faceLeft3;break;
            case Fourth:if(extra)face=h?l.faceRight4:l.faceLeft4;break;
            case Bumper:if(extra)face=l.bumper;break;
        }
        return face?std::string(face)+"/click":"";
    }
    inline unsigned family(const char *path){return L4D2VR_ClassifyOpenXrInteractionProfile(path);}
    inline bool quest(const char *path){
        for(int i=0;i<3;i++)if(!strcmp(path,kRawProfileLayouts[i].profile))return true;
        return false;
    }
}
