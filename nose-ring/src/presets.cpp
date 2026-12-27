#include "presets.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <strings.h>
#include <dirent.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>
using namespace std;
// 380 more, one line each: category, name, then the values that differ from the defaults as id:value (0..10000)
struct More{ int cat; const char* name; const char* v; };
static const More kMore[]={
#include "factory_more.inc"
  {-1,nullptr,nullptr}};
static void addMore(vector<Preset>& o){
  static const struct { const char* n; int c; } first[]={{"Init",0},{"Milk Can",0},{"Barn Door",0},{"Drum Tuner",0},{"Comb The Cow",0},{"Church Bell",1},{"Glass Udder",1},{"Marimoo",1},{"Broken Bell",1},{"Haystack Guitar",2},{"Rubber Hoof",2},
    {"Sitar Pasture",3},{"Rusty Wire",3},{"Herd In Fifths",3},{"Humming Fence",3},{"Cow Temple",4},{"Drone Meadow",4},{"Minor Moo",5},{"Sus Cow",5},{"Major Udder",5},{"Dub Udder",5},{"Moog The Cow",6},{"Tin Tractor",7},{"FM Milker",7},
    {"Eighth Of A Bull",8},{"Tipsy Triplets",8},{"Random Rancher",8},{"Milk Machine",8},{"Cow Carousel",8},{"Drunk Harp",8},{"Cathedral Cow",9},{"Frozen Lake",9},{"Breathing Barn",9},{"Cow In Orbit",9},{"Milkshake",10},{"Seasick Calf",10},{"Eight Udders",10},{"Last Orders",11},{"Talking Cow",11},{"Mad Cow Disco",11}};
  for(auto& p:o) for(auto& f:first) if(p.name==f.n) p.cat=f.c;
  for(const More* m=kMore;m->name;m++){ Preset p; p.name=m->name; p.factory=true; p.cat=m->cat; for(int i=0;i<kNumParams;i++) p.v[i]=kParams[i].defFx; const char* s=m->v; while(*s){ char* e; long id=strtol(s,&e,10); if(*e!=':') break; long x=strtol(e+1,&e,10); if(id>=0&&id<kNumParams) p.v[id]=x/10000.f; s=e; while(*s==' ') s++; } o.push_back(p); }
  stable_sort(o.begin(),o.end(),[](const Preset&a,const Preset&b){ return a.cat<b.cat; }); }
