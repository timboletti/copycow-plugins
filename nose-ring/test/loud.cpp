#include "engine.h"
#include "presets.h"
#include <cstdio>
#include <algorithm>
#include <cstring>
using namespace std;
int main(){ static Engine e; vector<double> A[2][2]; int bad=0; const int N=48000*6; vector<float> x(N),L(N),R(N); unsigned s=1; for(int i=0;i<N;i++){ double a=fmod(i/48000.,.5),b=fmod(i/48000.+.25,.5); s=s*196314165+907633515; double nz=(int)s/2147483648.; x[i]=.4*exp(-a*18)*sin(2*M_PI*(50+90*exp(-a*40))*a)+.12*exp(-a*90)*nz+.16*exp(-b*30)*nz; }
 int i=0; for(auto& p:factoryPresets()){ bool old=i++%35<0; for(int y=0;y<2;y++){ float v[kNumParams]; memcpy(v,p.v,sizeof v); if(y) v[pMix]=1; e.prepare(48000,y); Transport t; t.playing=true; for(int k=0;k<N;k+=480){ t.ppq=k/48000.*2; if(y&&k%24000==0) e.noteOn(48+(k/24000)%5*4,.8f); e.process(y?0:&x[k],y?0:&x[k],&L[k],&R[k],480,v,t); } double q=0,pk=0; bool nan=false; for(int k=0;k<N;k++){ q+=L[k]*L[k]+R[k]*R[k]; pk=max(pk,(double)max(fabsf(L[k]),fabsf(R[k]))); if(!(fabsf(L[k])<9)) nan=true; } double r=10*log10(q/N/2+1e-12); A[y][0].push_back(r); if(nan||pk>1.45||r<-33||r>-8.5){ printf("%s %s rms %.1f peak %.2f\n",y?"synth":"fx",p.name.c_str(),r,pk); bad++; } } }
 for(int y=0;y<2;y++){ auto& a=A[y][0]; sort(a.begin(),a.end()); printf("%s rms: min %.1f 10%% %.1f median %.1f 90%% %.1f max %.1f\n",y?"synth":"fx",a[0],a[42],a[210],a[378],a[419]); } printf("odd: %d\n",bad); }
