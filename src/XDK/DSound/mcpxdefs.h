/* Object-like constants of the MCPX headers (nv_papu.h, mcpxhw.h) that the DirectSound units here use. */
#ifndef DSOUND_MCPXDEFS_H
#define DSOUND_MCPXDEFS_H
#define NV_PAVS_SIZE 0x00000080
#define NV_PAVS_VOICE_CFG_FMT_HEADROOM_SRC0_FLT0 0x00
#define NV_PAVS_VOICE_CFG_FMT_HEADROOM_SRC1_FLT3 0x07
#define NV_PAVS_VOICE_CFG_FMT_MULTIPASS_BIN__ALIAS__ 20:16
#define NV_PAVS_VOICE_CFG_FMT_LINKED_VOICE_ON 0x01
#define NV_PAVS_VOICE_CFG_FMT_CLEAR_MIX 26:26
#define NV_PAVS_VOICE_CFG_FMT_CLEAR_MIX_TRUE 0x01
#define NV_PAVS_VOICE_CUR_FCB_FC2 15:0
#define NV_PAVS_VOICE_CUR_FCB_FC3 31:16
#define NV_PAVS_VOICE_PAR_STATE 0x00000054
#define NV_PAVS_VOICE_TAR_PITCH_LINK 0x0000007C
#define NV_PAPU_FECV_VALUE_NULL 0x0000FFFF
#define NV_PAPU_TVL2D 0x00002054
#define NV_PAPU_CVL2D 0x00002058
#define NV_PAPU_NVL2D 0x0000205C
#define NV_PAPU_TVL3D 0x00002060
#define NV_PAPU_CVL3D 0x00002064
#define NV_PAPU_NVL3D 0x00002068
#define NV_PAPU_TVLMP 0x0000206C
#define NV_PAPU_CVLMP 0x00002070
#define NV_PAPU_NVLMP 0x00002074
#define NV_PAVS_VOICE_PAR_STATE_NEW_VOICE 20:20
#define NV_PAVS_VOICE_PAR_OFFSET 0x00000058
#define NV_PAVS_VOICE_PAR_OFFSET_CBO 23:0
#define NV_PAVS_VOICE_TAR_VOLA_VOLUME0 15:4
#define NV_PAPU_GPRST 0x0003FFFC
#define NV_PAPU_EPRST 0x0005FFFC
#define NV_PAPU_IEN 0x00001004
#define NV_PAPU_IEN_GINTEN_DISABLED 0x00000000
#define NV_PAPU_IEN_GINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_DWINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_DPINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_FETINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_FENINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_FEVINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_FEOINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_GPMINTEN_DISABLED 0x00000000
#define NV_PAPU_IEN_GPNINTEN_ENABLED 0x00000001
#define NV_PAPU_IEN_EPMINTEN_DISABLED 0x00000000
#define NV_PAPU_IEN_EPNINTEN_ENABLED 0x00000001
#define NV_PAPU_FECTL 0x00001100
#define NV_PAPU_FECTL_FENTYP_NON_ISO 0x00000000
#define NV_PAPU_FECTL_FENTYP_ISO 0x00000001
#define NV_PAPU_FECTL_FEMRTYP_NON_ISO 0x00000000
#define NV_PAPU_FECTL_FEMRTYP_ISO 0x00000001
#define NV_PAPU_FECTL_FEMWTYP_NON_ISO 0x00000000
#define NV_PAPU_FECTL_FEMWTYP_ISO 0x00000001
#define NV_PAPU_FECTL_FENINT_ENABLED 0x00000001
#define NV_PAPU_FECTL_FEMETHMODE_FREE_RUNNING 0x00000000
#define NV_PAPU_FECTL_FEMETHMODE_HALTED 0x00000004
#define NV_PAPU_FECTL_FEPIOCLASS_NON_ISO 0x00000000
#define NV_PAPU_FECTL_FEPIOCLASS_ISO 0x00000001
#define NV_PAPU_FECTL_FEMETH_PRIVLOCK_NOT_DISABLED 0x00000000
#define NV_PAPU_FEMAXV 0x00001104
#define NV_PAPU_FEMAXTV 0x00001108
#define NV_PAPU_FEMAXHT 0x0000111c
#define NV_PAPU_FEMAXSESSL 0x00001124
#define NV_PAPU_FESESSLCTXPA 0x0000112c
#define NV_PAPU_FESESSLMAXOFF 0x00001130
#define NV_PAPU_FEMAXSESGE 0x00001138
#define NV_PAPU_FESESGECTXPA 0x00001140
#define NV_PAPU_FESESGEMAXOFF 0x00001144
#define NV_PAPU_FEGPSGECTXPA 0x00001150
#define NV_PAPU_FEGPSGEMAXOFF 0x00001154
#define NV_PAPU_FEMAXMB 0x00001158
#define NV_PAPU_FETFORCE0 0x00001500
#define NV_PAPU_FETFORCE1 0x00001504
#define NV_PAPU_FETFORCE1_SE2FE_IDLE_VOICE 15:15
#define NV_PAPU_FETIGNORE0 0x00001508
#define NV_PAPU_FETIGNORE0_VOICE_ON 6:6
#define NV_PAPU_FETIGNORE0_SET_VOICE_TAR_HRTF 23:23
#define NV_PAPU_FETIGNORE1 0x0000150c
#define NV_PAPU_FEPRIVLOCK 0x00001510
#define NV_PAPU_FEPRIVLOCK_VALUE 0:0
#define NV_PAPU_FEPRIVLOCK_VALUE_UNLOCKED 0x00000000
#define NV_PAPU_FEPRIVLOCK_VALUE_LOCKED 0x00000001
#define NV_PAPU_SECTL 0x00002000
#define NV_PAPU_SECTL_SEPRTYP_NON_ISO 0x00000000
#define NV_PAPU_SECTL_SEPRTYP_ISO 0x00000001
#define NV_PAPU_SECTL_SEPWTYP_NON_ISO 0x00000000
#define NV_PAPU_SECTL_SEPWTYP_ISO 0x00000001
#define NV_PAPU_SECTL_SESRTYP_NON_ISO 0x00000000
#define NV_PAPU_SECTL_SESRTYP_ISO 0x00000001
#define NV_PAPU_SECTL_XCNTMODE_OFF 0x00000000
#define NV_PAPU_SECTL_XCNTMODE_AC_SYNC 0x00000001
#define NV_PAPU_SECTL_XCNTMODE_SW 0x00000002
#define NV_PAPU_SECTL_XCNTMODE_FREE_RUNNING 0x00000003
#define NV1BA0_PIO_VOICE_LOCK_PARAMETER_OFF 0x00000000
#define NV1BA0_PIO_VOICE_LOCK_PARAMETER_ON 0x00000001
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_HEADROOM 15:13
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLES_PER_BLOCK 20:16
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_MULTIPASS 21:21
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_MULTIPASS_ON 0x01
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_LINKED_VOICE 22:22
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST 23:23
#define NV1BA0_PIO_SET_ANTECEDENT_VOICE_HANDLE 15:0
#define NV1BA0_PIO_SET_ANTECEDENT_VOICE_LIST 17:16
#define NV1BA0_PIO_VOICE_ON_HANDLE 15:0
#define NV1BA0_PIO_VOICE_PAUSE_HANDLE 15:0
#define NV1BA0_PIO_VOICE_PAUSE_ACTION 18:18
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_PERSIST_OFF 0x00
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP 25:25
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP_OFF 0x00
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_LOOP_ON 0x01
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_DATA_TYPE 24:24
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_DATA_TYPE_STREAM 0x01
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO 27:27
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO_DISABLE 0x00
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_STEREO_ENABLE 0x01
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE 29:28
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_U8 0x00
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_S16 0x01
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_S24 0x02
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_SAMPLE_SIZE_S32 0x03
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE 31:30
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B8 0x00
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B16 0x01
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_ADPCM 0x02
#define NV1BA0_PIO_SET_VOICE_CFG_FMT_CONTAINER_SIZE_B32 0x03
#define NV1BA0_PIO_SET_VOICE_CFG_MISC_FMODE 17:16
#define NV1BA0_PIO_SET_VOICE_CFG_MISC_BPQ 20:18
#define NV1BA0_PIO_SET_VOICE_CFG_MISC_NOTIFY_INTERRUPT 23:23
#define NV1BA0_PIO_SET_VOICE_CFG_MISC_NOTIFY_INTERRUPT_ENABLE 0x01
#define NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME6_B3_0 3:0
#define NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME0 15:4
#define NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME7_B3_0 19:16
#define NV1BA0_PIO_SET_VOICE_TAR_VOLA_VOLUME1 31:20
#define NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME6_B7_4 3:0
#define NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME2 15:4
#define NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME7_B7_4 19:16
#define NV1BA0_PIO_SET_VOICE_TAR_VOLB_VOLUME3 31:20
#define NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME6_B11_8 3:0
#define NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME4 15:4
#define NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME7_B11_8 19:16
#define NV1BA0_PIO_SET_VOICE_TAR_VOLC_VOLUME5 31:20
#define NV1BA0_PIO_SET_VOICE_TAR_FCA_FC0 15:0
#define NV1BA0_PIO_SET_VOICE_TAR_FCA_FC1 31:16
#define NV1BA0_PIO_SET_VOICE_TAR_FCB_FC2 15:0
#define NV1BA0_PIO_SET_VOICE_TAR_FCB_FC3 31:16
#define NV1BA0_PIO_SET_VOICE_TAR_PITCH_STEP 31:16
#define MCPX_MAX_VALID_ADDRESS 0x8000000
#define MCPX_HW_MAX_VOICES 256
#define MCPX_HW_MAX_3D_VOICES 64
#define MCPX_HW_MAX_PRD_ENTRIES_PER_SSL 16
#define MCPX_HW_SSLS_PER_VOICE 2
#define MCPX_HW_MAX_PRD_ENTRIES_PER_VOICE (MCPX_HW_MAX_PRD_ENTRIES_PER_SSL * MCPX_HW_SSLS_PER_VOICE)
#define MCPX_HW_MAX_SSL_PRDS (MCPX_HW_MAX_VOICES * MCPX_HW_MAX_PRD_ENTRIES_PER_VOICE)
#define MCPX_HW_3DFILTERS_PER_VOICE 2
#define MCPX_HW_MAX_SUBMIX_BINS 32
#define MCPX_HW_MAX_BUFFER_PRDS 2048
#define MCPX_HW_MAX_VOICE_MIXBINS 8

