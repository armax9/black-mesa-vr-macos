static int heldJoints73(int hev,int side,BmvrGlovePoints *out){
    auto &hand=handCache[hev][side];
    if(hand.wrist<0)hand.wrist=FindNameIndex(hand.asset.jointNames,side?"wrist_r":"wrist_l");
    const auto &j=hand.rig.fingerJoint;
    const int indices[]={hand.wrist,j[2][0],j[2][1],j[2][2],j[0][2],j[1][2],j[1][0],j[4][0]};
    const auto world=controllerWorld(side);
    for(int i=0;i<8;i++){
        Vector p;
        if(!GloveJointWorld(hand.asset,hand.palette,world,indices[i],p))return 0;
        out->joint[i][0]=p.x;out->joint[i][1]=p.y;out->joint[i][2]=p.z;
    }
    return 1;
}

// Feed StoreLeftFistCentre the exact same palette used for the drawn hand.
// A held object has its own fixed curl. Cache joint indices, never world positions.
extern "C" __attribute__((visibility("default"))) int BMVRHoldV30(const char *dir,int hev,int side,
    float curl,float thumb,float swing,BmvrGlovePoints *out){
    if(!out || unsigned(side)>1 || unsigned(hev)>1)return 0;
    BmvrMesh mesh{};
    if(!BMVRHandV27(3,dir,hev,side,curl,curl,&mesh,thumb,swing))return 0;
    return heldJoints73(hev,side,out);
}
// Cache in controller space, keyed by side, suit and glove geometry revision.
extern "C" __attribute__((visibility("default"))) int BMVRPinch126(const char *dir,int hev,int side,BmvrGlovePoints *out,float thumb,float index){
    if(!(thumb>=-.5f && thumb<=1 && index>=-.5f && index<=1))return 0;
    static float last[2][2][2]{};

    if(!out || unsigned(side)>1 || unsigned(hev)>1)return 0;
    static unsigned seen[2][2]={};
    static BmvrGlovePoints cache[2][2];
    auto &key=last[hev][side];
    if(seen[hev][side]==geometry43 && key[0]==thumb && key[1]==index){*out=cache[hev][side];return 1;}
    BmvrMesh mesh{};
    bmvr31::Tune t;bmvr31::pinch(t,thumb,index);
    if(!BMVRPoseV31(bmvr31::PinchTuned,dir,hev,side,1,1,&mesh,&t,nullptr))return 0;
    if(!heldJoints73(hev,side,out))return 0;
    key[0]=thumb;key[1]=index;
    seen[hev][side]=geometry43;cache[hev][side]=*out;return 1;
}

extern "C" __attribute__((visibility("default"))) int BMVRPinch73(const char *dir,int hev,int side,BmvrGlovePoints *out){
    return BMVRPinch126(dir,hev,side,out,.5f,.3f);
}
