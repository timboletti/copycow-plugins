// Laedt die fertige AU wie ein Host und vergleicht sie Sample fuer Sample mit der VST3: au <AU-Datei> <VST3-Datei>
// Auf Linux stehen kleine Nachbauten von Apples Funktionen bereit, auf dem Mac laufen die echten. Ersetzt auval nicht.
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "../src/au_abi.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
using namespace Steinberg; using namespace Steinberg::Vst; using std::vector; using std::string;
DEF_CLASS_IID(FUnknown) DEF_CLASS_IID(IPluginBase) DEF_CLASS_IID(IPluginFactory) DEF_CLASS_IID(IComponent) DEF_CLASS_IID(IAudioProcessor) DEF_CLASS_IID(IEditController) DEF_CLASS_IID(IBStream) DEF_CLASS_IID(IEventList) DEF_CLASS_IID(IParameterChanges) DEF_CLASS_IID(IParamValueQueue)
#if !defined(__APPLE__)
struct Obj { unsigned long t; int rc; string s; vector<nrCF> a,b; int n; }; static int alive=0;
#define X extern "C" __attribute__((visibility("default")))
static Obj* neu(unsigned long t){ alive++; return new Obj{t,1,"",{},{},0}; } static Obj* O(nrCF o){ return (Obj*)o; }
X nrCF CFRetain(nrCF o){ O(o)->rc++; return o; } X void CFRelease(nrCF o){ if(--O(o)->rc==0){ for(auto x:O(o)->a) CFRelease(x); for(auto x:O(o)->b) CFRelease(x); alive--; delete O(o); } }
X nrCF CFStringCreateWithCString(nrCF,const char* s,uint32_t){ auto* o=neu(1); o->s=s; return o; } X unsigned char CFStringGetCString(nrCF s,char* b,long n,uint32_t){ snprintf(b,n,"%s",O(s)->s.c_str()); return 1; } X unsigned long CFGetTypeID(nrCF o){ return O(o)->t; }
X unsigned long CFStringGetTypeID(){ return 1; } X unsigned long CFDictionaryGetTypeID(){ return 2; } X unsigned long CFDataGetTypeID(){ return 3; } X unsigned long CFNumberGetTypeID(){ return 4; }
X nrCF CFDataCreate(nrCF,const void* d,long n){ auto* o=neu(3); o->s.assign((const char*)d,n); return o; } X const unsigned char* CFDataGetBytePtr(nrCF d){ return (const unsigned char*)O(d)->s.data(); } X long CFDataGetLength(nrCF d){ return (long)O(d)->s.size(); }
X nrCF CFNumberCreate(nrCF,long,const void* v){ auto* o=neu(4); o->n=*(const int*)v; return o; } X unsigned char CFNumberGetValue(nrCF o,long,void* v){ *(int*)v=O(o)->n; return 1; }
X nrCF CFDictionaryCreate(nrCF,const void** k,const void** v,long n,const void*,const void*){ auto* o=neu(2); for(long i=0;i<n;i++){ o->a.push_back(CFRetain(k[i])); o->b.push_back(CFRetain(v[i])); } return o; } X const void* CFDictionaryGetValue(nrCF d,const void* k){ for(size_t i=0;i<O(d)->a.size();i++) if(O(O(d)->a[i])->s==O(k)->s) return O(d)->b[i]; return nullptr; }
X nrCF CFArrayCreate(nrCF,const void** v,long n,const void*){ auto* o=neu(5); for(long i=0;i<n;i++) o->a.push_back(CFRetain(v[i])); return o; } X long CFArrayGetCount(nrCF a){ return (long)O(a)->a.size(); } X nrCF CFURLCreateFromFileSystemRepresentation(nrCF,const unsigned char* s,long n,unsigned char){ auto* o=neu(6); o->s.assign((const char*)s,n); return o; }
X char kCFTypeDictionaryKeyCallBacks[64]; X char kCFTypeDictionaryValueCallBacks[64]; X char kCFTypeArrayCallBacks[64]; char kCFTypeDictionaryKeyCallBacks[64]={1}, kCFTypeDictionaryValueCallBacks[64]={1}, kCFTypeArrayCallBacks[64]={1};
X nrErr AUEventListenerNotify(void*,void*,const nrEvent*){ return 0; } X nrErr AudioUnitRender(nrUnit,uint32_t*,const void*,uint32_t,uint32_t,nrBufferList*){ return -1; } X nrErr AudioUnitGetProperty(nrUnit,uint32_t,uint32_t,uint32_t,void*,uint32_t*){ return -1; }
#endif
template<class T> static T cf(const char* n){ T f=(T)dlsym(RTLD_DEFAULT,n); if(!f){ printf("fehlt: %s\n",n); exit(1); } return f; }
static void rel(nrCF o){ if(o) cf<void(*)(nrCF)>("CFRelease")(o); } static string txt(nrCF s){ char b[128]=""; if(s) cf<unsigned char(*)(nrCF,char*,long,uint32_t)>("CFStringGetCString")(s,b,128,0x08000100); return b; } static nrCF mk(const char* s){ return cf<nrCF(*)(nrCF,const char*,uint32_t)>("CFStringCreateWithCString")(nullptr,s,0x08000100); }

