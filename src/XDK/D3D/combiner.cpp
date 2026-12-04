// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Texture stage state to register combiner translation; claims checked against the 4134 XBE.  The
   4134 build has no OldLazySetCombiners cross-check and no debug validation.
   The static combiner helpers are compiled with register conventions by the
   original compiler; CombinerInput survives as the out-of-line helper at
   0x00197EF0 (flags in ecx, state in edx, argument in edi), the others are
   inlined into LazySetCombiners. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pusher.h"

namespace D3D8 {
extern "C" DWORD D3D__RenderState[];
extern "C" DWORD D3D__TextureState[4][32];
}
#define D3D__RenderState D3D8::D3D__RenderState
#define D3D__TextureState D3D8::D3D__TextureState

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define D3DRS_SPECULARENABLE 93
#define D3DRS_POINTSPRITEENABLE 108

#define D3DTSS_COLOROP 12
#define D3DTSS_COLORARG0 13
#define D3DTSS_COLORARG1 14
#define D3DTSS_COLORARG2 15
#define D3DTSS_ALPHAOP 16
#define D3DTSS_ALPHAARG0 17
#define D3DTSS_ALPHAARG1 18
#define D3DTSS_ALPHAARG2 19
#define D3DTSS_RESULTARG 20

#define D3DTOP_DISABLE 1
#define D3DTOP_SELECTARG1 2
#define D3DTOP_SELECTARG2 3
#define D3DTOP_MODULATE 4
#define D3DTOP_MODULATE2X 5
#define D3DTOP_MODULATE4X 6
#define D3DTOP_ADD 7
#define D3DTOP_ADDSIGNED 8
#define D3DTOP_ADDSIGNED2X 9
#define D3DTOP_SUBTRACT 10
#define D3DTOP_ADDSMOOTH 11
#define D3DTOP_BLENDDIFFUSEALPHA 12
#define D3DTOP_BLENDCURRENTALPHA 13
#define D3DTOP_BLENDTEXTUREALPHA 14
#define D3DTOP_BLENDFACTORALPHA 15
#define D3DTOP_BLENDTEXTUREALPHAPM 16
#define D3DTOP_PREMODULATE 17
#define D3DTOP_MODULATEALPHA_ADDCOLOR 18
#define D3DTOP_MODULATECOLOR_ADDALPHA 19
#define D3DTOP_MODULATEINVALPHA_ADDCOLOR 20
#define D3DTOP_MODULATEINVCOLOR_ADDALPHA 21
#define D3DTOP_DOTPRODUCT3 22
#define D3DTOP_MULTIPLYADD 23
#define D3DTOP_LERP 24
#define D3DTOP_BUMPENVMAP 25
#define D3DTOP_BUMPENVMAPLUMINANCE 26

#define D3DTA_SELECTMASK 0x0000000f
#define D3DTA_DIFFUSE 0x00000000
#define D3DTA_CURRENT 0x00000001
#define D3DTA_TEXTURE 0x00000002
#define D3DTA_TFACTOR 0x00000003
#define D3DTA_SPECULAR 0x00000004
#define D3DTA_TEMP 0x00000005

#define STATE_COMBINERNEEDSSPECULAR 0x40
#define NODEFAULT(x) __assume(0)

// Combiner flags.
#define CFLAG_COMPLEMENT        0x010   // D3DTA_COMPLEMENT
#define CFLAG_ALPHAREPLICATE    0x020   // D3DTA_ALPHAREPLICATE
#define CFLAG_EXPANDNORMAL      0x040   // NV097_SET_COMBINER_ALPHA_ICW_D_MAP_EXPAND_NORMAL

#define CFLAG_INPUT_SHIFT       16
#define CFLAG_INPUT_MASK        0xf0000
#define CFLAG_INPUT_A           0x30000
#define CFLAG_INPUT_B           0x20000
#define CFLAG_INPUT_C           0x10000
#define CFLAG_INPUT_D           0x00000

// Combiner state.
#define CSTATE_ALPHAOFFSET      0x048   // 18*4 = 72 bytes
#define CSTATE_STAGE_MASK       0x003   // D3D stage
#define CSTATE_FIRSTSTAGE       0x010
#define CSTATE_ALPHAREPLICATE   0x020   // D3DTA_ALPHAREPLICATE
#define CSTATE_NEXTSTAGE        0x080

