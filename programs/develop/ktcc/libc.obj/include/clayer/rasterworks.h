#ifndef KOLIBRI_RASTERWORKS_H
#define KOLIBRI_RASTERWORKS_H

#include <stddef.h>

void __stdcall DLLAPI(drawText, void* canvas, int x, int y, const char* string, int charQuantity, int fontColor, int params);
int __stdcall DLLAPI(countUTF8Z, const char* string, int byteQuantity) __asm__("cntUTF-8");
int __stdcall DLLAPI(charsFit, int areaWidth, int charHeight);
int __stdcall DLLAPI(strWidth, int charQuantity, int charHeight);

#endif /* KOLIBRI_RASTERWORKS_H */