static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FEHLER Zeile %d: %s\n",__LINE__,#x); bad++; } }while(0)
struct AU { nrInterface* i; template<class... A> nrErr call(int s,A... a){ auto m=(nrErr(*)(void*,A...))i->lookup((int16_t)s); return m?m(i,a...):kErrSelector; }
  AU(void* h,bool syn){ auto f=(void*(*)(const nrDesc*))dlsym(h,syn?"NoseRingSynthFactory":"NoseRingFxFactory"); i=f?(nrInterface*)f(nullptr):nullptr; if(!i){ puts("AU laesst sich nicht oeffnen"); exit(1); } i->open(i,nullptr); } ~AU(){ i->close(i); }
  nrErr set(uint32_t p,uint32_t sc,uint32_t e,const void* d,uint32_t n){ return call(sSetProp,p,sc,e,d,n); } nrErr get(uint32_t p,uint32_t sc,uint32_t e,void* d,uint32_t* n){ return call(sGetProp,p,sc,e,d,n); }
  template<class T> T get(uint32_t p,uint32_t sc=0,uint32_t e=0){ T t{}; uint32_t n=sizeof t; CK(get(p,sc,e,&t,&n)==0); return t; } float par(uint32_t id){ float v=-9; CK(call(sGetParam,id,0u,0u,&v)==0); return v; } nrErr par(uint32_t id,float v,uint32_t off=0){ return ((nrErr(*)(void*,uint32_t,uint32_t,uint32_t,float,uint32_t))i->lookup(sSetParam))(i,id,0,0,v,off); } };
static nrFormat fmt(double r,int c){ return {r,kLinearPCM,kFloatPlanar,4,1,4,(uint32_t)c,32,0}; }

// dieselbe Eingabe fuer beide
static const int N=512, B=400; static double gPos=0; static bool gPlay=true;
static float sig(int c,long n){ return .4f*expf(-(n%24000)/3000.f)*sinf(n*(.01f+.003f*c)); }
static nrErr inCb(void*,uint32_t*,const void*,uint32_t,uint32_t n,nrBufferList* l){ for(uint32_t c=0;c<l->n;c++) for(uint32_t i=0;i<n;i++) ((float*)l->b[c].data)[i]=sig(c,(long)gPos+i); return 0; }
static nrErr beatCb(void*,double* b,double* t){ if(b)*b=gPos/48000*2.05; if(t)*t=123; return 0; } static nrErr trCb(void*,unsigned char* p,unsigned char* c,double* s,unsigned char* y,double*,double*){ if(p)*p=gPlay; if(c)*c=0; if(s)*s=gPos; if(y)*y=0; return 0; }
static int nPre=0,nPost=0; static nrErr watch(void*,uint32_t* f,const void*,uint32_t,uint32_t,nrBufferList*){ if(*f&aPre) nPre++; if(*f&aPost) nPost++; return 0; }
struct Note{ int block,off,key,vel; }; static vector<Note> notes(){ vector<Note> v; for(int b=3;b<B;b+=17) v.push_back({b,(b*37)%N,36+(b*7)%36,40+(b*11)%80}); return v; }
struct Set{ int id; float n; }; static vector<Set> sets(int k,bool syn){ if(k==0) return {}; vector<Set> v={{0,(k%6)/5.f},{2,.1f*k},{3,.7f},{4,.5f},{5,.2f*k},{12,.3f},{161,k&1?0.f:1.f},{162,k==2?.6f:0},{163,k==3?.7f:0},{10,k==4?.5f:0},{11,k==5?.5f:0},{16+2,.8f},{16+5+2,.3f},{152,k&1?1.f:0.f}}; if(syn) v.erase(std::remove_if(v.begin(),v.end(),[](Set s){return s.id==152||s.id==161;}),v.end()); return v; }
static int kSteps(IEditController* e,int id){ ParameterInfo q{}; e->getParameterInfo(id,q); return q.stepCount; }

