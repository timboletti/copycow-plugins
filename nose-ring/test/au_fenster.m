// Nur Mac: holt das Fenster aus der fertigen AU, so wie Logic und GarageBand es tun. Zeigt nichts auf dem Bildschirm.
// au_fenster <Datei in CC NOSE-RING.component/Contents/MacOS>
#import <Cocoa/Cocoa.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AudioUnit.h>
#import <AudioUnit/AUCocoaUIView.h>
#include <dlfcn.h>
static int bad=0;
#define CK(x) do{ if(!(x)){ printf("FEHLER Zeile %d: %s\n",__LINE__,#x); bad++; } }while(0)
static void warten(double s){ NSDate* e=[NSDate dateWithTimeIntervalSinceNow:s]; while([e timeIntervalSinceNow]>0) @autoreleasepool { [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:.02]]; } }
int main(int n,char** a){ @autoreleasepool { if(n<2) return 2; setbuf(stdout,NULL); [NSApplication sharedApplication]; void* h=dlopen(a[1],RTLD_NOW|RTLD_LOCAL); if(!h){ puts(dlerror()); return 1; }
  const char* fn[2]={"NoseRingFxFactory","NoseRingSynthFactory"}; AudioComponentDescription d[2]={{'aufx','Nose','Cpcw',0,0},{'aumu','Nosy','Cpcw',0,0}};
  for(int k=0;k<2;k++){ AudioComponentFactoryFunction f=(AudioComponentFactoryFunction)dlsym(h,fn[k]); CK(f!=NULL); if(!f) return 1; AudioComponent c=AudioComponentRegister(&d[k],CFSTR("COPYCOW: Test"),1,f); CK(c!=NULL); 
   for(int mal=0;mal<2;mal++) @autoreleasepool { AudioUnit u=NULL; CK(AudioComponentInstanceNew(c,&u)==0&&u); if(!u) return 1; CK(AudioUnitInitialize(u)==0);
    AudioUnitCocoaViewInfo i; memset(&i,0,sizeof i); UInt32 z=sizeof i; CK(AudioUnitGetProperty(u,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,&i,&z)==0); if(!i.mCocoaAUViewBundleLocation) return 1; NSBundle* b=[NSBundle bundleWithURL:(__bridge NSURL*)i.mCocoaAUViewBundleLocation]; CK(b!=nil); Class cls=[b classNamed:(__bridge NSString*)i.mCocoaAUViewClass[0]]; if(!cls) cls=NSClassFromString((__bridge NSString*)i.mCocoaAUViewClass[0]); CK(cls!=nil); if(!cls) return 1;
    id<AUCocoaUIBase> fab=[[cls alloc] init]; NSView* v=[fab uiViewForAudioUnit:u withSize:NSMakeSize(500,400)]; CK(v!=nil); if(!v) return 1; CK([[v subviews] count]==1); CK([v frame].size.width>300&&[v frame].size.height>300); printf("Fenster %.0f x %.0f, Ebenen %lu\n",[v frame].size.width,[v frame].size.height,(unsigned long)[[[[[v subviews] firstObject] layer] sublayers] count]);
    NSWindow* w=[[NSWindow alloc] initWithContentRect:[v frame] styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:YES]; [w setReleasedWhenClosed:NO]; [[w contentView] addSubview:v]; warten(.4);
    if(mal){ CK(AudioComponentInstanceDispose(u)==0); u=NULL; warten(.2); }      // manche Hosts schliessen das Fenster erst nach der AU
    [v removeFromSuperview]; v=nil; [w close]; w=nil; warten(.2); if(u) CK(AudioComponentInstanceDispose(u)==0); CFRelease(i.mCocoaAUViewBundleLocation); CFRelease(i.mCocoaAUViewClass[0]); } }
  puts(bad?"AU-FENSTER FEHLER":"au-fenster ok"); return bad!=0; } }
