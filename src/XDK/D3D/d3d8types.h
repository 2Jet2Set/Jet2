/* Types of the XDK's d3d8types.h that MUSASHI's graphics (MGameGL.hpp) and the Direct3D library (device.h) both use.
Each of the two defines D3DVECTOR ahead of it; the game's D3D.h, which has D3DVECTOR, D3DRECT and D3DVBLANKDATA of its
own, does not include it, so the game's units see the declarations they always did. */
#ifndef D3D8TYPES_H
#define D3D8TYPES_H

#include "d3dfmt.h"

struct D3DSurface;

// The presentation parameters of a device
// Layout: stand-in (a cut-down hand-made copy of the SDK header's types, with handles and enums as plain words)
struct D3DPRESENT_PARAMETERS {
	UINT         BackBufferWidth;
	UINT         BackBufferHeight;
	D3DFORMAT    BackBufferFormat;
	UINT         BackBufferCount;
	DWORD        MultiSampleType;
	DWORD        SwapEffect;
	void *       hDeviceWindow;
	BOOL         Windowed;
	BOOL         EnableAutoDepthStencil;
	D3DFORMAT    AutoDepthStencilFormat;
	DWORD        Flags;
	UINT         FullScreen_RefreshRateInHz;
	UINT         FullScreen_PresentationInterval;
	D3DSurface * BufferSurfaces[3];
	D3DSurface * DepthStencilSurface;
};

struct POINT {
	LONG x, y;
};

typedef struct tagRECT {
	LONG left, top, right, bottom;
} RECT;

typedef struct _D3DMATRIX
{
    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
} D3DMATRIX;

struct D3DCOLORVALUE {
	float r, g, b, a;
};

struct D3DMATERIAL8 {
	D3DCOLORVALUE Diffuse;
	D3DCOLORVALUE Ambient;
	D3DCOLORVALUE Specular;
	D3DCOLORVALUE Emissive;
	float         Power;
};

struct D3DLIGHT8 {
	DWORD         Type;
	D3DCOLORVALUE Diffuse;
	D3DCOLORVALUE Specular;
	D3DCOLORVALUE Ambient;
	D3DVECTOR     Position;
	D3DVECTOR     Direction;
	float         Range;
	float         Falloff;
	float         Attenuation0;
	float         Attenuation1;
	float         Attenuation2;
	float         Theta;
	float         Phi;
};

struct D3DGAMMARAMP {
	BYTE red[256];
	BYTE green[256];
	BYTE blue[256];
};

struct D3DRASTER_STATUS {
	BOOL InVBlank;
	UINT ScanLine;
};

struct D3DVIEWPORT8 {
	DWORD X, Y, Width, Height;
	float MinZ, MaxZ;
};

// A tile of the device
struct D3DTILE {
	DWORD Flags;
	void * pMemory;
	DWORD Size;
	DWORD Pitch;
	DWORD ZStartTag;
	DWORD ZOffset;
};

#endif
