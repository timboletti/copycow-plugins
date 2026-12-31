#include "editor.h"
#include "version.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <unordered_map>
#include <strings.h>
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
using namespace std;
static const unsigned char k_bg_metall[]={
#embed "../assets/bg_metall.jpg"
};
static const unsigned char k_on_metall[]={
#embed "../assets/on_metall.jpg"
};
static const unsigned char k_bg2_metall[]={
#embed "../assets/bg2_metall.jpg"
};
static const unsigned char k_on2_metall[]={
#embed "../assets/on2_metall.jpg"
};
static const unsigned char k_bg_holz[]={
#embed "../assets/bg_holz.jpg"
};
static const unsigned char k_on_holz[]={
#embed "../assets/on_holz.jpg"
};
static const unsigned char k_bg2_holz[]={
#embed "../assets/bg2_holz.jpg"
};
static const unsigned char k_on2_holz[]={
#embed "../assets/on2_holz.jpg"
};
static const unsigned char k_bg_fell[]={
#embed "../assets/bg_fell.jpg"
};
static const unsigned char k_on_fell[]={
#embed "../assets/on_fell.jpg"
};
static const unsigned char k_bg2_fell[]={
#embed "../assets/bg2_fell.jpg"
};
static const unsigned char k_on2_fell[]={
#embed "../assets/on2_fell.jpg"
};
static const unsigned char kTogUp[]={
#embed "../assets/mod_zu.png"
}; static const unsigned char kTogDn[]={
#embed "../assets/mod_auf.png"
}; static const unsigned char kPct[]={
#embed "../assets/prozent.png"
};
static const unsigned char kFont[]={
#embed "../assets/vt323.ttf"
};
const void* displayFontData(size_t* n){ *n=sizeof kFont; return kFont; }
namespace {
struct Knob{int id,x,y,r;};
// big: the sound itself. medium: shaping. small: set once.
const Knob knobs[]={{pTune,80,460,40},{pStructure,198,456,54},{pBright,328,456,54},{pDamping,458,456,54},{pPosition,588,456,54},{pAuto,806,460,29},
 {pMode,62,662,29},{pPoly,138,662,29},{pDrunk,236,660,35},{pStoned,324,660,35},{pSpaced,418,660,35},{pDrive,528,660,35},{pMix,614,660,35},{pLevel,700,660,35}};
// drawer, from its own top left corner: eight plates, one per modulator, each next to its row in the display
const int MRY=79, MRX=295,MRYK=145, MDX=349,MDYK=137, MLX=290,MLY=119, BX[2]={158,356},BY=779; const float MRR=15.5f,MRD=22.5f;
const int RSX=393,RSP=11,RSY=152,RVY=167;   // range slider: 100 % at the bottom, the value below it
const int FY=787, SM=108,SP=140, LX=483,LP=32, MX=900, CTW=164,CTH=144;   // footer: size minus / plus, looks 1 2 3, MOD switch (sprite size in pixels)
const int UX[2]={724,764},UY=4,UW=36,UH=24;   // UNDO and REDO, inside the display
const int TX=728,TY=458, PX=884,PY=458, RX=884,RY=660, OX=778,OY=660;
inline void blend(uint32_t& d,int r,int g,int b,float a){ if(a<=0)return; if(a>1)a=1; int A=(int)(a*256); uint8_t* p=(uint8_t*)&d; p[0]+=((r-p[0])*A)>>8; p[1]+=((g-p[1])*A)>>8; p[2]+=((b-p[2])*A)>>8; p[3]=255; }
struct C{int r,g,b;}; struct Rcf{float x,y,w,h;};
void rect(Layer& l,int x0,int y0,int x1,int y1,C c,float a){ int w=l.w*2,h=l.h*2; x0=max(x0,0);y0=max(y0,0);x1=min(x1,w);y1=min(y1,h); if(a<=0||x1<=x0) return; const int A=(int)(min(a,1.f)*256); if(A==256){ const uint32_t q=0xff000000u|(uint32_t)c.b<<16|(uint32_t)c.g<<8|(uint32_t)c.r; for(int y=y0;y<y1;y++) fill(&l.px[(size_t)y*w+x0],&l.px[(size_t)y*w]+x1,q); return; }
  const int n=x1-x0, v[4]={c.r,c.g,c.b,255}; for(int y=y0;y<y1;y++){ uint8_t* p=(uint8_t*)&l.px[(size_t)y*w+x0]; for(int x=0;x<n;x++) for(int k=0;k<4;k++) p[x*4+k]=(uint8_t)(p[x*4+k]+(((v[k]-p[x*4+k])*A)>>8)); } }
// per row only the part of the line that is near enough
void capsule(Layer& l,float ax,float ay,float bx,float by,float r,C c,float a){ int w=l.w*2,h=l.h*2; const float dx=bx-ax,dy=by-ay,L=dx*dx+dy*dy,iL=L>0?1/L:0,R=r+.5f,R2=R*R; if(a<=0) return;
  const int y0=max(0,(int)(min(ay,by)-r-1)),y1=min(h-1,(int)(max(ay,by)+r+2)); const float xl=min(ax,bx),xr=max(ax,bx);
  for(int y=y0;y<=y1;y++){ const float py=y+.5f-ay; float u=xl,v=xr; if(fabsf(dy)>.01f){ float t0=(py-R)/dy,t1=(py+R)/dy; if(t0>t1) swap(t0,t1); t0=min(1.f,max(0.f,t0)); t1=min(1.f,max(0.f,t1)); u=ax+dx*(dx>0?t0:t1); v=ax+dx*(dx>0?t1:t0); } const int x0=max(0,(int)(u-R-1)),x1=min(w-1,(int)(v+R+1)); uint32_t* q=&l.px[(size_t)y*w];
    for(int x=x0;x<=x1;x++){ const float px=x+.5f-ax,t=min(1.f,max(0.f,(px*dx+py*dy)*iL)),ex=px-t*dx,ey=py-t*dy,D=ex*ex+ey*ey; if(D>=R2) continue; blend(q[x],c.r,c.g,c.b,a*min(1.f,R-sqrtf(D))); } } }
stbtt_fontinfo& font(){ static stbtt_fontinfo f; static bool ok=stbtt_InitFont(&f,kFont,0); (void)ok; return f; }
// every sign is worked out once per size and kept. Main thread only
struct Glyph{ int w=0,h=0,ox=0,oy=0,adv=0; vector<unsigned char> b; bool drawn=false; };
Glyph& glyph(int cp,float size,float sc,bool draw){ static unordered_map<uint64_t,Glyph> all; if(all.size()>6000) all.clear(); uint32_t z; memcpy(&z,&size,4); auto r=all.try_emplace((uint64_t)z<<32|(uint32_t)cp); Glyph& g=r.first->second; if(r.second){ int lsb; stbtt_GetCodepointHMetrics(&font(),cp,&g.adv,&lsb); }
  if(draw&&!g.drawn){ g.drawn=true; if(unsigned char* b=stbtt_GetCodepointBitmap(&font(),sc,sc,cp,&g.w,&g.h,&g.ox,&g.oy)){ g.b.assign(b,b+(size_t)g.w*g.h); stbtt_FreeBitmap(b,nullptr); } } return g; }
float text(Layer& l,const char* s,float x,float y,float size,C c,float a,bool draw=true){ const float sc=stbtt_ScaleForPixelHeight(&font(),size); int w=l.w*2,h=l.h*2;
  for(;*s;){ int cp=(unsigned char)*s++; if(cp>=0xC0){ int k=cp>=0xF0?3:cp>=0xE0?2:1; cp&=0x3F>>k; while(k--&&((unsigned char)*s&0xC0)==0x80) cp=cp<<6|((unsigned char)*s++&0x3F); }
    const Glyph& g=glyph(cp,size,sc,draw&&cp!=' '); if(draw&&!g.b.empty()&&cp!=' '){ const int X=(int)lroundf(x),Y=(int)lroundf(y);
      for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++){ const int xx=X+g.ox+i,yy=Y+g.oy+j; const unsigned char b=g.b[(size_t)j*g.w+i]; if(b&&xx>=0&&yy>=0&&xx<w&&yy<h) blend(l.px[(size_t)yy*w+xx],c.r,c.g,c.b,a*b/255.f); } } x+=g.adv*sc; } return x; }
