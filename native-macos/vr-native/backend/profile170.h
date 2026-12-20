#pragma once
#include "profiles84.h"
// OpenXRHelper64, c29e4ec. Use the same layout lookup and RawPresentBits
// after resolving the profile. A temporarily inactive action is not a new layout.
namespace bmvr84 {
        inline const RawProfileLayout* FindRawProfileLayout(const char* profilePath)
        {
            if (!profilePath)
                return nullptr;
            for (const RawProfileLayout& l : kRawProfileLayouts)
                if (std::strcmp(l.profile, profilePath) == 0)
                    return &l;
            return nullptr;
        }
    inline uint32_t present170(const RawProfileLayout* l, uint32_t hand)
    {
        if (!l)
            return 0;
        uint32_t bits = L4D2VR_RAW_BUTTON_STICK_CLICK_PRESENT;
        if (l->grip)
            bits |= L4D2VR_RAW_BUTTON_GRIP_PRESENT;
        if (hand == L4D2VR_OPENXR_HAND_LEFT ? l->faceLeft1 != nullptr : l->faceRight1 != nullptr)
            bits |= L4D2VR_RAW_BUTTON_FACE1_PRESENT;
        if (hand == L4D2VR_OPENXR_HAND_LEFT ? l->faceLeft2 != nullptr : l->faceRight2 != nullptr)
            bits |= L4D2VR_RAW_BUTTON_FACE2_PRESENT;
        if (hand == L4D2VR_OPENXR_HAND_LEFT ? l->faceLeft3 != nullptr : l->faceRight3 != nullptr)
            bits |= L4D2VR_RAW_BUTTON_FACE3_PRESENT;
        if (hand == L4D2VR_OPENXR_HAND_LEFT ? l->faceLeft4 != nullptr : l->faceRight4 != nullptr)
            bits |= L4D2VR_RAW_BUTTON_FACE4_PRESENT;
        if (l->bumper)
            bits |= L4D2VR_RAW_BUTTON_BUMPER_PRESENT;
        return bits;
    }

    struct Profiles170 {
        uint64_t ids[2]{};
        unsigned type[2]{};
        unsigned present[2]{};
        unsigned touchMask=0;
        bool set(unsigned hand, uint64_t id, const char* path){
            const auto old=ids[hand];
            ids[hand]=id;
            type[hand]=id&&path?family(path):0;
            present[hand]=present170(id?FindRawProfileLayout(path):nullptr,hand);
            touchMask&=~(1u<<hand);
            if(id&&path&&quest(path))touchMask|=1u<<hand;
            return old!=id;
        }
        // OpenXrInputBridge::CurrentControllerFamily picks the last known hand.
        unsigned active() const {return type[1]?type[1]:type[0];}
    };
}
