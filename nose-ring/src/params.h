#pragma once
// Parameter ids are stored in projects: never renumber.
enum Param { pMode, pTune, pStructure, pBright, pDamping, pPosition, pMix, pSource, pPluck,
             pPoly, pAuto, pDrunk, pDrive, pLevel, pBypass, pBend,
             pMod, /* kMods modulators, kModStride ids each: Shape, Rate, Depth, Target, Sync */ pCell = pMod + 40, /* extra targets: one amount per modulator and target */ pOn = pCell + 88, /* one on/off switch per modulator, since 1.6 */ pMidi = pOn + 8, /* effect: do MIDI notes strike, or only tune? since 1.9 */ pRange, /* how far a modulator reaches: 100 to 400 %, since 1.10 */ pAgc = pRange + 8, /* effect: keeps the loudness of the input, since 1.12 */ pStoned, pSpaced, /* since 1.13 */ kNumParams };
enum { kMods = 8, kNumTargets = 11 };
enum { mShape, mRate, mDepth, mTarget, mSync, kModStride, mOn, mRange };
inline int modId(int slot,int what){ return pMod+slot*kModStride+what; }
struct ParamInfo { const char* name; const char* unit; int steps; float defFx, defSynth; };
inline const ParamInfo kParams[kNumParams] = {
  {"Mode","",5,0.f,0.f}, {"Tune","",0,0.5f,0.5f},
  {"Structure","%",0,.25f,.25f}, {"Bright","%",0,.5f,.5f},
  {"Damping","%",0,.6f,.6f}, {"Position","%",0,.3f,.3f},
  {"Mix","%",0,.5f,1.f}, {"Source","",1,0.f,1.f}, {"Pluck","",1,0.f,0.f},
  {"Poly","",3,0.f,1.f}, {"Auto","",8,0.f,0.f}, {"Drunk","%",0,0.f,0.f},
  {"Drive","%",0,0.f,0.f}, {"Level","dB",0,24.f/36.f,24.f/36.f},
  {"Bypass","",1,0.f,0.f}, {"Pitch Bend","",0,.5f,.5f},
  {"Mod 1 Shape","",9,0/9.f,0/9.f}, {"Mod 1 Rate","",0,0.5f,0.5f}, {"Mod 1 Depth","%",0,.5f,.5f}, {"Mod 1 Target","",10,0/10.f,0/10.f}, {"Mod 1 Sync","",1,1.f,1.f},
  {"Mod 2 Shape","",9,6/9.f,6/9.f}, {"Mod 2 Rate","",0,0.4f,0.4f}, {"Mod 2 Depth","%",0,.5f,.5f}, {"Mod 2 Target","",10,3/10.f,3/10.f}, {"Mod 2 Sync","",1,1.f,1.f},
  {"Mod 3 Shape","",9,8/9.f,8/9.f}, {"Mod 3 Rate","",0,0.66f,0.66f}, {"Mod 3 Depth","%",0,.5f,.5f}, {"Mod 3 Target","",10,1/10.f,1/10.f}, {"Mod 3 Sync","",1,1.f,1.f},
  {"Mod 4 Shape","",9,5/9.f,5/9.f}, {"Mod 4 Rate","",0,0.66f,0.66f}, {"Mod 4 Depth","%",0,.5f,.5f}, {"Mod 4 Target","",10,4/10.f,4/10.f}, {"Mod 4 Sync","",1,1.f,1.f},
  {"Mod 5 Shape","",9,6/9.f,6/9.f}, {"Mod 5 Rate","",0,0.4f,0.4f}, {"Mod 5 Depth","%",0,.5f,.5f}, {"Mod 5 Target","",10,2/10.f,2/10.f}, {"Mod 5 Sync","",1,1.f,1.f},
  {"Mod 6 Shape","",9,0/9.f,0/9.f}, {"Mod 6 Rate","",0,0.6f,0.6f}, {"Mod 6 Depth","%",0,.5f,.5f}, {"Mod 6 Target","",10,5/10.f,5/10.f}, {"Mod 6 Sync","",1,1.f,1.f},
  {"Mod 7 Shape","",9,8/9.f,8/9.f}, {"Mod 7 Rate","",0,0.5f,0.5f}, {"Mod 7 Depth","%",0,.5f,.5f}, {"Mod 7 Target","",10,6/10.f,6/10.f}, {"Mod 7 Sync","",1,1.f,1.f},
  {"Mod 8 Shape","",9,9/9.f,9/9.f}, {"Mod 8 Rate","",0,0.5f,0.5f}, {"Mod 8 Depth","%",0,.5f,.5f}, {"Mod 8 Target","",10,7/10.f,7/10.f}, {"Mod 8 Sync","",1,1.f,1.f},
  {"Mod 1 > Structure","%",0,.5f,.5f}, {"Mod 1 > Bright","%",0,.5f,.5f}, {"Mod 1 > Damping","%",0,.5f,.5f}, {"Mod 1 > Position","%",0,.5f,.5f}, {"Mod 1 > Tune","%",0,.5f,.5f}, {"Mod 1 > Mix","%",0,.5f,.5f}, {"Mod 1 > Drive","%",0,.5f,.5f}, {"Mod 1 > Drunk","%",0,.5f,.5f}, {"Mod 1 > Level","%",0,.5f,.5f}, {"Mod 1 > Next Rate","%",0,.5f,.5f}, {"Mod 1 > Next Depth","%",0,.5f,.5f},
  {"Mod 2 > Structure","%",0,.5f,.5f}, {"Mod 2 > Bright","%",0,.5f,.5f}, {"Mod 2 > Damping","%",0,.5f,.5f}, {"Mod 2 > Position","%",0,.5f,.5f}, {"Mod 2 > Tune","%",0,.5f,.5f}, {"Mod 2 > Mix","%",0,.5f,.5f}, {"Mod 2 > Drive","%",0,.5f,.5f}, {"Mod 2 > Drunk","%",0,.5f,.5f}, {"Mod 2 > Level","%",0,.5f,.5f}, {"Mod 2 > Next Rate","%",0,.5f,.5f}, {"Mod 2 > Next Depth","%",0,.5f,.5f},
  {"Mod 3 > Structure","%",0,.5f,.5f}, {"Mod 3 > Bright","%",0,.5f,.5f}, {"Mod 3 > Damping","%",0,.5f,.5f}, {"Mod 3 > Position","%",0,.5f,.5f}, {"Mod 3 > Tune","%",0,.5f,.5f}, {"Mod 3 > Mix","%",0,.5f,.5f}, {"Mod 3 > Drive","%",0,.5f,.5f}, {"Mod 3 > Drunk","%",0,.5f,.5f}, {"Mod 3 > Level","%",0,.5f,.5f}, {"Mod 3 > Next Rate","%",0,.5f,.5f}, {"Mod 3 > Next Depth","%",0,.5f,.5f},
  {"Mod 4 > Structure","%",0,.5f,.5f}, {"Mod 4 > Bright","%",0,.5f,.5f}, {"Mod 4 > Damping","%",0,.5f,.5f}, {"Mod 4 > Position","%",0,.5f,.5f}, {"Mod 4 > Tune","%",0,.5f,.5f}, {"Mod 4 > Mix","%",0,.5f,.5f}, {"Mod 4 > Drive","%",0,.5f,.5f}, {"Mod 4 > Drunk","%",0,.5f,.5f}, {"Mod 4 > Level","%",0,.5f,.5f}, {"Mod 4 > Next Rate","%",0,.5f,.5f}, {"Mod 4 > Next Depth","%",0,.5f,.5f},
  {"Mod 5 > Structure","%",0,.5f,.5f}, {"Mod 5 > Bright","%",0,.5f,.5f}, {"Mod 5 > Damping","%",0,.5f,.5f}, {"Mod 5 > Position","%",0,.5f,.5f}, {"Mod 5 > Tune","%",0,.5f,.5f}, {"Mod 5 > Mix","%",0,.5f,.5f}, {"Mod 5 > Drive","%",0,.5f,.5f}, {"Mod 5 > Drunk","%",0,.5f,.5f}, {"Mod 5 > Level","%",0,.5f,.5f}, {"Mod 5 > Next Rate","%",0,.5f,.5f}, {"Mod 5 > Next Depth","%",0,.5f,.5f},
  {"Mod 6 > Structure","%",0,.5f,.5f}, {"Mod 6 > Bright","%",0,.5f,.5f}, {"Mod 6 > Damping","%",0,.5f,.5f}, {"Mod 6 > Position","%",0,.5f,.5f}, {"Mod 6 > Tune","%",0,.5f,.5f}, {"Mod 6 > Mix","%",0,.5f,.5f}, {"Mod 6 > Drive","%",0,.5f,.5f}, {"Mod 6 > Drunk","%",0,.5f,.5f}, {"Mod 6 > Level","%",0,.5f,.5f}, {"Mod 6 > Next Rate","%",0,.5f,.5f}, {"Mod 6 > Next Depth","%",0,.5f,.5f},
  {"Mod 7 > Structure","%",0,.5f,.5f}, {"Mod 7 > Bright","%",0,.5f,.5f}, {"Mod 7 > Damping","%",0,.5f,.5f}, {"Mod 7 > Position","%",0,.5f,.5f}, {"Mod 7 > Tune","%",0,.5f,.5f}, {"Mod 7 > Mix","%",0,.5f,.5f}, {"Mod 7 > Drive","%",0,.5f,.5f}, {"Mod 7 > Drunk","%",0,.5f,.5f}, {"Mod 7 > Level","%",0,.5f,.5f}, {"Mod 7 > Next Rate","%",0,.5f,.5f}, {"Mod 7 > Next Depth","%",0,.5f,.5f},
  {"Mod 8 > Structure","%",0,.5f,.5f}, {"Mod 8 > Bright","%",0,.5f,.5f}, {"Mod 8 > Damping","%",0,.5f,.5f}, {"Mod 8 > Position","%",0,.5f,.5f}, {"Mod 8 > Tune","%",0,.5f,.5f}, {"Mod 8 > Mix","%",0,.5f,.5f}, {"Mod 8 > Drive","%",0,.5f,.5f}, {"Mod 8 > Drunk","%",0,.5f,.5f}, {"Mod 8 > Level","%",0,.5f,.5f}, {"Mod 8 > Next Rate","%",0,.5f,.5f}, {"Mod 8 > Next Depth","%",0,.5f,.5f},
  {"Mod 1 On","",1,1.f,1.f}, {"Mod 2 On","",1,1.f,1.f}, {"Mod 3 On","",1,1.f,1.f}, {"Mod 4 On","",1,1.f,1.f}, {"Mod 5 On","",1,1.f,1.f}, {"Mod 6 On","",1,1.f,1.f}, {"Mod 7 On","",1,1.f,1.f}, {"Mod 8 On","",1,1.f,1.f},
  {"MIDI Note","",1,1.f,1.f},
  {"Mod 1 Range","",3,0.f,0.f}, {"Mod 2 Range","",3,0.f,0.f}, {"Mod 3 Range","",3,0.f,0.f}, {"Mod 4 Range","",3,0.f,0.f}, {"Mod 5 Range","",3,0.f,0.f}, {"Mod 6 Range","",3,0.f,0.f}, {"Mod 7 Range","",3,0.f,0.f}, {"Mod 8 Range","",3,0.f,0.f},
  {"Auto Gain","",1,1.f,0.f}, {"Stoned","%",0,0.f,0.f}, {"Spaced Out","%",0,0.f,0.f} };
