// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   The miniport hardware abstraction layer: memory controller, frame buffer,
   DAC, FIFO and graphics engine setup; claims checked against the 4134 XBE. */
#include "segments.h"
#include "../Win32.h"
#include "device.h"

#define NV_PMC_INTR_0 0x00000100
#define NV_PMC_INTR_EN_0 0x00000140
#define NV_PMC_ENABLE 0x00000200
#define NV_PMC_INTR_0_PGRAPH_PENDING 0x00001000
#define NV_PMC_INTR_0_PCRTC_PENDING 0x01000000
#define NV_PRAMDAC_NVPLL_COEFF 0x00680500
#define NV_PRAMDAC_MPLL_COEFF 0x00680504
#define NV_PRAMDAC_VPLL_COEFF 0x00680508
#define NV_PRMCIO_CRX__COLOR 0x006013d4
#define NV_PRMCIO_CR__COLOR 0x006013d5
#define NV_PCRTC_INTR_0 0x00600100
#define NV_PCRTC_INTR_EN_0 0x00600140
#define NV_PCRTC_CONFIG 0x00600804
#define NV_PFB_CFG0 0x00100200
#define NV_PFB_CFG1 0x00100204
#define NV_PFB_NVM 0x00100214
#define NV_PBUS_FBIO_RAM 0x00001218
#define NV_PBUS_FBIO_RAM_TYPE_MASK 0x00000100
#define BUFFER_SDRAM 2
#define BUFFER_DDRAM 3
#define INSTANCE_MEM_MAXSIZE 0x5000
#define PRAMIN_OFFSET 0x00700000
#define NV_PFIFO_RAMHT 0x00002210
#define NV_PFIFO_RAMFC 0x00002214
#define NUM_FIFOS_NV20 2
#define FC1_SIZE_NV20 0x40
#define NV_PVIDEO_DEBUG_2 0x00008088
#define NV_PVIDEO_DEBUG_3 0x0000808c
#define NV_PVIDEO_LUMINANCE(i) (0x00008910 + (i) * 4)
#define NV_PVIDEO_CHROMINANCE(i) (0x00008918 + (i) * 4)
#define NV_PVIDEO_SIZE_IN(i) (0x00008928 + (i) * 4)
#define NV_PVIDEO_POINT_IN(i) (0x00008930 + (i) * 4)
#define NV_PVIDEO_DS_DX(i) (0x00008938 + (i) * 4)
#define NV_PVIDEO_DT_DY(i) (0x00008940 + (i) * 4)
#define NV_PGRAPH_STATUS 0x00400700
#define NV_PGRAPH_INTR 0x00400100
#define NV_PGRAPH_CTX_CONTROL 0x00400144
#define NV_PGRAPH_CHANNEL_CTX_TABLE 0x00400780
#define NV_PGRAPH_CHANNEL_CTX_POINTER 0x00400784
#define NV_PGRAPH_CHANNEL_CTX_TRIGGER 0x00400788
#define NV_PFIFO_CACHE1_PUT 0x00003210
#define NV_PFIFO_CACHE1_GET 0x00003270
#define NV_PFIFO_CACHE0_HASH 0x00003058
#define NV_PFIFO_CACHE1_HASH 0x00003258
#define NV_PFIFO_CACHE1_DMA_PUT 0x00003240
#define NV_PFIFO_CACHE1_DMA_GET 0x00003244
#define NV_PFIFO_MODE 0x00002504
#define NV_PFIFO_DMA 0x00002508
#define NV_PFIFO_SIZE 0x0000250c
#define NV_PFIFO_CACHE1_DMA_STATE 0x00003228
#define NV_PFIFO_RUNOUT_PUT 0x00002410
#define NV_PFIFO_RUNOUT_GET 0x00002420
#define NV_PFIFO_CACHES 0x00002500
#define NV_PFIFO_TIMESLICE 0x0000204c
#define NV_PFIFO_CACHE1_PUSH0 0x00003200
#define NV_PFIFO_CACHE1_PUSH1 0x00003204
#define NV_PFIFO_CACHE1_DMA_PUSH 0x00003220
#define NV_PFIFO_CACHE1_DMA_FETCH 0x00003224
#define NV_PFIFO_CACHE1_DMA_INSTANCE 0x0000322c
#define NV_PFIFO_CACHE1_DMA_SUBROUTINE 0x0000324c
#define NV_PFIFO_CACHE1_REF 0x00003248
#define NV_PFIFO_CACHE1_PULL0 0x00003250
#define NV_PFIFO_CACHE1_PULL1 0x00003254
#define NV_PFIFO_CACHE1_ACQUIRE_0 0x00003260
#define NV_PFIFO_CACHE1_ACQUIRE_1 0x00003264
#define NV_PFIFO_CACHE1_ACQUIRE_2 0x00003268
#define NV_PFIFO_CACHE1_SEMAPHORE 0x0000326c
#define NV_PFIFO_CACHE1_ENGINE 0x00003280
#define NV_PFIFO_CACHE1_PUSH1_MODE_DMA 0x00000100
#define NV_PFIFO_CACHE1_DMA_PUSH_ACCESS_ENABLED 0x00000001
#define NV_RAMFC_DMA_PUT 0x00
#define NV_RAMFC_DMA_GET 0x04
#define NV_RAMFC_REF_CNT 0x08
#define NV_RAMFC_DMA_INST 0x0c
#define NV_RAMFC_DMA_METHOD 0x10
#define NV_RAMFC_DMA_FETCH_TRIG 0x14
#define NV_RAMFC_ENGINE_SUB_0 0x18
#define NV_RAMFC_PULL1_ENGINE 0x1c
#define NV_RAMFC_ACQUIRE_VALUE 0x20
#define NV_RAMFC_ACQUIRE_TIMESTAMP 0x24
#define NV_RAMFC_ACQUIRE_TIMEOUT 0x28
#define NV_RAMFC_SEMAPHORE_CTXDMA 0x2c
#define NV_RAMFC_DMA_SUBROUTINE_STATE 0x30
#define NV_PRAMIN 0x00700000

