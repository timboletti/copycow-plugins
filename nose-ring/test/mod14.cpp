// 1.14: every new target does something, every modulator reaches RATE and DEPTH of every other one, nothing depends on the buffer size, what it costs
#include "../src/engine.h"
#include "../src/presets.h"
#include <cstdio>
#include <vector>
#include <chrono>
#include <memory>
using namespace std; static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAIL %d %s\n",__LINE__,#x); bad++; } }while(0)
int main(){ float p[kNumParams]; auto def=[&]{ for(int i=0;i<kNumParams;i++) p[i]=kParams[i].defFx; p[pAgc]=0; p[pMix]=1; p[pAuto]=.5f; };
 auto run=[&](int blk,float* rm=nullptr,float* dm=nullptr,float* secs=nullptr){ static char mem[sizeof(Engine)+64]; memset(mem,0,sizeof mem); Engine& e=*new((void*)(((size_t)mem+63)&~63ul)) Engine; e.prepare(48000,false); Transport t; t.playing=true; vector<float> o; vector<float> l(blk),r(blk),z(blk); auto c0=chrono::steady_clock::now(); const int N=48000*4; for(int n=0;n<N;n+=blk){ t.ppq=n/24000.; const int c=min(blk,N-n); e.process(&z[0],&z[0],&l[0],&r[0],c,p,t); o.insert(o.end(),l.begin(),l.begin()+c); for(int i=0;i<kMods&&rm;i++){ rm[i]=max(rm[i],fabsf(e.rateMod[i])); dm[i]=max(dm[i],fabsf(e.depthMod[i])); } } if(secs) *secs=chrono::duration<float>(chrono::steady_clock::now()-c0).count()/4; for(float x:o) CK(isfinite(x)&&fabsf(x)<8); return o; };
 def(); auto base=run(512); float cost; run(512,nullptr,nullptr,&cost); printf("Rechenzeit ohne Modulation %.2f %%\n",cost*100);
 for(int t=0;t<kOwn;t++) for(int ex=0;ex<2;ex++){ def(); if(t==tStructure||t==tMix) p[pMix]=.6f; auto b0=run(512); if(ex) p[cellId(0,t)]=.8f; else { p[modId(0,mTarget)]=t/27.f; p[modId(0,mDepth)]=.8f; } p[modId(0,mRate)]=rateForBeats(1.5); auto a=run(512); bool same=a==b0; CK(!same); vector<float> b=run(64), c=run(1000); double d=0,q=0; for(size_t i=0;i<a.size();i++){ d=max(d,(double)max(fabsf(a[i]-b[i]),fabsf(a[i]-c[i]))); q=max(q,(double)fabsf(a[i])); } if(d>1e-3*q) printf("%s: Puffergroesse macht %.4f von %.2f aus\n",kTargets[t],d,q); }
 for(int i=0;i<kMods;i++) for(int j=0;j<kMods;j++) for(int d=0;d<2;d++){ def(); const int t=(d?tDepth:tRate)+j; for(int ex=0;ex<2;ex++){ def(); p[modId(i,mShape)]=0; if(ex) p[cellId(i,t)]=.9f; else { p[modId(i,mTarget)]=t/27.f; p[modId(i,mDepth)]=.9f; } float rm[8]={0},dm[8]={0}; run(480,rm,dm); for(int k=0;k<8;k++){ const bool r=k==j&&!d, e=k==j&&d; if((rm[k]>.02f)!=r||(dm[k]>.1f)!=e){ printf("%d -> %d %s: rate %.3f depth %.3f bei %d\n",i+1,j+1,d?"DEPTH":"RATE",rm[k],dm[k],k+1); bad++; } } } }
 // ids are unique and names fit
 vector<int> seen(kNumParams); for(int s=0;s<kMods;s++) for(int t=0;t<kNumTargets;t++) seen[cellId(s,t)]++; for(int i=0;i<kNumParams;i++) CK(seen[i]==((i>=pCell&&i<pOn)||i>=pCell2?1:0)); for(int s:{0,3,7}) printf("%s | %s | %s | %s\n",kParams[cellId(s,tRate+(s+1)%8)].name,kParams[cellId(s,tDepth+s)].name,kParams[cellId(s,tSpaced)].name,kParams[cellId(s,tRate+(s+5)%8)].name); for(int s=0;s<8;s++) for(int j=0;j<8;j++) for(int d=0;d<2;d++){ char w[40]; snprintf(w,40,"Mod %d > Mod %d %s",s+1,j+1,d?"Depth":"Rate"); CK(!strcmp(w,kParams[cellId(s,(d?tDepth:tRate)+j)].name)); }
 for(int i=0;i<kMods;i++) for(int t=0;t<kNumTargets;t++) p[cellId(i,t)]=.55f; for(int i=0;i<8;i++) p[rangeId(i)]=1; run(512,nullptr,nullptr,&cost); printf("alles belegt, 400 %%: %.2f %%\n",cost*100); puts(bad?"mod14 FAILED":"mod14 ok"); return bad; }
