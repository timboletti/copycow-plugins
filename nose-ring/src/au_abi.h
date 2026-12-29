#pragma once
/* The few Audio Unit types, numbers and structs that au.cpp needs, under names of our own (nr...).
   test/au_abi.c compares every one of them with Apple's headers when the plugin is built on the Mac. Plain C. */
#include <stdint.h>
typedef int32_t nrErr; typedef const void* nrCF; typedef void* nrUnit;
typedef struct { uint32_t type, subType, maker, flags, mask; } nrDesc;
typedef nrErr (*nrMethod)(void*,...);
typedef struct { nrErr (*open)(void*,nrUnit); nrErr (*close)(void*); nrMethod (*lookup)(int16_t); void* reserved; } nrInterface;
typedef struct { double rate; uint32_t format, flags, bytesPerPacket, framesPerPacket, bytesPerFrame, channels, bits, reserved; } nrFormat;
typedef struct { uint32_t channels, bytes; void* data; } nrBuffer;
typedef struct { uint32_t n; nrBuffer b[2]; } nrBufferList;          /* Apple's ends in b[1], ours has room for two */
typedef nrErr (*nrRender)(void* user,uint32_t* flags,const void* time,uint32_t bus,uint32_t frames,nrBufferList* io);
typedef struct { nrRender proc; void* user; } nrCallback;
typedef struct { nrUnit source; uint32_t sourceOut, destIn; } nrConnection;
typedef struct { int16_t in, out; } nrChannels;
typedef struct { int32_t number; nrCF name; } nrPreset;
typedef struct { char name[52]; nrCF unitName; uint32_t clump; nrCF cfName; uint32_t unit; float min, max, def; uint32_t flags; } nrParamInfo;
typedef struct { uint32_t id; const float* value; nrCF string; } nrStringFromValue;
typedef struct { uint32_t id; nrCF string; float value; } nrValueFromString;
typedef struct { uint32_t id; int32_t length; nrCF name; } nrNameInfo;
typedef struct { nrCF bundle; nrCF viewClass[1]; } nrCocoaView;
typedef struct { void* user; nrErr (*beat)(void*,double* beat,double* tempo); void* musical;
                 nrErr (*transport)(void*,unsigned char* playing,unsigned char* changed,double* sample,unsigned char* cycling,double* from,double* to); void* transport2; } nrHostCallbacks;
typedef struct { uint32_t scope, element, param, type; union { struct { int32_t start; uint32_t frames; float from, to; } ramp; struct { uint32_t offset; float value; } now; } v; } nrParamEvent;
typedef struct { uint32_t type; struct { nrUnit unit; uint32_t param, scope, element; } p; } nrEvent;     /* AudioUnitEvent */
typedef struct { uint32_t args; float pitch, velocity; } nrNote;
typedef void (*nrListener)(void* user,nrUnit unit,uint32_t prop,uint32_t scope,uint32_t element);
enum { nrPriv=64000,
  kErrProperty=-10879, kErrParameter=-10878, kErrElement=-10877, kErrNoConnection=-10876, kErrInit=-10875, kErrTooMany=-10874, kErrFormat=-10868, kErrUninit=-10867,
  kErrScope=-10866, kErrReadOnly=-10865, kErrValue=-10851, kErrInitialized=-10849, kErrArg=-50, kErrSelector=-4,
  sInit=1, sUninit=2, sGetInfo=3, sGetProp=4, sSetProp=5, sGetParam=6, sSetParam=7, sReset=9, sAddListener=10, sRemoveListener=11, sRender=14, sAddNotify=15, sRemoveNotify=16,
  sSchedule=17, sRemoveListener2=18, sMidi=0x101, sSysEx=0x102, sStartNote=0x105, sStopNote=0x106,
  cGlobal=0, cInput=1, cOutput=2,
  uClassInfo=0, uConnection=1, uRate=2, uParamList=3, uParamInfo=4, uFormat=8, uElements=11, uLatency=12, uChannels=13, uMaxFrames=14, uValueStrings=16, uTail=20, uBypass=21,
  uLastError=22, uCallback=23, uHost=27, uCocoa=31, uStringFromValue=33, uClump=35, uPreset=36, uValueFromString=38, uInstruments=1000,
  fNameRelease=1<<4, fClump=1<<20, fStrings=1<<21, fHighRes=1<<23, fCFName=1<<27, fReadable=1<<30,
  aPre=1<<2, aPost=1<<3, aSilence=1<<4, aError=1<<8,
  eValue=0, eBegin=1, eEnd=2, tIndexed=1, tBoolean=2, tGeneric=0,
  kFloatPlanar=1|8|32, kLinearPCM=0x6c70636d };
#define fWritable 0x80000000u