#define NV20_GR_CONTEXT_SIZE 0x37f0
#define NV_PFIFO_CACHE1_DMA_FETCH_LITTLE_ENDIAN 0x00000000
#define NV_PFIFO_CACHE1_DMA_CTL 0x00003230
#define NV_RAMHT_STATUS_VALID 1
#define NV20_KELVIN_PRIMITIVE 0x97
#define NV03_MEMORY_TO_MEMORY_FORMAT 0x39
#define NV04_CONTEXT_PATTERN 0x44
#define NV04_CONTEXT_COLOR_KEY 0x57
#define GRCTXCMN_NV20_WORDS 207
#define NV_PGRAPH_CTX_USER_CHANNEL_3D_TRUE 0x00000001
#define IDX_FMT_COUNT 35
#define CAS0_COUNT 29
#define CAS1_COUNT 29
#define CAS2_COUNT 29
#define ASSM_STATE_COUNT 2
#define IDX_CACHE0_COUNT 128
#define IDX_CACHE1_COUNT 128
#define IDX_CACHE2_COUNT 128
#define IDX_CACHE3_COUNT 128
#define VTX_FILE0_COUNT 192
#define VTX_FILE1_COUNT 480
#define XL_P_COUNT 0x220
#define XL_XFCTX_COUNT 0x300
#define XL_LTCTXA_COUNT 0x68
#define XL_LTCTXB_COUNT 0xd0
#define XL_LTC0_COUNT 4
#define XL_LTC1_COUNT 0x14
#define XL_LTC2_COUNT 0xf
#define XL_LTC3_COUNT 0xe
#define XL_VAB_COUNT 0x44
#define CRSTR_STIPP_COUNT 0x20
#define FD_CTRL_COUNT 0xf
#define ROP_REGS_COUNT 1
#define NV_IGRAPH_XF_XFCTX_EYEP 0x38
#define NV_IGRAPH_XF_XFCTX_CONS0 0x3c
#define NV_IGRAPH_XF_XFCTX_CONS1 0x3d
#define NV_IGRAPH_XF_XFCTX_CONS2 0x3e
#define NV_IGRAPH_XF_XFCTX_FOG 0x39
#define NV_IGRAPH_XF_XFCTX_CONS3 0x3f
#define NV_IGRAPH_XF_LTCTXA_ZERO 0x16
#define NV_IGRAPH_XF_LTCTXA_EYED 0x10
#define NV_IGRAPH_XF_LTCTXA_FR_AMB 0x11
#define NV_IGRAPH_XF_LTCTXA_CM_COL 0x13
#define NV_IGRAPH_XF_LTCTXA_FOGLIN 0x18
#define NV_IGRAPH_XF_LTC0_MONE 1
#define NV_IGRAPH_XF_LTC1_r0 4
#define NV_IGRAPH_XF_LTC1_r1 5
#define NV_IGRAPH_XF_LTC1_r2 6
#define NV_IGRAPH_XF_LTC1_r3 7
#define NV_IGRAPH_XF_LTC1_r4 8
#define NV_IGRAPH_XF_LTC1_r5 9
#define NV_IGRAPH_XF_LTC1_r6 10
#define NV_IGRAPH_XF_LTC1_r7 11
#define INST_RD32(base, inst, off) \
    (*(volatile DWORD *)((BYTE *)(base) + (((inst) + (NV_PRAMIN >> 4)) << 4) + (off)))

#define NV_PMC_ENABLE_PGRAPH 0x00001000
#define NV_PGRAPH_FIFO 0x00400720
#define NV_PGRAPH_FFINTFC_ST2 0x00400764
#define NV_PGRAPH_DEBUG_0 0x00400080
#define NV_PGRAPH_DEBUG_1 0x00400084
#define NV_PGRAPH_DEBUG_2 0x00400880
#define NV_PGRAPH_DEBUG_3 0x0040008c
#define NV_PGRAPH_DEBUG_4 0x00400090
#define NV_PGRAPH_DEBUG_5 0x00400094
#define NV_PGRAPH_DEBUG_6 0x00400b80
#define NV_PGRAPH_DEBUG_7 0x00400b84
#define NV_PGRAPH_DEBUG_8 0x00400098
#define NV_PGRAPH_DEBUG_9 0x0040009c
#define NV_PGRAPH_DEBUG_10 0x00400b88
#define NV_PGRAPH_RDI_INDEX 0x00400750
#define NV_PGRAPH_RDI_DATA 0x00400754
#define NV_PGRAPH_CTX_USER 0x00400148
#define NV_PGRAPH_CTX_SWITCH1 0x0040014c
#define NV_PGRAPH_CTX_SWITCH2 0x00400150
#define NV_PGRAPH_CTX_SWITCH3 0x00400154
#define NV_PGRAPH_CTX_SWITCH4 0x00400158
#define NV_PGRAPH_FBCFG0 0x004009a4
#define NV_PGRAPH_FBCFG1 0x004009a8
#define NV_PFIFO_DMA_TIMESLICE 0x00002044
#define NV_PFIFO_DELAY_0 0x00002040
#define NV_PFB_TILE(i) (0x00100240 + (i) * 16)
#define NV_PFB_TLIMIT(i) (0x00100244 + (i) * 16)
#define NV_PFB_TSIZE(i) (0x00100248 + (i) * 16)
#define NV_PFB_ZCOMP(i) (0x00100300 + (i) * 4)
#define NV_PFB_ZCOMP_OFFSET 0x00100324
#define NV_PGRAPH_TILE(i) (0x00400900 + (i) * 16)
#define NV_PGRAPH_TLIMIT(i) (0x00400904 + (i) * 16)
#define NV_PGRAPH_TSIZE(i) (0x00400908 + (i) * 16)
#define NV_PGRAPH_ZCOMP(i) (0x00400980 + (i) * 4)
#define NV_PGRAPH_ZCOMP_OFFSET 0x004009a0
#define NV_PFIFO_CACHE0_PUSH0 0x00003000
#define NV_PFIFO_CACHE0_PULL0 0x00003050
#define NV_IGRAPH_TC_MINTFCDEBUG_SELECT 0x00400750
#define NV_IGRAPH_TC_MINTFCDEBUG_DATA 0x00400754
#define NV_IGRAPH_TC_MINTFCDEBUG_TILE_ADDRESS(i) (0x00ea0000 | (((i) * 4 + 0x10) & 0x1ffc))
#define NV_IGRAPH_TC_MINTFCDEBUG_TLIMIT_ADDRESS(i) (0x00ea0000 | (((i) * 4 + 0x30) & 0x1ffc))
#define NV_IGRAPH_TC_MINTFCDEBUG_TPITCH_ADDRESS(i) (0x00ea0000 | (((i) * 4 + 0x50) & 0x1ffc))
#define NV_IGRAPH_TC_MINTFCDEBUG_ZCOMP_ADDRESS(i) (0x00ea0000 | (((i) * 4 + 0x90) & 0x1ffc))
#define RDI_REG_WR32(base, sel, addr, val) \
    { REG_WR32(base, sel, addr); REG_WR32(base, NV_IGRAPH_TC_MINTFCDEBUG_DATA, val); }