const C cyan{0x7d,0xff,0xe6},glowc{0x2d,0xf5,0xd0},pink{0xff,0x3d,0x8b},label{0xff,0x6b,0xa6},yellow{0xff,0xe4,0x5c},grid{0x3b,0x2f,0x78},zero{0x7a,0x5c,0xff};
string upper(const string& s){ string o=s; for(size_t i=0;i<o.size();i++){ unsigned char c=o[i]; if(c>='a'&&c<='z') o[i]-=32; else if(c==0xC3&&i+1<o.size()){ unsigned char n=o[i+1]; if(n>=0xA0&&n!=0xB7&&n!=0xBF) o[i+1]=(char)(n-0x20); i++; } } return o; }
void tri(Layer& l,float x,float y,int d,C c){ for(int i=0;i<16;i++) rect(l,(int)(d<0?x-i:x+i),(int)(y-16+i),(int)(d<0?x-i:x+i)+1,(int)(y+16-i),c,1); }
const char* A[]={"DRUNK","HOLY","MAD","SACRED","RUSTY","SLEEPY","COSMIC","GRUMPY","HOLLOW","WOBBLY","MOOING","FERAL","TIPSY","ELECTRIC","GOLDEN","LAST"};
const char* B[]={"BULL","CHURCH BELL","MILK CAN","BARN DOOR","HARP","FENCE WIRE","CALF","GONG","HAYSTACK","COW TEMPLE","SITAR","TRACTOR","PASTURE","HORN","KALIMBA","CHEESE"};
}
#include "bull.h"
// preset bar, in points inside the display
static const int SW=804, NX0=54,NX1=240,SX0=248,SX1=308, MX0=438,MX1=520, GX0=320,GX1=460, BX0=466,BX1=536, BE=1056, COLS=4,ROWS=7,PER=COLS*ROWS, CG=200; static const float PW=(SW-CG-8)/5.f;   // CG: width of the category column, PW: width of a name column. SW: display width, BE: right end of wave and text in pixels
Editor::Editor(EditorHost* h):h_(h){
  bull_=new Bull; { float w[16]; for(int i=0;i<16;i++) w[i]=h->get(i); bull_->step(0,w); } user_=userPresets(); if(!h->history.ready){ findRef(); h->history.reset(*h); }
  { int w,hh,n; tog_[0]=(uint32_t*)stbi_load_from_memory(kTogUp,sizeof kTogUp,&w,&hh,&n,4); tog_[1]=(uint32_t*)stbi_load_from_memory(kTogDn,sizeof kTogDn,&w,&hh,&n,4); pct_=(uint32_t*)stbi_load_from_memory(kPct,sizeof kPct,&w,&hh,&n,4); } look_=h->housing(); useCase();
  int g[kLayers][4]={{0,0,W,H},{40,130,SW,182},{880,130,40,182}}; for(int i=0;i<kOwn;i++){ for(auto& k:knobs) if(k.id==kTargetParam[i]){ int m=k.r+7; g[LK+i][0]=k.x-m;g[LK+i][1]=k.y-m; g[LK+i][2]=g[LK+i][3]=2*m; } }
  g[LH][2]=g[LH][3]=8; for(int i=0;i<2;i++){ g[LG+i][0]=(i?RX:PX)-46; g[LG+i][1]=(i?RY:PY)-46; g[LG+i][2]=g[LG+i][3]=92; } { const int d[4]={690,26,230,66}; memcpy(g[LB],d,sizeof d); }
  { const int d[2][4]={{W,0,WO-W,H},{DX+24,74,230,664}}; memcpy(g[LD],d,sizeof d); } for(int i=0;i<kMods;i++){ g[LL+i][0]=DX+MLX-13; g[LL+i][1]=MLY+MRY*i-13; g[LL+i][2]=g[LL+i][3]=26; for(int k=0;k<2;k++){ const int m=k?28:21; int* q=g[LR+i*2+k]; q[0]=DX+(k?MDX:MRX)-m; q[1]=(k?MDYK:MRYK)+MRY*i-m; q[2]=q[3]=2*m; } }
  for(int i=0;i<kLayers;i++){ layers[i].x=g[i][0];layers[i].y=g[i][1];layers[i].w=g[i][2];layers[i].h=g[i][3]; layers[i].px.assign(g[i][2]*g[i][3]*4,0xff000000u); layers[i].hidden=i==LH||(i>=LR)?true:i>=LD?!h->modOpen():i>=LK; }
  for(float& x:last_) x=-1; strums_=h_->engine().strums.load(); seed_=(uint32_t)(uintptr_t)this*2654435761u+strums_*77u+1;
  drawPanel(); drawScreen(); drawLeds(); drawDrawer(); drawModScreen(); for(int i=0;i<kMods;i++) drawModLed(i); drawOverlays();
}
void Editor::findRef(){ snap(); const string n=h_->presetName()[0]?h_->presetName():"Init"; for(auto* L:{&factoryPresets(),(const vector<Preset>*)&user_}) for(auto& p:*L) if(p.name==n) memcpy(h_->ref,p.v,sizeof h_->ref); }
Editor::~Editor(){ releaseKey(); h_->history.commit(*h_); delete bull_; for(auto& c:set_) for(auto* i:c) stbi_image_free(i); for(auto* t:tog_) stbi_image_free(t); stbi_image_free(pct_); }
// The looks. Only the housing pictures differ, one set is in memory at a time, and they change at once.
void Editor::useCase(){ struct A{ const unsigned char* d; int n; };
#define SET(l) {{k_bg_##l,sizeof k_bg_##l},{k_on_##l,sizeof k_on_##l},{k_bg2_##l,sizeof k_bg2_##l},{k_on2_##l,sizeof k_on2_##l}}
  static const A f[3][4]={SET(metall),SET(holz),SET(fell)}; uint32_t** out[4]={&bg_,&on_,&bg2_,&on2_};
  for(int c=0;c<3;c++) if(c!=look_) for(auto*& i:set_[c]){ stbi_image_free(i); i=nullptr; }
  for(int i=0;i<4;i++){ int w,h,n; if(!set_[look_][i]) set_[look_][i]=(uint32_t*)stbi_load_from_memory(f[look_][i].d,f[look_][i].n,&w,&h,&n,4); *out[i]=set_[look_][i]; } }
void Editor::stepCase(){ const int want=h_->housing(); if(want==look_) return; look_=want; useCase(); drawPanel(); drawLeds(); if(h_->modOpen()){ drawDrawer(); for(int i=0;i<kMods;i++) drawModLed(i); } }

static void mixOn(Layer& l,const uint32_t* on,int cx,int cy,int hw,int ht,int hb,float a){ if(a<=0)return; int w=Editor::W*2; for(int y=(cy-ht)*2;y<(cy+hb)*2;y++)for(int x=(cx-hw)*2;x<(cx+hw)*2;x++){ 
   float e=min({1.f,(x-(cx-hw)*2)/16.f,((cx+hw)*2-1-x)/16.f,(y-(cy-ht)*2)/16.f,((cy+hb)*2-1-y)/16.f}); const uint8_t* p=(const uint8_t*)&on[y*w+x]; blend(l.px[(y-l.y*2)*l.w*2+x-l.x*2],p[0],p[1],p[2],a*max(0.f,e)); } }

// the chosen knob: a fine red ring on the edge of the cap and a red pointer, as in arrowkeys.h of the other plugins
static void glowRing(Layer& l,float x,float y,float R){ const float r=R*.735f, wd=min(3.4f,max(1.8f,R*.034f)), o=r+R*.14f+3; const int w=l.w*2,h=l.h*2; for(int j=max(0,(int)(y-o));j<min(h,(int)(y+o+2));j++) for(int i=max(0,(int)(x-o));i<min(w,(int)(x+o+2));i++){ const float e=fabsf(hypotf(i+.5f-x,j+.5f-y)-r), z=min(1.f,e/(R*.12f+wd/2)); uint32_t& q=l.px[(size_t)j*w+i]; blend(q,0xff,0x2a,0x1a,.42f*(1-z)*(1-z)); blend(q,0xff,0x6a,0x55,min(1.f,max(0.f,wd/2+.5f-e))); } }
void Editor::pointer(Layer& l,int id,float x,float y,float r){ const float q=r/42, p0=24*q,p1=54*q,pw=max(3.6f,5*q); float v=h_->get(id); int s=kParams[id].steps; if(s) v=(float)stepOf(id,v)/s; float a=(v*270-135)*(float)M_PI/180, sn=sinf(a),cs=-cosf(a);
  capsule(l,x+sn*p0+2,y+cs*p0+3,x+sn*p1+2,y+cs*p1+3,pw+.5f,{0,0,0},.45f); const bool red=sel_==id; if(red){ glowRing(l,x,y,r*2); for(int i=8;i>0;i--) capsule(l,x+sn*p0,y+cs*p0,x+sn*p1,y+cs*p1,pw*(1+i*.3f),{0xff,0x2a,0x1a},.03f+.01f*(8-i)); } capsule(l,x+sn*p0,y+cs*p0,x+sn*p1,y+cs*p1,pw,red?C{0xff,0x6a,0x55}:C{0xf6,0xec,0xd0},1); }
// a glowing arc on the rim of each modulated knob, from its setting to where it is right now
float Editor::amt(int s,int t){ return (mainOf(s)==t?h_->get(modId(s,mDepth))*2-1:0.f)+h_->get(cellId(s,t))*2-1; }
bool Editor::active(int s){ for(int t=0;t<kNumTargets;t++) if(fabsf(amt(s,t))>.004f) return true; return false; }
// the played note on the scale of the TUNE knob, or -1. Instrument: while it sounds. Effect: from the first MIDI note on, as it stays tuned to the last one
float Editor::played(){ Engine& e=h_->engine(); if(h_->get(pBypass)>=.5f||(h_->synth()?e.level.load()<1e-4f:!e.keyed.load())) return -1; return min(1.f,max(0.f,(e.shownNote.load()-12)/72)); }
void Editor::drawOverlays(){ bool on=h_->get(pBypass)<.5f; for(int i=0;i<kOwn;i++){ Layer& l=layers[LK+i]; bool act=false; for(int s=0;s<kMods;s++) if(modOn(s)&&fabsf(amt(s,i))>.004f) act=true;
    const float nt=kTargetParam[i]==pTune?played():-1; if(nt>=0&&fabsf(nt-h_->get(pTune))>.004f) act=true;
    l.hidden=!act||!on; if(l.hidden) continue; Layer& p=layers[0]; for(int y=0;y<l.h*2;y++) memcpy(&l.px[y*l.w*2],&p.px[(size_t)(y+l.y*2)*p.w*2+l.x*2],l.w*8);
    int id=kTargetParam[i]; float rr=(l.w/2-7)*2*.976f, tk=max(2.2f,3.2f*rr/82); float b=h_->get(id), v=min(1.f,max(0.f,h_->engine().modded[id].load())); if(nt>=0) v=nt; auto pt=[&](float q,float r,float& x,float& y){ float a=(q*270-135)*(float)M_PI/180; x=l.w+sinf(a)*r; y=l.h-cosf(a)*r; };
    int n=max(1,(int)(fabsf(v-b)*60)); float x0,y0,x1,y1; pt(b,rr,x0,y0); for(int k=1;k<=n;k++){ pt(b+(v-b)*k/n,rr,x1,y1); capsule(l,x0,y0,x1,y1,tk,glowc,.9f); x0=x1;y0=y1; } pt(v,rr,x1,y1); capsule(l,x1,y1,x1,y1,12,cyan,.22f); capsule(l,x1,y1,x1,y1,6.5f,{0xe8,0xff,0xfa},1); l.dirty=true; } }
// turquoise: can be picked. White, thick and filled: this modulator already moves it, a click lets it go
void Editor::mapRing(Layer& l,float x,float y,float r,int t,float wd){ const bool on=fabsf(amt(map_,t))>.004f; const C c=on?C{255,255,255}:glowc; const bool hot=hov_==t; const int w=l.w*2,h=l.h*2; wd=on?wd*1.9f:wd*.75f; if(hot) wd=max(wd,8.f); const float o=r+10;
  for(int j=max(0,(int)(y-o));j<min(h,(int)(y+o+2));j++) for(int i=max(0,(int)(x-o));i<min(w,(int)(x+o+2));i++){ float d=hypotf(i-x,j-y), e=fabsf(d-r); uint32_t& q=l.px[(size_t)j*w+i]; if((hot||on)&&d<r) blend(q,c.r,c.g,c.b,hot&&on?.42f:on?.3f:.2f); blend(q,c.r,c.g,c.b,.3f*min(1.f,max(0.f,8.5f-e))); blend(q,c.r,c.g,c.b,min(1.f,max(0.f,wd/2+.5f-e))); } }
int Editor::mapHit(float x,float y){ for(auto& k:knobs) for(int t=0;t<kOwn;t++) if(kTargetParam[t]==k.id&&hypotf(x-k.x,y-k.y)<k.r+9) return t;
  for(int i=0;i<kMods;i++){ if(hypotf(x-DX-MRX,y-MRYK-MRY*i)<MRR+3) return tRate+i; if(hypotf(x-DX-MDX,y-MDYK-MRY*i)<MRD+3) return tDepth+i; } return -1; }
