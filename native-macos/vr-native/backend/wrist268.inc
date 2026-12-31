// WristEnd from vr_hands.cpp .12. Local mesh space, actual side.
// Geometry is invalidated on live changes to the native glove parameters.
namespace {
struct VrDrawnWrist {
    Vector centre,out,palm,thumb;
    float hand,halfThumb,halfPalm;bool pack;
};
    bool WristEnd(const VrHandMeshAsset& asset, const std::vector<VrHandMatrixRows3x4>& palette, const VrHandMatrix4& world,
        const Vector& wrist, int role, VrDrawnWrist& out)
    {
        const char* const names[2][3] = { { "finger_index_0_l", "finger_middle_0_l", "finger_pinky_0_l" },
            { "finger_index_0_r", "finger_middle_0_r", "finger_pinky_0_r" } };
        Vector k[3];
        for (int i = 0; i < 3; ++i)
        {
            int j = FindNameIndex(asset.jointNames, names[role][i]);
            if (j < 0)
                j = FindNameIndex(asset.jointNames, names[1 - role][i]);
            if (!GloveJointWorld(asset, palette, world, j, k[i]))
                return false;
        }
        Vector along = k[1] - wrist;
        const float hand = VectorNormalize(along);
        out.thumb = k[0] - k[2];
        out.thumb = out.thumb - along * out.thumb.Dot(along);
        if (hand < 0.5f || VectorNormalize(out.thumb) < 0.1f)
            return false;
        out.palm = CrossProduct(along, out.thumb);
        if (role == 1)   // a right hand as seen
            out.palm = out.palm * -1.f;
        // Where the arm stops, in hand lengths from the wrist joint (once per glove): how far back it goes, and the middle of
        // its last bit across.
        struct End { const VrHandMeshAsset* asset = nullptr; size_t verts = 0; float back = 0.f, thumb = 0.f, palm = 0.f, halfThumb = 0.f, halfPalm = 0.f; };
        static End s_end[2];
        static unsigned geometry[2]{};
        if(geometry[role]!=geometry43){s_end[role]={};geometry[role]=geometry43;}
        End& e = s_end[role];
        if (e.asset != &asset || e.verts != asset.vertices.size())   // rebuilt in place
        {
            std::vector<Vector> at;   // along the arm, to the thumb's side, out of the palm
            float back = 1e9f;
            for (const auto index : asset.indices)   // what is drawn: the list has unused ones too
            {
                const VrHandVertex& v = asset.vertices[index];
                float pos[3];
                for (int r = 0; r < 3; ++r)
                    pos[r] = VrHandMath::Get(world, r, 0) * v.position[0] + VrHandMath::Get(world, r, 1) * v.position[1]
                        + VrHandMath::Get(world, r, 2) * v.position[2] + VrHandMath::Get(world, r, 3);
                Vector p=Vector(pos[0],pos[1],pos[2])-wrist;
                at.push_back(Vector(p.Dot(along), p.Dot(out.thumb), p.Dot(out.palm)) * (1.f / hand));
                back = (std::min)(back, at.back().x);
            }
            // The cut is not straight: how far the arm goes on each side of it, and of those the third furthest.
            constexpr int kSides = 8;
            float side[kSides];
            std::fill(side, side + kSides, 1e9f);
            Vector mid(0.f, 0.f, 0.f);
            int n = 0;
            for (const Vector& p : at)
                if (p.x < back + 0.2f)
                {
                    mid += p;
                    ++n;
                }
            mid = mid * (1.f / (std::max)(n, 1));
            for (const Vector& p : at)
            {
                const float y = p.y - mid.y, z = p.z - mid.z;
                if (y * y + z * z < 0.12f * 0.12f)
                    continue;   // the lid over the cut
                float& s = side[static_cast<int>((std::atan2(z, y) / 6.2831853f + 1.f) * kSides) % kSides];
                s = (std::min)(s, p.x);
            }
            std::sort(side, side + kSides);
            if (side[2] < 1e8f)
                back = side[2];
            Vector lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            for (const Vector& p : at)
                if (p.x < back + 0.2f)
                {
                    lo.y=std::min(lo.y,p.y);hi.y=std::max(hi.y,p.y);
                    lo.z=std::min(lo.z,p.z);hi.z=std::max(hi.z,p.z);
                }
            if(!(hi.y>lo.y && hi.z>lo.z))return false;
            e = { &asset, asset.vertices.size(), back, 0.5f * (lo.y + hi.y), 0.5f * (lo.z + hi.z), 0.5f * (hi.y - lo.y), 0.5f * (hi.z - lo.z) };
            // A wrist is wider than thick; a slanted cut hides that (the right glove's is nearly round).
            constexpr float kWiderBy = 1.3f;
            if (e.halfThumb < e.halfPalm * kWiderBy)
            {
                const float mean = std::sqrt(e.halfThumb * e.halfPalm), k = std::sqrt(kWiderBy);
                e.halfThumb = mean * k;
                e.halfPalm = mean / k;
            }
        }
        out.out = along * -1.f;
        out.hand = hand;
        out.halfThumb = e.halfThumb * hand;
        out.halfPalm = e.halfPalm * hand;
        out.pack = false;
        out.centre = wrist + (along * e.back + out.thumb * e.thumb + out.palm * e.palm) * hand;
        return true;
    }


}
extern "C" __attribute__((visibility("default"))) int BMVRWrist268(int hev,int side,const BmvrMesh *mesh,float *dst){
    if(!dst || !mesh || !mesh->indices || unsigned(side)>1 || unsigned(hev)>1)return 0;
    int actual=side;
    if(side && mesh->indices==handCache[hev][0].asset.indices.data())actual=0;
    auto &h=handCache[hev][actual];
    if(mesh->indices!=h.asset.indices.data() || h.palette.empty())return 0;
    if(h.wrist<0)h.wrist=FindNameIndex(h.asset.jointNames,actual?"wrist_r":"wrist_l");
    auto world=controllerWorld(actual);
    Vector w;
    VrDrawnWrist end{};
    if(!GloveJointWorld(h.asset,h.palette,world,h.wrist,w) ||
       !WristEnd(h.asset,h.palette,world,w,actual,end))return 0;
    for(const Vector *v:{&end.centre,&end.out,&end.palm,&end.thumb}){
        *dst++=v->x; *dst++=actual==side?v->y:-v->y; *dst++=v->z;
    }
    *dst++=end.hand; *dst++=end.halfThumb; *dst=end.halfPalm;
    return end.halfPalm>.01f && end.halfThumb>.01f;
}