// NV097_SET_COMBINER_COLOR_ICW field encodings, input D (shifted left by
// 8 * input): source in bits 0..3, alpha in bit 4, mapping in bits 5..7.
#define ICW_D_SOURCE_REG_1      0x1
#define ICW_D_SOURCE_REG_4      0x4
#define ICW_D_SOURCE_REG_5      0x5
#define ICW_D_SOURCE_REG_C      0xc
#define ICW_D_SOURCE_REG_D      0xd
#define ICW_D_MAP_UNSIGNED_INVERT 0x20
#define ICW_D_MAP_EXPAND_NORMAL 0x40

// OCW fields.
#define OCW_SUM_DST_REG_C       0x00000c00
#define OCW_SUM_DST_REG_D       0x00000d00
#define OCW_OP_SHIFTLEFTBY1     0x00010000
#define OCW_OP_SHIFTLEFTBY2     0x00020000
#define OCW_OP_NOSHIFT_BIAS     0x00008000
#define OCW_OP_SHIFTLEFTBY1_BIAS 0x00018000

#define NV097_SET_COMBINER_COLOR_ICW 0x0ac0
#define NV097_SET_COMBINER_COLOR_OCW 0x1e40
#define NV097_SET_COMBINER_ALPHA_ICW 0x0260
#define NV097_SET_COMBINER_ALPHA_OCW 0x0aa0
#define NV097_SET_COMBINER_CONTROL 0x1e60
#define NV097_SET_SPECULAR_ENABLE 0x03b8