enum ModShape { sSine, sTri, sUp, sDown, sSquare, sRandom, sWander, sFollow, sHit, sDice };
inline const char* const kShapes[10] = {"SINE","TRIANGLE","SAW UP","SAW DOWN","SQUARE","RANDOM","WANDER","FOLLOW","HIT","DICE"};
enum ModTarget { tStructure, tBright, tDamping, tPosition, tTune, tMix, tDrive, tDrunk, tLevel, tNextRate, tNextDepth };
inline const char* const kTargets[11] = {"STRUCTURE","BRIGHT","DAMPING","POSITION","TUNE","MIX","DRIVE","DRUNK","LEVEL","NEXT RATE","NEXT DEPTH"};
inline const int kTargetParam[11] = {pStructure,pBright,pDamping,pPosition,pTune,pMix,pDrive,pDrunk,pLevel,-1,-1};
inline const char* const kModNote[16] = {"8 BARS","4 BARS","2 BARS","1/1","1/2D","1/2","1/4D","1/2T","1/4","1/8D","1/4T","1/8","1/8T","1/16","1/16T","1/32"};
inline const double kModBeats[16] = {32,16,8,4,3,2,1.5,4./3,1,.75,2./3,.5,1./3,.25,1./6,.125};
inline int modNote(float n){ int i=(int)(n*15+.5f); return i<0?0:i>15?15:i; }
inline double modHz(float n){ return .02*__builtin_pow(2000.,n); }   // 0.02 to 40 Hz
inline const char* const kModes[6] = {"MODAL","SYMPATHY","STRING","FM","CHORDS","STRING+VERB"};
inline const char* const kAuto[9] = {"OFF","1/1","1/2","1/4","1/8","1/8T","1/16","1/16T","1/32"};
inline const double kAutoBeats[9] = {0,4,2,1,.5,1./3,.25,1./6,.125};
inline int stepOf(int id, float n){ int s=kParams[id].steps; int v=(int)(n*s+.5f); return v<0?0:v>s?s:v; }
inline float tuneNote(float n){ return 12.f + n*72.f; }     // default 0.5 = 48 (C2, Ableton: C1)
inline float levelDb(float n){ return n<=0.f ? -120.f : -24.f + n*36.f; }
void formatParam(int id, float norm, char* out, int size);
void formatModRate(float rate,bool sync,int shape,char* out,int size);
// Version 1.2 had four modulators and number 4 fed number 1 through NEXT. Now 8 does.
inline void upgradeFourMods(float* v){ if(stepOf(modId(3,mTarget),v[modId(3,mTarget)])<tNextRate) return; for(int k=0;k<kModStride;k++) v[modId(7,k)]=v[modId(3,k)]; v[modId(3,mDepth)]=.5f; }
inline int cellId(int slot,int target){ return pCell+slot*kNumTargets+target; }
inline int onId(int slot){ return pOn+slot; }
inline int rangeId(int slot){ return pRange+slot; }
inline int modWhat(int id){ return id>=pRange?mRange:id>=pOn?mOn:id>=pCell?mDepth:(id-pMod)%kModStride; }
