// the thinned out list: same values as before for everything that stayed, every preset can be picked, old projects keep their sound
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <cctype>
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[64]={0}; bool o=false; float sc=1; int cs=0;
  float get(int i) override { return v[i]; } void begin(int) override {} void end(int) override {} void set(int i,float x) override { v[i]=x; } Engine& engine() override { return *e; } bool synth() override { return false; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } };
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FAILED line %d: %s\n",__LINE__,#x); bad++; } }while(0)
int main(int c,char** a){ setenv("HOME","/tmp/xhome11",1); auto& F=factoryPresets(); printf("%d Presets:",(int)F.size()); std::set<std::string> nm; std::map<std::string,const Preset*> by; int last=0;
  for(auto& p:F){ std::string s=p.name; for(char& q:s) q=tolower(q); CK(nm.insert(s).second); CK(p.cat>=last&&p.cat<kCats); last=p.cat; by[p.name]=&p; } CK(F[0].name=="Init"); CK(catStart(kCats)==(int)F.size()); for(int k=0;k<kCats;k++){ int n=catStart(k+1)-catStart(k); printf(" %s %d",kCatNames[k],n); CK(n>=5&&n<=35); } puts("");
  if(c>1){ FILE* f=fopen(a[1],"r"); static char l[8192]; int same=0,gone=0; while(fgets(l,8192,f)){ char* t=strtok(l,"\t"); int cat=atoi(t); std::string n=strtok(nullptr,"\t"); auto it=by.find(n); if(it==by.end()){ gone++; continue; } CK(it->second->cat==cat); float w[kNumParams]; for(int i=0;i<kBaseParams;i++) w[i]=kBase[i].defFx; for(int i=0;i<pAgc;i++){ t=strtok(nullptr,"\t"); CK(t); w[i]=atof(t); } convertOld(w); for(int i=0;i<pAgc;i++) CK(std::abs(w[i]-it->second->v[i])<6e-5);   /* names.txt has the numbers of 1.10 */ same++; } fclose(f); printf("unveraendert %d, entfernt %d\n",same,gone); CK(same==(int)F.size()); }
  static Engine e; H h; h.e=&e; for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defFx; e.prepare(48000,false); Editor ed(&h); auto& d=ed.layers[1]; auto cl=[&](float x,float y){ ed.mouseDown(d.x+x,d.y+y,1,false); ed.mouseUp(); };
  cl(100,15); for(int k=0;k<kCats;k++){ cl(10+(k/6)*98,41+(k%6)*25); int n=catStart(k+1)-catStart(k); for(int i=0;i<n;i++){ cl(200+12+(i/7)*(d.w-200-8)/5.f+20,39+(i%7)*21.5f); auto& p=F[catStart(k)+i]; CK(p.name==h.n); for(int q=0;q<kNumParams;q++) if(inPreset(q)) CK(h.v[q]==p.v[q]); } std::string b=h.n; cl(200+12+(n/7)*(d.w-200-8)/5.f+20,39+(n%7)*21.5f); CK(b==h.n); } cl(760,15);
  // the arrows walk through all of them; from a name that is gone they start at the front, and showing it changes nothing
  strcpy(h.n,"Init"); std::set<std::string> seen; for(size_t i=0;i<F.size();i++){ cl(234,15); seen.insert(h.n); } CK(seen.size()==F.size());
  strcpy(h.n,"Sus Cow"); for(int i=0;i<16;i++) h.v[i]=.37f; { Editor e2(&h); for(int i=0;i<5;i++) e2.tick(.03f); for(int i=0;i<16;i++) CK(h.v[i]==.37f); CK(!strcmp(h.n,"Sus Cow")); e2.mouseDown(d.x+234,d.y+15,1,false); e2.mouseUp(); CK(h.n==F[0].name); }
  puts(bad?"PROBLEM":"presets ok"); return bad; }