// Voice processor register set (mcpxhw.h MCPXVPREGSET), offsets in the comments.
struct MCPXVPREGSET
{

    DWORD Reserved0000[4];                     // 0x0000 - 0x000C
    volatile DWORD PIOFree;                         // 0x0010
    volatile DWORD PIOInfo;                         // 0x0014
    DWORD Reserved2[10];                       // 0x0018 - 0x003C
    volatile DWORD DMAPut;                           // 0x0040
    volatile DWORD DMAGet;                           // 0x0044
    DWORD Reserved0048[46];                    // 0x0048 - 0x00FC
    volatile DWORD NoOperation;                 // 0x0100
    volatile DWORD Synchronize;                 // 0x0104
    volatile DWORD SetTime;                         // 0x0108
    volatile DWORD SetProcessorMode;       // 0x010C
    DWORD Reserved0110[4];                     // 0x0110 - 0x011C
    volatile DWORD SetAntecedentVoice;   // 0x0120
    volatile DWORD VoiceOn;                         // 0x0124
    volatile DWORD VoiceOff;                       // 0x0128
    volatile DWORD VoiceRelease;               // 0x012C
    volatile DWORD GetVoicePosition;       // 0x0130
    DWORD Reserved0134[3];                     // 0x0134 - 0x13f
    volatile DWORD VoicePause;                   // 0x0140
    DWORD Reserved0144[7];                     // 0x0144 - 0x15c
    volatile DWORD SetCurrentHRTFEntry; // 0x0160
    DWORD Reserved0164[7];                     // 0x0164 - 0x017f
    volatile DWORD SetContextDMANotify; // 0x0180
    DWORD Reserved0184[2];                     // 0x0184 - 0x018B
    volatile DWORD SetCurrentSSLContextDMA; // 0x018C
    volatile DWORD SetCurrentSSL;             // 0x0190
    DWORD Reserved0194[27];                    // 0x0194 - 0x01fc
    volatile DWORD SetSubMixHeadroom[32]; // 0x0200 - 0x027C
    volatile DWORD SetHRTFHeadroom;         // 0x0280
    DWORD Reserved0284[3];                     // 0x0284 - 0x028C
    volatile DWORD SetHRTFSubmix[4];          // 0x0290 - 0x029C
    volatile DWORD SetVolumeTracking;     // 0x02A0
    volatile DWORD SetPitchTracking;       // 0x02A4
    volatile DWORD SetHRTFTracking;         // 0x02A8
    volatile DWORD SetITDTracking;           // 0x02AC
    volatile DWORD SetFilterTracking;     // 0x02B0
    DWORD Reserved02B4[3];                     // 0x02B4 - 0x02BC
    volatile DWORD SetHRTFSubmixes;         // 0x02C0
    DWORD Reserved02C4[13];                    // 0x02C4 - 0x02F4
    volatile DWORD SetCurrentVoice;         // 0x02F8
    volatile DWORD VoiceLock;                     // 0x02FC
    volatile DWORD SetVoiceCfgVBIN;         // 0x0300
    volatile DWORD SetVoiceCfgFMT;           // 0x0304
    volatile DWORD SetVoiceCfgENV0;         // 0x0308
    volatile DWORD SetVoiceCfgENVA;         // 0x030C
    volatile DWORD SetVoiceCfgENV1;         // 0x0310
    volatile DWORD SetVoiceCfgENVF;         // 0x0314
    volatile DWORD SetVoiceCfgMISC;         // 0x0318
    volatile DWORD SetVoiceTarHRTF;         // 0x031C
    volatile DWORD SetVoiceSSLA;               // 0x0320
    DWORD Reserved0324[11];                    // 0x0324 - 0x034C
    volatile DWORD SetVoiceCfgLFODLY;     // 0x0350
    DWORD Reserved0354[2];                     // 0x0354 - 0x0358
    volatile DWORD SetVoiceSSLB;               // 0x035C
    volatile DWORD SetVoiceTarVOLA;         // 0x0360
    volatile DWORD SetVoiceTarVOLB;         // 0x0364
    volatile DWORD SetVoiceTarVOLC;         // 0x0368
    volatile DWORD SetVoiceLFOENV;           // 0x036C
    volatile DWORD SetVoiceLFOMOD;           // 0x0370
    volatile DWORD SetVoiceTarFCA;           // 0x0374
    volatile DWORD SetVoiceTarFCB;           // 0x0378
    volatile DWORD SetVoiceTarPitch;       // 0x037C
    DWORD Reserved0360[8];                     // 0x0380 - 0x039C
    volatile DWORD SetVoiceCfgBufBase;   // 0x03A0
    volatile DWORD SetVoiceCfgBufLBO;     // 0x03A4
    DWORD Reserved03A8[11];                    // 0x03A8 - 0x03D0
    volatile DWORD SetVoiceBufCBOFrac;   // 0x03D4
    volatile DWORD SetVoiceBufCBO;           // 0x03D8
    volatile DWORD SetVoiceCfgBufEBO;     // 0x03DC
    DWORD Reserved03E0[8];                     // 0x03E0 - 0x03FC
    volatile DWORD SetHRIR[15];                     // 0x0400 - 0x0438
    volatile DWORD SetHRIRX;                       // 0x043C
    DWORD Reserved0440[112];                   // 0x0440 - 0x05FC
    struct {
        volatile DWORD Offset;          // 0x0600 - 0x07F8
        volatile DWORD Length;          // 0x0604 - 0x07FC
    } SetSSLSegment[64];                       // 0x0600 - 0x07FC
    volatile DWORD SetCurrentInBufSGEContextDMA; // 0x0800
    volatile DWORD SetCurrentInBufSGE;   // 0x0804
    volatile DWORD SetCurrentInBufSGEOffset; // 0x0808
    DWORD Reserved080C[509];                   // 0x080C - 0x0FFC
    struct {
        volatile DWORD  BA;                     // 0x1000 - 0x1018
        volatile DWORD Len;                    // 0x1004 - 0x101C
    } SetOutBuf[4];                            // 0x1000 - 0x101C
    DWORD Reserved1020[504];                   // 0x1020 - 0x17FC
    volatile DWORD SetCurrentOutBufSGE; // 0x1800
    volatile DWORD SetCurrentOutBufSGEContextDMA; // 0x1804
    volatile DWORD SetOutBufSGEOffset;   // 0x1808

    volatile DWORD  SetSGEVoiceNumHack;  // 0x180c  --- Not a real function (trace use only)
    volatile DWORD  SetSGEFullLenHack;    // 0x1810  --- Not a real function (trace use only)
    volatile DWORD  SetSGEAddrHack;          // 0x1814  --- Not a real function (trace use only)

    DWORD Reserved1818[2554];                  // 0x1818 - 0x3fff

};
#endif
