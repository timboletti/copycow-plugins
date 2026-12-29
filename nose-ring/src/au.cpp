// NOSE RING - Audio Unit (v2) around the very same plugin class as the VST3: same sound, same window, same parameter numbers.
// One .component holds both: aufx Nose Cpcw (effect) and aumu Nosy Cpcw (instrument). Never change these codes. Copyright COPYCOW.
// Apple's functions are looked up at run time like in native_view.cpp, the types are in au_abi.h.
#include "plugin.cpp"
#include "au_abi.h"
#include <dlfcn.h>
#include <string>
#include <vector>
namespace {
constexpr uint32_t code(const char* s){ return (uint32_t)(unsigned char)s[0]<<24|(uint32_t)(unsigned char)s[1]<<16|(uint32_t)(unsigned char)s[2]<<8|(unsigned char)s[3]; }
constexpr uint32_t kMaker=code("Cpcw"), kFxType=code("aufx"), kSynType=code("aumu"), kFxCode=code("Nose"), kSynCode=code("Nosy");

// ---- Apple's functions
struct Apple { bool ok=false;
  nrCF (*retain)(nrCF); void (*release)(nrCF); nrCF (*string)(nrCF,const char*,uint32_t); unsigned char (*cstring)(nrCF,char*,long,uint32_t); unsigned long (*typeOf)(nrCF);
  unsigned long (*stringType)(),(*dictType)(),(*dataType)(),(*numberType)(); nrCF (*data)(nrCF,const void*,long); const unsigned char* (*dataPtr)(nrCF); long (*dataLen)(nrCF);
  nrCF (*number)(nrCF,long,const void*); unsigned char (*numberGet)(nrCF,long,void*); nrCF (*dict)(nrCF,const void**,const void**,long,const void*,const void*); const void* (*dictGet)(nrCF,const void*);
  nrCF (*array)(nrCF,const void**,long,const void*); nrCF (*url)(nrCF,const unsigned char*,long,unsigned char); const void *keyCb,*valueCb,*arrayCb;
  nrErr (*notify)(void*,void*,const nrEvent*); nrErr (*render)(nrUnit,uint32_t*,const void*,uint32_t,uint32_t,nrBufferList*); nrErr (*getProp)(nrUnit,uint32_t,uint32_t,uint32_t,void*,uint32_t*);
  Apple(){
#if defined(__APPLE__)
    dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation",RTLD_NOW|RTLD_GLOBAL); dlopen("/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox",RTLD_NOW|RTLD_GLOBAL);
#endif
    bool all=true; auto g=[&](auto& f,const char* n){ f=(std::remove_reference_t<decltype(f)>)dlsym(RTLD_DEFAULT,n); if(!f) all=false; };
    g(retain,"CFRetain"); g(release,"CFRelease"); g(string,"CFStringCreateWithCString"); g(cstring,"CFStringGetCString"); g(typeOf,"CFGetTypeID"); g(stringType,"CFStringGetTypeID"); g(dictType,"CFDictionaryGetTypeID"); g(dataType,"CFDataGetTypeID"); g(numberType,"CFNumberGetTypeID");
    g(data,"CFDataCreate"); g(dataPtr,"CFDataGetBytePtr"); g(dataLen,"CFDataGetLength"); g(number,"CFNumberCreate"); g(numberGet,"CFNumberGetValue"); g(dict,"CFDictionaryCreate"); g(dictGet,"CFDictionaryGetValue"); g(array,"CFArrayCreate"); g(url,"CFURLCreateFromFileSystemRepresentation");
    g(keyCb,"kCFTypeDictionaryKeyCallBacks"); g(valueCb,"kCFTypeDictionaryValueCallBacks"); g(arrayCb,"kCFTypeArrayCallBacks"); g(notify,"AUEventListenerNotify"); g(render,"AudioUnitRender"); g(getProp,"AudioUnitGetProperty"); ok=all; } };
Apple& os(){ static Apple a; return a; }
nrCF str(const char* s){ return os().string(nullptr,s,0x08000100); }   // UTF-8, the caller owns it
std::string text(nrCF s){ char b[256]={0}; if(!s||os().typeOf(s)!=os().stringType()||!os().cstring(s,b,256,0x08000100)) return ""; return b; }

// ---- what the plugin expects from a VST3 host
struct Memory: IBStream { std::vector<char> d; size_t p=0; tresult PLUGIN_API queryInterface(const TUID,void** o) override { *o=nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  tresult PLUGIN_API read(void* b,int32 n,int32* g) override { size_t k=d.size()-p; if((size_t)n<k) k=n; if(k) memcpy(b,&d[p],k); p+=k; if(g) *g=(int32)k; return kResultOk; }
  tresult PLUGIN_API write(void* b,int32 n,int32* g) override { d.insert(d.end(),(char*)b,(char*)b+n); if(g) *g=n; return kResultOk; }
  tresult PLUGIN_API seek(int64,int32,int64*) override { return kResultFalse; } tresult PLUGIN_API tell(int64* t) override { if(t) *t=(int64)p; return kResultOk; } };
struct Queue: IParamValueQueue { static const int kMax=48; uint32 id=0; int n=0; struct { int32 o; double v; } pt[kMax]; tresult PLUGIN_API queryInterface(const TUID,void** o) override { *o=nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  ParamID PLUGIN_API getParameterId() override { return id; } int32 PLUGIN_API getPointCount() override { return n; } tresult PLUGIN_API getPoint(int32 i,int32& o,ParamValue& v) override { if(i<0||i>=n) return kInvalidArgument; o=pt[i].o; v=pt[i].v; return kResultOk; }
  tresult PLUGIN_API addPoint(int32,ParamValue,int32&) override { return kResultFalse; }
  void add(int32 o,double v){ if(n&&pt[n-1].o>o) o=pt[n-1].o; if(n==kMax) n--; pt[n].o=o; pt[n++].v=v; } };
struct Changes: IParameterChanges { Queue q[kNumParams]; int n=0; tresult PLUGIN_API queryInterface(const TUID,void** o) override { *o=nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  int32 PLUGIN_API getParameterCount() override { return n; } IParamValueQueue* PLUGIN_API getParameterData(int32 i) override { return i>=0&&i<n?&q[i]:nullptr; } IParamValueQueue* PLUGIN_API addParameterData(const ParamID&,int32&) override { return nullptr; }
  Queue& of(uint32 id){ for(int i=0;i<n;i++) if(q[i].id==id) return q[i]; q[n].id=id; q[n].n=0; return q[n++]; } };
struct Notes: IEventList { static const int kMax=256; Event e[kMax]; int n=0; tresult PLUGIN_API queryInterface(const TUID,void** o) override { *o=nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  int32 PLUGIN_API getEventCount() override { return n; } tresult PLUGIN_API getEvent(int32 i,Event& o) override { if(i<0||i>=n) return kInvalidArgument; o=e[i]; return kResultOk; } tresult PLUGIN_API addEvent(Event&) override { return kResultFalse; } };
struct Lock { std::atomic_flag f=ATOMIC_FLAG_INIT; void lock(){ while(f.test_and_set(std::memory_order_acquire)){} } void unlock(){ f.clear(std::memory_order_release); } };
struct Hold { Lock& l; explicit Hold(Lock& x):l(x){ l.lock(); } ~Hold(){ l.unlock(); } };

bool boolean(int id){ if(kParams[id].steps!=1) return false; char a[64],b[64]; formatParam(id,0,a,64); formatParam(id,1,b,64); return !strcmp(a,"OFF")&&!strcmp(b,"ON"); }
int clumpOf(int id){ if(id<pMod||id==pMidi||id==pAgc||id==pStoned||id==pSpaced) return 0; int s=id>=pCell2?(id-pCell2)/17:id>=pRange?id-pRange:id>=pOn?id-pOn:id>=pCell?(id-pCell)/kOldTargets:(id-pMod)/kModStride; return s+1; }

// ---- the Audio Unit. Steps count 0, 1, 2 ..., everything else runs from 0 to 1 like in the VST3
struct Handle { nrInterface itf; class Unit* u; };     // what the host holds
class Unit: public IComponentHandler { public:
  Handle handle; nrUnit me=nullptr; bool syn; Plugin* p;
  explicit Unit(bool s):syn(s),p(new Plugin(s)){ p->setComponentHandler(this); }
  ~Unit(){ p->setComponentHandler(nullptr); p->release(); setName(nullptr); }     // an open window keeps the plugin alive until it closes
  // IComponentHandler: the window moved something, tell the host
  tresult PLUGIN_API queryInterface(const TUID iid,void** o) override { if(IS(FUnknown)||IS(IComponentHandler)){ *o=this; return kResultOk; } *o=nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  tresult PLUGIN_API beginEdit(ParamID id) override { event(eBegin,id); return kResultOk; } tresult PLUGIN_API endEdit(ParamID id) override { event(eEnd,id); return kResultOk; } tresult PLUGIN_API restartComponent(int32) override { return kResultOk; }
  tresult PLUGIN_API performEdit(ParamID id,ParamValue v) override { if(id==pPluck) pluck_=(float)v; event(eValue,id); if(id==pBypass) changed(uBypass); return kResultOk; }
  void event(uint32_t t,uint32_t id){ if(!me||!listed(id)) return; nrEvent e{t,{me,id,cGlobal,0}}; os().notify(nullptr,nullptr,&e); }

  bool listed(uint32_t id) const { return id<kNumParams&&id!=pBend&&!(syn&&(id==pMidi||id==pAgc)); }     // the same ones the VST3 hides
  static double plain(int id,double n){ return kParams[id].steps?stepOf(id,(float)n):n; }
  static double norm(int id,double v){ if(!(v==v)) v=0; int s=kParams[id].steps; if(s) v=round(v)/s; return v<0?0:v>1?1:v; }
  float value(int id){ return (float)plain(id,id==pPluck?pluck_.load():p->get(id)); }
  void put(int id,double n,int off){ if(id==pPluck) pluck_=(float)n; else if(off<=0&&id!=pBend){ p->setParamNormalized(id,n); Hold h(lock_); for(int i=0;i<nIn_;i++) if(in_[i].id==(uint32_t)id) in_[i].id=~0u; return; } push(id,off,n,false); }
  void push(uint32_t id,int off,double n,bool ramp){ Hold h(lock_); if(nIn_<kIn) in_[nIn_++]={id,off,(float)n,ramp}; }
  void note(float pitch,float vel,int off){ Hold h(lock_); if(nNotes_<Notes::kMax) notes_[nNotes_++]={off,pitch,vel}; }
  void bend(double n,int off){ push(pBend,off,n,false); }

  // ---- properties
  nrErr info(uint32_t prop,uint32_t scope,uint32_t el,uint32_t* size,unsigned char* writable){ uint32_t s=0; bool w=false; const bool g=scope==cGlobal; nrErr bad=g?0:kErrScope;
    switch(prop){
      case uClassInfo: s=sizeof(nrCF); w=true; break;
      case uConnection: if(syn) return kErrProperty; if(scope!=cInput) return kErrScope; if(el) return kErrElement; s=sizeof(nrConnection); w=true; bad=0; break;
      case uCallback: if(syn) return kErrProperty; if(scope!=cInput&&!g) return kErrScope; if(el) return kErrElement; s=sizeof(nrCallback); w=true; bad=0; break;
      case uRate: case uFormat: if(nrErr e=bus(scope,el)) return e; s=prop==uRate?8:sizeof(nrFormat); w=true; bad=0; break;
      case uParamList: { if(scope>7) return kErrScope; if(g) for(int i=0;i<kNumParams;i++) s+=listed(i)?4:0; bad=0; break; }
      case uParamInfo: if(g&&!listed(el)) return kErrParameter; s=sizeof(nrParamInfo); break;
      case uValueStrings: if(!g) return kErrScope; if(!listed(el)) return kErrParameter; if(!kParams[el].steps||boolean(el)) return kErrProperty; s=sizeof(nrCF); break;
      case uElements: if(scope>7) return kErrScope; s=4; bad=0; break;
      case uLatency: case uTail: s=8; break;
      case uChannels: s=(syn?1:3)*sizeof(nrChannels); break;
      case uMaxFrames: s=4; w=true; break;
      case uBypass: if(syn) return kErrProperty; s=4; w=true; break;
      case uLastError: s=4; break;
      case uHost: s=sizeof(nrHostCallbacks); w=true; break;
      case uCocoa: s=sizeof(nrCocoaView); break;
      case uStringFromValue: s=sizeof(nrStringFromValue); break; case uValueFromString: s=sizeof(nrValueFromString); break; case uClump: s=sizeof(nrNameInfo); break;
      case uPreset: s=sizeof(nrPreset); w=true; break;
      case uInstruments: if(!syn) return kErrProperty; s=4; break;
      case nrPriv: s=sizeof(void*); break;
      default: return kErrProperty; }
    if(bad) return bad; if(size) *size=s; if(writable) *writable=w; return 0; }
  nrErr bus(uint32_t scope,uint32_t el){ if(scope!=cGlobal&&scope!=cOutput&&scope!=cInput) return kErrScope; return el||(scope==cInput&&syn)?kErrElement:0; }
  nrErr get(uint32_t prop,uint32_t scope,uint32_t el,void* out,uint32_t* size){ if(!size) return kErrArg; uint32_t need=0; if(nrErr e=info(prop,scope,el,&need,nullptr)) return e; if(!out){ *size=need; return 0; }
    if(prop==uParamList){ uint32_t n=0,room=*size/4; if(scope==cGlobal) for(int i=0;i<kNumParams&&n<room;i++) if(listed(i)) ((uint32_t*)out)[n++]=i; *size=n*4; return 0; }
    if(prop==uCallback||prop==uConnection||prop==uHost) return kErrProperty;      // write only
    if(*size<need) return kErrArg; *size=need;
    switch(prop){
      case uClassInfo: return save((nrCF*)out);
      case uRate: *(double*)out=rate_[scope==cInput?0:1]; return 0;
      case uFormat: format((nrFormat*)out,scope==cInput?0:1); return 0;
      case uParamInfo: { nrParamInfo& i=*(nrParamInfo*)out; memset(&i,0,sizeof i); const ParamInfo& k=kParams[el]; snprintf(i.name,52,"%s",k.name); i.cfName=str(k.name); i.unit=boolean(el)?tBoolean:k.steps?tIndexed:tGeneric; i.min=0; i.max=k.steps?k.steps:1; i.def=(float)plain(el,p->def(el));
        i.flags=fReadable|fWritable|fCFName|fNameRelease|(k.steps?0:fHighRes|fStrings); if((i.clump=clumpOf(el))) i.flags|=fClump; return 0; }
      case uValueStrings: { nrCF a[64]; int n=0; char b[64]; for(;n<=kParams[el].steps&&n<64;n++){ formatParam(el,(float)n/kParams[el].steps,b,64); a[n]=str(b); } *(nrCF*)out=os().array(nullptr,a,n,os().arrayCb); while(n) os().release(a[--n]); return 0; }
      case uElements: *(uint32_t*)out=scope==cGlobal||scope==cOutput||(scope==cInput&&!syn); return 0;
      case uLatency: *(double*)out=p->getLatencySamples()/rate_[1]; return 0;
      case uTail: *(double*)out=10; return 0;
      case uChannels: { nrChannels* c=(nrChannels*)out; if(syn) c[0]={0,2}; else { c[0]={2,2}; c[1]={1,2}; c[2]={1,1}; } return 0; }
      case uMaxFrames: *(uint32_t*)out=max_; return 0;
      case uBypass: *(uint32_t*)out=p->get(pBypass)>=.5f; return 0;
      case uLastError: *(nrErr*)out=err_.exchange(0); return 0;
      case uCocoa: return cocoa((nrCocoaView*)out);
      case uStringFromValue: { auto& s=*(nrStringFromValue*)out; if(!listed(s.id)) return kErrParameter; char b[64]; formatParam(s.id,(float)norm(s.id,s.value?*s.value:value(s.id)),b,64); s.string=str(b); return 0; }
      case uValueFromString: { auto& s=*(nrValueFromString*)out; if(!listed(s.id)) return kErrParameter; std::string t=text(s.string); String128 w; u16(t.c_str(),w,128); ParamValue v; if(p->getParamValueByString(s.id,w,v)!=kResultOk) return kErrValue; s.value=(float)plain(s.id,v); return 0; }
      case uClump: { auto& c=*(nrNameInfo*)out; if(c.id<1||c.id>kMods) return kErrValue; char b[16]; snprintf(b,16,"MOD %u",c.id); c.name=str(b); return 0; }
      case uPreset: { auto& r=*(nrPreset*)out; r.number=-1; r.name=preset_?os().retain(preset_):str("Untitled"); return 0; }
      case uInstruments: *(uint32_t*)out=1; return 0;
      case nrPriv: *(void**)out=this; return 0; }
    return kErrProperty; }
  nrErr set(uint32_t prop,uint32_t scope,uint32_t el,const void* in,uint32_t size){ 
    if(prop==uHost){ if(scope!=cGlobal) return kErrScope; nrHostCallbacks h{}; if(in) memcpy(&h,in,size<sizeof h?size:sizeof h); Hold k(lock_); host_=h; return 0; }
    uint32_t need=0; unsigned char w=0; if(nrErr e=info(prop,scope,el,&need,&w)) return e; if(!w) return kErrReadOnly;
    if(!in){ if(prop!=uCallback&&prop!=uConnection) return kErrArg; Hold k(lock_); cb_={}; con_={}; return 0; } if(size<need) return kErrArg;
    switch(prop){
      case uClassInfo: return load(*(const nrCF*)in);
      case uConnection: { auto c=*(const nrConnection*)in; if(c.destIn) return kErrElement; Hold k(lock_); con_=c; cb_={}; return 0; }
      case uCallback: { Hold k(lock_); cb_=*(const nrCallback*)in; con_={}; return 0; }
      case uRate: { double r=*(const double*)in; if(!(r>0&&r<=400000)) return kErrFormat; const int b=scope==cInput?0:1; if(r==rate_[b]) return 0; if(up_) return kErrInitialized; rate_[b]=r; if(syn) rate_[0]=r; changed(uRate,scope); changed(uFormat,scope); return 0; }
      case uFormat: { const nrFormat& f=*(const nrFormat*)in; const int b=scope==cInput?0:1; if(!(f.rate>0&&f.rate<=400000)||f.format!=kLinearPCM||(f.flags&(kFloatPlanar|2))!=kFloatPlanar||f.bits!=32||f.framesPerPacket!=1||f.bytesPerFrame!=4||f.bytesPerPacket!=4||f.channels<1||f.channels>2||(syn&&f.channels!=2)) return kErrFormat;
        if(f.rate==rate_[b]&&(int)f.channels==ch_[b]) return 0; if(up_) return kErrInitialized; const bool r=f.rate!=rate_[b]; rate_[b]=f.rate; ch_[b]=(int)f.channels; changed(uFormat,scope); if(r) changed(uRate,scope); return 0; }
      case uMaxFrames: { uint32_t n=*(const uint32_t*)in; if(n<1||n>1u<<20) return kErrValue; if(n==max_) return 0; if(up_) return kErrInitialized; max_=n; changed(uMaxFrames); return 0; }
      case uBypass: put(pBypass,*(const uint32_t*)in?1:0,0); changed(uBypass); event(eValue,pBypass); return 0;
      case uPreset: { auto& r=*(const nrPreset*)in; if(r.number>=0) return kErrValue; setName(r.name); changed(uPreset); return 0; } }
    return kErrReadOnly; }
  void format(nrFormat* f,int b){ *f=nrFormat{rate_[b],kLinearPCM,kFloatPlanar,4,1,4,(uint32_t)ch_[b],32,0}; }
  void setName(nrCF n){ if(n) os().retain(n); if(preset_) os().release(preset_); preset_=n; }

  // ---- project and .aupreset: Apple's dictionary around the bytes the VST3 saves
  nrErr save(nrCF* out){ Memory m; if(p->getState(&m)!=kResultOk) return kErrValue; const char* key[]={"version","type","subtype","manufacturer","data","name"}; const void *k[6],*v[6]; const int32_t num[4]={0,(int32_t)(syn?kSynType:kFxType),(int32_t)(syn?kSynCode:kFxCode),(int32_t)kMaker};
    for(int i=0;i<6;i++) k[i]=str(key[i]); for(int i=0;i<4;i++) v[i]=os().number(nullptr,3/*SInt32*/,&num[i]); v[4]=os().data(nullptr,m.d.data(),(long)m.d.size()); v[5]=preset_?os().retain(preset_):str("Untitled");
    *out=os().dict(nullptr,k,v,6,os().keyCb,os().valueCb); for(int i=0;i<6;i++){ os().release(k[i]); os().release(v[i]); } return *out?0:kErrArg; }
  nrErr load(nrCF d){ if(!d||os().typeOf(d)!=os().dictType()) return kErrValue; auto find=[&](const char* n){ nrCF k=str(n); const void* v=os().dictGet(d,k); os().release(k); return v; };
    const char* key[3]={"type","subtype","manufacturer"}; const uint32_t want[3]={syn?kSynType:kFxType,syn?kSynCode:kFxCode,kMaker}; for(int i=0;i<3;i++){ nrCF v=find(key[i]); int32_t n=0; if(!v||os().typeOf(v)!=os().numberType()||!os().numberGet(v,3,&n)||(uint32_t)n!=want[i]) return kErrValue; }
    nrCF b=find("data"); if(!b||os().typeOf(b)!=os().dataType()) return kErrValue; Memory m; m.d.assign((const char*)os().dataPtr(b),(const char*)os().dataPtr(b)+os().dataLen(b)); { Hold h(lock_); nIn_=0; } if(p->setState(&m)!=kResultOk) return kErrValue; pluck_=0;
    nrCF n=find("name"); setName(n&&os().typeOf(n)==os().stringType()?n:nullptr); changed(uPreset); if(!syn) changed(uBypass); return 0; }

  // ---- listeners
  struct Listen { uint32_t prop; nrListener f; void* user; }; struct Watch { nrRender f; void* user; };
  void changed(uint32_t prop,uint32_t scope=cGlobal){ auto l=listen_; for(auto& x:l) if(x.prop==prop) x.f(x.user,me,prop,scope,0); }
  std::vector<Listen> listen_;
  Watch watch_[16]; int nWatch_=0;

  // ---- sound
  nrErr start(){ if(up_) return 0; if(syn?ch_[1]!=2:ch_[0]==2&&ch_[1]!=2) return kErrFormat; const uint32 was=p->getLatencySamples(); const double old=latRate_; ProcessSetup s{kRealtime,kSample32,(int32)max_,rate_[1]}; if(p->setupProcessing(s)!=kResultOk) return kErrInit;
    for(auto& b:buf_) b.assign(max_,0.f); if(!changes_) changes_=new Changes; if(!events_) events_=new Notes; { Hold h(lock_); nNotes_=0; } latRate_=rate_[1]; up_=true; if(was!=p->getLatencySamples()||old!=latRate_) changed(uLatency); return 0; }
  void stop(){ up_=false; }
  void reset(){ { Hold h(lock_); nNotes_=0; } if(up_) p->engine().reset(); }
  nrErr render(uint32_t* flags,const void* ts,uint32_t bus,uint32_t n,nrBufferList* io){ uint32_t dummy=0; if(!flags) flags=&dummy; nrErr e=0;
    if(!up_) e=kErrUninit; else if(!ts||!io) e=kErrArg; else if(bus) e=kErrElement; else if(n>max_) e=kErrTooMany; else if((int)io->n!=ch_[1]) e=kErrArg; else for(uint32_t i=0;i<io->n;i++) if(io->b[i].channels!=1||(io->b[i].data&&io->b[i].bytes<n*4)) e=kErrArg;
    if(e){ err_=e; return e; }
    Watch w[16]; int nw; { Hold h(lock_); nw=nWatch_; for(int i=0;i<nw;i++) w[i]=watch_[i]; } uint32_t f=*flags|aPre; for(int i=0;i<nw;i++) w[i].f(w[i].user,&f,ts,bus,n,io);
    e=run(ts,n,io); if(!e) *flags&=~(uint32_t)aSilence; f=*flags|aPost|(e?aError:0); for(int i=0;i<nw;i++) w[i].f(w[i].user,&f,ts,bus,n,io); if(e) err_=e; return e; }
  nrErr run(const void* ts,uint32_t n,nrBufferList* io){ nrCallback cb; nrConnection con; nrHostCallbacks hc; { Hold h(lock_); cb=cb_; con=con_; hc=host_; }
    float* ip[2]={nullptr,nullptr};
    if(!syn){ if(!cb.proc&&!con.source) return kErrNoConnection; nrBufferList l; l.n=ch_[0]; for(int i=0;i<2;i++) l.b[i]={1,n*4,buf_[i].data()}; uint32_t f=0; nrErr e=cb.proc?cb.proc(cb.user,&f,ts,0,n,&l):os().render(con.source,&f,ts,con.sourceOut,n,&l); if(e) return e;
      for(int i=0;i<ch_[0];i++){ ip[i]=buf_[i].data(); if(f&aSilence||!l.b[i].data) memset(ip[i],0,n*4); else if(l.b[i].data!=ip[i]) memcpy(ip[i],l.b[i].data,n*4); } }
    float* op[2]={nullptr,nullptr}; for(int i=0;i<ch_[1];i++){ if(!io->b[i].data) io->b[i].data=buf_[2+i].data(); io->b[i].bytes=n*4; op[i]=(float*)io->b[i].data; }
    changes_->n=0; events_->n=0; { Hold h(lock_); const int last=n?(int)n-1:0; auto at=[&](int o){ return o<0?0:o>last?last:o; };
      for(int i=0;i<nIn_;i++) if(in_[i].id<kNumParams){ Queue& q=changes_->of(in_[i].id); const int o=at(in_[i].off); if(!in_[i].ramp&&o>0&&in_[i].id!=pPluck) q.add(o-1,q.n?q.pt[q.n-1].v:p->getParamNormalized(q.id)); q.add(o,in_[i].v); if(in_[i].id==pPluck&&in_[i].v>=.5f) q.add(o,0); }
      for(int i=0;i<nNotes_;i++){ Event e{}; e.type=Event::kNoteOnEvent; e.sampleOffset=at(notes_[i].off); e.noteOn.pitch=(int16)floorf(notes_[i].pitch); e.noteOn.tuning=(notes_[i].pitch-e.noteOn.pitch)*100; e.noteOn.velocity=notes_[i].vel; int k=events_->n++; for(;k&&events_->e[k-1].sampleOffset>e.sampleOffset;k--) events_->e[k]=events_->e[k-1]; events_->e[k]=e; }
      nIn_=nNotes_=0; }
    ProcessContext c{}; c.sampleRate=rate_[1]; unsigned char play=0,chg=0,cyc=0; double smp=0,a=0,b=0,beat=0,bpm=0; if(hc.transport&&!hc.transport(hc.user,&play,&chg,&smp,&cyc,&a,&b)&&play) c.state|=ProcessContext::kPlaying;
    if(hc.beat&&!hc.beat(hc.user,&beat,&bpm)){ c.state|=ProcessContext::kProjectTimeMusicValid; c.projectTimeMusic=beat; if(bpm>1){ c.state|=ProcessContext::kTempoValid; c.tempo=bpm; } if(!hc.transport) c.state|=ProcessContext::kPlaying; }
    AudioBusBuffers I,O; I.numChannels=ch_[0]; I.channelBuffers32=ip; O.numChannels=ch_[1]; O.channelBuffers32=op; ProcessData d; d.processMode=kRealtime; d.symbolicSampleSize=kSample32; d.numSamples=(int32)n; d.numInputs=syn?0:1; d.inputs=syn?nullptr:&I; d.numOutputs=1; d.outputs=&O; d.inputParameterChanges=changes_; d.inputEvents=events_; d.processContext=&c;
    if(n) p->process(d); return 0; }
  nrErr cocoa(nrCocoaView* v);
  Lock lock_; bool up_=false;
  void drop(){ stop(); delete changes_; delete events_; }
 private: struct In { uint32_t id; int off; float v; bool ramp; }; static const int kIn=2048; In in_[kIn]; int nIn_=0; struct Nt { int off; float pitch,vel; } notes_[Notes::kMax]; int nNotes_=0;
  double rate_[2]={44100,44100}, latRate_=44100; int ch_[2]={2,2}; uint32_t max_=1156; std::atomic<nrErr> err_{0}; std::atomic<float> pluck_{0}; nrCF preset_=nullptr; nrCallback cb_{}; nrConnection con_{}; nrHostCallbacks host_{}; std::vector<float> buf_[4]; Changes* changes_=nullptr; Notes* events_=nullptr; };

// ---- the C functions the host calls
Unit* U(void* s){ return ((Handle*)s)->u; }
nrErr param(Unit* u,uint32_t id,uint32_t scope,uint32_t el){ return scope!=cGlobal?kErrScope:el?kErrElement:!u->listed(id)?kErrParameter:0; }
nrErr mOpen(void* s,nrUnit me){ U(s)->me=me; return 0; }
nrErr mClose(void* s){ Unit* u=U(s); u->drop(); delete u; return 0; }
nrErr mInit(void* s){ return U(s)->start(); } nrErr mUninit(void* s){ U(s)->stop(); return 0; } nrErr mReset(void* s,uint32_t,uint32_t){ U(s)->reset(); return 0; }
nrErr mInfo(void* s,uint32_t p,uint32_t sc,uint32_t el,uint32_t* z,unsigned char* w){ return U(s)->info(p,sc,el,z,w); }
nrErr mGet(void* s,uint32_t p,uint32_t sc,uint32_t el,void* d,uint32_t* z){ return U(s)->get(p,sc,el,d,z); }
nrErr mSet(void* s,uint32_t p,uint32_t sc,uint32_t el,const void* d,uint32_t z){ return U(s)->set(p,sc,el,d,z); }
nrErr mAddL(void* s,uint32_t p,nrListener f,void* ud){ U(s)->listen_.push_back({p,f,ud}); return 0; }
nrErr mRemL(void* s,uint32_t p,nrListener f){ auto& l=U(s)->listen_; for(size_t i=l.size();i--;) if(l[i].prop==p&&l[i].f==f) l.erase(l.begin()+(long)i); return 0; }
nrErr mRemL2(void* s,uint32_t p,nrListener f,void* ud){ auto& l=U(s)->listen_; for(size_t i=l.size();i--;) if(l[i].prop==p&&l[i].f==f&&l[i].user==ud) l.erase(l.begin()+(long)i); return 0; }
nrErr mAddR(void* s,nrRender f,void* ud){ Unit* u=U(s); Hold h(u->lock_); if(u->nWatch_==16) return kErrArg; u->watch_[u->nWatch_++]={f,ud}; return 0; }
nrErr mRemR(void* s,nrRender f,void* ud){ Unit* u=U(s); Hold h(u->lock_); int k=0; for(int i=0;i<u->nWatch_;i++) if(u->watch_[i].f!=f||u->watch_[i].user!=ud) u->watch_[k++]=u->watch_[i]; u->nWatch_=k; return 0; }
nrErr mGetP(void* s,uint32_t id,uint32_t sc,uint32_t el,float* v){ if(nrErr e=param(U(s),id,sc,el)) return e; if(!v) return kErrArg; *v=U(s)->value(id); return 0; }
nrErr mSetP(void* s,uint32_t id,uint32_t sc,uint32_t el,float v,uint32_t off){ if(nrErr e=param(U(s),id,sc,el)) return e; U(s)->put(id,Unit::norm(id,v),(int)off); if(id==pBypass&&!U(s)->syn) U(s)->changed(uBypass); return 0; }
nrErr mSched(void* s,const nrParamEvent* e,uint32_t n){ for(uint32_t i=0;i<n;i++){ if(nrErr x=param(U(s),e[i].param,e[i].scope,e[i].element)) return x; const uint32_t id=e[i].param; if(e[i].type==1) U(s)->put(id,Unit::norm(id,e[i].v.now.value),(int)e[i].v.now.offset);
    else { auto& r=e[i].v.ramp; U(s)->push(id,r.start,Unit::norm(id,r.from),true); U(s)->push(id,r.start+(int)r.frames,Unit::norm(id,r.to),true); } } return 0; }
nrErr mRender(void* s,uint32_t* f,const void* t,uint32_t b,uint32_t n,nrBufferList* io){ return U(s)->render(f,t,b,n,io); }
nrErr mMidi(void* s,uint32_t st,uint32_t a,uint32_t b,uint32_t off){ Unit* u=U(s); a&=127; b&=127; if((st&0xf0)==0x90&&b) u->note((float)a,b/127.f,(int)off); else if((st&0xf0)==0xe0) u->bend((b<<7|a)/16384.,(int)off); return 0; }
nrErr mSysEx(void*,const unsigned char*,uint32_t){ return 0; }
nrErr mStart(void* s,uint32_t,uint32_t,uint32_t* id,uint32_t off,const nrNote* n){ if(!n||n->args<2) return kErrArg; if(id) *id=(uint32_t)n->pitch; if(n->velocity>0) U(s)->note(n->pitch,n->velocity/127.f,(int)off); return 0; }
nrErr mStop(void*,uint32_t,uint32_t,uint32_t){ return 0; }     // notes ring out on their own, like in the VST3
nrMethod lookFx(int16_t s){ switch(s){ case sInit: return (nrMethod)mInit; case sUninit: return (nrMethod)mUninit; case sGetInfo: return (nrMethod)mInfo; case sGetProp: return (nrMethod)mGet; case sSetProp: return (nrMethod)mSet; case sGetParam: return (nrMethod)mGetP; case sSetParam: return (nrMethod)mSetP; case sReset: return (nrMethod)mReset;
  case sAddListener: return (nrMethod)mAddL; case sRemoveListener: return (nrMethod)mRemL; case sRemoveListener2: return (nrMethod)mRemL2; case sRender: return (nrMethod)mRender; case sAddNotify: return (nrMethod)mAddR; case sRemoveNotify: return (nrMethod)mRemR; case sSchedule: return (nrMethod)mSched; } return nullptr; }
nrMethod lookSyn(int16_t s){ switch(s){ case sMidi: return (nrMethod)mMidi; case sSysEx: return (nrMethod)mSysEx; case sStartNote: return (nrMethod)mStart; case sStopNote: return (nrMethod)mStop; } return lookFx(s); }
void* make(bool syn){ if(!os().ok) return nullptr; Unit* u=new Unit(syn); u->handle={{mOpen,mClose,syn?lookSyn:lookFx,nullptr},u}; return &u->handle; }

// ---- the window: a Cocoa class that puts the VST3's own view into a plain NSView
#if defined(__APPLE__)
typedef void* id; typedef void* SEL; typedef void* Class; struct CGSize { double w,h; }; struct CGRect { double x,y,w,h; }; struct Super { id me; Class cls; };
void* msg_; Class factory_=nullptr, box_=nullptr; char factoryName_[64];
template<class T> T fn(const char* n){ return (T)dlsym(RTLD_DEFAULT,n); }
SEL sel(const char* n){ static auto f=fn<SEL(*)(const char*)>("sel_registerName"); return f(n); }
template<class R=id,class... A> R send(id o,const char* s,A... a){ return ((R(*)(id,SEL,A...))msg_)(o,sel(s),a...); }
struct Window: IPlugFrame { id box; IPlugView* v; tresult PLUGIN_API queryInterface(const TUID,void** o) override { *o=nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  tresult PLUGIN_API resizeView(IPlugView*,ViewRect* r) override { send<void,CGSize>(box,"setFrameSize:",CGSize{(double)r->getWidth(),(double)r->getHeight()}); return kResultTrue; }      // SIZE and MOD: the host follows the frame
  void close(){ v->removed(); v->setFrame(nullptr); v->release(); delete this; } };
Window* held(id b,Window* put,bool set){ static auto g=fn<void*(*)(id,const char*,void**)>("object_getInstanceVariable"); static auto s=fn<void*(*)(id,const char*,void*)>("object_setInstanceVariable"); void* w=nullptr; g(b,"win",&w); if(set) s(b,"win",put); return (Window*)w; }
void boxGone(id b,SEL s){ if(Window* w=held(b,nullptr,true)) w->close(); Super u{b,fn<Class(*)(const char*)>("objc_getClass")("NSView")}; ((void(*)(Super*,SEL))dlsym(RTLD_DEFAULT,"objc_msgSendSuper"))(&u,s); }
unsigned viewVersion(id,SEL){ return 0; } id viewText(id,SEL){ return send(fn<Class(*)(const char*)>("objc_getClass")("NSString"),"stringWithUTF8String:","CC NOSE-RING"); }
id viewFor(id,SEL,nrUnit unit,CGSize){ void* q=nullptr; uint32_t z=sizeof q; if(!unit||os().getProp(unit,nrPriv,cGlobal,0,&q,&z)||!q) return nullptr; IPlugView* v=((Unit*)q)->p->createView(ViewType::kEditor); if(!v) return nullptr; ViewRect r; v->getSize(&r);
  id b=send<id,CGRect>(send(box_,"alloc"),"initWithFrame:",CGRect{0,0,(double)r.getWidth(),(double)r.getHeight()}); if(!b){ v->release(); return nullptr; } send<void>(b,"setAutoresizesSubviews:",(signed char)0); Window* w=new Window; w->box=b; w->v=v; v->setFrame(w); held(b,w,true);
  if(v->attached(b,"NSView")!=kResultOk){ send<void>(b,"release"); return nullptr; } return send(b,"autorelease"); }
bool cocoaReady(){ if(factory_) return true; dlopen("/usr/lib/libobjc.A.dylib",RTLD_NOW|RTLD_GLOBAL); dlopen("/System/Library/Frameworks/AppKit.framework/AppKit",RTLD_NOW|RTLD_GLOBAL); msg_=dlsym(RTLD_DEFAULT,"objc_msgSend"); auto cls=fn<Class(*)(const char*)>("objc_getClass"); auto pair=fn<Class(*)(Class,const char*,size_t)>("objc_allocateClassPair"); auto reg=fn<void(*)(Class)>("objc_registerClassPair");
  auto add=fn<bool(*)(Class,SEL,void*,const char*)>("class_addMethod"); auto var=fn<bool(*)(Class,const char*,size_t,uint8_t,const char*)>("class_addIvar"); auto proto=fn<void*(*)(const char*)>("objc_getProtocol"); auto conform=fn<bool(*)(Class,void*)>("class_addProtocol"); if(!msg_||!cls||!pair||!reg||!add||!var) return false;
  char n[64]; const unsigned long tag=(unsigned long)(uintptr_t)&factory_; snprintf(n,64,"CopycowNoseRingBox_%lx",tag); box_=pair(cls("NSView"),n,0); if(!box_) return false; var(box_,"win",sizeof(void*),3,"^v"); add(box_,sel("dealloc"),(void*)boxGone,"v@:"); reg(box_);
  snprintf(factoryName_,64,"CopycowNoseRingUI_%lx",tag); Class f=pair(cls("NSObject"),factoryName_,0); if(!f) return false; add(f,sel("interfaceVersion"),(void*)viewVersion,"I@:"); add(f,sel("description"),(void*)viewText,"@@:"); add(f,sel("uiViewForAudioUnit:withSize:"),(void*)viewFor,"@@:^{ComponentInstanceRecord=[1q]}{CGSize=dd}");
  if(proto&&conform) if(void* q=proto("AUCocoaUIBase")) conform(f,q); reg(f); factory_=f; return true; }
nrErr Unit::cocoa(nrCocoaView* v){ Dl_info d; if(!cocoaReady()||!dladdr((void*)&cocoaReady,&d)||!d.dli_fname) return kErrProperty; std::string f=d.dli_fname; size_t k=f.rfind("/Contents/MacOS/"); if(k==std::string::npos) return kErrProperty;
  v->bundle=os().url(nullptr,(const unsigned char*)f.c_str(),(long)k,1); v->viewClass[0]=str(factoryName_); return v->bundle?0:kErrProperty; }
#else
nrErr Unit::cocoa(nrCocoaView*){ return kErrProperty; }
#endif
}
EXPORT void* NoseRingFxFactory(const nrDesc*){ return make(false); }
EXPORT void* NoseRingSynthFactory(const nrDesc*){ return make(true); }