const vector<Preset>& factoryPresets(){
  struct F{const char* n; int mode; float note,str,bri,dmp,pos,mix; int src,poly,aut; float drunk,drive; struct M{int shape; bool sync; float rate; float depth; int target; int extra; float extraDepth;} m[kMods];};
  // modes 0 modal 1 sympathy 2 string 3 fm 4 chords 5 string+verb; auto 0 off 3 1/4 4 1/8 5 1/8T 6 1/16 7 1/16T
  static const F f[]={
   {"Init",0,48,.25f,.50f,.60f,.30f,.50f,0,1,0,0,0},           {"Cow Temple",0,36,.46f,.62f,.88f,.42f,.60f,1,2,0,.10f,0},
   {"Church Bell",0,48,.72f,.58f,.92f,.20f,.65f,1,4,0,0,0},     {"Milk Can",0,55,.60f,.66f,.38f,.55f,.70f,0,1,0,0,4},
   {"Barn Door",0,24,.84f,.42f,.55f,.70f,.60f,0,1,0,0,6},       {"Marimoo",0,60,.29f,.36f,.48f,.10f,.80f,1,4,0,0,0},
   {"Glass Udder",0,72,.36f,.74f,.80f,.35f,.45f,1,4,0,.12f,0},  {"Drum Tuner",0,48,.24f,.55f,.42f,.25f,.55f,0,1,0,0,4},
   {"Sitar Pasture",1,48,.35f,.62f,.70f,.28f,.60f,1,2,0,.08f,0},{"Drone Meadow",1,36,.55f,.45f,.95f,.50f,.55f,0,1,0,0,2},
   {"Herd In Fifths",1,48,.62f,.55f,.74f,.40f,.55f,1,2,0,0,0},  {"Humming Fence",1,43,.80f,.70f,.85f,.65f,.50f,0,1,0,0,3},
   {"Haystack Guitar",2,48,.25f,.52f,.66f,.22f,.75f,1,4,0,.05f,0},{"Rusty Wire",2,36,.70f,.76f,.62f,.12f,.70f,1,2,0,.15f,0},
   {"Rubber Hoof",2,36,.08f,.38f,.45f,.45f,.80f,1,1,0,0,0},     {"Comb The Cow",2,60,.25f,.70f,.58f,.50f,.50f,0,1,0,0,2},
   {"Moog The Cow",3,36,.25f,.48f,.52f,.30f,.70f,1,2,0,0,0},    {"Tin Tractor",3,48,.63f,.62f,.45f,.70f,.65f,1,2,0,.20f,0},
   {"FM Milker",3,60,.41f,.40f,.70f,.15f,.60f,1,4,0,.05f,0},    {"Minor Moo",4,48,.30f,.50f,.80f,.40f,.55f,1,1,0,0,2},
   {"Sus Cow",4,48,.20f,.60f,.86f,.55f,.50f,0,1,0,0,2},         {"Major Udder",4,48,1.0f,.55f,.78f,.35f,.55f,1,1,0,0,2},
   {"Cathedral Cow",5,48,.25f,.60f,.82f,.40f,.55f,1,2,0,.05f,3},{"Frozen Lake",5,60,.55f,.72f,.92f,.50f,.45f,0,1,0,0,3},
   {"Eighth Of A Bull",0,48,.32f,.58f,.62f,.30f,.60f,1,4,4,.25f,0},{"Drunk Harp",2,60,.25f,.62f,.72f,.20f,.60f,1,4,6,.60f,0},
   {"Tipsy Triplets",3,48,.33f,.45f,.48f,.35f,.55f,1,4,5,.50f,0},{"Last Orders",1,48,.44f,.60f,.80f,.45f,.60f,1,2,3,1.0f,0},
   // with modulation. rate: note index 0..15 when synced, otherwise Hz (or 1/seconds for FOLLOW and HIT)
   {"Milkshake",0,48,.40f,.50f,.70f,.40f,.60f,1,2,4,0,0,{{sSine,1,3,.45f,tStructure,tMix,.15f},{sWander,1,5,.60f,tPosition},{sHit,0,3,.35f,tBright}}},
   {"Seasick Calf",2,48,.25f,.55f,.72f,.30f,.65f,1,2,3,.10f,0,{{sSine,0,.35f,.06f,tTune},{sWander,0,.5f,.55f,tStructure},{sTri,0,.12f,.40f,tDamping}}},
   {"Random Rancher",0,48,.27f,.60f,.62f,.25f,.60f,1,4,6,0,0,{{sRandom,1,13,.80f,tTune},{sDice,1,8,.50f,tPosition},{sWander,1,2,.40f,tBright}}},
   {"Talking Cow",1,43,.35f,.35f,.62f,.40f,.70f,0,1,0,0,4,{{sFollow,0,6,.55f,tBright},{sFollow,0,2.5f,.35f,tStructure}}},
   {"Breathing Barn",5,36,.25f,.45f,.85f,.50f,.50f,0,2,0,0,0,{{sSine,1,1,.50f,tBright},{sTri,1,2,.60f,tPosition},{sWander,1,3,.30f,tStructure}}},
   {"Dub Udder",4,36,.40f,.50f,.74f,.35f,.55f,1,1,2,0,3,{{sSquare,1,8,.40f,tMix},{sRandom,1,3,.90f,tStructure},{sSine,1,9,.30f,tBright}}},
   {"Milk Machine",3,36,.35f,.40f,.40f,.25f,.70f,1,1,6,0,4,{{sUp,1,3,.60f,tStructure},{sRandom,1,11,.45f,tBright},{sHit,0,8,.40f,tDrive},{sSquare,1,3,.30f,tDamping}}},
   {"Cow In Orbit",1,60,.50f,.62f,.90f,.50f,.55f,1,4,2,.10f,0,{{sWander,0,.2f,1.0f,tStructure},{sSine,0,.8f,.45f,tNextRate},{sSine,0,2,.50f,tPosition},{sWander,0,.15f,.35f,tDamping}}},
   {"Broken Bell",0,55,.70f,.60f,.80f,.30f,.65f,1,4,5,.30f,2,{{sDice,1,8,.90f,tStructure},{sDice,1,8,.60f,tDamping},{sRandom,1,10,.40f,tTune}}},
   {"Eight Udders",1,48,.45f,.50f,.70f,.45f,.60f,1,4,4,0,0,{{sSine,1,3,.50f,tStructure,tDamping,-.20f},{sTri,1,2,.40f,tBright},{sWander,1,3,.35f,tDamping},{sSine,1,5,.60f,tPosition},{sRandom,1,8,.60f,tTune},{sHit,0,5,.35f,tDrive},{sWander,1,1,.25f,tMix},{sFollow,0,1.5f,.30f,tDrunk}}},
   {"Cow Carousel",0,60,.35f,.55f,.66f,.30f,.55f,1,4,6,0,0,{{sDice,1,8,.70f,tPosition},{sUp,1,2,.60f,tStructure},{sDice,1,8,.80f,tTune},{sHit,0,6,.40f,tBright,tDrive,.20f},{sWander,1,4,.45f,tDamping},{sSquare,1,3,.25f,tMix}}},
   {"Mad Cow Disco",2,36,.40f,.55f,.50f,.20f,.70f,1,1,6,.35f,6,{{sDown,1,8,.45f,tBright},{sSquare,1,5,.70f,tPosition},{sRandom,1,8,.60f,tTune},{sWander,1,3,.80f,tNextDepth}}}};
  static const vector<Preset> r=[]{ vector<Preset> o; for(auto& x:f){ Preset p; p.name=x.n; p.factory=true; for(int i=0;i<kNumParams;i++) p.v[i]=kParams[i].defFx;
    p.v[pMode]=x.mode/5.f; p.v[pTune]=(x.note-12)/72; p.v[pStructure]=x.str; p.v[pBright]=x.bri; p.v[pDamping]=x.dmp; p.v[pPosition]=x.pos; p.v[pMix]=x.mix; p.v[pSource]=x.src; p.v[pPoly]=(x.poly-1)/3.f; p.v[pAuto]=x.aut/8.f; p.v[pDrunk]=x.drunk; p.v[pDrive]=x.drive/24; for(int i=0;i<kMods;i++) if(x.m[i].depth!=0){ auto& m=x.m[i]; p.v[modId(i,mShape)]=m.shape/9.f; p.v[modId(i,mSync)]=m.sync; p.v[modId(i,mRate)]=m.sync?m.rate/15.f:(float)(log(m.rate/.02)/log(2000.)); p.v[modId(i,mDepth)]=.5f+m.depth/2; p.v[modId(i,mTarget)]=m.target/10.f; if(m.extraDepth!=0) p.v[cellId(i,m.extra)]=.5f+m.extraDepth/2; } upgradeFourMods(p.v); o.push_back(p); }
    addMore(o); return o; }();
  return r; }
