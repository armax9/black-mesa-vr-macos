// Extracted from vr.cpp c29e4ec by import114.py.
#include "vr_clip_hand_poses_bshift.h"
namespace ClipHandPose {
const ClipHandPose::Pose& campaignPose(int id,bool blue)
{
    const int i = (id >= 0 && id < kCount) ? id : 0;
    if (!blue)
        return kPoses[i];
    // MP5 magazine: Black Mesa's grip (user 2026-12-04: Blue Shift's own
    // reload frame looked strange). Blue Shift's magazine is Black Mesa's
    // mesh: Clip_New's rigid vertices of both v_mp5.mdl (tools/mdl_anim.py)
    // are the same points, 0.000 units apart once aligned, in a bone frame
    // turned 11.44 deg; the hand rigs are the same (finger bases and lengths
    // equal to 0.001 units). So Black Mesa's fingers, and its magazine pose
    // times T (Blue Shift's Clip_New frame -> Black Mesa's, fitted on the
    // vertices).
    if (i == kMp5Mag)
    {
        static const Pose s_mp5Mag = [] {
            static const float T[12] = {
                0.999797f, -0.019670f, -0.004456f, 0.000576f,
                0.020163f, 0.980119f, 0.197384f, -8.668118f,
                0.000485f, -0.197434f, 0.980316f, -9.139543f,
            };
            Pose p = kPoses[kMp5Mag];
            float o[12];
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 4; ++c)
                    o[r * 4 + c] = p.object[r * 4 + 0] * T[c] + p.object[r * 4 + 1] * T[4 + c] + p.object[r * 4 + 2] * T[8 + c]
                        + (c == 3 ? p.object[r * 4 + 3] : 0.f);
            std::memcpy(p.object, o, sizeof(o));
            // Fingers fitted to the magazine (user screenshots 2026-12-04):
            // the thumb sank into its side (the magazine centre lands 0.19
            // units nearer the thumb than in Black Mesa); turned 12 deg away
            // it stood clear off it, so 5 deg. The four fingers curled past
            // its far edge with a gap to it: turned 8 deg towards it. Each
            // chain turns as a whole about its base joint, in the plane of
            // base -> third joint and base -> magazine centre.
            {
                const float mc[3] = { 0.00f, -0.39f, 0.94f }; // WeaponDef magCenter, Blue Shift mp5
                float c[3];
                for (int r = 0; r < 3; ++r)
                    c[r] = o[r * 4 + 0] * mc[0] + o[r * 4 + 1] * mc[1] + o[r * 4 + 2] * mc[2] + o[r * 4 + 3];
                // deg > 0: towards the magazine centre.
                auto turnChain = [&](int first, float deg) {
                    float b[3], v[3], w[3];
                    for (int r = 0; r < 3; ++r)
                    {
                        b[r] = p.fingers[first][r * 4 + 3];
                        v[r] = p.fingers[first + 2][r * 4 + 3] - b[r];
                        w[r] = c[r] - b[r];
                    }
                    float k[3] = { v[1] * w[2] - v[2] * w[1], v[2] * w[0] - v[0] * w[2], v[0] * w[1] - v[1] * w[0] };
                    const float kl = std::sqrt(k[0] * k[0] + k[1] * k[1] + k[2] * k[2]);
                    if (kl < 1e-4f)
                        return;
                    for (float& x : k)
                        x /= kl;
                    const float a = deg * (3.14159265f / 180.f);
                    const float ca = std::cos(a), sa = std::sin(a), t = 1.f - ca;
                    const float R[3][3] = {
                        { ca + k[0] * k[0] * t, k[0] * k[1] * t - k[2] * sa, k[0] * k[2] * t + k[1] * sa },
                        { k[1] * k[0] * t + k[2] * sa, ca + k[1] * k[1] * t, k[1] * k[2] * t - k[0] * sa },
                        { k[2] * k[0] * t - k[1] * sa, k[2] * k[1] * t + k[0] * sa, ca + k[2] * k[2] * t } };
                    for (int j = first; j < first + 3; ++j)
                    {
                        float* f = p.fingers[j];
                        float n[12];
                        for (int r = 0; r < 3; ++r)
                        {
                            for (int col = 0; col < 3; ++col)
                                n[r * 4 + col] = R[r][0] * f[0 * 4 + col] + R[r][1] * f[1 * 4 + col] + R[r][2] * f[2 * 4 + col];
                            n[r * 4 + 3] = b[r] + R[r][0] * (f[3] - b[0]) + R[r][1] * (f[7] - b[1]) + R[r][2] * (f[11] - b[2]);
                        }
                        std::memcpy(f, n, sizeof(n));
                    }
                };
                turnChain(0, -5.f); // thumb
                for (int first = 3; first < 15; first += 3)
                    turnChain(first, 8.f); // index, middle, ring, pinky
            }
            return p;
        }();
        return s_mp5Mag;
    }
    return kPosesBlueShift[i];
}

}
