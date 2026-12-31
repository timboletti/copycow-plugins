// NOSE RING - VST3 glue (one component for processor and controller). Copyright COPYCOW.
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/vstspeaker.h"
#include "pluginterfaces/base/keycodes.h"
#include "editor.h"
#include "version.h"
#include "native_view.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace Steinberg; using namespace Steinberg::Vst;
#if defined(_WIN32)
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#define EXPORT extern "C" __declspec(dllexport)
#define WIN_SCALE , public IPlugViewContentScaleSupport      // Windows tells the scaling of the screen, there sizes are real pixels
#else
#define EXPORT extern "C" __attribute__((visibility("default")))
#define WIN_SCALE
#endif
#define IS(I) FUnknownPrivate::iidEqual(iid,I##_iid)
static const TUID kFxUID=INLINE_UID(0x434F5059,0x434F574E,0x4F534552,0x494E4731), kSynUID=INLINE_UID(0x434F5059,0x434F574E,0x4F534552,0x494E4732);
static void u16(const char* s,char16* o,int n){ int i=0; for(;s[i]&&i<n-1;i++) o[i]=(unsigned char)s[i]; o[i]=0; }

class Plugin;
// gentle 12 dB per octave below 20 Hz behind the board, only while the board does something
struct LowCut { double s[2][2]={{0}},g=0; float mix=0,fade=0; void prepare(double sr){ *this={}; g=tan(3.141592653589793*20/sr); fade=(float)(1/(.03*sr)); }
  void run(float* l,float* r,int n,bool on){ if(!on&&mix<=0){ for(auto& c:s) c[0]=c[1]=0; return; } const double k=1.4142136; float* x[2]={l,r}; for(int j=0;j<n;j++){ mix=on?fminf(1,mix+fade):fmaxf(0,mix-fade); for(int c=0;c<2;c++){ double* z=s[c]; const double hp=(x[c][j]-(k+g)*z[0]-z[1])/(1+k*g+g*g), b=g*hp+z[0], lo=g*b+z[1]; z[0]=g*hp+b; z[1]=g*b+lo; x[c][j]+=((float)hp-x[c][j])*mix; } } } };
class View: public IPlugView WIN_SCALE { public:
  View(Plugin* p); virtual ~View();
  tresult PLUGIN_API queryInterface(const TUID iid,void** o) override { if(IS(FUnknown)||IS(IPlugView)){ addRef(); *o=static_cast<IPlugView*>(this); return kResultOk; }
#if defined(_WIN32)
    if(IS(IPlugViewContentScaleSupport)){ addRef(); *o=static_cast<IPlugViewContentScaleSupport*>(this); return kResultOk; }
#endif
    *o=nullptr; return kNoInterface; }
  uint32 PLUGIN_API addRef() override { return ++ref_; } uint32 PLUGIN_API release() override { uint32 r=--ref_; if(!r) delete this; return r; }
  tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override { return nativeViewSupported(t)?kResultTrue:kResultFalse; }
  tresult PLUGIN_API attached(void* parent,FIDString t) override; tresult PLUGIN_API removed() override;
  tresult PLUGIN_API onWheel(float) override { return kResultFalse; } tresult PLUGIN_API onKeyDown(char16,int16 k,int16 m) override { if(k==KEY_ESCAPE&&ed_&&ed_->mapping()){ ed_->endMap(); return kResultTrue; } if((k==KEY_UP||k==KEY_DOWN)&&ed_&&!(m&(kCommandKey|kAlternateKey|kControlKey))&&ed_->arrow(k==KEY_UP?1:-1,m&kShiftKey)) return kResultTrue; return kResultFalse; } tresult PLUGIN_API onKeyUp(char16,int16,int16) override { return kResultFalse; }
  tresult PLUGIN_API getSize(ViewRect* r) override { if(!r) return kInvalidArgument; *r=size(); return kResultOk; }
  float base(); ViewRect size(); bool resizeTo(bool open);
  tresult PLUGIN_API onSize(ViewRect* r) override { if(!r) return kInvalidArgument; fit(r->right-r->left,r->bottom-r->top); return kResultOk; }
  void fit(int w,int h); tresult PLUGIN_API onFocus(TBool) override { return kResultOk; }
  tresult PLUGIN_API setFrame(IPlugFrame* f) override { frame_=f; return kResultOk; } tresult PLUGIN_API canResize() override { return kResultTrue; }
  tresult PLUGIN_API checkSizeConstraint(ViewRect* r) override;
 private: std::atomic<uint32> ref_{1}; Plugin* p_; Editor* ed_=nullptr; void* nv_=nullptr; IPlugFrame* frame_=nullptr; bool asking_=false; float px_=1;      // pixels per point, always 1 on the Mac
#if defined(_WIN32)
 public: tresult PLUGIN_API setContentScaleFactor(ScaleFactor f) override { if(!(f>=.5f&&f<=4)) return kResultFalse; if(f==px_) return kResultOk; px_=f; if(nv_&&!resizeTo(false)){ ViewRect r=size(); nativeViewResize(nv_,r.right,r.bottom,scale()); } return kResultOk; }
#endif
  float scale(); };

