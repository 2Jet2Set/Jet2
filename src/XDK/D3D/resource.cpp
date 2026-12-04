// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   D3D resource handling, checked against the 4134 XBE. /Gz reproduces the library helper calls and stack cleanup. */
#include "segments.h"
#include "../Win32.h"
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define D3DCOMMON_REFCOUNT_MASK 0xffff
#define D3DCOMMON_INTREFCOUNT_MASK 0x780000
#define D3DCOMMON_INTREFCOUNT_SHIFT 19
#define D3DCOMMON_TYPE_MASK 0x70000
#define D3DCOMMON_TYPE_VERTEXBUFFER 0x00000
#define D3DCOMMON_TYPE_INDEXBUFFER 0x10000
#define D3DCOMMON_TYPE_PUSHBUFFER 0x20000
#define D3DCOMMON_TYPE_PALETTE 0x30000
#define D3DCOMMON_TYPE_TEXTURE 0x40000
#define D3DCOMMON_TYPE_SURFACE 0x50000
#define D3DCOMMON_TYPE_FIXUP 0x60000
#define D3DCOMMON_VIDEOMEMORY 0
#define D3DSURFACE_OWNSMEMORY 0x80000000
#define D3DPUSHBUFFER_RUN_USING_CPU_COPY 0x80000000
#define DBG_CHECK(x) 0
#define DXGRIP(x) ((void)0)
#define D3DSPD_IUNKNOWN 1
#define D3DFORMAT_CUBEMAP 4
#define D3DFORMAT_DIMENSION_MASK 0xf0
#define D3DFORMAT_DIMENSION_SHIFT 4
#define CHECK(a,b) ((void)0)
#define ASSERT(x) ((void)0)
#define ASSERTMSG(x,y) ((void)0)
#define COUNT_API(x) ((void)0)
#define NODEFAULT(x) __assume(0)
#define WINAPI __stdcall
#define NULL 0
enum D3DRESOURCETYPE {
    D3DRTYPE_SURFACE = 1, D3DRTYPE_VOLUME = 2, D3DRTYPE_TEXTURE = 3,
    D3DRTYPE_VOLUMETEXTURE = 4, D3DRTYPE_CUBETEXTURE = 5,
    D3DRTYPE_VERTEXBUFFER = 6, D3DRTYPE_INDEXBUFFER = 7,
    D3DRTYPE_PUSHBUFFER = 8, D3DRTYPE_PALETTE = 9, D3DRTYPE_FIXUP = 10
};
#include "d3d8.h"
namespace D3D {
extern "C" ULONG __stdcall D3DResource_AddRef(D3DResource *);
extern "C" ULONG __stdcall D3DResource_Release(D3DResource *);
}
inline ULONG D3DResource::AddRef() { return D3D::D3DResource_AddRef(this); }
inline ULONG D3DResource::Release() { return D3D::D3DResource_Release(this); }
struct GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; };
#include "../unknwn.h"
extern "C" void * __stdcall LocalFree(void *);
// The loaded import slot at 0x1C404C holds the kernel function pointer.
extern "C" __declspec(dllimport) void __stdcall MmFreeContiguousMemory(void *);
namespace D3D {
struct PrivateDataNode {
 PrivateDataNode *pNext;
 void *pObject;
 GUID guid;
 DWORD size, flags;
 union { IUnknown *pUnknown; BYTE Data[1]; };
};
// Address: 0x0019E330
static PrivateDataNode *g_pPrivateData;
inline DWORD GetGPUAddress(void *p) { return (DWORD)p & 0x03ffffff; }
inline void *GetWriteCombinedAddress(DWORD offset) { return (void *)(offset | 0x80000000); }
inline void *GetVideoAddress(DWORD offset) { return (void *)(offset | 0x80000000); }
inline void FreeContiguousMemory(void *p) { MmFreeContiguousMemory(p); }
inline void MemFree(void *p) { LocalFree(p); }
void __stdcall BlockOnResource(D3DResource *);
void __stdcall CleanPrivateData(void *);
void __stdcall DestroyResource(D3DResource *);
namespace PixelJar {
inline D3DBaseTexture *GetParent(D3DResource *pResource) {
 if ((pResource->Common & D3DCOMMON_TYPE_MASK)==D3DCOMMON_TYPE_SURFACE)
  return ((D3DSurface *)pResource)->Parent;
 return NULL;
}
}
__forceinline void InternalAddRef(D3DResource *pResource) { pResource->Common += (1 << D3DCOMMON_INTREFCOUNT_SHIFT); }
__forceinline void InternalRelease(D3DResource *pResource) {
 pResource->Common -= (1 << D3DCOMMON_INTREFCOUNT_SHIFT);
 if ((pResource->Common & (D3DCOMMON_INTREFCOUNT_MASK | D3DCOMMON_REFCOUNT_MASK)) == 0)
  DestroyResource(pResource);
}

// Address: 0x00192740
// Status: matching
void CleanPrivateData
(
    void *p
)
{
    PrivateDataNode *pNode = g_pPrivateData;
    PrivateDataNode **ppPrev = &g_pPrivateData;

    while (pNode != NULL)
    {
        if (pNode->pObject == p)
        {
            *ppPrev = pNode->pNext;

            if (pNode->flags & D3DSPD_IUNKNOWN)
            {
                pNode->pUnknown->Release();
            }

            MemFree(pNode);

            pNode = *ppPrev;
        }
        else
        {
            ppPrev = &pNode->pNext;
            pNode = pNode->pNext;
        }
    }
}

// Address: 0x00192790
// Status: matching
extern "C"
D3DRESOURCETYPE WINAPI D3DResource_GetType
(
    D3DResource *pResource
)
{
    COUNT_API(API_D3DRESOURCE_GETTYPE);
    CHECK(pResource, "D3DResource_GetType");

    DWORD Type = pResource->Common & D3DCOMMON_TYPE_MASK;

    switch(Type)
    {
    case D3DCOMMON_TYPE_VERTEXBUFFER:
        return D3DRTYPE_VERTEXBUFFER;

    case D3DCOMMON_TYPE_INDEXBUFFER:
        return D3DRTYPE_INDEXBUFFER;

    case D3DCOMMON_TYPE_PUSHBUFFER:
        return D3DRTYPE_PUSHBUFFER;

    case D3DCOMMON_TYPE_FIXUP:
        return D3DRTYPE_FIXUP;

    case D3DCOMMON_TYPE_PALETTE:
        return D3DRTYPE_PALETTE;

    case D3DCOMMON_TYPE_TEXTURE:
        {
            DWORD Format = ((D3DBaseTexture *)pResource)->Format;

            if (Format & D3DFORMAT_CUBEMAP)
            {
                return D3DRTYPE_CUBETEXTURE;
            }
            else if ((Format & D3DFORMAT_DIMENSION_MASK) > (2 << D3DFORMAT_DIMENSION_SHIFT))
            {
                return D3DRTYPE_VOLUMETEXTURE;
            }
            else
            {
                return D3DRTYPE_TEXTURE;
            }
        }

    case D3DCOMMON_TYPE_SURFACE:
        {
            DWORD Format = ((D3DPixelContainer *)pResource)->Format;

            if ((Format & D3DFORMAT_DIMENSION_MASK) > (2 << D3DFORMAT_DIMENSION_SHIFT))
            {
                return D3DRTYPE_VOLUME;
            }
            else
            {
                return D3DRTYPE_SURFACE;
            }
        }

    default:
        NODEFAULT("D3DResource_GetType - unknown type\n");

        return (D3DRESOURCETYPE)0;
    }
}

// Address: 0x00192820
// Status: matching
BYTE *GetDataFromResource
(
    D3DResource *pResource
)
{
    if (pResource->Common & D3DCOMMON_VIDEOMEMORY)
    {
        return (BYTE *)GetVideoAddress(pResource->Data);
    }
    else
    {
        return (BYTE *)GetWriteCombinedAddress(pResource->Data);
    }
}

// Address: 0x00192830
// Status: matching
void DestroyResource(
    D3DResource *pResource
    )
{
    if (DBG_CHECK(!(pResource->Common & D3DCOMMON_D3DCREATED)))
    {
        DXGRIP("DestroyResource - The reference count of a non-d3d created resource went to zero.");
    }

    DWORD Type = pResource->Common & D3DCOMMON_TYPE_MASK;

    // Make sure this object isn't being used by the GPU.  We will always
    // block, it is the caller's responsibility to check to see if this
    // object may be freed before releasing this if they do not want
    // to block.
    //
    // There is no need to do this for a surface that does not
    // own its memory.
    //
    if (Type != D3DCOMMON_TYPE_SURFACE || pResource->Common & D3DSURFACE_OWNSMEMORY)
    {
        BlockOnResource(pResource);
    }

    // If anybody actually uses the private data then we should
    // use a bit on the object to see if any private data has been
    // set on it or not.  Otherwise we'll walk the whole private data
    // list each time an object is destroyed.
    //
    CleanPrivateData(pResource);

    // Get rid of our data.  The data for an index buffer is allocated
    // directly with the header.
    //
    if (Type == D3DCOMMON_TYPE_SURFACE)
    {
        if (pResource->Common & D3DSURFACE_OWNSMEMORY)
        {
            FreeContiguousMemory(GetWriteCombinedAddress(pResource->Data));
        }
    }

    else if (Type == D3DCOMMON_TYPE_PUSHBUFFER)
    {
        if (!(pResource->Common & D3DPUSHBUFFER_RUN_USING_CPU_COPY))
        {
            // A push-buffers always has a virtual address for 'Data':
            FreeContiguousMemory((void*) pResource->Data);
        }
    }
    else if ((Type != D3DCOMMON_TYPE_INDEXBUFFER) &&
             (Type != D3DCOMMON_TYPE_FIXUP))
    {
        FreeContiguousMemory(GetWriteCombinedAddress(pResource->Data));
    }

    // Destroy the header.
    MemFree(pResource);
}

// Address: 0x001928D0
// Status: matching
BOOL IsResourceSetInDevice(
    D3DResource *pResource
    )
{
    CHECK(pResource, "IsResourceSetInDevice");

    if (pResource->Common & D3DCOMMON_INTREFCOUNT_MASK)
    {
        return TRUE;
    }

    if ((pResource->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE)
    {
        D3DBaseTexture *pParent = PixelJar::GetParent((D3DPixelContainer *)pResource);

        if (pParent && (pParent->Common & D3DCOMMON_INTREFCOUNT_MASK))
        {
            return TRUE;
        }
    }

    return FALSE;
}

// Address: 0x00192910
// Status: matching
void InternalAddRefSurface(
    D3DResource *pResource
    )
{
    ASSERT((pResource->Common & D3DCOMMON_INTREFCOUNT_MASK) != D3DCOMMON_INTREFCOUNT_MASK);
    ASSERT((pResource->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE);

    // If the resource being referenced is a surface then we also need
    // to increment the refcount on its parent.  We only do this once.
    //
    if (!(pResource->Common & D3DCOMMON_INTREFCOUNT_MASK))
    {
        D3DBaseTexture *pParent = PixelJar::GetParent((D3DPixelContainer *)pResource);

        if (pParent)
        {
            InternalAddRef(pParent);
        }
    }

    pResource->Common += (1 << D3DCOMMON_INTREFCOUNT_SHIFT);
}

// Address: 0x00192950
// Status: matching
extern "C"
ULONG WINAPI D3DResource_AddRef
(
    D3DResource *pResource
)
{
    COUNT_API(API_D3DRESOURCE_ADDREF);
    CHECK(pResource, "D3DResource_AddRef");

    ASSERT(D3DCOMMON_REFCOUNT_MASK == 0x0000FFFF);

    // If the resource being referenced is a surface then we also need
    // to increment the refcount on its parent.  We only do this once.
    //
    if ((pResource->Common & D3DCOMMON_REFCOUNT_MASK) == 0)
    {
        if ((pResource->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE)
        {
            D3DBaseTexture *pParent = PixelJar::GetParent((D3DPixelContainer *)pResource);

            if (pParent)
            {
                pParent->AddRef();
            }
        }
    }

    ASSERTMSG((pResource->Common & D3DCOMMON_REFCOUNT_MASK) != D3DCOMMON_REFCOUNT_MASK,
              "D3DResource_AddRef overflow - was a Release() forgotten somewhere?");

    return ++pResource->Common & D3DCOMMON_REFCOUNT_MASK;
}

// Address: 0x00192990
// Status: matching
extern "C"
ULONG WINAPI D3DResource_Release
(
    D3DResource *pResource
)
{
    COUNT_API(API_D3DRESOURCE_RELEASE);
    CHECK(pResource, "D3DResource_Release");

    ASSERT(D3DCOMMON_REFCOUNT_MASK == 0x0000FFFF);

    if ((pResource->Common & D3DCOMMON_REFCOUNT_MASK) == 1)
    {
        // If this is the last external release from a surface then we need
        // to release its external reference on the parent.
        //
        if ((pResource->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE)
        {
            D3DBaseTexture *pParent = PixelJar::GetParent((D3DPixelContainer *)pResource);

            if (pParent)
            {
                pParent->Release();
            }
        }

        // Only destroy this if the internal refcount is zero.
        if ((pResource->Common & D3DCOMMON_INTREFCOUNT_MASK) == 0)
        {
            DestroyResource(pResource);

            return 0;
        }
    }

    ASSERTMSG((pResource->Common & D3DCOMMON_REFCOUNT_MASK) != 0,
              "D3DResource_Release underflow - was an AddRef() forgotten somewhere?");

    return --pResource->Common & D3DCOMMON_REFCOUNT_MASK;
}

// Register a resource relative to its containing allocation. Push buffers
// retain a virtual address; other resources use the physical GPU offset.
// Address: 0x001929E0
// Status: matching
extern "C" VOID WINAPI D3DResource_Register(D3DResource *pResource, void *pBase)
{
    DWORD type = pResource->Common & D3DCOMMON_TYPE_MASK;
    void *pMemory = (BYTE *)pBase + pResource->Data;
    if (type == D3DCOMMON_TYPE_PUSHBUFFER)
        pResource->Data = (DWORD)pMemory;
    else
        pResource->Data = GetGPUAddress(pMemory);
}

// Address: 0x00192A10
// Status: matching
void InternalReleaseSurface(
    D3DResource *pResource
    )
{
    ASSERT((pResource->Common & D3DCOMMON_INTREFCOUNT_MASK) != 0);
    ASSERT((pResource->Common & D3DCOMMON_TYPE_MASK) == D3DCOMMON_TYPE_SURFACE);

    if ((pResource->Common & D3DCOMMON_INTREFCOUNT_MASK) == (1 << D3DCOMMON_INTREFCOUNT_SHIFT))
    {
        // If this is the last internal release from a surface then we need
        // to release its internal reference on the parent.
        //
        D3DBaseTexture *pParent = PixelJar::GetParent((D3DPixelContainer *)pResource);

        if (pParent)
        {
            InternalRelease(pParent);
        }

        // Only destroy this if the external refcount is zero.
        if ((pResource->Common & D3DCOMMON_REFCOUNT_MASK) == 0)
        {
            DestroyResource(pResource);

            return;
        }
    }

    pResource->Common -= (1 << D3DCOMMON_INTREFCOUNT_SHIFT);
}

}