string presetDir(){ const char* h=getenv("HOME"); if(!h||!*h){ passwd* p=getpwuid(getuid()); h=p?p->pw_dir:"/tmp"; } return string(h)+"/Library/Audio/Presets/COPYCOW/NOSE RING"; }
static void mk(const string& d){ for(size_t i=1;i<=d.size();i++) if(i==d.size()||d[i]=='/') mkdir(d.substr(0,i).c_str(),0755); }
static string key(int id){ string s=kParams[id].name; for(char& c:s) c=(char)tolower(c); return s; }
static const char kExt[]=".nosering";
vector<Preset> userPresets(){ vector<Preset> r; string d=presetDir(); DIR* q=opendir(d.c_str()); if(!q) return r;
  while(dirent* e=readdir(q)){ string n=e->d_name; size_t L=sizeof kExt-1; if(n[0]=='.'||n.size()<=L||n.size()-L>31||n.compare(n.size()-L,L,kExt)) continue; FILE* f=fopen((d+"/"+n).c_str(),"r"); if(!f) continue;
    char l[128]; Preset p; p.name=n.substr(0,n.size()-L); p.factory=false; for(int i=0;i<kNumParams;i++) p.v[i]=kParams[i].defFx; bool ok=fgets(l,128,f)&&!strncmp(l,"NOSERING_PRESET",15), old=ok&&atoi(l+15)<2;
    while(ok&&fgets(l,128,f)){ char* eq=strchr(l,'='); if(!eq) continue; *eq=0; for(int i=0;i<kNumParams;i++) if(inPreset(i)&&key(i)==l){ long x=strtol(eq+1,nullptr,10); p.v[i]=x<0?0:x>100000?1:x/100000.f; } }
    fclose(f); if(ok&&old) upgradeFourMods(p.v); if(ok) r.push_back(p); if(r.size()>=2000) break; }
  closedir(q); sort(r.begin(),r.end(),[](const Preset&a,const Preset&b){ return strcasecmp(a.name.c_str(),b.name.c_str())<0; }); return r; }
string cleanName(const string& s){ string o; for(unsigned char c:s) if(c>=32&&c!=127&&c!='/'&&c!=':'&&c!='\\') o+=(char)c; size_t a=o.find_first_not_of(" ."); if(a==string::npos) return ""; o=o.substr(a);
  if(o.size()>31){ size_t n=31; while(n&&((unsigned char)o[n]&0xC0)==0x80) n--; o.resize(n); } while(!o.empty()&&o.back()==' ') o.pop_back(); return o; }
bool savePreset(const string& n,const float* v){ if(n.empty()) return false; string d=presetDir(); mk(d); string p=d+"/"+n+kExt, t=p+".tmp"; FILE* f=fopen(t.c_str(),"w"); if(!f) return false; fprintf(f,"NOSERING_PRESET 2\n"); for(int i=0;i<kNumParams;i++) if(inPreset(i)&&(i<pCell||fabsf(v[i]-.5f)>.001f)) fprintf(f,"%s=%ld\n",key(i).c_str(),lroundf(v[i]*100000));
  bool ok=!ferror(f); ok=fclose(f)==0&&ok; if(ok) ok=rename(t.c_str(),p.c_str())==0; if(!ok) unlink(t.c_str()); return ok; }
bool deletePreset(const string& n){ return unlink((presetDir()+"/"+n+kExt).c_str())==0; }
int loadCase(){ int v=0; if(FILE* f=fopen((presetDir()+"/.housing").c_str(),"r")){ if(fscanf(f,"%d",&v)!=1) v=0; fclose(f); } return v>=0&&v<3?v:0; }
void saveCase(int c){ mk(presetDir()); if(FILE* f=fopen((presetDir()+"/.housing").c_str(),"w")){ fprintf(f,"%d\n",c); fclose(f); } }
