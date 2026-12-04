// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Adapter and device format enumeration; claims checked against the 4134 XBE.  The 4134 library has
   no CheckDisplayFormat helper: the format table (g_TextureFormat) flag
   tests are inline. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pixelcont.h"

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define AV_PACK_MASK 0x000000ff
#define AV_PACK_HDTV 0x00000004
#define AV_HDTV_MODE_MASK 0x000e0000
#define AV_REFRESH_MASK 0x00c00000
#define AV_FLAGS_60Hz 0x00400000
#define AV_FLAGS_WIDESCREEN 0x00010000
#define AV_FLAGS_HDTV_720p 0x00020000
#define AV_FLAGS_HDTV_1080i 0x00040000

#define FMT_RENDERTARGET 0x80
#define FMT_DEPTHBUFFER 0x40

#define D3DERR_INVALIDDEVICE ((HRESULT)0x8876086BL)
#define D3DERR_INVALIDCALL ((HRESULT)0x8876086CL)
#define D3DERR_NOTAVAILABLE ((HRESULT)0x8876086AL)
#define D3DUSAGE_RENDERTARGET 0x00000001L
#define D3DUSAGE_DEPTHSTENCIL 0x00000002L
#define D3DDEVTYPE_HAL_ 1

#define D3DFMT_LIN_A8R8G8B8 0x12
#define D3DFMT_LIN_X1R5G5B5 0x1c
#define D3DFMT_LIN_R5G6B5 0x11
#define D3DFMT_LIN_X8R8G8B8 0x1e

typedef struct _D3DDISPLAYMODE
{
    UINT Width;
    UINT Height;
    UINT RefreshRate;
    DWORD Flags;
    DWORD Format;
} D3DDISPLAYMODE;

struct D3DCAPS8;
namespace D3D8 {
extern "C" void WINAPI D3DDevice_GetDeviceCaps(D3DCAPS8 *pCaps);
}