#define INST_WR32(base, inst, off, val) \
    (*(volatile DWORD *)((BYTE *)(base) + (((inst) + (NV_PRAMIN >> 4)) << 4) + (off)) = (val))

extern "C" __declspec(dllimport) ULONG WINAPI MmClaimGpuInstanceMemory(ULONG NumberOfBytes, ULONG *NumberOfPaddingBytes);

inline void REG_WR08(VOID *Ptr, ULONG Addr, BYTE Val)
{
    *((volatile BYTE*)((BYTE*)(Ptr) + (Addr))) = Val;
}
inline BYTE REG_RD08(VOID *Ptr, ULONG Addr)
{
    return *((volatile BYTE*)((BYTE*)(Ptr) + (Addr)));
}
inline void REG_WR32(VOID *Ptr, ULONG Addr, ULONG Val)
{
    *((volatile DWORD*)((BYTE*)(Ptr) + (Addr))) = Val;
}

#pragma optimize("s", on)

namespace D3D {

// Address: 0x00194520
// Status: matching
// Quality: stand-in (noinline on an inline function, to keep the body the original has)
// Symbol: ?ReserveInstMem@CMiniport@D3D@@QAEKK@Z
// Out-of-line copy of the inline allocator, kept by the linker from this
// object (mpcore.cpp inlines it everywhere).
__declspec(noinline) inline ULONG
CMiniport::ReserveInstMem(ULONG blocks)
{
    ULONG instance = m_FreeInstAddr;
    m_FreeInstAddr += blocks;
    return instance;
}

// Address: 0x00196800
// Status: matching
void
CMiniport::HalMcControlInit()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG M, N, P, O;

    m_McSave = REG_RD32(RegisterBase, NV_PMC_ENABLE);
    if (m_McSave == 0)
    {
        // Reset all devices and interrupts.
        REG_WR32(RegisterBase, NV_PMC_ENABLE, 0x00000000);
    }

    m_McSaveIntrEn0 = REG_RD32(RegisterBase, NV_PMC_INTR_EN_0);
    REG_WR32(RegisterBase, NV_PMC_ENABLE, 0xFFFFFFFF);

    M = REG_RD32(RegisterBase, NV_PRAMDAC_MPLL_COEFF) & 0xff;
    N = (REG_RD32(RegisterBase, NV_PRAMDAC_MPLL_COEFF) >> 8) & 0xff;
    P = (REG_RD32(RegisterBase, NV_PRAMDAC_MPLL_COEFF) >> 16) & 0x7;
    O = 1;

    m_MPllM = M;
    m_MPllN = N;
    m_MPllO = O;
    m_MPllP = P;
    m_MClk = (M != 0) ? (N * m_CrystalFreq / (1 << P) / M) : 0;

    M = REG_RD32(RegisterBase, NV_PRAMDAC_VPLL_COEFF) & 0xff;
    N = (REG_RD32(RegisterBase, NV_PRAMDAC_VPLL_COEFF) >> 8) & 0xff;
    P = (REG_RD32(RegisterBase, NV_PRAMDAC_VPLL_COEFF) >> 16) & 0x7;
    O = 1;

    m_VPllM = M;
    m_VPllN = N;
    m_VPllO = O;
    m_VPllP = P;
    m_VClk = (M != 0) ? (N * m_CrystalFreq / (1 << P) / M) : 0;

    M = REG_RD32(RegisterBase, NV_PRAMDAC_NVPLL_COEFF) & 0xff;
    N = (REG_RD32(RegisterBase, NV_PRAMDAC_NVPLL_COEFF) >> 8) & 0xff;
    P = (REG_RD32(RegisterBase, NV_PRAMDAC_NVPLL_COEFF) >> 16) & 0x7;
    O = 1;

    m_NVPllM = M;
    m_NVPllN = N;
    m_NVPllO = O;
    m_NVPllP = P;
    m_NVClk = (M != 0) ? (N * m_CrystalFreq / (1 << P) / M) : 0;
}

// Address: 0x00196967
// Status: matching
void
CMiniport::HalFbControlInit()
{
    BYTE *regbase = (BYTE *)m_RegisterBase;

    // Save off the chip's frame buffer state.
    m_FbSave0 = REG_RD32(regbase, NV_PFB_CFG0);
    m_FbSave1 = REG_RD32(regbase, NV_PFB_CFG1);

    if ((REG_RD32(regbase, NV_PBUS_FBIO_RAM) & NV_PBUS_FBIO_RAM_TYPE_MASK) == NV_PBUS_FBIO_RAM_TYPE_MASK)
    {
        m_VideoRamType = BUFFER_SDRAM;
    }
    else
    {
        m_VideoRamType = BUFFER_DDRAM;
    }

    // Claim the instance memory from the top of video memory.
    ULONG InstPadSize;

    m_InstMem = (void *)MmClaimGpuInstanceMemory(INSTANCE_MEM_MAXSIZE, &InstPadSize);

    m_InstMem = (BYTE *)m_InstMem - INSTANCE_MEM_MAXSIZE;

    // Everything starts after the BIOS.
    ULONG tmpAddr = PRAMIN_OFFSET + InstPadSize;

    // Hash table: 4K.
    m_HashTableAddr = tmpAddr;
    tmpAddr += 0x1000;

    REG_WR32(regbase, NV_PFIFO_RAMHT,
             (0x03000000 | ((InstPadSize >> 12) << 4) & 0x1f0));

    // NV20 has two distinct FIFO context areas.
    m_FifoContextAddr1 = tmpAddr;
    tmpAddr += NUM_FIFOS_NV20 * FC1_SIZE_NV20;
    m_FifoContextAddr2 = tmpAddr;
    tmpAddr += NUM_FIFOS_NV20 * 0x10;

    ULONG addr1;

    REG_WR32(regbase, NV_PFIFO_RAMFC,
             ((((m_FifoContextAddr2 & 0x1fc00) | 0x200) << 7) | ((m_FifoContextAddr1 >> 8) & 0x1fc)));

    m_FreeInstAddr = (tmpAddr - PRAMIN_OFFSET) >> 4;

    // Disable write protection of the instance memory.
    REG_WR32(regbase, NV_PFB_NVM, REG_RD32(regbase, NV_PFB_NVM) & ~1);

    for (addr1 = 0; addr1 < (INSTANCE_MEM_MAXSIZE) / 4; addr1++)
    {
        REG_WR32(regbase, PRAMIN_OFFSET + addr1 * 4 + InstPadSize, 0);
    }

    // Graphics context table.
    m_GrCtxTableBase = ReserveInstMem(8);
}

