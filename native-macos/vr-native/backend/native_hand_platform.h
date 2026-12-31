#pragma once
#include "bmvr_gamefiles.h"
#include <strings.h>
#include <cstdlib>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
namespace bmvr {
inline std::string basePath;
inline const char* GameDirPath(){ return basePath.c_str(); }
inline bool campaign63(const char* key){
 auto path=std::filesystem::path(basePath);
 if(!path.has_filename())path=path.parent_path();
 return strcasecmp(path.filename().string().c_str(),key)==0;
}
inline bool IsBlueShift(){return campaign63("bshift");}
inline bool IsAzureSheepReborn(){return campaign63("asheep_reborn");}
inline bool IsBmMilitary(){return campaign63("bmmilitary");}
inline std::filesystem::path BaseAssets63(){
 auto p=std::filesystem::path(basePath);
 if(!p.has_filename())p=p.parent_path();
 // The Steam tool runs in a private game tree. Workshop content lives
 // beside the retail library, including when the base campaign is active.
 const char* root=std::getenv("BMVR_BASE_ASSETS");
 if(root && *root)return std::filesystem::path(root);
 if(campaign63("bms"))return p;
 return p.parent_path()/"bms";
}
inline constexpr bool g_ArmClip=true;
inline constexpr float g_ArmClipCuff=1.7f;
inline bool ModArmRig(){return IsBlueShift() || IsAzureSheepReborn() || IsBmMilitary();}
inline constexpr float g_GunHandCuff=1.5f,g_GunHandStumpWidth=.7f;
}
namespace Game {
template<class... A> void logMsg(const char* fmt,A... values){
 std::fprintf(stderr,fmt,values...);std::fputc('\n',stderr);
}
}
