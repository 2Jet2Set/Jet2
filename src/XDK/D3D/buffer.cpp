// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Vertex and index buffers; claims checked against the 4134 XBE.  In 4134 an index buffer is
   a single GlobalAlloc block with the data inline after the 12 byte header;
   a vertex buffer header is a separate block from contiguous memory. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pusher.h"

// Layout: stand-in (the imports and the SDK's constants are declared by hand in this file; the library's source has them from its headers)
extern "C" void * __stdcall GlobalAlloc(UINT, SIZE_T);
extern "C" void * __stdcall LocalFree(void *);
extern "C" __declspec(dllimport) void * __stdcall MmAllocateContiguousMemoryEx(
    ULONG NumberOfBytes, ULONG LowestAcceptableAddress, ULONG HighestAcceptableAddress,
    ULONG Alignment, ULONG Protect);

#define PAGE_READWRITE 0x00000004
#define PAGE_WRITECOMBINE 0x00000400
#define GPTR 0x0040
#define D3DCOMMON_TYPE_VERTEXBUFFER 0x00000000
#define D3DCOMMON_TYPE_INDEXBUFFER 0x00010000
#define D3DCOMMON_VIDEOMEMORY 0x01000000
#define D3DLOCK_NOFLUSH 0x00000010
#define D3DLOCK_NOOVERWRITE 0x00000020
#define D3DLOCK_READONLY 0x00000080
#define NV097_WAIT_FOR_IDLE_ 0x1710


namespace D3D {
void WINAPI BlockOnNonSurfaceResource(D3DResource *pResource);
BYTE *WINAPI GetDataFromResource(D3DResource *pResource);
}

// Address: 0x00199720
// Status: matching
extern "C"
HRESULT WINAPI D3DDevice_CreateIndexBuffer(
    UINT Length,
    DWORD Usage,
    DWORD Format,
    DWORD Pool,
    D3DIndexBuffer **ppIndexBuffer)
{
    D3DIndexBuffer *pBuffer = (D3DIndexBuffer *)GlobalAlloc(0, sizeof(D3DIndexBuffer) + Length);

    if (!pBuffer)
    {
        return E_OUTOFMEMORY;
    }

    memset(pBuffer, 0, sizeof(D3DResource));

    pBuffer->Common = 1 | D3DCOMMON_TYPE_INDEXBUFFER | D3DCOMMON_VIDEOMEMORY;
    pBuffer->Data = (DWORD)(pBuffer + 1);

    *ppIndexBuffer = pBuffer;

    return S_OK;
}

// Address: 0x00199760
// Status: matching
extern "C"
HRESULT WINAPI D3DDevice_CreateVertexBuffer(
    UINT Length,
    DWORD Usage,
    DWORD FVF,
    DWORD Pool,
    D3DVertexBuffer **ppVertexBuffer)
{
    D3DVertexBuffer *pBuffer = (D3DVertexBuffer *)GlobalAlloc(GPTR, sizeof(D3DVertexBuffer));

    if (!pBuffer)
    {
        return E_OUTOFMEMORY;
    }

    void *pData = MmAllocateContiguousMemoryEx(Length, 0, 0x7ffffff, 0,
                                               PAGE_READWRITE | PAGE_WRITECOMBINE);

    if (!pData)
    {
        LocalFree(pBuffer);
        return E_OUTOFMEMORY;
    }

    pBuffer->Common = 1 | D3DCOMMON_TYPE_VERTEXBUFFER | D3DCOMMON_VIDEOMEMORY;
    pBuffer->Data = (DWORD)pData & 0x3ffffff;

    *ppVertexBuffer = pBuffer;

    return S_OK;
}

// Address: 0x001997C0
// Status: matching
extern "C"
void WINAPI D3DVertexBuffer_Lock(
    D3DVertexBuffer *pVertexBuffer,
    UINT OffsetToLock,
    UINT SizeToLock,
    BYTE **ppbData,
    DWORD Flags)
{
    if (!(Flags & D3DLOCK_NOFLUSH))
    {
        D3D::CDevice *pDevice = D3D8::D3D_g_pDevice;

        DWORD *pPush = pDevice->StartPush();

        Push1V(pPush, NV097_WAIT_FOR_IDLE_, 0);

        pDevice->EndPush(pPush + 2);
    }

    if (!(Flags & (D3DLOCK_NOOVERWRITE | D3DLOCK_READONLY)))
    {
        D3D::BlockOnNonSurfaceResource(pVertexBuffer);
    }

    *ppbData = D3D::GetDataFromResource(pVertexBuffer) + OffsetToLock;
}

// Address: 0x00199820
// Status: matching
extern "C"
DWORD WINAPI Direct3DCreate8(DWORD Unused)
{
    return 1;
}
