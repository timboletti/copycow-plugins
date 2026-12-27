// does the spectrum move with the key? note 48 against 55, shift of best match on a log frequency axis (should be 7)
#include "engine.h"
#include "presets.h"
#include <cstdio>
#include <vector>
#include <cstring>
#include <algorithm>
using namespace std; static Engine e; const int B=120*4;
static vector<double> spec(const float* p,int n,double& db){ e.prepare(48000,true); Transport t; vector<double> m(24000); double s=0; for(int k=0;k<3;k++){ e.noteOn(n,.8f); for(int i=0;i<50;i++){ float a[480],b[480]; e.process(0,0,a,b,480,p,t); if(k==2) for(int q=0;q<480;q++){ m[i*480+q]=a[q]+b[q]; s+=a[q]*a[q]+b[q]*b[q]; } } } db=10*log10(s/48000+1e-12); vector<double> o(B); for(int b=0;b<B;b++){ double w=2*M_PI*55*pow(2,b/48.)/48000; if(w>3){ o[b]=0; continue; } double c=2*cos(w),s1=0,s2=0; for(int i=0;i<12000;i++){ double z=m[i+800]*(.5-.5*cos(2*M_PI*i/12000))+c*s1-s2; s2=s1;s1=z; } o[b]=pow(max(0.,s1*s1+s2*s2-c*s1*s2),.25); } return o; }
int main(){ float p[kNumParams]; for(int src:{1,0}) for(int m=0;m<6;m++){ printf("%s %-12s",src?"PLUCK":"INPUT",kModes[m]); for(float st:{0.f,.25f,.5f,.75f,1.f}){ printf(" |"); for(float da:{.3f,.6f,.95f}){ for(int i=0;i<kNumParams;i++) p[i]=kParams[i].defSynth; p[pSource]=src; p[pMode]=m/5.f; p[pStructure]=st; p[pDamping]=da; double d1,d2; auto a=spec(p,48,d1),b=spec(p,55,d2); double best=-1; int bs=0; for(int s=-60;s<=60;s++){ double x=0,y=0,z=0; for(int i=60;i<B-60;i++){ x+=a[i]*b[i+s]; y+=a[i]*a[i]; z+=b[i+s]*b[i+s]; } x/=sqrt(y*z)+1e-20; if(x>best){best=x;bs=s;} } printf(" %4.1f%s",bs/4.,min(d1,d2)<-42?"!":" "); } } puts(""); } }
