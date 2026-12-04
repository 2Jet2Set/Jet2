// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   DAC related functions; claims checked against the 4134 XBE.  DacProgramVideoStart (0x0018E500) is
   not recovered yet: the 4134 code reads the field state from I/O port 0x80C0. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define NV_USER_DAC_WRITE_MODE_ADDRESS 0x006813C8
#define NV_USER_DAC_PALETTE_DATA 0x006813C9

inline void REG_WR08(void *Ptr, ULONG Addr, BYTE Val)
{
    *((volatile BYTE*)((BYTE*)(Ptr) + (Addr))) = Val;
}

// Optimize this module for size (favor code space)

#pragma optimize("s", on)

extern "C" int __cdecl _inp(unsigned short);
#pragma intrinsic(_inp)

#define AV_MODE_OUT_MASK 0xc0000000
#define AV_MODE_OUT_480P 0x40000000
#define AV_MODE_OUT_HDTV 0x80000000
#define AV_FLAGS_FIELD 0x01000000
#define AV_FLAGS_INTERLACED 0x00200000
#define NV_PCRTC_START 0x00600800

inline void REG_WR32(void *Ptr, ULONG Addr, ULONG Val)
{
    *((volatile DWORD*)((BYTE*)(Ptr) + (Addr))) = Val;
}

namespace D3D {

// Address: 0x0018E500
// Status: matching
void
CMiniport::DacProgramVideoStart(
    ULONG startAddr
    )
{
    BYTE* regbase = (BYTE*)m_RegisterBase;

    BOOL FlippingToOddField;

    // The 4134 library reads the field flip-flop straight from the VGA
    // status port and inverts it for 480p output.

    FlippingToOddField = ((ULONG)(_inp(0x80c0) & 0x20)) >> 5;
    if ((m_DisplayMode & AV_MODE_OUT_MASK) == AV_MODE_OUT_480P)
    {
        FlippingToOddField = !FlippingToOddField;
    }

    // The start address gets set as part of a mode change...so do
    // nothing if we're processing one.
    //
    if (!m_FirstFlip)
    {
        if ((m_CurrentAvInfo & AV_FLAGS_FIELD)
            && (m_DisplayMode & AV_MODE_OUT_MASK) != AV_MODE_OUT_HDTV
            && FlippingToOddField)
        {
            startAddr -= m_SurfacePitch / 2;
        }

        else if ((m_DisplayMode & AV_MODE_OUT_MASK) == AV_MODE_OUT_HDTV
                 && (m_CurrentAvInfo & AV_FLAGS_INTERLACED)
                 && FlippingToOddField)
        {
            startAddr -= m_SurfacePitch;
        }

        REG_WR32(regbase, NV_PCRTC_START, startAddr);
    }
}

// Address: 0x0018E584
// Status: matching
void
CMiniport::DacProgramGammaRamp(
    D3DGAMMARAMP* GammaRamp
    )
{
    BYTE* RegisterBase = (BYTE*)m_RegisterBase;

    //
    // Start at 0 and autoincrement
    //
    REG_WR08(RegisterBase, NV_USER_DAC_WRITE_MODE_ADDRESS, 0);
    for (ULONG i = 0; i < 256; i++)
    {
        //
        // Three bytes are written to the same register.  The order of these
        // bytes must be Red, Green, Blue
        //
        REG_WR08(RegisterBase, NV_USER_DAC_PALETTE_DATA, GammaRamp->red[i]);
        REG_WR08(RegisterBase, NV_USER_DAC_PALETTE_DATA, GammaRamp->green[i]);
        REG_WR08(RegisterBase, NV_USER_DAC_PALETTE_DATA, GammaRamp->blue[i]);
    }
}

}
