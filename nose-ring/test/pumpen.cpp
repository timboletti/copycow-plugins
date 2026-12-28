// how the auto gain moves: settled ripple in dB, time to get within 2 dB after a preset change, pause, bypass, off = untouched
#include "../src/engine.h"
#include "../src/presets.h"
#include "stmlib/utils/random.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
static Engine e;
int main(){ const int B=240,S=48000; std::vector<float> d(S*8),z(B,0.f); unsigned q=7; for(int i=0;i<S*8;i++){ q=q*1664525u+1013904223u; float rn=(q>>8)/8388608.f-1; int b=i%24000,s=i%12000,bt=(i/24000)%4; float u=b/48000.f,x=0; if(bt%2==0) x+=.7f*sinf(2*M_PI*(50*u+3*(1-expf(-u*30))))*expf(-u*9); else x+=(.35f*rn+.3f*sinf(2*M_PI*190*u))*expf(-u*18); x+=.12f*rn*expf(-s/48000.f*70); float c=0,t=i/48000.f; for(float f:{130.81f,155.56f,196.f}) for(int h=1;h<9;h++) c+=sinf(2*M_PI*f*h*t+h)/h; d[i]=.5f*x+.06f*c; }
  auto& F=factoryPresets(); float p[kNumParams],a[B],b[B]; std::vector<double> rip,tim; int bad=0; auto load=[&](const Preset& x){ for(int i=0;i<kNumParams;i++) p[i]=inPreset(i)?x.v[i]:kParams[i].defFx; p[pAgc]=1; };
  load(F[0]); e.prepare(48000,false); Transport t; t.playing=true; t.bpm=120; double ppq=0; auto blk=[&](const float* in){ t.ppq=ppq; e.process(in,in,a,b,B,p,t); ppq+=B/24000.; };
  for(size_t k=0;k<F.size();k++){ load(F[k]); std::vector<float> g; for(int i=0;i<S*8;i+=B){ blk(&d[i]); g.push_back(e.autoDb); } double lo=99,hi=-99; for(size_t i=g.size()*3/4;i<g.size();i++){ lo=std::min(lo,(double)g[i]); hi=std::max(hi,(double)g[i]); } rip.push_back(hi-lo); double end=0; for(size_t i=g.size()/2;i<g.size();i++) end+=g[i]/(g.size()-g.size()/2); size_t last=0; for(size_t i=0;i<g.size()/2;i++) if(fabs(g[i]-end)>2) last=i+1; tim.push_back(last*B/48000.); }
  auto pr=[](const char* n,std::vector<double> v){ std::sort(v.begin(),v.end()); printf("%s: Mitte %.2f, 90%% %.2f, hoechstens %.2f\n",n,v[v.size()/2],v[v.size()*9/10],v.back()); }; pr("Schwankung im Takt in dB (2 s)",rip); pr("Sekunden bis auf 2 dB genau nach Presetwechsel",tim);
  // pause: the correction stays where it is, the tail is not pulled up
  float g0=e.autoDb; for(int i=0;i<200;i++) blk(z.data()); float g1=e.autoDb; for(int i=0;i<1000;i++) blk(z.data()); float g2=e.autoDb; printf("Pause: %.2f, nach 1 s %.2f, nach 6 s %.2f dB\n",g0,g1,g2); if(fabs(g2-g1)>.1||fabs(g1-g0)>1) bad++;
  // off: exactly 1 again after a while; never on: autoDb stays 0
  p[pAgc]=0; for(int i=0;i<1600;i++) blk(&d[(i*B)%(S*8)]); if(e.autoDb!=0) bad++; e.prepare(48000,true); e.noteOn(48,1); p[pAgc]=1; for(int i=0;i<400;i++){ e.process(z.data(),z.data(),a,b,B,p,t); if(e.autoDb!=0) bad++; }
  puts(bad?"PROBLEM":"pumpen ok"); return bad; }
