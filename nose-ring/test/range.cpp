// the range switch: 100 to 400 % per modulator, in the sound, in the drawer, in presets
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[32]={0}; bool o=true,sy=false; float sc=1; int cs=0; int last=-1,open=0;
  float get(int i) override { return v[i]; } void begin(int) override { open++; } void end(int) override { open--; } void set(int i,float x) override { v[i]=x; last=i; } Engine& engine() override { return *e; } bool synth() override { return sy; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } };
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAILED line %d: %s\n",__LINE__,#x); bad++; } }while(0)
static uint32_t o_[2780*1640];
static void dump(Editor& ed,const char* f){ memset(o_,0,sizeof o_); for(auto& x:ed.layers) if(!x.hidden) for(int y=0;y<x.h*2;y++) memcpy(&o_[(y+x.y*2)*2780+x.x*2],&x.px[y*x.w*2],x.w*8); FILE* q=fopen(f,"wb"); fwrite(o_,4,2780*Editor::H*2,q); fclose(q); }
int main(){ setenv("HOME","/tmp/xhomer",1); static Engine e; Transport t; H h; h.e=&e; static float a[48],b[48],in[48];
  for(int sy=0;sy<2;sy++) for(int sh:{(int)sSine,(int)sRandom}) for(int r=0;r<4;r++){ for(int i=0;i<kNumParams;i++) h.v[i]=sy?kParams[i].defSynth:kParams[i].defFx; h.v[modId(0,mShape)]=sh/9.f; h.v[modId(0,mSync)]=0; h.v[modId(0,mRate)]=.6f; h.v[modId(0,mDepth)]=1; h.v[modId(0,mTarget)]=tTune/(kNumTargets-1.f); h.v[rangeId(0)]=r/3.f; e.prepare(48000,sy); if(sy) e.noteOn(48,.8f);
    float lo=999,hi=-999,step=0,old=48; bool fin=true; for(int i=0;i<48*1000*4/48;i++){ e.process(in,in,a,b,48,h.v,t); if(i<50) continue; float n=e.shownNote; lo=fmin(lo,n); hi=fmax(hi,n); if(sh==sSine&&i>50) step=fmax(step,fabsf(n-old)); old=n; for(float x:a) if(!std::isfinite(x)||fabsf(x)>4) fin=false; }
    printf("%s %-6s %d%%: %.1f bis %.1f Halbtoene um C2\n",sy?"Synth ":"Effekt",kShapes[sh],100*(r+1),lo-48,hi-48); CK(fin); if(sh==sSine){ CK(fabsf(hi-48-12*(r+1))<.3f&&fabsf(48-lo-12*(r+1))<.3f); CK(step<2.5f); } else CK(hi<=48+12*(r+1)&&lo>=48-12*(r+1)); }
  // high notes: the sweep stops at the end, no jump back by an octave
  { for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defSynth; h.v[modId(0,mSync)]=0; h.v[modId(0,mDepth)]=1; h.v[modId(0,mTarget)]=tTune/(kNumTargets-1.f); h.v[rangeId(0)]=1; e.prepare(48000,true); e.noteOn(90,.8f); float old=0,st=0; for(int i=0;i<8000;i++){ e.process(0,0,a,b,48,h.v,t); float n=e.shownNote; if(i>50) st=fmax(st,fabsf(n-old)); old=n; CK(n>=0&&n<=108.01f); } CK(st<2.5f); }
  // other targets stay inside the knob
  { for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defFx; h.v[modId(0,mDepth)]=1; h.v[rangeId(0)]=1; e.prepare(48000,false); float lo=9,hi=-9; for(int i=0;i<8000;i++){ e.process(in,in,a,b,48,h.v,t); lo=fmin(lo,e.modded[pStructure]); hi=fmax(hi,e.modded[pStructure]); } CK(lo==0&&hi==1); }
  // the drawer: click, drag, value, presets, CLEAR
  h.sy=false; for(int l=0;l<3;l++){ h.cs=l; for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defFx; Editor ed(&h); const float x=Editor::DX+393; auto Y=[&](int s,int p){ return 152+79*s-11.f*p; };
    for(int s=0;s<8;s++) for(int p=3;p>=0;p--){ ed.mouseDown(x,Y(s,p),1,false); ed.mouseUp(); CK(h.last==rangeId(s)&&stepOf(rangeId(s),h.v[rangeId(s)])==p&&h.open==0); }
    ed.mouseDown(x,Y(2,0),1,false); ed.mouseDrag(x,Y(2,2)-1,false); CK(stepOf(rangeId(2),h.v[rangeId(2)])==2); ed.mouseDrag(x,Y(2,2)-90,false); ed.mouseUp(); CK(h.v[rangeId(2)]==1&&h.open==0);
    for(int k=0;k<5;k++){ ed.mouseDown(x,167,1,false); ed.mouseUp(); CK(stepOf(rangeId(0),h.v[rangeId(0)])==(k+1)%4); }
    for(int s=0;s<8;s++) h.v[rangeId(s)]=(s%4)/3.f; h.v[modId(0,mDepth)]=.725f; h.v[modId(1,mDepth)]=.8f; h.v[modId(2,mDepth)]=.05f; h.v[modId(3,mDepth)]=1; ed.tick(.03f); for(int i=0;i<200;i++){ if(i%2==0) for(int q=0;q<33;q++) e.process(in,in,a,b,48,h.v,t); ed.tick(.03f); } char f[32]; snprintf(f,32,"rg%d.raw",l); dump(ed,f);
    CK(savePreset("Range",h.v)); bool ok=false; for(auto& p:userPresets()) if(p.name=="Range") ok=stepOf(rangeId(3),p.v[rangeId(3)])==3&&stepOf(rangeId(1),p.v[rangeId(1)])==1; CK(ok); deletePreset("Range"); for(auto& p:factoryPresets()) for(int s=0;s<8;s++) CK(p.v[rangeId(s)]==0);
    ed.mouseDown(Editor::DX+356,779,1,false); ed.mouseUp(); for(int s=0;s<8;s++) CK(h.v[rangeId(s)]==0); }
  puts(bad?"PROBLEM":"range ok"); return bad; }
