/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound AC97 device driver declarations, reduced to what the 4134 XBE uses. Memory-mapped register access
   (AC97_USE_MIO) is what the XBE does. */
// Layout: stand-in (a cut-down header: the register map, error codes under changed names and the channel type as a plain int stand for the driver's own headers)
#ifndef DSOUND_AC97_H
#define DSOUND_AC97_H

// ACI/AC97 register map (acireg.h)
#define AC97_BASE 0xFEC00000
#define ACI_BASE 0xFEC00100
#define AO_BL_BASE 0x0010
#define SO_BL_BASE 0x0070
#define X_BL_BASE 0x0000
#define X_CUR_IDX 0x0004
#define X_LST_IDX 0x0005
#define X_STATUS 0x0006
#define X_CUR_POS 0x0008
#define X_CTRL 0x000b
#define X_STWD 0x000c
#define X_STATUS_FIFOE 0x0010
#define X_STATUS_BCI 0x0008
#define X_STATUS_LVBCI 0x0004
#define X_STATUS_CIELV 0x0002
#define X_STATUS_DCH 0x0001
#define X_CTRL_IOCE 0x10
#define X_CTRL_FEIE 0x08
#define X_CTRL_LVBIE 0x04
#define X_CTRL_RBMR 0x02
#define X_CTRL_RPBM 0x01
#define GLB_CTRL 0x002c
#define GLB_CTRL_ACSD 0x00000008
#define GLB_CTRL_WARM 0x00000004
#define GLB_CTRL_COLD 0x00000002
#define GLB_STATUS 0x0030
#define GLB_STATUS_RCS 0x00008000
#define GLB_STATUS_PCR 0x00000100
#define GLB_STATUS_AOINT 0x00000040
#define GLB_STATUS_SOINT 0x00000010
#define GLB_STATUS_GPINT 0x00000001
#define AC97_SEM4 0x0034
#define AC97_SEM4_OWNED 0x01
#define ACIPRDL_ENTRY_COUNT 32
#define ACIPRDL_ENTRY_MASK 0x1F
// AC97 register indices (word registers; the byte offset is twice this value)
#define AC97REG_FRONT_VOLUME 0x01
#define AC97REG_PCM_OUT_VOLUME 0x0c
#define AC97REG_POWERDOWN 0x13
#define AC97REG_PCS_FULL_POWER 0x0000
#define DSAC97_MODE_DEFAULT 0x02000000
#define DSERR_NODRIVER_ 0x88780078
#define DSERR_GENERIC_ 0x80004005
#define DpcObject 19
#define XPCICFG_ACI_IRQ 6
#define AC97_OBJECTF_DIRECTISR 0x00000001
#define AC97CHANNEL_OBJECTF_STREAM 0x00000001
#define AC97CHANNEL_OBJECTF_DISCONTINUITY 0x00000002
// Bytes per sample of the fixed 16-bit device format (CAc97Device::m_wfxFormat).
#define AC97_SAMPLE_BYTES 2

typedef int AC97CHANNELTYPE;
typedef void (__stdcall *LPFNAC97CHANNELCALLBACK)(LPVOID pvContext);

// Physical region descriptor of the ACI bus master.
struct ACIPRD
{
    DWORD dwPhysicalAddress;
    DWORD wLength : 16;
    DWORD wReserved : 14;
    BOOL fBufferUnderrunPolicy : 1;
    BOOL fInterruptOnCompletion : 1;
};
typedef ACIPRD *LPACIPRD;

namespace DirectSound
{
    class CAc97Channel;

    class CAc97Device
    {
        friend class CAc97Channel;
    public:
        static CAc97Device *m_pDevice;
        CAc97Channel *m_apChannels[2];
    protected:
        DWORD m_dwFlags;
        static KINTERRUPT m_Interrupt;
        HAL_SHUTDOWN_REGISTRATION m_HalShutdownData;
        KDPC m_dpc;
        BYTE m_abPendingBufferCompletions[2][2];

    public:
        CAc97Device(void);
        ~CAc97Device(void);
        HRESULT Initialize(DWORD dwFlags = 0);
        void Terminate(void);
        HRESULT CreateChannel(AC97CHANNELTYPE nChannelType, CAc97Channel **ppChannel = NULL);
        void ReleaseChannel(AC97CHANNELTYPE nChannelType);
        void ReleaseChannel(CAc97Channel *pChannel);

    protected:
        static const DWORD m_dwAc97RegisterBase;
        static const DWORD m_dwAciRegisterBase;
        static const tWAVEFORMATEX m_wfxFormat;