static vector<float> runAU(AU& a,bool syn,int inCh,int outCh,const vector<Set>& s,IEditController* e){ a.call(sUninit); nrFormat f=fmt(48000,inCh),g=fmt(48000,outCh); if(!syn) CK(a.set(uFormat,cInput,0,&f,sizeof f)==0); CK(a.set(uFormat,cOutput,0,&g,sizeof g)==0); uint32_t mx=N; CK(a.set(uMaxFrames,0,0,&mx,4)==0);
  if(!syn){ nrCallback c{inCb,nullptr}; CK(a.set(uCallback,cInput,0,&c,sizeof c)==0); } nrHostCallbacks h{nullptr,beatCb,nullptr,trCb,nullptr}; CK(a.set(uHost,0,0,&h,sizeof h)==0); for(auto x:s){ int st=kSteps(e,x.id); CK(a.par(x.id,st?roundf(x.n*st):x.n)==0); } CK(a.call(sInit)==0);
  vector<float> out; vector<float> o0(N),o1(N); auto nt=notes(); size_t k=0; for(int b=0;b<B;b++){ gPos=(double)b*N; gPlay=b<B/2; while(k<nt.size()&&nt[k].block==b){ if(syn) CK(a.call(sMidi,0x90u,(uint32_t)nt[k].key,(uint32_t)nt[k].vel,(uint32_t)nt[k].off)==0); k++; }
    if(b==200) a.par(3,.2f); nrBufferList l; l.n=outCh; l.b[0]={1,N*4,b&1?o0.data():nullptr}; l.b[1]={1,N*4,b&1?o1.data():nullptr}; uint32_t fl=0; double ts[8]={gPos}; CK(a.call(sRender,&fl,(const void*)ts,0u,(uint32_t)N,&l)==0); for(int c=0;c<outCh;c++) out.insert(out.end(),(float*)l.b[c].data,(float*)l.b[c].data+N); } return out; }
