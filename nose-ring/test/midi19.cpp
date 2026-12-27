// MIDI into the effect: HIT strikes and tunes as before, TUNE only tunes. The played note shows, the display switch works, presets leave it alone
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[32]={0}; bool o=false,sy=false; float sc=1; int cs=0; int last=-1;
  float get(int i) override { return v[i]; } void begin(int) override {} void end(int) override {} void set(int i,float x) override { v[i]=x; last=i; } Engine& engine() override { return *e; } bool synth() override { return sy; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } };
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAILED line %d: %s\n",__LINE__,#x); bad++; } }while(0)
static void dump(Editor& ed,const char* f){ static uint32_t o[1920*2400]; memset(o,0,sizeof o); for(auto& x:ed.layers) if(!x.hidden) for(int y=0;y<x.h*2;y++) memcpy(&o[(y+x.y*2)*1920+x.x*2],&x.px[y*x.w*2],x.w*8); FILE* q=fopen(f,"wb"); fwrite(o,4,1920*Editor::H*2,q); fclose(q); }
// strength of a tone in the last half second
static double tone(const std::vector<float>& a,double hz){ double s=0,c=0; for(size_t i=a.size()-24000;i<a.size();i++){ s+=a[i]*sin(2*M_PI*hz*i/48000); c+=a[i]*cos(2*M_PI*hz*i/48000); } return hypot(s,c)/12000; }
int main(){ setenv("HOME","/tmp/xhome19",1); static Engine e; Transport t; H h; h.e=&e; auto def=[&]{ for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defFx; }; def(); static float in[1600],a[1600],b[1600];
  CK(h.v[pMidi]==1&&!inPreset(pMidi));
  for(int hit=0;hit<2;hit++){ def(); h.v[pMidi]=hit; e.prepare(48000,false); Editor ed(&h); unsigned s0=0;   // silent input
    for(int i=0;i<3;i++){ e.process(in,in,a,b,1600,h.v,t); ed.tick(1/30.f); } CK(ed.layers[7].hidden); s0=e.strums; double pk=0; e.noteOn(67,.8f); for(int i=0;i<30;i++){ e.process(in,in,a,b,1600,h.v,t); ed.tick(1/30.f); for(float x:a) pk=fmax(pk,fabs(x)); }
    printf("Stille am Eingang, %s: Spitze %.4f, Anschlaege %u, Ton %.0f, Bogen %s\n",hit?"HIT ":"TUNE",pk,(unsigned)e.strums-s0,e.shownNote.load(),ed.layers[7].hidden?"nein":"ja"); CK(hit?pk>.02&&e.strums-s0==1:pk<1e-4&&e.strums==s0); CK(e.shownNote==67&&!ed.layers[7].hidden); if(!hit) dump(ed,"t19.raw"); else dump(ed,"h19.raw"); e.reset(); CK(!e.keyed); }
  // noise as input: the resonance follows the notes without a strike, in every mode with a pitched resonator
  for(int m:{0,1,2,4,5}) for(int no:{55,60}){ def(); h.v[pMode]=m/5.f; h.v[pMidi]=0; h.v[pMix]=1; h.v[pDamping]=.8f; h.v[pStructure]=m==0?.25f:m==2?.5f:m==5?.5f:0; e.prepare(48000,false); std::vector<float> w; unsigned q=1; e.noteOn(48,.8f); for(int i=0;i<90;i++){ if(i==30) e.noteOn(no,.8f); for(float& x:in){ q=q*1664525u+1013904223u; x=((q>>8)/8388608.f-1)*.1f; } e.process(in,in,a,b,1600,h.v,t); w.insert(w.end(),a,a+1600); }
    double best=0; int at=0; for(int k=40;k<=72;k++){ double x=0; for(int c=-4;c<=4;c++) x=fmax(x,tone(w,440*pow(2,(k+c*.1-69)/12))); if(x>best){ best=x; at=k; } } bool ok=(at-no)%12==0||(at-no+60)%12==7||(at-no+60)%12==5; printf("Rauschen, %-12s Note %d: staerkster Ton %d %s\n",kModes[m],no,at,ok?"":"<-"); }
  // the switch in the display
  { def(); memset(in,0,sizeof in); e.prepare(48000,false); Editor ed(&h); ed.tick(.03f); auto& d=ed.layers[1]; float x=d.x+550,y=d.y+d.h-12; ed.mouseDown(x,y,1,false); ed.mouseUp(); CK(h.v[pMidi]==0&&h.last==pMidi); ed.tick(.03f); ed.mouseDown(x,y,1,false); ed.mouseUp(); CK(h.v[pMidi]==1); ed.mouseDown(x,y,1,false); ed.mouseUp(); h.last=-1; ed.mouseDown(d.x+450,y,1,false); ed.mouseUp(); CK(h.last==-1);
    ed.mouseDown(d.x+310,d.y+16,1,false); ed.mouseUp(); CK(h.n[0]&&h.v[pMidi]==0); h.v[pBypass]=1; e.noteOn(80,1); e.process(in,in,a,b,1600,h.v,t); ed.tick(.03f); CK(ed.layers[7].hidden); }
  { H s; s.e=&e; s.sy=true; for(int i=0;i<kNumParams;i++) s.v[i]=kParams[i].defSynth; e.prepare(48000,true); Editor ed(&s); auto& d=ed.layers[1]; ed.mouseDown(d.x+550,d.y+d.h-12,1,false); ed.mouseUp(); CK(s.last==-1); s.v[pMidi]=0; unsigned q=e.strums; e.noteOn(60,.8f); e.process(0,0,a,b,1600,s.v,t); CK(e.strums==q+1); }   // the instrument always strikes
  { H s; s.e=&e; for(int i=0;i<kNumParams;i++) s.v[i]=kParams[i].defFx; s.v[pMode]=1; s.v[pAuto]=7/8.f; s.v[pPoly]=1; s.v[pTune]=.5f+1.45f/72; e.prepare(48000,false); Editor ed(&s); e.process(in,in,a,b,1600,s.v,t); ed.mouseDown(ed.layers[1].x+550,ed.layers[1].y+ed.layers[1].h-12,1,false); ed.mouseUp(); ed.tick(.03f); dump(ed,"t19.raw"); }   // longest texts
  puts(bad?"PROBLEM":"midi 1.9 ok"); return bad; }
