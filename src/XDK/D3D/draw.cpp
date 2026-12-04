// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Inline array and draw arrays primitives; claims checked against the 4134 XBE. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"
#include "pusher.h"

// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define NV097_SET_BEGIN_END 0x17fc
#define NV097_DRAW_ARRAYS 0x1810
#define NV097_INLINE_ARRAY 0x1818
#define PUSHER_NOINC(method) ((method) + 0x40000000)
#define NV097_SET_BEGIN_END_OP_END 0
#define DRAW_COUNT_BATCH 256
#define MAX_PUSH_METHOD_SIZE 2047
#define STATE_BRACKET 0x800
#define STATE_BRACKET_FENCE 0x1000
#define SETFENCE_SEGMENT 1
#define min(a,b) (((a) < (b)) ? (a) : (b))

namespace D3D {
DWORD WINAPI SetFence(DWORD Flags);
}
#define g_pDevice D3D8::D3D_g_pDevice
using D3D::XMETAL_StartPushCount;

namespace D3D {

// Copies dwords to write-combined memory, 64 bytes at a time with non-temporal
// stores once the destination is 32-byte aligned.
// Address: 0x00198FD0
// Status: matching
void WINAPI FastCopyToWC(
    DWORD *pPush,
    DWORD *pSource,
    DWORD dwCount)
{
    __asm
    {
        mov esi,pSource
        mov edi,pPush
        mov edx,dwCount
        mov ecx,edi
        neg ecx
        and ecx,0x1f
        shr ecx,2       // (-dest & 0x1f) / 4
        cmp edx,ecx     // Enough to align?
        jg do_align
        mov ecx,edx     // Not enough, use simple copy
        jmp finish
    do_align:
        sub edx,ecx
        rep movsd
        mov ecx,edx
        jmp enter_loop
        ALIGN 16
    copy_loop:
        prefetchnta [esi+64]
        prefetchnta [esi+96]
        movq mm0,[esi]
        movq mm1,[esi+8]
        movq mm2,[esi+16]
        movq mm3,[esi+24]
        movq mm4,[esi+32]
        movq mm5,[esi+40]
        movq mm6,[esi+48]
        movq mm7,[esi+56]
        movntq [edi],mm0
        movntq [edi+8],mm1
        movntq [edi+16],mm2
        movntq [edi+24],mm3
        movntq [edi+32],mm4
        movntq [edi+40],mm5
        movntq [edi+48],mm6
        movntq [edi+56],mm7
        nop
        nop
        add esi,64
        add edi,64
    enter_loop:
        sub ecx,16
        jge copy_loop
        add ecx,16
    finish:
        rep movsd
        emms
    }
}

}

// Address: 0x00199060
// Status: matching
extern "C"
void WINAPI D3DDevice_DrawVerticesUP(
    DWORD PrimitiveType,
    UINT VertexCount,
    const void *pVertexStreamZeroData,
    UINT VertexStreamZeroStride)
{
    D3D::CDevice *pDevice = g_pDevice;

    pDevice->SetStateUP();

    DWORD *pPush = pDevice->StartPush();

    Push1V(pPush, NV097_SET_BEGIN_END, PrimitiveType);

    pDevice->EndPush(pPush + 2);

    // StartBracket
    pDevice->m_StateFlags |= STATE_BRACKET;

    InlineAttributeData *pAttributeData = &pDevice->m_InlineAttributeData[0];

    DWORD *pVertexStart = (DWORD*) ((BYTE*) pVertexStreamZeroData
                                   + pDevice->m_InlineStartOffset);

    DWORD attributeCount = pDevice->m_InlineAttributeCount;

    DWORD delta = (VertexStreamZeroStride + pDevice->m_InlineDelta);

    pAttributeData[attributeCount - 1].UP_Delta = delta;

    DWORD batchLimit = (VertexCount <= 16)
                     ? 16
                     : (MAX_PUSH_METHOD_SIZE / pDevice->m_InlineVertexDwords);

    while (TRUE)
    {
        DWORD batchCount = min(batchLimit, VertexCount);

        VertexCount -= batchCount;

        DWORD count = batchCount * pDevice->m_InlineVertexDwords;

        DWORD *pPush2 = XMETAL_StartPushCount(pDevice, count + 3);

        PushCount(pPush2++, PUSHER_NOINC(NV097_INLINE_ARRAY), count);

        if ((count >= 128) && (attributeCount == 1) && (delta == 0))
        {
            D3D::FastCopyToWC(pPush2, pVertexStart, count);

            pVertexStart += count;
            pPush2 += count;
        }
        else
        {
            _asm {
                mov edx, batchCount;
                mov esi, pVertexStart;
                mov edi, pPush2;
            Vertex_Loop:
                mov ebx, pAttributeData;
                mov eax, attributeCount;
            Attribute_Loop:
                mov ecx, [ebx].UP_Count;
                rep movsd;
                add esi, [ebx].UP_Delta;
                add ebx, size InlineAttributeData;
                dec eax;
                jnz Attribute_Loop;
                dec edx;
                jnz Vertex_Loop;
                mov pPush2, edi;
                mov pVertexStart, esi;
            }
        }

        if (VertexCount == 0)
        {
            Push1V(pPush2, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_END);

            pDevice->EndPush(pPush2 + 2);

            // EndBracket
            if (pDevice->m_StateFlags & STATE_BRACKET_FENCE)
            {
                D3D::SetFence(SETFENCE_SEGMENT);
            }
            pDevice->m_StateFlags &= ~(STATE_BRACKET | STATE_BRACKET_FENCE);
            return;
        }

        pDevice->EndPush(pPush2);
    }
}

