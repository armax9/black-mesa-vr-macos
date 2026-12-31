// Reuse the upstream dominant-joint, welded mesh parser directly. Only the
// current two selection buffers and two held shapes are retained by the native adapter.
#include "../../bms_osx/public/sourcevr/bmvr_pick104.h"
extern "C" __attribute__((visibility("default"))) int BMVRPickup104(const char *dir,int slot,const char *model,bmvr104::Source *out){
    if(!dir||!*dir||unsigned(slot)>3||!out||!bmvr104::path(model))return 0;
    static_assert(BmHands::kPickupMaxBones==64,"BMVR pickup palette");
    struct Cache {
        std::string name;
        Weld103 vertices;
        std::vector<uint16_t> idx;
        float bind[64][16]{};
        unsigned bones=0;
        uint64_t generation=0;
        bool posed=false;
    };
    static Cache cache[4];
    auto &c=cache[slot];
    if(c.name!=model){
        c.name=model;c.bones=0;c.vertices.axis=0;
        bmvr::basePath=dir;
        VrHandMeshAsset a;
        std::string error;float lo[3],hi[3];
        if(!BmHands::PickupMesh(model,a,lo,hi,error)||!a.IsValid()||a.jointNames.empty()||
           a.jointNames.size()>64||a.indices.empty()||a.indices.size()%3||a.indices.size()>600000||
           a.vertices.empty()||a.vertices.size()>65535)return 0;
        for(auto index:a.indices)if(index>=a.vertices.size())return 0;
        for(auto &v:a.vertices)if(v.joints[0]>=a.jointNames.size())return 0;
        c.posed=a.inverseBindMatrices.size()==a.jointNames.size()&&
               !(a.jointNames.size()==1&&a.jointNames[0]==BmHands::kPickupModelJoint);
        c.vertices.read(a);
        c.idx.swap(a.indices);
        c.bones=unsigned(a.jointNames.size());
        if(c.posed)for(unsigned j=0;j<c.bones;j++)
            for(int i=0;i<16;++i)c.bind[j][i]=a.inverseBindMatrices[j].m[i];
        ++c.generation;
    }
    if(!c.bones)return 0;
    *out={{c.vertices.verts.data(),c.idx.data(),int(c.vertices.verts.size()),int(c.idx.size()),c.vertices.axis},
           c.posed?&c.bind[0][0]:nullptr,c.bones,c.generation};
    return 1;
}