void Editor::redrawMap(){ drawPanel(); drawLeds(); drawDrawer(); }
void Editor::startMap(int s){ if(page_==Save&&ui) ui->closeText(); page_=Main; msg_.clear(); touched_=-1; map_=s; hov_=-1; blink_=0; if(ui) ui->focus(true); redrawMap(); }
void Editor::endMap(){ if(map_<0) return; map_=-1; hov_=-1; if(ui) ui->focus(selected()); redrawMap(); }
void Editor::hover(float x,float y){ if(map_<0) return; int t=mapHit(x,y); if(t!=hov_){ hov_=t; redrawMap(); } }
void Editor::mapDown(float x,float y,bool add){ const int s=map_,t=mapHit(x,y); if(t<0){ endMap(); return; } if(fabsf(amt(s,t))>.004f){ release(s,t); redrawMap(); return; } const bool first=!active(s); if(!modOn(s)) put(onId(s),1);
  if(add&&!first){ int id=t==mainOf(s)?modId(s,mDepth):cellId(s,t); if(fabsf(h_->get(id)-.5f)<.002f) put(id,.7f); }
  else { setTarget(s,t); if(fabsf(h_->get(modId(s,mDepth))-.5f)<.002f) put(modId(s,mDepth),.7f); }
  if(add) redrawMap(); else endMap(); }
void Editor::release(int s,int t){ if(t==mainOf(s)) put(modId(s,mDepth),.5f); if(h_->get(cellId(s,t))!=.5f) put(cellId(s,t),.5f); }
bool Editor::anyMod(int s){ return active(s)||h_->get(rangeId(s))!=0; }
void Editor::clearMod(int s){ put(modId(s,mDepth),.5f); if(h_->get(rangeId(s))!=0) put(rangeId(s),0); for(int t=0;t<kNumTargets;t++) if(h_->get(cellId(s,t))!=.5f) put(cellId(s,t),.5f); char b[24]; snprintf(b,24,"MOD %d CLEARED",s+1); msg_=b; msgT_=1.6f; touched_=-1; if(map_>=0) redrawMap(); }
string Editor::moves(int s){ string r; int n=0; for(int t=0;t<kNumTargets;t++) if(fabsf(amt(s,t))>.004f){ if(n<2) r+=(n?", ":"MOVES ")+string(kTargets[t]); n++; } if(n>2) r+=" +"+to_string(n-2); return r; }
void Editor::setTarget(int s,int t){ if(fabsf(h_->get(cellId(s,t))-.5f)>.0001f) put(cellId(s,t),.5f); put(modId(s,mTarget),(float)t/(kNumTargets-1)); }
void Editor::drawDrawer(){ Layer& l=layers[LD]; const int w=l.w*2, gap=(DX-W)*2; for(int y=0;y<H*2;y++){ uint32_t* d=&l.px[(size_t)y*w]; for(int x=0;x<gap;x++) d[x]=0xff16100fu; memcpy(d+gap,&bg2_[(size_t)y*DW*2],DW*8); }
  for(int s=0;s<kMods;s++){ const float x=gap,y=MRY*s*2; pointer(l,modId(s,mRate),x+MRX*2,y+MRYK*2,MRR); pointer(l,modId(s,mDepth),x+MDX*2,y+MDYK*2,MRD); }
  for(int s=0;s<kMods;s++){ const float x=gap+RSX*2, a=(RSY+MRY*s)*2, b=a-RSP*6; const int v=stepOf(rangeId(s),h_->get(rangeId(s))); const float k=a-v*RSP*2;
    capsule(l,x+1.5f,a,x+1.5f,b,8.5f,{255,255,255},.35f); capsule(l,x,a,x,b,8,{0x16,0x15,0x18},1); for(int i=0;i<4;i++) capsule(l,x,a-i*RSP*2,x,a-i*RSP*2,1.8f,{0x8a,0x88,0x90},.9f);
    capsule(l,x-6+2,k+3,x+6+2,k+3,8.5f,{0,0,0},.35f); capsule(l,x-6,k,x+6,k,8.5f,{0x0c,0x0c,0x0e},1); capsule(l,x-6,k-1,x+6,k-1,6.5f,{0x4a,0x49,0x50},1); capsule(l,x-6,k+1.5f,x+6,k+1.5f,5.5f,{0x2b,0x2a,0x2f},1); if(sel_==rangeId(s)) for(int i=6;i>0;i--) capsule(l,x-7,k,x+7,k,1.8f+i*1.1f,{0xff,0x2a,0x1a},.06f); capsule(l,x-7,k,x+7,k,1.8f,sel_==rangeId(s)?C{0xff,0x6a,0x55}:C{0xf6,0xec,0xd0},1);
    for(int j=0;j<28;j++) for(int i=0;i<64;i++){ const uint8_t* p=(const uint8_t*)&pct_[(j+v*28)*64+i]; if(p[3]) blend(l.px[(size_t)((RVY+MRY*s)*2-14+j)*w+(int)x-32+i],p[0],p[1],p[2],p[3]/255.f); } }
  if(map_>=0) for(int s=0;s<kMods;s++){ const float x=gap,y=MRY*s*2; mapRing(l,x+MRX*2,y+MRYK*2,(MRR+2)*2,tRate+s,4); mapRing(l,x+MDX*2,y+MDYK*2,(MRD+2)*2,tDepth+s,4); }
  for(int b=0;b<2;b++) if(glow2_[b]>0) for(int y=(BY-30)*2;y<(BY+30)*2;y++) for(int x=(BX[b]-30)*2;x<(BX[b]+30)*2;x++){ const uint8_t* p=(const uint8_t*)&on2_[(size_t)y*DW*2+x]; blend(l.px[(size_t)y*w+gap+x],p[0],p[1],p[2],glow2_[b]*min({1.f,(x-(BX[b]-30)*2)/16.f,((BX[b]+30)*2-1-x)/16.f,(y-(BY-30)*2)/16.f,((BY+30)*2-1-y)/16.f})); }
  l.dirty=true; }
void Editor::drawModLed(int s){ Layer& l=layers[LL+s]; for(int y=0;y<l.h*2;y++)for(int x=0;x<l.w*2;x++){ size_t q=(size_t)(y+l.y*2)*DW*2+x+(l.x-DX)*2; uint32_t& d=l.px[y*l.w*2+x]; d=bg2_[q]; const uint8_t* p=(const uint8_t*)&on2_[q]; float r=hypotf(x-l.w,y-l.h)/l.w; blend(d,p[0],p[1],p[2],led2_[s]*min(1.f,max(0.f,(1-r)*4))); } l.dirty=true; }
// RATE and DEPTH in the drawer get the same arcs when another modulator moves them
void Editor::drawRateArcs(){ Engine& e=h_->engine(); const bool on=h_->modOpen()&&h_->get(pBypass)<.5f; for(int s=0;s<kMods;s++) for(int k=0;k<2;k++){ Layer& l=layers[LR+s*2+k]; bool act=false; for(int j=0;j<kMods&&on;j++) if(modOn(j)&&fabsf(amt(j,(k?tDepth:tRate)+s))>.004f) act=true; if(l.hidden==act){ l.hidden=!act; } if(!act) continue;
    const Layer& p=layers[LD]; for(int y=0;y<l.h*2;y++) memcpy(&l.px[y*l.w*2],&p.px[(size_t)(y+l.y*2)*p.w*2+(l.x-p.x)*2],l.w*8);
    const float b=h_->get(modId(s,k?mDepth:mRate)), v=min(1.f,max(0.f,b+(k?e.depthMod[s].load()*.5f:e.rateMod[s].load()))), rr=(k?MRD:MRR)*2*.976f; auto pt=[&](float q,float& x,float& y){ const float a=(q*270-135)*(float)M_PI/180; x=l.w+sinf(a)*rr; y=l.h-cosf(a)*rr; };
    const int n=max(1,(int)(fabsf(v-b)*40)); float x0,y0,x1,y1; pt(b,x0,y0); for(int i=1;i<=n;i++){ pt(b+(v-b)*i/n,x1,y1); capsule(l,x0,y0,x1,y1,2.2f,glowc,.9f); x0=x1;y0=y1; } pt(v,x1,y1); capsule(l,x1,y1,x1,y1,8,cyan,.22f); capsule(l,x1,y1,x1,y1,4.5f,{0xe8,0xff,0xfa},1); l.dirty=true; } }
// drawer display, in points: heading, then one row per modulator, level with its plate
static const int GH=28, CX0=28,CX1=158, KY=56,KH=20, OBX=6,OBW=28, MBX=38,MBW=34, XBX=75,XBW=20, TGX=100, PRY=36,PRH=36, GG=76,GC=19,GR=22;
// st 0 off, 1 filled, 2 frame, 4 white
static void key(Layer& l,int x,int y,int w,int h,const char* t,int st){ const C fr=st==0?C{0x3b,0x2f,0x78}:C{0x7a,0x5c,0xff}; if(st==1||st==4) rect(l,x,y,x+w,y+h,st==4?C{255,255,255}:C{0x5b,0x2f,0x9c},1); else { rect(l,x,y,x+w,y+3,fr,1); rect(l,x,y+h-3,x+w,y+h,fr,1); rect(l,x,y,x+3,y+h,fr,1); rect(l,x+w-3,y,x+w,y+h,fr,1); }
  float tw=text(l,t,0,0,34,cyan,1,false); text(l,t,x+(w-tw)/2,y+h/2+11,34,st==0?label:st==2?cyan:st==4?C{0x1a,0x0c,0x3c}:C{255,255,255},1); }
