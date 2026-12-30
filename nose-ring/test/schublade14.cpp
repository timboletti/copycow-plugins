// the drawer of 1.14: every field, MAP to every target, table, lists, slider, arcs, hints. Writes pictures.
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#x); bad++; } }while(0)
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[32]={0}; bool o=false,sy=false,b=true; float sc=.9f; int cs=0,last=-1,open=0; float get(int i) override { return v[i]; } void begin(int) override {open++;} void end(int) override {open--;} void set(int i,float x) override { v[i]=x; last=i; } Engine& engine() override { return *e; } bool synth() override { return sy; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } bool& bull() override { return b; } };
static uint32_t O[Editor::WO*2*Editor::H*2]; static void dump(Editor& ed,const char* f){ memset(O,0,sizeof O); const int W2=Editor::WO*2; for(auto& l:ed.layers) if(!l.hidden) for(int y=0;y<l.h*2;y++) memcpy(&O[(size_t)(y+l.y*2)*W2+l.x*2],&l.px[(size_t)y*l.w*2],l.w*8); FILE* q=fopen(f,"wb"); fwrite(O,4,sizeof O/4,q); fclose(q); }
int main(){ setenv("HOME","/tmp/nrh14",1); static Engine e; H h; h.e=&e; for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defFx; e.prepare(48000,false); Editor ed(&h); int asked=0; ed.resize=[&](bool){ asked++; return true; }; Transport t; t.playing=true; static float a[1600],b[1600],in[1600]; long n=0;
  auto run=[&](int f){ for(int i=0;i<f;i++){ for(auto& x:in){ x=.5f*expf(-(n%12000)/2500.f)*sinf(n*.02f); n++; } t.ppq+=1600/24000.; e.process(in,in,a,b,1600,h.v,t); ed.tick(1/30.f); } }; auto cl=[&](float x,float y,bool sh=false,int c=1){ ed.mouseDown(x,y,c,sh); ed.mouseUp(); };
  const float X=Editor::DX, SX=X+24, SY=74; auto row=[&](int s,float y){ return SY+28+79*s+y; };
  for(auto& p:factoryPresets()) if(p.name=="Milk Machine") for(int i=0;i<kNumParams;i++) if(inPreset(i)) h.v[i]=p.v[i];
  dump(ed,"zu.raw"); cl(900,787); CK(h.o&&asked==1); run(110); dump(ed,"a1.raw");
  // rows
  for(int s=0;s<kMods;s++){ float o=h.v[onId(s)]; bool act=fabsf(h.v[modId(s,mDepth)]-.5f)>.01f; cl(SX+15,row(s,66)); if(act){ CK(h.v[onId(s)]!=o); cl(SX+15,row(s,66)); CK(h.v[onId(s)]==o); } else CK(fabsf(h.v[modId(s,mDepth)]-.7f)<1e-6f);
    if(stepOf(modId(s,mShape),h.v[modId(s,mShape)])!=sDice){ float y=h.v[modId(s,mSync)]; cl(SX+200,row(s,28)); CK(h.v[modId(s,mSync)]!=y); cl(SX+200,row(s,48)); run(1); if(s==0) dump(ed,"zeit.raw"); cl(SX+20,SY+36+36*8+10); CK(modNote(h.v[modId(s,mRate)])==8&&h.v[modId(s,mSync)]==1); cl(SX+200,row(s,48)); cl(SX+150,SY+36+36*2+10); CK(modNote(h.v[modId(s,mRate)])==17); }
    cl(SX+90,row(s,30)); run(1); if(s==0) dump(ed,"form.raw"); cl(SX+150,SY+36+36*s%5+5); int sh=stepOf(modId(s,mShape),h.v[modId(s,mShape)]); CK(sh>=5&&sh<10); cl(SX+200,row(s,66)); cl(SX+20,SY+40); CK(stepOf(modId(s,mShape),h.v[modId(s,mShape)])==0);
    for(int k=0;k<kNumTargets;k++){ cl(SX+100,row(s,66)); if(s==0&&k==5){ run(1); dump(ed,"ziel.raw"); } cl(SX+(k>=14?150:20),SY+36+36*(k%14)+10); CK(stepOf(modId(s,mTarget),h.v[modId(s,mTarget)])==k); }
    for(int r=3;r>=0;r--){ cl(X+393,152+79*s-11*r); CK(stepOf(rangeId(s),h.v[rangeId(s)])==r); } cl(X+393,167+79*s); CK(stepOf(rangeId(s),h.v[rangeId(s)])==1); ed.mouseDown(X+393,152+79*s,1,false); ed.mouseDrag(X+393,119+79*s,false); ed.mouseUp(); CK(stepOf(rangeId(s),h.v[rangeId(s)])==3); h.v[rangeId(s)]=0;
    ed.mouseDown(X+295,145+79*s,1,false); ed.mouseDrag(X+295,120+79*s,false); ed.mouseUp(); CK(h.last==modId(s,mRate)); ed.mouseDown(X+349,137+79*s,1,false); ed.mouseDrag(X+349,120+79*s,false); ed.mouseUp(); CK(h.last==modId(s,mDepth)); }
  // MAP reaches every target on the device and in the drawer
  struct K{int t; float x,y;}; K ks[kNumTargets]={{tStructure,198,456},{tBright,328,456},{tDamping,458,456},{tPosition,588,456},{tTune,80,460},{tMix,614,660},{tDrive,528,660},{tDrunk,236,660},{tLevel,700,660},{tAuto,806,460},{tStoned,324,660},{tSpaced,418,660}}; for(int i=0;i<8;i++){ ks[12+i]={tRate+i,X+295,145.f+79*i}; ks[20+i]={tDepth+i,X+349,137.f+79*i}; }
  for(int s=0;s<kMods;s++) for(auto& k:ks){ cl(SX+55,row(s,66)); CK(ed.mapping()); if(s==2&&k.t==tRate+4){ ed.hover(k.x,k.y); run(3); dump(ed,"map.raw"); } cl(k.x,k.y); CK(!ed.mapping()&&stepOf(modId(s,mTarget),h.v[modId(s,mTarget)])==k.t&&fabsf(h.v[cellId(s,k.t)]-.5f)<1e-4f); }
  cl(SX+55,row(1,66)); cl(328,456,true); cl(806,460,true); cl(X+349,137+79*6,true); CK(ed.mapping()); ed.endMap(); CK(fabsf(h.v[cellId(1,tBright)]-.7f)<1e-5f&&fabsf(h.v[cellId(1,tAuto)]-.7f)<1e-5f&&fabsf(h.v[cellId(1,tDepth+6)]-.7f)<1e-5f);
  // buttons, then the table
  cl(X+356,779); for(int s=0;s<kMods;s++){ CK(h.v[modId(s,mDepth)]==.5f&&h.v[rangeId(s)]==0); for(int k=0;k<kNumTargets;k++) CK(h.v[cellId(s,k)]==.5f); }
  cl(SX+200,SY+10); for(int s=0;s<kMods;s++) for(int k=0;k<kNumTargets;k++){ float x=SX+76+19*s+9,y=SY+32+22*k+11; cl(x,y); int id=stepOf(modId(s,mTarget),h.v[modId(s,mTarget)])==k?modId(s,mDepth):cellId(s,k); if(k==0) CK(id==modId(s,mDepth)); CK(h.last==id&&fabsf(h.v[id]-.7f)<1e-5f); cl(x,y,false,2); CK(fabsf(h.v[id]-.5f)<1e-5f); }
  for(int i=0;i<40;i++){ int s=i*5%8,k=i*11%28; ed.mouseDown(SX+76+19*s+9,SY+32+22*k+11,1,false); ed.mouseDrag(SX,SY+32+22*k+11+(i%2?-60:50),false); ed.mouseUp(); } run(2); dump(ed,"tab.raw"); cl(SX+30,SY+10);
  for(int i=0;i<30;i++){ cl(X+158,779); int act=0; for(int s=0;s<kMods;s++) act+=fabsf(h.v[modId(s,mDepth)]-.5f)>.002f; CK(act>=2&&act<=5); }
  // two that push others
  cl(X+356,779); auto mk=[&](int s,int shape,int tg,float d,double beats){ h.v[modId(s,mShape)]=shape/9.f; h.v[modId(s,mTarget)]=tg/27.f; h.v[modId(s,mDepth)]=.5f+d/2; h.v[modId(s,mSync)]=1; h.v[modId(s,mRate)]=rateForBeats(beats); }; mk(0,sSine,tStructure,.6f,4); mk(1,sSine,tRate+0,.9f,8); mk(2,sTri,tDepth+0,-.7f,2); mk(3,sSquare,tSpaced,.5f,2); mk(4,sHit,tBright,.8f,.5); mk(5,sFollow,tStoned,-.6f,1); mk(6,sDice,tAuto,.4f,1); mk(7,sWander,tDamping,.35f,2.5); h.v[modId(5,mSync)]=0; h.v[onId(7)]=0; h.v[rangeId(0)]=1; h.v[pAuto]=.5f; run(110); dump(ed,"a2.raw");
  int arcs=0; for(int i=Editor::LR;i < Editor::LG;i++) arcs+=!ed.layers[i].hidden; CK(arcs==2);
  // hints: something for every field, inside the window
  Layer& q=ed.layers[Editor::LH]; auto hint=[&](float x,float y){ ed.point(x,y,true); run(25); if(q.hidden) printf("no hint %g %g\n",x,y); CK(!q.hidden&&q.x+q.w<=Editor::WO&&q.y+q.h<=Editor::H&&q.x>=0); }; run(80); for(int s=0;s<8;s+=7) for(auto p:{std::pair<float,float>{SX+15,row(s,66)},{SX+55,row(s,66)},{SX+100,row(s,66)},{SX+200,row(s,66)},{SX+90,row(s,30)},{SX+200,row(s,10)},{SX+200,row(s,28)},{SX+200,row(s,48)},{X+295,145+79*s},{X+349,137+79*s},{X+393,140+79*s}}) hint(p.first,p.second); hint(X+158,779); hint(X+356,779); hint(SX+200,SY+10); hint(900,787); ed.point(X+393,137,true); run(25); dump(ed,"hint.raw"); ed.point(0,0,false);
  cl(900,787); CK(!h.o); for(int i=Editor::LD;i < Editor::LG;i++) CK(ed.layers[i].hidden); run(2); for(int i=Editor::LD;i < Editor::LG;i++) CK(ed.layers[i].hidden); CK(h.open==0); puts(bad?"schublade FAILED":"schublade ok"); return bad; }
