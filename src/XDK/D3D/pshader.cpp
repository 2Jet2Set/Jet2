// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Pixel shaders and the AllocContiguousMemory export; claims checked
   against the 4134 XBE.  The 4134 library has no debug validation and keeps
   the PixelShader header (reference count, owner flag, definition pointer)
   in front of the copied definition. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pusher.h"

extern "C" void * __stdcall GlobalAlloc(UINT, SIZE_T);
extern "C" void * __stdcall LocalFree(void *);
extern "C" __declspec(dllimport) void __stdcall MmFreeContiguousMemory(void *);
extern "C" __declspec(dllimport) void * __stdcall MmAllocateContiguousMemoryEx(
    ULONG NumberOfBytes, ULONG LowestAcceptableAddress, ULONG HighestAcceptableAddress,
    ULONG Alignment, ULONG Protect);

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define PAGE_READWRITE 0x00000004
#define PAGE_WRITECOMBINE 0x00000400
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define S_OK ((HRESULT)0L)
#define D3DDIRTYFLAG_COMBINERS 0x00000800
#define D3DDIRTYFLAG_SPECFOG_COMBINER 0x00002000
#define D3DRS_TEXTUREFACTOR 129
#define D3DRS_PSTEXTUREMODES 117
#define PS_GLOBALFLAGS_TEXMODE_ADJUST 0x1
#define NV097_SET_COMBINER_ALPHA_ICW(i) (0x0260 + (i) * 4)
#define NV097_SET_COMBINER_FACTOR0(i) (0x0a60 + (i) * 4)
#define NV097_SET_COMBINER_SPECULAR_FOG_CW0 0x0288
#define NV097_SET_SHADER_CLIP_PLANE_MODE 0x17f8
#define NV097_SET_EYE_VECTOR(i) (0x181c + (i) * 4)
#define D3DRS_PSCONSTANT0_0 10
#define D3DRS_PSCONSTANT1_0 18
#define D3DRS_PSFINALCOMBINERCONSTANT0 43
#define NV097_SET_SPECULAR_FOG_FACTOR(i) (0x1e20 + (i) * 4)
#define NV097_SET_COMBINER_COLOR_OCW(i) (0x1e40 + (i) * 4)
#define NV097_SET_DOT_RGBMAPPING 0x1e74
#define NV097_SET_SHADER_OTHER_STAGE_INPUT 0x1e78

// The D3DPIXELSHADERDEF register image, in the order it is pushed.
struct D3DPIXELSHADERDEF
{
    DWORD PSAlphaInputs[8];                 // +0x00
    DWORD PSFinalCombinerInputsABCD;        // +0x20
    DWORD PSFinalCombinerInputsEFG;         // +0x24
    DWORD PSConstant0[8];                   // +0x28
    DWORD PSConstant1[8];                   // +0x48
    DWORD PSAlphaOutputs[8];                // +0x68
    DWORD PSRGBInputs[8];                   // +0x88
    DWORD PSCompareMode;                    // +0xa8
    DWORD PSFinalCombinerConstant0;         // +0xac
    DWORD PSFinalCombinerConstant1;         // +0xb0
    DWORD PSRGBOutputs[8];                  // +0xb4
    DWORD PSCombinerCount;                  // +0xd4
    DWORD PSTextureModes;                   // +0xd8
    DWORD PSDotMapping;                     // +0xdc
    DWORD PSInputTexture;                   // +0xe0
    DWORD PSC0Mapping;                      // +0xe4
    DWORD PSC1Mapping;                      // +0xe8
    DWORD PSFinalCombinerConstants;         // +0xec
};

namespace D3D8 {
extern "C" DWORD D3D__RenderState[];
extern "C" DWORD D3D__DirtyFlags;
extern "C" void WINAPI D3DDevice_SetRenderState_TextureFactor(DWORD Value);
}

