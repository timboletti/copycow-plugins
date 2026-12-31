#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "engine.h"
#include "presets.h"
#include "history.h"
#include "hoodsound.h"
struct NativeUi { virtual ~NativeUi(){} virtual void openText(float x,float y,float w,float h,const char* t)=0; virtual std::string text()=0; virtual void closeText()=0; virtual void showFolder(const char* path)=0; virtual float screenWidth(){ return 0; } virtual void focus(bool){} };
inline const char* const kLooks[3]={"METAL","WOOD","COWHIDE"};   // stored by number, append only
// Platform independent editor: owns pixels, gets mouse events, talks to the plugin through Host.
struct EditorHost { virtual ~EditorHost(){} virtual float get(int id)=0; virtual void begin(int id)=0; virtual void set(int id,float v)=0; virtual void end(int id)=0;
  virtual Engine& engine()=0; virtual bool synth()=0; virtual char* presetName()=0; virtual bool& modOpen()=0; virtual float& uiScale()=0; virtual int& housing()=0; virtual bool& bull(){ static bool b=true; return b; }
  copycow::HoodState hood; History<EditorHost> history; float ref[kNumParams]={0}; std::atomic<float> trim{0};      // trim: dB, came with the preset, heard in the synth only. Board under the badge, UNDO, and the preset as it was loaded (for the star)
  Extra extra(){ Extra e; memcpy(e.name,presetName(),32); e.name[31]=0; memcpy(e.ref,ref,sizeof ref); e.hood=hood.mode; e.noise=hood.noise; e.trim=trim; return e; }
  void setExtra(const Extra& e){ memcpy(presetName(),e.name,32); memcpy(ref,e.ref,sizeof ref); trim=e.trim; if(e.hood!=hood.mode||e.noise!=hood.noise){ hood.mode=e.hood; hood.noise=e.noise; extraChanged(); } }
  virtual void extraChanged(){} };      // something outside the parameters changed: the project is no longer saved
#include <functional>
struct Layer { int x,y,w,h; std::vector<uint32_t> px; bool dirty=true, hidden=false, moved=false; };   // points; pixels are 2x
class Editor {
 public:
  static const int W=960,H=816, DX=966, DW=424, WO=DX+DW;   // the drawer opens to the right, 6 further, as high as the device
  static const int LK=3, LD=LK+kOwn, LS=LD+1, LL=LS+1, LR=LL+kMods, LG=LR+2*kMods, LB=LG+2, LH=LB+1, kLayers=LH+1;   // panel, display, meter, knob arcs, drawer panel, drawer display, its leds, its knob arcs, light of PLUCK and RANDOM, board under the badge, hint
  std::function<bool(bool)> resize;                          // asks the host for the wider or narrower window
  explicit Editor(EditorHost* h);
  ~Editor();
  Layer layers[kLayers];                       // panel, display, leds
  void tick(float dt);
  void mouseDown(float x,float y,int clicks,bool fine); void mouseDrag(float x,float y,bool fine); void mouseUp(); void wheel(float x,float y,float d,bool fine);
  void randomize(); bool mapping(){ return map_>=0; } bool open(){ return h_->modOpen(); } void endMap(); void hover(float x,float y); void point(float x,float y,bool inside);   // MAP: pick a target on the device itself
  static const int kHoodSwitch=2000,kHoodNoise=2001; float scale(){ return h_->uiScale(); } bool selected(){ return sel_>=0; } bool arrow(int dir,bool fine);   // arrow keys move the knob that was clicked last, it glows red
  bool onBadge(float x,float y);
  NativeUi* ui=nullptr;
  void submitName();                     // Enter in the name field
 private:
  void press(float x,float y,int clicks,bool fine); void select(int id); void releaseKey(); int sel_=-1,want_=-1,keyId_=-1; float keyT_=0;
  void beg(int id){ h_->history.begin(*h_,id); h_->begin(id); } void fin(int id){ h_->end(id); h_->history.end(*h_,id); } void turn(bool fwd); int turnAt(float x,float y); int over_=-1; void findRef();
  void drawBoard(); void openBoard(bool on); void hoodChanged(const char* what,const std::string& value); void setCircuit(int m); void setNoise(float v); void boardDown(float x,float y,int clicks); void boardDrag(float x,float y,bool fine); std::string boardHint(float x,float y); float hoodT_=0; bool overBadge_=false;
  void clearMod(int s); bool anyMod(int s); std::string moves(int s); void release(int s,int t);
  // hints: what is under the mouse, for how long, and what it says
  std::string hintAt(float x,float y); std::string modHint(float x,float y); void showHint(const std::string& s,float x,float y); void hideHint(); std::string hint_; float hintT_=0, mx_=0,my_=0; bool hintOff_=false;
  float bar_[20]={0}, met_[2]={0,0}, top_[2]={0,0}, topT_[2]={0,0}; void spectrum(Layer& l,bool on,float dt);
  uint32_t *bg2_=nullptr,*on2_=nullptr; int pick_=-1; /* slot*3 + (0 shape | 1 target | 2 note value), -1 closed */ static const int kTrace=96; float trace_[kMods][kTrace]={{0}}, wave_[kMods][kTrace]={{0}}; int tracePos_=0; float led2_[kMods]={0};
  void drawDrawer(); void drawModScreen(); void drawModLed(int s); void drawGrid(); void drawRateArcs(); void setTarget(int s,int t); int mainOf(int s){ return stepOf(modId(s,mTarget),h_->get(modId(s,mTarget))); } float amt(int s,int t); bool active(int s); bool grid_=false, cell_=false, moved_=false; float glow2_[2]={0,0}, autoScale_=0, closedScale_=0; void drawOverlays(); void modDown(float x,float y); void toggleDrawer(); void changeSize(int dir); void diceMods(); void clearMods(); float rnd(){ seed_=seed_*1664525u+1013904223u; return (seed_>>8)/16777216.f; } void put(int id,float v){ beg(id); h_->set(id,v); fin(id); } void pointer(Layer& l,int id,float x,float y,float r);
  enum Page{Main,List,Save}; Page page_=Main; bool mine_=false; int listPage_=0, cat_=0, sure_=-1; std::string msg_, overwrite_; std::vector<Preset> user_; float msgT_=0;
  void screenDown(float x,float y); void load(const Preset& p); void step(int d); void openSave(); void drawPresetPage(); bool edited(); void setName(const std::string& n); void snap(){ for(int i=0;i<kNumParams;i++) h_->ref[i]=h_->get(i); }
  int hit(float x,float y,int* kind); void drawPanel(); void drawGlow(int i); void drawScreen(); void drawLeds(); void touch(int id);
    uint32_t* set_[3][4]={{nullptr}}; uint32_t* tog_[2]={nullptr,nullptr}; int look_=0; void useCase(); void stepCase();
  struct Bull* bull_=nullptr; float played(); float shown(int id);   // value including its modulation
  int map_=-1,hov_=-1; float blink_=0; void startMap(int s); void mapDown(float x,float y,bool add); int mapHit(float x,float y); void redrawMap(); void mapRing(Layer& l,float x,float y,float r,int t,float w); bool modOn(int s){ return h_->get(onId(s))>=.5f; }
  EditorHost* h_; uint32_t *bg_=nullptr,*on_=nullptr; float last_[kNumParams]; int drag_=-1,kind_=0; float acc_=0,ly_=0,lx_=0; uint32_t* pct_=nullptr; void slide(int id,float y); int touched_=-1; float touchT_=0;
  float rndGlow_=0, pluckGlow_=0; uint32_t strums_=0; float shownGlow_[2]={0,0}; uint32_t seed_;
};
