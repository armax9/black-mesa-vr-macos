#pragma once

#include <openxr/openxr.h>

namespace quest_touch_plus {

enum class Hand { Left, Right };

inline XrQuaternionf multiply(XrQuaternionf a, XrQuaternionf b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}

// Input is the native Quest Touch Plus grip in the requested reference space.
// Enable only for an aim binding when the transport has no native aim pose.
inline XrPosef aim_from_grip(const XrPosef& grip, Hand hand) {
    const float side = hand == Hand::Left ? 1.f : -1.f;
    const XrQuaternionf offset{side * 0.009f, -0.019571f, -0.046102f, 0.f};
    const XrQuaternionf relative{-0.4995243f, -side * 0.0377755f,
                                 side * 0.0218096f, 0.8652013f};
    const auto q = grip.orientation;
    const XrQuaternionf inverse{-q.x, -q.y, -q.z, q.w};
    const auto delta = multiply(multiply(q, offset), inverse);
    return {multiply(q, relative),
            {grip.position.x + delta.x, grip.position.y + delta.y,
             grip.position.z + delta.z}};
}
}