void Editor::drawModScreen(){ Layer& l=layers[LS]; const int w=l.w*2,h=l.h*2; const bool on=h_->get(pBypass)<.5f; fill(l.px.begin(),l.px.end(),0xff1a0608u); char v[40]; auto right=[&](const char* t,float x,float y,float z,C c,float a){ text(l,t,x-text(l,t,0,0,z,c,1,false),y,z,c,a); };
  if(pick_>=0){ const int s=pick_/3,k=pick_%3; rect(l,0,0,w,GH*2,{0x33,0x20,0x5f},.7f); snprintf(v,40,"MOD %d %s",s+1,k==0?"SHAPE":k==1?"TARGET":"TIME"); text(l,v,20,40,40,yellow,1); right("CLOSE",w-16,40,40,label,1);
    const int n=k==0?10:k==1?(int)kNumTargets:(int)kNotes, half=(n+1)/2, c=k==0?stepOf(modId(s,mShape),h_->get(modId(s,mShape))):k==1?mainOf(s):h_->get(modId(s,mSync))>=.5f?modNote(h_->get(modId(s,mRate))):-1;
    for(int i=0;i<n;i++){ const int cx=(i/half)*(w/2),cy=(PRY+(i%half)*PRH)*2; if(i==c) rect(l,cx+8,cy+4,cx+w/2-8,cy+PRH*2-4,pink,.55f); text(l,k==0?kShapes[i]:k==1?kTargets[i]:kModNote[i],cx+24,cy+48,40,cyan,1); } }
  else if(grid_) drawGrid();
  else { text(l,"MODULATORS",20,40,40,yellow,1); key(l,(230-58)*2,8,52*2,42,"GRID",1);
    for(int s=0;s<kMods;s++){ const int y0=(GH+s*MRY)*2; const float dep=h_->get(modId(s,mDepth))*2-1; const bool act=modOn(s), sy=h_->get(modId(s,mSync))>=.5f; const float al=act?1.f:.42f; const int sh=stepOf(modId(s,mShape),h_->get(modId(s,mShape))), tg=mainOf(s), pc=(int)lroundf(dep*100)*(1+stepOf(rangeId(s),h_->get(rangeId(s))));
      rect(l,0,y0,w,y0+3,act?zero:grid,.9f); rect(l,CX0*2,y0+12,CX1*2+6,y0+KY*2-6,{0x0c,0x08,0x26},1); snprintf(v,40,"%d",s+1); text(l,v,20,y0+40,42,yellow,al);
      int more=0; for(int t=0;t<kNumTargets;t++) if(t!=tg&&fabsf(h_->get(cellId(s,t))-.5f)>.002f) more++; if(more){ snprintf(v,40,"+%d",more); text(l,v,14,y0+76,32,label,al); }
      // dim: the whole shape. bright: what arrives at the target. FOLLOW and HIT stand on their zero line
      const bool uni=sh==sFollow||sh==sHit; const float tall=uni?80:40, mid=y0+(uni?(dep<0?14:KY*2-16):KY)+(uni?0:2), x0=CX0*2+4, dx=(CX1*2-x0-6)/(kTrace-1.f); auto at=[&](const float* q,int k){ return mid-min(1.f,max(-1.f,q[(tracePos_+k)%kTrace]))*tall; };
      for(int k=1;k<kTrace;k++) capsule(l,x0+(k-1)*dx,at(wave_[s],k-1),x0+k*dx,at(wave_[s],k),1.2f,zero,.55f*al);
      for(int x=(int)x0;x<(int)(x0+dx*(kTrace-1));x++){ const float k=(x-x0)/dx; const int i=min(kTrace-2,(int)k); const float a=at(trace_[s],i), y=a+(at(trace_[s],i+1)-a)*(k-i); rect(l,x,(int)min(y,mid),x+1,(int)max(y,mid),cyan,.16f*al); }
      for(int k=1;k<kTrace;k++) capsule(l,x0+(k-1)*dx,at(trace_[s],k-1),x0+k*dx,at(trace_[s],k),2.2f,cyan,al);
      if(act){ const float X=x0+dx*(kTrace-1),Y=at(trace_[s],kTrace-1); capsule(l,X,Y,X,Y,10,yellow,.3f); capsule(l,X,Y,X,Y,5.5f,yellow,1); }
      if(pc) snprintf(v,40,"%+d%%",pc); else snprintf(v,40,"0%%"); right(v,w-14,y0+34,36,label,al); if(sh!=sDice) right(sy?"SYNC":"FREE",w-14,y0+70,36,label,al); formatModRate(h_->get(modId(s,mRate)),sy,sh,v,40); right(v,w-14,y0+(sh==sDice?88:106),36,cyan,al);
      key(l,OBX*2,y0+KY*2,OBW*2,KH*2,act?"ON":"OFF",act?1:0); key(l,MBX*2,y0+KY*2,MBW*2,KH*2,"MAP",map_==s?4:2); if(anyMod(s)) key(l,XBX*2,y0+KY*2,XBW*2,KH*2,"X",2); if(map_==s){ const C c{255,255,255}; const int y1=y0+MRY*2-2; rect(l,0,y0,w,y0+5,c,1); rect(l,0,y1-5,w,y1,c,1); rect(l,0,y0,5,y1,c,1); rect(l,w-5,y0,w,y1,c,1); } text(l,kTargets[tg],(anyMod(s)?TGX:TGX-20)*2,y0+KY*2+31,36,yellow,al); right(kShapes[sh],w-14,y0+KY*2+31,36,cyan,al); } }
  for(int y=0;y<h;y+=6) rect(l,0,y,w,y+2,{0,0,0},.32f); if(!on) rect(l,0,0,w,h,{4,3,12},.65f); l.dirty=true; }
// the table: columns are modulators, rows are targets. Up is plus, down is minus, dragged right in the field
void Editor::drawGrid(){ Layer& l=layers[LS]; const int w=l.w*2; char v[24]; rect(l,0,0,w,GH*2,{0x33,0x20,0x5f},.7f); key(l,12,8,GG*2-32,42,"BACK",1);
  for(int s=0;s<kMods;s++){ snprintf(v,24,"%d",s+1); const float tw=text(l,v,0,0,38,yellow,1,false); text(l,v,(GG+(s+.5f)*GC)*2-tw/2,40,38,yellow,modOn(s)?1.f:.42f); }
  for(int t=0;t<kNumTargets;t++){ const int y0=(GH+4+t*GR)*2, m=y0+GR; text(l,kTargets[t],12,y0+31,31,t>=tRate?label:cyan,.95f); if(t==tRate||t==tDepth) rect(l,8,y0-1,w-8,y0+1,zero,.8f);
    for(int s=0;s<kMods;s++){ const float a=min(1.f,max(-1.f,amt(s,t))); const int x0=(GG+s*GC)*2+2,x1=x0+GC*2-4; rect(l,x0,y0+3,x1,y0+GR*2-3,{0x33,0x20,0x5f},.35f); if(fabsf(a)<.004f){ rect(l,(x0+x1)/2-3,m-2,(x0+x1)/2+3,m+2,grid,1); continue; }
      const int e=(int)(m-a*(GR-3)); rect(l,x0,min(m,e),x1,max(m,e),a>0?pink:C{0x3a,0x6c,0xff},modOn(s)?.6f:.22f); snprintf(v,24,"%d",abs((int)lroundf(a*100))*(1+stepOf(rangeId(s),h_->get(rangeId(s))))); const float tw=text(l,v,0,0,27,cyan,1,false); text(l,v,(x0+x1)/2.f-tw/2,m+9,27,t==mainOf(s)?yellow:C{255,255,255},1); } } }
void Editor::modDown(float x,float y){ x-=layers[LS].x; y-=layers[LS].y; const int w=layers[LS].w;
  if(pick_>=0){ const int s=pick_/3,k=pick_%3, n=k==0?10:k==1?(int)kNumTargets:(int)kNotes, half=(n+1)/2; if(y<GH){ if(x>w-64) pick_=-1; return; } const int row=(int)((y-PRY)/PRH), i=(x>=w/2?half:0)+row; if(y<PRY||row<0||row>=half||i>=n) return;
    if(k==0) put(modId(s,mShape),i/9.f); else if(k==1) setTarget(s,i); else { put(modId(s,mRate),i/(kNotes-1.f)); if(h_->get(modId(s,mSync))<.5f) put(modId(s,mSync),1); } pick_=-1; return; }
  if(grid_){ const int s=(int)((x-GG)/GC), t=(int)((y-GH-4)/GR); if(y<GH){ if(x<GG-4) grid_=false; else if(x>=GG&&s<kMods) pick_=s*3; return; } if(x<GG||y<GH+4||s>=kMods||t>=kNumTargets) return;
    if(!active(s)&&t!=mainOf(s)) setTarget(s,t); const int id=t==mainOf(s)?modId(s,mDepth):cellId(s,t);   // the first field becomes the main target, more are extras
    drag_=id; kind_=0; cell_=true; moved_=false; beg(id); acc_=h_->get(id); touch(id); return; }
  if(y<GH){ if(x>=w-60) grid_=true; return; } const int s=(int)((y-GH)/MRY); if(s>=kMods) return; const float q=y-GH-s*MRY;
  if(q>=KY){ if(x<OBX+OBW+2){ if(!active(s)){ if(!modOn(s)) put(onId(s),1); put(modId(s,mDepth),.7f); } else put(onId(s),modOn(s)?0.f:1.f); }   // without any effect the first click starts it at +40 %
    else if(x<MBX+MBW+3){ if(map_==s) endMap(); else startMap(s); } else if(x<XBX+XBW+2&&anyMod(s)) clearMod(s); else if(x<w-62) pick_=s*3+1; else pick_=s*3; return; }
  if(x<CX1+6){ int more=0; for(int t=0;t<kNumTargets;t++) if(t!=mainOf(s)&&fabsf(h_->get(cellId(s,t))-.5f)>.002f) more++; if(x<CX0&&q>22&&more) grid_=true; else pick_=s*3; return; }
  if(q<20) grid_=true; else if(stepOf(modId(s,mShape),h_->get(modId(s,mShape)))==sDice) return; else if(q<37){ const int id=modId(s,mSync); put(id,h_->get(id)>=.5f?0.f:1.f); } else pick_=s*3+2; }
void Editor::clearMods(){ for(int s=0;s<kMods;s++){ put(modId(s,mDepth),.5f); if(h_->get(rangeId(s))!=0) put(rangeId(s),0); for(int t=0;t<kNumTargets;t++) if(h_->get(cellId(s,t))!=.5f) put(cellId(s,t),.5f); } }
void Editor::diceMods(){ clearMods(); int pool[]={tStructure,tBright,tDamping,tPosition,tTune,tDrive,tMix,tDrunk,tStoned,tSpaced,tRate+(int)(rnd()*7.99f)}; for(int i=10;i>0;i--) swap(pool[i],pool[(int)(rnd()*(i+.999f))]); int n=2+(int)(rnd()*3.99f);
  for(int s=0;s<kMods;s++){ if(!modOn(s)) put(onId(s),1); int sh=(int)(rnd()*9.99f),t=pool[s]; if(t==tTune&&sh!=sRandom&&sh!=sDice&&rnd()<.7f) sh=sRandom; float d=.2f+.55f*rnd(); if(t==tTune&&sh!=sRandom&&sh!=sDice) d*=.08f; if(t==tMix||t==tDrive) d*=.6f; if(rnd()<.35f) d=-d; if(s>=n) d=0; bool sy=rnd()<.75f;
    put(modId(s,mShape),sh/9.f); put(modId(s,mSync),sy); put(modId(s,mRate),sy?rateForBeats(kOldBeats[2+(int)(rnd()*11.99f)]):.25f+.45f*rnd()); put(modId(s,mTarget),(float)t/(kNumTargets-1)); put(modId(s,mDepth),.5f+d/2); } }
