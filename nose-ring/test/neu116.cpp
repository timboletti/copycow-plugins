// 1.16: Platine unter der Plakette, UNDO und REDO, Pfeiltasten, MAP in Weiss, X je Modulator, Preset-Pfeile nebeneinander
#include "../src/editor.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
using std::string;
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FEHLER Zeile %d: %s\n",__LINE__,#x); bad++; } }while(0)
struct H : EditorHost { float v[kNumParams]; Engine* e; char n[32]="Milkshake"; bool o=false; float sc=1; int cs=0, open=0, dirt=0; std::set<int> hit; float get(int i) override { return v[i]; } void begin(int) override { open++; } void end(int) override { open--; } void set(int i,float x) override { CK(open>0); hit.insert(i); v[i]=x; } void extraChanged() override { dirt++; } Engine& engine() override { return *e; } bool synth() override { return false; } char* presetName() override { return n; } bool& modOpen() override { return o; } float& uiScale() override { return sc; } int& housing() override { return cs; } };
struct U : NativeUi { bool keys=false; void openText(float,float,float,float,const char*) override {} std::string text() override { return "x"; } void closeText() override {} void showFolder(const char*) override {} void focus(bool b) override { keys=b; } };
int main(){ setenv("HOME","/tmp/nrneu",1); static Engine e; H h; h.e=&e; for(int i=0;i<kNumParams;i++) h.v[i]=kParams[i].defFx; for(auto& p:factoryPresets()) if(p.name=="Milkshake") for(int i=0;i<kNumParams;i++) if(inPreset(i)) h.v[i]=p.v[i]; e.prepare(48000,false);
  { Editor ed(&h); U u; ed.ui=&u; ed.resize=[](bool){ return true; }; auto run=[&](int n){ for(int i=0;i<n;i++) ed.tick(1/30.f); }; auto click=[&](float x,float y,bool s=false){ ed.mouseDown(x,y,1,s); ed.mouseUp(); }; auto undo=[&]{ click(40+740,130+16); }; auto redo=[&]{ click(40+780,130+16); }; auto same=[&](const float* a){ for(int i=0;i<kNumParams;i++) if(fabsf(a[i]-h.v[i])>1e-6f) return false; return true; }; float s0[kNumParams],s1[kNumParams],s2[kNumParams];
    // nichts da
    CK(!h.history.canUndo()); undo(); CK(!h.history.canUndo());
    // ein Preset ist ein Schritt, der Name kommt mit
    memcpy(s0,h.v,sizeof s0); click(40+35,130+16); run(15); CK(strcmp(h.n,"Milkshake")); char n1[32]; strcpy(n1,h.n); memcpy(s1,h.v,sizeof s1); CK(h.history.canUndo()); undo(); CK(same(s0)&&!strcmp(h.n,"Milkshake")&&h.history.canRedo()); redo(); CK(same(s1)&&!strcmp(h.n,n1)); undo(); click(40+16,130+16); run(15); CK(strcmp(h.n,n1)&&!h.history.canRedo()); undo(); CK(same(s0));
    // RANDOM sofort zurueck, ohne zu warten
    click(884,660); memcpy(s2,h.v,sizeof s2); CK(!same(s0)); undo(); CK(same(s0)&&!strcmp(h.n,"Milkshake")); redo(); CK(same(s2)); undo();
    // Regler ziehen: ein Schritt, PLUCK zaehlt nicht, Automation auch nicht
    ed.mouseDown(328,456,1,false); for(int i=0;i<9;i++){ ed.mouseDrag(328,456-i*5,false); run(5); } ed.mouseUp(); run(15); CK(h.v[pBright]!=s0[pBright]); undo(); CK(same(s0)); while(h.history.canUndo()) undo(); click(884,458); run(15); CK(!h.history.canUndo()); h.v[pMix]=.9f; run(20); CK(!h.history.canUndo()); h.v[pMix]=s0[pMix];
    // Pfeiltasten
    CK(!ed.selected()&&!ed.arrow(1,false)); click(198,456); CK(ed.selected()&&u.keys); const float a=h.v[pStructure]; CK(ed.arrow(1,false)&&fabsf(h.v[pStructure]-a-.01f)<.0051f); const float b=h.v[pStructure]; ed.arrow(1,true); CK(fabsf(h.v[pStructure]-b-.001f)<1e-5f); for(int i=0;i<5;i++) ed.arrow(-1,false); CK(h.open==1); run(30); CK(h.open==0); undo(); CK(fabsf(h.v[pStructure]-s0[pStructure])<1e-6f); CK(!ed.selected()&&!u.keys);
    click(80,460); const float t=h.v[pTune]; ed.arrow(1,false); CK(fabsf(h.v[pTune]-t-1/72.f)<1e-5f); click(62,662); ed.arrow(1,false); CK(stepOf(pMode,h.v[pMode])==1); ed.arrow(-1,false); ed.arrow(-1,false); CK(h.v[pMode]==0); click(500,800); CK(!ed.selected()&&!u.keys&&h.open==0); run(30);
    // Platine
    Layer& B=ed.layers[Editor::LB]; CK(B.hidden); ed.point(700,40,true); run(1); CK(B.hidden); run(2); CK(!B.hidden); ed.point(400,40,true); run(2); CK(!B.hidden); run(5); CK(B.hidden);
    ed.point(700,40,true); run(3); auto X=[](float x){ return 690+x*230/457; }; auto Y=[](float y){ return 26+y*66/129; }; const int d0=h.dirt; click(X(274),Y(55)); CK(h.hood.mode==2&&h.dirt>d0); run(15); CK(ed.arrow(-1,false)&&h.hood.mode==1); run(15); ed.mouseDown(X(388),Y(50),1,false); ed.mouseDrag(X(388)+85,Y(50),false); CK(fabsf(h.hood.noise-.5f)<.01f); ed.point(0,0,false); run(20); CK(!B.hidden); ed.mouseUp(); run(20); CK(B.hidden);
    undo(); CK(h.hood.noise==0&&h.hood.mode==1); undo(); CK(h.hood.mode==2); undo(); CK(h.hood.mode==0); redo(); CK(h.hood.mode==2); click(40+35,130+16); click(884,660); run(15); CK(h.hood.mode==2); click(X(388),Y(50)); ed.wheel(X(388),Y(50),20,false); CK(h.hood.noise>0); ed.mouseDown(X(388),Y(50),2,false); ed.mouseUp(); CK(h.hood.noise==0);
    // MAP: Klick auf Weiss gibt frei, X leert nur einen
    ed.point(0,0,false); run(20); for(auto& p:factoryPresets()) if(p.name=="Milkshake") for(int i=0;i<kNumParams;i++) if(inPreset(i)) h.v[i]=p.v[i]; click(900,787); CK(h.o); run(20); const float lx=966+24, ly=74+28; auto amt=[&](int s,int t){ return (stepOf(modId(s,mTarget),h.v[modId(s,mTarget)])==t?h.v[modId(s,mDepth)]*2-1:0)+h.v[cellId(s,t)]*2-1; };
    CK(fabsf(amt(0,tStructure))>.1f&&fabsf(amt(0,tMix))>.1f); click(lx+50,ly+66); CK(ed.mapping()); click(198,456); CK(ed.mapping()&&fabsf(amt(0,tStructure))<1e-4f&&fabsf(amt(0,tMix))>.1f); click(614,660); CK(ed.mapping()&&fabsf(amt(0,tMix))<1e-4f); click(328,456); CK(!ed.mapping()&&fabsf(amt(0,tBright))>.1f);
    CK(fabsf(amt(1,tPosition))>.1f); run(15); click(lx+84,ly+66); CK(fabsf(amt(0,tBright))<1e-4f&&fabsf(amt(1,tPosition))>.1f); undo(); CK(fabsf(amt(0,tBright))>.1f); click(lx+50,ly+66); click(40+500,130+172); CK(ed.mapping()&&fabsf(amt(0,tBright))<1e-4f); ed.endMap();
    // Drehknopf in der Schublade: ein Notenwert je Druck
    click(966+295,145+79); const float r=h.v[modId(1,mRate)]; ed.arrow(1,false); CK(modNote(h.v[modId(1,mRate)])==modNote(r)+1); click(900,787); CK(!h.o&&!ed.selected()); run(30); CK(h.open==0);
    // 1.16.1: die eigene Absenkung kommt mit dem Preset, geht mit UNDO zurueck und bleibt beim Speichern erhalten
    { const float w=h.trim; const string nw=h.n; int k=0; while(strcmp(h.n,"Drunk Harp")&&k++<200) click(40+35,130+16); CK(h.trim==-1.5f); run(15); click(40+35,130+16); run(15); CK(h.trim==0); undo(); CK(!strcmp(h.n,"Drunk Harp")&&h.trim==-1.5f); click(884,660); CK(h.trim==0); undo(); CK(h.trim==-1.5f);
      CK(savePreset("Leise",h.v,h.trim)&&savePreset("Normal",h.v)); int f=0; for(auto& p:userPresets()) f+=(p.name=="Leise"&&p.trim==-1.5f)||(p.name=="Normal"&&p.trim==0); CK(f==2); deletePreset("Leise"); deletePreset("Normal"); h.trim=w; snprintf(h.n,32,"%s",nw.c_str()); }
    // ein geladenes Projekt faengt leer an
    h.history.ready=false; run(1); CK(!h.history.canUndo()&&!h.history.canRedo()); click(198,456); ed.arrow(1,false); }
  CK(h.open==0); puts(bad?"1.16 FEHLER":"1.16 ok"); return bad!=0; }
