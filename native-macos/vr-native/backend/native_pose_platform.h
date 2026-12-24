#pragma once
#include "native_hand_platform.h"
#include "openxr_bridge_protocol.h"
#include <vector>
#include <fstream>
#include <chrono>
#include <sys/stat.h>
#include <string>
#include <cstdint>
#include <cctype>
// Only the OS services used by vr_pose_edit.cpp. Keep Windows profiles
// read-only. A missing native file selects defaults or explicit import.
using DWORD=uint32_t;
struct FILETIME {uint64_t dwLowDateTime=0,dwHighDateTime=0;};
struct WIN32_FILE_ATTRIBUTE_DATA {FILETIME ftLastWriteTime;};
constexpr int GetFileExInfoStandard=0;
static inline DWORD GetTickCount(){
    using namespace std::chrono;
    return DWORD(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
static inline bool GetFileAttributesExA(const char* path,int,WIN32_FILE_ATTRIBUTE_DATA* out){
    struct stat s{};
    if(!path || !*path || stat(path,&s) || !S_ISREG(s.st_mode) || s.st_size>2*1024*1024)return false;
    out->ftLastWriteTime={uint64_t(s.st_mtimespec.tv_sec),uint64_t(s.st_mtimespec.tv_nsec)^(uint64_t(s.st_ino)<<30)};
    return true;
}
#include <unistd.h>
namespace bmvr {
inline std::string VrFilePath(const char* key){
    if(!strcmp(key,"hand_frames.txt")){
        const char *dir=std::getenv("BMVR_FRAME_EXPORT_DIR");
        return dir && *dir?std::string(dir)+"/hand_frames.txt":std::string();
    }
    const char* profile=std::getenv("BMVR_HAND_PROFILE");
    const char* config=std::getenv("BMVR_WINDOWS_CONFIG");
    if(config && *config){
        std::string home=config;home.resize(home.find_last_of('/')+1);
        std::string source=home+key;
        std::error_code ec; if(std::filesystem::is_regular_file(std::filesystem::path(source),ec))return source;
    }
    return profile?profile:"";
}

inline bool SaveHandFrames(const std::string& path,const std::string& data){
    if(path.empty())return false;
    struct stat s{};
    if(lstat(path.c_str(),&s)==0 && !S_ISREG(s.st_mode))return false;
    std::string temp=path+".XXXXXX";
    int fd=mkstemp(temp.data());
    if(fd<0)return false;
    bool ok=write(fd,data.data(),data.size())==ssize_t(data.size());
    if(close(fd)!=0)ok=false;
    if(ok && rename(temp.c_str(),path.c_str())==0)return true;
    unlink(temp.c_str());return false;
}
namespace ctlmodel {
namespace {
#include "vr_controller_candidates.inc"
}
inline bool FindModelDir(uint32_t family,const char* sys,int hand,std::string& value){
    const char* root=getenv("BMVR_CONTROLLER_MODELS");
    value.clear();
    if(!root || !*root || hand<0 || hand>1)return false;
    namespace fs=std::filesystem;
    std::error_code ec;
    fs::path base(root);
    if(!fs::is_directory(base,ec))return false;
    // Explicit, local model root. No registry or OS-wide scans.
    if(family==L4D2VR_OPENXR_CONTROLLER_FAMILY_HP_G2 || TextHas(sys,"Mixed Reality") ||
       TextHas(sys,"Reverb") || TextHas(sys,"WMR")){
        for(fs::directory_iterator it(base,ec),end;!ec && it!=end;it.increment(ec)){
            const auto &dir=it->path();
            if(dir.filename().string().rfind("controller_",0)!=0)continue;
            std::error_code err;
            const auto path=dir/"controller.json";
            if(!fs::is_regular_file(path,err) || fs::file_size(path,err)>2*1024*1024 || err)continue;
            std::ifstream in(path);
            std::string text((std::istreambuf_iterator<char>(in)),{});
            const bool left=text.find("\"X\"")!=std::string::npos || text.find("\"Y\"")!=std::string::npos;
            const bool right=text.find("\"A\"")!=std::string::npos || text.find("\"B\"")!=std::string::npos;
            if((hand?right:left) && left!=right){value=dir.string();return true;}
        }
    }
    for(const auto &n:Candidates(family,sys?sys:"",hand)){
        const auto dir=base/n;
        if(fs::is_regular_file(dir/(n+".json"),ec)){value=dir.string();return true;}
    }
    return false;
}
}
}

// Reuse the author's parser under PoseEdit::g_Lock. An absent value
// inherits the native profile, including when a live edit is removed.
#include <cmath>
namespace bmvr {
    inline float g_CarryFlareScale=NAN;
    inline float g_CarryFlareTilt=NAN;
    inline float g_CarryFlareSideTilt=NAN;
    inline float g_CarryFlareGrip=NAN;
    inline float g_CarryFlareForward=NAN;
    inline float g_CarryFlareUp=NAN;
    inline float g_CarryFlareLeft=NAN;
    inline float g_CarryFlareFingerCurl=NAN;
    inline float g_CarryFlareIndexCurl=NAN;
    inline float g_CarryFlareThumbCurl=NAN;
    inline float g_CarryFlareThumbSwing=NAN;
    inline void clearFlare251(){
        g_CarryFlareScale=g_CarryFlareTilt=g_CarryFlareSideTilt=g_CarryFlareGrip=g_CarryFlareForward=g_CarryFlareUp=g_CarryFlareLeft=g_CarryFlareFingerCurl=g_CarryFlareIndexCurl=g_CarryFlareThumbCurl=g_CarryFlareThumbSwing=NAN;
    }
}
