// the AUTO GAIN switch in the display: only in the effect, toggles, does not sit on SAVE, survives presets and RANDOM
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[32]={0}; bool o=false,sy=false; float sc=1; int cs=0,last=-1; float get(int i) override { return v[i]; } void begin(int) override {} void end(int) override {} void set(int i,float x) override { v[i]=x; last=i; } Engine& engine() override { return *e; } bool synth() override { return sy; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } };
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAILED line %d: %s\n",__LINE__,#x); bad++; } }while(0)
static uint32_t O[1920*1632]; static void dump(Editor& ed,const char* f){ memset(O,0,sizeof O); for(auto& x:ed.layers) if(!x.hidden) for(int y=0;y<x.h*2;y++) if((y+x.y*2)<1632) memcpy(&O[(y+x.y*2)*1920+x.x*2],&x.px[y*x.w*2],x.w*8); FILE* q=fopen(f,"wb"); fwrite(O,4,1920*1632,q); fclose(q); }
int main(){ setenv("HOME","/tmp/xhomea",1); static Engine e; Transport t; for(int sy=0;sy<2;sy++){ H h; h.e=&e; h.sy=sy; for(int i=0;i<kNumParams;i++) h.v[i]=sy?kParams[i].defSynth:kParams[i].defFx; e.prepare(48000,sy); Editor ed(&h); auto& d=ed.layers[1]; auto cl=[&](float x,float y){ ed.mouseDown(d.x+x,d.y+y,1,false); ed.mouseUp(); }; float in[1600],a[1600],b[1600]; long n=0;
    auto run=[&](int k){ for(int j=0;j<k;j++){ for(float& x:in){ x=.3f*sinf(n*.017f)*(n%24000<9000); n++; } e.process(in,in,a,b,1600,h.v,t); ed.tick(1/30.f); } }; if(sy) e.noteOn(48,.8f); run(120); dump(ed,sy?"ags.raw":"ag1.raw");
    if(sy){ h.last=-1; cl(390,15); CK(h.last!=pAgc); break; } CK(h.v[pAgc]==1&&fabsf(e.autoDb)>.5f); cl(390,15); CK(h.v[pAgc]==0); run(5); dump(ed,"ag2.raw"); run(60); CK(e.autoDb==0); dump(ed,"ag3.raw"); cl(234,15); CK(h.v[pAgc]==0&&h.n[0]); cl(390,15); CK(h.v[pAgc]==1); run(90); h.last=-1; cl(278,15); CK(h.last==-1); }
  puts(bad?"PROBLEM":"agc ui ok"); return bad; }
