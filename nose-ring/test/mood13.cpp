// STONED and SPACED OUT: levels, pitch over time, echoes, safety, and what one second costs
#include "../src/engine.h"
#include "../src/presets.h"
#include <cstdio>
#include <vector>
#include <chrono>
using namespace std;
static float freq(const vector<float>& x,int a,float lo,float hi){ const int n=9600; double best=-1,bf=0; for(double f=lo;f<hi;f*=1.0015){ double r=0,i=0; for(int k=0;k<n;k++){ double w=.5-.5*cos(6.2831853*k/n); r+=x[a+k]*w*cos(6.2831853*f*k/48000); i+=x[a+k]*w*sin(6.2831853*f*k/48000);} double m=r*r+i*i; if(m>best){best=m;bf=f;} } return bf; }
int main(){ static Engine e; float p[kNumParams]; auto run=[&](float st,float sp,int mode,bool syn,double sr,int sec,bool one,float au){ e.prepare(sr,syn); for(int i=0;i<kNumParams;i++) p[i]=syn?kParams[i].defSynth:kParams[i].defFx; p[pMode]=mode/5.f; p[pStoned]=st; p[pSpaced]=sp; p[pMix]=1; p[pAgc]=0; p[pSource]=1; p[pDamping]=.8f; p[pAuto]=au; Transport t; t.playing=true; vector<float> o; static float l[480],r[480],z[480]={0}; for(int b=0;b<sec*sr/480;b++){ t.ppq=b*480/sr*2; if(b==10&&one) e.pluck(); e.process(z,z,l,r,480,p,t); for(int i=0;i<480;i++) o.push_back(l[i]); for(int i=0;i<480;i++) o.push_back(r[i]); } vector<float> L; for(size_t b=0;b<o.size();b+=960) L.insert(L.end(),&o[b],&o[b]+480); return L; };
 for(float s:{0.f,.5f,1.f}){ auto x=run(s,0,2,true,48000,8,true,0); printf("STONED %.0f%% Hz:",s*100); for(float t:{.15f,.6f,1.2f,2.f,3.5f,6.f}) printf(" %.1f",freq(x,(int)((t+.1f)*48000),110,140)); puts(""); }
 for(float s:{0.f,.5f,1.f}){ auto x=run(0,s,2,true,48000,8,true,0); printf("SPACED %.0f%% dB je 0.375 s:",s*100); for(int k=0;k<18;k++){ double q=0; for(int i=0;i<18000;i++){ float y=x[4800+k*18000+i]; q+=y*y; } printf(" %.0f",10*log10(q/18000+1e-12)); } puts(""); }
 double worst=0; int nan=0; for(int syn=0;syn<2;syn++) for(int m=0;m<6;m++) for(double sr:{44100.,48000.,96000.}) for(int k=0;k<3;k++){ auto x=run(k!=1,k!=0,m,syn,sr,12,true,.75f); double pk=0; for(float y:x){ if(!isfinite(y)) nan++; pk=max(pk,(double)fabsf(y)); } worst=max(worst,pk); } printf("lauteste Spitze %.2f, NaN %d\n",worst,nan);
 for(float s:{0.f,1.f}){ auto a=chrono::steady_clock::now(); run(s,s,0,true,48000,20,true,.5f); printf("Rechenzeit %.2f %%\n",chrono::duration<double>(chrono::steady_clock::now()-a).count()/20*100); }
 // loud presets with everything up
 double w2=0; for(auto& f:factoryPresets()){ memcpy(p,f.v,sizeof p); p[pStoned]=p[pSpaced]=1; p[pMix]=1; e.prepare(48000,true); Transport t; t.playing=true; float l[480],r[480]; for(int b=0;b<400;b++){ t.ppq=b*.02; if(b%50==0) e.noteOn(48,.9f); e.process(0,0,l,r,480,p,t); for(int i=0;i<480;i++) w2=max(w2,(double)max(fabsf(l[i]),fabsf(r[i]))); } } printf("alle Presets, beides 100%%: Spitze %.2f\n",w2); }
