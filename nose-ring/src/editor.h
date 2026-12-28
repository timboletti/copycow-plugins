#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "engine.h"
#include "presets.h"
struct NativeUi { virtual ~NativeUi(){} virtual void openText(float x,float y,float w,float h,const char* t)=0; virtual std::string text()=0; virtual void closeText()=0; virtual void showFolder(const char* path)=0; virtual float screenHeight(){ return 0; } virtual void focus(bool){} };
inline const char* const kLooks[3]={"METAL","WOOD","COWHIDE"};   // stored by number, append only
// Platform independent editor: owns pixels, gets mouse events, talks to the plugin through Host.
struct EditorHost { virtual ~EditorHost(){} virtual float get(int id)=0; virtual void begin(int id)=0; virtual void set(int id,float v)=0; virtual void end(int id)=0;
  virtual Engine& engine()=0; virtual bool synth()=0; virtual char* presetName()=0; virtual bool& modOpen()=0; virtual float& uiScale()=0; virtual int& housing()=0; virtual bool& bull(){ static bool b=true; return b; } };
#include <functional>
struct Layer { int x,y,w,h; std::vector<uint32_t> px; bool dirty=true, hidden=false, moved=false; };   // points; pixels are 2x
class Editor {
 public:
  static const int W=960,H=816, DY=824, DH=376, HO=DY+DH;   // drawer: 376 high, 8 further down
  static const int kLayers=3+9+2+kMods+1;                    // panel, display, meter, 9 knob overlays, drawer panel, drawer display, drawer leds, hint
  std::function<bool(bool)> resize;                          // asks the host for the wider or narrower window
  explicit Editor(EditorHost* h);
  ~Editor();
  Layer layers[kLayers];                       // panel, display, leds
  void tick(float dt);
  void mouseDown(float x,float y,int clicks,bool fine); void mouseDrag(float x,float y,bool fine); void mouseUp(); void wheel(float x,float y,float d,bool fine);
  void randomize(); bool mapping(){ return map_>=0; } void endMap(); void hover(float x,float y); void point(float x,float y,bool inside);   // MAP: pick a target on the device itself
  NativeUi* ui=nullptr;
  void submitName();                     // Enter in the name field
 private:
  // hints: what is under the mouse, for how long, and what it says
  std::string hintAt(float x,float y); std::string modHint(float x,float y); void showHint(const std::string& s,float x,float y); void hideHint(); std::string hint_; float hintT_=0, mx_=0,my_=0; bool hintOff_=false;
  float bar_[20]={0}, met_[2]={0,0}, top_[2]={0,0}, topT_[2]={0,0}; void spectrum(Layer& l,bool on,float dt);
  uint32_t *bg2_=nullptr,*on2_=nullptr; int pick_=-1; /* slot*2 + (0 shape | 1 target), -1 closed */ float trace_[kMods][64]={{0}}; int tracePos_=0; float led2_[kMods]={0};
  void drawDrawer(); void drawModScreen(); void drawModLed(int s); void drawGrid(); float amt(int s,int t); bool active(int s); bool grid_=false, cell_=false, moved_=false; void modButtons(Layer& l); float glow2_[2]={0,0}, autoScale_=0, closedScale_=0; void drawOverlays(); void modDown(float x,float y); void toggleDrawer(); void changeSize(int dir); void diceMods(); void clearMods(); float rnd(){ seed_=seed_*1664525u+1013904223u; return (seed_>>8)/16777216.f; } void put(int id,float v){ h_->begin(id); h_->set(id,v); h_->end(id); } void pointer(Layer& l,int id,float x,float y,float r);
  enum Page{Main,List,Save}; Page page_=Main; bool mine_=false; int listPage_=0, cat_=0, sure_=-1; std::string msg_, overwrite_; std::vector<Preset> user_; float ref_[kNumParams]; float msgT_=0;
  void screenDown(float x,float y); void load(const Preset& p); void step(int d); void openSave(); void drawPresetPage(); bool edited(); void setName(const std::string& n); void snap(){ for(int i=0;i<kNumParams;i++) ref_[i]=h_->get(i); }
  int hit(float x,float y,int* kind); void drawPanel(); void drawScreen(); void drawLeds(); void touch(int id);
    uint32_t* set_[3][4]={{nullptr}}; uint32_t* tog_[2]={nullptr,nullptr}; int look_=0; void useCase(); void stepCase();
  struct Bull* bull_=nullptr; float played(); float shown(int id);   // value including its modulation
  int map_=-1,hov_=-1; float blink_=0; void startMap(int s); void mapDown(float x,float y,bool add); int mapHit(float x,float y); void redrawMap(); void mapRing(Layer& l,float x,float y,float r,int t,float w); bool modOn(int s){ return h_->get(onId(s))>=.5f; }
  EditorHost* h_; uint32_t *bg_=nullptr,*on_=nullptr; float last_[kNumParams]; int drag_=-1,kind_=0; float acc_=0,ly_=0,lx_=0; uint32_t* pct_=nullptr; void slide(int id,float x); int touched_=-1; float touchT_=0;
  float rndGlow_=0, pluckGlow_=0; uint32_t strums_=0; float shownGlow_[2]={0,0}; uint32_t seed_;
};
