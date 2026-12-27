#pragma once
#include <cmath>
#include <algorithm>
#include <memory>
#include <array>
#include <vector>
namespace juce{template<class T>T jmin(T a,T b){return a<b?a:b;}template<class T>T jmax(T a,T b){return a>b?a:b;}template<class T>T jmin(T a,T b,T c){return jmin(a,jmin(b,c));}template<class T>T jmax(T a,T b,T c){return jmax(a,jmax(b,c));}
template<class T>T jlimit(T a,T b,T x){return x<a?a:x>b?b:x;}template<class T>T jmap(T x,T a,T b){return a+x*(b-a);}inline int roundToInt(double x){return (int)std::lround(x);}
namespace dsp{template<class T>struct Oversampling{static const int filterHalfBandFIREquiripple=0;Oversampling(size_t,size_t,int,bool,bool){}void initProcessing(size_t){}void reset(){}double getLatencyInSamples(){return 0;}};}}