struct Ev:IEventList{ vector<Event> e; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} int32 PLUGIN_API getEventCount()override{return (int32)e.size();} tresult PLUGIN_API getEvent(int32 i,Event& o)override{o=e[i];return kResultOk;} tresult PLUGIN_API addEvent(Event&)override{return kResultOk;} };
struct Mem:IBStream{ vector<char> d; size_t p=0; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} tresult PLUGIN_API read(void* b,int32 n,int32* g)override{ int32 k=(int32)std::min<size_t>(n,d.size()-p); memcpy(b,d.data()+p,k); p+=k; if(g)*g=k; return kResultOk; } tresult PLUGIN_API write(void* b,int32 n,int32* g)override{ d.insert(d.end(),(char*)b,(char*)b+n); if(g)*g=n; return kResultOk; } tresult PLUGIN_API seek(int64,int32,int64*)override{return kResultFalse;} tresult PLUGIN_API tell(int64*)override{return kResultFalse;} };
struct V3{ IComponent* c=nullptr; IAudioProcessor* a=nullptr; IEditController* e=nullptr; V3(IPluginFactory* f,int i){ PClassInfo k; f->getClassInfo(i,&k); f->createInstance(k.cid,IComponent::iid,(void**)&c); c->initialize(nullptr); c->queryInterface(IAudioProcessor::iid,(void**)&a); c->queryInterface(IEditController::iid,(void**)&e); } ~V3(){ e->release(); a->release(); c->terminate(); c->release(); } };
static vector<float> runV3(V3& v,bool syn,int inCh,const vector<Set>& s){ SpeakerArrangement ia=inCh==1?SpeakerArr::kMono:SpeakerArr::kStereo,oa=SpeakerArr::kStereo; CK(v.a->setBusArrangements(&ia,syn?0:1,&oa,1)==kResultTrue); for(auto x:s) v.e->setParamNormalized(x.id,x.n); ProcessSetup ps{kRealtime,kSample32,N,48000}; v.a->setupProcessing(ps);
  vector<float> out; float in[2][N],o[2][N]; auto nt=notes(); size_t k=0; for(int b=0;b<B;b++){ gPos=(double)b*N; gPlay=b<B/2; for(int c=0;c<2;c++) for(int i=0;i<N;i++) in[c][i]=sig(c,(long)gPos+i); Ev ev; while(k<nt.size()&&nt[k].block==b){ Event e{}; e.type=Event::kNoteOnEvent; e.sampleOffset=nt[k].off; e.noteOn.pitch=(int16)nt[k].key; e.noteOn.velocity=nt[k].vel/127.f; if(syn) ev.e.push_back(e); k++; } if(b==200) v.e->setParamNormalized(3,.2f);
    ProcessContext c{}; c.sampleRate=48000; c.state=(gPlay?ProcessContext::kPlaying:0)|ProcessContext::kProjectTimeMusicValid|ProcessContext::kTempoValid; c.tempo=123; c.projectTimeMusic=gPos/48000*2.05; float* ip[2]={in[0],in[1]}; float* op[2]={o[0],o[1]}; AudioBusBuffers I,O; I.numChannels=inCh; I.channelBuffers32=ip; O.numChannels=2; O.channelBuffers32=op; ProcessData d; d.processMode=kRealtime; d.symbolicSampleSize=kSample32; d.numSamples=N; d.numInputs=syn?0:1; d.inputs=syn?nullptr:&I; d.numOutputs=1; d.outputs=&O; d.inputEvents=&ev; d.processContext=&c; v.a->process(d); for(auto& q:o) out.insert(out.end(),q,q+N); } return out; }

