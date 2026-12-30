#pragma once
// The bull on the display. His nose ring is the resonator, and every knob shows on him:
//   TUNE ring size (in the instrument the played note), STRUCTURE dents, BRIGHT glow, DAMPING sleepy eyes and long swing, POSITION point of impact and gaze, MIX how solid the ring is,
//   STONED red heavy eyes, SPACED OUT stars around his head,
//   MODE kind of ring, POLY earrings, AUTO grass and chewing, DRUNK squint and sway, DRIVE anger and steam, LEVEL horns, SOURCE ears.
// Included by editor.cpp, inside its anonymous namespace (uses Layer, C, blend, capsule).
struct Bull {
  float ang=0,vel=0,age=9,t=0,jaw=0; int side=1,hits=0; float v[16], stoned=0, spaced=0; bool first=true;
  static constexpr float S=1.62f, OY=32, CX=1254, RX_=530, RY_=116;                                   // drawing units to pixels, space above, middle of the head, where the ring hangs
  static bool onRing(float x,float y){ return hypotf(x-CX/2,y-(RY_+24+OY)*S/2)<30; }                   // in points inside the display
  void hit(){ vel+=side*5.5f; side=-side; age=0; hits++; }
  // want: the 16 base parameters, normalised, with modulation
  void step(float dt,const float* want){ for(int i=0;i<16;i++){ v[i]=first?want[i]:v[i]+(want[i]-v[i])*min(1.f,dt*14); } first=false;
    t+=dt; age+=dt; float c=1.3f+(1-v[pDamping])*7; for(int i=0;i<6;i++){ float h=min(dt,.1f)/6; vel+=(-110*ang-c*vel)*h; ang+=vel*h; } if(fabsf(ang)>.6f){ ang=copysignf(.6f,ang); vel*=.5f; }
    float w=stepOf(pAuto,want[pAuto])?(hits&1?1.f:-1.f):0; jaw+=(w-jaw)*min(1.f,dt*12); }
  struct M{ float a,b,c,d,e,f; void at(float x,float y,float& X,float& Y)const{ X=a*x+c*y+e; Y=b*x+d*y+f; } };
  static M mul(const M& p,const M& q){ return {p.a*q.a+p.c*q.b,p.b*q.a+p.d*q.b,p.a*q.c+p.c*q.d,p.b*q.c+p.d*q.d,p.a*q.e+p.c*q.f+p.e,p.b*q.e+p.d*q.f+p.f}; }
  static M turn(float a,float x,float y){ float c=cosf(a),s=sinf(a); return {c,s,-s,c,x-c*x+s*y,y-s*x-c*y}; }
  struct P{ float x,y; bool start; };
  static vector<P> path(const char* s,const M& m){ vector<P> o; float cx=0,cy=0,fx=0,fy=0; char k=0; auto num=[&]{ while(*s==' ') s++; char* e; float v=strtof(s,&e); s=e; return v; }; auto put=[&](float x,float y,bool st){ float X,Y; m.at(x,y,X,Y); o.push_back({X,Y,st}); };
    while(*s){ if(*s==' '){ s++; continue; } if(isalpha((unsigned char)*s)) k=*s++; if(k=='Z'){ put(fx,fy,false); k=0; continue; } float x=num(),y=num();
      if(k=='M'){ put(x,y,true); fx=x; fy=y; k='L'; } else if(k=='L') put(x,y,false); else if(k=='C'){ float x2=num(),y2=num(),x3=num(),y3=num(); for(int i=1;i<=12;i++){ float u=i/12.f,v=1-u; put(v*v*v*cx+3*v*v*u*x+3*v*u*u*x2+u*u*u*x3,v*v*v*cy+3*v*v*u*y+3*v*u*u*y2+u*u*u*y3,false); } x=x3; y=y3; } cx=x; cy=y; } return o; }
  static void area(Layer& l,const vector<P>& p,C c,float a){ const int w=l.w*2,h=l.h*2; float y0=1e9f,y1=-1e9f,xa=1e9f,xb=-1e9f; for(auto& q:p){ xa=min(xa,q.x); xb=max(xb,q.x); y0=min(y0,q.y); y1=max(y1,q.y); } static thread_local vector<float> cov,xs; cov.assign(w+2,0); const int c0=min(w,max(0,(int)xa-1)),c1=max(c0,min(w,(int)xb+2));
    for(int y=max(0,(int)floorf(y0));y<=min(h-1,(int)y1);y++){ fill(cov.begin()+c0,cov.begin()+min(w+2,c1+1),0.f); for(int k=0;k<4;k++){ float yy=y+(k+.5f)/4; xs.clear(); for(size_t i=0;i<p.size();i++){ const P&A=p[i],&B=p[(i+1)%p.size()]; if((A.y<=yy)!=(B.y<=yy)) xs.push_back(A.x+(yy-A.y)*(B.x-A.x)/(B.y-A.y)); } sort(xs.begin(),xs.end());
        for(size_t i=0;i+1<xs.size();i+=2){ float u=max(0.f,xs[i]),v=min((float)w,xs[i+1]); if(v<=u) continue; int ia=(int)u,ib=(int)v; if(ia==ib) cov[ia]+=v-u; else { cov[ia]+=ia+1-u; for(int x=ia+1;x<ib;x++) cov[x]+=1; cov[ib]+=v-ib; } } }
      for(int x=c0;x<c1;x++) if(cov[x]>0) blend(l.px[(size_t)y*w+x],c.r,c.g,c.b,a*min(1.f,cov[x]/4)); } }
  static void line(Layer& l,const vector<P>& p,float r,C c,float a){ for(size_t i=1;i<p.size();i++) if(!p[i].start) capsule(l,p[i-1].x,p[i-1].y,p[i].x,p[i].y,r,c,a); }
  static void dot(Layer& l,const M& m,float x,float y,float r,C c,float a=1){ float X,Y; m.at(x,y,X,Y); capsule(l,X,Y,X,Y,r*S,c,a); }
  static void hoop(Layer& l,float x,float y,float r,float w,C c,float a){ const int W=l.w*2,H=l.h*2; float o=r+w+1; for(int j=max(0,(int)(y-o));j<min(H,(int)(y+o+2));j++) for(int i=max(0,(int)(x-o));i<min(W,(int)(x+o+2));i++){ float d=fabsf(hypotf(i+.5f-x,j+.5f-y)-r); if(d<w+1) blend(l.px[(size_t)j*W+i],c.r,c.g,c.b,a*min(1.f,max(0.f,w+.5f-d))); } }
  // nrg: how loud it rings right now, 0..1
  void draw(Layer& l,float nrg,bool on){ const C ink=cyan, skin{0x33,0x20,0x5f}, soft{0x5b,0x2f,0x9c}, dark{8,6,26}; const float pop=age<2?expf(-age*7):0, R=2.5f;
    const float stru=v[pStructure],bright=v[pBright],damp=v[pDamping],pos=v[pPosition],drunk=v[pDrunk],drive=v[pDrive],mix=v[pMix]; const int mode=stepOf(pMode,v[pMode]),poly=stepOf(pPoly,v[pPoly])+1,aut=stepOf(pAuto,v[pAuto]); const float rr=28-10*v[pTune];
    const M view={S,0,0,S,CX-RX_*S,OY*S}; const M head=mul(view,turn((drunk*5*sinf(t*1.7f)+pop*1.6f*sinf(age*38))*.01745f,530,60)); const float cyr=RY_+1+rr;
    for(int i=0;i<3;i++){ float g=age*1.5f-i*.22f; if(g>0&&g<1) hoop(l,CX,(cyr+OY)*S,(rr+4+g*68)*S,2.2f,pink,(1-g)*.5f*(.3f+.7f*mix)); }                    // the hit travels outwards
    { const float k=.5f+.58f*v[pLevel]; for(int e=0;e<2;e++){ float x=e?578.f:482.f; M g=mul(head,M{k,0,0,k,x-k*x,38-k*38}); auto p=path(e?"M580 46C614 48 640 26 632 -18C628 6 608 22 576 26Z":"M480 46C446 48 420 26 428 -18C432 6 452 22 484 26Z",g); area(l,p,yellow,.4f); line(l,p,R,yellow,1); } }
    // ears: pricked up while listening to the input. One earring per voice, the one that was struck last lights up
    { const float up=.42f-.72f*v[pSource]; for(int e=0;e<2;e++){ float f=(e?-1:1)*(up+pop*.2f*sinf(age*22)); M m=mul(head,turn(f,e?584:476,60)); auto p=path(e?"M586 52C608 44 630 50 640 64C624 76 600 76 584 68Z":"M474 52C452 44 430 50 420 64C436 76 460 76 476 68Z",m); area(l,p,skin,1); line(l,p,R,ink,1);
        for(int k=0;k<2;k++) if(k*2+e<poly){ float x=k?456.f:440.f; if(e) x=1060-x; float X,Y; m.at(x,72,X,Y); bool lit=(hits+poly-1)%poly==k*2+e; if(lit&&pop>.02f) capsule(l,X,Y+9,X,Y+9,17,pink,.35f*pop); hoop(l,X,Y+9,8,2.3f,yellow,lit?1:.75f); } } }
    { auto p=path("M476 36C500 22 560 22 584 36C592 62 584 88 574 104L486 104C476 88 468 62 476 36Z",head); area(l,p,skin,1); line(l,p,R,ink,1); }
    { auto p=path("M512 27C516 44 524 40 526 52C532 42 540 46 548 27",head); area(l,p,soft,1); line(l,p,R,ink,1); }
    const M mouth=mul(head,M{1,0,0,1,jaw*3,fabsf(jaw)<.8f&&aut?1.5f:0});
    // steam when DRIVE is up
    if(drive>.15f) for(int e=0;e<2;e++) for(int i=0;i<4;i++){ float g=fmodf(t*(.5f+drive)+i*.25f,1.f), x=e?556.f:504.f, X,Y; head.at(x+(e?1:-1)*(8+g*52),112-g*g*20,X,Y); hoop(l,X,Y,(3+g*9)*S,2,{0xd8,0xf4,0xff},(1-g)*min(1.f,g*5)*min(1.f,(drive-.15f)*1.3f)); }
    { auto p=path("M484 104C478 90 500 84 530 84C560 84 582 90 576 104C582 128 560 138 530 138C500 138 478 128 484 104Z",mouth); area(l,p,soft,1); line(l,p,R,ink,1); }
    line(l,path("M512 106C506 110 508 118 516 118M548 106C554 110 552 118 544 118",mouth),R,ink,1);
    if(aut){ const int n=1+(aut-1)/3; for(int i=0;i<n;i++){ float a=-.32f+i*.34f+.12f*jaw+.05f*sinf(t*3+i); line(l,path("M560 128C576 126 592 122 612 124",mul(mouth,turn(a,560,128))),R,glowc,1); } }   // faster means more grass
    // eyes: DAMPING makes them sleepy, DRIVE angry
    const bool blink=!on||fmodf(t,4.3f)>4.17f; const float red=max(drive,stoned*.8f); const C iris{255,(int)(228-150*red),(int)(92+20*red)}; const float lid=min(.8f,max(0.f,damp-.35f)/.65f*.62f+stoned*.5f)*(1-pop*(1-stoned*.7f));
    for(int e=0;e<2;e++){ float x=e?557.f:503.f, r=8+pop*1.4f; if(blink){ line(l,path(e?"M548 67C552 71 562 71 566 67":"M494 67C498 71 508 71 512 67",head),R,yellow,1); continue; }
      dot(l,head,x,66,r,iris); dot(l,head,x+ang*5+(pos-.5f)*7+(e?-1:1)*drunk*4,67+pop*2+(e?-1:1)*drunk*2.4f*sinf(t*3),3.6f,dark);
      if(lid>.03f){ float y=-r+2*r*lid, a=asinf(max(-1.f,min(1.f,y/r))); vector<P> p; float X,Y; for(int i=0;i<=16;i++){ float q=3.14159f-a+(3.14159f+2*a)*i/16; head.at(x+cosf(q)*(r+1),66+sinf(q)*(r+1),X,Y); p.push_back({X,Y,i==0}); } area(l,p,skin,1); vector<P> b{{p[0].x,p[0].y,true},{p[16].x,p[16].y,false}}; line(l,b,R*.8f,ink,1); }
      float s=e?-1:1, bx=e?557.f:503.f; float X0,Y0,X1,Y1; head.at(bx-s*10,53-3*drive,X0,Y0); head.at(bx+s*10,55.5f+7*drive,X1,Y1); capsule(l,X0,Y0,X1,Y1,R+drive*1.6f,ink,1); }
    if(spaced>.03f) for(int i=0;i<7;i++){ const float a=t*.5f+i*.8976f, X=CX+cosf(a)*142*(1+.12f*sinf(i*2.f)), Y=(62+OY+sinf(a)*46*(1+.2f*cosf(i*3.f)))*S-20, q=(3+(i%3)*1.6f)*(.7f+.3f*sinf(t*4+i)), al=min(1.f,spaced*1.4f)*(.45f+.55f*fabsf(sinf(t*2+i))); const C sc=i%3==0?pink:i%3==1?yellow:cyan; capsule(l,X-q*2,Y,X+q*2,Y,1.6f,sc,al); capsule(l,X,Y-q*2,X,Y+q*2,1.6f,sc,al); }
    // the ring
    const float solid=.22f+.78f*mix, wild=mode==2||mode==5?1.8f:1.f; const C hot{(int)(214+41*bright),(int)(150+100*bright),(int)(60+150*bright*bright)};
    auto ring=[&](float ox,float oy,float r,float thick,float a,bool open){ vector<P> o; float X,Y; for(int i=0;i<=64;i++){ float g=open?.42f:0, q=-1.5708f+g+(6.2832f-2*g)*i/64, d=r+stru*r*.15f*sinf(q*5)+nrg*wild*(2.4f*cosf(2*q)*sinf(t*46)+stru*2*cosf(3*q)*sinf(t*71))+(mode==3?1.9f*sinf(q*14+t*5):0), x=ox+d*cosf(q), y=1+rr+oy+d*sinf(q), c=cosf(ang), s=sinf(ang); view.at(RX_+x*c-y*s,RY_+x*s+y*c,X,Y); o.push_back({X,Y,i==0}); }
      if(a>=1) line(l,o,thick+3+bright*7,pink,nrg*mix*(.10f+.10f*bright)); line(l,o,thick,hot,min(1.f,a*solid)); if(a>=1) line(l,o,thick*.3f,{255,255,240},solid*(.25f+.6f*bright*max(.3f,nrg))); return o; };
    vector<P> o;
    if(mode==4){ ring(-rr*.62f,rr*.12f,rr*.6f,4,1,false); ring(rr*.62f,rr*.12f,rr*.6f,4,1,false); o=ring(0,-rr*.1f,rr*.86f,4.4f,1,true); }            // a chord: three rings
    else { if(mode==5) for(int k=2;k>0;k--) ring(0,0,rr+k*7,2,.42f/k,false);                                                                             // the room around the string
      o=ring(0,0,rr,mode==0?6.f:mode==3?4.4f:mode==1?4.2f:2.7f,1,true);
      if(mode==1) for(int k=-1;k<=1;k++){ float x=k*rr*.42f,h=sqrtf(max(0.f,rr*rr-x*x))*.94f; vector<P> p; float X,Y,c=cosf(ang),s=sinf(ang); for(int i=0;i<=10;i++){ float u=i/10.f, xx=x+nrg*3.2f*sinf(3.14159f*u)*sinf(t*(50+k*9)), y=1+rr-h+2*h*u; view.at(RX_+xx*c-y*s,RY_+xx*s+y*c,X,Y); p.push_back({X,Y,i==0}); } line(l,p,1.6f,cyan,solid); } }   // strings that ring along
    { auto& p=o[(int)(max(0.f,min(1.f,pos))*64+.5f)]; capsule(l,p.x,p.y,p.x,p.y,11,cyan,.3f+.4f*pop); capsule(l,p.x,p.y,p.x,p.y,5.5f+pop*3,{0xe8,0xff,0xfa},1); } }   // where it is struck
};