void Editor::changeSize(int d){ static const int st[]={50,60,70,80,90,100,115,130,150}; float old=h_->uiScale(); int c=(int)lroundf(old*100),n=c; if(d==0) n=(int)lroundf(kStdScale*100); else if(d>0){ for(int i=0;i<9;i++) if(st[i]>c+1){ n=st[i]; break; } } else for(int i=8;i>=0;i--) if(st[i]<c-1){ n=st[i]; break; }
  h_->uiScale()=n/100.f; if(resize&&!resize(h_->modOpen())){ h_->uiScale()=old; msg_="THE HOST KEEPS THIS WINDOW SIZE"; } else { closedScale_=0; char b[24]; snprintf(b,24,"SIZE %d%%",n); msg_=b; } msgT_=2; touched_=-1; }
void Editor::toggleDrawer(){ endMap(); if(sel_>=pMod&&sel_<kNumParams) select(-1); bool o=!h_->modOpen(); h_->modOpen()=o; float old=h_->uiScale(); 
  // the open device is wide: shrink it to fit the screen, and go back to the chosen size when it closes
  if(o){ const float sw=ui?ui->screenWidth():0; closedScale_=0; if(sw>400){ const float mx=max(.5f,floorf((sw-20)/WO*20)/20); if(old>mx){ closedScale_=old; autoScale_=h_->uiScale()=mx; } } } else if(closedScale_>0&&fabsf(old-autoScale_)<.01f) h_->uiScale()=closedScale_;
  if(resize&&!resize(o)){ h_->uiScale()=old; h_->modOpen()=!o; msg_="THE HOST KEEPS THIS WINDOW SIZE"; msgT_=3; return; } for(int i=LD;i<LR;i++){ layers[i].hidden=!o; layers[i].dirty=true; } for(int i=LR;i<LG;i++) layers[i].hidden=true; pick_=-1; if(o){ drawDrawer(); drawModScreen(); for(int i=0;i<kMods;i++) drawModLed(i); } drawPanel(); }
// PLUCK and RANDOM light up in small pictures of their own, the big one stays as it is
void Editor::drawGlow(int i){ Layer& l=layers[LG+i]; const float a=i?rndGlow_:pluckGlow_; if(a<=0){ l.hidden=true; return; } for(int y=0;y<l.h*2;y++) memcpy(&l.px[(size_t)y*l.w*2],&bg_[(size_t)(y+l.y*2)*W*2+l.x*2],(size_t)l.w*8); mixOn(l,on_,i?RX:PX,i?RY:PY,46,46,46,a); if(map_>=0) for(auto& d:l.px) d=((d>>1)&0x7f7f7fu)|0xff000000u; l.hidden=false; l.dirty=true; }
void Editor::drawPanel(){ for(int i=0;i<2;i++) drawGlow(i); Layer& l=layers[0]; memcpy(l.px.data(),bg_,(size_t)W*H*16);
  for(auto& k:knobs) pointer(l,k.id,k.x*2,k.y*2,k.r);
  { const uint32_t* t=tog_[h_->modOpen()?1:0]; for(int y=0;y<CTH;y++) for(int x=0;x<CTW;x++){ const uint8_t* p=(const uint8_t*)&t[y*CTW+x]; size_t yy=(size_t)(y+FY*2-CTH/2); if(p[3]&&yy<(size_t)H*2) blend(l.px[yy*W*2+x+MX*2-CTW/2],p[0],p[1],p[2],p[3]/255.f); } }
  if(stepOf(pSource,h_->get(pSource))==1) mixOn(l,on_,TX,TY,46,54,54,1);
  mixOn(l,on_,OX,OY,42,46,46,h_->get(pBypass)>=.5f?0:1);
  if(map_>=0){ for(uint32_t& d:l.px){ d=((d>>1)&0x7f7f7fu)|0xff000000u; } const uint32_t* q=nullptr; (void)q;
    for(auto& k:knobs) for(int t=0;t<kOwn;t++) if(kTargetParam[t]==k.id){ const float R=(k.r+4)*2.f; for(int y=(int)(k.y*2-R);y<k.y*2+R;y++) for(int x=(int)(k.x*2-R);x<k.x*2+R;x++) if(hypotf(x-k.x*2,y-k.y*2)<R) l.px[(size_t)y*W*2+x]=bg_[(size_t)y*W*2+x]; pointer(l,k.id,k.x*2,k.y*2,k.r); mapRing(l,k.x*2,k.y*2,(k.r+6)*2,t,5); } }
  l.dirty=true; }
// output level, left and right: 26 fields from -60 to +3 dB, one stays lit at the highest level of the last second
void Editor::drawLeds(){ Layer& l=layers[2]; const int w=l.w*2,h=l.h*2,N=26; const bool on=h_->get(pBypass)<.5f; fill(l.px.begin(),l.px.end(),0xff1a0608u);
  auto pos=[&](float p){ const float db=20*log10f(p+1e-6f); return db<=-60?0.f:min((float)N,(db<-24?(db+60)/36*9:9+(db+24)/27*17)); };
  for(int c=0;c<2;c++){ const int x=12+c*30, lit=(int)ceilf(pos(met_[c])-.05f), tp=(int)ceilf(pos(top_[c])-.05f)-1;
    for(int i=0;i<N;i++){ const int y=316-i*12; const C k=i<19?cyan:i<24?yellow:pink; rect(l,x,y-8,x+26,y+1,k,i<lit||(i==tp&&tp>=0)?1.f:.15f); }
    const char* t=c?"R":"L"; const float tw=text(l,t,0,0,28,label,1,false); text(l,t,x+13-tw/2,h-14,28,label,1); }
  for(int y=0;y<h;y+=6) rect(l,0,y,w,y+2,{0,0,0},.32f); if(!on) rect(l,0,0,w,h,{4,3,12},.65f); if(map_>=0) for(auto& d:l.px) d=((d>>1)&0x7f7f7fu)|0xff000000u;
  l.dirty=true; }
// the simple picture when the bull is off: how loud each range of the ringing is, the played note in yellow
void Editor::spectrum(Layer& l,bool on,float dt){ Engine& e=h_->engine(); const int n=4096, nb=20; static float re[4096],im[4096],win[4096]; static bool ready=false; if(!ready){ for(int i=0;i<n;i++) win[i]=.5f-.5f*cosf(6.2831853f*i/n); ready=true; }
  const uint32_t p=e.scopePos.load(memory_order_acquire); for(int i=0;i<n;i++){ int k=i,q=0; for(int b=0;b<12;b++){ q=q<<1|(k&1); k>>=1; } re[q]=e.scope[(p+i)&4095].load(memory_order_relaxed)*win[i]; im[q]=0; }
  for(int m=2;m<=n;m<<=1){ const float a=-6.2831853f/m, cs=cosf(a), sn=sinf(a); for(int k=0;k<n;k+=m){ float c=1,d=0; for(int j=0;j<m/2;j++){ const int u=k+j,v=u+m/2; const float x=re[v]*c-im[v]*d, y=re[v]*d+im[v]*c; re[v]=re[u]-x; im[v]=im[u]-y; re[u]+=x; im[u]+=y; const float t=c*cs-d*sn; d=c*sn+d*cs; c=t; } } }
  const float lo=60,hi=8000,st=powf(hi/lo,1.f/nb), fn=440*powf(2.f,(e.shownNote.load()-69)/12); const bool ring=e.level.load()>1e-3f; const int X0=1122, Y0=304;
  rect(l,X0-4,Y0+4,X0+nb*23+2,Y0+7,zero,.8f);
  for(int b=0;b<nb;b++){ const float f0=lo*powf(st,b), f1=f0*st; const int k0=max(1,(int)(f0*n/48000)), k1=max(k0+1,(int)ceilf(f1*n/48000)); float mg=0; for(int k=k0;k<=k1&&k<n/2;k++) mg=max(mg,hypotf(re[k],im[k])); const float db=20*log10f(mg/(n/4)+1e-7f), t=on?min(1.f,max(0.f,(db+66)/60)):0;
    bar_[b]=t>bar_[b]?bar_[b]+(t-bar_[b])*.6f:max(t,bar_[b]-dt*1.1f); const int c=(int)lroundf(bar_[b]*23), x=X0+b*23; const bool own=ring&&fn>=f0&&fn<f1; for(int i=0;i<c;i++) rect(l,x,Y0-7-i*10,x+16,Y0-i*10,i==c-1?pink:own?yellow:cyan,1); if(!c) rect(l,x,Y0-2,x+16,Y0,grid,1); }
  text(l,"60",X0-2,l.h*2-16,34,label,1); { const char* t="OVERTONES"; const float tw=text(l,t,0,0,34,yellow,1,false); text(l,t,X0+nb*11.5f-tw/2,l.h*2-16,34,yellow,1); } { const float tw=text(l,"8K",0,0,34,label,1,false); text(l,"8K",X0+nb*23-6-tw,l.h*2-16,34,label,1); } }

