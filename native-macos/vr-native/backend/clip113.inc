// LeftClipWristRel, vr_hands.cpp. Keep Source +Y (left) on both sides
// of the interface. Cache geometry, never the tracked controller transform.
extern "C" __attribute__((visibility("default"))) int BMVRWrist113(const char *dir,int hev,float *out){
    if(!dir||!*dir||unsigned(hev)>1||!out)return 0;
    static unsigned seen[2]{};
    static float cached[2][13];
    auto &hand=handCache[hev][0];
    if(seen[hev]!=geometry43 || !hand.tried){
        BmvrMesh mesh{};
        if(!hand.tried && !BMVRHandV27(0,dir,hev,0,0,0,&mesh,-1,0))return 0;
        const auto &a=hand.asset;
        int w=FindNameIndex(a.jointNames,"wrist_l"),m=FindNameIndex(a.jointNames,"finger_middle_0_l");
        if(size_t(w)>=a.sourceBoneBind.size()||size_t(m)>=a.sourceBoneBind.size())return 0;
        const auto world=controllerWorld(0);
        auto wrist=VrHandMath::Multiply(world,a.sourceBoneBind[w]);
        auto mid=VrHandMath::Multiply(world,a.sourceBoneBind[m]);
        float tmp[13]{},len2=0;
        for(int i=0;i<3;i++){
            tmp[i*4+3]=VrHandMath::Get(wrist,i,3);
            float d=VrHandMath::Get(mid,i,3)-tmp[i*4+3];len2+=d*d;
        }
        tmp[12]=std::sqrt(len2)/5.894f;
        if(!(tmp[12]>.0001f && tmp[12]<=4))return 0;
        for(int j=0;j<3;j++){
            float s=0;
            for(int i=0;i<3;i++){float d=VrHandMath::Get(wrist,i,j);tmp[i*4+j]=d;s+=d*d;}
            if(!(s>1e-12f))return 0;
            for(int i=0;i<3;i++)tmp[i*4+j]/=std::sqrt(s);
        }
        for(float d:tmp)if(!std::isfinite(d))return 0;
        std::memcpy(cached[hev],tmp,sizeof(tmp));seen[hev]=geometry43;
    }
    std::memcpy(out,cached[hev],sizeof(cached[hev]));return 1;
}
