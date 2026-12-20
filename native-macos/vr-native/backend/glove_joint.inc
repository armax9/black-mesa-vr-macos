// Imported from stable-26768221.8 vr_hands.cpp by audit/import16.py.
    bool GloveJointWorld(const VrHandMeshAsset& asset, const std::vector<VrHandMatrixRows3x4>& palette,
        const VrHandMatrix4& world, int j, Vector& out)
    {
        if (j < 0 || static_cast<size_t>(j) >= palette.size() || static_cast<size_t>(j) >= asset.bindMatrices.size())
            return false;
        const VrHandMatrix4& bind = asset.bindMatrices[static_cast<size_t>(j)];
        const float b[3] = { VrHandMath::Get(bind, 0, 3), VrHandMath::Get(bind, 1, 3), VrHandMath::Get(bind, 2, 3) };
        const auto& r = palette[static_cast<size_t>(j)].v;
        float m[3];
        for (int row = 0; row < 3; ++row)
            m[row] = r[row * 4 + 0] * b[0] + r[row * 4 + 1] * b[1] + r[row * 4 + 2] * b[2] + r[row * 4 + 3];
        float w[3];
        for (int row = 0; row < 3; ++row)
            w[row] = VrHandMath::Get(world, row, 0) * m[0] + VrHandMath::Get(world, row, 1) * m[1]
                + VrHandMath::Get(world, row, 2) * m[2] + VrHandMath::Get(world, row, 3);
        out = Vector(w[0], w[1], w[2]);
        return true;
    }