namespace D3D {

struct PixelShader
{
    DWORD RefCount;
    DWORD D3DOwned;
    D3DPIXELSHADERDEF *pPSDef;
};

DWORD * D3DFASTCALL CommonSetTextureBumpEnv(CDevice *pDevice, DWORD *pPush);
extern "C" void WINAPI D3DDevice_SetRenderStateNotInline(LONG State, DWORD Value);

//------------------------------------------------------------------------------
// Allocates write-combined contiguous memory for the title.

// Address: 0x00199B40
// Status: matching
extern "C"
void * WINAPI D3D_AllocContiguousMemory(
    SIZE_T Size,
    DWORD Alignment)
{
    return MmAllocateContiguousMemoryEx(Size,
                                        0,
                                        0x7ffffff,
                                        Alignment,
                                        PAGE_READWRITE | PAGE_WRITECOMBINE);
}

//------------------------------------------------------------------------------
// Frees memory allocated by the above method.

// Address: 0x00199B60
// Status: matching
extern "C"
void WINAPI D3D_FreeContiguousMemory(
    void *pMemory)
{
    MmFreeContiguousMemory(pMemory);
}

//------------------------------------------------------------------------------
// D3DDevice_CreatePixelShader

// Address: 0x00199B70
// Status: matching
extern "C"
HRESULT WINAPI D3DDevice_CreatePixelShader(
    CONST D3DPIXELSHADERDEF *pPSDef,
    DWORD* pHandle)
{
    // Allocate PixelShader struct with a D3DPIXELSHADERDEF struct appended
    // to the end

    PixelShader* pPixelShader = (PixelShader*) GlobalAlloc(0, sizeof(*pPixelShader) +
                                                              sizeof(D3DPIXELSHADERDEF));

    if (pPixelShader == NULL)
    {
        return E_OUTOFMEMORY;
    }

    pPixelShader->RefCount = 1;
    pPixelShader->D3DOwned = 1;

    // make pPSDef point to the D3DPIXELSHADERDEF struct appended to pPixelShader

    pPixelShader->pPSDef = (D3DPIXELSHADERDEF *)(pPixelShader + 1);

    // keep a copy of the pixel shader definition

    memcpy(pPixelShader->pPSDef, pPSDef, sizeof(D3DPIXELSHADERDEF));

    *pHandle = (DWORD) pPixelShader;

    return S_OK;
}

//------------------------------------------------------------------------------
// D3DDevice_DeletePixelShader

// Address: 0x00199BC0
// Status: matching
extern "C"
void WINAPI D3DDevice_DeletePixelShader(
    DWORD Handle)
{
    PixelShader* pPixelShader = (PixelShader*) Handle;

    // We have to employ a reference count because of state blocks:

    if ((--pPixelShader->RefCount == 0) && (pPixelShader->D3DOwned))
    {
        // only free the memory if it is owned by D3D

        LocalFree(pPixelShader);
    }
}

//------------------------------------------------------------------------------
// D3DDevice_SetPixelShader

// Address: 0x00199BE0
// Status: matching
// Symbol: _D3DDevice_SetPixelShader@4
extern "C"
void WINAPI D3DDevice_SetPixelShader(
    DWORD Handle)
{
    PixelShader* pPixelShader = (PixelShader*) Handle;

    CDevice* pDevice = D3D8::D3D_g_pDevice;

    PixelShader* pOldShader = (PixelShader*) pDevice->m_pPixelShader;
    pDevice->m_pPixelShader = pPixelShader;

    if (!pPixelShader)
    {
        D3D8::D3D__DirtyFlags |= (D3DDIRTYFLAG_COMBINERS | D3DDIRTYFLAG_SHADER_STAGE_PROGRAM);

        if (pDevice->m_ShaderUsesSpecFog != 0)
            D3D8::D3D__DirtyFlags |= D3DDIRTYFLAG_SPECFOG_COMBINER;

        // Restore the fixed function texture factor, which a pixel shader
        // overwrites through the combiner constants.

        D3D8::D3DDevice_SetRenderState_TextureFactor(D3D8::D3D__RenderState[D3DRS_TEXTUREFACTOR]);

        DWORD *pPush = pDevice->StartPush();

        pPush = CommonSetTextureBumpEnv(pDevice, pPush);

        Push1(pPush, NV097_SET_SHADER_OTHER_STAGE_INPUT, 0x210000);

        pDevice->EndPush(pPush + 2);

        return;
    }

    pDevice->m_ShaderUsesSpecFog = pPixelShader->pPSDef->PSFinalCombinerInputsABCD |
                                   pPixelShader->pPSDef->PSFinalCombinerInputsEFG;

    pDevice->m_ShaderAdjustsTexMode = pPixelShader->pPSDef->PSFinalCombinerConstants &
                                                    (PS_GLOBALFLAGS_TEXMODE_ADJUST << 8);

    D3DPIXELSHADERDEF *pPSDef = pPixelShader->pPSDef;

    pDevice->m_PSShaderStageProgram = pPSDef->PSTextureModes;

    D3D8::D3D__DirtyFlags |= D3DDIRTYFLAG_SHADER_STAGE_PROGRAM;

    DWORD *pPush = pDevice->StartPush();

    if (pOldShader == NULL)
        pPush = CommonSetTextureBumpEnv(pDevice, pPush);

    PushCount(pPush, NV097_SET_COMBINER_ALPHA_ICW(0), 8);
    memcpy((void*) (pPush + 1), &(pPSDef->PSAlphaInputs[0]), 8 * sizeof(DWORD));

    PushCount(pPush+9, NV097_SET_COMBINER_FACTOR0(0), 32);
    memcpy((void*) (pPush + 10), &(pPSDef->PSConstant0), 32 * sizeof(DWORD));

    Push1V(pPush+42, NV097_SET_SHADER_CLIP_PLANE_MODE, pPSDef->PSCompareMode);

    PushCount(pPush+44, NV097_SET_SPECULAR_FOG_FACTOR(0), 2);
    memcpy((void*) (pPush + 45), &(pPSDef->PSFinalCombinerConstant0), 2 * sizeof(DWORD));

    PushCount(pPush+47, NV097_SET_COMBINER_COLOR_OCW(0), 9);
    memcpy((void*) (pPush + 48), &(pPSDef->PSRGBOutputs[0]), 9 * sizeof(DWORD));

    PushCount(pPush+57, NV097_SET_DOT_RGBMAPPING, 2);
    memcpy((void*) (pPush + 58), &(pPSDef->PSDotMapping), 2 * sizeof(DWORD));

    if (pDevice->m_ShaderUsesSpecFog != 0)
    {
        PushCount(pPush+60, NV097_SET_COMBINER_SPECULAR_FOG_CW0, 2);
        memcpy((void*) (pPush + 61), &(pPSDef->PSFinalCombinerInputsABCD), 2 * sizeof(DWORD));

        pDevice->EndPush(pPush+63);
    }
    else
        pDevice->EndPush(pPush+60);     // count without specfog registers

    if (!(pDevice->m_StateFlags & STATE_PUREDEVICE))
    {
        memcpy(&(D3D8::D3D__RenderState[0]),
               pPSDef,
               sizeof(D3DPIXELSHADERDEF) - 3*sizeof(DWORD));

        D3D8::D3D__RenderState[D3DRS_PSTEXTUREMODES] = pPSDef->PSTextureModes;
    }
}

//------------------------------------------------------------------------------
// Converts a [0, 1] float to a byte, clamping out-of-range values.

inline BYTE Float2UChar(float in)
{
    if (in > 1.0f)
        in = 1.0f;
    else if (in < 0.0f)
        in = 0.0f;

    return (BYTE)FloatToLong(in * 255.0f + 0.5f);
}

//------------------------------------------------------------------------------
// D3DDevice_SetPixelShaderConstant

// Address: 0x00199DB0
// Status: matching
extern "C"
void WINAPI D3DDevice_SetPixelShaderConstant(
    DWORD Register,
    CONST void* pConstantData,
    DWORD ConstantCount)
{
    CDevice* pDevice = D3D8::D3D_g_pDevice;

    // The currently set pixel shader.
    D3DPIXELSHADERDEF *pPsd = ((PixelShader*) pDevice->m_pPixelShader)->pPSDef;

    float *pFloatData = (float *)pConstantData;
    for (UINT i = 0; i < ConstantCount; i++, Register++, pFloatData += 4)
    {
        DWORD dVal = (((DWORD)Float2UChar(pFloatData[3])) << 24) |
                     (((DWORD)Float2UChar(pFloatData[0])) << 16) |
                     (((DWORD)Float2UChar(pFloatData[1])) <<  8) |
                     (((DWORD)Float2UChar(pFloatData[2]))      );

        // Keep a copy of this constant.
        pDevice->m_pPixelShaderConstants[Register] = dVal;

        // The definition maps D3D constants to nVidia registers; write every
        // register this D3D constant is assigned to.
        for (UINT r = 0; r < 8; r++) // c0 registers
            if (((pPsd->PSC0Mapping >> (4*r)) & 0xf) == Register)
                D3DDevice_SetRenderStateNotInline(D3DRS_PSCONSTANT0_0 + r, dVal);

        for (r = 0; r < 8; r++) // c1 registers
            if (((pPsd->PSC1Mapping >> (4*r)) & 0xf) == Register)
                D3DDevice_SetRenderStateNotInline(D3DRS_PSCONSTANT1_0 + r, dVal);

        for (r = 0; r < 2; r++) // final combiner registers
            if (((pPsd->PSFinalCombinerConstants >> (4*r)) & 0xf) == Register)
                D3DDevice_SetRenderStateNotInline(D3DRS_PSFINALCOMBINERCONSTANT0 + r, dVal);

        // If c0 is being set, also set the static eye vector.
        if (Register == 0)
        {
            DWORD *pPush = pDevice->StartPush();

            // (c0.r, c0.g, c0.b) => (eye.x, eye.y, eye.z)
            PushCount(pPush, NV097_SET_EYE_VECTOR(0), 3);
            memcpy((void*) (pPush + 1), &(pFloatData[0]), 3 * sizeof(DWORD));

            pDevice->EndPush(pPush + 4);
        }
    }
}

}
