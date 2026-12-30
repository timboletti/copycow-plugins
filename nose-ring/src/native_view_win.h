// The window on Windows: one plain child window with a picture put together from the editor's layers. Included by native_view.cpp.
// No update lamp here yet. Tests under Wine: test/win.cpp
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "files.h"
namespace {
struct Axis { std::vector<int> at; std::vector<uint16_t> w; int n=0, out=0, taps=0;      // how one direction of the 2x picture becomes window pixels: averages when it gets smaller, blends when it gets bigger
  void make(int from,int to,double k){ out=to; taps=k<1?(int)std::ceil(1/k)+2:2; at.assign(to,0); w.assign((size_t)to*taps,0); for(int i=0;i<to;i++){ std::vector<double> v(taps,0); int s; if(k<1){ const double a=i/k,b=(i+1)/k; s=(int)a; for(int j=0;j<taps;j++) v[j]=std::max(0.,std::min(b,s+j+1.)-std::max(a,(double)(s+j)))*k; } else { const double c=(i+.5)/k-.5; s=(int)std::floor(c); v[1]=c-s; v[0]=1-v[1]; }
      if(s<0) s=0; while(s+taps>from&&s>0){ s--; for(int j=taps-1;j>0;j--) v[j]=v[j-1]; v[0]=0; } double sum=0; for(double x:v) sum+=x; int left=16384; for(int j=0;j<taps;j++){ const int q=(int)std::lround(v[j]/(sum>0?sum:1)*16384); w[(size_t)i*taps+j]=(uint16_t)q; left-=q; } int m=0; for(int j=1;j<taps;j++) if(w[(size_t)i*taps+j]>w[(size_t)i*taps+m]) m=j; w[(size_t)i*taps+m]=(uint16_t)(w[(size_t)i*taps+m]+left); at[i]=s; } } };
HINSTANCE self(){ HMODULE m=nullptr; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&self,&m); return m; }
struct NV: NativeUi { Editor* ed=nullptr; HWND h=nullptr, field=nullptr; WNDPROC old=nullptr; HFONT font=nullptr; HBRUSH back=nullptr; double s=1; int w=0,ht=0,cw=0,ch=0; bool hid[Editor::kLayers]; float ft[4]={0}; std::vector<uint32_t> canvas,out; Axis ax,ay; std::vector<uint32_t> row; bool all=true;
  void size(int W,int H,double S){ w=W; ht=H; s=S; cw=(ed->open()?Editor::WO:Editor::W)*2; ch=Editor::H*2; canvas.assign((size_t)cw*ch,0xff16100fu); out.assign((size_t)w*ht,0); ax.make(cw,w,s/2); ay.make(ch,ht,s/2); all=true; if(field) placeField(); }
  // layers cover each other in their order, so everything inside the changed area is put together again
  void draw(){ if(w<1||ht<1) return; std::vector<RECT> part; auto grow=[&](int a,int b,int c,int d){ part.push_back({a,b,c,d}); };
    for(int i=0;i<Editor::kLayers;i++){ Layer& l=ed->layers[i]; const bool was=!hid[i]; if(l.hidden!=hid[i]){ hid[i]=l.hidden; if(!was) l.dirty=true; else grow(last[i][0],last[i][1],last[i][2],last[i][3]); } if(l.hidden||!l.dirty) continue; if(l.moved&&was) grow(last[i][0],last[i][1],last[i][2],last[i][3]); l.dirty=l.moved=false; last[i][0]=l.x*2; last[i][1]=l.y*2; last[i][2]=(l.x+l.w)*2; last[i][3]=(l.y+l.h)*2; grow(last[i][0],last[i][1],last[i][2],last[i][3]); }
    if(all){ all=false; part.assign(1,RECT{0,0,cw,ch}); } for(const RECT& r:part) piece(r.left,r.top,r.right,r.bottom); }
  void piece(int x0,int y0,int x1,int y1){ x0=std::max(0,x0); y0=std::max(0,y0); x1=std::min(cw,x1); y1=std::min(ch,y1); if(x1<=x0||y1<=y0) return;
    for(int i=0;i<Editor::kLayers;i++){ const Layer& l=ed->layers[i]; if(l.hidden) continue; const int a=std::max(x0,l.x*2),b=std::min(x1,(l.x+l.w)*2),c=std::max(y0,l.y*2),d=std::min(y1,(l.y+l.h)*2); if(b<=a) continue; for(int y=c;y<d;y++) memcpy(&canvas[(size_t)y*cw+a],&l.px[(size_t)(y-l.y*2)*l.w*2+a-l.x*2],(size_t)(b-a)*4); }
    const int u0=std::max(0,(int)(x0*s/2)-2),u1=std::min(w,(int)(x1*s/2)+3),v0=std::max(0,(int)(y0*s/2)-2),v1=std::min(ht,(int)(y1*s/2)+3), n=u1-u0; if(n<1||v1<=v0) return; row.resize((size_t)n*3); 
    for(int v=v0;v<v1;v++){ std::fill(row.begin(),row.end(),0u); for(int j=0;j<ay.taps;j++){ const uint32_t wy=ay.w[(size_t)v*ay.taps+j]; const int y=ay.at[v]+j; if(!wy||y>=ch) continue; const uint32_t* p=&canvas[(size_t)y*cw]; uint32_t* q=row.data(); for(int u=u0;u<u1;u++,q+=3){ const uint32_t* a=p+ax.at[u]; const uint16_t* k=&ax.w[(size_t)u*ax.taps]; uint32_t r=0,g=0,b=0; for(int i=0;i<ax.taps;i++){ const uint32_t c=k[i]?a[i]:0; r+=(c&255)*k[i]; g+=(c>>8&255)*k[i]; b+=(c>>16&255)*k[i]; } q[0]+=(r>>8)*wy; q[1]+=(g>>8)*wy; q[2]+=(b>>8)*wy; } }
      uint32_t* o=&out[(size_t)v*w+u0]; const uint32_t* q=row.data(); for(int i=0;i<n;i++,q+=3){ auto c=[](uint32_t x){ return std::min(255u,(x+(1u<<19))>>20); }; o[i]=0xff000000u|c(q[0])<<16|c(q[1])<<8|c(q[2]); } }
    RECT r{u0,v0,u1,v1}; InvalidateRect(h,&r,FALSE); }
  int last[Editor::kLayers][4]={{0}};
  void paint(){ PAINTSTRUCT p; HDC d=BeginPaint(h,&p); BITMAPINFO b{}; b.bmiHeader.biSize=sizeof b.bmiHeader; b.bmiHeader.biWidth=w; b.bmiHeader.biHeight=-ht; b.bmiHeader.biPlanes=1; b.bmiHeader.biBitCount=32; const int y0=std::max(0,(int)p.rcPaint.top), y1=std::min(ht,(int)p.rcPaint.bottom); if(w>0&&y1>y0){ b.bmiHeader.biHeight=-(y1-y0); SetDIBitsToDevice(d,0,y0,w,y1-y0,0,0,0,y1-y0,&out[(size_t)y0*w],&b,DIB_RGB_COLORS); } EndPaint(h,&p); }
  void placeField(){ if(font) DeleteObject(font); font=CreateFontW(-(int)std::lround(28*s),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,0,ANTIALIASED_QUALITY,0,L"VT323"); SendMessageW(field,WM_SETFONT,(WPARAM)font,TRUE); MoveWindow(field,(int)std::lround(ft[0]*s),(int)std::lround(ft[1]*s),(int)std::lround(ft[2]*s),(int)std::lround(ft[3]*s),TRUE); }
  void openText(float x,float y,float W,float H,const char* t) override; std::string text() override { if(!field) return ""; wchar_t b[128]; const int n=GetWindowTextW(field,b,128); return narrow(std::wstring(b,n)); }
  void closeText() override { if(!field) return; HWND f=field; field=nullptr; SetFocus(GetParent(h)); DestroyWindow(f); if(font) DeleteObject(font); font=nullptr; }
  void showFolder(const char* p) override { makeFolder(p); std::wstring f=wide(p); for(auto& c:f) if(c==L'/') c=L'\\'; ShellExecuteW(nullptr,L"open",f.c_str(),nullptr,nullptr,SW_SHOWNORMAL); }
  float screenWidth() override { MONITORINFO m{}; m.cbSize=sizeof m; if(!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&m)) return 0; return (float)((m.rcWork.right-m.rcWork.left)*ed->scale()/s); }
  void focus(bool on) override { if(on) SetFocus(h); else if(GetFocus()==h) SetFocus(GetParent(h)); }
  void hints(){ POINT p; GetCursorPos(&p); bool in=WindowFromPoint(p)==h&&!field&&!(GetAsyncKeyState(VK_LBUTTON)&0x8000)&&!(GetAsyncKeyState(VK_RBUTTON)&0x8000); ScreenToClient(h,&p); ed->point((float)(p.x/s),(float)(p.y/s),in); if(ed->mapping()) ed->hover((float)(p.x/s),(float)(p.y/s)); } };
