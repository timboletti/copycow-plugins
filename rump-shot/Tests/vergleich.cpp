#include "Engine.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
using namespace rump;
// liest: hits=.. und Einstellungen als Zahlen, schreibt float LR
int main(int c,char**v){ FILE*f=fopen(v[1],"r"); FILE*o=fopen(v[2],"wb"); int hq=c>3?atoi(v[3]):0; double sr=c>4?atof(v[4]):48000; int cases; if(fscanf(f,"%d",&cases)!=1)return 1; double T=0;
 while(cases--){ Settings s; double q; auto rd=[&]{ if(fscanf(f,"%lf",&q)!=1)exit(2); return q;}; for(int h=0;h<3;h++){ s.type[h]=(int)rd(); s.tune[h]=rd(); s.decay[h]=rd(); s.body[h]=rd(); s.edge[h]=rd(); s.level[h]=rd(); s.late[h]=rd(); s.vary[h]=rd(); s.on[h]=rd()>0; } s.spread=rd(); s.hicut=rd(); s.snap=rd(); s.drive=rd(); s.comp=rd(); s.room=rd(); s.size=rd(); s.wide=rd(); s.trim=rd(); s.out=rd(); s.gate=rd()>0; s.hq=hq;
  static Engine e; e.set(s); e.prepare(sr); int n=(int)(sr*1.6); std::vector<float>L(n),R(n); auto t0=std::chrono::steady_clock::now(); int a=0; int H[4]={(int)(sr*.4),(int)(sr*.7),(int)(sr*.8),n}; double V[3]={1,.5,.8}; for(int i=0;i<4;i++){ e.run(&L[a],&R[a],H[i]-a); a=H[i]; if(i<3)e.trigger(V[i]); } T+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); fwrite(L.data(),4,n,o); fwrite(R.data(),4,n,o); T+=0; }
 fprintf(stderr,"zeit %.3f s\n",T); }
