// renders one pseudo random project with one plugin in a fresh process and prints a checksum: one <so> <class> <seed>
// 1.4 against 1.5 through the VST3 interface: same classes, same parameters, projects load across, same sound
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
using namespace Steinberg; using namespace Steinberg::Vst; using namespace std;
DEF_CLASS_IID(FUnknown) DEF_CLASS_IID(IPluginBase) DEF_CLASS_IID(IPluginFactory) DEF_CLASS_IID(IPluginFactory2) DEF_CLASS_IID(IComponent) DEF_CLASS_IID(IAudioProcessor) DEF_CLASS_IID(IEditController) DEF_CLASS_IID(IBStream) DEF_CLASS_IID(IEventList)
struct S:IBStream{ vector<char> d; size_t p=0; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} tresult PLUGIN_API read(void* b,int32 n,int32* g)override{ int32 k=min<size_t>(n,d.size()-p); memcpy(b,&d[p],k); p+=k; if(g)*g=k; return kResultOk;} tresult PLUGIN_API write(void* b,int32 n,int32* g)override{ d.insert(d.end(),(char*)b,(char*)b+n); if(g)*g=n; return kResultOk;} tresult PLUGIN_API seek(int64,int32,int64*)override{return kNotImplemented;} tresult PLUGIN_API tell(int64*)override{return kNotImplemented;} };
struct Ev:IEventList{ vector<Event> e; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} int32 PLUGIN_API getEventCount()override{return e.size();} tresult PLUGIN_API getEvent(int32 i,Event& o)override{o=e[i];return kResultOk;} tresult PLUGIN_API addEvent(Event& o)override{e.push_back(o);return kResultOk;} };
struct P{ IComponent* c=0; IAudioProcessor* a=0; IEditController* e=0; P(IPluginFactory* f,int i){ PClassInfo k; f->getClassInfo(i,&k); f->createInstance(k.cid,IComponent::iid,(void**)&c); c->initialize(nullptr); c->queryInterface(IAudioProcessor::iid,(void**)&a); c->queryInterface(IEditController::iid,(void**)&e); }
 vector<float> run(bool syn){ ProcessSetup s{kRealtime,kSample32,512,48000}; a->setupProcessing(s); c->setActive(true); a->setProcessing(true); vector<float> out; float in[2][512],o[2][512]; for(int b=0;b<200;b++){ for(int i=0;i<512;i++){ int n=b*512+i; in[0][i]=in[1][i]=.4f*exp(-(n%24000)/3000.f)*sinf(n*.01f); } float* ip[2]={in[0],in[1]}; float* op[2]={o[0],o[1]}; AudioBusBuffers I,O; I.numChannels=O.numChannels=2; I.channelBuffers32=ip; O.channelBuffers32=op; ProcessContext x{}; x.state=ProcessContext::kPlaying|ProcessContext::kTempoValid|ProcessContext::kProjectTimeMusicValid; x.tempo=120; x.projectTimeMusic=b*512/24000.; Ev ev; if(b%40==0){ Event q{}; q.type=Event::kNoteOnEvent; q.noteOn.pitch=48+b/10; q.noteOn.velocity=.8f; ev.e.push_back(q); } ProcessData d; d.numSamples=512; d.symbolicSampleSize=kSample32; d.processMode=kRealtime; d.numInputs=syn?0:1; d.numOutputs=1; d.inputs=syn?nullptr:&I; d.outputs=&O; d.processContext=&x; d.inputEvents=&ev; a->process(d); out.insert(out.end(),o[0],o[0]+512); out.insert(out.end(),o[1],o[1]+512); } c->setActive(false); return out; } };

// A project saved by the old version (v[1]) is loaded by v[2]: checksum of the sound. mode 0: no NEXT, 1: NEXT DEPTH, 2: NEXT RATE in FREE, 3: NEXT RATE in SYNC. An older parameter count can be cut to v[6].
int main(int n,char** v){ setenv("HOME","/tmp/xhome14",1); auto open=[](const char* p){ void* h=dlopen(p,RTLD_NOW|RTLD_LOCAL); if(!h){ puts(dlerror()); exit(1); } return ((IPluginFactory*(*)())dlsym(h,"GetPluginFactory"))(); }; auto* f=open(v[1]); auto* g=open(v[2]); int k=atoi(v[3]),t=atoi(v[4]),mode=atoi(v[5]); int cut=n>6?atoi(v[6]):0; P o(f,k); unsigned s=1000*t+77+k; auto r=[&]{ s=s*1664525u+1013904223u; return (s>>8)/16777216.f; };
 for(int i=0;i<164;i++){ float x=r(); if(i==0) x=(t%6)/5.f; if(i==15||i==14||i==8) continue; if(i==13) x=.66f; if(i>=56&&i<144){ x=r()<.15f?x:.5f; int c=(i-56)%11; if(c==9&&mode<2) x=.5f; if(c==10&&mode!=1) x=.5f; } if(i>=16&&i<56){ int w=(i-16)%5,slot=(i-16)/5; if(w==3){ int q=(int)(x*8.99f); if(mode==1&&slot%3==0) q=10; if(mode>=2&&slot%3==0) q=9; x=q/10.f; } if(w==4){ if(mode==2) x=0; if(mode==3) x=1; } } o.e->setParamNormalized(i,x); }
 S st; o.c->getState(&st); if(cut){ int32 c=cut; vector<char> d(st.d.begin(),st.d.begin()+8+4*cut); memcpy(&d[4],&c,4); d.insert(d.end(),st.d.begin()+8+4*164,st.d.end()); st.d=d; }
 S st2=st; P w(g,k); w.c->setState(&st); auto A=w.run(k); unsigned long long c=1469598103934665603ull; double pk=0; for(float x:A){ unsigned u; memcpy(&u,&x,4); c=(c^u)*1099511628211ull; pk=max(pk,(double)fabsf(x)); }
 // saving and loading again changes nothing
 S a,b; w.c->getState(&a); P y(g,k); S a2=a; y.c->setState(&a2); y.c->getState(&b); printf("%016llx %.4f %d\n",c,pk,a.d==b.d); }
