// Serialize tiny hint snapshots away from the render thread; flush on runtime unload.
#include <dispatch/dispatch.h>
#include <unistd.h>
namespace bmvr82io {
struct Job {char path[1200],text[1600];};
static dispatch_queue_t writer(){static dispatch_queue_t q=dispatch_queue_create("bmvr.hints",DISPATCH_QUEUE_SERIAL);return q;}
static void writeJob(void *opaque){
    Job *j=(Job*)opaque;
    char tmp[1220];snprintf(tmp,sizeof(tmp),"%s.XXXXXX",j->path);
    int fd=mkstemp(tmp);
    if(fd>=0){
        FILE *f=fdopen(fd,"wb");
        if(f){
            bool ok=fputs(j->text,f)>=0;
            if(fclose(f)||!ok||rename(tmp,j->path))unlink(tmp);
        }else{close(fd);unlink(tmp);}
    }
    delete j;
}
static void drain(){dispatch_sync_f(writer(),nullptr,[](void*){});}
}
extern "C" __attribute__((visibility("default"))) void BMVRHints82(const char *path,const char *text){
    if(!path || !text){bmvr82io::drain();return;}
    auto *j=new bmvr82io::Job;
    if(strlen(path)>=sizeof(j->path)||strlen(text)>=sizeof(j->text)){delete j;return;}
    strcpy(j->path,path);strcpy(j->text,text);
    dispatch_async_f(bmvr82io::writer(),j,bmvr82io::writeJob);
}
