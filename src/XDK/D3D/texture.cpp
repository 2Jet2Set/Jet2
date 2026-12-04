// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Textures; claims checked against the 4134 XBE. Only the entry points the XBE contains are recovered (the
   cube-map and base-texture exports are not referenced by this title and
   were dropped by the linker). */
#include "segments.h"
#include "../Win32.h"
#include "device.h"

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define D3DCOMMON_TYPE_TEXTURE 0x00040000
#define D3DCOMMON_VIDEOMEMORY 0x00000000
#define D3DCOMMON_D3DCREATED 0x01000000
#define D3DFORMAT_BORDERSOURCE_COLOR 0x00000008
#define D3DUSAGE_BORDERSOURCE_TEXTURE 0x00010000
#define D3DTEXTURE_ALIGNMENT 128
#define AGP_APERTURE_BYTES (128 * 1024 * 1024)
#define PAGE_WRITECOMBINE 0x00000400
#define PAGE_READWRITE 0x00000004
#define D3DCUBEMAP_FACE_POSITIVE_X ((D3DCUBEMAP_FACES)0)

typedef struct _D3DSURFACE_DESC D3DSURFACE_DESC;
typedef struct _D3DLOCKED_RECT D3DLOCKED_RECT;
typedef struct _D3DLOCKED_BOX D3DLOCKED_BOX;
typedef struct _D3DBOX D3DBOX;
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
void __stdcall Lock3DSurface(D3DPixelContainer *pPixels, UINT Level,
                             D3DLOCKED_BOX *pLockedVolume, CONST D3DBOX *pBox, DWORD Flags);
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
void __stdcall FindSurfaceWithinTexture(D3DPixelContainer *pPixels, D3DCUBEMAP_FACES FaceType, UINT Level,
                                        BYTE **ppbData, DWORD *pRowPitch, DWORD *pSlicePitch,
                                        DWORD *pFormat, DWORD *pSize);
DWORD __stdcall EncodeFormat(DWORD Width, DWORD Height, DWORD Depth, DWORD Levels,
                             D3DFORMAT D3DFormat, DWORD Usage, bool isCubeMap,
                             bool isVolumeTexture, DWORD *pFormat, DWORD *pSize);
}

HRESULT __stdcall CreateSurfaceOfTexture(DWORD Format, DWORD Size, D3DBaseTexture *pParent,
                                         void *pvData, D3DSurface **ppSurface);

// Address: 0x0018E5D0
// Status: matching
extern "C"
void WINAPI D3DTexture_GetLevelDesc
(
    D3DTexture *pTexture,
    UINT Level,
    D3DSURFACE_DESC *pDesc
)
{
    COUNT_API(API_D3DTEXTURE_GETLEVELDESC);

    D3D::PixelJar::Get2DSurfaceDesc(pTexture,
                           Level,
                           pDesc);
}

// Address: 0x0018E5E0
// Status: matching
extern "C"
HRESULT WINAPI D3DTexture_GetSurfaceLevel
(
    D3DTexture *pTexture,
    UINT Level,
    D3DSurface **ppSurfaceLevel
)
{
    COUNT_API(API_D3DTEXTURE_GETSURFACELEVEL);

    BYTE *pbData;
    DWORD RowPitch, SlicePitch;
    DWORD Format, Size;

    // Find the memory for our texture.
    PixelJar::FindSurfaceWithinTexture(pTexture,
                                       D3DCUBEMAP_FACE_POSITIVE_X,
                                       Level,
                                       &pbData,
                                       &RowPitch,
                                       &SlicePitch,
                                       &Format,
                                       &Size);

    // Allocate the surface.
    return CreateSurfaceOfTexture(Format,
                                  Size,
                                  pTexture,
                                  pbData,
                                  ppSurfaceLevel);
}

// Address: 0x0018E630
// Status: matching
extern "C"
void WINAPI D3DTexture_LockRect
(
    D3DTexture *pTexture,
    UINT Level,
    D3DLOCKED_RECT *pLockedRect,
    CONST RECT *pRect,
    DWORD Flags
)
{
    COUNT_API(API_D3DTEXTURE_LOCKRECT);

    // This code is shared between normal textures and cube maps.
    D3D::PixelJar::Lock2DSurface(pTexture,
                        D3DCUBEMAP_FACE_POSITIVE_X,
                        Level,
                        pLockedRect,
                        pRect,
                        Flags);
}

// Address: 0x0018E660
// Status: matching
extern "C"
void WINAPI D3DVolumeTexture_LockBox
(
    D3DVolumeTexture *pTexture,
    UINT Level,
    D3DLOCKED_BOX *pLockedVolume,
    CONST D3DBOX *pBox,
    DWORD Flags
)
{
    COUNT_API(API_D3DVOLUMETEXURE_LOCKBOX);

    D3D::PixelJar::Lock3DSurface(pTexture,
                        Level,
                        pLockedVolume,
                        pBox,
                        Flags);
}

// Address: 0x0018E670
// Status: matching
HRESULT CreateTexture
(
    DWORD Width,
    DWORD Height,
    DWORD Depth,
    DWORD Levels,
    DWORD Usage,
    D3DFORMAT D3DFormat,
    bool isCubeMap,
    bool isVolumeTexture,
    D3DBaseTexture **ppTexture
)
{
    D3DBaseTexture *pTexture;
    void *pData;

    // Assume failure.
    *ppTexture = NULL;

    // Get the format, size and memory size of the texture.
    DWORD MemorySize;
    DWORD Format;
    DWORD Size;

    MemorySize = PixelJar::EncodeFormat(Width,
                                        Height,
                                        Depth,
                                        Levels,
                                        D3DFormat,
                                        0,
                                        isCubeMap,
                                        isVolumeTexture,
                                        &Format,
                                        &Size);

    if (Usage & D3DUSAGE_BORDERSOURCE_TEXTURE)
    {
        Format &= ~D3DFORMAT_BORDERSOURCE_COLOR;
    }

    // Allocate the memory for the header.
    pTexture = (D3DBaseTexture *)MemAlloc(sizeof(D3DBaseTexture));

    if (!pTexture)
    {
        return E_OUTOFMEMORY;
    }

    // Allocate the memory for the texture data.
    pData = AllocateContiguousMemory(MemorySize,
                                     D3DTEXTURE_ALIGNMENT);

    if (!pData)
    {
        MemFree(pTexture);
        return E_OUTOFMEMORY;
    }

    // Fill in its fields.  We just whack them in instead of going through a
    // helper.
    pTexture->Common  = /* initial refcount */ 1 | D3DCOMMON_TYPE_TEXTURE | D3DCOMMON_VIDEOMEMORY | D3DCOMMON_D3DCREATED;
    pTexture->Data    = GetGPUAddress(pData);
    pTexture->Format  = Format;
    pTexture->Size    = Size;
    pTexture->Lock    = 0;

    *ppTexture = pTexture;

    return S_OK;
}

}
