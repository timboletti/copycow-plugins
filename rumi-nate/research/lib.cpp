#include <cstring>
#include "EngineT.h"
using namespace rumi;
// Spec als flache Liste: time16 loop16 diff4 pre early earlyTime8 damp hiLow hiHigh bass rate depth cut top trim direct
static_assert(sizeof(Tank::Spec)==sizeof(double)*62);
extern "C" void getspec(int r,double*d){std::memcpy(d,&Tank::spec(r),62*8);}
extern "C" void render(int room,const double*spec,const float*knobs,const float*in,int n,int lead,float*out){
  Tank::spec(room)=*reinterpret_cast<const Tank::Spec*>(spec); auto e=std::make_unique<Engine>(); e->prepare(48000); Settings s; for(int i=0;i<kKnobs;++i)s.v[i]=knobs[i]; s.room=room; std::vector<float> l(32),r(32);
  for(int at=-lead;at<n;at+=32){ int m=std::min(32,n-at); for(int i=0;i<m;++i) l[i]=r[i]=at+i>=0?in[at+i]:0; e->process(l.data(),r.data(),m,s,false,{0,120}); for(int i=0;i<m;++i) if(at+i>=0){out[2*(at+i)]=l[i];out[2*(at+i)+1]=r[i];} } }
