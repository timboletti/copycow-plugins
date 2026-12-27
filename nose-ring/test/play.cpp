// the played note shows on the TUNE knob and on the ring, the TUNE parameter itself stays untouched
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[32]={0}; bool o=false,sy=true; float sc=1; int cs=0; int sets=0;
  float get(int i) override { return v[i]; } void begin(int) override { sets++; } void end(int) override {} void set(int i,float x) override { v[i]=x; sets++; } Engine& engine() override { return *e; } bool synth() override { return sy; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } };
int main(){ setenv("HOME","/tmp",1); static Engine e; int bad=0; for(int sy=1;sy>=0;sy--){ H h; h.e=&e; h.sy=sy; for(int i=0;i<kNumParams;i++) h.v[i]=sy?kParams[i].defSynth:kParams[i].defFx; float tune=h.v[pTune]; e.prepare(48000,sy); Editor ed(&h); Transport t; float a[1600],b[1600];
   auto run=[&](int k){ for(int i=0;i<k;i++){ e.process(0,0,a,b,1600,h.v,t); ed.tick(1/30.f); } }; run(3); bool arcs[3]; int w[3]; int nt[3]={24,48,84}; for(int k=0;k<3;k++){ if(sy) e.noteOn(nt[k],.8f); else e.pluck(); run(12); arcs[k]=!ed.layers[7].hidden; const auto& l=ed.layers[1]; w[k]=0; for(int y=280;y<l.h*2;y++) for(int x=1400;x<1560;x++){ uint32_t p=l.px[(size_t)y*l.w*2+x]; int r=p&255,g=p>>8&255,bl=p>>16&255; if(r>190&&g>130&&bl<210) w[k]=y; }
     static uint32_t o[1920*2400]; memset(o,0,sizeof o); for(auto& x:ed.layers) if(!x.hidden) for(int y=0;y<x.h*2;y++) memcpy(&o[(y+x.y*2)*1920+x.x*2],&x.px[y*x.w*2],x.w*8); char f[32]; snprintf(f,32,"p%d%d.raw",sy,k); FILE* q=fopen(f,"wb"); fwrite(o,4,1920*Editor::H*2,q); fclose(q); }
   printf("%s: Bogen %d %d %d, unterer Rand des Rings bei %d %d %d px, TUNE veraendert: %s, Schreibzugriffe %d\n",sy?"Synth":"Effekt",arcs[0],arcs[1],arcs[2],w[0],w[1],w[2],h.v[pTune]==tune?"nein":"JA",h.sets);
   if(h.v[pTune]!=tune||h.sets) bad++; if(sy&&!(arcs[0]&&!arcs[1]&&arcs[2]&&w[0]>w[1]&&w[1]>w[2])) bad++; if(!sy&&(arcs[0]||arcs[2])) bad++; } puts(bad?"PROBLEM":"play ok"); return bad; }
