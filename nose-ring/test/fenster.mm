// Nur Mac: oeffnet das fertige Plugin in einem echten Fenster, prueft Update-Lampe und Liste und macht zwei Bilder.
// fenster <binaer> <ordner fuer bilder>. Legt dafuer kurz updates-test.json an und raeumt sie wieder weg.
#import <Cocoa/Cocoa.h>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include <dlfcn.h>
#include <cstdio>
using namespace Steinberg; using namespace Steinberg::Vst;
DEF_CLASS_IID(FUnknown) DEF_CLASS_IID(IPluginBase) DEF_CLASS_IID(IPluginFactory) DEF_CLASS_IID(IComponent) DEF_CLASS_IID(IEditController) DEF_CLASS_IID(IPlugView)
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FEHLER Zeile %d: %s\n",__LINE__,#x); bad++; } }while(0)
static void warten(double s){ NSDate* e=[NSDate dateWithTimeIntervalSinceNow:s]; while([e timeIntervalSinceNow]>0){ @autoreleasepool { NSEvent* ev=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:.02] inMode:NSDefaultRunLoopMode dequeue:YES]; if(ev) [NSApp sendEvent:ev]; } } }
static void klick(NSWindow* w,NSPoint p){ for(int i=0;i<2;i++){ [w sendEvent:[NSEvent mouseEventWithType:i?NSEventTypeLeftMouseUp:NSEventTypeLeftMouseDown location:p modifierFlags:0 timestamp:[[NSProcessInfo processInfo] systemUptime] windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:1 pressure:i?0:1]]; warten(.05); } warten(.4); }
static void bild(NSView* v,NSString* f){ NSSize z=[v bounds].size; NSBitmapImageRep* r=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:z.width pixelsHigh:z.height bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0]; NSGraphicsContext* g=[NSGraphicsContext graphicsContextWithBitmapImageRep:r];
  NSView* h=[[v subviews] firstObject]; [[h layer] renderInContext:[g CGContext]]; [[r representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.6}] writeToFile:f atomically:YES]; }
int main(int n,char** a){ @autoreleasepool { if(n<3) return 2; [NSApplication sharedApplication]; [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory]; [NSApp finishLaunching];
  NSString* dir=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/COPYCOW"]; NSString* t=[dir stringByAppendingPathComponent:@"updates-test.json"]; [[NSFileManager defaultManager] createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
  void* h=dlopen(a[1],RTLD_NOW|RTLD_LOCAL); if(!h){ puts(dlerror()); return 1; } auto* f=((IPluginFactory*(*)())dlsym(h,"GetPluginFactory"))();
  for(int neu=1;neu>=0;neu--) for(int k=0;k<2;k++) for(int mal=0;mal<2;mal++){
    [[NSString stringWithFormat:@"{\"plugins\":{\"nose-ring\":{\"version\":\"%s\",\"changes\":[{\"version\":\"99.0.0\",\"new\":[\"Test\"]}]}}}",neu?"99.0.0":"0.1.0"] writeToFile:t atomically:YES encoding:NSUTF8StringEncoding error:nil];
    PClassInfo ci; f->getClassInfo(k,&ci); IComponent* c=0; f->createInstance(ci.cid,IComponent::iid,(void**)&c); c->initialize(nullptr); IEditController* e=0; c->queryInterface(IEditController::iid,(void**)&e); IPlugView* v=e->createView(ViewType::kEditor); ViewRect r; v->getSize(&r); const double W=r.getWidth(), H=r.getHeight(), s=W/960;
    NSWindow* w=[[NSWindow alloc] initWithContentRect:NSMakeRect(40,40,W,H) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO]; [w setReleasedWhenClosed:NO]; [w orderFront:nil]; NSView* p=[w contentView]; CK(v->attached((__bridge void*)p,kPlatformTypeNSView)==kResultOk); warten(.6);
    NSView* nv=[[p subviews] firstObject]; NSArray* sub=[nv subviews]; CK([sub count]==3); if([sub count]!=3){ v->removed(); break; } NSView *pl=sub[0],*la=sub[1],*li=sub[2]; if(!k&&!mal) for(NSView* q in sub) NSLog(@"%@ versteckt %d",NSStringFromRect([q frame]),[q isHidden]);
    CK(fabs([pl frame].origin.x-690*s)<=1&&fabs(H-NSMaxY([pl frame])-26*s)<=1); CK(fabs([li frame].origin.x-40*s)<=1&&fabs(H-NSMaxY([li frame])-130*s)<=1&&fabs([li frame].size.width-880*s)<=1); CK(![la isHidden]&&[li isHidden]&&[pl isHidden]);   // die Lampe ist immer da, die Plakette gehoert der Platine
    const NSPoint lp=NSMakePoint(NSMidX([la frame]),NSMidY([la frame])), pp=NSMakePoint(NSMidX([pl frame]),NSMidY([pl frame]));
    if(neu){ if(!k&&!mal) bild(p,[NSString stringWithFormat:@"%s/lampe.jpg",a[2]]); klick(w,lp); CK(![li isHidden]); if(!k&&!mal) bild(p,[NSString stringWithFormat:@"%s/liste.jpg",a[2]]); klick(w,pp); CK(![li isHidden]); klick(w,lp); CK([li isHidden]); }
    else { klick(w,lp); CK([li isHidden]); klick(w,pp); CK([li isHidden]); }
    // andere Fenstergroesse: alles wandert mit
    ViewRect g(0,0,(int32)lround(W*1.1),(int32)lround(H*1.1)); [w setContentSize:NSMakeSize(g.right,g.bottom)]; v->onSize(&g); warten(.2); CK(fabs([pl frame].origin.x-690*s*1.1)<=1.5&&fabs(g.bottom-NSMaxY([pl frame])-26*s*1.1)<=1.5);
    // die Regler darunter gehoeren weiter dem Plugin: Klick auf STRUCTURE trifft die eigene Ansicht
    CK([nv hitTest:[p convertPoint:NSMakePoint(198*s*1.1,g.bottom-442*s*1.1) toView:p]]==nv);
    v->removed(); CK([[p subviews] count]==0); v->release(); [w close]; warten(.1); e->release(); c->terminate(); c->release(); }
  [[NSFileManager defaultManager] removeItemAtPath:t error:nil]; puts(bad?"FENSTER FEHLER":"fenster ok"); return bad; } }