// Address: 0x00196A65
// Status: matching
void
CMiniport::HalDacControlInit()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    BYTE lock;
    ULONG data32;

    // Unlock the CRTC extended registers.
    REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x1f);
    lock = REG_RD08(RegisterBase, NV_PRMCIO_CR__COLOR);
    REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x1f);
    REG_WR08(RegisterBase, NV_PRMCIO_CR__COLOR, 0x57);

    REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x52);
    data32 = REG_RD08(RegisterBase, NV_PRMCIO_CR__COLOR);
    data32 += 4;
    REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x52);
    REG_WR08(RegisterBase, NV_PRMCIO_CR__COLOR, (BYTE)data32);

    // Overlay burst sizes and watermarks.
    REG_WR32(RegisterBase, NV_PVIDEO_DEBUG_2, (REG_RD32(RegisterBase, NV_PVIDEO_DEBUG_2) & 0xfffff43f) | (16 << 6));
    REG_WR32(RegisterBase, NV_PVIDEO_DEBUG_2, (REG_RD32(RegisterBase, NV_PVIDEO_DEBUG_2) & 0xf43fffff) | (16 << 22));
    REG_WR32(RegisterBase, NV_PVIDEO_DEBUG_3, (REG_RD32(RegisterBase, NV_PVIDEO_DEBUG_3) & 0xfffff40f) | (64 << 4));
    REG_WR32(RegisterBase, NV_PVIDEO_DEBUG_3, (REG_RD32(RegisterBase, NV_PVIDEO_DEBUG_3) & 0xf40fffff) | (64 << 20));

    REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x20);
    REG_WR08(RegisterBase, NV_PRMCIO_CR__COLOR, 41);
    REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x1b);
    REG_WR08(RegisterBase, NV_PRMCIO_CR__COLOR, 5);

    // Load the start address every hsync.
    REG_WR32(RegisterBase, NV_PCRTC_CONFIG, (REG_RD32(RegisterBase, NV_PCRTC_CONFIG) & ~5) | 2);

    // Relock if necessary.
    if (lock == 0)
    {
        REG_WR08(RegisterBase, NV_PRMCIO_CRX__COLOR, 0x1f);
        REG_WR08(RegisterBase, NV_PRMCIO_CR__COLOR, 0x99);
    }
}

// Address: 0x00196B34
// Status: matching
void
CMiniport::HalVideoControlInit()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    for (INT i = 0; i < 2; i++)
    {
        REG_WR32(RegisterBase, NV_PVIDEO_LUMINANCE(i), 0x00001000);
        REG_WR32(RegisterBase, NV_PVIDEO_CHROMINANCE(i), 0x00001000);
        REG_WR32(RegisterBase, NV_PVIDEO_DS_DX(i), 0x00100000);
        REG_WR32(RegisterBase, NV_PVIDEO_DT_DY(i), 0x00100000);
        REG_WR32(RegisterBase, NV_PVIDEO_POINT_IN(i), 0);
        REG_WR32(RegisterBase, NV_PVIDEO_SIZE_IN(i), 0xFFFFFFFF);
    }
}

// Address: 0x00196B6A
// Status: matching
void
CMiniport::HalGrControlInit()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG CtxTableBase = m_GrCtxTableBase;

    // Graphics channel context table register.
    REG_WR32(RegisterBase, NV_PGRAPH_CHANNEL_CTX_TABLE, CtxTableBase & 0xffff);
    for (INT i = 0; i < NUM_FIFOS_NV20; i++)
    {
        INST_WR32(RegisterBase, CtxTableBase, i * 4, 0);
    }
}

// Address: 0x00196B9A
// Status: matching
void
CMiniport::HalFifoControlInit()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    m_FifoRetryCount = 255;
    m_FifoUserBase = 0x00800000;

    m_FifoIntrEn0 = 0x01111111;

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUT, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_GET, 0);

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUT, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_GET, 0);

    REG_WR32(RegisterBase, NV_PFIFO_CACHE0_HASH, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_HASH, 0);

    REG_WR32(RegisterBase, NV_PFIFO_MODE, m_FifoMode);
    REG_WR32(RegisterBase, NV_PFIFO_DMA, 0);
    REG_WR32(RegisterBase, NV_PFIFO_SIZE, 0);

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_STATE, 0);

    REG_WR32(RegisterBase, NV_PFIFO_RUNOUT_PUT, 0);
    REG_WR32(RegisterBase, NV_PFIFO_RUNOUT_GET, 0);
}

// Address: 0x00196C0B
// Status: matching
void
CMiniport::HalGrIdle()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG pmc;

    while (REG_RD32(RegisterBase, NV_PGRAPH_STATUS))
    {
        pmc = REG_RD32(RegisterBase, NV_PMC_INTR_0);
        if (pmc & NV_PMC_INTR_0_PGRAPH_PENDING)
        {
            ServiceGrInterrupt();
        }
        if (pmc & NV_PMC_INTR_0_PCRTC_PENDING)
        {
            VBlank();
        }
    }
}

// Address: 0x00196C4A
// Status: matching
void
CMiniport::HalGrUnloadChannelContext(ULONG ChID)
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    // No need to unload an invalid channel.
    if (ChID == NUM_FIFOS_NV20)
        return;

    REG_WR32(RegisterBase, NV_PGRAPH_CHANNEL_CTX_POINTER, m_GrCtxTable[ChID] & 0xffff);
    REG_WR32(RegisterBase, NV_PGRAPH_CHANNEL_CTX_TRIGGER, 2);

    HalGrIdle();

    // Invalidate the hardware's channel ID.
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_CONTROL, 0x10000000);
}

