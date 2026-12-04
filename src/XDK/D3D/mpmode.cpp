// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Mode set code; claims
   checked against the 4134 XBE.  The display mode table g_DisplayModes (193
   entries of AvInfo, Width, Height, DisplayMode at 0x0019A728) is data in the
   image and is referenced, not defined, here. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"

// AvInfo layout: pack in the low byte, TV standard in the second byte,
// then option flags.
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define AV_PACK_MASK 0x000000ff
#define AV_PACK_NONE 0x00000000
#define AV_PACK_HDTV 0x00000004
#define AV_STANDARD_MASK 0x0000ff00
#define AV_HDTV_MODE_MASK 0x000e0000
#define AV_REFRESH_MASK 0x00c00000
#define AV_FLAGS_50Hz 0x00800000
#define AV_FLAGS_60Hz 0x00400000
#define AV_FLAGS_WIDESCREEN 0x00010000
#define AV_FLAGS_INTERLACED 0x00200000
#define AV_FLAGS_FIELD 0x01000000
#define AV_FLAGS_10x11PAR 0x02000000
#define AV_QUERY_AV_CAPABILITIES 6

#define D3DPRESENTFLAG_WIDESCREEN 0x00000010
#define D3DPRESENTFLAG_INTERLACED 0x00000020
#define D3DPRESENTFLAG_PROGRESSIVE 0x00000040
#define D3DPRESENTFLAG_FIELD 0x00000080
#define D3DPRESENTFLAG_10X11PIXELASPECTRATIO 0x00000100
#define D3DPRESENT_INTERVAL_IMMEDIATE 0x80000000

// Optimize this module for size (favor code space)

#pragma optimize("s", on)

namespace D3D8 {
extern DWORD D3D__AvInfo;
}

