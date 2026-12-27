// laedt die fertige Plugin-Datei wie eine DAW: Namen, Parameter, Klang, Projekt speichern und laden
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
#include <cstdlib>
#include <algorithm>
using namespace Steinberg; using namespace Steinberg::Vst; using namespace std;
DEF_CLASS_IID(FUnknown) DEF_CLASS_IID(IPluginBase) DEF_CLASS_IID(IPluginFactory) DEF_CLASS_IID(IPluginFactory2) DEF_CLASS_IID(IComponent) DEF_CLASS_IID(IAudioProcessor) DEF_CLASS_IID(IEditController) DEF_CLASS_IID(IBStream) DEF_CLASS_IID(IEventList)
struct S:IBStream{ vector<char> d; size_t p=0; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} tresult PLUGIN_API read(void* b,int32 n,int32* g)override{ int32 k=min<size_t>(n,d.size()-p); memcpy(b,&d[p],k); p+=k; if(g)*g=k; return kResultOk;} tresult PLUGIN_API write(void* b,int32 n,int32* g)override{ d.insert(d.end(),(char*)b,(char*)b+n); if(g)*g=n; return kResultOk;} tresult PLUGIN_API seek(int64,int32,int64*)override{return kNotImplemented;} tresult PLUGIN_API tell(int64*)override{return kNotImplemented;} };
struct Ev:IEventList{ vector<Event> e; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} int32 PLUGIN_API getEventCount()override{return e.size();} tresult PLUGIN_API getEvent(int32 i,Event& o)override{o=e[i];return kResultOk;} tresult PLUGIN_API addEvent(Event& o)override{e.push_back(o);return kResultOk;} };
struct P{ IComponent* c=0; IAudioProcessor* a=0; IEditController* e=0; P(IPluginFactory* f,int i){ PClassInfo k; f->getClassInfo(i,&k); f->createInstance(k.cid,IComponent::iid,(void**)&c); c->initialize(nullptr); c->queryInterface(IAudioProcessor::iid,(void**)&a); c->queryInterface(IEditController::iid,(void**)&e); }
 vector<float> run(bool syn){ ProcessSetup s{kRealtime,kSample32,512,48000}; a->setupProcessing(s); c->setActive(true); a->setProcessing(true); vector<float> out; float in[2][512],o[2][512]; for(int b=0;b<200;b++){ for(int i=0;i<512;i++){ int n=b*512+i; in[0][i]=in[1][i]=.4f*exp(-(n%24000)/3000.f)*sinf(n*.01f); } float* ip[2]={in[0],in[1]}; float* op[2]={o[0],o[1]}; AudioBusBuffers I,O; I.numChannels=O.numChannels=2; I.channelBuffers32=ip; O.channelBuffers32=op; ProcessContext x{}; x.state=ProcessContext::kPlaying|ProcessContext::kTempoValid|ProcessContext::kProjectTimeMusicValid; x.tempo=120; x.projectTimeMusic=b*512/24000.; Ev ev; if(syn&&b%40==0){ Event q{}; q.type=Event::kNoteOnEvent; q.noteOn.pitch=48+b/10; q.noteOn.velocity=.8f; ev.e.push_back(q); } ProcessData d; d.numSamples=512; d.symbolicSampleSize=kSample32; d.processMode=kRealtime; d.numInputs=syn?0:1; d.numOutputs=1; d.inputs=syn?nullptr:&I; d.outputs=&O; d.processContext=&x; d.inputEvents=&ev; a->process(d); out.insert(out.end(),o[0],o[0]+512); out.insert(out.end(),o[1],o[1]+512); } c->setActive(false); return out; } };

int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAILED line %d: %s\n",__LINE__,#x); bad++; } }while(0)
int main(int n,char** v){ if(n<2) return 2; setenv("HOME","/tmp",1); void* h=dlopen(v[1],RTLD_NOW|RTLD_LOCAL); if(!h){ puts(dlerror()); return 1; } auto get=(IPluginFactory*(*)())dlsym(h,"GetPluginFactory"); if(!get) return 1; auto* f=get();
 PFactoryInfo fi; f->getFactoryInfo(&fi); CK(!strcmp(fi.vendor,"COPYCOW")); CK(f->countClasses()==2); const char* nm[2]={"CC NOSE-RING","CC NOSE-RING SYNTH"};
 for(int k=0;k<2;k++){ PClassInfo ci; f->getClassInfo(k,&ci); CK(!strcmp(ci.name,nm[k])); P p(f,k); CK(p.e->getParameterCount()==153); for(int i=0;i<153;i++){ ParameterInfo q{}; p.e->getParameterInfo(i,q); CK((int)q.id==i); }
  p.e->setParamNormalized(3,.8); p.e->setParamNormalized(146,0); S st; p.c->getState(&st); P w(f,k); S q=st; CK(w.c->setState(&q)==kResultOk); CK(fabs(w.e->getParamNormalized(3)-.8)<1e-6&&w.e->getParamNormalized(146)==0&&w.e->getParamNormalized(147)==1); S g; w.c->getState(&g); CK(g.d==st.d);
  auto a=w.run(k); double e=0; bool ok=true; for(float x:a){ if(!std::isfinite(x)) ok=false; e=max(e,(double)fabsf(x)); } CK(ok&&e>.01&&e<4); printf("%s: Spitze %.2f\n",ci.name,e); }
 puts(bad?"PLUGIN FEHLER":"plugin ok"); return bad; }