// Address: 0x00196C83
// Status: matching
void
CMiniport::HalFifoContextSwitch(ULONG ChID)
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG FifoReassign, FifoPush, FifoPull;
    ULONG CurrentChID;
    ULONG PushPending;

    ULONG CtxtPtr = m_FifoContextAddr1;

    // Save CACHE1 state.
    FifoReassign = REG_RD32(RegisterBase, NV_PFIFO_CACHES);
    FifoPush = REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PUSH0);
    FifoPull = REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PULL0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH0, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL0, 0);

    // Bring the local contexts up to date for the outgoing channel.
    CurrentChID = REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PUSH1) & 0x1f;

    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_PUT), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUT));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_GET), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_GET));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_REF_CNT), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_REF));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_INST), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_INSTANCE));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_METHOD), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_STATE));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_FETCH_TRIG), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_FETCH));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_ENGINE_SUB_0), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_ENGINE));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_PULL1_ENGINE), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PULL1));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_ACQUIRE_VALUE), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_ACQUIRE_2));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_ACQUIRE_TIMESTAMP), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_ACQUIRE_1));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_ACQUIRE_TIMEOUT), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_ACQUIRE_0));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_SEMAPHORE_CTXDMA), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_SEMAPHORE));
    REG_WR32(RegisterBase, (ULONG)(CtxtPtr + (CurrentChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_SUBROUTINE_STATE), REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_SUBROUTINE));

    // A DMA channel with put != get has push pending.
    if (REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PUSH1) & NV_PFIFO_CACHE1_PUSH1_MODE_DMA)
    {
        PushPending = REG_RD32(RegisterBase, NV_PFIFO_DMA) & ~(1 << CurrentChID);
        if (REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUT) != REG_RD32(RegisterBase, NV_PFIFO_CACHE1_DMA_GET))
        {
            PushPending |= (1 << CurrentChID);
        }
        REG_WR32(RegisterBase, NV_PFIFO_DMA, PushPending);
    }

    // Switch to the new channel, setting DMA mode if it is a DMA channel.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH1, ChID & 0x1f);
    if ((m_FifoMode & (1 << ChID)) && (ChID != (NUM_FIFOS_NV20 - 1)))
    {
        REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH1, REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PUSH1) | NV_PFIFO_CACHE1_PUSH1_MODE_DMA);
    }

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUT, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_PUT)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_GET, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_GET)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_REF, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_REF_CNT)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_INSTANCE, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_INST)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_STATE, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_METHOD)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_FETCH, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_FETCH_TRIG)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_ENGINE, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_ENGINE_SUB_0)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL1, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_PULL1_ENGINE)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_ACQUIRE_2, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_ACQUIRE_VALUE)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_ACQUIRE_1, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_ACQUIRE_TIMESTAMP)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_ACQUIRE_0, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_ACQUIRE_TIMEOUT)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_SEMAPHORE, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_SEMAPHORE_CTXDMA)));
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_SUBROUTINE, REG_RD32(RegisterBase, (ULONG)(CtxtPtr + (ChID * FC1_SIZE_NV20) + NV_RAMFC_DMA_SUBROUTINE_STATE)));

    // If DMA, enable the DMA pusher.
    if ((m_FifoMode & (1 << ChID)) && (ChID != (NUM_FIFOS_NV20 - 1)))
    {
        REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUSH, NV_PFIFO_CACHE1_DMA_PUSH_ACCESS_ENABLED);
    }

    // Give the new channel time to do something useful before it is
    // switched out again.
    REG_WR32(RegisterBase, NV_PFIFO_TIMESLICE, 0x1fffff);

    // Restore CACHE1 state.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL0, FifoPull);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH0, FifoPush);
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, FifoReassign);
}

// Address: 0x00196E80
// Status: matching
void
CMiniport::HalDacLoad()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    REG_WR32(RegisterBase, NV_PCRTC_INTR_0, 1);
    REG_WR32(RegisterBase, NV_PCRTC_INTR_EN_0, 1);
}

// Address: 0x00196E92
// Status: matching
void
CMiniport::HalFifoAllocDMA(
    ULONG fetchTrigger,
    ULONG fetchSize,
    ULONG fetchRequests,
    OBJECTINFO *DataContext
    )
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG CacheData, InitCtxtPtr, grCtxTable;
    ULONG DefaultFetch;
    ULONG i;
    ULONG ChID = m_FifoChID;

    // Disable cache reassignment.
    CacheData = REG_RD32(RegisterBase, NV_PFIFO_CACHES);
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, 0);

    // Clear the graphics context buffer.
    for (i = 0; i < NV20_GR_CONTEXT_SIZE / 4; i++)
        INST_WR32(RegisterBase, m_FifoInstance, i * 4, 0);

    grCtxTable = m_GrCtxTableBase;

    INST_WR32(RegisterBase, grCtxTable, ChID * 4, m_FifoInstance);
    m_GrCtxTable[ChID] = m_FifoInstance;

    // Initialize the allocated FIFO context.
    InitCtxtPtr = m_FifoContextAddr1 + (ChID * FC1_SIZE_NV20);
    for (i = 0; i < FC1_SIZE_NV20 / 4; i++)
    {
        REG_WR32(RegisterBase, InitCtxtPtr + (i * 4), 0);
    }

    // Insert the instance; the rest of the context can start as zero.
    REG_WR32(RegisterBase, (ULONG)(InitCtxtPtr + NV_RAMFC_DMA_INST), DataContext->Instance);

    // Little endian only.
    DefaultFetch = NV_PFIFO_CACHE1_DMA_FETCH_LITTLE_ENDIAN;

    ULONG dmaFetch;

    // Trigger is in bytes: increments of 8 between 8 and 256.
    if (fetchTrigger < 8)
        fetchTrigger = 8;
    if (fetchTrigger > 256)
        fetchTrigger = 256;
    fetchTrigger = (fetchTrigger / 8) - 1;

    // Size is in bytes: increments of 32 between 32 and 256.
    if (fetchSize < 32)
        fetchSize = 32;
    if (fetchSize > 256)
        fetchSize = 256;
    fetchSize = (fetchSize / 32) - 1;

    // Requests are between 0 and 15.
    if (fetchRequests > 15)
        fetchRequests = 15;

    dmaFetch = ((fetchTrigger & 0x1f) << 3) |
        ((fetchSize & 0x7) << 13) |
        ((fetchRequests & 0x1f) << 16);

    DefaultFetch |= dmaFetch;

    REG_WR32(RegisterBase, (ULONG)(InitCtxtPtr + NV_RAMFC_DMA_FETCH_TRIG), DefaultFetch);

    // Set the channel mode to dma.
    m_FifoMode |= (1 << ChID);
    REG_WR32(RegisterBase, NV_PFIFO_MODE, m_FifoMode);

    // Disable cache1.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH0, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL0, 0);

    // Set the initial cache parameters.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH1, ChID & 0x1f);

    if (m_FifoMode & (1 << ChID))
        REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH1, REG_RD32(RegisterBase, NV_PFIFO_CACHE1_PUSH1) | NV_PFIFO_CACHE1_PUSH1_MODE_DMA);

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUT, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_GET, 0);

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_INSTANCE, DataContext->Instance);

    // Force a reload of the PTEs.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_CTL, 0);

    // Clear all pusher state.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_STATE, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_ENGINE, 0);

    // Set the default watermarks.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_FETCH, DefaultFetch);

    // Enable cache1.
    if (m_FifoMode & (1 << ChID))
        REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUSH, NV_PFIFO_CACHE1_DMA_PUSH_ACCESS_ENABLED);

    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL0, 1);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH0, 1);
    CacheData = 1;

    // Restore cache reassignability (always enabled here).
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, CacheData);

    // Mark the channel as allocated.
    m_FifoInUse |= (1 << ChID);
}

