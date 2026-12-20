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
                    LoadHand(roots,names,h,bmvr174::width,bmvr174::height,next->hand[h]);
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
    int fetch(int f,int h,int known,bmvr174::Picture *out){
        if(h<0||h>1||f<0||!out)return 0;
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
extern "C" __attribute__((visibility("default"))) int BMVRPicture174(int f,int h,int known,bmvr174::Picture *out){
    static Pictures174 pictures;
    try{return pictures.fetch(f,h,known,out);}catch(...){return 0;}
}
