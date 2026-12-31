// One joinable loader for the panel. Keep JSON, OBJ, PNG and software
// rasterisation off the game thread. No OpenVR session is needed.
namespace {
class Pictures174 {
    std::mutex guard;
    std::condition_variable wake;
    bool stop=false;
    int family=-1,requested=0,finished=0;
    std::string system;
    std::shared_ptr<bmvr::ctlmodel::Models> result;
    std::thread thread;
    void run(){
        std::unique_lock<std::mutex> lock(guard);
        for(;;){
            wake.wait(lock,[&]{return stop||requested!=finished;});
            if(stop)return;
            int id=requested,f=family;
            auto sys=system;
            lock.unlock();
            auto next=std::make_shared<bmvr::ctlmodel::Models>();
            try{
                auto roots=ModelRoots();
                for(int h=0;h<2 && !roots.empty();h++){
                    auto names=Candidates(f,sys.c_str(),h);
                    LoadHand(roots,names,sys.c_str(),h,next->hand[h],f);
                }
            }catch(...){next.reset();}
            lock.lock();
            if(requested==id){result=std::move(next);finished=id;}
        }
    }
public:
    ~Pictures174(){
        { std::lock_guard<std::mutex> l(guard);stop=true; }
        wake.notify_one();
        if(thread.joinable())thread.join();
    }
    int fetch(int f,int h,int known,bmvr174::Picture *out,bmvr174::Holo293 *shape=nullptr){
        if(h<0||h>1||f<0||(!out && !shape))return 0;
        char s[64];controllerSystem174(s);
        std::shared_ptr<bmvr::ctlmodel::Models> current;
        int id;
        {
            std::lock_guard<std::mutex> lock(guard);
            if(family!=f||system!=s){
                family=f;system=s;++requested;
                if(!thread.joinable())thread=std::thread([this]{run();});
                wake.notify_one();
            }
            if(finished!=requested||!result||!result->hand[h].ok)return 0;
            id=finished;
            if(known==id)return id;
            current=result;
        }
        const auto &m=current->hand[h];
        if(shape){
            // Pin this immutable generation even if the worker has been asked for a different family.
            static thread_local std::shared_ptr<const bmvr::ctlmodel::Models> owner[2];
            const auto &mesh=m.holo;
            if(!m.gripKnown || mesh.indices.empty() || mesh.indices.size()%3 || mesh.indices.size()>600000 ||
               mesh.verts.empty() || mesh.verts.size()>200000)return 0;
            owner[h]=current;
            static_assert(sizeof(mesh.verts[0])==sizeof(*shape->vertices),"controller mesh layout");
            shape->vertices=reinterpret_cast<const bmvr174::Holo293::Vertex*>(mesh.verts.data());
            shape->indices=mesh.indices.data();
            shape->count=int(mesh.verts.size());shape->ni=int(mesh.indices.size());
            memcpy(shape->first,mesh.first,sizeof shape->first);
            memcpy(shape->length,mesh.count,sizeof shape->length);
            memcpy(shape->centre,mesh.centre,sizeof shape->centre);
            memcpy(shape->radius,mesh.radius,sizeof shape->radius);
            return id;
        }
        if(!out)return 0;
        const auto &pic=m.picture;
        static_assert(bmvr174::parts==int(kPartCount),"controller part count");
        if(pic.px.size()*sizeof(uint32_t)!=sizeof(out->pixels))return 0;
        for(int i=0;i<kPartCount;i++){
            out->x[i]=pic.anchorX[i]/float(pic.w);
            out->y[i]=pic.anchorY[i]/float(pic.h);
            out->has[i]=m.has[i] && out->x[i]>=0 && out->x[i]<=1 && out->y[i]>=0 && out->y[i]<=1;
        }
        memcpy(out->pixels,pic.px.data(),sizeof(out->pixels));
        return id;
    }
};
}
static Pictures174 pictures;
extern "C" __attribute__((visibility("default"))) int BMVRHolo293(int family,int hand,bmvr174::Holo293 *out){
    try{return pictures.fetch(family,hand,0,nullptr,out);}catch(...){return 0;}
}
extern "C" __attribute__((visibility("default"))) int BMVRPicture174(int f,int h,int known,bmvr174::Picture *out){
    try{return pictures.fetch(f,h,known,out);}catch(...){return 0;}
}
