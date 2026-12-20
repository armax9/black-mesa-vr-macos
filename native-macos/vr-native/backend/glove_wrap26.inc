// Imported from vr_hands.cpp and vr_hands.h c29e4ec. See audit/import26.py.
struct VrGloveRungXform
{
    bool valid = false;
    float R[3][3]{};
    Vector from{}, to{};
    Vector Point(const Vector& p) const
    {
        const Vector d = p - from;
        return Vector(R[0][0] * d.x + R[0][1] * d.y + R[0][2] * d.z + to.x,
            R[1][0] * d.x + R[1][1] * d.y + R[1][2] * d.z + to.y,
            R[2][0] * d.x + R[2][1] * d.y + R[2][2] * d.z + to.z);
    }
    Vector Dir(const Vector& v) const
    {
        return Vector(R[0][0] * v.x + R[0][1] * v.y + R[0][2] * v.z,
            R[1][0] * v.x + R[1][1] * v.y + R[1][2] * v.z,
            R[2][0] * v.x + R[2][1] * v.y + R[2][2] * v.z);
    }
};
    void WrapGloveOnRung(const VrHandMeshAsset& asset, const std::vector<VrHandMatrixRows3x4>& palette,
        VrHandMatrix4& world, bool rightHand, const Vector& rung, const Vector& rungAxis, bool eitherWay,
        float rollDeg, float tiltDeg, VrGloveRungXform& xf, const Vector& wheelAxis = Vector(0.f, 0.f, 0.f),
        float shiftKnuckles = 0.f, float shiftWrist = 0.f, bool newGrip=false)
    {
        const char* suf = rightHand ? "r" : "l";
        auto idx = [&](const char* base) { return FindNameIndex(asset.jointNames, std::string(base) + suf); };
        static const VrHandMeshAsset* s_asset[2] = { nullptr, nullptr };
        static int s_j[2][5];
        const int h = rightHand ? 1 : 0;
        if (s_asset[h] != &asset)
        {
            s_asset[h] = &asset;
            s_j[h][0] = idx("finger_index_0_");
            s_j[h][1] = idx("finger_pinky_0_");
            s_j[h][2] = idx("finger_middle_0_");
            s_j[h][3] = idx("finger_middle_1_");
            s_j[h][4] = idx("finger_middle_2_");
        }
        Vector p[5];
        for (int k = 0; k < 5; ++k)
            if (!GloveJointWorld(asset, palette, world, s_j[h][k], p[k]))
                return;
        Vector a = p[0] - p[1];
        if (VectorNormalize(a) < 1e-3f)
            return;
        Vector axis = rungAxis;
        bool freshGrab = true;
        {
            static float s_sign[2] = { 1.f, 1.f };
            static uint32_t s_seenMs[2] = { 0, 0 };
            const uint32_t nowMs = uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
            const float d = a.Dot(rungAxis);
            if (!eitherWay)
                s_seenMs[h] = 0;
            else
            {
                const bool fresh = newGrip || !s_seenMs[h] || nowMs - s_seenMs[h] > 250;
                freshGrab = fresh;
                if (fresh)
                    s_sign[h] = d >= 0.f ? 1.f : -1.f;
                else if (s_sign[h] * d < -0.25f)
                    s_sign[h] = -s_sign[h];
                s_seenMs[h] = nowMs ? nowMs : 1;
                axis = rungAxis * s_sign[h];
            }
        }
        // Curl centre: circumcentre of the middle finger's joints.
        Vector c = (p[2] + p[3] + p[4]) * (1.f / 3.f);
        {
            const Vector u = p[3] - p[2], v = p[4] - p[2];
            const Vector n = CrossProduct(u, v);
            const float n2 = n.Dot(n);
            if (n2 > 1e-4f)
                c = p[2] + (CrossProduct(n, u) * v.Dot(v) + CrossProduct(v, n) * u.Dot(u)) * (0.5f / n2);
            if ((c - p[3]).LengthSqr() > 6.f * 6.f)
                c = (p[2] + p[3] + p[4]) * (1.f / 3.f);   // nearly straight finger: no usable circle
        }
        // Rotation taking a onto axis (Rodrigues); opposite: half turn about
        // the palm normal-ish (a x (c - p[2])).
        float R[3][3];
        const Vector v = CrossProduct(a, axis);
        const float cs = a.Dot(axis);
        if (cs > -0.999f)
        {
            const float k = 1.f / (1.f + cs);
            const float r[3][3] = {
                { 1.f - (v.y * v.y + v.z * v.z) * k, -v.z + v.x * v.y * k, v.y + v.x * v.z * k },
                { v.z + v.x * v.y * k, 1.f - (v.x * v.x + v.z * v.z) * k, -v.x + v.y * v.z * k },
                { -v.y + v.x * v.z * k, v.x + v.y * v.z * k, 1.f - (v.x * v.x + v.y * v.y) * k } };
            std::memcpy(R, r, sizeof(R));
        }
        else
        {
            Vector q = CrossProduct(a, p[3] - p[2]);
            if (VectorNormalize(q) < 1e-3f)
                return;
            const float qq[3] = { q.x, q.y, q.z };
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    R[i][j] = 2.f * qq[i] * qq[j] - (i == j ? 1.f : 0.f);
        }
        // Lever grip tuning (lever_tune): the fist turned about the rung
        // axis by rollDeg, then its knuckle line tilted off the axis by
        // tiltDeg (about the curl centre -> knuckles direction).
        auto turnR = [&R](const Vector& k, float deg) {
            const float th = deg * 0.0174533f, sn = sinf(th), cn = cosf(th), ic = 1.f - cn;
            const float x = k.x, y = k.y, z = k.z;
            const float Q[3][3] = {
                { cn + x * x * ic, x * y * ic - z * sn, x * z * ic + y * sn },
                { y * x * ic + z * sn, cn + y * y * ic, y * z * ic - x * sn },
                { z * x * ic - y * sn, z * y * ic + x * sn, cn + z * z * ic } };
            float QR[3][3];
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    QR[i][j] = Q[i][0] * R[0][j] + Q[i][1] * R[1][j] + Q[i][2] * R[2][j];
            std::memcpy(R, QR, sizeof(QR));
        };
        // Mirrored for the left glove (user 2026-12-08: a tilt tuned on the
        // right hand turned the left one the same way in the world): the
        // axes (knuckle line toward the index, curl centre -> knuckles) are
        // mirror images on the two hands, so the mirror turn is the opposite angle.
        if (!rightHand)
        {
            rollDeg = -rollDeg;
            tiltDeg = -tiltDeg;
        }
        if (rollDeg != 0.f)
            turnR(axis, rollDeg);
        if (tiltDeg != 0.f)
        {
            const Vector k = (p[0] + p[1]) * 0.5f - c;
            Vector hk(R[0][0] * k.x + R[0][1] * k.y + R[0][2] * k.z,
                R[1][0] * k.x + R[1][1] * k.y + R[1][2] * k.z,
                R[2][0] * k.x + R[2][1] * k.y + R[2][2] * k.z);
            hk -= axis * hk.Dot(axis);
            if (VectorNormalize(hk) > 1e-3f)
                turnR(hk, tiltDeg);
        }
        float M[3][4];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                M[i][j] = VrHandMath::Get(world, i, j);
        // Wheel (user 2026-12-07, tester video: the hand still snapped upside
        // down turning with both hands): a hand on a wheel is clamped to the
        // rim and turns with it. The glove's pose found at the grab is kept
        // in the rim's frame (along the rim, wheel axis) for the whole hold,
        // so twisting the controller during a turn cannot flip it; a new
        // grab (hand over hand) takes the controller's pose again. Levers:
        // no wheel axis, the glove follows the controller as before.
        {
            static float s_rel[2][3][3];
            static bool s_relOk[2] = { false, false };
            Vector e3 = wheelAxis;
            Vector e1 = rungAxis - e3 * rungAxis.Dot(e3);
            const bool wheel = VectorNormalize(e3) > 0.5f && VectorNormalize(e1) > 0.5f;
            float s = std::sqrt(M[0][0] * M[0][0] + M[1][0] * M[1][0] + M[2][0] * M[2][0]);
            if (!wheel || s < 1e-6f)
                s_relOk[h] = false;
            else
            {
                const Vector e2 = CrossProduct(e3, e1);
                const float F[3][3] = { { e1.x, e2.x, e3.x }, { e1.y, e2.y, e3.y }, { e1.z, e2.z, e3.z } };
                float Mr[3][3];
                for (int i = 0; i < 3; ++i)
                    for (int j = 0; j < 3; ++j)
                        Mr[i][j] = M[i][j] / s;
                if (freshGrab || !s_relOk[h])
                {
                    // rel = F^T (R Mr)
                    float G[3][3];
                    for (int i = 0; i < 3; ++i)
                        for (int j = 0; j < 3; ++j)
                            G[i][j] = R[i][0] * Mr[0][j] + R[i][1] * Mr[1][j] + R[i][2] * Mr[2][j];
                    for (int i = 0; i < 3; ++i)
                        for (int j = 0; j < 3; ++j)
                            s_rel[h][i][j] = F[0][i] * G[0][j] + F[1][i] * G[1][j] + F[2][i] * G[2][j];
                    s_relOk[h] = true;
                }
                else
                {
                    // R = (F rel) Mr^T
                    float G[3][3];
                    for (int i = 0; i < 3; ++i)
                        for (int j = 0; j < 3; ++j)
                            G[i][j] = F[i][0] * s_rel[h][0][j] + F[i][1] * s_rel[h][1][j] + F[i][2] * s_rel[h][2][j];
                    for (int i = 0; i < 3; ++i)
                        for (int j = 0; j < 3; ++j)
                            R[i][j] = G[i][0] * Mr[j][0] + G[i][1] * Mr[j][1] + G[i][2] * Mr[j][2];
                }
            }
        }
        // A held glove turning more than 90 deg in one frame = a visible snap.

        const float t[3] = { M[0][3] - c.x, M[1][3] - c.y, M[2][3] - c.z };
        // Lever grip tuning: the fist shifted in its own frame (user
        // 2026-12-08: the hand slides round a lever bar like a rung, so the
        // tuning must go with the hand, not with the turning handle):
        // toward the knuckles (curl centre -> knuckle middle, square to the
        // bar) and toward the wrist (square to both).
        Vector target = rung;
        if (shiftKnuckles != 0.f || shiftWrist != 0.f)
        {
            auto rot = [&R](const Vector& v) {
                return Vector(R[0][0] * v.x + R[0][1] * v.y + R[0][2] * v.z,
                    R[1][0] * v.x + R[1][1] * v.y + R[1][2] * v.z,
                    R[2][0] * v.x + R[2][1] * v.y + R[2][2] * v.z);
            };
            Vector ek = rot((p[0] + p[1]) * 0.5f - c);
            ek -= axis * ek.Dot(axis);
            Vector ew = rot(Vector(t[0], t[1], t[2]));   // curl centre -> glove origin (wrist)
            ew -= axis * ew.Dot(axis);
            if (VectorNormalize(ek) > 1e-3f)
            {
                ew -= ek * ew.Dot(ek);
                if (VectorNormalize(ew) < 1e-3f)
                    ew = CrossProduct(axis, ek);
                target += ek * shiftKnuckles + ew * shiftWrist;
            }
        }
        const float dst[3] = { target.x, target.y, target.z };
        std::memcpy(xf.R, R, sizeof(R));
        xf.from = c;
        xf.to = target;
        xf.valid = true;
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
                VrHandMath::Set(world, i, j, R[i][0] * M[0][j] + R[i][1] * M[1][j] + R[i][2] * M[2][j]);
            VrHandMath::Set(world, i, 3, R[i][0] * t[0] + R[i][1] * t[1] + R[i][2] * t[2] + dst[i]);
        }
    }
