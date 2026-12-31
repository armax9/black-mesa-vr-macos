// FitGloveToHandle from stable-26768221.12, native display time.
    struct GloveFit
    {
        const VrHandMeshAsset* asset = nullptr;
        FingerFit::Hand hand;
        // The last answer, for the same glove against the same handle.
        FingerFit::Handle handle;
        FingerFit::M34 in, out;      // glove -> handle's axes
        FingerFit::Joints want, now;
        float seconds = 0.f;
        bool held = false;
        float dialSign = 1.f;
        float wrist = 0.f, wristAt = 0.f;   // a handle the hand turns about (Turned): where the wrist is, and in the last answer
        float age = 0.f;                    // seconds since the grab
        std::vector<VrHandMatrixRows3x4> from;   // the glove's fingers at the grab (kEaseIn)
    };
    GloveFit g_GloveFit[2];

    FingerFit::M34 ToFit(const VrHandMatrix4& m)
    {
        FingerFit::M34 o;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 4; ++c)
                o.m[r][c] = VrHandMath::Get(m, r, c);
        return o;
    }

    void FitGloveToHandle(const VrHandMeshAsset& asset, const HandRig& rig, const FingerFit::Handle& hd, bool wheel, const VrHandMatrix4& free,
        VrHandMatrix4& world, std::vector<VrHandMatrixRows3x4>& palette, VrGloveRungXform& xf, float seconds)
    {
        using namespace FingerFit;
        GloveFit& g = g_GloveFit[rig.rightHand ? 1 : 0];
        if (!rig.valid || !rig.valveBiped)
            return;
        if (g.asset != &asset)
        {
            g = GloveFit{};
            g.asset = &asset;
            std::vector<M34> bind;
            for (const VrHandMatrix4& m : asset.bindMatrices)
                bind.push_back(ToFit(m));
            g.hand.Build(rig.rightHand, rig.fingerJoint, asset.jointParents, bind, static_cast<int>(asset.vertices.size()), [&](int i, V3& p, int& j) {
                const VrHandVertex& v = asset.vertices[static_cast<size_t>(i)];
                int b = 0;
                for (int k = 1; k < 4; ++k)
                    if (v.weights[k] > v.weights[b])
                        b = k;
                p = { v.position[0], v.position[1], v.position[2] };
                j = v.joints[b];
            });
            
        }
        if (!g.hand.ok)
            return;
        const bool dial = Pinched(hd.section);
        const TurnGrips turning = TurnGripsOf(hd.section);
        const M34 start = ToFit(world);
        // Both in the handle's axes: a glove that turns with its handle keeps its answer.
        auto local = [&hd](const M34& w) {
            M34 o;
            const V3 ax[3] = { hd.ex, hd.ey, hd.ez };
            for (int r = 0; r < 3; ++r)
            {
                for (int c = 0; c < 3; ++c)
                    o.m[r][c] = ax[r].x * w.m[0][c] + ax[r].y * w.m[1][c] + ax[r].z * w.m[2][c];
                o.m[r][3] = Dot(ax[r], w.Origin() - hd.o);
            }
            return o;
        };
        
        const float dt = seconds - g.seconds;
        const bool fresh = !g.held || dt > 0.25f || dt < 0.f || g.handle.section != hd.section;
        const M34 in = local(start);
        float moved = fresh ? 1.f : 0.f;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)   // where the glove is along its palm does not matter, only its turn
                moved = std::max(moved, std::fabs(in.m[r][c] - g.in.m[r][c]) / Len(start.Dir({ 1.f, 0.f, 0.f })));
        if (fresh && dial)
        {
            // The fingers lie across the ridge, either way: the way the arm can come from. The controller's
            // own finger direction counts, then up, and toward the other hand's side (seen facing the knob).
            const V3 up{ 0.f, 0.f, 1.f };
            const V3 inward = Cross(hd.ex * -1.f, up) * (rig.rightHand ? -1.f : 1.f);
            const V3 want = Unit(ToFit(free).Dir(g.hand.fingers)) * 2.f + up + inward * 0.6f;
            M34 w = start;
            Dial(g.hand, hd, 1.f, w);
            g.dialSign = Dot(w.Dir(g.hand.fingers), want) >= 0.f ? 1.f : -1.f;
        }
        // Slid along its bar (the other hand joined or let go): another thickness, or a post beside the fingers now.
        const bool slid = std::fabs(hd.along - g.handle.along) > 0.05f || hd.post != g.handle.post;
        if (turning.n)
        {
            // Followed past half a turn, so a hand behind the door stays at the end it went out at.
            const float at = WristRound(g.hand, hd, start);
            const float around = fresh ? 0.5f * (turning.row[0].wrist + turning.row[turning.n - 1].wrist) : g.wrist;
            g.wrist = around + std::remainder(at - around, 360.f);
        }
        if (turning.n ? fresh || std::fabs(g.wrist - g.wristAt) > 0.05f : (dial || wheel) ? fresh : moved > 0.002f || slid)
        {
            Handle h = hd;   // the same handle at the axes themselves
            h.o = {};
            h.ex = { 1.f, 0.f, 0.f };
            h.ey = { 0.f, 1.f, 0.f };
            h.ez = { 0.f, 0.f, 1.f };
            M34 w = in;
            if (turning.n)
            {
                g.want = Turned(g.hand, h, g.wrist, w);
                g.wristAt = g.wrist;
            }
            else if (dial)
                g.want = Dial(g.hand, h, g.dialSign, w);
            else
            {
                Place(g.hand, h, w);
                g.want = Close(g.hand, h, w, fresh ? nullptr : &g.want);
            }
            g.in = in;
            g.out = w;
            g.handle = hd;
        }
        // Closed from the first frame on: the hand is on the handle at once, and opened there it showed a wide open hand
        // for a frame or two on every grab (twist lock, user 2026-12-24).
        if (fresh)
        {
            g.now = g.want;
            g.from = palette;
        }
        g.age = fresh ? 0.f : g.age + dt;
        // One fixed hold (lockers, a flat knob, a door's edge): the glove goes over to its hold instead of jumping there (user 2026-12-25), from where the hand
        // is now and from its fingers at the grab.
        constexpr float kEaseIn = 0.18f;
        const float share = turning.n == 1 ? std::clamp(g.age / kEaseIn, 0.f, 1.f) : 1.f;
        const float ease = share * share * (3.f - 2.f * share);
        // Closed on such a handle, the fingers go with the turn at once: late, they would lift off it.
        const float k = fresh ? 0.f : turning.n && g.age > 0.25f ? 1.f : 1.f - std::exp(-dt / 0.045f);
        for (int f = 0; f < 5; ++f)
            for (int s = 0; s < 3; ++s)
                g.now.curl[f][s] += (g.want.curl[f][s] - g.now.curl[f][s]) * k;
        g.now.swing += (g.want.swing - g.now.swing) * k;
        g.seconds = seconds;
        g.held = true;

        M34 w;
        const V3 ax[3] = { hd.ex, hd.ey, hd.ez };
        for (int c = 0; c < 4; ++c)
        {
            const V3 v = ax[0] * g.out.m[0][c] + ax[1] * g.out.m[1][c] + ax[2] * g.out.m[2][c] + (c == 3 ? hd.o : V3{});
            w.m[0][c] = v.x;
            w.m[1][c] = v.y;
            w.m[2][c] = v.z;
        }
        // Share k of the way from a to b (the same scale), the point `pivot` in a straight line.
        auto mix = [](const M34& a, const M34& b, const V3& pivot, float k) {
            const float s = Len(b.Dir({ 1.f, 0.f, 0.f }));
            float ra[3][3], rb[3][3], ro[3][3];
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c)
                {
                    ra[r][c] = a.m[r][c] / s;
                    rb[r][c] = b.m[r][c] / s;
                }
            MagPalm::MixTurn(ra, rb, k, ro);
            M34 o;
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c)
                    o.m[r][c] = ro[r][c] * s;
            const V3 pa = a.Point(pivot), pb = b.Point(pivot);
            o.Move(pa + (pb - pa) * k - o.Point(pivot));
            return o;
        };
        // Where the free glove goes (controller model, hand HUD).
        const M34 was = ToFit(free);
        if (ease < 1.f)
            w = mix(was, w, g.hand.mid, ease);
        const M34 turn = Mul(w, [&was] {
            M34 i = FingerFit::Hand::Inverse(was);
            const V3 x = was.Dir({ 1.f, 0.f, 0.f });
            const float s2 = Dot(x, x);
            for (auto& r : i.m)
                for (float& v : r)
                    v /= s2;
            return i;
        }());
        const V3 a = was.Point(g.hand.mid), b = w.Point(g.hand.mid);
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                xf.R[r][c] = turn.m[r][c];
        xf.from = Vector(a.x, a.y, a.z);
        xf.to = Vector(b.x, b.y, b.z);
        xf.valid = true;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 4; ++c)
                VrHandMath::Set(world, r, c, w.m[r][c]);

        std::vector<M34> model(g.hand.bind);   // wrist and palm stay as they are
        for (int f = 0; f < 5; ++f)
        {
            M34 m[3];
            const M34& root = g.hand.bind[static_cast<size_t>(g.hand.parent0[f])];
            g.hand.Pose(f, root, g.now.curl[f], f ? 0.f : g.now.swing, m);
            if (ease < 1.f && g.from.size() == model.size())
            {
                // Joint by joint, so that the fingers keep their length.
                M34 to = root, from = root, out = root;
                for (int s = 0; s < 3; ++s)
                {
                    const size_t j = static_cast<size_t>(g.hand.joint[f][s]);
                    M34 p;
                    std::memcpy(p.m, g.from[j].v.data(), sizeof(p.m));
                    const M34 at = Mul(p, g.hand.bind[j]);
                    const M34 a = Mul(FingerFit::Hand::Inverse(from), at), b = Mul(FingerFit::Hand::Inverse(to), m[s]);
                    from = at;
                    to = m[s];
                    m[s] = out = Mul(out, mix(a, b, {}, ease));
                }
            }
            for (int s = 0; s < 3; ++s)
                model[static_cast<size_t>(g.hand.joint[f][s])] = m[s];
        }
        palette.resize(model.size());
        for (size_t j = 0; j < model.size(); ++j)
        {
            const M34 m = Mul(model[j], ToFit(asset.inverseBindMatrices[j]));
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 4; ++c)
                    palette[j].v[r * 4 + c] = m.m[r][c];
        }
    }

