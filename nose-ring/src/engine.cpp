#include "engine.h"
#include <algorithm>
#include <cstdio>
#if defined(__x86_64__)
#include <immintrin.h>
#endif
using namespace std;

void formatParam(int id,float n,char* o,int z){
  switch(id){
    case pMode: snprintf(o,z,"%s",kModes[stepOf(id,n)]); break;
    case pTune: { static const char* nm[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
      float v=tuneNote(n); int k=(int)lroundf(v), c=(int)lroundf((v-k)*100);
      if(c) snprintf(o,z,"%s%d %+dct",nm[k%12],k/12-2,c); else snprintf(o,z,"%s%d",nm[k%12],k/12-2); break; }
    case pSource: snprintf(o,z,"%s",stepOf(id,n)?"PLUCK":"INPUT"); break;
    case pPoly: snprintf(o,z,"%d",stepOf(id,n)+1); break;
    case pAuto: snprintf(o,z,"%s",kAuto[stepOf(id,n)]); break;
    case pLevel: if(n<=0) snprintf(o,z,"-inf dB"); else snprintf(o,z,"%+.1f dB",levelDb(n)); break;
    case pBypass: case pPluck: snprintf(o,z,"%s",n>=.5f?"ON":"OFF"); break;
    case pBend: snprintf(o,z,"%+.2f st",(n-.5f)*4); break;
    case pStoned: case pSpaced: snprintf(o,z,"%d%%",(int)lroundf(n*100)); break;
    case pAgc: snprintf(o,z,"%s",n>=.5f?"ON":"OFF"); break;
    case pMidi: snprintf(o,z,"%s",n>=.5f?"HIT":"TUNE"); break;
    default: if(id>=pMod){ int k=modWhat(id); if(k==mRange){ snprintf(o,z,"%d%%",100*(1+stepOf(id,n))); break; } if(k==mShape){ snprintf(o,z,"%s",kShapes[stepOf(id,n)]); break; } if(k==mTarget){ snprintf(o,z,"%s",kTargets[stepOf(id,n)]); break; } if(k==mOn){ snprintf(o,z,"%s",n>=.5f?"ON":"OFF"); break; } if(k==mSync){ snprintf(o,z,"%s",n>=.5f?"SYNC":"FREE"); break; }
        if(k==mDepth){ snprintf(o,z,"%+d%%",(int)lroundf(n*200-100)); break; } if(k==mRate){ snprintf(o,z,"%s | %.2f Hz",kModNote[modNote(n)],modHz(n)); break; } }
      snprintf(o,z,"%d%%",(int)lroundf(n*100));
  }
}

void formatModRate(float r,bool sync,int sh,char* o,int z){ if(sh==sDice){ snprintf(o,z,"PER HIT"); return; } if(sync){ snprintf(o,z,"%s",kModNote[modNote(r)]); return; } double f=modHz(r);
  if(sh==sFollow||sh==sHit){ double ms=1000/f; if(ms<1000) snprintf(o,z,"%.0f ms",ms); else snprintf(o,z,"%.1f s",ms/1000); } else snprintf(o,z,f<1?"%.2f Hz":"%.1f Hz",f); }

namespace {
const int kOver=512, kHW=16;
struct Kernel { float t[kHW*kOver+2];
  Kernel(){ for(int i=0;i<kHW*kOver+2;i++){ double x=(double)i/kOver; if(x>=kHW){t[i]=0;continue;}
    double s=x<1e-9?1:sin(M_PI*x*.96)/(M_PI*x*.96), u=x/kHW; double w=.42+.5*cos(M_PI*u)+.08*cos(2*M_PI*u); t[i]=(float)(s*w*.96);} }
  float at(double x) const { x=fabs(x)*kOver; int i=(int)x; if(i>=kHW*kOver) return 0; float f=(float)(x-i); return t[i]+(t[i+1]-t[i])*f; } };
const Kernel kern;
struct Ftz {
#if defined(__x86_64__)
  unsigned o=_mm_getcsr(); Ftz(){_mm_setcsr(o|0x8040);} ~Ftz(){_mm_setcsr(o);}
#elif defined(__aarch64__)
  uint64_t o; Ftz(){ asm volatile("mrs %0, fpcr":"=r"(o)); asm volatile("msr fpcr, %0"::"r"(o|(1ull<<24))); } ~Ftz(){ asm volatile("msr fpcr, %0"::"r"(o)); }
#endif
};
}

void Engine::prepare(double sr,bool synth){
  sr_=sr; synth_=synth; r_=sr/48000.; native_=fabs(r_-1)<1e-9;
  if(native_){ hwIn_=hwOut_=0; latency_=24; }
  else { hwIn_=kHW*max(1.,r_); hwOut_=kHW*max(1.,1./r_); latency_=(int)ceil(hwIn_+hwOut_*r_+24*r_)+3; }
  makeTaps(); reset();
}
void Engine::makeTaps(){ tIn_.clear(); tOut_.clear(); rate_=(int64_t)llround(sr_); if(native_||fabs(sr_-(double)rate_)>1e-9) return; int64_t a=rate_,b=48000; while(b){ const int64_t t=a%b; a=b; b=t; } const int64_t nIn=48000/a, nOut=rate_/a; if(nIn>1000||nOut>1000) return;
  auto make=[&](std::vector<Taps>& o,int64_t n,double step,double hw,double sc){ o.resize(n); for(int64_t k=0;k<n;k++){ const double t=k*step, base=floor(t+1e-9); const int64_t c0=(int64_t)ceil(t-hw), c1=(int64_t)floor(t+hw); o[k].first=(int)(c0-(int64_t)base); for(int64_t c=c0;c<=c1;c++) o[k].h.push_back((float)(kern.at((c-t)*sc)*sc)); } };
  make(tIn_,nIn,rate_/48000.,hwIn_,1./max(1.,r_)); make(tOut_,nOut,48000./rate_,hwOut_,min(1.,r_)); }
// buffer of N samples, taps from index first on. Samples before the start count as silence, the buffer holds zeros there
static float fir(const float* b,int64_t first,const std::vector<float>& h,int64_t M){ const int n=(int)h.size(); const int64_t s=first&M; float q[4]={0,0,0,0}, x=0; int i=0; if(s+n<=M+1){ const float* p=b+s; for(;i+4<=n;i+=4) for(int k=0;k<4;k++) q[k]+=p[i+k]*h[i+k]; for(;i<n;i++) x+=p[i]*h[i]; } else for(;i<n;i++) x+=b[(first+i)&M]*h[i]; return x+q[0]+q[1]+q[2]+q[3]; }
void Engine::reset(){
  agC_[0]=1-expf(-6.2831853f*70/(float)sr_); agC_[1]=1-expf(-6.2831853f*1500/(float)sr_);
  inPos_=blk_=0; memset(inBuf_,0,sizeof inBuf_); memset(dryL_,0,sizeof dryL_); memset(dryR_,0,sizeof dryR_);
  memset(wetL_,0,sizeof wetL_); memset(wetR_,0,sizeof wetR_); memset(reverb_,0,sizeof reverb_);
  part_.Init(reverb_); onset_.Init(8.f/48000,160.f/48000,1600.f/48000,2000.f,.01f);
  for(auto&m:mod_) m=Mod(); for(auto&m:modOut) m=0; for(auto&m:modRaw) m=0; for(auto&m:rateMod) m=0; for(auto&m:depthMod) m=0; for(auto&m:modded) m=0; offA_=offS_=0; struck_=false; follow_=0; ppq_=0; gate_=inEnv_=0; inhibit_=hitWait_=0; drv_=satX_[0]=satX_[1]=satF_[0]=satF_[1]=0; evR_=evW_=0; note_=pitchDrunk_=0; burst_=0; lvl_=0; keyed=false; ag_=agT_=1; agIn_=agOut_=agGate_=agRef_=agPk_=agAi_=agAo_=0; agAge_=0; agN_=0; autoDb=0; memset(agF_,0,sizeof agF_); model_=poly_=-1; fade_=0; ringing_=false; audition=false;
  stAge_=99; stWow_=0; sp_=0; eOn_=false; peak[0]=peak[1]=0; freePpq_=0; lastStep_=INT64_MIN; due_=-1; sDrunkS_=sDrunkB_=sDrunkP_=0; mix_=-1;
  for(auto&s:scope) s.store(0,memory_order_relaxed); level=0;
}
void Engine::noteOn(float n,float v){ if(evW_-evR_<32) ev_[evW_++&31]={n,v,true}; }
void Engine::pluck(){ if(evW_-evR_<32) ev_[evW_++&31]={0,.8f,false}; }

void Engine::strum(float,bool expl,float vel,bool dp){
  float d=pm_[pDrunk]; struck_=true; stAge_=0;
  sDrunkS_=(rnd()-.5f)*d*.7f; sDrunkB_=(rnd()-.5f)*d*.5f; sDrunkP_=(rnd()-.5f)*d;
  if(dp){ static const float sc[]={0,3,5,7,10,12,-12,-5}; pitchDrunk_= rnd()<d*.8f ? sc[(int)(rnd()*7.99f)] : 0; }
  if(expl){ burst_=96; burstVel_=vel; if(synth_) for(float& x:pick_) x=rnd()*2-1; }
  strums.fetch_add(1,memory_order_relaxed);
}

void Engine::autoClock(int n,const Transport& t){
  int rate=stepOf(pAuto,min(1.f,max(0.f,p_[pAuto]+offA_))); double inc=t.bpm/60./sr_*n;
  double a=t.playing?t.ppq:freePpq_, b=a+inc; freePpq_=b;
  if(rate!=lastRate_||t.playing!=wasPlaying_){ lastStep_=(int64_t)ceil(a/max(kAutoBeats[rate],1e-3)-1e-6)-1; due_=-1; lastRate_=rate; wasPlaying_=t.playing; }
  if(!rate) return;
  double len=kAutoBeats[rate]; int64_t s=(int64_t)floor((b-1e-9)/len);
  if(s<lastStep_||s>lastStep_+4) { lastStep_=(int64_t)ceil(a/len-1e-6)-1; due_=-1; }   // loop jump
  if(s>lastStep_){ lastStep_=s; float d=pm_[pDrunk];
    if(rnd()>=d*.3f) due_=s*len+rnd()*d*.45*len;
    if(const float st=min(1.f,max(0.f,p_[pStoned]+offS_)); st>0){ if(rnd()<st*.2f) due_=-1; else if(due_>=0) due_+=st*(.12+.2*rnd())*len; } }          // stoned: late, and now and then it forgets                     // drunk: skip or stumble
  if(due_>=0&&due_<b){ due_=-1; if(evW_-evR_<32) ev_[evW_++&31]={-1000,.8f,false}; }
}

// asymmetric tanh with first-order antiderivative anti-aliasing
float Engine::saturate(int c,float x,float g,float b){ float u=g*x+b, a=fabsf(u), F=a+log1pf(expf(-2*a))-.6931472f, d=u-satX_[c], y=fabsf(d)<1e-2f?tanhf(.5f*(u+satX_[c])):(F-satF_[c])/d; satX_[c]=u; satF_[c]=F; return y-tanhf(b); }

// runs once per 24-sample block, 2000 times a second
void Engine::modulate(){
  const double dt=1/2000.; for(int i=0;i<kNumParams;i++) pm_[i]=p_[i]; stepTune_=0; float add[kOwn]={0}, smoothTune=0; wide_=false; ppq_+=bpm_/60*dt;
  // what every modulator does to every target, with its range
  float A[kMods][kNumTargets]; for(int k=0;k<kMods;k++){ const bool on=p_[onId(k)]>=.5f; const int main=stepOf(modId(k,mTarget),p_[modId(k,mTarget)]); const float d=p_[modId(k,mDepth)]*2-1; const int rg=1+stepOf(rangeId(k),p_[rangeId(k)]); for(int t=0;t<kNumTargets;t++) A[k][t]=on?((main==t?d:0.f)+p_[cellId(k,t)]*2-1)*rg:0.f; }
  for(int i=0;i<kMods;i++){ Mod& m=mod_[i]; int sh=stepOf(modId(i,mShape),p_[modId(i,mShape)]); bool sync=p_[modId(i,mSync)]>=.5f;
    const float rg=1.f+stepOf(rangeId(i),p_[rangeId(i)]);
    // every modulator can push the rate and depth of every other one, and its own. Later ones act half a millisecond late
    const float r0=p_[modId(i,mRate)]; float rate=r0, push=0; for(int j=0;j<kMods;j++){ const float o=mod_[j].out; if(A[j][tRate+i]!=0) rate+=A[j][tRate+i]*o*.5f; if(A[j][tDepth+i]!=0) push+=A[j][tDepth+i]*o; }
    rate=min(1.f,max(0.f,rate)); rateMod[i].store(rate-r0,memory_order_relaxed); depthMod[i].store(push,memory_order_relaxed); double beats=kModBeats[modNote(rate)], per=sync?beats*60/bpm_:1/modHz(rate); float v=0;
    double ph; int64_t cy; if(sync&&play_){ double c=ppq_/beats; cy=(int64_t)floor(c); ph=c-cy; m.ph=ph; } else { m.ph+=dt/per; if(m.ph>=1) m.ph-=floor(m.ph), cy=m.cyc+1; else cy=m.cyc; ph=m.ph; }
    bool wrap=cy!=m.cyc||m.cyc==INT64_MIN; if(m.cyc==INT64_MIN) cy=0; m.cyc=cy; if(wrap&&(sh==sRandom||sh==sWander)){ m.a=m.b; m.b=rnd()*2-1; }
    float x=(float)ph;
    switch(sh){ case sSine: v=sinf(6.2831853f*x); break; case sTri: v=x<.25f?4*x:x<.75f?2-4*x:4*x-4; break; case sUp: v=2*x-1; break; case sDown: v=1-2*x; break; case sSquare: v=x<.5f?1:-1; break;
      case sRandom: v=m.b; break; case sWander: v=m.a+(m.b-m.a)*(.5f-.5f*cosf(3.1415927f*x)); break;
      case sFollow: { float e=min(1.f,1.4f*(synth_?lvl_:follow_)); m.env+=(e-m.env)*(e>m.env?.1f:(float)(1-exp(-dt*3/per))); v=m.env; break; }
      case sHit: if(struck_) m.env=1; else m.env*=(float)exp(-dt*3/per); v=m.env; break;
      case sDice: if(struck_) m.b=rnd()*2-1; v=m.b; break; }
    m.out+=(v-m.out)*(sh==sRandom||sh==sDice||sh==sSquare||sh==sUp||sh==sDown?.35f:.8f); if(!isfinite(m.out)) m.out=0;
    int main=stepOf(modId(i,mTarget),p_[modId(i,mTarget)]); bool uni=sh==sFollow||sh==sHit; float top=0; const bool act=p_[onId(i)]>=.5f;   // switched off: runs on silently
    for(int t=0;t<kNumTargets&&act;t++){ float dep=A[i][t]; if(t==main) dep+=push; else dep*=max(0.f,1+push); dep=min(rg,max(-rg,dep)); top=max(top,fabsf(dep)); if(t>=kOwn||fabsf(dep)<.004f) continue;
      if(t==tTune){ if(rg>1) wide_=true; if(sh==sRandom||sh==sDice){ static const int sc[]={0,3,5,7,10}; int d=(int)lroundf(v*dep*5); int o=d>=0?d/5:-((4-d)/5); stepTune_+=o*12+sc[d-o*5]; } else smoothTune+=m.out*dep*12; }   // stepped shapes stay in a minor pentatonic scale
      else add[t]+=m.out*dep*(uni?1.f:.5f); }
    modOut[i].store(m.out*top,memory_order_relaxed); modRaw[i].store(m.out,memory_order_relaxed); }
  for(int t=0;t<kOwn;t++) if(add[t]!=0){ float& q=pm_[kTargetParam[t]]; q=min(1.f,max(0.f,q+add[t])); }
  offA_=add[tAuto]; offS_=add[tStoned];
  { const float o=wide_?1/6.f:0; pm_[pTune]=min(1+o,max(-o,pm_[pTune]+smoothTune/72)); } struck_=false;
  for(int i=0;i<16;i++) modded[i].store(pm_[i]+(i==pTune?stepTune_/72:0),memory_order_relaxed); modded[pStoned].store(pm_[pStoned],memory_order_relaxed); modded[pSpaced].store(pm_[pSpaced],memory_order_relaxed);
  gt_=powf(10.f,levelDb(pm_[pLevel])/20.f);
}

void Engine::ringsBlock(){
  modulate();
  float in[24],out[24],aux[24]; bool pluckSrc=stepOf(pSource,pm_[pSource])==1;
  float dr=powf(10.f,pm_[pDrive]*12.f/20.f); bool loud=false;   // INPUT: hits the resonator harder, too
  for(int i=0;i<24;i++){
    double t=(blk_*24+i)*r_; float x=0;
    if(native_) x=inBuf_[(int64_t)(t+.5)&M];
    else if(!tIn_.empty()){ const int64_t k=blk_*24+i; const Taps& f=tIn_[k%(int64_t)tIn_.size()]; x=fir(inBuf_,k*rate_/48000+f.first,f.h,M); }
    else { double sc=1./max(1.,r_); int64_t c0=(int64_t)ceil(t-hwIn_), c1=(int64_t)floor(t+hwIn_); if(c0<0)c0=0;
      for(int64_t c=c0;c<=c1;c++) x+=inBuf_[c&M]*kern.at((c-t)*sc); x*=(float)sc; }
    if(!isfinite(x)) x=0;
    float e=x*x-gate_; gate_+=e*(e>0?.1f:.0001f); if(gate_<3e-6f) x*=gate_/3e-6f;    // noise gate as in the module
    if(gate_>1e-5f) loud=true;
    in[i]=x;
  }
  rings::PerformanceState ps{}; ps.internal_exciter=pluckSrc;
  float bp=0; for(int i=0;i<24;i++) bp=max(bp,fabsf(in[i]));
  if(onset_.Process(in,24)&&loud) hitWait_=12;                 // must also be louder than the tail of the last hit
  bool hit=hitWait_>0&&bp>inEnv_*.8f&&bp>.003f; if(hitWait_) --hitWait_;
  inEnv_=max(bp,inEnv_*.995f); follow_=max(bp,follow_*.97f);
  if(inhibit_) { --inhibit_; hit=false; }
  if(hit) hitWait_=0;
  if(evR_!=evW_){ Ev e=ev_[evR_++&31]; bool au=e.note<-500;
    if(e.midi){ note_=e.note-48; pitchDrunk_=0; keyed.store(true,memory_order_relaxed); }
    if(synth_||!e.midi||pm_[pMidi]>=.5f){ strum(0,true,e.vel,au); ps.strum=true; inhibit_=80; } }   // else the note only tunes, the input does the exciting
  else if(hit){ strum(0,pluckSrc,.8f,true); ps.strum=true; inhibit_=80; }
  // The instrument evens out its strikes: noise bursts are random, low notes barely answer to them, high strings die early.
  if(synth_&&ps.strum){ const int md=stepOf(pMode,pm_[pMode]); const float key=tuneNote(pm_[pTune])+note_+pitchDrunk_+stepTune_; float g=1;
    if(!pluckSrc&&md!=3) g=powf(10.f,min(10.f,max(-3.f,(67-key)*(md==0||md==2||md==5?.24f:.14f)))/20)*(md==0?1.f:rings::EvenGain(pick_,96,440*powf(2.f,(key-69)/12)/48000,0,0,1/3.f));   /* the bars are even enough by themselves */
    pickGain_=g; part_.set_even(true,powf(10.f,min(10.f,max(0.f,(key-74)*(md==1||md==4?.65f:md==5?.5f:0.f)))/20)); }
  for(int i=0;i<24;i++){
    float x=in[i]*dr; x=stmlib::SoftLimit(x*.5f)*2.f; if(pluckSrc) x=0;
    else if(burst_>0){ --burst_; x+=(synth_?pick_[95-burst_]*pickGain_:rnd()*2-1)*burstVel_*2.f; }      // own pick, so PLUCK and MIDI are always audible
    in[i]=x;
  }
  int m=stepOf(pMode,pm_[pMode]), po=stepOf(pPoly,pm_[pPoly])+1;
  static const rings::ResonatorModel mm[6]={rings::RESONATOR_MODEL_MODAL,rings::RESONATOR_MODEL_SYMPATHETIC_STRING,rings::RESONATOR_MODEL_STRING,
    rings::RESONATOR_MODEL_FM_VOICE,rings::RESONATOR_MODEL_SYMPATHETIC_STRING_QUANTIZED,rings::RESONATOR_MODEL_STRING_AND_REVERB};
  // A new model starts silent and the old note is gone. If something was ringing, or the change was made by hand, strike it once,
  // unless the input is exciting it anyway.
  if(m!=model_||po!=poly_){ if(fade_>=1) ringing_=lvl_>.004f; if(fade_>0) fade_=max(0.f,fade_-.1f);
    if(fade_<=0){ bool first=model_<0; model_=m; poly_=po; part_.set_model(mm[m]); part_.set_polyphony(po); bool hand=audition.exchange(false);
      if(!first&&(ringing_||hand)&&(pluckSrc||!loud)) pluck(); ringing_=false; } }
  else if(fade_<1) fade_=min(1.f,fade_+.1f);
  auto sm=[](float& s,float t,float k){ s+=(t-s)*k; };
  auto c01=[](float x){ return x<0?0.f:x>.9995f?.9995f:x; };   // the lookup tables have no headroom at exactly 1
  float k=blk_==0?1.f:ps.strum?.6f:.12f;
  sm(patch_.structure,c01(pm_[pStructure]+sDrunkS_)*.9995f,k); sm(patch_.brightness,c01(pm_[pBright]+sDrunkB_)*(1-.5f*pm_[pStoned]),k);
  sm(patch_.damping,c01(pm_[pDamping]+(1-pm_[pDamping])*.3f*pm_[pStoned]),k); sm(patch_.position,c01(pm_[pPosition]+sDrunkP_),k);
  // stoned: every note starts in tune, sinks while it rings and comes back up (it is darker and lets go later, too, see above)
  if(const float st=pm_[pStoned]; st>0){ stAge_=min(99.f,stAge_+1/2000.f); stWow_+=.35f/2000; if(stWow_>=1) stWow_-=1; }
  ps.tonic=tuneNote(pm_[pTune]); ps.note=note_+pitchDrunk_+stepTune_; ps.fm=(pm_[pBend]-.5f)*4;
  if(wide_) ps.tonic=min(108-ps.note,max(-ps.note,ps.tonic));   // a long sweep stops at the end instead of jumping back an octave
  if(const float st=pm_[pStoned]; st>0) ps.fm=max(-3.f,ps.fm-st*(2.4f*(expf(-stAge_/5)-expf(-stAge_/.7f))+.12f*(1-cosf(6.2831853f*stWow_))));
  if(detune!=0) ps.fm=min(4.f,max(-4.f,ps.fm+detune));
  float top=ps.tonic+ps.note; while(top>108){ ps.note-=12; top-=12; } while(top<0){ ps.note+=12; top+=12; }
  float ch=patch_.structure*(rings::kNumChords-1); chord_=min(10,max(0,(int)(ch+(ch>chord_?-.1f:.1f)+.5f))); ps.chord=chord_;
  shownNote.store(top,memory_order_relaxed);
  part_.Process(ps,patch_,in,out,aux,24);
  bool bad=false; uint32_t sp=scopePos.load(memory_order_relaxed); float pk=0;
  for(int i=0;i<24;i++) if(!isfinite(out[i])||!isfinite(aux[i])) bad=true;
  if(bad){ memset(reverb_,0,sizeof reverb_); part_.Init(reverb_); model_=poly_=-1; fade_=0; memset(out,0,sizeof out); memset(aux,0,sizeof aux); }
  static const float mk[6]={1.4f,1.f,1.6f,1.f,1.5f,1.8f};       // even out the loudness of the models
  static const float ms[6]={1.f,.92f,1.05f,1.f,1.0f,1.0f};       // struck strings are quieter than bars and FM
  float mkg=model_<0?1.f:mk[model_]*(synth_&&pluckSrc?ms[model_]:1.f);
  for(int i=0;i<24;i++){ float g=fade_*mkg, l=out[i]*g, r=aux[i]*g; int64_t q=(blk_*24+i)&M;
    // polyphonic: voices alternate between the outputs; narrow them a little so nothing sits hard on one side
    if(poly_>1){ float a=l,b=r; l=a*.85f+b*.4f; r=b*.85f+a*.4f; }
    drv_+=(pm_[pDrive]-drv_)*.004f;
    if(drv_!=0){ float g=1.5f+30.f*drv_*drv_, b=.35f*drv_, mk2=.4f/(tanhf(g*.4f)), k2=min(1.f,drv_*6.f), a=saturate(0,l,g,b)*mk2, c=saturate(1,r,g,b)*mk2; l+=(a-l)*k2; r+=(c-r)*k2; }
    // safety: untouched up to full scale, then bends softly and never passes 1.8
    { auto sf=[](float x){ float a=fabsf(x); return a<=1?x:copysignf(1+.8f*tanhf((a-1)/.8f),x); }; l=sf(l); r=sf(r); }
    if(pm_[pSpaced]>0||eOn_) echo(l,r,pm_[pSpaced]);
    wetL_[q]=l; wetR_[q]=r; float s=(l+r)*.5f; if(fabsf(l-r)*.5f>fabsf(s)) s=(l-r)*.5f; 
    scope[sp++&(kScope-1)].store(s,memory_order_relaxed); pk=max(pk,max(fabsf(l),fabsf(r))); }
  scopePos.store(sp,memory_order_release);
  lvl_=max(pk,lvl_*.994f); level.store(lvl_,memory_order_relaxed);
  blk_++;
}

// Spaced out: echoes on dotted eighths of the song. They swap sides, and part of each repeat comes back an octave higher.
void Engine::echo(float& l,float& r,float want){
  if(!eOn_){ eOn_=true; memset(eL_,0,sizeof eL_); memset(eR_,0,sizeof eR_); memset(eA_,0,sizeof eA_); eLp_[0]=eLp_[1]=eHp_[0]=eHp_[1]=0; eD_=0; sp_=0; }
  double sec=.75*60/max(20.,bpm_); while(sec>1.4) sec*=.5; const float D=(float)(sec*48000); eD_=eD_==0?D:eD_+(D-eD_)*.0002f;
  sp_+=(want-sp_)*.002f; if(want<=0&&sp_<1e-4f){ eOn_=false; return; }
  const int M2=kEcho-1; const float W=3600; eWin_+=1/W; if(eWin_>=1) eWin_-=1;
  float* e[2]={eL_,eR_}; float out[2]; auto rd=[&](const float* b,float d){ const int i=(int)d; const float f=d-i; const float x=b[(eP_-i)&M2], y=b[(eP_-i-1)&M2]; return x+(y-x)*f; };
  for(int c=0;c<2;c++){ float up=0; for(int h=0;h<2;h++){ float p=eWin_+h*.5f; if(p>=1) p-=1; up+=rd(e[c],eD_+W*(1-p))*sinf(3.1415927f*p); }                    // two heads at double speed: one octave up
    out[c]=.62f*rd(e[c],eD_)+.42f*up; }
  const float fb=.45f+.4f*sp_, in=(l+r)*.5f; static const int len[2]={331,487};
  for(int c=0;c<2;c++){ float x=fb*out[1-c]+(c==0?in:0); eLp_[c]+=(x-eLp_[c])*.42f; eHp_[c]+=(eLp_[c]-eHp_[c])*.018f; x=eLp_[c]-eHp_[c]; float& a=eA_[c][eP_%len[c]]; const float y=a-.5f*x; a=x+.5f*y; x=y; if(!isfinite(x)) x=a=eLp_[c]=eHp_[c]=0; e[c][(eP_+1)&M2]=min(2.f,max(-2.f,x)); }
  eP_=(eP_+1)&M2; l+=out[0]*sp_; r+=out[1]*sp_; }

// Called per sample with the dry signal and the mix before LEVEL. Ear weighting: less bass, a little more treble.
void Engine::autoGain(float dl,float dr,float ol,float orr){
  float x[4]={dl,dr,ol,orr}, e[2]={0,0}; for(int k=0;k<4;k++){ float a=x[k]-(agF_[k][0]+=(x[k]-agF_[k][0])*agC_[0]), b=a-(agF_[k][1]+=(a-agF_[k][1])*agC_[1]); a+=.58f*b; e[k>>1]+=a*a; }
  agAi_+=e[0]; agAo_+=e[1]; agPk_=max(agPk_,max(fabsf(ol),fabsf(orr)));
  if(++agN_<64) return; const float T=(float)(64/sr_), ei=agAi_/64, eo=agAo_/64; agN_=0; agAi_=agAo_=0;
  // a turned knob or another preset: listen afresh, quickly at first
  float mv=0; for(int i=0;i<=pDrive;i++) if(i!=pPluck){ mv+=fabsf(p_[i]-agLast_[i]); agLast_[i]=p_[i]; } if(mv>.02f) agAge_=min(agAge_,.12);
  // the gate: 150 ms after the input falls 30 dB below its own level nothing moves any more
  agRef_=max(ei,agRef_*expf(-T/6)); if(ei>1e-7f&&ei>agRef_*1e-3f) agGate_=.15f; else agGate_-=T;
  if(agGate_>0){ agAge_+=T; const float a=1-expf(-T/(float)min(4.,max(.08,agAge_))); agIn_+=(ei-agIn_)*a; agOut_+=(eo-agOut_)*a; agPk_*=expf(-T/3);
    if(agAge_>.04&&agIn_>1e-9f) agT_=min(4.f,max(.1f,sqrtf(agIn_/max(agOut_,1e-12f)))); if(agT_>1) agT_=max(1.f,min(agT_,.9f/max(agPk_,1e-6f))); }
}

void Engine::process(const float* inL,const float* inR,float* oL,float* oR,int n,const float* p,const Transport& t){
  Ftz ftz; p_=p; if(blk_==0){ for(int i=0;i<kNumParams;i++) pm_[i]=p[i]; gt_=powf(10.f,levelDb(p[pLevel])/20.f); } Transport tt=t; 
  float ot=p[pBypass]>=.5f?0.f:1.f, ks=1-expf(-1.f/(float)(sr_*.01));
  float pkL=0,pkR=0; if(mix_<0){ mix_=p[pMix]; gain_=gt_; on_=ot; }
  for(int i=0;i<n;i++){
    if((i&15)==0){ int c=min(16,n-i); autoClock(c,tt); bpm_=tt.bpm; play_=tt.playing; if(play_) ppq_=tt.ppq; tt.ppq+=tt.bpm/60./sr_*c; }
    float l=inL?inL[i]:0, r=inR?inR[i]:l; int64_t w=inPos_&M; inBuf_[w]=(l+r)*.5f; dryL_[w]=l; dryR_[w]=r; 
    while((blk_*24+23)*r_+hwIn_<=(double)inPos_+1e-9) ringsBlock();
    int64_t q=inPos_-latency_; inPos_++;
    float wl=0,wr=0,dl=0,drr=0;
    if(q>=0){ dl=dryL_[q&M]; drr=dryR_[q&M];
      if(native_){ wl=wetL_[q&M]; wr=wetR_[q&M]; }
      else if(!tOut_.empty()){ const Taps& f=tOut_[q%(int64_t)tOut_.size()]; const int64_t b=q*48000/rate_+f.first; wl=fir(wetL_,b,f.h,M); wr=fir(wetR_,b,f.h,M); }
      else { double c=q/r_, sc=min(1.,r_); int64_t a=(int64_t)ceil(c-hwOut_), b=(int64_t)floor(c+hwOut_); if(a<0)a=0;
        for(int64_t k=a;k<=b;k++){ float h=kern.at((k-c)*sc); wl+=wetL_[k&M]*h; wr+=wetR_[k&M]*h; } wl*=(float)sc; wr*=(float)sc; } }
    mix_+=(pm_[pMix]-mix_)*ks; gain_+=(gt_-gain_)*ks; on_+=(ot-on_)*ks;
    if(cg_[0]!=mix_){ cg_[0]=mix_; cg_[1]=sinf(mix_*1.5707963f); cg_[2]=cosf(mix_*1.5707963f); } float gw=cg_[1], gd=cg_[2]; if(synth_) gd=0;
    float byp=synth_?0:1;
    if(!synth_){ const bool ag=p[pAgc]>=.5f&&ot>0; if(ag||ag_!=1.f){ if(ag) autoGain(dl,drr,dl*gd+wl*gw,drr*gd+wr*gw); else { agT_=1; agAge_=0; agIn_=agOut_=0; if(fabsf(ag_-1)<5e-4f){ ag_=1; autoDb=0; } } ag_+=((ag?agT_:1.f)-ag_)*ks*.12f; if(ag_>1){ const float m=max(fabsf(dl*gd+wl*gw),fabsf(drr*gd+wr*gw)); if(m*ag_>.9f){ ag_=max(1.f,.9f/m); agT_=min(agT_,ag_); } }   // lifting never makes new peaks
      if((i&63)==0&&ag_!=1.f) autoDb.store(20*log10f(ag_),memory_order_relaxed); } }
    oL[i]=on_*gain_*ag_*(dl*gd+wl*gw)+(1-on_)*dl*byp; oR[i]=on_*gain_*ag_*(drr*gd+wr*gw)+(1-on_)*drr*byp; pkL=max(pkL,fabsf(oL[i])); pkR=max(pkR,fabsf(oR[i]));
  }
  pkL*=outGain; pkR*=outGain; if(pkL>peak[0].load(memory_order_relaxed)) peak[0].store(pkL,memory_order_relaxed); if(pkR>peak[1].load(memory_order_relaxed)) peak[1].store(pkR,memory_order_relaxed);
}