// Address: 0x001991C0
// Status: matching
extern "C"
void WINAPI D3DDevice_DrawIndexedVerticesUP(
    DWORD PrimitiveType,
    UINT VertexCount,
    const void *pIndexData,
    const void *pVertexStreamZeroData,
    UINT VertexStreamZeroStride)
{
    D3D::CDevice *pDevice = g_pDevice;

    pDevice->SetStateUP();

    DWORD *pPush = pDevice->StartPush();

    Push1V(pPush, NV097_SET_BEGIN_END, PrimitiveType);

    pDevice->EndPush(pPush + 2);

    // StartBracket
    pDevice->m_StateFlags |= STATE_BRACKET;

    InlineAttributeData *pAttributeData = &pDevice->m_InlineAttributeData[0];

    DWORD *pVertexStart = (DWORD*) ((BYTE*) pVertexStreamZeroData
                                   + pDevice->m_InlineStartOffset);

    DWORD attributeCount = pDevice->m_InlineAttributeCount;

    DWORD batchLimit = (VertexCount <= 16)
                     ? 16
                     : (MAX_PUSH_METHOD_SIZE / pDevice->m_InlineVertexDwords);

    while (TRUE)
    {
        DWORD batchCount = min(batchLimit, VertexCount);

        VertexCount -= batchCount;

        DWORD count = batchCount * pDevice->m_InlineVertexDwords;

        DWORD *pPush2 = XMETAL_StartPushCount(pDevice, count + 3);

        PushCount(pPush2++, PUSHER_NOINC(NV097_INLINE_ARRAY), count);

        _asm {
            mov edx, pIndexData
            mov edi, pPush2;
        Vertex_Loop:
            movzx esi, word ptr [edx];
            add edx, 2;
            mov eax, attributeCount;
            imul esi, VertexStreamZeroStride;
            mov ebx, pAttributeData;
            add esi, pVertexStart
        Attribute_Loop:
            mov ecx, [ebx].UP_Count;
            rep movsd;
            add esi, [ebx].UP_Delta;
            add ebx, size InlineAttributeData;
            dec eax;
            jnz Attribute_Loop;
            dec batchCount;
            jnz Vertex_Loop;
            mov pPush2, edi;
            mov pIndexData, edx;
        }

        if (VertexCount == 0)
        {
            Push1V(pPush2, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_END);

            pDevice->EndPush(pPush2 + 2);

            // EndBracket
            if (pDevice->m_StateFlags & STATE_BRACKET_FENCE)
            {
                D3D::SetFence(SETFENCE_SEGMENT);
            }
            pDevice->m_StateFlags &= ~(STATE_BRACKET | STATE_BRACKET_FENCE);
            return;
        }

        pDevice->EndPush(pPush2);
    }
}

// Address: 0x00199300
// Status: matching
// Symbol: _D3DDevice_DrawVertices@12
extern "C"
void WINAPI D3DDevice_DrawVertices(
    DWORD PrimitiveType,
    UINT StartVertex,
    UINT VertexCount)
{
    D3D::CDevice *pDevice = g_pDevice;

    pDevice->SetStateVB(0);

    DWORD drawArraysCount = ((VertexCount - 1) / DRAW_COUNT_BATCH) + 1;

    DWORD *pPush = XMETAL_StartPushCount(pDevice, drawArraysCount + 5);

    Push1V(pPush, NV097_SET_BEGIN_END, PrimitiveType);

    PushCountV(pPush + 2, PUSHER_NOINC(NV097_DRAW_ARRAYS), drawArraysCount);

    while (VertexCount > DRAW_COUNT_BATCH)
    {
        *(pPush + 3) = ((DRAW_COUNT_BATCH - 1) << 24) | StartVertex;

        pPush++;

        StartVertex += DRAW_COUNT_BATCH;
        VertexCount -= DRAW_COUNT_BATCH;
    }

    *(pPush + 3) = ((VertexCount - 1) << 24) | StartVertex;

    Push1V(pPush + 4, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_END);

    pDevice->EndPush(pPush + 6);
}

