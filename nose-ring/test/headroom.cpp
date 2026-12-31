// How loud is the synth with a chord? Every factory preset, LEVEL at 0 dB, peak at the very end of the chain (output gain and the preset's own trim included).
// ./headroom        only the summary and what is above -3 dB      ./headroom all   one line per preset: peak of the engine alone, trim, peak at the output
// ./headroom write  measure again and write src/trim.inc, needed after new presets or changes to the sound
#include "../src/engine.h"
#include "../src/presets.h"
#include <cstdio>
#include <algorithm>
using namespace std;
static Engine e;
// Four notes at once with full force, struck again every second, transport running
static float peakDb(const Preset& p,int root,int notes,float vel,double sr,int secs){ static const int iv[4]={0,4,7,12}; float v[kNumParams]; memcpy(v,p.v,sizeof v); v[pMix]=1; v[pLevel]=24.f/36; v[pAgc]=0; v[pBypass]=0; v[pPluck]=0; v[pBend]=.5f; e.prepare(sr,true);
  Transport t; t.playing=true; float L[64],R[64],pk=0; const int n=(int)(sr*secs/64), every=(int)(sr/64); for(int b=0;b<n;b++){ if(b%every==0) for(int i=0;i<notes;i++) e.noteOn(root+iv[i],vel); t.ppq=b*64/sr*2; e.process(nullptr,nullptr,L,R,64,v,t); for(int i=0;i<64;i++) pk=max(pk,max(fabsf(L[i]),fabsf(R[i]))); } return 20*log10f(pk+1e-9f); }
int main(int c,char** a){ const bool all=c>1&&!strcmp(a[1],"all"), write=c>1&&!strcmp(a[1],"write"); const float out=20*log10f(kSynthOut); int n=0,over0=0,before=0,above=0; float top=-99; FILE* f=write?fopen("src/trim.inc","w"):nullptr;
  for(auto& p:factoryPresets()){ float d=-99; for(int notes:{3,4}) for(int root:{36,48,60}) for(float vel:{.8f,1.f}) d=max(d,peakDb(p,root,notes,vel,48000,8)); n++; before+=d>0; const float raw=d+out, need=raw>-3.05f?-ceilf((raw+3.05f)*2)/2:0;      // steps of half a dB
    if(f){ if(need<0) fprintf(f,"  {\"%s\",%.1ff},\n",p.name.c_str(),need); continue; }
    const float o=raw+p.trim; over0+=o>0; if(o>-3){ above++; printf("zu laut: %s %.1f dB\n",p.name.c_str(),o); } top=max(top,o); if(all) printf("%-24s %6.1f %5.1f %6.1f\n",p.name.c_str(),d,p.trim,o); }
  if(f){ fclose(f); puts("src/trim.inc geschrieben"); return 0; }
  printf("%d Presets, Akkord: vorher %d ueber 0 dB, jetzt %d ueber 0 dB und %d ueber -3 dB, lautestes %.1f dB\n",n,before,over0,above,top); return above>0; }