namespace D3D {


extern const DISPLAYMODE g_DisplayModes[193];
D3DFORMAT __stdcall MapToLinearD3DFORMAT(D3DFORMAT Format);
DWORD __stdcall VideoBitsPerPixelOfD3DFORMAT(DWORD Format);

//-----------------------------------------------------------------------------
// Converts the AvInfo flags into the presentation flags.

// Address: 0x00193580
// Status: matching
DWORD
CMiniport::GetPresentFlagsFromAvInfo(
    DWORD AvInfo
    )
{
    DWORD Flags = 0;

    if (AvInfo & AV_FLAGS_WIDESCREEN)
    {
        Flags |= D3DPRESENTFLAG_WIDESCREEN;
    }

    if (AvInfo & AV_FLAGS_INTERLACED)
    {
        Flags |= D3DPRESENTFLAG_INTERLACED;
    }
    else if (AvInfo & AV_FLAGS_FIELD)
    {
        // Field implies interlaced.

        Flags |= D3DPRESENTFLAG_INTERLACED | D3DPRESENTFLAG_FIELD;
    }
    else
    {
        Flags |= D3DPRESENTFLAG_PROGRESSIVE;
    }

    if (AvInfo & AV_FLAGS_10x11PAR)
    {
        Flags |= D3DPRESENTFLAG_10X11PIXELASPECTRATIO;
    }

    return Flags;
}

//-----------------------------------------------------------------------------
// Queries the hardware and user settings for the current AvPack, region
// and user display settings.

// Address: 0x001935C0
// Status: matching
DWORD
CMiniport::GetDisplayCapabilities()
{
    if (!D3D8::D3D__AvInfo)
    {
        AvSendTVEncoderOption(NULL,
                              AV_QUERY_AV_CAPABILITIES,
                              0,
                              &D3D8::D3D__AvInfo);
    }

    return D3D8::D3D__AvInfo;
}

//-----------------------------------------------------------------------------
// Finds the beginning of a section of the table for the current
// AV pack and region.

// Address: 0x001935DF
// Status: matching
const DISPLAYMODE *GetTableForCurrentAvInfo()
{
    DWORD SystemAvInfo = CMiniport::GetDisplayCapabilities();
    ULONG AvRegion = SystemAvInfo & AV_STANDARD_MASK;
    ULONG AvPack = SystemAvInfo & AV_PACK_MASK;

    // Search the display mode table.

    const DISPLAYMODE *pMode;
    DWORD i, c = 193;

    // Whiz through the table looking for the correct region.

    for (i = 0; i < c; i++)
    {
        pMode = &g_DisplayModes[i];

        if ((pMode->AvInfo & AV_STANDARD_MASK) == AvRegion)
        {
            break;
        }
    }

    // Whiz through the region looking for the right pack or
    // a generic AV pack.

    for (; i < c; i++)
    {
        pMode = &g_DisplayModes[i];

        DWORD ModeAvPack = pMode->AvInfo & AV_PACK_MASK;

        if (!ModeAvPack || ModeAvPack == AvPack)
        {
            break;
        }
    }

    return pMode;
}

//-----------------------------------------------------------------------------
// Saves the video mode that corresponds to the desired size and format along
// with the current AV pack and region; the mode change happens at the next
// present.

// Address: 0x00193658
// Status: matching
void
CMiniport::SetVideoMode(
    DWORD Width,
    DWORD Height,
    DWORD Refresh,
    DWORD Flags,
    DWORD Format,
    DWORD PresentationInterval,
    DWORD Pitch
    )
{
    Format = MapToLinearD3DFORMAT((D3DFORMAT)Format);
    VideoBitsPerPixelOfD3DFORMAT(Format);

    const DISPLAYMODE *pMode = GetTableForCurrentAvInfo();
    DWORD SystemAvInfo = CMiniport::GetDisplayCapabilities();
    ULONG ModeAvPack = pMode->AvInfo & AV_PACK_MASK;
    ULONG AvPack = SystemAvInfo & AV_PACK_MASK;
    ULONG AvRefresh = SystemAvInfo & AV_REFRESH_MASK;
    ULONG AvHDTVModes = 0;
    ULONG AvField = Flags & (D3DPRESENTFLAG_INTERLACED | D3DPRESENTFLAG_PROGRESSIVE);

    // Field implies interlaced.

    if (Flags & D3DPRESENTFLAG_FIELD)
    {
        AvField &= ~D3DPRESENTFLAG_INTERLACED;
    }

    // Get the supported HDTV modes.

    if (AvPack == AV_PACK_HDTV)
    {
        AvHDTVModes = SystemAvInfo & AV_HDTV_MODE_MASK;
    }

    // Override the refresh if it was specified explicitly.

    switch (Refresh)
    {
    case 0:
        break;

    case 50:
        AvRefresh = AV_FLAGS_50Hz;
        break;

    case 60:
        AvRefresh = AV_FLAGS_60Hz;
        break;
    }

    // Look for the specific mode in this area.

    DWORD DisplayMode = 0;

    if (AvPack != AV_PACK_NONE)
    {
        for (;; pMode++)
        {
            // Did we leave this AV pack?

            if ((pMode->AvInfo & AV_PACK_MASK) != ModeAvPack)
            {
                break;
            }

            // Reject any HTDV modes that we do not support.

            if (AvPack == AV_PACK_HDTV
                && !(pMode->AvInfo & AvHDTVModes)
                && (pMode->AvInfo & AV_HDTV_MODE_MASK) != 0)
            {
                continue;
            }

            // Reject anything of the wrong size.

            if (pMode->Width != Width || pMode->Height != Height)
            {
                continue;
            }

            // Reject the wrong widescreenness.

            if (!(pMode->AvInfo & AV_FLAGS_WIDESCREEN) != !(Flags & D3DPRESENTFLAG_WIDESCREEN))
            {
                continue;
            }

            // Reject the wrong fieldness.

            if (!(pMode->AvInfo & AV_FLAGS_FIELD) != !(Flags & D3DPRESENTFLAG_FIELD))
            {
                continue;
            }

            // Reject the wrong funky pixel aspect rationess.

            if (!(pMode->AvInfo & AV_FLAGS_10x11PAR) != !(Flags & D3DPRESENTFLAG_10X11PIXELASPECTRATIO))
            {
                continue;
            }

            // Reject unwanted refresh rates.

            if (!(pMode->AvInfo & AvRefresh))
            {
                continue;
            }

            // Reject unwanted interlace modes.

            if (AvField
                && !((AvField & D3DPRESENTFLAG_INTERLACED) && (pMode->AvInfo & AV_FLAGS_INTERLACED))
                && !((AvField & D3DPRESENTFLAG_PROGRESSIVE) && !(pMode->AvInfo & AV_FLAGS_INTERLACED)))
            {
                continue;
            }

            DisplayMode = pMode->DisplayMode;
            break;
        }
    }

    // Check to make sure that this setup supports the refresh rate.

    if (DisplayMode)
    {
        if (!(SystemAvInfo & AvRefresh))
        {
            DisplayMode = 0;
        }
    }

    // The mode change will happen on the next present...save the mode
    // information that will be set at that time.

    m_DisplayMode = DisplayMode;
    m_Format = (D3DFORMAT)Format;
    m_SurfacePitch = Pitch;
    m_VBlanksBetweenFlips = (PresentationInterval & 3);
    m_OrImmediate = FALSE;

    if (PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE)
    {
        if (m_VBlanksBetweenFlips == 0)
            m_VBlanksBetweenFlips = 1;

        if (PresentationInterval & D3DPRESENT_INTERVAL_IMMEDIATE)
            m_OrImmediate = TRUE;
    }

    // Make sure that the gamma gets reset.

    m_GammaUpdated[m_GammaCurrentIndex] = TRUE;

    // Save the current AV mode.

    m_CurrentAvInfo = pMode->AvInfo;

    // Tell present to enable the display.

    m_FirstFlip = TRUE;
}

}