void Editor::drawScreen(){ Layer& l=layers[1]; int w=l.w*2,h=l.h*2; bool on=h_->get(pBypass)<.5f; Engine& e=h_->engine();
  fill(l.px.begin(),l.px.end(),0xff1a0608u);
  for(int x=110;x<w;x+=110) rect(l,x,0,x+2,h,grid,.55f); for(int y=70;y<h;y+=62) rect(l,0,y,w,y+2,grid,.55f);
  const int mid=198; for(int x=0;x<(page_==Main?BE+6:w);x+=16) rect(l,x,mid-1,x+9,mid+1,zero,.8f);
  if(page_!=Main) drawPresetPage(); else {
  float s[4096]; uint32_t p=e.scopePos.load(memory_order_acquire); for(int i=0;i<4096;i++) s[i]=e.scope[(p+i)&4095].load(memory_order_relaxed);
  // scope, started at a rising zero crossing so it stands still
  int st=0; for(int i=1;i<1400;i++) if(s[i-1]<=0&&s[i]>0){ st=i; break; }
  float pk=0; for(int i=0;i<1760;i++) pk=max(pk,fabsf(s[st+i])); float g=pk>.0005f? min(1.f,.35f+.9f*powf(pk,.6f))/pk*82 : 0;
  float px=0,py=mid-s[st]*g; 
  const int B=BE;   // the wave and all text stay left of this, the bull stands to the right
  for(int pass=0;pass<2;pass++){ px=0;py=mid-s[st]*g; for(int x=4;x<B+12;x+=4){ float y=mid-s[min(4095,st+x)]*g*min(1.f,(B+12-x)/90.f); if(pass==0) capsule(l,px,py,(float)x,y,6,glowc,.13f); else capsule(l,px,py,(float)x,y,2.6f,cyan,1); px=x;py=y; } }
  // top row: presets left, last touched control right. bottom row: status
  rect(l,0,0,B,62,{8,6,26},.8f); rect(l,0,h-46,B,h,{8,6,26},.8f);
  { float db=20*log10f(e.level.load()+1e-6f); if(h_->bull()) bull_->draw(l,on?min(1.f,max(0.f,(db+46)/42)):0,on); else spectrum(l,on,1/30.f); } char v[40];
  string nm=h_->presetName()[0]?h_->presetName():"Init"; nm=upper(nm); if(edited()) nm+="*";
  tri(l,34,31,-1,cyan); tri(l,68,31,1,cyan); { float sz=54,tw; while((tw=text(l,nm.c_str(),0,0,sz,yellow,1,false))>(NX1-NX0)*2-12&&sz>22) sz-=2; text(l,nm.c_str(),(NX0+NX1)-tw/2,31+sz*.3f,sz,yellow,1); }
  rect(l,SX0*2,10,SX1*2,52,{0x5b,0x2f,0x9c},.8f); { float tw=text(l,"SAVE",0,0,40,cyan,1,false); text(l,"SAVE",(SX0+SX1)-tw/2,43,40,cyan,1); }
  // auto gain sits where the last touched control shows up, and makes room for it
  if(!h_->synth()&&touched_<0&&msg_.empty()){ const bool on2=h_->get(pAgc)>=.5f; rect(l,GX0*2,10,GX1*2,52,{0x5b,0x2f,0x9c},.8f); const float x=text(l,"AUTO GAIN",GX0*2+14,43,40,label,1); if(on2) snprintf(v,40,"%+.0f dB",roundf(e.autoDb.load())+0.f); else snprintf(v,40,"OFF"); text(l,v,x+14,43,40,cyan,1); }
  { const bool b=h_->bull(); const C c=b?cyan:label; text(l,"BULL",BX0*2+4,43,38,c,1); const float x0=BX0*2+93,x1=x0+30; capsule(l,x0,31,x1,31,13,c,1); capsule(l,x0,31,x1,31,10.5f,b?C{0x14,0x3c,0x40}:C{0x16,0x10,0x30},1); capsule(l,b?x1:x0,31,b?x1:x0,31,7.5f,c,1); }
  for(int i=0;i<2;i++){ const bool can=i?h_->history.canRedo():h_->history.canUndo(), hot=over_==i&&can; const int x0=UX[i]*2,y0=UY*2,x1=x0+UW*2,y1=y0+UH*2; rect(l,x0,y0,x1,y1,hot?C{0xc9,0xa8,0xff}:can?C{0x5b,0x2f,0x9c}:C{0x33,0x20,0x5f},can?1.f:.7f); const C c=hot?C{0x1a,0x0c,0x3c}:cyan; const float al=can?1.f:.38f, X=(x0+x1)/2.f, Y=(y0+y1)/2.f, d=i?1.f:-1.f;
    vector<Bull::P> a,t{{X+d*23,Y-5,true},{X+d*5,Y-19,false},{X+d*4,Y+9,false}}; for(int k=0;k<=24;k++){ const float u=k/24.f,v=1-u; a.push_back({X+d*2*(v*v*v*-8+3*v*v*u*-10+3*v*u*u*-3+u*u*u*4),Y+2*(v*v*v*7.5f+3*v*v*u*-1.5f+3*v*u*u*-4.5f+u*u*u*-3.5f),k==0}); } vector<Bull::P> b; for(int q=0;q<2;q++) for(int k=0;k<=24;k++){ const int m=q?24-k:k; const auto &p0=a[max(0,m-1)],&p1=a[min(24,m+1)]; const float ex=p1.x-p0.x,ey=p1.y-p0.y,n=hypotf(ex,ey),z=q?-3.2f:3.2f; b.push_back({a[m].x-ey/n*z,a[m].y+ex/n*z,b.empty()}); } Bull::area(l,b,c,al); Bull::area(l,t,c,al); }
  if(over_>=0){ const char* t=over_?"REDO":"UNDO"; const float tw=text(l,t,0,0,40,cyan,1,false), x=UX[0]*2-18-tw; rect(l,(int)x-10,UY*2,UX[0]*2-6,(UY+UH)*2,{8,6,26},.85f); text(l,t,x,43,40,cyan,1); }
  if(map_>=0){ rect(l,0,h-48,B,h,{0x33,0x20,0x5f},1); snprintf(v,40,"MOD %d",map_+1); float x=text(l,v,28,h-13,40,yellow,1)+26; const string mv=moves(map_); const C white{255,255,255}; const bool has=hov_>=0&&fabsf(amt(map_,hov_))>.004f; const string s2=hov_>=0?(has?"CLICK FREES ":"")+string(kTargets[hov_]):mv.empty()?string("CLICK A KNOB TO MOVE IT"):mv; text(l,s2.c_str(),x,h-13,40,hov_>=0?(has?white:cyan):mv.empty()?cyan:white,1); float e=B-20; if(anyMod(map_)){ rect(l,B-112,h-44,B-6,h-4,{0x5b,0x2f,0x9c},1); text(l,"CLEAR",B-99,h-13,40,white,1); e=B-128; } const char* k="SHIFT ADDS"; float tw=text(l,k,0,0,40,label,1,false); text(l,k,e-tw,h-13,40,label,1); } else {
  auto pair=[&](float x,const char* a,const char* b){ x=text(l,a,x,h-14,38,label,1); text(l,b,x+14,h-14,38,cyan,1); };
  auto val=[&](int id){ formatParam(id,h_->get(id),v,40); return v; };
  pair(28,"MODE",val(pMode)); { float n=e.shownNote.load(); if(e.level.load()<1e-4f&&played()<0) n=tuneNote(h_->get(pTune)); formatParam(pTune,(n-12)/72,v,40); pair(h_->synth()?320:300,"NOTE",v); }
  if(h_->synth()){ pair(580,"POLY",val(pPoly)); pair(730,"AUTO",val(pAuto)); }
  else { pair(552,"POLY",val(pPoly)); pair(676,"AUTO",val(pAuto)); rect(l,MX0*2,h-44,MX1*2,h-4,{0x5b,0x2f,0x9c},.8f); pair(MX0*2+12,"MIDI",val(pMidi)); } }
  auto val=[&](int id){ formatParam(id,h_->get(id),v,40); return v; };
  const int R=BX0*2-22;
  if(touched_>=0){ string t=upper(kParams[touched_].name); val(touched_); if(touched_>=pMod&&modWhat(touched_)==mRate){ int s2=(touched_-pMod)/kModStride; formatModRate(h_->get(touched_),h_->get(modId(s2,mSync))>=.5f,stepOf(modId(s2,mShape),h_->get(modId(s2,mShape))),v,40); } float a=min(1.f,touchT_*2), z=54,tw; while((tw=text(l,t.c_str(),0,0,z,label,1,false)+18+text(l,v,0,0,z,label,1,false))>R-SX1*2-16&&z>20) z-=2; float x=text(l,t.c_str(),R-tw,31+z*.3f,z,label,a); text(l,v,x+18,31+z*.3f,z,cyan,a); }
  else if(!msg_.empty()){ float z=42,tw; while((tw=text(l,msg_.c_str(),0,0,z,cyan,1,false))>R-SX1*2-16&&z>20) z-=2; text(l,msg_.c_str(),R-tw,31+z*.3f,z,cyan,1); }
  }
  for(int y=0;y<h;y+=6) rect(l,0,y,w,y+2,{0,0,0},.32f);
  if(!on) rect(l,0,0,w,h,{4,3,12},.65f);
  l.dirty=true; }

float Editor::shown(int id){ for(int t=0;t<kOwn;t++) if(kTargetParam[t]==id) for(int s=0;s<kMods;s++) if(modOn(s)&&fabsf(amt(s,t))>.004f) return min(1.f,max(0.f,h_->engine().modded[id].load())); return h_->get(id); }
void Editor::tick(float dt){ stepCase(); if(!h_->history.ready){ findRef(); h_->history.reset(*h_); drawBoard(); } h_->history.tick(*h_,dt); if(keyId_>=0&&(keyT_-=dt)<=0) releaseKey();
  if(overBadge_||drag_>=kHoodSwitch){ if(layers[LB].hidden){ if((hoodT_+=dt)>.034f) openBoard(true); } else hoodT_=0; } else if(!layers[LB].hidden){ if((hoodT_+=dt)>.14f) openBoard(false); } else hoodT_=0;
  if(map_>=0) blink_+=dt; Engine& e=h_->engine(); bool ch=false; for(int i=0;i<kNumParams;i++){ float v=h_->get(i); if(v!=last_[i]){ last_[i]=v; ch=true; } }
  uint32_t st=e.strums.load(); if(st!=strums_){ if(h_->get(pBypass)<.5f) bull_->hit(); strums_=st; pluckGlow_=1; } else if(h_->get(pPluck)<.5f) pluckGlow_=max(0.f,pluckGlow_-dt*6); if(h_->get(pPluck)>=.5f) pluckGlow_=1;
  rndGlow_= drag_==1000?1:max(0.f,rndGlow_-dt*5);
  if(shownGlow_[0]!=pluckGlow_||shownGlow_[1]!=rndGlow_){ shownGlow_[0]=pluckGlow_;shownGlow_[1]=rndGlow_; for(int i=0;i<2;i++) drawGlow(i); }
  if(ch){ drawPanel(); if(h_->modOpen()) drawDrawer(); }
  { bool g2=false; for(int b=0;b<2;b++){ float t=drag_==1001+b?1:max(0.f,glow2_[b]-dt*5); if(t!=glow2_[b]){ glow2_[b]=t; g2=true; } } if(g2&&h_->modOpen()) drawDrawer(); }
  tracePos_=(tracePos_+1)%kTrace; for(int i=0;i<kMods;i++){ const float o=e.modOut[i].load(), sg=h_->get(modId(i,mDepth))<.498f?-1.f:1.f; const int now=(tracePos_+kTrace-1)%kTrace; wave_[i][now]=e.modRaw[i].load()*sg; trace_[i][now]=modOn(i)?o*sg:0; float t=h_->get(pBypass)<.5f?min(1.f,fabsf(o)*1.6f):0; if(fabsf(t-led2_[i])>.01f){ led2_[i]=t; if(h_->modOpen()) drawModLed(i); } }
  if(h_->modOpen()) drawModScreen(); drawOverlays(); drawRateArcs();
  { bool lch=false; for(int c=0;c<2;c++){ const float p=min(4.f,e.peak[c].exchange(0)), old=met_[c], ot=top_[c]; met_[c]=p>met_[c]?p:met_[c]*powf(10.f,-dt*26/20); if(met_[c]<1e-4f) met_[c]=0; if(p>=top_[c]){ top_[c]=p; topT_[c]=1; } else if((topT_[c]-=dt)<=0) top_[c]*=powf(10.f,-dt*40/20); if(top_[c]<1e-4f) top_[c]=0; lch|=old!=met_[c]||ot!=top_[c]; } if(lch||ch) drawLeds(); }
  if(!hint_.empty()&&!hintOff_&&drag_<0&&map_<0){ hintT_+=dt; if(hintT_>=.7f&&layers[LH].hidden) showHint(hint_,mx_,my_); }
  if(touched_>=0&&drag_<0){ touchT_-=dt; if(touchT_<=0) touched_=-1; }
  if(msgT_>0&&(msgT_-=dt)<=0&&page_==Main) msg_.clear();
  { float w[16]; for(int i=0;i<16;i++) w[i]=shown(i); if(played()>=0) w[pTune]=played(); if(h_->bull()){ bull_->stoned=h_->get(pStoned); bull_->spaced=h_->get(pSpaced); bull_->step(dt,w); } } drawScreen(); }