LRESULT CALLBACK fieldProc(HWND f,UINT m,WPARAM a,LPARAM b){ NV* n=(NV*)GetWindowLongPtrW(GetParent(f),GWLP_USERDATA); if(!n||!n->old) return DefWindowProcW(f,m,a,b); if(m==WM_GETDLGCODE) return DLGC_WANTALLKEYS|DLGC_WANTCHARS; if(m==WM_KEYDOWN&&a==VK_RETURN){ PostMessageW(n->h,WM_APP+1,0,0); return 0; } if(m==WM_CHAR&&(a==13||a==27||a==10)) return 0; return CallWindowProcW(n->old,f,m,a,b); }
void NV::openText(float x,float y,float W,float H,const char* t){ closeText(); static HANDLE fontRes=nullptr; if(!fontRes){ size_t n; const void* d=displayFontData(&n); DWORD c=0; fontRes=AddFontMemResourceEx((void*)d,(DWORD)n,nullptr,&c); } ft[0]=x; ft[1]=y; ft[2]=W; ft[3]=H; field=CreateWindowExW(0,L"EDIT",wide(t).c_str(),WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,10,10,h,nullptr,self(),nullptr); if(!field) return; SendMessageW(field,EM_SETLIMITTEXT,60,0); old=(WNDPROC)SetWindowLongPtrW(field,GWLP_WNDPROC,(LONG_PTR)fieldProc); placeField(); SetFocus(field); SendMessageW(field,EM_SETSEL,0,-1); }
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM a,LPARAM b){ NV* n=(NV*)GetWindowLongPtrW(h,GWLP_USERDATA); if(!n) return DefWindowProcW(h,m,a,b); const float x=(float)(GET_X_LPARAM(b)/n->s), y=(float)(GET_Y_LPARAM(b)/n->s); const bool fine=GetKeyState(VK_SHIFT)<0;
  switch(m){ case WM_ERASEBKGND: return 1; case WM_PAINT: n->paint(); return 0;
    case WM_TIMER: n->hints(); n->ed->tick(1/30.f); n->draw(); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: SetCapture(h); n->ed->mouseDown(x,y,m==WM_LBUTTONDBLCLK?2:1,fine); return 0;
    case WM_MOUSEMOVE: if(GetCapture()==h) n->ed->mouseDrag(x,y,fine); return 0;
    case WM_LBUTTONUP: if(GetCapture()==h) ReleaseCapture(); return 0; case WM_CAPTURECHANGED: n->ed->mouseUp(); return 0;      // also when another window takes the mouse away
    case WM_MOUSEWHEEL: { POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)}; ScreenToClient(h,&p); n->ed->wheel((float)(p.x/n->s),(float)(p.y/n->s),GET_WHEEL_DELTA_WPARAM(a)/30.f,fine); return 0; }
    case WM_MOUSEACTIVATE: return MA_ACTIVATE; case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_KEYDOWN: if(a==VK_ESCAPE&&n->ed->mapping()){ n->ed->endMap(); return 0; } if((a==VK_UP||a==VK_DOWN)&&GetKeyState(VK_CONTROL)>=0&&n->ed->arrow(a==VK_UP?1:-1,fine)) return 0; [[fallthrough]];
    case WM_KEYUP: case WM_CHAR: case WM_SYSKEYDOWN: case WM_SYSKEYUP: PostMessageW(GetParent(h),m,a,b); return 0;      // everything else belongs to the DAW, the space bar above all
    case WM_CTLCOLOREDIT: SetTextColor((HDC)a,RGB(125,255,230)); SetBkColor((HDC)a,RGB(51,32,95)); if(!n->back) n->back=CreateSolidBrush(RGB(51,32,95)); return (LRESULT)n->back;
    case WM_APP+1: n->ed->submitName(); return 0; }
  return DefWindowProcW(h,m,a,b); }
}
bool nativeViewSupported(const char* t){ return t&&!strcmp(t,"HWND"); }
void* nativeViewCreate(void* parent,Editor* ed,int w,int h,float scale){ static ATOM cls=0; static wchar_t name[64]; if(!cls){ swprintf(name,64,L"CopycowNoseRing_%p",(void*)&cls); WNDCLASSEXW c{}; c.cbSize=sizeof c; c.style=CS_DBLCLKS; c.lpfnWndProc=proc; c.hInstance=self(); c.hCursor=LoadCursorW(nullptr,(LPCWSTR)IDC_ARROW); c.lpszClassName=name; cls=RegisterClassExW(&c); if(!cls) return nullptr; }
  NV* n=new NV; n->ed=ed; for(int i=0;i<Editor::kLayers;i++){ n->hid[i]=true; ed->layers[i].dirty=true; } n->h=CreateWindowExW(0,name,L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,w,h,(HWND)parent,nullptr,self(),nullptr); if(!n->h){ delete n; return nullptr; } ed->ui=n; SetWindowLongPtrW(n->h,GWLP_USERDATA,(LONG_PTR)n); n->size(w,h,scale); n->draw(); SetTimer(n->h,1,33,nullptr); return n; }
void nativeViewResize(void* v,int w,int h,float scale){ NV* n=(NV*)v; if(w<1||h<1) return; SetWindowPos(n->h,nullptr,0,0,w,h,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE); n->size(w,h,scale); for(auto& l:n->ed->layers) l.dirty=true; n->draw(); }
void nativeViewDestroy(void* v){ NV* n=(NV*)v; KillTimer(n->h,1); n->closeText(); n->ed->ui=nullptr; SetWindowLongPtrW(n->h,GWLP_USERDATA,0); if(GetCapture()==n->h) ReleaseCapture(); DestroyWindow(n->h); if(n->back) DeleteObject(n->back); delete n; }