// Address: 0x0019701F
// Status: matching
void
CMiniport::HalFifoHashAdd(
    ULONG entry,
    ULONG handle,
    ULONG chid,
    ULONG instance,
    ULONG engine
    )
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    ULONG Addr = m_HashTableAddr + (entry * 8);

    REG_WR32(RegisterBase, Addr, handle);

    REG_WR32(RegisterBase, Addr + 4,
             (instance & 0xffff) |
             (engine << 16) |
             (chid << 24) |
             (NV_RAMHT_STATUS_VALID << 31));
}

// Address: 0x00197058
// Status: matching
void
CMiniport::HalGrInitObjectContext(
    ULONG Instance,
    ULONG ClassNum
    )
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG ctx1, ctx2, ctx3;

    // Default _CTX_SWITCH1 value.
    ctx1 = ClassNum & 0xff;

    // Default _CTX_SWITCH2 value.
    ctx2 = 0;

    // Default _CTX_SWITCH3 value.
    ctx3 = 0;

    switch (ClassNum)
    {
    case NV20_KELVIN_PRIMITIVE:
        ctx2 = 0x00000a00;
        break;
    case NV03_MEMORY_TO_MEMORY_FORMAT:
        // This object is always considered patch valid.
        ctx1 |= 0x01000000;
        break;
    case NV04_CONTEXT_PATTERN:
        ctx2 = 0x00000201;
        break;
    case NV04_CONTEXT_COLOR_KEY:
        ctx2 = 0x00000b00;
        break;
    }

    INST_WR32(RegisterBase, Instance, 0, ctx1);
    INST_WR32(RegisterBase, Instance, 4, ctx2);
    INST_WR32(RegisterBase, Instance, 8, 0);
    INST_WR32(RegisterBase, Instance, 12, ctx3);
}