bool Editor::edited(){ for(int i=0;i<kNumParams;i++) if(inPreset(i)&&!(i==pMix&&h_->synth())&&fabsf(h_->ref[i]-h_->get(i))>2e-4f) return true; return false; }
void Editor::setName(const string& n){ snprintf(h_->presetName(),32,"%s",n.c_str()); }
void Editor::load(const Preset& p){ for(int i=0;i<kNumParams;i++) if(inPreset(i)&&!(i==pMix&&h_->synth())){ beg(i); h_->set(i,p.v[i]); fin(i); } memcpy(h_->ref,p.v,sizeof h_->ref); h_->trim=p.trim; setName(p.name); touched_=-1; msg_.clear(); }
void Editor::step(int d){ user_=userPresets(); auto& f=factoryPresets(); int n=(int)(f.size()+user_.size()), cur=-1; string nm=h_->presetName()[0]?h_->presetName():"Init"; auto at=[&](int i)->const Preset&{ return i<(int)f.size()?f[i]:user_[i-f.size()]; };
  for(int i=0;i<n;i++) if(at(i).name==nm) cur=i; cur=cur<0?(d>0?0:n-1):(cur+d+n)%n; Preset p=at(cur); load(p); }
void Editor::openSave(){ page_=Save; msg_.clear(); overwrite_.clear(); string n=h_->presetName(); for(auto& p:factoryPresets()) if(p.name==n) n.clear(); if(n.empty()) n="My Bull"; if(ui) ui->openText(40+200,130+66,480,34,n.c_str()); }
void Editor::submitName(){ if(page_!=Save) return; string n=cleanName(ui?ui->text():h_->presetName()); if(n.empty()){ msg_="PLEASE TYPE A NAME"; return; }
  for(auto& p:factoryPresets()) if(!strcasecmp(p.name.c_str(),n.c_str())){ msg_="NAME IS TAKEN BY A FACTORY PRESET"; return; }
  user_=userPresets(); for(auto& p:user_) if(!strcasecmp(p.name.c_str(),n.c_str())&&overwrite_!=n){ overwrite_=n; msg_="NAME EXISTS. SAVE AGAIN TO OVERWRITE"; return; }
  float v[kNumParams]; for(int i=0;i<kNumParams;i++) v[i]=h_->get(i); if(!savePreset(n,v,h_->trim)){ msg_="COULD NOT SAVE. TRY ANOTHER NAME"; return; }
  h_->history.commit(*h_); setName(n); snap(); h_->history.sync(*h_); user_=userPresets(); if(ui) ui->closeText(); page_=Main; msg_="SAVED"; msgT_=2; }
void Editor::drawPresetPage(){ Layer& l=layers[1]; int w=l.w*2,h=l.h*2; rect(l,0,0,w,h,{8,6,26},.9f);
  if(page_==Save){ text(l,"SAVE AS",60,190-20,54,label,1); const char* t[2]={"SAVE","CANCEL"}; for(int i=0;i<2;i++){ int x0=(200+i*150)*2; rect(l,x0,240,x0+260,296,i?C{0x33,0x20,0x5f}:C{0x5b,0x2f,0x9c},1); float tw=text(l,t[i],0,0,46,cyan,1,false); text(l,t[i],x0+130-tw/2,283,46,cyan,1); } if(!msg_.empty()) text(l,msg_.c_str(),60,60,42,yellow,1); return; }
  const vector<Preset>& L=mine_?user_:factoryPresets(); rect(l,0,0,w,52,{0x33,0x20,0x5f},.7f);
  text(l,"FACTORY",28,40,46,mine_?label:cyan,1); text(l,"MY PRESETS",240,40,46,mine_?cyan:label,1); if(mine_&&(int)L.size()>PER){ char b[32]; snprintf(b,32,"%d/%d",listPage_+1,((int)L.size()+PER-1)/PER); tri(l,900,27,-1,cyan); text(l,b,926,40,42,cyan,1); tri(l,1030,27,1,cyan); }
  text(l,"SHOW FOLDER",1140,40,42,label,1); text(l,"CLOSE",1490,40,46,label,1);
  if(!mine_){ const string curN=h_->presetName()[0]?h_->presetName():"Init"; rect(l,0,52,CG*2,h,{0x33,0x20,0x5f},.45f);
    for(int c=0;c<kCats;c++){ int cx=14+(c/6)*196,cy=60+(c%6)*50; if(c==cat_) rect(l,cx-4,cy,cx+186,cy+44,pink,.55f); text(l,kCatNames[c],cx+8,cy+35,42,yellow,1); }
    for(int k=0,i0=catStart(cat_),cnt=min(catStart(cat_+1)-i0,5*ROWS);k<cnt;k++){ const int i=i0+k; float cx=CG*2+16+(k/ROWS)*PW*2; int cy=58+(k%ROWS)*43; if(L[i].name==curN) rect(l,(int)cx-6,cy+1,(int)(cx+PW*2-12),cy+42,pink,.55f); string n=upper(L[i].name); float sz=40; while(text(l,n.c_str(),0,0,sz,cyan,1,false)>PW*2-18&&sz>24) sz-=1; text(l,n.c_str(),cx+2,cy+34,sz,cyan,1); } return; }
  if(mine_&&L.empty()) text(l,"NOTHING SAVED YET. CLOSE THIS AND CLICK SAVE",60,200,46,cyan,1);
  for(int k=0;k<PER&&listPage_*PER+k<(int)L.size();k++){ int i=listPage_*PER+k,cx=(k/ROWS)*(w/COLS),cy=58+(k%ROWS)*43; bool cur=L[i].name==(h_->presetName()[0]?h_->presetName():"Init"); if(cur) rect(l,cx+8,cy+1,cx+w/COLS-8,cy+42,pink,.55f);
    string n=upper(L[i].name); if(sure_==i){ n="DELETE? CLICK X"; } float sz=42; while(text(l,n.c_str(),0,0,sz,cyan,1,false)>w/COLS-(mine_?90:50)&&sz>24) sz-=2; text(l,n.c_str(),cx+28,cy+34,sz,sure_==i?yellow:cyan,1); if(mine_) text(l,"X",cx+w/COLS-48,cy+34,42,sure_==i?yellow:label,1); } }
int Editor::turnAt(float x,float y){ if(page_==Main) for(int i=0;i<2;i++) if(x>=UX[i]-2&&x<UX[i]+UW+2&&y>=0&&y<UY+UH+3) return i; return -1; }      // inside the display
void Editor::turn(bool fwd){ releaseKey(); const float md=h_->get(pMode); const string w=fwd?h_->history.redo(*h_):h_->history.undo(*h_); if(md!=h_->get(pMode)) h_->engine().audition=true; msg_=string(fwd?"REDO  ":"UNDO  ")+(w.empty()?"NOTHING LEFT":upper(w)); msgT_=1.6f; touched_=-1; drawBoard(); if(map_>=0) redrawMap(); }
void Editor::select(int id){ if(id==sel_) return; releaseKey(); const int old=sel_; sel_=id; if(ui) ui->focus(selected()||mapping()); drawPanel(); if(h_->modOpen()) drawDrawer(); if(old>=kHoodSwitch||id>=kHoodSwitch) drawBoard(); }
void Editor::releaseKey(){ if(keyId_>=0){ const int id=keyId_; keyId_=-1; fin(id); } }
// 1 % per press, with Shift 0.1 %. Steps go one further, TUNE a semitone, RATE in SYNC one note value
bool Editor::arrow(int d,bool fine){ if(sel_<0||map_>=0||drag_>=0) return false; if(sel_==kHoodSwitch){ setCircuit(h_->hood.mode+d); return true; } if(sel_==kHoodNoise){ setNoise(h_->hood.noise+d*(fine?.005f:.02f)); return true; }
  const int id=sel_, what=id>=pMod&&id<pCell?modWhat(id):-1; float s=fine?.001f:.01f; if(id==pTune) s=fine?1/720.f:1/72.f; else if(what==mDepth) s*=.5f; int n=id>=pRange&&id<pRange+kMods?3:kParams[id].steps; if(what==mRate&&h_->get(modId((id-pMod)/kModStride,mSync))>=.5f) n=kNotes-1; if(n) s=1.f/n;
  if(keyId_!=id){ releaseKey(); beg(id); keyId_=id; } keyT_=.3f; const float v=min(1.f,max(0.f,(roundf(h_->get(id)/s)+d)*s)); if(v!=h_->get(id)){ if(id==pMode) h_->engine().audition=true; h_->set(id,v); } touch(id); return true; }