namespace D3D {

// Sets a color input to 1 or -1.
static __forceinline DWORD CombinerOne(
    DWORD Flags)
{
    DWORD icw;

    if (Flags & CFLAG_COMPLEMENT)
    {
        icw = ICW_D_MAP_EXPAND_NORMAL;
    }
    else
    {
        icw = ICW_D_MAP_UNSIGNED_INVERT;
    }

    // Shift left by (8 * input):

    return icw << ((Flags & CFLAG_INPUT_MASK) >> (CFLAG_INPUT_SHIFT - 3));
}

// Selects the source for a combiner input.
// Address: 0x00197EF0
// Status: matching
static DWORD CombinerInput(
    DWORD Flags,
    DWORD State,
    DWORD Arg)
{
    DWORD icw;
    DWORD stage;

    switch (Arg & D3DTA_SELECTMASK)
    {
    case D3DTA_TEXTURE:
        stage = State & CSTATE_STAGE_MASK;
        if (g_Device.m_Textures[stage] == NULL)
        {
            // No texture: default to the current.  Caught later.

            icw = 0xffffffff;
        }
        else
        {
            icw = 8 + stage;
        }
        break;
    case D3DTA_TFACTOR:
        icw = ICW_D_SOURCE_REG_1;
        break;
    case D3DTA_SPECULAR:
        icw = ICW_D_SOURCE_REG_5;
        g_Device.m_StateFlags |= STATE_COMBINERNEEDSSPECULAR;
        break;
    case D3DTA_TEMP:
        icw = ICW_D_SOURCE_REG_D;
        break;
    case D3DTA_CURRENT:
        if (!(State & CSTATE_FIRSTSTAGE))
        {
            // Output from previous stage:

            icw = ICW_D_SOURCE_REG_C;
            break;
        }
        // Fall through...
    case D3DTA_DIFFUSE:
        icw = ICW_D_SOURCE_REG_4;
        break;
    default:
        NODEFAULT("Unexpected color argument\n");
    }

    // Alpha replicate (bit 5 to bit 4) and complement / expand map:

    DWORD alphaReplication = (Flags | Arg | State) & CFLAG_ALPHAREPLICATE;
    icw |= (alphaReplication >> 1);

    BOOL complement = (Flags ^ Arg) & CFLAG_COMPLEMENT;
    icw |= ((complement << 1) | (Flags & CFLAG_EXPANDNORMAL));

    // Shift left by (8 * input):

    return icw << ((Flags & CFLAG_INPUT_MASK) >> (CFLAG_INPUT_SHIFT - 3));
}

static __forceinline DWORD CombinerSelect1(
    DWORD State,
    DWORD Arg1)
{
    // A * 1

    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerOne(CFLAG_INPUT_B);

    return icw;
}

static __forceinline DWORD CombinerSelect2(
    DWORD State,
    DWORD Arg2)
{
    // 1 * D

    DWORD icw = CombinerOne(CFLAG_INPUT_C);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerModulate(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    // A * B

    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_B, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerAdd(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    // A * 1 + 1 * D

    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerOne(CFLAG_INPUT_B);
    icw |= CombinerOne(CFLAG_INPUT_C);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerSub(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    // A * 1 + -1 * D

    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerOne(CFLAG_INPUT_B);
    icw |= CombinerOne(CFLAG_INPUT_C | CFLAG_COMPLEMENT);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerAddSmooth(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    // A * 1 + (1-arg1) * arg2

    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerOne(CFLAG_INPUT_B);
    icw |= CombinerInput(CFLAG_INPUT_C | CFLAG_COMPLEMENT, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerBlendAlpha(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2,
    DWORD Type)
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_B | CFLAG_ALPHAREPLICATE, State, Type);
    icw |= CombinerInput(
                CFLAG_INPUT_C | CFLAG_COMPLEMENT | CFLAG_ALPHAREPLICATE,
                State, Type);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerBlendAlphaPM(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);

    // B is 1 since the texture is already pre-multiplied.

    icw |= CombinerOne(CFLAG_INPUT_B);
    icw |= CombinerInput(
                CFLAG_INPUT_C | CFLAG_COMPLEMENT | CFLAG_ALPHAREPLICATE,
                State, D3DTA_TEXTURE);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

// Premodulate in stage (i-1) is effectively selectarg1; stage i then
// modulates the current color with its own texture.
static __forceinline DWORD CombinerPremodulate(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    DWORD icw = 0;

    if (State & CSTATE_FIRSTSTAGE)
    {
        icw |= CombinerInput(CFLAG_INPUT_A, State, Arg1);
        icw |= CombinerInput(CFLAG_INPUT_B, State, D3DTA_TEXTURE);
    }
    else
    {
        icw |= CombinerInput(CFLAG_INPUT_A, State, Arg1);
        icw |= CombinerOne(CFLAG_INPUT_B);
    }

    return icw;
}

static __forceinline DWORD CombinerModulateAlpha(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2,
    DWORD Flags)    // CFLAG_COMPLEMENT or 0
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg1);
    icw |= CombinerOne(CFLAG_INPUT_B);
    icw |= CombinerInput(CFLAG_INPUT_C | CFLAG_ALPHAREPLICATE | Flags,
                          State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerModulateColor(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2,
    DWORD Flags)    // CFLAG_COMPLEMENT or 0
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A | Flags, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_B, State, Arg2);
    icw |= CombinerInput(CFLAG_INPUT_C | CFLAG_ALPHAREPLICATE, State, Arg1);
    icw |= CombinerOne(CFLAG_INPUT_D);

    return icw;
}

// Burns a combiner stage passing the previous result on.
static __forceinline DWORD NewKelvinBumpMap(
    DWORD State,
    DWORD Arg1)
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, D3DTA_CURRENT);
    icw |= CombinerOne(CFLAG_INPUT_B);

    return icw;
}

static __forceinline DWORD CombinerDotProduct(
    DWORD State,
    DWORD Arg1,
    DWORD Arg2)
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A | CFLAG_EXPANDNORMAL, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_B | CFLAG_EXPANDNORMAL, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerMultiplyAdd(
    DWORD State,
    DWORD Arg0,
    DWORD Arg1,
    DWORD Arg2)
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg0);
    icw |= CombinerOne(CFLAG_INPUT_B);
    icw |= CombinerInput(CFLAG_INPUT_C, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

static __forceinline DWORD CombinerLerp(
    DWORD State,
    DWORD Arg0,
    DWORD Arg1,
    DWORD Arg2)
{
    DWORD icw = CombinerInput(CFLAG_INPUT_A, State, Arg0);
    icw |= CombinerInput(CFLAG_INPUT_B, State, Arg1);
    icw |= CombinerInput(CFLAG_INPUT_C | CFLAG_COMPLEMENT, State, Arg0);
    icw |= CombinerInput(CFLAG_INPUT_D, State, Arg2);

    return icw;
}

// Translates the four texture stages into register combiner control words.
// Address: 0x00197F90
// Status: matching
void WINAPI LazySetCombiners(
    CDevice* pDevice)
{
    DWORD controlWords[4*9];

    // Only update combiners if there is no active pixel shader:

    if (pDevice->m_pPixelShader != NULL)
        return;

    // Reset the combiner-needs-specular flag, because we're going to
    // recompute it:

    DWORD oldStateFlags = pDevice->m_StateFlags;
    pDevice->m_StateFlags &= ~STATE_COMBINERNEEDSSPECULAR;

    DWORD startStage = 0;
    if (D3D__RenderState[D3DRS_POINTSPRITEENABLE])
    {
        startStage = 3;
    }

    DWORD* pBuffer = &controlWords[1];
    DWORD stage = startStage;
    DWORD state = stage | CSTATE_FIRSTSTAGE;

    DWORD* pState = &D3D__TextureState[stage][0];
    DWORD op = pState[D3DTSS_COLOROP];

    do {
        DWORD arg0 = pState[D3DTSS_COLORARG0];
        DWORD arg1 = pState[D3DTSS_COLORARG1];
        DWORD arg2 = pState[D3DTSS_COLORARG2];
        DWORD ocwResult = (pState[D3DTSS_RESULTARG] == D3DTA_TEMP)
                        ? OCW_SUM_DST_REG_D
                        : OCW_SUM_DST_REG_C;

        while (TRUE)
        {
            DWORD icw;
            DWORD ocw = ocwResult;

            switch (op)
            {
            case D3DTOP_DISABLE:
                if (state & CSTATE_FIRSTSTAGE)
                {
                    // Default is diffuse color: A=diffuse, B=1, C=0, D=0.

                    icw = (ICW_D_SOURCE_REG_4 << 24)
                        | (ICW_D_MAP_UNSIGNED_INVERT << 16)
                        | ((state & CSTATE_ALPHAREPLICATE) << 23);

                    // If COLOROP is DISABLE, set the defaults and finish:

                    if (!(state & CSTATE_ALPHAREPLICATE))
                    {
                        *(pBuffer + 0) = icw;
                        *(pBuffer + 9) = ocw;
                        *(pBuffer + 18) = icw | (0x10 << 24);
                        *(pBuffer + 27) = ocw;
                        pBuffer++;
                        stage++;

                        goto AllDone;
                    }
                }
                else
                {
                    // The COLOROP is enabled, but this is the ALPHAOP and it's
                    // disabled.  Don't enable the combiner:

                    ocw = 0;
                    icw = 0;
                }
                break;
            case D3DTOP_SELECTARG1:
                icw = CombinerSelect1(state, arg1);
                break;
            case D3DTOP_SELECTARG2:
                icw = CombinerSelect2(state, arg2);
                break;
            case D3DTOP_MODULATE4X:
                ocw |= OCW_OP_SHIFTLEFTBY2;
                icw = CombinerModulate(state, arg1, arg2);
                break;
            case D3DTOP_MODULATE2X:
                ocw |= OCW_OP_SHIFTLEFTBY1;
                // Fall through...
            case D3DTOP_MODULATE:
                icw = CombinerModulate(state, arg1, arg2);
                break;
            case D3DTOP_ADDSIGNED2X:
                ocw |= OCW_OP_SHIFTLEFTBY1_BIAS;
                // Fall through...
            case D3DTOP_ADDSIGNED:
                ocw |= OCW_OP_NOSHIFT_BIAS;
                // Fall through...
            case D3DTOP_ADD:
                icw = CombinerAdd(state, arg1, arg2);
                break;
            case D3DTOP_SUBTRACT:
                icw = CombinerSub(state, arg1, arg2);
                break;
            case D3DTOP_ADDSMOOTH:
                icw = CombinerAddSmooth(state, arg1, arg2);
                break;
            case D3DTOP_BLENDDIFFUSEALPHA:
            case D3DTOP_BLENDCURRENTALPHA:
            case D3DTOP_BLENDTEXTUREALPHA:
            case D3DTOP_BLENDFACTORALPHA:
                icw = CombinerBlendAlpha(state, arg1, arg2,
                            op - D3DTOP_BLENDDIFFUSEALPHA + D3DTA_DIFFUSE);
                break;
            case D3DTOP_BLENDTEXTUREALPHAPM:
                icw = CombinerBlendAlphaPM(state, arg1, arg2);
                break;
            case D3DTOP_PREMODULATE:
                icw = CombinerPremodulate(state, arg1, arg2);
                break;
            case D3DTOP_MODULATEALPHA_ADDCOLOR:
                icw = CombinerModulateAlpha(state, arg1, arg2, 0);
                break;
            case D3DTOP_MODULATECOLOR_ADDALPHA:
                icw = CombinerModulateColor(state, arg1, arg2, 0);
                break;
            case D3DTOP_MODULATEINVALPHA_ADDCOLOR:
                icw = CombinerModulateAlpha(state, arg1, arg2, CFLAG_COMPLEMENT);
                break;
            case D3DTOP_MODULATEINVCOLOR_ADDALPHA:
                icw = CombinerModulateColor(state, arg1, arg2, CFLAG_COMPLEMENT);
                break;
            case D3DTOP_BUMPENVMAP:
            case D3DTOP_BUMPENVMAPLUMINANCE:
                icw = NewKelvinBumpMap(state, arg1);
                break;
            case D3DTOP_DOTPRODUCT3:
                icw = CombinerDotProduct(state, arg1, arg2);
                ocw >>= 4;
                ocw |= 0x00082000;

                // Disable ICW and OCW for alpha:

                *(pBuffer + 18) = 0;
                *(pBuffer + 27) = 0;
                state |= CSTATE_NEXTSTAGE;
                break;
            case D3DTOP_MULTIPLYADD:
                icw = CombinerMultiplyAdd(state, arg0, arg1, arg2);
                break;
            case D3DTOP_LERP:
                icw = CombinerLerp(state, arg0, arg1, arg2);
                break;
            default:
                NODEFAULT("Unexpected OP\n");
            }

            if ((icw & 0xff000000) == 0xff000000)
            {
                // This stage references a non-existent texture.  Just set it
                // back to "select current":

                if (state & CSTATE_FIRSTSTAGE)
                {
                    // Current = diffuse in stage 0

                    icw = (ICW_D_SOURCE_REG_4 << 24)
                        | (ICW_D_MAP_UNSIGNED_INVERT << 16);
                }
                else
                {
                    icw = (ICW_D_SOURCE_REG_C << 24)
                        | (ICW_D_MAP_UNSIGNED_INVERT << 16);
                }

                icw |= ((state & CSTATE_ALPHAREPLICATE) << 23);
            }

            DWORD alphaOffset = (state & CSTATE_ALPHAOFFSET);

            *(DWORD*)((BYTE*) pBuffer + alphaOffset) = icw;
            *(DWORD*)((BYTE*) pBuffer + alphaOffset + 9*4) = ocw;

            if (state & CSTATE_NEXTSTAGE)
                goto NextStage;

            // For alpha, always enable alpha replication:

            state |= (CSTATE_ALPHAREPLICATE | CSTATE_ALPHAOFFSET | CSTATE_NEXTSTAGE);

            arg0 = pState[D3DTSS_ALPHAARG0];
            arg1 = pState[D3DTSS_ALPHAARG1];
            arg2 = pState[D3DTSS_ALPHAARG2];
            op = pState[D3DTSS_ALPHAOP];
        }

NextStage:

        pBuffer++;
        stage++;
        if (stage == 4)
            goto AllDone;

        state = stage;
        pState = &D3D__TextureState[stage][0];
        op = pState[D3DTSS_COLOROP];

    } while (op != D3DTOP_DISABLE);

AllDone:

    // Clear any unused stages:

    DWORD usedStages = stage - startStage;
    DWORD unusedStages = 8 - usedStages;

    do {
        *(pBuffer) = 0;
        *(pBuffer + 9) = 0;
        *(pBuffer + 18) = 0;
        *(pBuffer + 27) = 0;
        pBuffer++;

    } while (--unusedStages != 0);

    controlWords[0] = PUSHER_METHOD(NV097_SET_COMBINER_COLOR_ICW, 8);
    controlWords[9] = PUSHER_METHOD(NV097_SET_COMBINER_COLOR_OCW, 8);
    controlWords[18] = PUSHER_METHOD(NV097_SET_COMBINER_ALPHA_ICW, 8);
    controlWords[27] = PUSHER_METHOD(NV097_SET_COMBINER_ALPHA_OCW, 8);

    DWORD *pPush = pDevice->StartPush();

    Push1V(pPush, NV097_SET_COMBINER_CONTROL, usedStages);

    memcpy((void*) (pPush + 2), &controlWords[0], sizeof(controlWords));

    pPush += 2 + sizeof(controlWords) / 4;

    // Hit the specular-enable register if the specular-needed state changes,
    // and specular isn't already enabled via the render state:

    if ((pDevice->m_StateFlags ^ oldStateFlags) & STATE_COMBINERNEEDSSPECULAR)
    {
        if (!D3D__RenderState[D3DRS_SPECULARENABLE])
        {
            Push1(pPush,
                  NV097_SET_SPECULAR_ENABLE,
                  (pDevice->m_StateFlags & STATE_COMBINERNEEDSSPECULAR) != 0);

            pPush += 2;
        }
    }

    pDevice->EndPush(pPush);
}

}