// Address: 0x001970CD
// Status: matching
// Initializes the 3D part of a channel's graphics context buffer.
void
CMiniport::HalGrInit3d()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    ULONG grCtxBuffer;
    ULONG ctxUser;
    ULONG i;
    ULONG zoserC0Offset, zoserC1Offset;
    grCtxBuffer = m_GrCtxTable[m_FifoChID];

    //
    // Initialize 3d channel state.
    // Start by setting 3D present bit in CTX_USER
    // (offset 0 in ctx buffer).
    //
    ctxUser = INST_RD32(RegisterBase, grCtxBuffer, 0);
    ctxUser |= NV_PGRAPH_CTX_USER_CHANNEL_3D_TRUE;
    INST_WR32(RegisterBase, grCtxBuffer, 0, ctxUser);

    //
    // Offset starts after state common to 2d and 3d.
    //
    ULONG offset = GRCTXCMN_NV20_WORDS;

    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0xffff0000);   //Antialiasing
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Blend
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BlendColor
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BorderColor0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BorderColor1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BorderColor2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BorderColor3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat00_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat00_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat00_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat01_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat01_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat01_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat10_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat10_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat10_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat11_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat11_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpMat11_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpOffset1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpOffset2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpOffset3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpScale1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpScale2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BumpScale3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x0fff0000);   //ClearRectX
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x0fff0000);   //ClearRectY
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ColorClearValue
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ColorKeyColor0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ColorKeyColor1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ColorKeyColor2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ColorKeyColor3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_4
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_5
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_6
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor0_7
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_4
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_5
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_6
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineFactor1_7
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI4
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI5
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI6
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaI7
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO4
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO5
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO6
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineAlphaO7
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI4
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI5
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI6
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorI7
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO4
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO5
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO6
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineColorO7
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x101);        //CombineCtl
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineSpecFog0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CombineSpecFog1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Control0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Control1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x111);        //Control2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Control3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //FogColor
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //FogParam0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //FogParam1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //PointSize
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x44400000);   //SetupRaster
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ShaderClipMode
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ShaderCtl
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ShaderProg
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SemaphoreOffset
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ShadowCtl
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ShadowZslopeThreshold
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SpecFogFactor0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SpecFogFactor1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SurfaceClipX
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SurfaceClipY
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x30303);      //TexAddress0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x30303);      //TexAddress1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x30303);      //TexAddress2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x30303);      //TexAddress3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexControl0_0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexControl0_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexControl0_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexControl0_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x80000);      //TexControl1_0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x80000);      //TexControl1_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x80000);      //TexControl1_2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x80000);      //TexControl1_3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexControl2_0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexControl2_1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x01012000);   //TexFilter0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x01012000);   //TexFilter1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x01012000);   //TexFilter2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x01012000);   //TexFilter3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x105b8);      //TexFormat0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x105b8);      //TexFormat1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x105b8);      //TexFormat2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x105b8);      //TexFormat3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00080008);   //TexImageRect0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00080008);   //TexImageRect1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00080008);   //TexImageRect2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00080008);   //TexImageRect3

    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexOffset0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexOffset1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexOffset2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexOffset3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexPalette0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexPalette1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexPalette2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //TexPalette3

    for (i = 0; i < 8; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x07ff0000);    //WindowClipX

    for (i = 0; i < 8; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x07ff0000);    //WindowClipY

    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ZCompressOcclude
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ZStencilClearValue
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x4b7fffff);   //ZClipMax
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ZClipMin
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ContextDmaA
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ContextDmaB
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ContextDmaVtxA
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ContextDmaVtxB
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ZOffsetBias
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ZOffsetFactor
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Eyevec0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Eyevec1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Eyevec2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Shadow
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //FdData
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //FdSwatch
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //FdExtras
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Emission0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Emission1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Emission2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SceneAmb0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SceneAmb1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //SceneAmb2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //ContextDmaGetState
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x1);          //BeginPatch0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BeginPatch1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x4000);       //BeginPatch2
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BeginPatch3
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BeginCurve
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x1);          //BeginTrans0
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //BeginTrans1
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00040000);   //Csv0_D
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00010000);   //Csv0_C
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Csv1_B
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //Csv1_A
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);            //CheopsOffset


    for (i = 0; i < IDX_FMT_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //IDX_FMT
    for (i = 0; i < CAS0_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //CAS0
    for (i = 0; i < CAS1_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //CAS1
    for (i = 0; i < CAS2_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //CAS2
    for (i = 0; i < ASSM_STATE_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //ASSM_STATE
    for (i = 0; i < IDX_CACHE0_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //IDX_CACHE0
    for (i = 0; i < IDX_CACHE1_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //IDX_CACHE1
    for (i = 0; i < IDX_CACHE2_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //IDX_CACHE2
    for (i = 0; i < IDX_CACHE3_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //IDX_CACHE3
    for (i = 0; i < VTX_FILE0_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //VTX_FILE0
    for (i = 0; i < VTX_FILE1_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //VTX_FILE1
    for (i = 0; i < XL_P_COUNT; i+=4)
    {
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x10700ff9); //XL_P
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x0436086c);
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x000c001b);
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    }

    ULONG cheopsCtxOffset = offset;
    for (i = 0; i < XL_XFCTX_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_XFCTX

    ULONG zoserCtxAoffset = offset;
    for (i = 0; i < XL_LTCTXA_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_LTCTXA

    for (i = 0; i < XL_LTCTXB_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_LTCTXB

    zoserC0Offset = offset;
    for (i = 0; i < XL_LTC0_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_LTC0

    zoserC1Offset = offset;
    for (i = 0; i < XL_LTC1_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_LTC1
    for (i = 0; i < XL_LTC2_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_LTC2
    for (i = 0; i < XL_LTC3_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_LTC3
    for (i = 0; i < XL_VAB_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //XL_VAB
    for (i = 0; i < CRSTR_STIPP_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //CRSTR_STIPP
    for (i = 0; i < FD_CTRL_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //FD_CTRL
    for (i = 0; i < ROP_REGS_COUNT; i++)
        INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0);         //ROP_REGS

    // CHEOP_CTX, eye pos
    offset = cheopsCtxOffset + (NV_IGRAPH_XF_XFCTX_EYEP<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f800000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // CHEOP_CTX_CONST0
    offset = cheopsCtxOffset + (NV_IGRAPH_XF_XFCTX_CONS0<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x40000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f800000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // CHEOP_CTX_CONST1
    offset = cheopsCtxOffset + (NV_IGRAPH_XF_XFCTX_CONS1<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x40000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f800000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0xbf800000);

    // CHEOP_CTX_CONST2
    offset = cheopsCtxOffset + (NV_IGRAPH_XF_XFCTX_CONS2<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0xbf800000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // CHEOP_CTX, fog plane
    offset = cheopsCtxOffset + (NV_IGRAPH_XF_XFCTX_FOG<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f800000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // CHEOP_CTX_CONST3
    offset = cheopsCtxOffset + (NV_IGRAPH_XF_XFCTX_CONS3<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // ZOSER_CTX_ZERO
    offset = zoserCtxAoffset + (NV_IGRAPH_XF_LTCTXA_ZERO<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // ZOSER_EYE_DIR (22bit words) -- see Simon Moy about this
    offset = zoserCtxAoffset + (NV_IGRAPH_XF_LTCTXA_EYED<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f800000>>10);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // ZOSER_FRONT_AMBIENT1
    offset = zoserCtxAoffset + (NV_IGRAPH_XF_LTCTXA_FR_AMB<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // ZOSER_FRONT_AMBIENT2
    offset = zoserCtxAoffset + (NV_IGRAPH_XF_LTCTXA_CM_COL<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // ZOSER_EYE_DIR (22bit words) -- see Simon Moy about this
    offset = zoserCtxAoffset + (NV_IGRAPH_XF_LTCTXA_FOGLIN<<2);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x3f800000>>20);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);
    INST_WR32(RegisterBase, grCtxBuffer, offset++<<2, 0x00000000);

    // ZOSER_C0 (22bit word) -- see Simon Moy about this
    offset = zoserC0Offset + (NV_IGRAPH_XF_LTC0_MONE);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0xbf800000>>10);

    // LIGHT0 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r0);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT1 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r1);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT2 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r2);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT3 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r3);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT4 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r4);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT5 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r5);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT6 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r6);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);

    // LIGHT7 range (22bit word) -- see Simon Moy about this
    offset = zoserC1Offset + (NV_IGRAPH_XF_LTC1_r7);
    INST_WR32(RegisterBase, grCtxBuffer, offset<<2, 0x7149f2ca>>10);


}

// Address: 0x00197AAC
// Status: matching
void
CMiniport::HalGrLoadChannelContext(ULONG ChID)
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG misc;

    // Service any outstanding graphics exceptions.
    if (REG_RD32(RegisterBase, NV_PGRAPH_INTR))
    {
        ServiceGrInterrupt();
    }

    // Save the current graphics interface state and disable the FIFO.
    misc = REG_RD32(RegisterBase, NV_PGRAPH_FIFO);
    REG_WR32(RegisterBase, NV_PGRAPH_FIFO, 0);

    HalGrIdle();

    // Unload the current context.
    if (m_GrChID != ChID)
    {
        HalGrUnloadChannelContext(m_GrChID);
    }

    // The incoming channel is the "invalid" channel: invalidate and finish.
    m_GrChID = ChID;
    if (m_GrChID == NUM_FIFOS_NV20)
    {
        REG_WR32(RegisterBase, NV_PGRAPH_CTX_CONTROL, 0x10000100);
        REG_WR32(RegisterBase, NV_PGRAPH_FFINTFC_ST2, 0x08000000);

        misc |= 1;
        REG_WR32(RegisterBase, NV_PGRAPH_FIFO, misc);

        return;
    }

    // With 3D state in this channel, work around a problem with FD state by
    // clearing the FD registers.
    if (m_GrCurrentObjects3d[ChID] != 0)
    {
        ULONG i;
        volatile ULONG *pDebug0 = (volatile ULONG *)(RegisterBase + NV_PGRAPH_DEBUG_0);

        *pDebug0 = 0x00070000;
        i = *pDebug0;
        *pDebug0 = 0x0;
        i = *pDebug0;

        REG_WR32(RegisterBase, NV_PGRAPH_RDI_INDEX, 0x003d0000);
        for (i = 0; i < 15; i++)
            REG_WR32(RegisterBase, NV_PGRAPH_RDI_DATA, 0);
    }

    // Invalidate the tcache.
    volatile ULONG *pDebug1 = (volatile ULONG *)(RegisterBase + NV_PGRAPH_DEBUG_1);
    ULONG debug1 = *pDebug1;
    debug1 |= 0x01000000;
    *pDebug1 = debug1;

    REG_WR32(RegisterBase, NV_PGRAPH_CTX_USER, (ChID & 0x1f) << 24);

    // Load the new context.
    REG_WR32(RegisterBase, NV_PGRAPH_CHANNEL_CTX_POINTER, m_GrCtxTable[ChID] & 0xffff);
    REG_WR32(RegisterBase, NV_PGRAPH_CHANNEL_CTX_TRIGGER, 1);

    HalGrIdle();

    // Update the hardware with the new chid.
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_USER,
             (REG_RD32(RegisterBase, NV_PGRAPH_CTX_USER) & 0xe0ffffff) | ((ChID & 0x1f) << 24));
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_CONTROL, 0x10010100);

    REG_WR32(RegisterBase, NV_PGRAPH_FFINTFC_ST2, REG_RD32(RegisterBase, NV_PGRAPH_FFINTFC_ST2) & 0xCFFFFFFF);
}

// Address: 0x00197BCF
// Status: matching
void
CMiniport::HalFifoControlLoad()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;

    // Reasonable DMA fetch defaults.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_FETCH, 0x000f0078);

    // Default timeslicing.
    REG_WR32(RegisterBase, NV_PFIFO_DMA_TIMESLICE, 0x0101ffff);

    // Retry delay.
    REG_WR32(RegisterBase, NV_PFIFO_DELAY_0, m_FifoRetryCount & 0x3ff);

    // Disable cache reassignment and all cache access.
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE0_PUSH0, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE0_PULL0, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH0, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL0, 0);

    // Disable the pusher.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_DMA_PUSH, 0);

    // Force a context switch to PRAMIN.
    HalFifoContextSwitch(NUM_FIFOS_NV20 - 1);

    // Zero FIFO get/put.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUT, 0);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_GET, 0);

    // Enable pusher and puller access to cache1.
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PULL0, 1);
    REG_WR32(RegisterBase, NV_PFIFO_CACHE1_PUSH0, 1);

    // Cache reassignment is enabled and disabled again.
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, 1);
    REG_WR32(RegisterBase, NV_PFIFO_CACHES, 0);
}

// Address: 0x00197C50
// Status: matching
void
CMiniport::HalGrControlLoad()
{
    BYTE *RegisterBase = (BYTE *)m_RegisterBase;
    ULONG misc;

    // Reset graphics through PMC: DEBUG_0 would hang the tcache.
    REG_WR32(RegisterBase, NV_PMC_ENABLE, REG_RD32(RegisterBase, NV_PMC_ENABLE) & ~NV_PMC_ENABLE_PGRAPH);
    REG_WR32(RegisterBase, NV_PMC_ENABLE, REG_RD32(RegisterBase, NV_PMC_ENABLE) | NV_PMC_ENABLE_PGRAPH);

    // Graphics debug values.
    m_DebugRegister[0] = 0x0;
    m_DebugRegister[1] = 0x00118700;
    m_DebugRegister[2] = 0x0008cfff;
    m_DebugRegister[3] = 0xf3de0479;
    m_DebugRegister[4] = 0x0;
    m_DebugRegister[5] = 0x00000004;
    m_DebugRegister[6] = 0x45ead10e;

    // Separate color and Z reads on SDR memory (same dram bank).
    if ((REG_RD32(RegisterBase, NV_PBUS_FBIO_RAM) & NV_PBUS_FBIO_RAM_TYPE_MASK) == NV_PBUS_FBIO_RAM_TYPE_MASK)
        m_DebugRegister[6] |= 0x00000001;
    else
        m_DebugRegister[6] |= 0x00000000;

    m_DebugRegister[7] = 0x0;
    m_DebugRegister[8] = 0x00000078;
    m_DebugRegister[9] = 0x00000040;
    m_DebugRegister[10] = 0;

    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_0, m_DebugRegister[0]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_1, m_DebugRegister[1]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_2, m_DebugRegister[2]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_3, m_DebugRegister[3]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_4, m_DebugRegister[4]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_5, m_DebugRegister[5]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_6, m_DebugRegister[6]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_7, m_DebugRegister[7]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_8, m_DebugRegister[8]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_9, m_DebugRegister[9]);
    REG_WR32(RegisterBase, NV_PGRAPH_DEBUG_10, m_DebugRegister[10]);

    // Context buffer base address.
    REG_WR32(RegisterBase, NV_PGRAPH_CHANNEL_CTX_TABLE, m_GrCtxTableBase & 0xffff);

    // Restore the PGRAPH tile registers from PFB after the state reset.
    HalGrIdle();

    for (INT i = 0; i < 8; i++)
    {
        misc = REG_RD32(RegisterBase, NV_PFB_TLIMIT(i));
        REG_WR32(RegisterBase, NV_PGRAPH_TLIMIT(i), misc);
        RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                     NV_IGRAPH_TC_MINTFCDEBUG_TLIMIT_ADDRESS(i),
                     misc);

        misc = REG_RD32(RegisterBase, NV_PFB_TSIZE(i));
        REG_WR32(RegisterBase, NV_PGRAPH_TSIZE(i), misc);
        RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                     NV_IGRAPH_TC_MINTFCDEBUG_TPITCH_ADDRESS(i),
                     misc);

        misc = REG_RD32(RegisterBase, NV_PFB_TILE(i));
        REG_WR32(RegisterBase, NV_PGRAPH_TILE(i), misc);
        RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                     NV_IGRAPH_TC_MINTFCDEBUG_TILE_ADDRESS(i),
                     misc);
    }

    // Restore the zcompression table from the fb engine.
    for (INT i = 0; i < 8; i++)
    {
        misc = REG_RD32(RegisterBase, NV_PFB_ZCOMP(i));
        REG_WR32(RegisterBase, NV_PGRAPH_ZCOMP(i), misc);
        RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                     NV_IGRAPH_TC_MINTFCDEBUG_ZCOMP_ADDRESS(i),
                     misc);
    }
    misc = REG_RD32(RegisterBase, NV_PFB_ZCOMP_OFFSET);
    REG_WR32(RegisterBase, NV_PGRAPH_ZCOMP_OFFSET, misc);
    RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                 0x00ea000c,
                 misc);

    // Restore the framebuffer config registers from the fb engine.
    misc = REG_RD32(RegisterBase, NV_PFB_CFG0);
    REG_WR32(RegisterBase, NV_PGRAPH_FBCFG0, misc);
    RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                 0x00ea0000,
                 misc);

    misc = REG_RD32(RegisterBase, NV_PFB_CFG1);
    REG_WR32(RegisterBase, NV_PGRAPH_FBCFG1, misc);
    RDI_REG_WR32(RegisterBase, NV_IGRAPH_TC_MINTFCDEBUG_SELECT,
                 0x00ea0004,
                 misc);

    REG_WR32(RegisterBase, NV_PGRAPH_CTX_SWITCH1, 0x00000000);
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_SWITCH2, 0x00000000);
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_SWITCH3, 0x00000000);
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_SWITCH4, 0x00000000);
    REG_WR32(RegisterBase, NV_PGRAPH_CTX_CONTROL, 0x10000000);
    REG_WR32(RegisterBase, NV_PGRAPH_FFINTFC_ST2, 0x08000000);

    // Reload the current graphics context.
    HalGrLoadChannelContext(m_GrChID);
}

} // namespace D3D
