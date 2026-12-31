// The drawn mesh and touch samples must come from the same palette. Use
// GloveJointWorld from vr_hands.cpp and the controller space used by DrawHands.
static bool joints29(Hand &hand,int side,bmvr29::Joint &out){
    auto world=controllerWorld(side);
    auto point=[&](int joint,Vector &v){
        return GloveJointWorld(hand.asset,hand.palette,world,joint,v);
    };
    auto &j=hand.rig.fingerJoint;
    if(hand.wrist<0)hand.wrist=FindNameIndex(hand.asset.jointNames,side?"wrist_r":"wrist_l");
    Vector wrist,knuckles(0,0,0),b,c;
    if(!point(hand.wrist,wrist)||!point(j[1][1],b)||!point(j[1][2],c))return false;
    for(int f=1;f<=4;f++){
        Vector k;
        if(!point(j[f][0],k))return false;
        knuckles=knuckles+k;
    }
    Vector tip=c+(c-b)*1.3f; // .12 tip at the nail, as in PhysicalButtonStep
    Vector palm=wrist*.4f+knuckles*(.6f/4.f);
    if(!(tip.Length()<15 && palm.Length()<15))return false;
    out={{tip.x,tip.y,tip.z},{palm.x,palm.y,palm.z}};
    return true;
}
extern "C" __attribute__((visibility("default"))) int BMVRPointV29(int pose,const char *dir,int hev,int side,
    float trigger,float grip,BmvrMesh *out,const bmvr29::Tune *t,float amount,bmvr29::Joint *anchors){
    if(!t||!anchors||(pose!=1 && pose!=2))return 0;
    if(!buildHand29(pose,dir,hev,side,trigger,grip,out,-1,0,*t,std::clamp(amount,0.f,1.f)))return 0;
    return joints29(handCache[!!hev][side],side,*anchors)?2:1;
}
