#pragma once
#include <cmath>
#include <filesystem>
#include <vector>
#include <condition_variable>
#include "../../bms_osx/public/sourcevr/bmvr_picture174.h"
void controllerSystem174(char (&out)[64]);
namespace bmvr174 {
namespace fs=std::filesystem;
bool png(const std::string&,int&,int&,std::vector<uint32_t>&);
inline bool file(const fs::path &path){
    std::error_code ec;
    return fs::is_regular_file(path,ec) && fs::file_size(path,ec)<=16u*1024*1024 && !ec;
}
inline bool local(const fs::path &root,const fs::path &name){
    if(name.empty() || name.is_absolute())return false;
    fs::path p=root;
    std::error_code ec;
    for(const auto &part:name){
        if(part=="..")return false;
        p/=part;
        if(fs::is_symlink(p,ec)||ec)return false;
    }
    return file(p);
}
inline bool valid(float x,float y,float z){
    return std::abs(x)<10000 && std::abs(y)<10000 && std::abs(z)<10000;
}
inline std::vector<fs::path> ModelRoots(){
    std::vector<fs::path> result;
    std::error_code ec;
    if(const auto *dir=getenv("BMVR_CONTROLLER_MODELS")){
        if(*dir && fs::is_directory(dir,ec))result.emplace_back(dir);
        if(*dir)return result;
    }
    auto scan=[&](fs::path steam){
        auto add=[&](fs::path path){if(fs::is_directory(path,ec))result.push_back(path);};
        add(steam/"resources/rendermodels");
        for(fs::directory_iterator i(steam/"drivers",ec),end;!ec&&i!=end;i.increment(ec)){
            std::error_code ignored;
            if(!i->is_symlink(ignored))add(i->path()/"resources/rendermodels");
        }
    };
    if(const auto *dir=getenv("BMVR_BASE_ASSETS"))
        if(*dir)scan(fs::path(dir).parent_path().parent_path()/"SteamVR");
    if(const auto *home=getenv("HOME"))
        if(*home)scan(fs::path(home)/"Library/Application Support/Steam/steamapps/common/SteamVR");
    return result;
}
}
// Avoid game logging and full Source SDK dependencies on the loader thread.
namespace Game {inline void logMsg(const char *,...){}}