class Plugin: public IComponent, public IAudioProcessor, public IProcessContextRequirements, public IEditController, public IMidiMapping, public EditorHost { public:
  // Rings was written for memory that starts out as zeros and does not set everything itself
  static void* operator new(size_t n){ void* m=calloc(1,n); if(!m) abort(); return m; } static void operator delete(void* m){ free(m); }
  explicit Plugin(bool syn):syn_(syn){ for(int i=0;i<kNumParams;i++) v_[i]=def(i); sr_=44100; prepare(); }
  virtual ~Plugin(){ if(handler_) handler_->release(); }
  float def(int i){ return syn_?kParams[i].defSynth:kParams[i].defFx; }
  tresult PLUGIN_API queryInterface(const TUID iid,void** o) override {
    if(IS(FUnknown)||IS(IPluginBase)||IS(IComponent)) *o=static_cast<IComponent*>(this); else if(IS(IAudioProcessor)) *o=static_cast<IAudioProcessor*>(this);
    else if(IS(IProcessContextRequirements)) *o=static_cast<IProcessContextRequirements*>(this); else if(IS(IEditController)) *o=static_cast<IEditController*>(this);
    else if(IS(IMidiMapping)) *o=static_cast<IMidiMapping*>(this); else { *o=nullptr; return kNoInterface; } addRef(); return kResultOk; }
  uint32 PLUGIN_API addRef() override { return ++ref_; } uint32 PLUGIN_API release() override { uint32 r=--ref_; if(!r) delete this; return r; }
  tresult PLUGIN_API initialize(FUnknown*) override { return kResultOk; }
  tresult PLUGIN_API terminate() override { if(handler_){ handler_->release(); handler_=nullptr; } return kResultOk; }
  // IComponent
  tresult PLUGIN_API getControllerClassId(TUID) override { return kNotImplemented; } tresult PLUGIN_API setIoMode(IoMode) override { return kNotImplemented; }
  int32 PLUGIN_API getBusCount(MediaType t,BusDirection d) override { if(t==kAudio) return d==kInput?(syn_?0:1):1; return t==kEvent&&d==kInput?1:0; }
  tresult PLUGIN_API getBusInfo(MediaType t,BusDirection d,int32 i,BusInfo& b) override { if(i!=0||i>=getBusCount(t,d)) return kInvalidArgument; b.mediaType=t; b.direction=d; b.busType=kMain; b.flags=BusInfo::kDefaultActive;
    b.channelCount=t==kEvent?16:SpeakerArr::getChannelCount(d==kInput?inArr_:SpeakerArr::kStereo); u16(t==kEvent?"MIDI In":d==kInput?"Input":"Output",b.name,128); return kResultOk; }
  tresult PLUGIN_API getRoutingInfo(RoutingInfo&,RoutingInfo&) override { return kNotImplemented; }
  tresult PLUGIN_API activateBus(MediaType t,BusDirection d,int32 i,TBool) override { return i>=0&&i<getBusCount(t,d)?kResultOk:kInvalidArgument; }
  tresult PLUGIN_API setActive(TBool s) override { if(s) prepare(); return kResultOk; }
  tresult PLUGIN_API setState(IBStream* s) override { if(!s) return kInvalidArgument; int32 hd[2]={0,0},g=0; if(s->read(hd,8,&g)!=kResultOk||g!=8||(hd[0]!=0x3152534E&&hd[0]!=0x3252534E)||hd[1]<1||hd[1]>1024) return kResultFalse;
    const bool old=hd[1]<=kBaseParams; for(int i=pMod;i<kNumParams;i++) v_[i]=old&&i<kBaseParams?(syn_?kBase[i].defSynth:kBase[i].defFx):def(i);     // projects from before the modulators
    for(int i=0;i<hd[1];i++){ float f; if(s->read(&f,4,&g)!=kResultOk||g!=4) return kResultFalse; if(i<kNumParams&&i!=pPluck&&i!=pBend&&std::isfinite(f)) v_[i]=f<0?0:f>1?1:f; }
    if(old){ float t[kNumParams]; for(int i=0;i<kNumParams;i++) t[i]=v_[i]; if(hd[1]<=pMod+20) upgradeFourMods(t); convertOld(t); for(int i=0;i<kNumParams;i++) v_[i]=t[i]; }
    if(hd[1]<=pAgc) v_[pAgc]=0;   // projects from before 1.12 keep their mix
    if(hd[0]==0x3152534E){ float o=v_[pDrive]; v_[pDrive]=o>.5f?(o-.5f)*2:0; }   // 1.0 stored Drive as -24..+24 dB
    char nm[32]={0}; int32 o[7]={0},k=0; if(s->read(nm,32,&g)==kResultOk&&g==32){ nm[31]=0; memcpy(name_,nm,32); while(k<7&&s->read(&o[k],4,&g)==kResultOk&&g==4) k++;
      if(!viewUp&&k>0){ open_=o[0]==1; if(k>1&&o[1]>=40&&o[1]<=200) scale_=o[1]/100.f; case_=k>2&&o[2]>=0&&o[2]<3?o[2]:0; if(k>3) bull_=o[3]!=0; } }
    hood.mode=k>5&&o[4]>=0&&o[4]<3?o[4]:0; hood.noise=k>5&&o[5]>0?fminf(1,o[5]/10000.f):0.f; trim=k>6&&o[6]<0&&o[6]>=-2400?o[6]/100.f:0.f; history.ready=false; return kResultOk; }      // projects from before 1.16 stay CLEAN
  tresult PLUGIN_API getState(IBStream* s) override { if(!s) return kInvalidArgument; int32 hd[2]={0x3252534E,kNumParams},g; if(s->write(hd,8,&g)!=kResultOk) return kResultFalse; for(auto& a:v_){ float f=a; s->write(&f,4,&g);} s->write(name_,32,&g); int32 o=open_; s->write(&o,4,&g); o=(int32)lroundf(scale_*100); s->write(&o,4,&g); o=case_; s->write(&o,4,&g); o=bull_; s->write(&o,4,&g); o=hood.mode; s->write(&o,4,&g); o=(int32)lroundf(hood.noise*10000); s->write(&o,4,&g); o=(int32)lroundf(trim*100); s->write(&o,4,&g); return kResultOk; }
  // IAudioProcessor
  tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in,int32 ni,SpeakerArrangement* out,int32 no) override {
    if(no!=1||ni!=(syn_?0:1)||out[0]!=SpeakerArr::kStereo) return kResultFalse; if(ni){ if(in[0]!=SpeakerArr::kStereo&&in[0]!=SpeakerArr::kMono) return kResultFalse; inArr_=in[0]; } return kResultTrue; }
  tresult PLUGIN_API getBusArrangement(BusDirection d,int32 i,SpeakerArrangement& a) override { if(i!=0||i>=getBusCount(kAudio,d)) return kInvalidArgument; a=d==kInput?inArr_:SpeakerArr::kStereo; return kResultOk; }
  tresult PLUGIN_API canProcessSampleSize(int32 s) override { return s==kSample32?kResultTrue:kResultFalse; }
  uint32 PLUGIN_API getLatencySamples() override { return eng_.latency(); }
  tresult PLUGIN_API setupProcessing(ProcessSetup& s) override { if(s.symbolicSampleSize!=kSample32||s.sampleRate<8000||s.sampleRate>400000) return kResultFalse; sr_=s.sampleRate; prepare(); return kResultOk; }
  tresult PLUGIN_API setProcessing(TBool) override { return kResultOk; }
  uint32 PLUGIN_API getTailSamples() override { return (uint32)(sr_*10); }
  uint32 PLUGIN_API getProcessContextRequirements() override { return kNeedTempo|kNeedTransportState|kNeedProjectTimeMusic; }
  static float at(IParamValueQueue* q,int32 off,float cur){ int32 n=q->getPointCount(),po=0; double pv=cur; for(int32 i=0;i<n;i++){ int32 o; ParamValue x; if(q->getPoint(i,o,x)!=kResultOk) continue; if(o>=off){ return (float)(o==po||o==off?x:pv+(x-pv)*(double)(off-po)/(o-po)); } po=o; pv=x; } return (float)pv; }
  tresult PLUGIN_API process(ProcessData& d) override {
    IParameterChanges* pc=d.inputParameterChanges; int nq=pc?pc->getParameterCount():0; if(nq>kNumParams) nq=kNumParams; IParamValueQueue* qs[kNumParams]; float start[kNumParams]; int m=0;
    for(int i=0;i<nq;i++){ auto* q=pc->getParameterData(i); if(q&&q->getParameterId()<kNumParams&&q->getPointCount()>0){ int id=q->getParameterId(); start[m]=v_[id]; qs[m++]=q; } }
    float cur[kNumParams]; for(int i=0;i<kNumParams;i++) cur[i]=v_[i];
    if(pluckReq_.exchange(false)) eng_.pluck();
    for(int j=0;j<m;j++) if(qs[j]->getParameterId()==pPluck) for(int i=0;i<qs[j]->getPointCount();i++){ int32 o; ParamValue x; qs[j]->getPoint(i,o,x); bool dn=x>=.5; if(dn&&!hostPluck_&&v_[pPluck]<.5f) eng_.pluck(); hostPluck_=dn; }
    int n=d.numSamples; float* oL=nullptr,*oR=nullptr; const float* iL=nullptr,*iR=nullptr;
    if(n>0&&d.numOutputs>0&&d.outputs&&d.outputs[0].numChannels>0&&d.outputs[0].channelBuffers32){ oL=d.outputs[0].channelBuffers32[0]; oR=d.outputs[0].numChannels>1?d.outputs[0].channelBuffers32[1]:nullptr; d.outputs[0].silenceFlags=0; }
    if(!syn_&&d.numInputs>0&&d.inputs&&d.inputs[0].numChannels>0&&d.inputs[0].channelBuffers32){ iL=d.inputs[0].channelBuffers32[0]; if(d.inputs[0].numChannels>1) iR=d.inputs[0].channelBuffers32[1]; }
    Transport t; if(d.processContext){ auto& c=*d.processContext; t.playing=c.state&ProcessContext::kPlaying; if((c.state&ProcessContext::kTempoValid)&&c.tempo>1) t.bpm=c.tempo; if(c.state&ProcessContext::kProjectTimeMusicValid) t.ppq=c.projectTimeMusic; else t.playing=false; }
    IEventList* ev=d.inputEvents; int ne=ev?ev->getEventCount():0, ei=0; Event e;
    auto fire=[&](int upto){ while(ei<ne){ if(ev->getEvent(ei,e)!=kResultOk){ ei++; continue; } if(e.sampleOffset>upto) break; ei++; if(e.type==Event::kNoteOnEvent&&e.noteOn.velocity>0) eng_.noteOn(e.noteOn.pitch+e.noteOn.tuning*.01f,e.noteOn.velocity); } };
    float tr[64]; if(!oL||!oR) { if(oL){ int pos=0; while(pos<n){ int c=n-pos<64?n-pos:64; run(qs,start,m,cur,pos,c,n); fire(pos+c-1); sound(iL?iL+pos:0,iR?iR+pos:0,oL+pos,tr,c,cur,t); for(int i=0;i<c;i++) oL[pos+i]=.5f*(oL[pos+i]+tr[i]); pos+=c; t.ppq+=t.bpm/60/sr_*c; } } }
    else { int pos=0; while(pos<n){ int c=n-pos<64?n-pos:64; run(qs,start,m,cur,pos,c,n); fire(pos+c-1); sound(iL?iL+pos:0,iR?iR+pos:0,oL+pos,oR+pos,c,cur,t); pos+=c; t.ppq+=t.bpm/60/sr_*c; } }
    fire(1<<30);
    for(int j=0;j<m;j++){ int32 o; ParamValue x; int id=qs[j]->getParameterId(); if(qs[j]->getPoint(qs[j]->getPointCount()-1,o,x)==kResultOk&&id!=pPluck) { v_[id]=(float)(x<0?0:x>1?1:x); } }
    return kResultOk; }
  void prepare(){ eng_.prepare(sr_,syn_); board_.prepare(sr_); low_.prepare(sr_); out_=-1; }
  float out_=-1;                          // output gain of the synth, moves in a few ms when a preset brings another trim
  float outWant(){ return syn_?kSynthOut*powf(10.f,trim.load()/20):1.f; }
  // the engine, then the board under the badge. Its wobble goes to the pitch of the resonator, so hits stay on time and the dry signal stays put. CLEAN without NOISE changes nothing
  void sound(const float* iL,const float* iR,float* oL,float* oR,int n,const float* cur,const Transport& t){ const bool on=cur[pBypass]<.5f; board_.begin(on?hood.mode.load():0,on?hood.noise.load():0.f,n); eng_.detune=on&&hood.mode.load()?board_.cents(0)/100:0.f; const float w=outWant(); eng_.outGain=w; eng_.process(iL,iR,oL,oR,n,cur,t); board_.finish(oL,oR,n); low_.run(oL,oR,n,board_.active());
    if(syn_){ if(out_<0) out_=w; const float k=1-expf(-1.f/(float)(sr_*.005)); for(int i=0;i<n;i++){ if(out_!=w){ out_+=(w-out_)*k; if(fabsf(out_-w)<1e-6f) out_=w; } oL[i]*=out_; oR[i]*=out_; } } }
  void run(IParamValueQueue** qs,float* st,int m,float* cur,int pos,int c,int){ for(int j=0;j<m;j++){ int id=qs[j]->getParameterId(); float x=at(qs[j],pos+c-1,st[j]); cur[id]=x<0?0:x>1?1:x; } }
  // IEditController
  tresult PLUGIN_API setComponentState(IBStream*) override { return kResultOk; }
  int32 PLUGIN_API getParameterCount() override { return kNumParams; }
  tresult PLUGIN_API getParameterInfo(int32 i,ParameterInfo& p) override { if(i<0||i>=kNumParams) return kInvalidArgument; memset(&p,0,sizeof p); p.id=i; u16(kParams[i].name,p.title,128); u16(kParams[i].name,p.shortTitle,128); u16(kParams[i].unit,p.units,128); p.stepCount=kParams[i].steps; p.defaultNormalizedValue=def(i); p.unitId=0;
    p.flags=ParameterInfo::kCanAutomate; if(i==pBypass) p.flags|=ParameterInfo::kIsBypass; if(kParams[i].steps>1) p.flags|=ParameterInfo::kIsList; if(i==pBend||((i==pMidi||i==pAgc)&&syn_)) p.flags=ParameterInfo::kIsHidden|ParameterInfo::kCanAutomate; return kResultOk; }
  tresult PLUGIN_API getParamStringByValue(ParamID id,ParamValue v,String128 s) override { if(id>=kNumParams) return kInvalidArgument; char b[64]; formatParam(id,(float)v,b,64); u16(b,s,128); return kResultOk; }
  tresult PLUGIN_API getParamValueByString(ParamID id,TChar* s,ParamValue& v) override { if(id>=kNumParams||!s) return kInvalidArgument; char b[64]; int i=0; for(;s[i]&&i<63;i++) b[i]=(char)s[i]; b[i]=0; char w[64]; int st=kParams[id].steps;
    if(st){ for(int k=0;k<=st;k++){ formatParam(id,(float)k/st,w,64); if(!strcmp(w,b)){ v=(double)k/st; return kResultOk; } } return kResultFalse; }
    if(id==pTune){ for(int k=0;k<=72;k++){ formatParam(id,k/72.f,w,64); size_t L=strlen(w); if(!strncmp(w,b,L)&&(b[L]==0||b[L]==' ')){ v=(k+atof(b+L)/100)/72; v=v<0?0:v>1?1:v; return kResultOk; } } return kResultFalse; }
    double x=atof(b); if(id>=pMod&&id!=pStoned&&id!=pSpaced){ int k=modWhat(id); if(k==mRate){ for(int q=0;q<kNotes;q++){ size_t L=strlen(kModNote[q]); if(!strncmp(b,kModNote[q],L)&&(b[L]==0||b[L]==' ')){ v=q/(kNotes-1.); return kResultOk; } } v=log((x>.02?x:.02)/.02)/log(2000.); v=v>1?1:v; return kResultOk; } x=(x+100)/200; v=x<0?0:x>1?1:x; return kResultOk; }
    if(id==pLevel) x=!strncmp(b,"-inf",4)?0:(x+24)/36; else if(id==pBend) x=x/4+.5; else x/=100; v=x<0?0:x>1?1:x; return kResultOk; }
  ParamValue PLUGIN_API normalizedParamToPlain(ParamID id,ParamValue v) override { return id<kNumParams&&kParams[id].steps?(double)stepOf(id,(float)v):v; }
  ParamValue PLUGIN_API plainParamToNormalized(ParamID id,ParamValue v) override { return id<kNumParams&&kParams[id].steps?v/kParams[id].steps:v; }
  ParamValue PLUGIN_API getParamNormalized(ParamID id) override { return id<kNumParams?v_[id].load():0; }
  tresult PLUGIN_API setParamNormalized(ParamID id,ParamValue v) override { if(id>=kNumParams) return kInvalidArgument; if(id!=pPluck) v_[id]=(float)(v<0?0:v>1?1:v); return kResultOk; }
  tresult PLUGIN_API setComponentHandler(IComponentHandler* h) override { if(h) h->addRef(); if(handler_) handler_->release(); handler_=h; return kResultOk; }
  IPlugView* PLUGIN_API createView(FIDString n) override { return n&&!strcmp(n,ViewType::kEditor)?new View(this):nullptr; }
  tresult PLUGIN_API getMidiControllerAssignment(int32 b,int16,CtrlNumber c,ParamID& id) override { if(b==0&&c==kPitchBend){ id=pBend; return kResultTrue; } return kResultFalse; }
  // EditorHost (main thread)
  float get(int id) override { return v_[id]; } Engine& engine() override { return eng_; } bool synth() override { return syn_; } char* presetName() override { return name_; } bool& modOpen() override { return open_; } float& uiScale() override { return scale_; } int& housing() override { return case_; } bool& bull() override { return bull_; }
  void begin(int id) override { if(handler_) handler_->beginEdit(id); } void end(int id) override { if(handler_) handler_->endEdit(id); }
  void set(int id,float x) override { if(id==pPluck){ if(x>=.5f&&v_[id]<.5f) pluckReq_=true; } v_[id]=x; if(handler_) handler_->performEdit(id,x); }
  void extraChanged() override { IComponentHandler2* h=nullptr; if(handler_&&handler_->queryInterface(IComponentHandler2_iid,(void**)&h)==kResultOk&&h){ h->setDirty(true); h->release(); } }
 bool viewUp=false;
 private: bool syn_; std::atomic<uint32> ref_{1}; std::atomic<float> v_[kNumParams]; std::atomic<bool> pluckReq_{false}; bool hostPluck_=false; char name_[32]={0}; bool open_=false; float scale_=kStdScale; int case_=loadCase(); bool bull_=loadBull();
  IComponentHandler* handler_=nullptr; SpeakerArrangement inArr_=SpeakerArr::kStereo; double sr_=44100; Engine eng_; copycow::HoodSound board_; LowCut low_; };

