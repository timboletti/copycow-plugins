// loudness of the effect against the dry input (bypass = 0 dB): presets, and random knob settings, with four kinds of input
#include "../src/engine.h"
#include "../src/presets.h"
#include "stmlib/utils/random.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>
static float AG=1; static int SK=0; static Engine e; const int N=48000*6,B=240; static std::vector<float> in[4];
// K-weighting (BS.1770, 48 kHz), loudest second counts
struct Bq{ double b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0; double p(double x){ double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2; x2=x1;x1=x;y2=y1;y1=y; return y; } };
struct R{ double lu,pk; };
static R meas(const std::vector<float>& l,const std::vector<float>& r){ double pk=0; std::vector<double> s(N,0); for(auto* c:{&l,&r}){ Bq a{1.53512485958697,-2.69169618940638,1.19839281085285,-1.69065929318241,.73248077421585},h{1,-2,1,-1.99004745483398,.99007225036621}; for(int i=0;i<N;i++){ pk=std::max(pk,(double)fabsf((*c)[i])); double y=h.p(a.p((*c)[i])); s[i]+=y*y; } } double m=0; for(int o=SK;o+48000<=N;o+=12000){ double q=0; for(int i=0;i<48000;i++) q+=s[o+i]; m=std::max(m,q/48000); } return {10*log10(m+1e-12),20*log10(pk+1e-9)}; }
static R run(const float* p,int k,double* dry=nullptr){ stmlib::Random::Seed(33); e.prepare(48000,false); Transport t; t.playing=true; t.bpm=120; std::vector<float> a(N),b(N); for(int i=0;i<N;i+=B){ t.ppq=i/24000.; e.process(&in[k][i],&in[k][i],&a[i],&b[i],B,p,t); } return meas(a,b); }
int main(int ac,char** av){ if(ac>1) AG=atof(av[1]); if(ac>2) SK=48000*atoi(av[2]); unsigned q=7; auto rn=[&]{ q=q*1664525u+1013904223u; return (q>>8)/8388608.f-1; }; for(auto& v:in) v.resize(N);
  for(int i=0;i<N;i++){ const float t=i/48000.f; { int b=i%24000,s=i%12000,bt=(i/24000)%4; float u=b/48000.f,x=0; if(bt%2==0) x+=.7f*sinf(2*M_PI*(50*u+3*(1-expf(-u*30))))*expf(-u*9); else x+=(.35f*rn()+.3f*sinf(2*M_PI*190*u))*expf(-u*18); x+=.12f*rn()*expf(-s/48000.f*70); in[0][i]=x*.8f; }
    float c=0; for(float f:{130.81f,155.56f,196.f,261.63f}) for(int h=1;h<9;h++) c+=sinf(2*M_PI*f*h*t+h)/h; in[1][i]=c*.1f; { int st=i/24000; static const float bn[4]={65.41f,65.41f,77.78f,98.f}; float x=0; for(int h=1;h<12;h++) x+=sinf(2*M_PI*bn[st%4]*h*t)/h; in[2][i]=x*.3f; } in[3][i]=0; }
  for(int i=0;i<N;i++) in[3][i]=.35f*(in[0][i]+in[1][i]+in[2][i])*1.3f;
  const char* nm[4]={"Drums","Akkord","Bass","Mix"}; R d[4]; for(int k=0;k<4;k++){ d[k]=meas(in[k],in[k]); printf("%-7s trocken %.1f LUFS, Spitze %.1f dB\n",nm[k],d[k].lu,d[k].pk); }
  float p[kNumParams]; auto& F=factoryPresets(); std::vector<double> all; std::vector<std::pair<double,std::string>> top; int over=0,n=0; double mx=-99;
  for(auto& pr:F){ double w=-99; for(int k=0;k<4;k++){ for(int i=0;i<kNumParams;i++) p[i]=inPreset(i)?pr.v[i]:kParams[i].defFx; p[pAgc]=AG; R r=run(p,k); double x=r.lu-d[k].lu; all.push_back(x); w=std::max(w,x); over+=r.pk>0; mx=std::max(mx,r.pk); n++; } top.push_back({w,pr.name}); }
  std::sort(all.begin(),all.end()); auto pc=[&](double x){ return all[(size_t)(x*(all.size()-1))]; }; printf("Presets gegen trocken: leisestes %.1f, 10%% %.1f, Mitte %.1f, 90%% %.1f, lautestes %.1f LU. Ueber 0 dB: %d von %d, hoechste Spitze %.1f dB\n",pc(0),pc(.1),pc(.5),pc(.9),pc(1),over,n,mx); std::sort(top.rbegin(),top.rend()); for(int i=0;i<10;i++) printf("  %+.1f %s\n",top[i].first,top[i].second.c_str());
  for(int fall=0;fall<2;fall++){ all.clear(); over=n=0; mx=-99; double worst=-99; float wp[16]={0}; int wk=0; for(int j=0;j<400;j++){ for(int i=0;i<kNumParams;i++) p[i]=kParams[i].defFx; p[pAgc]=AG; for(int i=0;i<16;i++) if(i!=pBypass&&i!=pBend&&i!=pLevel) p[i]=(rn()+1)/2; p[pMix]=fall?1:.5f; int k=j%4; R r=run(p,k); double x=r.lu-d[k].lu; all.push_back(x); over+=r.pk>0; mx=std::max(mx,r.pk); n++; if(x>worst){ worst=x; std::copy(p,p+16,wp); wk=k; } } std::sort(all.begin(),all.end()); printf("Regler zufaellig, MIX %d%%: leisestes %.1f, 10%% %.1f, Mitte %.1f, 90%% %.1f, lautestes %.1f LU. Ueber 0 dB: %d von %d, Spitze %.1f dB\n  lautester Fall %s:",fall?100:50,pc(0),pc(.1),pc(.5),pc(.9),pc(1),over,n,mx,nm[wk]); for(int i=0;i<16;i++) printf(" %s=%.2f",kParams[i].name,wp[i]); puts(""); }
  for(int m=0;m<6;m++){ printf("%-12s DAMPING 0..1 (MIX 50):",kModes[m]); for(float dm:{0.f,.25f,.5f,.75f,1.f}){ double s=-99; for(int k=0;k<4;k++){ for(int i=0;i<kNumParams;i++) p[i]=kParams[i].defFx; p[pAgc]=AG; p[pMode]=m/5.f; p[pDamping]=dm; s=std::max(s,run(p,k).lu-d[k].lu); } printf(" %+.1f",s); } puts(""); }
  printf("DRIVE 0..1:"); for(float dr:{0.f,.25f,.5f,.75f,1.f}){ double s=-99; for(int k=0;k<4;k++){ for(int i=0;i<kNumParams;i++) p[i]=kParams[i].defFx; p[pAgc]=AG; p[pDrive]=dr; s=std::max(s,run(p,k).lu-d[k].lu); } printf(" %+.1f",s); } puts(""); }
