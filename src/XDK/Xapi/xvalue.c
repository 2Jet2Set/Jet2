// CompileFlags: /O1giy /Gz /Gy
/* XAPI xvalue.c: non-volatile (EEPROM) settings queries and the hard disk device name.
   xvalue.c. */
#include "fold_xvalue.h"
#include "xapip.h"

#define CONSTANT_OBJECT_STRING(s)   { sizeof( s ) - sizeof( char ), sizeof( s ), s }

/* xconfig.h / av.h values used below */
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
#define XC_FACTORY_AV_REGION 0x103
#define XC_FACTORY_GAME_REGION 0x104
#define XC_LANGUAGE 7
#define XC_LANGUAGE_UNKNOWN 0
#define XC_VIDEO_FLAGS 8
#define XC_AUDIO_FLAGS 9
#define XC_PARENTAL_CONTROL_GAMES 10
#define AV_STANDARD_MASK 0x0000ff00
#define AV_STANDARD_BIT_SHIFT 8
#define AV_USER_FLAGS_MASK 0x005f0000
#define AV_USER_FLAGS_BIT_SHIFT 16
#define XC_AV_PACK_SCART 0
#define XC_AV_PACK_HDTV 1
#define XC_AV_PACK_VGA 2
#define XC_AV_PACK_RFU 3
#define XC_AV_PACK_SVIDEO 4
#define XC_AV_PACK_STANDARD 6
#define XC_VIDEO_FLAGS_HDTV_720p 0x00000002
#define XC_VIDEO_FLAGS_HDTV_1080i 0x00000004
#define XC_VIDEO_FLAGS_HDTV_480p 0x00000008
#define XC_AUDIO_FLAGS_MONO 0x00000001
#define XC_AUDIO_FLAGS_BASIC(f) ((f) & 0x0000ffff)

NTSTATUS NTAPI ExQueryNonVolatileSetting(ULONG, PULONG, PVOID, ULONG, PULONG);
NTKERNELAPI ULONG NTAPI RtlNtStatusToDosError(NTSTATUS);
extern PULONG HalBootSMCVideoMode;
extern const OBJECT_STRING XapiHardDisk;

// Address: 0x001E0B38
const OBJECT_STRING XapiHardDisk = CONSTANT_OBJECT_STRING( "\\Device\\Harddisk0\\partition0" );

// Address: 0x001472D9
// Status: matching
DWORD WINAPI XQueryValue(
    IN ULONG ulValueIndex,
    OUT PULONG pulType,
    OUT PVOID pValue,
    IN ULONG cbValueLength,
    IN OUT PULONG pcbResultLength)
{
    NTSTATUS status;

    status = ExQueryNonVolatileSetting(
                ulValueIndex,
                pulType,
                pValue,
                cbValueLength,
                pcbResultLength);

    return RtlNtStatusToDosError(status);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xvalue.obj).
DWORD WINAPI XGetLanguage(VOID)
{
    ULONG ulType;
    DWORD dwValue;

    return NT_SUCCESS(ExQueryNonVolatileSetting(
                         XC_LANGUAGE,
                         &ulType,
                         &dwValue,
                         sizeof(dwValue),
                         NULL)) ? dwValue : XC_LANGUAGE_UNKNOWN;
}

// Address: 0x001472FB
// Status: matching
DWORD XGetAVPack(VOID)
{
    return *HalBootSMCVideoMode;
}

// Address: 0x00147303
// Status: matching
DWORD WINAPI XGetVideoStandard(VOID)
{
    ULONG ulType;
    DWORD dwValue;

    return NT_SUCCESS(ExQueryNonVolatileSetting(
                         XC_FACTORY_AV_REGION,
                         &ulType,
                         &dwValue,
                         sizeof(dwValue),
                         NULL)) ?
                          ((dwValue & AV_STANDARD_MASK) >> AV_STANDARD_BIT_SHIFT) :
                          0;
}

// Address: 0x0014732C
// Status: matching
DWORD WINAPI XGetVideoFlags(VOID)
{
    ULONG ulType;
    DWORD dwValue = NT_SUCCESS(ExQueryNonVolatileSetting(
                               XC_VIDEO_FLAGS,
                               &ulType,
                               &dwValue,
                               sizeof(dwValue),
                               NULL)) ?
                                 ((dwValue & AV_USER_FLAGS_MASK) >> AV_USER_FLAGS_BIT_SHIFT) :
                                 0;

    switch (XGetAVPack())
    {
        case XC_AV_PACK_SCART:
        case XC_AV_PACK_VGA:
        case XC_AV_PACK_RFU:
        case XC_AV_PACK_SVIDEO:
        case XC_AV_PACK_STANDARD:
            dwValue &= ~(XC_VIDEO_FLAGS_HDTV_720p |
                         XC_VIDEO_FLAGS_HDTV_1080i |
                         XC_VIDEO_FLAGS_HDTV_480p);
            break;

        case XC_AV_PACK_HDTV:
        default:
             break;
    }

    return dwValue;
}

// Address: 0x00147378
// Status: matching
DWORD WINAPI XGetAudioFlags(VOID)
{
    ULONG ulType;
    DWORD dwValue = NT_SUCCESS(ExQueryNonVolatileSetting(
                               XC_AUDIO_FLAGS,
                               &ulType,
                               &dwValue,
                               sizeof(dwValue),
                               NULL)) ? dwValue : 0;

    switch (XGetAVPack())
    {
        case XC_AV_PACK_RFU:
            dwValue = XC_AUDIO_FLAGS_MONO;
            break;

        case XC_AV_PACK_STANDARD:
            dwValue = XC_AUDIO_FLAGS_BASIC(dwValue);
            break;
    }

    return dwValue;
}

// Address: 0x001473BC
// Status: matching
DWORD WINAPI XGetParentalControlSetting(VOID)
{
    ULONG ulType;
    DWORD dwValue;

    return NT_SUCCESS(ExQueryNonVolatileSetting(
                         XC_PARENTAL_CONTROL_GAMES,
                         &ulType,
                         &dwValue,
                         sizeof(dwValue),
                         NULL)) ? dwValue : 0;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xvalue.obj).
DWORD WINAPI XGetGameRegion(VOID)
{
    ULONG ulType;
    DWORD dwValue;

    return NT_SUCCESS(ExQueryNonVolatileSetting(
                         XC_FACTORY_GAME_REGION,
                         &ulType,
                         &dwValue,
                         sizeof(dwValue),
                         NULL)) ? dwValue : 0;
}
