// Same thresholds and Blue Shift overrides as VR::ClassifyViewmodel and ApplyAutoPose.
// Return 2 only if measuring the actual file would make a difference.
static int apply59(const char *key,BmvrWeaponPose &out,int mode,bool blue,int checksum,
                   const uint8_t *file,size_t bytes){
 using namespace vm_autopose;
 if(blue && mode!=2){
  if(!strcmp(key,"357")){out.ox+=2.75f;return 1;}
  if(!strcmp(key,"mp5")){out.ay+=1.7f;return 1;}
  if(!strcmp(key,"shotgun")){out.ay+=4;return 1;}
  if(!strcmp(key,"crossbow")){
   out.ay+=3.4f;out.ox-=2.83f;out.oy-=4.09f;out.oz+=3.03f;return 1;
  }
 }
 if(!mode)return 1;
 IdlePose idle{};
 idle.checksum=checksum;
 const auto base=Correction(key,idle);
 if(!base.known || base.sameModel)return 1;
 if(!file)return 2;
 if(bytes<408 || bytes>=(64u<<20) || !Measure(file,bytes,idle) || idle.checksum!=checksum)return 1;
 auto d=Correction(key,idle);
 if(d.angle && d.angleInRange && (std::fabs(d.dax)>=kMinAngleDeg || std::fabs(d.day)>=kMinAngleDeg)){
  out.ax+=d.dax;out.ay+=d.day;
 }
 if(d.position && d.positionInRange && std::sqrt(d.dox*d.dox+d.doy*d.doy+d.doz*d.doz)>=kMinMoveUnits){
  out.ox+=d.dox;out.oy+=d.doy;out.oz+=d.doz;
 }
 return 1;
}
