#pragma once
// UNDO and REDO, the same behaviour as copycow::History in the other plugins, without JUCE. A preset or RANDOM is one step.
// Counts what is changed on the plugin itself, never automation. Lives as long as the plugin, is not stored in projects. Main thread only.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include "params.h"
struct Extra { char name[32]={0}; float ref[kNumParams]={0}; int hood=0; float noise=0,trim=0;      // what belongs to a step besides the parameters
  bool operator==(const Extra& o) const { return !strcmp(name,o.name)&&hood==o.hood&&noise==o.noise&&trim==o.trim&&!memcmp(ref,o.ref,sizeof ref); } };
template<class Host> class History { public:
  bool ready=false;                                            // false after a project was loaded: starts empty
  void reset(Host& h){ past_.clear(); future_.clear(); pending_.clear(); held_=0; wait_=0; rest_=h.extra(); ready=true; }
  void begin(Host& h,int id){ if(busy_||id==pPluck) return; held_++; const float v=h.get(id); pending_.insert({id,{v,v}}); }
  void end(Host&,int id){ if(busy_||id==pPluck) return; held_=std::max(0,held_-1); wait_=.35f; }
  void poke(){ if(!busy_) wait_=.35f; }
  void tick(Host& h,float dt){ if(wait_>0&&!held_&&(wait_-=dt)<=0) commit(h); }
  void sync(Host& h){ commit(h); rest_=h.extra(); }             // saved under a name: nothing to take back
  bool canUndo() const { return !past_.empty()||!pending_.empty()||wait_>0; }
  bool canRedo() const { return !future_.empty()&&pending_.empty(); }
  void commit(Host& h){ wait_=0; Step s; s.a=rest_; s.b=rest_=h.extra(); for(auto& c:pending_){ c.second.b=h.get(c.first); if(fabsf(c.second.b-c.second.a)>1e-6f) s.v.insert(c); } pending_.clear(); held_=0;
    if(s.v.empty()&&s.a==s.b) return; future_.clear(); past_.push_back(std::move(s)); if(past_.size()>100) past_.pop_front(); }
  std::string undo(Host& h){ commit(h); return move(h,past_,future_,false); }
  std::string redo(Host& h){ commit(h); return move(h,future_,past_,true); }
 private:
  struct Change{ float a,b; }; struct Step{ std::map<int,Change> v; Extra a,b; };
  std::string move(Host& h,std::deque<Step>& from,std::deque<Step>& to,bool fwd){ if(from.empty()) return ""; Step s=std::move(from.back()); from.pop_back(); busy_=true;
    for(auto& c:s.v){ h.begin(c.first); h.set(c.first,fwd?c.second.b:c.second.a); h.end(c.first); } h.setExtra(fwd?s.b:s.a); rest_=h.extra(); busy_=false;
    std::string w=s.v.size()==1?kParams[s.v.begin()->first].name:s.v.empty()?(s.a.hood!=s.b.hood?"Circuit":s.a.noise!=s.b.noise?"Noise":"Preset"):"Whole Sound"; to.push_back(std::move(s)); return w; }
  std::map<int,Change> pending_; std::deque<Step> past_,future_; Extra rest_; int held_=0; float wait_=0; bool busy_=false; };
