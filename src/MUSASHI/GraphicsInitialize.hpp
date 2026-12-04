/* Graphics initialization and resource bookkeeping, continuation of MGameGL. */
#ifndef GRAPHICSINITIALIZE_HPP
#define GRAPHICSINITIALIZE_HPP
#include "MGameGL.hpp"
// rint of MMath.hpp (the header clashes with the library declarations below)
int __cdecl rint(float x);

#include "MGLCLASS.hpp"
// Aligned: a function that uses it and reads a stack parameter keeps a frame pointer (setTransform)
// Layout: stand-in (an alignment declared on the extern alone, only to keep a frame pointer in its users)
extern __declspec(align(32)) D3DMATRIX g_identityMatrix;
extern DWORD g_memoryFormats[16];
extern DWORD g_swizzledFormats[16];
extern BYTE g_volumeFormatSupported[22];
extern DWORD g_recreating;
extern void ** g_resources;
extern UINT g_resourceCount;

// The device capabilities as getCapabilities hands them out: D3DCAPS8 (0xD4 bytes) followed by the number of
// display modes and one packed word for each (PackDisplayMode).
struct MGLCaps : D3DCAPS8 {
	UINT  modeCount;        // 0xD4
	DWORD modes[1];         // 0xD8
};
// The tables of QueryCaps: a Direct3D constant (value) and the capability bit that says it is
// supported (mask), in the [.data] of this object.
struct CapBit { DWORD mask; DWORD value; };
// Capability bit tables of CMGameGL::getCapabilities.
extern CapBit g_textureOpCapBits[26];
extern CapBit g_stencilOpCapBits[8];
extern CapBit g_addressCapBits[3];
extern CapBit g_textureFilterCapBits[4];
extern CapBit g_blendCapBits[10];
extern CapBit g_compareCapBits[8];
extern CapBit g_cullCapBits[3];

typedef HRESULT (__stdcall * AdapterModeCallback)(D3DDISPLAYMODE * mode, UINT index, void * context);
HRESULT __cdecl EnumerateDisplayModes(void * adapter, AdapterModeCallback callback, void * context);
HRESULT __stdcall CountDisplayMode(D3DDISPLAYMODE * mode, UINT index, void * context);
HRESULT __stdcall PackDisplayMode(D3DDISPLAYMODE * mode, UINT index, void * context);

// Layout: stand-in (a hand-made vtable with padded slots, cast over the resource objects where their class belongs)
struct GraphicsResourceVtbl { void * unusedSlots_0x00[2]; ULONG (__stdcall * Release)(void * self); };
struct GraphicsResource { GraphicsResourceVtbl * vtable; };

#include "MMath.hpp"
unsigned int * __stdcall MMath_ExportLibrary();
#include "MMatrix.hpp"
struct SMVersion * __stdcall MMatrix_ExportLibrary();
void __fastcall nop(CMGameGL * self);
// Layout: stand-in (a made-up class whose empty methods stand for folded empty bodies)
struct LTCG { void Nop0Arg(); static void __stdcall Nop1Arg(void * unused); };
float __cdecl fmax(float a, float b);
float __cdecl FloatPow(float x, float exponent);
void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * vector, float scalar);
void __fastcall vSum(D3DVECTOR * out, D3DVECTOR * a, D3DVECTOR * b);
void __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * a, D3DVECTOR * b);
float __fastcall vNorm(D3DVECTOR * vector);
void __fastcall vAddProd(D3DVECTOR * out, D3DVECTOR * vector, float scalar);
void __fastcall TransformNormal(float * out, float * vector);
int ROUND(float value);
#endif
