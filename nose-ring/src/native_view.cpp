#include "native_view.h"
#include "editor.h"
#include "version.h"
#include <cstring>
#include <cstdio>
#if defined(_WIN32)
#include "native_view_win.h"
#elif !defined(__APPLE__)
bool nativeViewSupported(const char*){ return false; } void* nativeViewCreate(void*,Editor*,int,int,float){ return nullptr; } void nativeViewDestroy(void*){} void nativeViewResize(void*,int,int,float){}
#else
// AppKit through the Objective-C runtime; everything is looked up at run time.
#include <dlfcn.h>
#include "../lampe/lampe.h"
#include <sys/stat.h>
typedef void* id; typedef void* SEL; typedef void* Class; struct P{double x,y;}; struct S{double w,h;}; struct Rc{P o;S s;};
namespace {
template<class T> T sym(const char* n){ return (T)dlsym(RTLD_DEFAULT,n); }
void* msg; Class (*getClass)(const char*); SEL (*sel_)(const char*); Class (*allocPair)(Class,const char*,size_t); void (*regPair)(Class); bool (*addM)(Class,SEL,void*,const char*); bool (*addI)(Class,const char*,size_t,uint8_t,const char*);
void* (*setI)(id,const char*,void*); void* (*getI)(id,const char*,void**); void* (*poolPush)(); void (*poolPop)(void*);
void* (*csCreate)(void*); void* (*csRGB)(); void* (*ctxCreate)(void*,size_t,size_t,size_t,size_t,void*,uint32_t); void* (*ctxImage)(void*); void (*imgRel)(void*); void (*ctxRel)(void*); 
Class viewClass; void* cs;
template<class R=id,class... A> R send(id o,const char* s,A... a){ return ((R(*)(id,SEL,A...))msg)(o,sel_(s),a...); }
struct NV: NativeUi { Editor* ed; id view,timer,sub[Editor::kLayers]; bool hid[Editor::kLayers]; id field=nullptr; void* lamp=nullptr; double s=1,vh=Editor::H; float ft[4]={0}; Rc rect(double x,double y,double w,double h){ return Rc{{x*s,vh-(y+h)*s},{w*s,h*s}}; } void place(); void tips(); LampRect lampRect(double x,double y,double w,double h){ Rc r=rect(x,y,w,h); return {(float)r.o.x,(float)r.o.y,(float)r.s.w,(float)r.s.h}; } float screenWidth() override; void focus(bool on) override;
  void openText(float x,float y,float w,float h,const char* t) override; std::string text() override; void closeText() override; void showFolder(const char* p) override; };
// The update lamp lives in a small library next to the plugin (lampe/). Without it the plugin works as before, just without the lamp.
LampCreate lampCreate; LampLayout lampLayout; LampDestroy lampDestroy; LampMenu lampMenu;
bool lampReady(){ static int ok=-1; if(ok>=0) return ok; ok=0; Dl_info d; if(!dladdr((void*)&lampReady,&d)||!d.dli_fname) return false; std::string p=d.dli_fname; size_t k=p.rfind("/MacOS/"); if(k==std::string::npos) return false; void* h=dlopen((p.substr(0,k)+"/Frameworks/updatelamp.dylib").c_str(),RTLD_NOW|RTLD_LOCAL); if(!h) return false;
  lampCreate=(LampCreate)dlsym(h,"lampCreate"); lampLayout=(LampLayout)dlsym(h,"lampLayout"); lampDestroy=(LampDestroy)dlsym(h,"lampDestroy"); lampMenu=(LampMenu)dlsym(h,"lampMenu"); return ok=lampCreate&&lampLayout&&lampDestroy&&lampMenu; }
NV* self(id v){ void* p=nullptr; getI(v,"nv",&p); return (NV*)p; }
id str(const char* s){ return send(getClass("NSString"),"stringWithUTF8String:",s); }
void upload(NV* n){ id ct=getClass("CATransaction"); send<void>(ct,"begin"); send<void>(ct,"setDisableActions:",(signed char)1);
  for(int i=0;i<Editor::kLayers;i++){ Layer& l=n->ed->layers[i]; if(l.hidden!=n->hid[i]){ n->hid[i]=l.hidden; send<void>(n->sub[i],"setHidden:",(signed char)l.hidden); } if(l.hidden||!l.dirty) continue; l.dirty=false; if(l.moved){ l.moved=false; send<void,Rc>(n->sub[i],"setFrame:",n->rect(l.x,l.y,l.w,l.h)); } void* c=ctxCreate(l.px.data(),l.w*2,l.h*2,8,l.w*8,cs,5/*NoneSkipLast*/); if(!c) continue; void* im=ctxImage(c); send<void>(n->sub[i],"setContents:",(id)im); imgRel(im); ctxRel(c); }
  send<void>(ct,"commit"); }
P pos(id v,id e){ P w=send<P>(e,"locationInWindow"); P p=send<P,P,id>(v,"convertPoint:fromView:",w,nullptr); NV* n=self(v); p.x/=n->s; p.y=(n->vh-p.y)/n->s; return p; }
bool fine(id e){ return send<unsigned long>(e,"modifierFlags")&(1ul<<17); }
id color(double r,double g,double b){ return send(getClass("NSColor"),"colorWithSRGBRed:green:blue:alpha:",r,g,b,1.0); }
id displayFont(double size){ typedef void* (*F1)(void*,const void*,size_t,void*); typedef void* (*F2)(void*); typedef void* (*F3)(void*,double,void*,void*); auto a=sym<F1>("CGDataProviderCreateWithData"); auto b=sym<F2>("CGFontCreateWithDataProvider"); auto c=sym<F3>("CTFontCreateWithGraphicsFont");
  if(a&&b&&c){ size_t n; const void* d=displayFontData(&n); void* p=a(nullptr,d,n,nullptr); void* g=p?b(p):nullptr; void* f=g?c(g,size,nullptr,nullptr):nullptr; if(f) return send(f,"autorelease"); } return send(getClass("NSFont"),"userFixedPitchFontOfSize:",size*.8); }
void NV::openText(float x,float y,float w,float h,const char* t){ closeText(); ft[0]=x;ft[1]=y;ft[2]=w;ft[3]=h; Rc r=rect(x,y,w,h); id f=send<id,Rc>(send(getClass("NSTextField"),"alloc"),"initWithFrame:",r); field=f;
  send<void>(f,"setBezeled:",(signed char)0); send<void>(f,"setBordered:",(signed char)0); send<void>(f,"setEditable:",(signed char)1); send<void>(f,"setSelectable:",(signed char)1); send<void>(f,"setDrawsBackground:",(signed char)1); send<void>(f,"setBackgroundColor:",color(.2,.125,.373)); send<void>(f,"setTextColor:",color(.49,1,.9)); send<void>(f,"setFocusRingType:",(unsigned long)1);
  send<void>(f,"setFont:",displayFont(28*s)); id cell=send(f,"cell"); send<void>(cell,"setUsesSingleLineMode:",(signed char)1); send<void>(cell,"setScrollable:",(signed char)1); send<void>(cell,"setSendsActionOnEndEditing:",(signed char)0);
  id s=str(t); if(s) send<void>(f,"setStringValue:",s); send<void>(f,"setTarget:",view); send<void>(f,"setAction:",sel_("nrText:")); send<void>(view,"addSubview:",f);
  id win=send(view,"window"); if(win){ send<void>(win,"makeKeyWindow"); send<signed char>(win,"makeFirstResponder:",f); } send<void>(f,"selectText:",(id)nullptr); }
float NV::screenWidth(){ id win=send(view,"window"), sc=win?send(win,"screen"):nullptr; if(!sc) return 0; Rc r{};
#if defined(__x86_64__)
  auto st=sym<void(*)(Rc*,id,SEL)>("objc_msgSend_stret"); if(!st) return 0; st(&r,sc,sel_("visibleFrame"));
#else
  r=send<Rc>(sc,"visibleFrame");
#endif
  return (float)r.s.w; }
void NV::tips(){ send<void>(view,"removeAllToolTips"); }
void NV::focus(bool on){ id win=send(view,"window"); if(!win) return; if(on){ send<void>(win,"makeKeyWindow"); send<signed char>(win,"makeFirstResponder:",view); } else if(send(win,"firstResponder")==view) send<signed char>(win,"makeFirstResponder:",(id)nullptr); }
void NV::place(){ tips(); id ct=getClass("CATransaction"); send<void>(ct,"begin"); send<void>(ct,"setDisableActions:",(signed char)1); for(int i=0;i<Editor::kLayers;i++){ Layer& l=ed->layers[i]; send<void,Rc>(sub[i],"setFrame:",rect(l.x,l.y,l.w,l.h)); } send<void>(ct,"commit"); if(field){ send<void,Rc>(field,"setFrame:",rect(ft[0],ft[1],ft[2],ft[3])); send<void>(field,"setFont:",displayFont(28*s)); } if(lamp) lampLayout(lamp,lampRect(690,26,230,66),lampRect(40,130,804,182)); }
std::string NV::text(){ if(!field) return ""; id s=send(field,"stringValue"); const char* c=s?send<const char*>(s,"UTF8String"):nullptr; return c?c:""; }
void NV::closeText(){ if(!field) return; id f=field; field=nullptr; id win=send(view,"window"); if(win) send<signed char>(win,"makeFirstResponder:",(id)nullptr); send<void>(f,"setTarget:",(id)nullptr); send<void>(f,"removeFromSuperview"); send(f,"autorelease"); }
void NV::showFolder(const char* p){ std::string d=p; for(size_t i=1;i<=d.size();i++) if(i==d.size()||d[i]=='/') mkdir(d.substr(0,i).c_str(),0755); id s=str(p); if(!s) return; id u=send(getClass("NSURL"),"fileURLWithPath:",s); send<signed char>(send(getClass("NSWorkspace"),"sharedWorkspace"),"openURL:",u); }
void entered(id v,SEL,id){ if(NV* n=self(v)) n->ed->submitName(); }
signed char yes(id,SEL){ return 1; } signed char yes1(id,SEL,id){ return 1; } signed char no(id,SEL){ return 0; }
// a right click on the badge: the switch for looking up updates
void right(id v,SEL,id e){ if(NV* n=self(v)){ P p=pos(v,e); if(n->lamp&&n->ed->onBadge(p.x,p.y)) lampMenu(n->lamp); } }
void down(id v,SEL s,id e){ if(NV* n=self(v)){ P p=pos(v,e); if(n->lamp&&n->ed->onBadge(p.x,p.y)&&(send<unsigned long>(e,"modifierFlags")&(1ul<<18))){ right(v,s,e); return; } n->ed->mouseDown(p.x,p.y,(int)send<long>(e,"clickCount"),fine(e)); } }
void drag(id v,SEL,id e){ if(NV* n=self(v)){ P p=pos(v,e); n->ed->mouseDrag(p.x,p.y,fine(e)); } }
void up(id v,SEL,id){ if(NV* n=self(v)) n->ed->mouseUp(); }
void whl(id v,SEL,id e){ if(NV* n=self(v)){ P p=pos(v,e); double d=send<double>(e,"scrollingDeltaY"); if(!send<signed char>(e,"hasPreciseScrollingDeltas")) d*=4; n->ed->wheel(p.x,p.y,(float)d,fine(e)); } }
signed char wantsKeys(id v,SEL){ NV* n=self(v); return n&&(n->ed->mapping()||n->ed->selected()); }
void keyd(id v,SEL,id e){ NV* n=self(v); if(n&&n->ed->mapping()&&send<unsigned short>(e,"keyCode")==53){ n->ed->endMap(); return; } if(n){ const int k=send<unsigned short>(e,"keyCode"); const unsigned long m=send<unsigned long>(e,"modifierFlags"); if((k==126||k==125)&&!(m&(7ul<<18))&&n->ed->arrow(k==126?1:-1,m&(1ul<<17))) return; } id nx=send(v,"nextResponder"); if(nx) send<void>(nx,"keyDown:",e); }
// hover hints: only while the mouse rests over this window, no button is down and nothing covers it
void hints(NV* n){ id win=send(n->view,"window"); if(!win||n->field){ n->ed->point(0,0,false); return; } P w=send<P>(win,"mouseLocationOutsideOfEventStream"), p=send<P,P,id>(n->view,"convertPoint:fromView:",w,nullptr); const double x=p.x/n->s,y=(n->vh-p.y)/n->s; bool in=x>=0&&x<(n->ed->open()?Editor::WO:Editor::W)&&y>=0&&y<n->vh/n->s;
  if(in){ id ev=getClass("NSEvent"); in=send<unsigned long>(ev,"pressedMouseButtons")==0; if(in){ P g=send<P>(ev,"mouseLocation"); in=send<long,P,long>(getClass("NSWindow"),"windowNumberAtPoint:belowWindowWithWindowNumber:",g,0)==send<long>(win,"windowNumber"); } } n->ed->point((float)x,(float)y,in); }
void tick(id v,SEL,id){ if(NV* n=self(v)){ if(n->ed->mapping()) if(id win=send(v,"window")){ P w=send<P>(win,"mouseLocationOutsideOfEventStream"), p=send<P,P,id>(v,"convertPoint:fromView:",w,nullptr); n->ed->hover(p.x/n->s,(n->vh-p.y)/n->s); } hints(n); n->ed->tick(1/30.f); upload(n); } }
bool load(){ static int ok=-1; if(ok>=0) return ok; ok=0; dlopen("/usr/lib/libobjc.A.dylib",RTLD_NOW|RTLD_GLOBAL); dlopen("/System/Library/Frameworks/AppKit.framework/AppKit",RTLD_NOW|RTLD_GLOBAL); dlopen("/System/Library/Frameworks/QuartzCore.framework/QuartzCore",RTLD_NOW|RTLD_GLOBAL); dlopen("/System/Library/Frameworks/CoreText.framework/CoreText",RTLD_NOW|RTLD_GLOBAL); dlopen("/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics",RTLD_NOW|RTLD_GLOBAL);
#define L(v,n) v=sym<decltype(v)>(n); if(!v) return false;
  L(msg,"objc_msgSend") L(getClass,"objc_getClass") L(sel_,"sel_registerName") L(allocPair,"objc_allocateClassPair") L(regPair,"objc_registerClassPair") L(addM,"class_addMethod") L(addI,"class_addIvar") L(setI,"object_setInstanceVariable") L(getI,"object_getInstanceVariable") L(poolPush,"objc_autoreleasePoolPush") L(poolPop,"objc_autoreleasePoolPop")
  L(csCreate,"CGColorSpaceCreateWithName") L(csRGB,"CGColorSpaceCreateDeviceRGB") L(ctxCreate,"CGBitmapContextCreate") L(ctxImage,"CGBitmapContextCreateImage") L(imgRel,"CGImageRelease") L(ctxRel,"CGContextRelease")
  void** nm=sym<void**>("kCGColorSpaceSRGB"); cs=nm?csCreate(*nm):nullptr; if(!cs) cs=csRGB(); if(!cs) return false;
  char cn[64]; snprintf(cn,64,"CopycowNoseRingView_%lx",(unsigned long)(uintptr_t)&viewClass); viewClass=allocPair(getClass("NSView"),cn,0); if(!viewClass) return false;
  addI(viewClass,"nv",sizeof(void*),3,"^v"); auto m=[](const char* s,void* f,const char* t){ addM(viewClass,sel_(s),f,t); };
  m("mouseDown:",(void*)down,"v@:@"); m("mouseDragged:",(void*)drag,"v@:@"); m("mouseUp:",(void*)up,"v@:@"); m("rightMouseDown:",(void*)right,"v@:@"); m("scrollWheel:",(void*)whl,"v@:@"); m("nrText:",(void*)entered,"v@:@"); m("nrTick:",(void*)tick,"v@:@"); m("acceptsFirstResponder",(void*)wantsKeys,"c@:"); m("keyDown:",(void*)keyd,"v@:@"); m("acceptsFirstMouse:",(void*)yes1,"c@:@"); m("isOpaque",(void*)yes,"c@:"); m("mouseDownCanMoveWindow",(void*)no,"c@:");
  regPair(viewClass); ok=1; return true; }
}
bool nativeViewSupported(const char* t){ return t&&!strcmp(t,"NSView"); }
void* nativeViewCreate(void* parent,Editor* ed,int w,int h,float scale){ if(!load()) return nullptr; void* pool=poolPush(); NV* n=new NV; n->ed=ed; ed->ui=n; n->s=scale; n->vh=h; Rc r{{0,0},{(double)w,(double)h}};
  n->view=send<id,Rc>(send(viewClass,"alloc"),"initWithFrame:",r); setI(n->view,"nv",n); send<void>(n->view,"setWantsLayer:",(signed char)1); id root=send(n->view,"layer");
  for(int i=0;i<Editor::kLayers;i++){ Layer& l=ed->layers[i]; id c=send(getClass("CALayer"),"layer"); Rc f=n->rect(l.x,l.y,l.w,l.h); send<void,Rc>(c,"setFrame:",f); send<void,double>(c,"setContentsScale:",2.0); send<void>(c,"setOpaque:",(signed char)1); send<void,double>(c,"setZPosition:",-1.0); send<void>(root,"addSublayer:",c); n->sub[i]=c; n->hid[i]=false; l.dirty=true; }
  n->tips(); upload(n); send<void>((id)parent,"addSubview:",n->view);
  n->timer=((id(*)(id,SEL,double,id,SEL,id,signed char))msg)(getClass("NSTimer"),sel_("timerWithTimeInterval:target:selector:userInfo:repeats:"),1/30.,n->view,sel_("nrTick:"),nullptr,1);
  send<void>(send(getClass("NSRunLoop"),"mainRunLoop"),"addTimer:forMode:",n->timer,str("kCFRunLoopCommonModes")); if(lampReady()){ size_t b; const void* f=displayFontData(&b); n->lamp=lampCreate(n->view,f,b,NR_VERSION,n->lampRect(690,26,230,66),n->lampRect(40,130,804,182)); n->tips(); }
  poolPop(pool); return n; }
void nativeViewResize(void* v,int w,int h,float scale){ NV* n=(NV*)v; if(w<1||h<1) return; void* pool=poolPush(); S z{(double)w,(double)h}; n->s=scale; n->vh=h; send<void,S>(n->view,"setFrameSize:",z); n->place(); poolPop(pool); }
void nativeViewDestroy(void* v){ NV* n=(NV*)v; void* pool=poolPush(); if(n->lamp) lampDestroy(n->lamp); send<void>(n->timer,"invalidate"); n->closeText(); n->ed->ui=nullptr; setI(n->view,"nv",nullptr); send<void>(n->view,"removeFromSuperview"); send<void>(n->view,"release"); poolPop(pool); delete n; }
#endif
