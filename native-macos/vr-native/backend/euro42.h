#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
// Source: black-mesa-vr, c29e4ec, src/vr.cpp. Only changed the parameter
// types and made strength per-frame. One filter per controller and space.
namespace bmvr42 {
    struct EuroPose
    {
        bool have = false;
        int64_t time = 0;
        float pos[3]{}, rot[4]{ 0, 0, 0, 1 };      // filtered
        float rawPos[3]{}, rawRot[4]{ 0, 0, 0, 1 }; // last raw sample
        float speed = 0.f, angSpeed = 0.f;          // filtered derivatives
    };


    inline float EuroAlpha(float cutoffHz, float dt)
    {
        const float tau = 1.f / (2.f * 3.14159265f * cutoffHz);
        return 1.f / (1.f + tau / dt);
    }

    template<class P> inline void SmoothControllerPose(P& d, EuroPose& f,float strength)
    {
        if (!d.valid || !d.active)
        {
            f.have = false;
            return;
        }
        float q[4] = { d.orientation[0], d.orientation[1], d.orientation[2], d.orientation[3] };
        const double dtd = (d.displayTime - f.time) * 1e-9;
        if (!f.have || dtd > 0.25 || dtd < 0.0)
        {
            f.have = true;
            f.time = d.displayTime;
            std::memcpy(f.pos, d.position, sizeof(f.pos));
            std::memcpy(f.rot, q, sizeof(f.rot));
            std::memcpy(f.rawPos, d.position, sizeof(f.rawPos));
            std::memcpy(f.rawRot, q, sizeof(f.rawRot));
            f.speed = f.angSpeed = 0.f;
            return;
        }
        if (dtd > 1e-5)
        {
            const float dt = static_cast<float>(dtd);
            // Raw speeds (m/s, rad/s), low-passed at 1 Hz.
            float dp = 0.f;
            for (int k = 0; k < 3; ++k)
                dp += (d.position[k] - f.rawPos[k]) * (d.position[k] - f.rawPos[k]);
            float dq = std::fabs(q[0] * f.rawRot[0] + q[1] * f.rawRot[1] + q[2] * f.rawRot[2] + q[3] * f.rawRot[3]);
            const float ang = 2.f * std::acos(std::clamp(dq, 0.f, 1.f));
            const float aD = EuroAlpha(1.f, dt);
            f.speed += (std::sqrt(dp) / dt - f.speed) * aD;
            f.angSpeed += (ang / dt - f.angSpeed) * aD;
            const float s = std::clamp(strength, 0.f, 1.f);
            const float minCut = 3.f + (0.4f - 3.f) * s;
            const float aP = EuroAlpha(minCut + 6.f * f.speed, dt);
            const float aR = EuroAlpha(minCut + 0.8f * f.angSpeed, dt);
            for (int k = 0; k < 3; ++k)
                f.pos[k] += (d.position[k] - f.pos[k]) * aP;
            // nlerp toward the raw orientation (same hemisphere).
            const float sign = (q[0] * f.rot[0] + q[1] * f.rot[1] + q[2] * f.rot[2] + q[3] * f.rot[3]) < 0.f ? -1.f : 1.f;
            float len = 0.f;
            for (int k = 0; k < 4; ++k)
            {
                f.rot[k] += (q[k] * sign - f.rot[k]) * aR;
                len += f.rot[k] * f.rot[k];
            }
            len = std::sqrt(len);
            if (len > 1e-6f)
                for (int k = 0; k < 4; ++k)
                    f.rot[k] /= len;
            f.time = d.displayTime;
            std::memcpy(f.rawPos, d.position, sizeof(f.rawPos));
            std::memcpy(f.rawRot, q, sizeof(f.rawRot));
        }
        // Same sample read again: the same smoothed pose.
        std::memcpy(d.position, f.pos, sizeof(f.pos));
        std::memcpy(d.orientation, f.rot, sizeof(f.rot));
    }

}
