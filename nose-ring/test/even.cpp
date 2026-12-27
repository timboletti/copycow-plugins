// synth: how even are repeated notes? 24 strikes per note, loudness of the first 0.4 s
#include "../src/engine.h"
#include "../src/presets.h"
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstring>
using namespace std;
static Engine e;
int main(int c,char**){ int notes[]={28,36,43,48,55,60,67,72,79,84,91}; float p[kNumParams]; printf("Median / leisester von 24 Anschlaegen (dB)\n"); for(int src=1;src>=0;src--) for(int poly:{0,1,3}){ printf("SOURCE %s POLY %d\n%-12s",src?"PLUCK":"INPUT",poly+1,""); for(int n:notes) printf("%8d",n); puts(""); for(int m=0;m<6;m++){ for(int i=0;i<kNumParams;i++) p[i]=kParams[i].defSynth; p[pMode]=m/5.f; p[pPoly]=poly/3.f; p[pSource]=src; printf("%-12s",kModes[m]); float worst=0; for(int n:notes){ e.prepare(48000,true); Transport t; vector<double> v; for(int k=0;k<26;k++){ e.noteOn(n,.8f); double s=0; for(int i=0;i<40;i++){ float a[480],b[480]; e.process(0,0,a,b,480,p,t); for(int q=0;q<480;q++) s+=a[q]*a[q]+b[q]*b[q]; } if(k>1) v.push_back(10*log10(s/38400+1e-12)); } sort(v.begin(),v.end()); printf(" %3.0f/%3.0f",v[12],v[0]); } puts(""); } } }
