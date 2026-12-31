// vr_hands.cpp, stable-26768221.8. The local Source matrix maps column
// 1 to left in both reader and writer, so there is no intermediate Y flip.
extern "C" __attribute__((visibility("default"))) int BMVRJointsV61(int hev,int side,float *dst){
 if(!dst || unsigned(hev)>1 || unsigned(side)>1)return 0;
 auto &hand=handCache[hev][side];
 const float k=hand.asset.sourceUnitScale;
 if(!(k>0) || hand.palette.size()<16 || hand.asset.sourceBoneBind.size()<16)return 0;
 auto world=controllerWorld(side);
 const auto *custom=solved291[hev][side];
 const auto &palette=(custom && custom->size()==hand.palette.size())?*custom:hand.palette;
 for (int j = 0; j < 16; ++j)
                {
                    VrHandMatrix4 pal = VrHandMath::Identity();
                    for (int r = 0; r < 3; ++r)
                        for (int c = 0; c < 4; ++c)
                            VrHandMath::Set(pal, r, c, palette[static_cast<size_t>(j)].v[r * 4 + c]);
                    const VrHandMatrix4 M = VrHandMath::Multiply(world,
                        VrHandMath::Multiply(pal, hand.asset.sourceBoneBind[static_cast<size_t>(j)]));
                    for (int c = 0; c < 4; ++c)
                    {
     for(int r=0;r<3;r++){
       float v=VrHandMath::Get(M,r,c)*(c<3?k:1.f);
       if(!std::isfinite(v) || std::fabs(v)>(c<3?3.f:32.f))return 0;
       dst[j*12+r*4+c]=v;
     }
   }
 }
 return 1;
}