void Editor::screenDown(float x,float y){ x-=layers[1].x; y-=layers[1].y;
  if(const int t=turnAt(x,y); t>=0){ turn(t==1); return; }
  if(page_==Main&&y<30&&x>=BX0&&x<BX1){ bool& b=h_->bull(); b=!b; saveBull(b); return; }
  if(page_==Main&&!h_->synth()&&y<28&&x>=GX0&&x<GX1){ const float v=h_->get(pAgc)>=.5f?0.f:1.f; beg(pAgc); h_->set(pAgc,v); fin(pAgc); msg_=v>0?"AUTO GAIN ON":"AUTO GAIN OFF"; msgT_=1.f; touched_=-1; return; }
  if(page_==Main&&!h_->synth()&&y>=layers[1].h-24&&x>=MX0&&x<MX1){ const float v=h_->get(pMidi)>=.5f?0.f:1.f; beg(pMidi); h_->set(pMidi,v); fin(pMidi); msg_=v>0?"MIDI NOTES TUNE AND HIT":"MIDI NOTES ONLY TUNE"; msgT_=2.5f; touched_=-1; return; }
  if(page_==Main){ if(y>32) return; if(x<26) step(-1); else if(x<48) step(1); else if(x>=NX0-4&&x<NX1){ page_=List; sure_=-1; listPage_=0; user_=userPresets(); mine_=false; for(auto& p:factoryPresets()) if(p.name==(h_->presetName()[0]?h_->presetName():"Init")) cat_=p.cat; for(size_t i=0;i<user_.size();i++) if(user_[i].name==h_->presetName()){ mine_=true; listPage_=(int)i/PER; } } else if(x>=SX0&&x<SX1) openSave(); return; }
  if(page_==Save){ if(y>=118&&y<=150){ if(x>=200&&x<330) submitName(); else if(x>=350&&x<480){ if(ui) ui->closeText(); page_=Main; msg_.clear(); } } return; }
  const vector<Preset>& L=mine_?user_:factoryPresets(); int pages=max(1,((int)L.size()+PER-1)/PER);
  if(y<27){ sure_=-1; if(x<110){ mine_=false; listPage_=0; } else if(x<245){ mine_=true; listPage_=0; user_=userPresets(); } else if(mine_&&x>=435&&x<460&&pages>1) listPage_=(listPage_+pages-1)%pages; else if(mine_&&x>=505&&x<535&&pages>1) listPage_=(listPage_+1)%pages; else if(x>=560&&x<700){ if(ui) ui->showFolder(presetDir().c_str()); } else if(x>=730) page_=Main; return; }
  if(!mine_){ if(x<CG){ int c=(int)(x/98.f),r=(int)((y-29)/25); if(y>=29&&c<2&&r>=0&&r<6) cat_=c*6+r; return; } int c=(int)((x-CG-5)/PW),r=(int)((y-29)/21.5f); if(y<29||x<CG+5||c<0||c>4||r<0||r>=ROWS) return; int i=catStart(cat_)+c*ROWS+r; if(i<catStart(cat_+1)){ Preset p=L[i]; load(p); } return; }   // the list stays open, to try one after the other
  int c=(int)(x/(layers[1].w/COLS)),r=(int)((y-29)/21.5f); if(y<29||c<0||c>=COLS||r<0||r>=ROWS) return; int i=listPage_*PER+c*ROWS+r; if(i>=(int)L.size()) return;
  if(mine_&&x-c*(layers[1].w/COLS)>layers[1].w/COLS-34){ if(sure_==i){ deletePreset(L[i].name); sure_=-1; user_=userPresets(); listPage_=min(listPage_,max(0,((int)user_.size()-1)/PER)); } else sure_=i; return; }
  sure_=-1; Preset p=L[i]; load(p); page_=Main; }
int Editor::hit(float x,float y,int* k){ for(auto& n:knobs) if(hypotf(x-n.x,y-n.y)<n.r+5){ *k=0; return n.id; }
  if(h_->modOpen()&&x>=DX){ const float X=x-DX; for(int s=0;s<kMods;s++){ const float Y=y-MRY*s; if(hypotf(X-MRX,Y-MRYK)<MRR+3){ *k=0; return modId(s,mRate); } if(hypotf(X-MDX,Y-MDYK)<MRD+3){ *k=0; return modId(s,mDepth); } if(fabsf(X-RSX)<17&&Y>=RSY-RSP*3-8&&Y<RVY+8){ *k=5; return rangeId(s); } } for(int b=0;b<2;b++) if(hypotf(X-BX[b],y-BY)<22){ *k=4; return 1001+b; } }
  if(fabsf(x-TX)<32&&fabsf(y-TY)<42){ *k=1; return pSource; } if(hypotf(x-PX,y-PY)<36){ *k=2; return pPluck; } if(hypotf(x-RX,y-RY)<36){ *k=3; return 1000; } if(hypotf(x-OX,y-OY)<36){ *k=1; return pBypass; } return -1; }
void Editor::touch(int id){ touched_=id; touchT_=2; }
void Editor::mouseDown(float x,float y,int clicks,bool add){ releaseKey(); want_=-1; press(x,y,clicks,add); if(want_!=sel_) select(want_); }
void Editor::press(float x,float y,int clicks,bool add){ hideHint(); hintOff_=true; drag_=-1; if(onBadge(x,y)){ boardDown(x,y,clicks); return; } if(map_>=0){ { const Layer& d=layers[1]; const float X=x-d.x,Y=y-d.y; if(X>=0&&X<d.w&&Y>=0&&Y<d.h){ if(const int t=turnAt(X,Y); t>=0){ turn(t==1); return; } if(Y>=d.h-24&&X>=BE/2-56&&X<BE/2&&anyMod(map_)){ clearMod(map_); return; } } }
     if(!h_->modOpen()) endMap(); else if(x<W||mapHit(x,y)>=0){ mapDown(x,y,add); return; } }   // while mapping, the device only picks targets
  { Layer& d=layers[1]; if(x>=d.x&&x<d.x+d.w&&y>=d.y&&y<d.y+d.h){ if(page_==Main&&h_->bull()&&Bull::onRing(x-d.x,y-d.y)){ drag_=pPluck; kind_=2; beg(pPluck); h_->set(pPluck,1); return; } screenDown(x,y); return; } if(fabsf(y-FY)<=17){ if(x>=40&&x<92){ changeSize(0); return; } if(fabsf(x-SM)<=16){ changeSize(-1); return; } if(fabsf(x-SP)<=16){ changeSize(1); return; }
    for(int i=0;i<3;i++) if(x>=LX-16+i*LP&&x<LX+16+i*LP){ h_->housing()=i; saveCase(i); char b[32]; snprintf(b,32,"LOOK %d: %s",i+1,kLooks[i]); msg_=b; msgT_=2; touched_=-1; return; } }
  if(x>=824&&x<936&&fabsf(y-FY)<=24){ toggleDrawer(); return; } Layer& m=layers[LS]; if(h_->modOpen()&&x>=m.x&&x<m.x+m.w&&y>=m.y&&y<m.y+m.h){ modDown(x,y); ly_=y; if(cell_&&clicks==2){ h_->set(drag_,.5f); acc_=.5f; moved_=true; } return; } } int k=0,id=hit(x,y,&k); if(id<0) return; drag_=id; kind_=k; ly_=y; lx_=x; moved_=false; if(k==0||k==5) want_=id;
  if(k==0){ beg(id); if(clicks==2) h_->set(id,h_->synth()?kParams[id].defSynth:kParams[id].defFx); acc_=h_->get(id); touch(id); }
  else if(k==1){ beg(id); h_->set(id,h_->get(id)>=.5f?0.f:1.f); fin(id); if(id==pSource) touch(id); }
  else if(k==5){ beg(id); if(y-MRY*(id-pRange)>RSY+7) h_->set(id,(stepOf(id,h_->get(id))+1)%4/3.f); else slide(id,y); touch(id); }   // on the value: next one
  else if(k==2){ beg(id); h_->set(id,1); }
  else if(k==4){ glow2_[id-1001]=1; if(id==1001) diceMods(); else clearMods(); }
  else { rndGlow_=1; randomize(); } }
static float snapTune(int id,float v,bool fine){ return id==pTune&&!fine? roundf(v*72)/72.f : v; }
void Editor::slide(int id,float y){ const int n=min(3,max(0,(int)lroundf((RSY+MRY*(id-pRange)-y)/RSP))); if(n!=stepOf(id,h_->get(id))) h_->set(id,n/3.f); touch(id); }
void Editor::mouseDrag(float x,float y,bool fine){ if(drag_>=kHoodSwitch){ boardDrag(x,y,fine); return; } if(drag_>=pRange&&kind_==5){ if(fabsf(y-ly_)>3||moved_){ moved_=true; slide(drag_,y); } return; } if(drag_<0||kind_!=0) return; float d=(ly_-y)/(fine?1200.f:220.f); ly_=y; acc_=min(1.f,max(0.f,acc_+d)); int s=kParams[drag_].steps; float v=s?roundf(acc_*s)/s:snapTune(drag_,acc_,fine); if(drag_>=pMod&&modWhat(drag_)==mDepth&&!fine) v=roundf(v*200)/200; if(v!=h_->get(drag_)){ if(drag_==pMode) h_->engine().audition=true; h_->set(drag_,v); moved_=true; } touch(drag_); }
void Editor::mouseUp(){ if(cell_&&drag_>=0&&!moved_&&fabsf(h_->get(drag_)-.5f)<.002f) h_->set(drag_,.7f); cell_=false; /* a plain click adds the target */ if(drag_>=0){ if(kind_==0||kind_==5) fin(drag_); if(kind_==2){ h_->set(drag_,0); fin(drag_);} } drag_=-1; }
void Editor::wheel(float x,float y,float d,bool fine){ hideHint(); hintOff_=true; if(onBadge(x,y)){ if(!layers[LB].hidden&&(x-layers[LB].x)*457/layers[LB].w>344) setNoise(h_->hood.noise+d*(fine?.0005f:.003f)); return; } if(map_>=0&&x<W) return; releaseKey(); int k=0,id=hit(x,y,&k); if(id<0||k!=0||drag_>=0||d==0) return; int s=kParams[id].steps; float v=h_->get(id); 
  if(s||(id==pTune&&!fine)){ static float a=0; a+=d; if(fabsf(a)<4&&fabsf(d)<1) return; v+= (a>0?1.f:-1.f)/(s?s:72); a=0; } else v+=d*(fine?.0005f:.003f);
  v=min(1.f,max(0.f,v)); if(id==pMode&&v!=h_->get(id)) h_->engine().audition=true; beg(id); h_->set(id,v); fin(id); touch(id); }
void Editor::randomize(){ auto r=[&]{ seed_=seed_*1664525u+1013904223u; return (seed_>>8)/16777216.f; }; auto put=[&](int id,float v){ beg(id); h_->set(id,v); fin(id); };
  put(pMode,(int)(r()*5.999f)/5.f); put(pStructure,r()); put(pBright,.2f+.65f*r()); put(pDamping,.25f+.65f*r()); put(pPosition,r()); put(pPoly,(int)(r()*3.999f)/3.f); put(pDrunk,r()<.5f?0.f:r()*r()); put(pStoned,r()<.75f?0.f:r()); put(pSpaced,r()<.7f?0.f:.2f+.6f*r());
  snprintf(h_->presetName(),32,"%s %s",A[(int)(r()*15.99f)],B[(int)(r()*15.99f)]); h_->trim=0; snap(); touched_=-1; msg_.clear(); if(page_==Save&&ui) ui->closeText(); page_=Main; }

#include "board.h"
#include "hints.h"
