/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   Encode processor (EP) manager, reduced to the
   members present in the 4134 XBE. */
#ifndef DSOUND_EPDSP_H
#define DSOUND_EPDSP_H
#include "dspdma.h"

#define AC3_LOADERTABLEBASE 0x100

// Layout of the Dolby loader table in the EP scratch memory (24-bit DSP words).
// The 4134 build's table is 30 words (Initialize stores that count).
struct DOLBY_LOADER_TABLE
{
    ULONG tableSize;
    ULONG maxProgs;
    struct
    {
        ULONG ptr;
        ULONG size;
    } prog[6];
    ULONG pcm_ptr;
    ULONG pcm_size;
    ULONG ltrt_ptr;
    ULONG ltrt_size;
    ULONG ac3_ptr;
    ULONG ac3_size;
    ULONG config_ptr;
    ULONG config_size;
    ULONG pingpong_offset;
    ULONG reserved1;
    ULONG ac3_zero_fill;
    ULONG reserved2;
    ULONG ac3_preamble;
    ULONG reserved3;
    ULONG heap_ptr;
    ULONG heap_size;
};

struct DOLBY_CONFIG_TABLE
{
    ULONG table_size;
    ULONG do_surround_encode;
    ULONG do_game_encode;
    ULONG do_downmix_encode;
    ULONG pcm_sample_rate_code;
    ULONG input_ch_config;
    ULONG lfe_present;
    ULONG ac3_dialnorm;
    ULONG ac3_bandwidth;
    ULONG channel_lpf_enabled;
    ULONG lfe_lpf_enabled;
    ULONG dc_hpf_enabled;
    ULONG dynrng_exists;
    ULONG ac3_dynrng_code;
    ULONG compr_exists;
    ULONG ac3_compr_code;
    ULONG surround_gain_enabled;
    ULONG surround_gain;
    ULONG surround_mode;
    ULONG reserved_1;
    ULONG reserved_2;
    ULONG reserved_3;
    ULONG reserved_4;
    ULONG reserved_5;
};

// Dolby Digital encoder firmware (the platform AC3SuperExec.h, AC3Loader.h and
// AC3Dolby1-6.h arrays, 0x27E080-0x284DD7): data of the title's image, referenced by
// name; the lengths are the word counts AC3GetProgram and Initialize store.
#define AC3_SUPREXECBASE 0x000
#define AC3_LOADERBASE 0x180
#define AC3_DOLBYBASE 0x300
#define AC3_HEAPLENGTH 8192
#define AC3_MAX_PROGRAMS 6
extern const ULONG AC3SuperExec[200];
extern const ULONG AC3Loader[352];
extern const ULONG AC3Dolby1[0x2B3];
extern const ULONG AC3Dolby2[0x844];
extern const ULONG AC3Dolby3[0x652];
extern const ULONG AC3Dolby4[0x6D3];
extern const ULONG AC3Dolby5[0x7D];
extern const ULONG AC3Dolby6[0x8A];
extern const DOLBY_CONFIG_TABLE AC3ConfigTable;

#define DOLBY_LOADER_TABLE_OFFSET(x) (ULONG)&(((DOLBY_LOADER_TABLE *)0)->x)

namespace DirectSound
{
    class CMcpxEPDspManager
    {
    public:
        CMcpxEPDspManager();
        ~CMcpxEPDspManager();
        void Initialize(CMcpxGPDspManager *pGlobalProc);
        static void __stdcall AC3GetProgram(ULONG uIndex, PVOID *ppData, ULONG *pSize);
        void AC3SetAnalogOutput(ULONG uOffset, ULONG uSize);
        void AC3SetDigitalOutput(ULONG uOffset, ULONG uSize);
        DOLBY_CONFIG_TABLE *GetDolbyConfigTable();
        static ULONG AC3GetTotalScratchSize();
        static ULONG AC3GetLoaderTableBase() { return AC3_LOADERTABLEBASE; }
        static ULONG AC3GetProgramBase() { return AC3_DOLBYBASE; }
        static ULONG AC3GetMaxPrograms() { return AC3_MAX_PROGRAMS; }
        static ULONG AC3GetHeapSize() { return AC3_HEAPLENGTH; }

    private:
        static void AC3GetSuperExec(PVOID *ppData, ULONG *pSize, ULONG *pBase)
        {
            *ppData = (PVOID)AC3SuperExec;
            *pSize = sizeof(AC3SuperExec) / sizeof(DWORD);
            *pBase = AC3_SUPREXECBASE;
        }
        static void AC3GetLoader(PVOID *ppData, ULONG *pSize, ULONG *pBase)
        {
            *ppData = (PVOID)AC3Loader;
            *pSize = sizeof(AC3Loader) / sizeof(DWORD);
            *pBase = AC3_LOADERBASE;
        }
        static PVOID AC3GetInitialConfigTable() { return (PVOID)&AC3ConfigTable; }
        void AC3StartGpInput(ULONG uLinOffset);
        CMcpxDspScratchDma *m_pScratchDma;
        CMcpxGPDspManager *m_pGlobalProc;
        PUCHAR m_pConfigTable;
    };
}
#endif
