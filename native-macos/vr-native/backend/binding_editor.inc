// Use the original mapper for both gameplay and editing. Each physical layout
// has its own override file; leave the legacy default path valid.

static std::string bindFile(int layout){
 const char* path=getenv("BMVR_NATIVE_BINDS");
 if(!path||!*path)return {};
 auto base=std::string(path);
 if(family84!=L4D2VR_OPENXR_CONTROLLER_FAMILY_TOUCH)base+="."+std::string(L4D2VR_ControllerFamilyName(family84));
 return base+(layout==2?".left":layout==1?".jump":"");
}
static bool canOpenPanel(){
 // Inactive stick directions and buttons from other controllers cannot open this panel.
 if(noFaces84())return true; // Left menu hold is fixed by ButtonMapper.
 for(int hand=0;hand<2;hand++)for(int i=0;i<bmvr::kBindInputCount;i++){
  auto input=static_cast<bmvr::BindInput>(i);
  if(!bmvr::BindInputExists(family84,slots84()==18?0xffff0000u:0u,hand,input))continue;
  auto slot=bmvr::EffectiveBind(family84,hand,input);
  if(slot.press==bmvr::BindAction::VrSettings||slot.hold==bmvr::BindAction::VrSettings)return true;
 }
 return false;
}
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
static bool writeBinds(){
 auto path=bindFile(currentLayout);
 if(path.empty())return false;
 std::vector<std::pair<std::string,std::string>> values;
 std::vector<std::string> drop;
 bmvr::CollectBindConfig(family84,values,drop);
 struct stat info{};
 if(!lstat(path.c_str(),&info)){if(!S_ISREG(info.st_mode))return false;}
 else if(errno!=ENOENT)return false;
 std::string tmp=path+".XXXXXX";
 int fd=mkstemp(&tmp[0]);if(fd<0)return false;
 FILE *out=fdopen(fd,"wb");
 if(!out){close(fd);unlink(tmp.c_str());return false;}
 auto known=[&](const std::string &key){
  if(!strcasecmp(key.c_str(),"BMVR.TouchBase")||!strcasecmp(key.c_str(),"BMVR.Base"))return true;
  for(const auto &v:values)if(!strcasecmp(key.c_str(),v.first.c_str()))return true;
  for(const auto &v:drop)if(!strcasecmp(key.c_str(),v.c_str()))return true;
  return false;
 };
 bool crlf=false,ok=true;
 FILE *in=fopen(path.c_str(),"rb");
 if(!in)ok=errno==ENOENT;
 else{
  char *line=nullptr;size_t cap=0;bool first=true;
  for(;;){
   const ssize_t len=getline(&line,&cap,in);
   if(len<0){ok=feof(in)&&!ferror(in);break;}
   if(memchr(line,0,len)){ok=false;break;}
   if(len>=2&&line[len-2]=='\r'&&line[len-1]=='\n')crlf=true;
   const char *keep=line;
   if(first && len>=3 && !memcmp(line,"\xef\xbb\xbf",3)){fwrite(line,1,3,out);keep+=3;}
   first=false;
   const char *key=keep+strspn(keep," \t");
   const char *note=key+strcspn(key,";#\r\n");
   const char *eq=strchr(key,'=');
   if(eq && eq>key && eq<note){
    while(eq>key && (eq[-1]==' ' || eq[-1]=='\t'))--eq;
    if(known(std::string(key,eq-key))){
     if(*note!='#' && *note!=';')continue;
     keep=note;
    }
   }
   fputs(keep,out);
   if(line[len-1]!='\n')fputs(crlf?"\r\n":"\n",out);
  }
  free(line);fclose(in);
 }
 const char *eol=crlf?"\r\n":"\n";
 // The upstream collector describes differences from default even for a left-hand preset.
 fprintf(out,"%s=default%s",family84==1?"BMVR.TouchBase":"BMVR.Base",eol);
 for(auto &v:values)fprintf(out,"%s=%s%s",v.first.c_str(),v.second.c_str(),eol);
 ok=ok&&!ferror(out);
 if(fclose(out)||!ok||rename(tmp.c_str(),path.c_str())){unlink(tmp.c_str());return false;}
 return true;
}
// Slot 0..9 = L/R trigger, grip, face 1/2, click; 10/11 belong to turn stick.
// op 0 queries, 1 changes a mapping, 2 toggles the move stick, 3 resets.
static bool panelMode=false;
static unsigned previousPanel=0,previousLeft66=0;
extern "C" int BMVRBindV15(int op,int slot,int hold,int delta,char *label,char *action){
 // Query only on a layout/edit event. Do not compare left-handed binds to the right-hand preset.
 // One-based: 0 is custom / unknown, never assume the factory set on a failed lookup.
 // Read-only physical controller queries. Prefer hold over tap as in FindBoundButton.
 if(op==15){
  if(currentLayout<0 || unsigned(slot)>2)return 0;
  using A=bmvr::BindAction;
  const A query[]={A::Fire,A::Reload,A::HandsToggle};
  for(int h=1;h>=0;--h)for(int side=0;side<2;++side)for(int i=0;i<bmvr::kBindInputCount;++i){
   const auto key=static_cast<bmvr::BindInput>(i);
   if(!bmvr::BindInputExists(family84,slots84()==18?0xffff0000u:0u,side,key))continue;
   const auto b=fixed148&bmvr148::Fixed?bmvr::DefaultBind(family84,side,key):bmvr::EffectiveBind(family84,side,key);
   if((h?b.hold:b.press)==query[slot])return 1+16*side+bmvr::ctlmodel::PartOf(family84,side,key);
  }
  return 0;
 }
 if(op==14)return (menu.frame.rawHands[0].valid?1:0)|(menu.frame.rawHands[1].valid?2:0);
 if(op==13){
  if(currentLayout<0 || !label)return 0;
  bool fixed=fixed148&bmvr148::Fixed;
  if(fixed && !(fixed148&bmvr148::MenuY))return 0;
  for(int h=1;h>=0;--h)for(int side=0;side<2;++side)for(int i=0;i<bmvr::kBindInputCount;++i){
   auto key=static_cast<bmvr::BindInput>(i);
   if(!bmvr::BindInputExists(family84,slots84()==18?0xffff0000u:0u,side,key))continue;
   auto bind=fixed?bmvr::DefaultBind(family84,side,key):bmvr::EffectiveBind(family84,side,key);
   if((h?bind.hold:bind.press)!=bmvr::BindAction::VrSettings)continue;
   const char *name=bmvr::BindInputLabel(family84,menu.frame.systemName,side,key);
   if(!name || !*name)continue;
   snprintf(label,32,"%s %s %.18s",h?"HOLD":"PRESS",side?"RIGHT":"LEFT",name);
   return 1<<side;
  }
  if(noFaces84()){snprintf(label,32,"HOLD LEFT MENU");return 1;}
  return 0;
 }
 if(op==8)return currentLayout<0?0:1+bmvr::MatchBindPreset(family84);
 if(op==9)return bmvr::BindPresetUsable(delta,family84)?1:0;
 if(op==7)return int(menu.frame.reserved0?menu.frame.reserved0:family84);
 if(op==6)return currentLayout<0 || currentLayout!=delta?0:1+(bmvr::MatchBindPreset(family84)!=currentLayout);
 if(op==5)return canOpenPanel()?1:0;
 if(op==4){
  panelMode=delta!=0;
  const auto &l=menu.frame.rawHands[0],&r=menu.frame.rawHands[1];
  previousPanel=r.valid?r.buttons:~0u;
  previousLeft66=l.valid?l.buttons:~0u;
  if(noFaces84()){
   if(l.trigger>.65f)previousLeft66|=L4D2VR_RAW_BUTTON_FACE1;
   if(r.trigger>.65f)previousPanel|=L4D2VR_RAW_BUTTON_FACE1;
   if(r.grip>.65f)previousPanel|=L4D2VR_RAW_BUTTON_FACE2;
  }
  layoutChanged=true;
  return 1;
 }
 if(op==10)return currentLayout<0?0:bmvr::kBindActionCount;
 if(currentLayout<0||slot<0||slot>=slots84()||!label||!action||op<0||(op>3 && op!=11 && op!=12))return 0;
 if((op==11 || op==12) && (delta<0 || delta>=bmvr::kBindActionCount))return 0;
 int hand=slot>=12?(slot-12)/3:slot<10?slot/5:bmvr::JumpCrouchStickHand(family84);
 auto input=static_cast<bmvr::BindInput>(slot>=12?7+(slot-12)%3:slot<10?slot%5:slot-5);
 if(noFaces84() && (input==bmvr::BindInput::Face1||input==bmvr::BindInput::Face2)){
  if(op==1 || op==11 || op==12)return -2;
  if(op==0){snprintf(label,32,"UNAVAILABLE");snprintf(action,32,"Nothing");return bmvr::MoveStickRight(family84)?2:1;}
 }
 auto before=bmvr::EffectiveBind(family84,hand,input);
 using A=bmvr::BindAction;
 A old=hold?before.hold:before.press;
 if(op==11){
  snprintf(label,32,"%s",bmvr::BindActionLabel(A(delta)));
  for(char *p=label;*p;p++)if(*p>='a'&&*p<='z')*p-=32;
  snprintf(action,32,"%s",bmvr::BindActionToken(A(delta)));
  return 1+(int(old)==delta);
 }
 // Preserve exactly what was in use, even for an unreadable or damaged profile.
 std::vector<std::pair<std::string,std::string>> snapshot;
 std::vector<std::string> unused;
 if(op)bmvr::CollectBindConfig(family84,snapshot,unused);
 auto restore=[&](){
  bmvr::ResetBinds(family84);
  for(auto &v:snapshot)bmvr::SetBindFromConfig(v.first.c_str()+5,v.second.c_str());
 };
 if(op==1 || op==12){
  std::string k,v;
  A next=op==12?A(delta):A((int(old)+bmvr::kBindActionCount+(delta<0?-1:1))%bmvr::kBindActionCount);
  bmvr::SetBind(family84,hand,input,hold,next,k,v);
  if(!canOpenPanel()){
   restore();
   return -1;
  }
 }else if(op==2){
  // Up/down follow the turning stick, including any custom tap and hold actions.
  int from=bmvr::JumpCrouchStickHand(family84);
  std::string k,v;
  for(auto direction:{bmvr::BindInput::StickUp,bmvr::BindInput::StickDown}){
   auto moving=bmvr::EffectiveBind(family84,from,direction);
   auto other=bmvr::EffectiveBind(family84,1-from,direction);
   bmvr::SetBind(family84,1-from,direction,false,moving.press,k,v);
   bmvr::SetBind(family84,1-from,direction,true,moving.hold,k,v);
   bmvr::SetBind(family84,from,direction,false,other.press,k,v);
   bmvr::SetBind(family84,from,direction,true,other.hold,k,v);
  }
  bmvr::SetBindFromConfig((std::string(L4D2VR_ControllerFamilyName(family84))+".movestick").c_str(),from?"right":"left");
 }else if(op==3){
  bmvr::ApplyBindPreset(family84,currentLayout);
 }
 if(op){
  layoutChanged=true;
  if(!canOpenPanel()){restore();return -1;}
  if(!writeBinds()){restore();return 0;}
 }
 if(slot>=10 && slot<12)hand=bmvr::JumpCrouchStickHand(family84);
 auto mapping=bmvr::EffectiveBind(family84,hand,input);
 snprintf(label,32,"%s %s",hand?"R":"L",bmvr::BindInputLabel(family84,menu.frame.systemName,hand,input));
 snprintf(action,32,"%s",bmvr::BindActionToken(hold?mapping.hold:mapping.press));
 return bmvr::MoveStickRight(family84)?2:1;
}