// Address: 0x0019A728
const D3D::DISPLAYMODE D3D::g_DisplayModes[193] = {
	{ 0x400105, 640, 480, 0x88070701 },
	{ 0x400105, 720, 480, 0x88080801 },
	{ 0x400105, 1280, 720, 0x880b0a02 },
	{ 0x400105, 1920, 1080, 0x880e0c03 },
	{ 0x480104, 640, 480, 0x88070701 },
	{ 0x490104, 640, 480, 0x88070701 },
	{ 0x480104, 720, 480, 0x88080801 },
	{ 0x490104, 720, 480, 0x88080801 },
	{ 0x2480104, 640, 480, 0x88110f01 },
	{ 0x2490104, 640, 480, 0x88110f01 },
	{ 0x430104, 1280, 720, 0x880b0a02 },
	{ 0x600104, 640, 480, 0x801010d },
	{ 0x610104, 640, 480, 0x1801010d },
	{ 0x600104, 720, 480, 0x802020e },
	{ 0x610104, 720, 480, 0x1802020e },
	{ 0x1400104, 640, 240, 0x801010d },
	{ 0x1410104, 640, 240, 0x1801010d },
	{ 0x1400104, 720, 240, 0x802020e },
	{ 0x1410104, 720, 240, 0x1802020e },
	{ 0x2600104, 640, 480, 0x80f0d12 },
	{ 0x2610104, 640, 480, 0x180f0d12 },
	{ 0x3400104, 640, 240, 0x80f0d12 },
	{ 0x3410104, 640, 240, 0x180f0d12 },
	{ 0x650104, 1920, 1080, 0x880e0c03 },
	{ 0x1450104, 1920, 540, 0x880e0c03 },
	{ 0x600103, 640, 480, 0x20010101 },
	{ 0x610103, 640, 480, 0x30010101 },
	{ 0x600103, 720, 480, 0x20020202 },
	{ 0x610103, 720, 480, 0x30020202 },
	{ 0x1400103, 640, 240, 0x20010101 },
	{ 0x1410103, 640, 240, 0x30010101 },
	{ 0x1400103, 720, 240, 0x20020202 },
	{ 0x1410103, 720, 240, 0x30020202 },
	{ 0x2600103, 640, 480, 0x200f0d0f },
	{ 0x2610103, 640, 480, 0x300f0d0f },
	{ 0x3400103, 640, 240, 0x200f0d0f },
	{ 0x3410103, 640, 240, 0x300f0d0f },
	{ 0x600100, 640, 480, 0x4010101 },
	{ 0x610100, 640, 480, 0x14010101 },
	{ 0x600100, 720, 480, 0x4020202 },
	{ 0x610100, 720, 480, 0x14020202 },
	{ 0x1400100, 640, 240, 0x4010101 },
	{ 0x1410100, 640, 240, 0x14010101 },
	{ 0x1400100, 720, 240, 0x4020202 },
	{ 0x1410100, 720, 240, 0x14020202 },
	{ 0x2600100, 640, 480, 0x40f0d0f },
	{ 0x2610100, 640, 480, 0x140f0d0f },
	{ 0x3400100, 640, 240, 0x40f0d0f },
	{ 0x3410100, 640, 240, 0x140f0d0f },
	{ 0x400205, 640, 480, 0x88070701 },
	{ 0x400205, 720, 480, 0x88080801 },
	{ 0x400205, 1280, 720, 0x880b0a02 },
	{ 0x400205, 1920, 1080, 0x880e0c03 },
	{ 0x480204, 640, 480, 0x88070701 },
	{ 0x490204, 640, 480, 0x88070701 },
	{ 0x480204, 720, 480, 0x88080801 },
	{ 0x490204, 720, 480, 0x88080801 },
	{ 0x2480204, 640, 480, 0x88110f01 },
	{ 0x2490204, 640, 480, 0x88110f01 },
	{ 0x430204, 1280, 720, 0x880b0a02 },
	{ 0x600204, 640, 480, 0x801010d },
	{ 0x610204, 640, 480, 0x1801010d },
	{ 0x600204, 720, 480, 0x802020e },
	{ 0x610204, 720, 480, 0x1802020e },
	{ 0x1400204, 640, 240, 0x801010d },
	{ 0x1410204, 640, 240, 0x1801010d },
	{ 0x1400204, 720, 240, 0x802020e },
	{ 0x1410204, 720, 240, 0x1802020e },
	{ 0x2600204, 640, 480, 0x80f0d12 },
	{ 0x2610204, 640, 480, 0x180f0d12 },
	{ 0x3400204, 640, 240, 0x80f0d12 },
	{ 0x3410204, 640, 240, 0x180f0d12 },
	{ 0x650204, 1920, 1080, 0x880e0c03 },
	{ 0x1450204, 1920, 540, 0x880e0c03 },
	{ 0x600203, 640, 480, 0x20010103 },
	{ 0x610203, 640, 480, 0x30010103 },
	{ 0x600203, 720, 480, 0x20020204 },
	{ 0x610203, 720, 480, 0x30020204 },
	{ 0x1400203, 640, 240, 0x20010103 },
	{ 0x1410203, 640, 240, 0x30010103 },
	{ 0x1400203, 720, 240, 0x20020204 },
	{ 0x1410203, 720, 240, 0x30020204 },
	{ 0x2600203, 640, 480, 0x200f0d10 },
	{ 0x2610203, 640, 480, 0x300f0d10 },
	{ 0x3400203, 640, 240, 0x200f0d10 },
	{ 0x3410203, 640, 240, 0x300f0d10 },
	{ 0x600200, 640, 480, 0x4010103 },
	{ 0x610200, 640, 480, 0x14010103 },
	{ 0x600200, 720, 480, 0x4020204 },
	{ 0x610200, 720, 480, 0x14020204 },
	{ 0x1400200, 640, 240, 0x4010103 },
	{ 0x1410200, 640, 240, 0x14010103 },
	{ 0x1400200, 720, 240, 0x4020204 },
	{ 0x1410200, 720, 240, 0x14020204 },
	{ 0x2600200, 640, 480, 0x40f0d10 },
	{ 0x2610200, 640, 480, 0x140f0d10 },
	{ 0x3400200, 640, 240, 0x40f0d10 },
	{ 0x3410200, 640, 240, 0x140f0d10 },
	{ 0x400305, 640, 480, 0x88070701 },
	{ 0x400305, 720, 480, 0x88080801 },
	{ 0x400305, 1280, 720, 0x880b0a02 },
	{ 0x400305, 1920, 1080, 0x880e0c03 },
	{ 0xa00304, 640, 480, 0x48030314 },
	{ 0xa10304, 640, 480, 0x58030314 },
	{ 0xa00304, 720, 480, 0x48040415 },
	{ 0xa10304, 720, 480, 0x58040415 },
	{ 0xa00304, 640, 576, 0x48050516 },
	{ 0xa10304, 640, 576, 0x58050516 },
	{ 0xa00304, 720, 576, 0x48060617 },
	{ 0xa10304, 720, 576, 0x58060617 },
	{ 0x1800304, 640, 288, 0x48050516 },
	{ 0x1810304, 640, 288, 0x58050516 },
	{ 0x1800304, 720, 288, 0x48060617 },
	{ 0x1810304, 720, 288, 0x58060617 },
	{ 0x2a00304, 640, 480, 0x48100e18 },
	{ 0x2a10304, 640, 480, 0x58100e18 },
	{ 0x2a00304, 640, 576, 0x4812101d },
	{ 0x2a10304, 640, 576, 0x5812101d },
	{ 0x3800304, 640, 288, 0x4812101d },
	{ 0x3810304, 640, 288, 0x5812101d },
	{ 0x600304, 640, 480, 0x8010119 },
	{ 0x610304, 640, 480, 0x18010119 },
	{ 0x600304, 720, 480, 0x802021a },
	{ 0x610304, 720, 480, 0x1802021a },
	{ 0x1400304, 640, 240, 0x8010119 },
	{ 0x1410304, 640, 240, 0x18010119 },
	{ 0x1400304, 720, 240, 0x802021a },
	{ 0x1410304, 720, 240, 0x1802021a },
	{ 0x2600304, 640, 480, 0x80f0d1b },
	{ 0x2610304, 640, 480, 0x180f0d1b },
	{ 0x3400304, 640, 240, 0x80f0d1b },
	{ 0x3410304, 640, 240, 0x180f0d1b },
	{ 0xa00303, 640, 480, 0x60030307 },
	{ 0xa10303, 640, 480, 0x70030307 },
	{ 0xa00303, 720, 480, 0x60040408 },
	{ 0xa10303, 720, 480, 0x70040408 },
	{ 0xa00303, 640, 576, 0x60050509 },
	{ 0xa10303, 640, 576, 0x70050509 },
	{ 0xa00303, 720, 576, 0x6006060a },
	{ 0xa10303, 720, 576, 0x7006060a },
	{ 0x1800303, 640, 288, 0x60050509 },
	{ 0x1810303, 640, 288, 0x70050509 },
	{ 0x1800303, 720, 288, 0x6006060a },
	{ 0x1810303, 720, 288, 0x7006060a },
	{ 0x2a00303, 640, 480, 0x60100e13 },
	{ 0x2a10303, 640, 480, 0x70100e13 },
	{ 0x2a00303, 640, 576, 0x6012101c },
	{ 0x2a10303, 640, 576, 0x7012101c },
	{ 0x3800303, 640, 288, 0x6012101c },
	{ 0x3810303, 640, 288, 0x7012101c },
	{ 0x600303, 640, 480, 0x2001010b },
	{ 0x610303, 640, 480, 0x3001010b },
	{ 0x600303, 720, 480, 0x2002020c },
	{ 0x610303, 720, 480, 0x3002020c },
	{ 0x1400303, 640, 240, 0x2001010b },
	{ 0x1410303, 640, 240, 0x3001010b },
	{ 0x1400303, 720, 240, 0x2002020c },
	{ 0x1410303, 720, 240, 0x3002020c },
	{ 0x2600303, 640, 480, 0x200f0d11 },
	{ 0x2610303, 640, 480, 0x300f0d11 },
	{ 0x3400303, 640, 240, 0x200f0d11 },
	{ 0x3410303, 640, 240, 0x300f0d11 },
	{ 0xa00300, 640, 480, 0x44030307 },
	{ 0xa10300, 640, 480, 0x54030307 },
	{ 0xa00300, 720, 480, 0x44040408 },
	{ 0xa10300, 720, 480, 0x54040408 },
	{ 0xa00300, 640, 576, 0x44050509 },
	{ 0xa10300, 640, 576, 0x54050509 },
	{ 0xa00300, 720, 576, 0x4406060a },
	{ 0xa10300, 720, 576, 0x5406060a },
	{ 0x1800300, 640, 288, 0x44050509 },
	{ 0x1810300, 640, 288, 0x54050509 },
	{ 0x1800300, 720, 288, 0x4406060a },
	{ 0x1810300, 720, 288, 0x5406060a },
	{ 0x2a00300, 640, 480, 0x44100e13 },
	{ 0x2a10300, 640, 480, 0x54100e13 },
	{ 0x2a00300, 640, 576, 0x4412101c },
	{ 0x2a10300, 640, 576, 0x5412101c },
	{ 0x3800300, 640, 288, 0x4412101c },
	{ 0x3810300, 640, 288, 0x5412101c },
	{ 0x600300, 640, 480, 0x401010b },
	{ 0x610300, 640, 480, 0x1401010b },
	{ 0x600300, 720, 480, 0x402020c },
	{ 0x610300, 720, 480, 0x1402020c },
	{ 0x1400300, 640, 240, 0x401010b },
	{ 0x1410300, 640, 240, 0x1401010b },
	{ 0x1400300, 720, 240, 0x402020c },
	{ 0x1410300, 720, 240, 0x1402020c },
	{ 0x2600300, 640, 480, 0x40f0d11 },
	{ 0x2610300, 640, 480, 0x140f0d11 },
	{ 0x3400300, 640, 240, 0x40f0d11 },
	{ 0x3410300, 640, 240, 0x140f0d11 },
	{ 0xffffffff, 0, 0, 0x0 }
};
