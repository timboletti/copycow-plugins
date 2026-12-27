#pragma once
#include <cstddef>
class Editor;
const void* displayFontData(size_t* n);
bool nativeViewSupported(const char* type);
void* nativeViewCreate(void* parent,Editor* ed,int w,int h,float scale);
void nativeViewDestroy(void* v);
void nativeViewResize(void* v,int w,int h,float scale);
