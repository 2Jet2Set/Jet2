// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   The device; claims checked against the 4134 XBE.  The failure path of
   Direct3D_CreateDevice only calls UnInit. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define DEFAULT_PUSH_BUFFER_SIZE 0x80000
#define DEFAULT_PUSH_BUFFER_SEGMENT_SIZE 0x8000
#define STATE_PUREDEVICE 0x10

namespace D3D {

//----------------------------------------------------------------------------
// Global device object.

// Address: 0x0019B200
CDevice g_Device;

// Address: 0x0019DCE0 (D3D8::D3D_g_pDevice)
}
namespace D3D8 {
D3D::CDevice* D3D_g_pDevice;

// Address: 0x0019DCE4
DWORD* D3D_g_pPushBuffer;
}
namespace D3D {
using D3D8::D3D_g_pDevice;
using D3D8::D3D_g_pPushBuffer;

// Sets the push buffer and segment sizes used by the next CreateDevice.

// Address: 0x0018E440
// Status: matching
extern "C"
void WINAPI Direct3D_SetPushBufferSize(
    DWORD PushBufferSize,
    DWORD KickOffSize)
{
    CDevice::m_PushBufferSize = PushBufferSize;
    CDevice::m_PushSegmentSize = KickOffSize;
}

//----------------------------------------------------------------------------
// Direct3D_CreateDevice

// Address: 0x0018E460
// Status: matching
extern "C"
HRESULT WINAPI Direct3D_CreateDevice(
    UINT Adapter,
    DWORD DeviceType,
    void *pUnused,
    DWORD Flags,
    D3DPRESENT_PARAMETERS *pPresentationParams,
    CDevice **ppNewInterface)
{
    COUNT_API(API_DIRECT3D_CREATEDEVICE);

    HRESULT ret;

    // If the push buffer size was not set by the title then use our defaults.

    if (!CDevice::m_PushBufferSize)
    {
        CDevice::m_PushBufferSize = DEFAULT_PUSH_BUFFER_SIZE;
    }

    if (!CDevice::m_PushSegmentSize)
    {
        CDevice::m_PushSegmentSize = DEFAULT_PUSH_BUFFER_SEGMENT_SIZE;
    }

    CDevice* pDevice = &g_Device;

    D3D_g_pDevice = pDevice;
    D3D_g_pPushBuffer = (DWORD*) pDevice;

    pDevice->m_cRefs = 1;

    pDevice->m_StateFlags |= (Flags & STATE_PUREDEVICE);

    // Handle stuff common to both CreateDevice() and Reset():

    ret = pDevice->Init(pPresentationParams);

    if (FAILED(ret))
    {
        pDevice->UnInit();

        return ret;
    }

    if (ppNewInterface)
    {
        *ppNewInterface = pDevice;
    }

    return S_OK;
}

}
