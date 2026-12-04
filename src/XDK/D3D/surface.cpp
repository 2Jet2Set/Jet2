// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Surfaces; claims checked against the 4134 XBE. D3DSurface_GetContainer and CreateSurfaceWithContiguousHeader
   are not referenced by this title and are absent from the XBE. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define D3DCOMMON_TYPE_SURFACE 0x00050000
#define D3DCOMMON_VIDEOMEMORY 0x00000000
#define D3DCOMMON_D3DCREATED 0x01000000
#define D3DSURFACE_OWNSMEMORY 0x80000000
#define D3DSURFACE_ALIGNMENT 64
#define AGP_APERTURE_BYTES (128 * 1024 * 1024)
#define PAGE_WRITECOMBINE 0x00000400
#define PAGE_READWRITE 0x00000004
#define D3DCUBEMAP_FACE_POSITIVE_X ((D3DCUBEMAP_FACES)0)

typedef struct _D3DSURFACE_DESC D3DSURFACE_DESC;
typedef struct _D3DLOCKED_RECT D3DLOCKED_RECT;
enum _D3DCUBEMAP_FACES;
typedef enum _D3DCUBEMAP_FACES D3DCUBEMAP_FACES;

extern "C" void * __stdcall GlobalAlloc(UINT, SIZE_T);
extern "C" void * __stdcall LocalFree(void *);
extern "C" __declspec(dllimport) void * __stdcall MmAllocateContiguousMemoryEx(
    ULONG NumberOfBytes, ULONG LowestAcceptableAddress, ULONG HighestAcceptableAddress,
    ULONG Alignment, ULONG Protect);

namespace D3D { namespace PixelJar {
void __stdcall Get2DSurfaceDesc(D3DPixelContainer *pPixels, UINT Level, D3DSURFACE_DESC *pDesc);
void __stdcall Lock2DSurface(D3DPixelContainer *pPixels, D3DCUBEMAP_FACES FaceType, UINT Level,
                             D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags);
} }

namespace D3D {

inline void *MemAlloc(DWORD Size) { return GlobalAlloc(0x40, Size); }
inline void MemFree(void *p) { LocalFree(p); }
inline void *AllocateContiguousMemory(DWORD Size, DWORD Alignment)
{
    return MmAllocateContiguousMemoryEx(Size, 0, AGP_APERTURE_BYTES - 1, Alignment,
                                        PAGE_READWRITE | PAGE_WRITECOMBINE);
}

namespace PixelJar {
DWORD __stdcall EncodeFormat(DWORD Width, DWORD Height, DWORD Depth, DWORD Levels,
                             D3DFORMAT D3DFormat, DWORD Usage, bool isCubeMap,
                             bool isVolumeTexture, DWORD *pFormat, DWORD *pSize);
}

// Address: 0x0018E730
// Status: matching
extern "C"
void WINAPI D3DSurface_GetDesc(
    D3DSurface *pSurface,
    D3DSURFACE_DESC   *pDesc)
{
    COUNT_API(API_D3DSURFACE_GETDESC);

    D3D::PixelJar::Get2DSurfaceDesc(pSurface,
                           0,
                           pDesc);
}

// Address: 0x0018E750
// Status: matching
extern "C"
void WINAPI D3DSurface_LockRect(
    D3DSurface *pSurface,
    D3DLOCKED_RECT    *pLockedRect,
    CONST RECT        *pRect,
    DWORD Flags)
{
    COUNT_API(API_D3DSURFACE_LOCKRECT);

    // This code is shared between normal textures and cube maps.
    D3D::PixelJar::Lock2DSurface(pSurface,
                        D3DCUBEMAP_FACE_POSITIVE_X,
                        0,
                        pLockedRect,
                        pRect,
                        Flags);
}

// Creates a surface that wraps part of a texture.
//
// Address: 0x0018E770
// Status: matching
HRESULT CreateSurfaceOfTexture(
    DWORD Format,
    DWORD Size,
    D3DBaseTexture *pParent,
    void *pvData,
    D3DSurface **ppSurface
    )
{
    D3DSurface *pSurface;

    // Allocate the memory for the header.
    pSurface = (D3DSurface *)MemAlloc(sizeof(D3DSurface));

    if (!pSurface)
    {
        return E_OUTOFMEMORY;
    }

    // Fill in its fields.
    pSurface->Common  = /* initial refcount */ 1 | D3DCOMMON_TYPE_SURFACE | (pParent->Common & D3DCOMMON_VIDEOMEMORY) | D3DCOMMON_D3DCREATED;
    pSurface->Data    = GetGPUAddress(pvData);
    pSurface->Format  = Format;
    pSurface->Size    = Size;
    pSurface->Parent  = pParent;
    pSurface->Lock    = 0;

    pParent->AddRef();

    *ppSurface = pSurface;

    return S_OK;
}

// Initializes a pre-allocated surface.  These will not be a PO2 surface.
//
// Address: 0x0018E7D0
// Status: matching
void InitializeSurface(
    D3DSurface *pSurface,
    DWORD Format,
    DWORD Size,
    void *pvData)
{
    // Just fill it in.
    pSurface->Common  = /* initial refcount */ 1 | D3DCOMMON_TYPE_SURFACE | D3DCOMMON_VIDEOMEMORY | D3DCOMMON_D3DCREATED;
    pSurface->Data    = GetGPUAddress(pvData);
    pSurface->Format  = Format;
    pSurface->Size    = Size;
    pSurface->Parent  = NULL;
    pSurface->Lock    = 0;
}

// Creates a surface that has no owner.
//
// Address: 0x0018E800
// Status: matching
HRESULT CreateStandAloneSurface(
    DWORD Width,
    DWORD Height,
    D3DFORMAT D3DFormat,
    D3DSurface **ppSurface
    )
{
    D3DSurface *pSurface;

    DWORD Format;
    DWORD Size;
    DWORD MemorySize;

    void *pData;

    MemorySize = PixelJar::EncodeFormat(Width,
                                        Height,
                                        1,
                                        1,
                                        D3DFormat,
                                        0,
                                        false,
                                        false,
                                        &Format,
                                        &Size);

    // Allocate the memory for the header.
    pSurface = (D3DSurface *)MemAlloc(sizeof(D3DSurface));
    if (!pSurface)
    {
        return E_OUTOFMEMORY;
    }

    // Allocate the data.
    pData = AllocateContiguousMemory(MemorySize, D3DSURFACE_ALIGNMENT);
    if (!pData)
    {
        MemFree(pSurface);
        return E_OUTOFMEMORY;
    }

    // Fill in its fields.  We just whack them in instead of going through a
    // helper.
    pSurface->Common  = /* initial refcount */ 1 | D3DSURFACE_OWNSMEMORY | D3DCOMMON_TYPE_SURFACE | D3DCOMMON_VIDEOMEMORY | D3DCOMMON_D3DCREATED;
    pSurface->Data    = GetGPUAddress(pData);
    pSurface->Format  = Format;
    pSurface->Size    = Size;
    pSurface->Parent  = NULL;
    pSurface->Lock    = 0;

    *ppSurface = pSurface;

    return S_OK;
}

}
