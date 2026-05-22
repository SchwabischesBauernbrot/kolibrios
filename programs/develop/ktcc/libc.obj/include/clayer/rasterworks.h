#ifndef KOLIBRI_RASTERWORKS_H
#define KOLIBRI_RASTERWORKS_H

#include <stddef.h>

#ifdef _BUILD_DLL
#ifndef RASTERWORKS_LIB_PATH_DEFINED
const static char __RASTERWORKS_LIB_PATH[] = "/sys/lib/RASTERWORKS.obj";
#endif
#define RASTERWORKS_DLLAPI(func, ...) DLLAPI(__RASTERWORKS_LIB_PATH, func, __VA_ARGS__)
#endif 


void __stdcall RASTERWORKS_DLLAPI(drawText, void* canvas, int x, int y, const char* string, int charQuantity, int fontColor, int params);
int __stdcall RASTERWORKS_DLLAPI(countUTF8Z, const char* string, int byteQuantity) __asm__("cntUTF-8");
int __stdcall RASTERWORKS_DLLAPI(charsFit, int areaWidth, int charHeight);
int __stdcall RASTERWORKS_DLLAPI(strWidth, int charQuantity, int charHeight);

#endif /* KOLIBRI_RASTERWORKS_H */