        BOOL CodecReady(void);
        HRESULT PowerUp(void);
        DWORD ServiceAciInterrupt(void);
        void ServiceAciInterruptDpc(void);
        void SynchronizeAciInterrupt(void);
        DWORD GetInterruptStatus(void);
        static BOOL __stdcall AcquireCodecSemaphore(void);
        static BYTE PeekRegister8(DWORD dwRegister) { return *(BYTE *)dwRegister; }
        static void PokeRegister8(DWORD dwRegister, BYTE bValue) { *(BYTE *)dwRegister = bValue; }
        static WORD PeekRegister16(DWORD dwRegister) { return *(WORD *)dwRegister; }
        static void PokeRegister16(DWORD dwRegister, WORD wValue) { *(WORD *)dwRegister = wValue; }
        static DWORD PeekRegister32(DWORD dwRegister) { return *(DWORD *)dwRegister; }
        static void PokeRegister32(DWORD dwRegister, DWORD dwValue) { *(DWORD *)dwRegister = dwValue; }
        static BYTE PeekAciRegister8(DWORD dwRegister) { return PeekRegister8(ACI_BASE + dwRegister); }
        static void PokeAciRegister8(DWORD dwRegister, BYTE bValue) { PokeRegister8(ACI_BASE + dwRegister, bValue); }
        static WORD PeekAciRegister16(DWORD dwRegister) { return PeekRegister16(ACI_BASE + dwRegister); }
        static void PokeAciRegister16(DWORD dwRegister, WORD wValue) { PokeRegister16(ACI_BASE + dwRegister, wValue); }
        static DWORD PeekAciRegister32(DWORD dwRegister) { return PeekRegister32(ACI_BASE + dwRegister); }
        static void PokeAciRegister32(DWORD dwRegister, DWORD dwValue) { PokeRegister32(ACI_BASE + dwRegister, dwValue); }
        static BOOL __stdcall PokeAc97Register(DWORD reg, WORD wValue);
        static void WaitRegisterRetry(void);

    private:
        static BYTE __stdcall AciInterruptServiceRoutine(KINTERRUPT *pInterrupt, LPVOID pvContext);
        static void __stdcall AciInterruptDpcHandler(KDPC *pdpc, LPVOID pvDeferredContext, LPVOID pvSystemArgument1, LPVOID pvSystemArgument2);
        static void __stdcall AciShutdownNotifier(HAL_SHUTDOWN_REGISTRATION *pHalShutdownData);
        static BYTE __stdcall AciSynchronizationRoutine(LPVOID pvContext);
    };

    class CAc97Channel
    {
        friend class CAc97Device;
    public:
        static const DWORD m_adwRegisterOffsets[2];
        static const DWORD m_dwSilenceSize;
        const AC97CHANNELTYPE m_nChannelType;
        DWORD m_dwPosition;

    protected:
        CAc97Device *m_pDevice;
        DWORD m_dwFlags;
        LPFNAC97CHANNELCALLBACK m_pfnCallback;
        LPVOID m_pvCallbackContext;
        LPACIPRD m_pPrdl;
        DWORD m_dwPrdlAddress;
        LPVOID m_pvSilence;
        BYTE m_bPrdCount;
        BYTE m_bCurrentPrd;
        DWORD m_dwMode;
        DWORD m_dwLastPosition;

    public:
        CAc97Channel(CAc97Device *pDevice, AC97CHANNELTYPE nChannelType)
            : m_nChannelType(nChannelType)
        {
            m_dwMode = DSAC97_MODE_DEFAULT;
            m_pDevice = pDevice;
        }
        ~CAc97Channel(void) { Terminate(); }
        HRESULT Initialize(DWORD dwFlags = 0, LPFNAC97CHANNELCALLBACK pfnCallback = NULL, LPVOID pvContext = NULL);
        void Terminate(void);
        void Release(void) { m_pDevice->ReleaseChannel(this); }
        void AttachPacket(DWORD dwBufferAddress, DWORD dwBufferSize);
        void Run(DWORD dwPosition = -1);
        void Pause(void);
        void Flush(BOOL fResetPosition = TRUE);
        void Reset(void);
        void SetMode(DWORD dwMode);

    protected:
        void SetPosition(DWORD dwPosition);
        void ServiceInterrupt(void);
        void SetPrdIndeces(BYTE bCurrentPrd, BYTE bPrdCount, BOOL fApplyCurrent, BOOL fApplyLast);
        BYTE PeekAciRegister8(DWORD dwRegister) { return m_pDevice->PeekAciRegister8(dwRegister + m_adwRegisterOffsets[m_nChannelType]); }
        void PokeAciRegister8(DWORD dwRegister, BYTE bValue) { m_pDevice->PokeAciRegister8(dwRegister + m_adwRegisterOffsets[m_nChannelType], bValue); }
        WORD PeekAciRegister16(DWORD dwRegister) { return m_pDevice->PeekAciRegister16(dwRegister + m_adwRegisterOffsets[m_nChannelType]); }
        void PokeAciRegister16(DWORD dwRegister, WORD wValue) { m_pDevice->PokeAciRegister16(dwRegister + m_adwRegisterOffsets[m_nChannelType], wValue); }
        DWORD PeekAciRegister32(DWORD dwRegister) { return m_pDevice->PeekAciRegister32(dwRegister + m_adwRegisterOffsets[m_nChannelType]); }
        void PokeAciRegister32(DWORD dwRegister, DWORD dwValue) { m_pDevice->PokeAciRegister32(dwRegister + m_adwRegisterOffsets[m_nChannelType], dwValue); }
    };
}
#endif