#pragma warning(push)
#pragma warning(disable:4799)

// Copies a block of 16-bit indices (count dwords of them, count >= 15 + 16)
// with non-temporal stores, leaving the first dword free for the alignment
// header the caller already wrote.
__forceinline void MMXMemCpyDwordBlock(
    const void *pDst,
    const void *pSrc,
    DWORD count)
{
    __asm
    {
        mov esi,pSrc
        mov edi,pDst
        mov ecx,count
        sub ecx,15
        shr ecx,4
        prefetchnta [esi+60]
        prefetchnta [esi+92]
        // Move 30 indices, 15 dwords
        mov eax,[esi+0]
        movq mm1,[esi+4]
        movq mm2,[esi+12]
        movq mm3,[esi+20]
        movq mm4,[esi+28]
        movq mm5,[esi+36]
        movq mm6,[esi+44]
        movq mm7,[esi+52]
        nop
        nop
        mov [edi+4],eax
        movntq [edi+8],mm1
        movntq [edi+16],mm2
        movntq [edi+24],mm3
        movntq [edi+32],mm4
        movntq [edi+40],mm5
        movntq [edi+48],mm6
        movntq [edi+56],mm7
        add esi,60
        add edi,64
        align 16
    copy_loop:
        prefetchnta [esi+64]
        prefetchnta [esi+96]
        // Move 32 indices, 16 dwords
        movq mm0,[esi]
        movq mm1,[esi+8]
        movq mm2,[esi+16]
        movq mm3,[esi+24]
        movq mm4,[esi+32]
        movq mm5,[esi+40]
        movq mm6,[esi+48]
        movq mm7,[esi+56]
        nop
        nop
        movntq [edi],mm0
        movntq [edi+8],mm1
        movntq [edi+16],mm2
        movntq [edi+24],mm3
        movntq [edi+32],mm4
        movntq [edi+40],mm5
        movntq [edi+48],mm6
        movntq [edi+56],mm7
        add esi,64
        add edi,64
        dec ecx
        jnz copy_loop
    }
}

#pragma warning(pop)

#define NV097_ARRAY_ELEMENT16 0x1800
#define NV097_ARRAY_ELEMENT32 0x1808
#define ARRAY_ELEMENT16_BATCH 511
#define ARRAY_ELEMENT16_BLOCK_VERTICES_MIN (30 + 32)

// Address: 0x001993A0
// Status: matching
// Symbol: _D3DDevice_DrawIndexedVertices@12
extern "C"
void WINAPI D3DDevice_DrawIndexedVertices(
    DWORD PrimitiveType,
    UINT VertexCount,
    const WORD *pIndexData)
{
    D3D::CDevice *pDevice = g_pDevice;

    pDevice->SetStateVB(pDevice->m_IndexBase);

    // StartBracket
    pDevice->m_StateFlags |= STATE_BRACKET;

    DWORD *pPush = XMETAL_StartPushCount(pDevice, 2 + 7 + 1 + ARRAY_ELEMENT16_BATCH);

    Push1V(pPush, NV097_SET_BEGIN_END, PrimitiveType);

    pPush += 2;

    // Dwords until the push buffer pointer is 32-byte aligned.
    DWORD dwAlign = (DWORD) (-((INT) pPush) & 0x1f) / 4;

    if ((VertexCount >= ARRAY_ELEMENT16_BLOCK_VERTICES_MIN + 2*dwAlign))
    {
        if (dwAlign)
        {
            dwAlign--;

            PushCount(pPush, PUSHER_NOINC(NV097_ARRAY_ELEMENT16), dwAlign);

            __asm
            {
                mov esi,pIndexData
                mov edi,pPush
                add edi,4
                mov ecx,dwAlign
                rep movsd
            }

            pPush += dwAlign + 1;
            pIndexData += dwAlign * 2;
            VertexCount -= dwAlign * 2;
        }

        DWORD CountOfBatches = VertexCount / (ARRAY_ELEMENT16_BATCH * 2);

        DWORD RemainingVertices =
            VertexCount - CountOfBatches * ARRAY_ELEMENT16_BATCH * 2;

        DWORD arrayCount =
            (RemainingVertices >= ARRAY_ELEMENT16_BLOCK_VERTICES_MIN) ?
                (((RemainingVertices >> 1) + 1) & ~0xf) - 1 :
                    ARRAY_ELEMENT16_BATCH;

        do
        {
            PushCount(pPush, PUSHER_NOINC(NV097_ARRAY_ELEMENT16), arrayCount);

            MMXMemCpyDwordBlock((void*) pPush, pIndexData, arrayCount);

            pIndexData += arrayCount*2;
            VertexCount -= arrayCount*2;

            pDevice->EndPush(pPush + 1 + arrayCount);

            pPush = XMETAL_StartPushCount(pDevice, 1 + ARRAY_ELEMENT16_BATCH + 4);

            arrayCount = ARRAY_ELEMENT16_BATCH;

        } while(VertexCount >= ARRAY_ELEMENT16_BATCH * 2);

        __asm emms
    }

    DWORD arrayCount = VertexCount >> 1;

    PushCount(pPush, PUSHER_NOINC(NV097_ARRAY_ELEMENT16), arrayCount);

    __asm
    {
        mov esi,pIndexData
        mov edi,pPush
        add edi,4
        mov ecx,arrayCount
        rep movsd
    }

    pIndexData += 2 * arrayCount;
    pPush += arrayCount + 1;

    if (VertexCount & 1)
    {
        Push1V(pPush, NV097_ARRAY_ELEMENT32, (DWORD) *pIndexData);

        pPush += 2;
    }

    Push1V(pPush, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_END);

    pDevice->EndPush(pPush + 2);

    // EndBracket
    if (pDevice->m_StateFlags & STATE_BRACKET_FENCE)
    {
        D3D::SetFence(SETFENCE_SEGMENT);
    }
    pDevice->m_StateFlags &= ~(STATE_BRACKET | STATE_BRACKET_FENCE);
}