View::View(Plugin* p):p_(p){ p_->addRef(); } View::~View(){ removed(); p_->release(); }
tresult View::attached(void* parent,FIDString t){ if(!nativeViewSupported(t)||!parent||nv_) return kResultFalse; p_->viewUp=true; ed_=new Editor(p_); ed_->resize=[this](bool o){ return resizeTo(o); }; nv_=nativeViewCreate(parent,ed_,size().right,size().bottom,scale()); if(!nv_){ delete ed_; ed_=nullptr; p_->viewUp=false; return kResultFalse; } return kResultOk; }
float View::base(){ return p_->modOpen()?Editor::WO:Editor::W; }   // width, the height never changes
float View::scale(){ return p_->uiScale()*px_; }      // window pixels per point of the drawing
ViewRect View::size(){ float s=scale(); return ViewRect(0,0,(int32)lroundf(base()*s),(int32)lroundf(Editor::H*s)); }
// the host picked a size: take the scale from it, unless it is just the size we asked for
void View::fit(int w,int h){ if(w<1||h<1) return; float& s=p_->uiScale(); if(!asking_&&abs(h-(int)lroundf(Editor::H*scale()))>2){ float n=fminf(w/base(),h/(float)Editor::H)/px_; s=n<.4f?.4f:n>2?2:n; } if(nv_) nativeViewResize(nv_,w,h,scale()); }
tresult View::checkSizeConstraint(ViewRect* r){ if(!r) return kInvalidArgument; float c=scale(),a=(r->right-r->left)/base(),b=(r->bottom-r->top)/(float)Editor::H,s=fabsf(a-c)>fabsf(b-c)?a:b; s=s<.5f*px_?.5f*px_:s>1.5f*px_?1.5f*px_:s; r->right=r->left+(int32)lroundf(base()*s); r->bottom=r->top+(int32)lroundf(Editor::H*s); return kResultTrue; }
bool View::resizeTo(bool){ if(!frame_) return false; ViewRect r=size(); asking_=true; tresult ok=frame_->resizeView(this,&r); asking_=false; if(ok!=kResultTrue){ return false; } if(nv_) nativeViewResize(nv_,r.right-r.left,r.bottom-r.top,scale()); return true; }
tresult View::removed(){ if(ed_) p_->viewUp=false; if(nv_) nativeViewDestroy(nv_); nv_=nullptr; if(ed_) ed_->mouseUp(); delete ed_; ed_=nullptr; return kResultOk; }