int main(int n,char** v){ if(n<3) return 2; setenv("HOME","/tmp",1);
#if defined(__APPLE__)
  dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation",RTLD_NOW|RTLD_GLOBAL);
#endif
  void* h=dlopen(v[1],RTLD_NOW|RTLD_LOCAL); if(!h){ puts(dlerror()); return 1; } void* hv=dlopen(v[2],RTLD_NOW|RTLD_LOCAL); if(!hv){ puts(dlerror()); return 1; } auto* f=((IPluginFactory*(*)())dlsym(hv,"GetPluginFactory"))();
  if(n==6){ const int syn=atoi(v[3]),k=atoi(v[4]),in=atoi(v[5]); V3 w(f,syn),ref(f,syn); AU a(h,syn); auto s=sets(k,syn); auto x=runV3(w,syn,in,s), y=runAU(a,syn,in,2,s,ref.e); double d=0,p=0; for(size_t i=0;i<x.size();i++){ d=std::max(d,(double)fabsf(x[i]-y[i])); p=std::max(p,(double)fabsf(x[i])); }
    if(d!=0) printf("%s Einstellung %d, %d Kanaele: Unterschied %.2g bei Spitze %.2f\n",syn?"SYNTH":"EFFEKT",k,in,d,p); return !(d==0&&p>.01&&std::isfinite(p)&&x.size()==y.size())||bad; }
  for(int syn=0;syn<2;syn++){ V3 ref(f,syn);
    { AU a(h,syn); uint32_t z=0; unsigned char w=9; CK(a.call(sGetInfo,(uint32_t)uParamList,0u,0u,&z,&w)==0&&!w); vector<uint32_t> ids(z/4); CK(a.get(uParamList,0,0,ids.data(),&z)==0); CK(ids.size()==(syn?297:299)); CK(std::find(ids.begin(),ids.end(),15u)==ids.end());
      for(uint32_t id:ids){ auto q=a.get<nrParamInfo>(uParamInfo,0,id); ParameterInfo r{}; ref.e->getParameterInfo(id,r); CK(txt(q.cfName)==q.name&&strlen(q.name)>0&&(q.flags&fNameRelease)); rel(q.cfName); CK(q.min==0&&q.max==(r.stepCount?r.stepCount:1)); CK(fabs(q.def-r.defaultNormalizedValue*(r.stepCount?r.stepCount:1))<1e-5); CK(a.par(id)==q.def);
        for(float x:{q.min,q.max,r.stepCount?roundf(q.max*.4f):.371f,q.def}){ CK(a.par(id,x)==0); CK(a.par(id)==x); nrStringFromValue s{id,&x,nullptr}; uint32_t sz=sizeof s; CK(a.get(uStringFromValue,0,0,&s,&sz)==0&&s.string); String128 u; ref.e->getParamStringByValue(id,x/q.max,u); string t=txt(s.string),t2; for(int i=0;u[i];i++) t2+=(char)u[i]; CK(t==t2); nrValueFromString b{id,s.string,-1}; sz=sizeof b; CK(a.get(uValueFromString,0,0,&b,&sz)==0); CK(fabs(b.value-x)<=(r.stepCount?0:.02)); rel(s.string); }
        nrCF arr=nullptr; z=sizeof arr; nrErr e=a.get(uValueStrings,0,id,&arr,&z); CK((e==0)==(q.unit==tIndexed)); if(!e){ CK(cf<long(*)(nrCF)>("CFArrayGetCount")(arr)==r.stepCount+1); rel(arr); } if(q.flags&fClump){ nrNameInfo c{q.clump,-1,nullptr}; z=sizeof c; CK(a.get(uClump,0,0,&c,&z)==0); char m[8]; snprintf(m,8,"MOD %u",q.clump); CK(txt(c.name)==m); CK(!strncmp(q.name,"Mod ",4)&&q.name[4]==m[4]); rel(c.name); } else CK(strncmp(q.name,"Mod ",4)); }
      float x; CK(a.call(sGetParam,15u,0u,0u,&x)==kErrParameter&&a.call(sGetParam,300u,0u,0u,&x)==kErrParameter&&a.call(sGetParam,0u,1u,0u,&x)==kErrScope&&a.call(sGetParam,0u,0u,1u,&x)==kErrElement); CK((a.i->lookup(sMidi)!=nullptr)==(syn==1));
      uint32_t q=4; CK(a.get(99,0,0,&x,&q)==kErrProperty); auto pr=a.get<nrPreset>(uPreset); CK(pr.number==-1&&txt(pr.name)=="Untitled"); rel(pr.name); CK(a.get<double>(uTail)==10); CK(a.get<uint32_t>(uElements,cInput)==(syn?0u:1u)&&a.get<uint32_t>(uElements,cOutput)==1);
      // Formate
      auto t=[&](nrFormat i,nrFormat o){ nrErr e=syn?0:a.set(uFormat,cInput,0,&i,sizeof i); if(!e) e=a.set(uFormat,cOutput,0,&o,sizeof o); if(!e) e=a.call(sInit); a.call(sUninit); return e; }; CK(t(fmt(48000,2),fmt(48000,2))==0); CK((t(fmt(48000,1),fmt(48000,1))==0)==!syn); CK(syn||t(fmt(48000,1),fmt(48000,2))==0); CK(t(fmt(48000,2),fmt(48000,1))!=0); CK(t(fmt(48000,3),fmt(48000,3))!=0); nrFormat ib=fmt(48000,2); ib.flags&=~32u; CK(t(ib,ib)!=0);
      for(double r:{11025.,22050.,44100.,48000.,96000.,192000.}){ CK(t(fmt(r,2),fmt(r,2))==0); a.call(sInit); CK(a.get<double>(uRate,cOutput)==r); double l=a.get<double>(uLatency)*r; CK(l>0); nrFormat g=fmt(r+1,2); CK(a.set(uFormat,cOutput,0,&g,sizeof g)==kErrInitialized); a.call(sUninit); } }
    // Rendern: Fehlerfaelle, Notify, verschiedene Blockgroessen
    { AU a(h,syn); vector<float> o(8192); nrBufferList l; l.n=2; auto rd=[&](uint32_t k){ l.b[0]={1,k*4,o.data()}; l.b[1]={1,k*4,o.data()+4096}; uint32_t fl=0; double ts[8]={0}; return a.call(sRender,&fl,(const void*)ts,0u,k,&l); }; CK(rd(64)==kErrUninit); uint32_t mx=4096; CK(a.set(uMaxFrames,0,0,&mx,4)==0); CK(a.call(sInit)==0); if(!syn) CK(rd(64)==kErrNoConnection); CK(rd(4097)==kErrTooMany); if(!syn){ nrCallback c{inCb,nullptr}; a.set(uCallback,cInput,0,&c,sizeof c); }
      nPre=nPost=0; CK(a.call(sAddNotify,watch,(void*)nullptr)==0); for(uint32_t k:{1u,37u,64u,137u,512u,1024u,4096u}) CK(rd(k)==0); CK(nPre==7&&nPost==7); CK(a.call(sRemoveNotify,watch,(void*)nullptr)==0); rd(64); CK(nPre==7);
      // Werte bleiben ueber Reset und Neustart, PLUCK loest aus
      a.par(2,.77f); a.par(8,1); CK(a.call(sReset,0u,0u)==0); a.call(sUninit); a.call(sInit); CK(a.par(2)==.77f&&a.par(8)==1); double e=0; for(int i=0;i<20;i++){ rd(512); for(float x:o) e=std::max(e,(double)fabsf(x)); } CK(e>.01);
      nrParamEvent ev[2]={{0,0,3,2,{}},{0,0,4,1,{}}}; ev[0].v.ramp={10,300,.1f,.9f}; ev[1].v.now={100,.25f}; CK(a.call(sSchedule,(const nrParamEvent*)ev,2u)==0); rd(512); CK(fabs(a.par(3)-.9f)<1e-6&&a.par(4)==.25f); if(!syn){ uint32_t b=1; CK(a.set(uBypass,0,0,&b,4)==0&&a.par(14)==1&&a.get<uint32_t>(uBypass)==1); } }
    // Projekt: AU speichern, laden, und dieselben Bytes wie die VST3
    { AU a(h,syn),b(h,syn),c(h,!syn); for(auto x:sets(3,syn)){ int st=kSteps(ref.e,x.id); a.par(x.id,st?roundf(x.n*st):x.n); } nrPreset pn{-1,mk("Kuh")}; CK(a.set(uPreset,0,0,&pn,sizeof pn)==0); rel(pn.name); auto d=a.get<nrCF>(uClassInfo); CK(b.set(uClassInfo,0,0,&d,sizeof d)==0); for(int i=0;i<300;i++) if(i!=15&&!(syn&&(i==152||i==161))) CK(a.par(i)==b.par(i)); auto pr=b.get<nrPreset>(uPreset); CK(txt(pr.name)=="Kuh"); rel(pr.name); CK(c.set(uClassInfo,0,0,&d,sizeof d)!=0);
      V3 w(f,syn); for(auto x:sets(3,syn)) w.e->setParamNormalized(x.id,x.n); Mem m; w.c->getState(&m); nrCF key=mk("data"); nrCF data=cf<const void*(*)(nrCF,const void*)>("CFDictionaryGetValue")(d,key); rel(key); const unsigned char* q=cf<const unsigned char*(*)(nrCF)>("CFDataGetBytePtr")(data); CK(cf<long(*)(nrCF)>("CFDataGetLength")(data)==(long)m.d.size()&&!memcmp(q,m.d.data(),m.d.size())); rel(d); }
    // Klang: Sample fuer Sample gleich. Je Vergleich ein eigener Prozess, denn der Zufall in Rings gilt fuer die ganze Datei
    for(int k=0;k<6;k++) for(int in=2;in>=(syn?2:1);in--) CK(system(("'"+string(v[0])+"' '"+v[1]+"' '"+v[2]+"' "+std::to_string(syn)+" "+std::to_string(k)+" "+std::to_string(in)).c_str())==0);
    if(!syn){ AU a(h,0); auto y=runAU(a,false,1,1,{},ref.e); double p=0; for(float x:y) p=std::max(p,(double)fabsf(x)); CK(p>.01&&std::isfinite(p)); }
    printf("%s geprueft\n",syn?"CC NOSE-RING SYNTH":"CC NOSE-RING"); }
#if !defined(__APPLE__)
  CK(alive==0);
#endif
  puts(bad?"AU FEHLER":"au ok"); return bad!=0; }
