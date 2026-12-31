#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include "params.h"
#include "rings/dsp/part.h"
#include "rings/dsp/onset_detector.h"

struct Transport { bool playing=false; double ppq=0, bpm=120; };

class Engine {
 public:
  static const int kScope=4096;
  void prepare(double sampleRate, bool synth);
  void reset();
  float outGain=1;                       // what follows after the engine, for the meter only
  float detune=0;                        // semitones, from the board under the badge (ANALOG and BARN FIND)
  int latency() const { return latency_; }
  void noteOn(float midiNote, float velocity);
  void pluck();
  std::atomic<bool> audition{false};     // the mode was changed by hand: let it be heard
  // p: normalised parameter values. in may be null.
  void process(const float* inL,const float* inR,float* outL,float* outR,int n,const float* p,const Transport& t);

  // for the display, written by the audio thread
  std::atomic<float> scope[kScope]; std::atomic<uint32_t> scopePos{0};
  std::atomic<float> modOut[kMods], modRaw[kMods], modded[kBaseParams], rateMod[kMods], depthMod[kMods];     // modulator values, the parameters after modulation, and how far RATE and DEPTH of a modulator are pushed by others
  std::atomic<float> level{0}, shownNote{48}; std::atomic<bool> keyed{false}; std::atomic<float> autoDb{0}, peak[2]={{0},{0}};   /* output, the display takes it and sets it back to 0 */   /* a MIDI note has set the pitch */ std::atomic<uint32_t> strums{0};
 private:
  void ringsBlock(); void modulate();
  struct Mod{ double ph=0; int64_t cyc=INT64_MIN; float a=0,b=0,env=0,out=0; } mod_[kMods]; float pm_[kNumParams]={0}, stepTune_=0, gt_=1, follow_=0; float offA_=0, offS_=0; bool struck_=false, ringing_=false, wide_=false; double ppq_=0,bpm_=120; bool play_=false;
  void autoClock(int n,const Transport& t);
  void strum(float offset,bool explicitPluck,float vel,bool drunkPitch);
  float rnd(){ seed_=seed_*1664525u+1013904223u; return (seed_>>8)*(1.f/16777216.f); }
  static const int64_t N=1<<14, M=N-1;
  double sr_=48000, r_=1; bool synth_=false; int latency_=24; double hwIn_=0, hwOut_=0; bool native_=true;
  int64_t inPos_=0, blk_=0;                 // host samples received, rings blocks done
  float inBuf_[N], dryL_[N], dryR_[N], wetL_[N], wetR_[N];
  const float* p_=nullptr;
  // sample rates other than 48 kHz: the filters repeat after a few hundred samples, so they are worked out once
  struct Taps{ int first=0; std::vector<float> h; }; std::vector<Taps> tIn_,tOut_; int64_t rate_=0; void makeTaps(); float cg_[3]={-1,0,1};      // gains of wet and dry for the last MIX
  rings::Part part_; rings::OnsetDetector onset_; uint16_t reverb_[32768];
  rings::Patch patch_{}; float sDrunkS_=0,sDrunkB_=0,sDrunkP_=0;
  float gate_=0, inEnv_=0; int inhibit_=0, hitWait_=0;
  struct Ev{ float note,vel; bool midi; }; Ev ev_[32]; int evR_=0, evW_=0;
  float note_=0, pitchDrunk_=0, burstVel_=0; int burst_=0; float pick_[96]={0}, pickGain_=1; float lvl_=0;
  int model_=-1, poly_=-1; float fade_=1; int chord_=0;
  double freePpq_=0; int64_t lastStep_=INT64_MIN; double due_=-1; int lastRate_=0; bool wasPlaying_=false;
  float drv_=0, satX_[2]={0,0}, satF_[2]={0,0}; float saturate(int c,float x,float g,float b);
  // STONED: heavy limbs. SPACED OUT: echoes that climb by octaves (runs at the 48 kHz of the resonator)
  float stAge_=99, stWow_=0; static const int kEcho=1<<17; float eL_[kEcho], eR_[kEcho], eA_[2][512], eLp_[2]={0,0}, eHp_[2]={0,0}, sp_=0, eD_=0, eWin_=0; int eP_=0; bool eOn_=false; void echo(float& l,float& r,float want);
  float mix_=0, gain_=1, on_=1;
  // auto gain: loudness of dry and processed signal, compared only while something comes in
  void autoGain(float dl,float dr,float ol,float orr); float ag_=1, agT_=1, agIn_=0, agOut_=0, agGate_=0, agRef_=0, agPk_=0, agLast_[16]={0}, agF_[4][2]={{0}}, agC_[2]={0}; double agAge_=0; int agN_=0; float agAi_=0, agAo_=0; uint32_t seed_=12345;
};