// Immediate-mode vertex submission (drawprim.cpp).  The push stores are
// volatile: the original keeps them in source order.
#define NV097_SET_VERTEX4F 0x1518
#define NV097_SET_VERTEX_DATA2F_M(r) (0x1880 + (r) * 8)
#define NV097_SET_VERTEX_DATA4F_M(r) (0x1a00 + (r) * 16)
#define D3DVSDE_VERTEX (-1)

namespace D3D {
void WINAPI SetState();
}

// Address: 0x00199600
// Status: matching
extern "C"
void WINAPI D3DDevice_SetVertexData2f(
    INT Register,
    FLOAT a,
    FLOAT b)
{
    D3D::CDevice *pDevice = g_pDevice;

    DWORD *pPush = pDevice->StartPush();

    Push2V(pPush, NV097_SET_VERTEX_DATA2F_M(Register), *(DWORD *)&a, *(DWORD *)&b);

    pDevice->EndPush(pPush + 3);
}

// Address: 0x00199640
// Status: matching
// Quality: stand-in (the push pointer is a plain DWORD * cast to volatile at each store, where the library declares it PPUSH)
extern "C"
void WINAPI D3DDevice_SetVertexData4f(
    INT Register,
    FLOAT a,
    FLOAT b,
    FLOAT c,
    FLOAT d)
{
    D3D::CDevice *pDevice = g_pDevice;

    DWORD *pPush = pDevice->StartPush();

    ((volatile DWORD *)pPush)[0] = PUSHER_METHOD((Register == D3DVSDE_VERTEX)
                                       ? NV097_SET_VERTEX4F
                                       : NV097_SET_VERTEX_DATA4F_M(Register), 4);
    ((volatile DWORD *)pPush)[1] = *(DWORD *)&a;
    ((volatile DWORD *)pPush)[2] = *(DWORD *)&b;
    ((volatile DWORD *)pPush)[3] = *(DWORD *)&c;
    ((volatile DWORD *)pPush)[4] = *(DWORD *)&d;

    pDevice->EndPush(pPush + 5);
}

// Address: 0x001996A0
// Status: matching
extern "C"
void WINAPI D3DDevice_Begin(
    DWORD PrimitiveType)
{
    D3D::CDevice *pDevice = g_pDevice;

    D3D::SetState();

    DWORD *pPush = pDevice->StartPush();

    Push1V(pPush, NV097_SET_BEGIN_END, PrimitiveType);

    pDevice->EndPush(pPush + 2);

    // StartBracket
    pDevice->m_StateFlags |= STATE_BRACKET;
}

// Address: 0x001996E0
// Status: matching
extern "C"
void WINAPI D3DDevice_End()
{
    D3D::CDevice *pDevice = g_pDevice;

    DWORD *pPush = pDevice->StartPush();

    Push1V(pPush, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_END);

    pDevice->EndPush(pPush + 2);

    // EndBracket
    if (pDevice->m_StateFlags & STATE_BRACKET_FENCE)
    {
        D3D::SetFence(SETFENCE_SEGMENT);
    }
    pDevice->m_StateFlags &= ~(STATE_BRACKET | STATE_BRACKET_FENCE);
}