class Factory: public IPluginFactory3 { public:
  tresult PLUGIN_API queryInterface(const TUID iid,void** o) override { if(IS(FUnknown)||IS(IPluginFactory)||IS(IPluginFactory2)||IS(IPluginFactory3)){ *o=this; return kResultOk; } *o=nullptr; return kNoInterface; }
  uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
  tresult PLUGIN_API getFactoryInfo(PFactoryInfo* f) override { if(!f) return kInvalidArgument; memset(f,0,sizeof *f); strcpy(f->vendor,"COPYCOW"); f->flags=PFactoryInfo::kUnicode; return kResultOk; }
  int32 PLUGIN_API countClasses() override { return 2; }
  tresult PLUGIN_API getClassInfo(int32 i,PClassInfo* c) override { if(i<0||i>1||!c) return kInvalidArgument; memset(c,0,sizeof *c); memcpy(c->cid,i?kSynUID:kFxUID,16); c->cardinality=PClassInfo::kManyInstances; strcpy(c->category,kVstAudioEffectClass); strcpy(c->name,i?"CC NOSE-RING SYNTH":"CC NOSE-RING"); return kResultOk; }
  template<class T> void more(int i,T* c){ c->classFlags=0; strcpy(c->subCategories,i?"Instrument|Synth":"Fx|Filter"); }
  tresult PLUGIN_API getClassInfo2(int32 i,PClassInfo2* c) override { if(i<0||i>1||!c) return kInvalidArgument; memset(c,0,sizeof *c); getClassInfo(i,(PClassInfo*)c); more(i,c); strcpy(c->vendor,"COPYCOW"); strcpy(c->version,NR_VERSION); strcpy(c->sdkVersion,kVstVersionString); return kResultOk; }
  tresult PLUGIN_API getClassInfoUnicode(int32 i,PClassInfoW* c) override { if(i<0||i>1||!c) return kInvalidArgument; memset(c,0,sizeof *c); memcpy(c->cid,i?kSynUID:kFxUID,16); c->cardinality=PClassInfo::kManyInstances; strcpy(c->category,kVstAudioEffectClass); u16(i?"CC NOSE-RING SYNTH":"CC NOSE-RING",c->name,64); more(i,c); u16("COPYCOW",c->vendor,64); u16(NR_VERSION,c->version,64); u16(kVstVersionString,c->sdkVersion,64); return kResultOk; }
  tresult PLUGIN_API setHostContext(FUnknown*) override { return kResultOk; }
  tresult PLUGIN_API createInstance(FIDString cid,FIDString iid,void** o) override { *o=nullptr; int k=FUnknownPrivate::iidEqual(cid,kFxUID)?0:FUnknownPrivate::iidEqual(cid,kSynUID)?1:-1; if(k<0) return kNoInterface; auto* p=new Plugin(k==1); tresult r=p->queryInterface((const char*)iid,o); p->release(); return r; } };
EXPORT IPluginFactory* PLUGIN_API GetPluginFactory(){ static Factory f; return &f; }
EXPORT bool bundleEntry(void*){ return true; } EXPORT bool bundleExit(){ return true; }
EXPORT bool BundleEntry(void*){ return true; } EXPORT bool BundleExit(){ return true; }
#if defined(_WIN32)
EXPORT bool InitDll(){ return true; } EXPORT bool ExitDll(){ return true; }
#endif
EXPORT bool ModuleEntry(void*){ return true; } EXPORT bool ModuleExit(){ return true; }