namespace D3D {


const DISPLAYMODE *GetTableForCurrentAvInfo();

// Counts the table modes that the attached AV pack and display accept; four
// pixel formats are offered for each.
// Address: 0x00199830
// Status: matching
extern "C"
UINT WINAPI Direct3D_GetAdapterModeCount(
    UINT Adapter)
{
    UINT Count = 0;

    const DISPLAYMODE *pMode = GetTableForCurrentAvInfo();

    DWORD SystemAvInfo = CMiniport::GetDisplayCapabilities();

    ULONG ModeAvPack    = pMode->AvInfo & AV_PACK_MASK;
    ULONG AvPack        = SystemAvInfo & AV_PACK_MASK;
    ULONG AvRefresh     = SystemAvInfo & AV_REFRESH_MASK;
    ULONG AvHDTVModes   = SystemAvInfo & AV_HDTV_MODE_MASK;

    for (;; pMode++)
    {
        if ((pMode->AvInfo & AV_PACK_MASK) != ModeAvPack)
        {
            break;
        }

        if ((AvPack != AV_PACK_HDTV || !(pMode->AvInfo & (AV_FLAGS_HDTV_720p | AV_FLAGS_HDTV_1080i)))
            && (pMode->AvInfo & AV_FLAGS_WIDESCREEN)
            && !(SystemAvInfo & AV_FLAGS_WIDESCREEN))
        {
            continue;
        }

        if (!(pMode->AvInfo & AvRefresh))
        {
            continue;
        }

        if (AvPack == AV_PACK_HDTV
            && !(pMode->AvInfo & AvHDTVModes)
            && (pMode->AvInfo & AV_HDTV_MODE_MASK) != 0)
        {
            continue;
        }

        Count++;
    }

    return Count * 4;
}

// Address: 0x001998D0
// Status: matching
extern "C"
HRESULT WINAPI Direct3D_EnumAdapterModes(
    UINT Adapter,
    UINT Mode,
    D3DDISPLAYMODE* pModeRet)
{
    DWORD Format = Mode % 4;
    Mode /= 4;

    const DISPLAYMODE *pMode = GetTableForCurrentAvInfo();

    DWORD SystemAvInfo = CMiniport::GetDisplayCapabilities();

    ULONG ModeAvPack    = pMode->AvInfo & AV_PACK_MASK;
    ULONG AvPack        = SystemAvInfo & AV_PACK_MASK;
    ULONG AvRefresh     = SystemAvInfo & AV_REFRESH_MASK;
    ULONG AvHDTVModes   = SystemAvInfo & AV_HDTV_MODE_MASK;

    for (;; pMode++)
    {
        if ((pMode->AvInfo & AV_PACK_MASK) != ModeAvPack)
        {
            return D3DERR_INVALIDCALL;
        }

        if ((AvPack != AV_PACK_HDTV || !(pMode->AvInfo & (AV_FLAGS_HDTV_720p | AV_FLAGS_HDTV_1080i)))
            && (pMode->AvInfo & AV_FLAGS_WIDESCREEN)
            && !(SystemAvInfo & AV_FLAGS_WIDESCREEN))
        {
            continue;
        }

        if (!(pMode->AvInfo & AvRefresh))
        {
            continue;
        }

        if (AvPack == AV_PACK_HDTV
            && !(pMode->AvInfo & AvHDTVModes)
            && (pMode->AvInfo & AV_HDTV_MODE_MASK) != 0)
        {
            continue;
        }

        if (!Mode--)
        {
            pModeRet->Width = pMode->Width;
            pModeRet->Height = pMode->Height;
            pModeRet->RefreshRate = (pMode->AvInfo & AV_FLAGS_60Hz) ? 60 : 50;
            pModeRet->Flags = CMiniport::GetPresentFlagsFromAvInfo(pMode->AvInfo);

            switch(Format)
            {
            case 0:
                pModeRet->Format = D3DFMT_LIN_X8R8G8B8;
                break;

            case 1:
                pModeRet->Format = D3DFMT_LIN_R5G6B5;
                break;

            case 2:
                pModeRet->Format = D3DFMT_LIN_X1R5G5B5;
                break;

            case 3:
                pModeRet->Format = D3DFMT_LIN_A8R8G8B8;
                break;
            }

            return S_OK;
        }
    }
}

// Address: 0x00199A30
// Status: matching
extern "C"
HRESULT WINAPI Direct3D_GetDeviceCaps(
    UINT Adapter,
    DWORD DeviceType,
    D3DCAPS8* pCaps)
{
    if (Adapter != 0)
    {
        return D3DERR_INVALIDCALL;
    }

    if (DeviceType != D3DDEVTYPE_HAL_)
    {
        return D3DERR_INVALIDDEVICE;
    }

    D3D8::D3DDevice_GetDeviceCaps(pCaps);

    return S_OK;
}

// Address: 0x00199A60
// Status: matching
extern "C"
HRESULT WINAPI Direct3D_CheckDeviceFormat(
    UINT Adapter,
    DWORD DeviceType,
    DWORD AdapterFormat,
    DWORD Usage,
    DWORD RType,
    DWORD CheckFormat)
{
    if (Adapter != 0)
    {
        return D3DERR_INVALIDCALL;
    }

    if (DeviceType != D3DDEVTYPE_HAL_)
    {
        return D3DERR_INVALIDDEVICE;
    }

    if (!(g_TextureFormat[AdapterFormat] & FMT_RENDERTARGET))
    {
        return D3DERR_NOTAVAILABLE;
    }

    if (Usage & D3DUSAGE_DEPTHSTENCIL)
    {
        if (!(g_TextureFormat[CheckFormat] & FMT_DEPTHBUFFER))
        {
            return D3DERR_NOTAVAILABLE;
        }
    }
    else if (Usage & D3DUSAGE_RENDERTARGET)
    {
        if (!(g_TextureFormat[CheckFormat] & FMT_RENDERTARGET))
        {
            return D3DERR_NOTAVAILABLE;
        }
    }
    else
    {
        if (BitsPerPixelOfD3DFORMAT(CheckFormat) == 0)
        {
            return D3DERR_NOTAVAILABLE;
        }
    }

    return S_OK;
}

// Address: 0x00199AE0
// Status: matching
extern "C"
HRESULT WINAPI Direct3D_CheckDepthStencilMatch(
    UINT Adapter,
    DWORD DeviceType,
    DWORD AdapterFormat,
    DWORD RenderTargetFormat,
    DWORD DepthStencilFormat)
{
    if (Adapter != 0)
    {
        return D3DERR_INVALIDCALL;
    }

    if (DeviceType != D3DDEVTYPE_HAL_)
    {
        return D3DERR_INVALIDDEVICE;
    }

    if (!(g_TextureFormat[RenderTargetFormat] & FMT_RENDERTARGET))
    {
        return D3DERR_NOTAVAILABLE;
    }

    if (!(g_TextureFormat[DepthStencilFormat] & FMT_DEPTHBUFFER))
    {
        return D3DERR_NOTAVAILABLE;
    }

    return S_OK;
}

}
