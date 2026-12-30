// Nur Windows (oder Wine): oeffnet das Fenster des Plugins wie eine DAW, klickt, tippt und speichert ein Bild. win <CC NOSE-RING.vst3 (die DLL)> <Ordner fuer Bilder>
#define NOMINMAX
#include <windows.h>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>
using namespace Steinberg; using namespace Steinberg::Vst;
DEF_CLASS_IID(FUnknown) DEF_CLASS_IID(IPluginBase) DEF_CLASS_IID(IPluginFactory) DEF_CLASS_IID(IComponent) DEF_CLASS_IID(IAudioProcessor) DEF_CLASS_IID(IEditController) DEF_CLASS_IID(IPlugFrame) DEF_CLASS_IID(IPlugView) DEF_CLASS_IID(IPlugViewContentScaleSupport)
static int bad=0; static int keys=0;
#define CK(x) do{ if(!(x)){ printf("FEHLER Zeile %d: %s\n",__LINE__,#x); bad++; } }while(0)
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM a,LPARAM b){ if(m==WM_KEYDOWN&&a==VK_SPACE) keys++; return DefWindowProcW(h,m,a,b); }
struct Frame:IPlugFrame{ HWND w; int n=0; tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;} tresult PLUGIN_API resizeView(IPlugView* v,ViewRect* r)override{ n++; SetWindowPos(w,0,0,0,r->getWidth(),r->getHeight(),SWP_NOMOVE|SWP_NOZORDER); v->onSize(r); return kResultTrue; } };
static void warten(int ms){ const DWORD e=GetTickCount()+ms; MSG m; while((int)(e-GetTickCount())>0){ while((int)(e-GetTickCount())>0&&PeekMessageW(&m,0,0,0,PM_REMOVE)){ TranslateMessage(&m); DispatchMessageW(&m); } Sleep(5); } }
static void bild(HWND h,const std::string& f){ RECT r; GetClientRect(h,&r); const int w=r.right,ht=r.bottom; HDC d=GetDC(h),c=CreateCompatibleDC(d); HBITMAP b=CreateCompatibleBitmap(d,w,ht); SelectObject(c,b); BitBlt(c,0,0,w,ht,d,0,0,SRCCOPY); BITMAPINFO i{}; i.bmiHeader.biSize=40; i.bmiHeader.biWidth=w; i.bmiHeader.biHeight=-ht; i.bmiHeader.biPlanes=1; i.bmiHeader.biBitCount=32; std::vector<char> p((size_t)w*ht*4); GetDIBits(c,b,0,ht,p.data(),&i,0); FILE* q=fopen(f.c_str(),"wb"); if(q){ fprintf(q,"P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n",w,ht); for(size_t k=0;k<p.size();k+=4){ std::swap(p[k],p[k+2]); p[k+3]=(char)255; } fwrite(p.data(),1,p.size(),q); fclose(q); } DeleteObject(b); DeleteDC(c); ReleaseDC(h,d); }
int main(int n,char** a){ if(n<3) return 2; setbuf(stdout,0); HMODULE h=LoadLibraryA(a[1]); if(!h){ printf("laedt nicht: %lu\n",GetLastError()); return 1; } auto* f=((IPluginFactory*(PLUGIN_API*)())(void*)GetProcAddress(h,"GetPluginFactory"))(); CK(f->countClasses()==2); WNDCLASSW k{}; k.lpfnWndProc=wp; k.lpszClassName=L"nrtest"; k.hInstance=GetModuleHandleW(0); RegisterClassW(&k);
  for(int s=0;s<2;s++) for(double px:{1.,1.5}){ PClassInfo ci; f->getClassInfo(s,&ci); printf("%s %.1f\n",ci.name,px); IComponent* c=0; CK(f->createInstance(ci.cid,IComponent::iid,(void**)&c)==kResultOk); if(!c) return 1; c->initialize(0); IEditController* e=0; c->queryInterface(IEditController::iid,(void**)&e); IPlugView* v=e->createView(ViewType::kEditor); CK(v&&v->isPlatformTypeSupported(kPlatformTypeHWND)==kResultTrue); IPlugViewContentScaleSupport* sc=0; CK(v->queryInterface(IPlugViewContentScaleSupport::iid,(void**)&sc)==kResultOk); if(sc){ sc->setContentScaleFactor((float)px); sc->release(); }
    ViewRect r; v->getSize(&r); CK(abs(r.getWidth()-(int)lround(960*.9*px))<=1); HWND w=CreateWindowExW(0,L"nrtest",L"",WS_POPUP|WS_VISIBLE,0,0,r.getWidth(),r.getHeight(),0,0,k.hInstance,0); Frame fr; fr.w=w; v->setFrame(&fr); CK(v->attached(w,kPlatformTypeHWND)==kResultOk); warten(400); HWND p=GetWindow(w,GW_CHILD); CK(p!=0); const double z=.9*px; auto L=[&](double x,double y){ return MAKELPARAM((int)(x*z),(int)(y*z)); }; auto klick=[&](double x,double y){ SendMessageW(p,WM_LBUTTONDOWN,1,L(x,y)); SendMessageW(p,WM_LBUTTONUP,0,L(x,y)); warten(60); }; auto taste=[&](int t){ SendMessageW(p,WM_KEYDOWN,t,0); SendMessageW(p,WM_KEYUP,t,0); warten(30); };
    // ziehen, Pfeiltasten, Leertaste geht an die DAW
    const double b0=e->getParamNormalized(3); SendMessageW(p,WM_LBUTTONDOWN,1,L(328,456)); SendMessageW(p,WM_MOUSEMOVE,1,L(328,430)); SendMessageW(p,WM_LBUTTONUP,0,L(328,430)); CK(e->getParamNormalized(3)>b0+.05); const double b1=e->getParamNormalized(3); taste(VK_UP); CK(e->getParamNormalized(3)>b1); keys=0; taste(VK_SPACE); warten(60); CK(keys==1);
    warten(500); klick(40+740,130+16); warten(60); CK(e->getParamNormalized(3)!=b1); warten(1200); bild(p,std::string(a[2])+(s?"/synth":"/fx")+(px>1?"15":"1")+".pam");
    // speichern unter einem Namen mit Umlaut, dann ist er in der Liste und laesst sich loeschen
    if(px==1){ klick(40+278,130+16); HWND t=GetWindow(p,GW_CHILD); CK(t!=0); if(t){ SetWindowTextW(t,L"K\u00fch Test"); warten(200); bild(w,std::string(a[2])+(s?"/synth":"/fx")+"_save.pam"); SendMessageW(t,WM_KEYDOWN,VK_RETURN,0); warten(200); CK(GetWindow(p,GW_CHILD)==0); } wchar_t ad[512]; GetEnvironmentVariableW(L"APPDATA",ad,512); const std::wstring g=std::wstring(ad)+L"\\COPYCOW\\NOSE RING\\K\u00fch Test.nosering"; CK(GetFileAttributesW(g.c_str())!=INVALID_FILE_ATTRIBUTES); DeleteFileW(g.c_str()); }
    // Schublade auf, Fenster wird breiter
    klick(900,787); warten(500); GetClientRect(p,(RECT*)&r); v->getSize(&r); CK(fr.n==1&&r.getWidth()>r.getHeight()*1.6); bild(p,std::string(a[2])+(s?"/synth":"/fx")+(px>1?"15":"1")+"_mod.pam"); RECT q; GetClientRect(p,&q); CK(q.right==r.getWidth()&&q.bottom==r.getHeight()); ViewRect big(0,0,r.getWidth()*8/10,r.getHeight()*8/10); v->checkSizeConstraint(&big); v->onSize(&big); warten(100); GetClientRect(p,&q); CK(q.right==big.getWidth());
    v->removed(); CK(GetWindow(w,GW_CHILD)==0); v->setFrame(0); v->release(); DestroyWindow(w); e->release(); c->terminate(); c->release(); }
  puts(bad?"WINDOWS FEHLER":"windows ok"); return bad!=0; }
