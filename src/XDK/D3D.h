/* JSRF Decompilation: XDK/D3D.h
Direct3D8 declarations.
*/

#ifndef D3D_H
#define D3D_H

#include "Win32.h"


#ifdef __cplusplus
extern "C" {
#endif


struct D3DVECTOR  {
	float x, y, z   ;
};

struct D3DRECT {
	LONG x1, y1, x2, y2;
};

struct D3DVBLANKDATA {
	DWORD VBlank;
	DWORD Swap;
	DWORD Flags;
};


typedef void (__cdecl *D3DVBLANKCALLBACK)(D3DVBLANKDATA * pData);


#ifdef __cplusplus
}
#endif


#endif
