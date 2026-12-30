#pragma once
// Files by UTF-8 name, the same on Mac, Linux and Windows
#include <cstdio>
#include <string>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
inline std::wstring wide(const std::string& s){ const int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0); std::wstring w(n,0); if(n) MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),&w[0],n); return w; }
inline std::string narrow(const std::wstring& w){ const int n=WideCharToMultiByte(CP_UTF8,0,w.data(),(int)w.size(),nullptr,0,nullptr,nullptr); std::string s(n,0); if(n) WideCharToMultiByte(CP_UTF8,0,w.data(),(int)w.size(),&s[0],n,nullptr,nullptr); return s; }
inline FILE* openFile(const std::string& p,const char* m){ return _wfopen(wide(p).c_str(),*m=='w'?L"wb":L"rb"); }
inline void makeFolder(const std::string& d){ for(size_t i=1;i<=d.size();i++) if(i==d.size()||d[i]=='/') CreateDirectoryW(wide(d.substr(0,i)).c_str(),nullptr); }
inline bool removeFile(const std::string& p){ return DeleteFileW(wide(p).c_str())!=0; }
inline bool renameFile(const std::string& a,const std::string& b){ return MoveFileExW(wide(a).c_str(),wide(b).c_str(),MOVEFILE_REPLACE_EXISTING)!=0; }
inline std::vector<std::string> listFolder(const std::string& d){ std::vector<std::string> r; WIN32_FIND_DATAW f; HANDLE h=FindFirstFileW(wide(d+"/*").c_str(),&f); if(h==INVALID_HANDLE_VALUE) return r; do r.push_back(narrow(f.cFileName)); while(FindNextFileW(h,&f)); FindClose(h); return r; }
inline std::string presetRoot(){ wchar_t b[1024]; const DWORD n=GetEnvironmentVariableW(L"APPDATA",b,1024); std::string s=n&&n<1024?narrow(std::wstring(b,n)):"C:/"; for(char& c:s) if(c=='\\') c='/'; return s+"/COPYCOW/NOSE RING"; }
#else
#include <cstdlib>
#include <dirent.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>
inline FILE* openFile(const std::string& p,const char* m){ return fopen(p.c_str(),m); }
inline void makeFolder(const std::string& d){ for(size_t i=1;i<=d.size();i++) if(i==d.size()||d[i]=='/') mkdir(d.substr(0,i).c_str(),0755); }
inline bool removeFile(const std::string& p){ return unlink(p.c_str())==0; }
inline bool renameFile(const std::string& a,const std::string& b){ return rename(a.c_str(),b.c_str())==0; }
inline std::vector<std::string> listFolder(const std::string& d){ std::vector<std::string> r; DIR* q=opendir(d.c_str()); if(!q) return r; while(dirent* e=readdir(q)) r.push_back(e->d_name); closedir(q); return r; }
inline std::string presetRoot(){ const char* h=getenv("HOME"); if(!h||!*h){ passwd* p=getpwuid(getuid()); h=p?p->pw_dir:"/tmp"; } return std::string(h)+"/Library/Audio/Presets/COPYCOW/NOSE RING"; }
#endif
