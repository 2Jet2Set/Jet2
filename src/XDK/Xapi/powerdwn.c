// CompileFlags: /O1giy /Gz /Gy
/* XAPI powerdwn.c: auto power down timer (the !XAPILIBP part).
   powerdwn.c.
   Release build: the timeout is the hard-coded six hours. */
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned long ULONG, DWORD, *PULONG;
typedef int BOOL;
typedef void *PVOID;
typedef long NTSTATUS;
typedef __int64 LONGLONG;
#define NULL 0
#define FALSE 0
#define TRUE 1
#define NTAPI __stdcall
#define VOID void
#define XC_MISC_FLAGS 0x11
#define XC_MISC_FLAG_AUTOPOWERDOWN 1
#define AUTOPOWERDOWNTIMEOUT (-216000000000)

typedef union _LARGE_INTEGER { struct { ULONG LowPart; long HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct _KDPC {
    char Opaque[0x20];
} KDPC, *PKDPC;
typedef struct _KTIMER {
    char Header[0x10];
    LARGE_INTEGER DueTime;
    char Opaque[0x10];
} KTIMER;
typedef VOID (NTAPI *PKDEFERRED_ROUTINE)(PKDPC, PVOID, PVOID, PVOID);

__declspec(dllimport) VOID NTAPI KeInitializeDpc(PKDPC, PKDEFERRED_ROUTINE, PVOID);
__declspec(dllimport) VOID NTAPI KeInitializeTimerEx(KTIMER *, int);
__declspec(dllimport) BOOL NTAPI KeSetTimer(KTIMER *, LARGE_INTEGER, PKDPC);
__declspec(dllimport) VOID NTAPI HalInitiateShutdown(void);
typedef unsigned char KIRQL;
typedef unsigned __int64 ULONGLONG;
typedef union _ULARGE_INTEGER { struct { ULONG LowPart; ULONG HighPart; } u; ULONGLONG QuadPart; } ULARGE_INTEGER;
__declspec(dllimport) KIRQL NTAPI KeRaiseIrqlToDpcLevel(void);
__declspec(dllimport) VOID __fastcall KfLowerIrql(KIRQL);
__declspec(dllimport) ULONGLONG NTAPI KeQueryInterruptTime(void);
#define KeInitializeTimer(Timer) KeInitializeTimerEx(Timer, 0)
DWORD NTAPI XQueryValue(ULONG ValueIndex, PULONG Type, PVOID Value, ULONG ValueLength, PULONG ResultLength);

typedef struct _XAPI_AUTOPOWERDOWN_GLOBAL
{
    KDPC    AutoPowerDownDpc;
    KTIMER  AutoPowerDownTimer;
    BOOL    fAutoPowerDown;
    BOOL    fReadWriteFailure;
} XAPI_AUTOPOWERDOWN_GLOBAL;

extern XAPI_AUTOPOWERDOWN_GLOBAL XapiAutoPowerDownGlobals;

VOID NTAPI XapiAutoPowerDownTimeout(PKDPC bogus1, PVOID bogus2, PVOID bogus3, PVOID bogus4);

// Address: 0x0014B41E
// Status: matching
void XAutoPowerDownResetTimer()
{
    LARGE_INTEGER liDueTime;
    liDueTime.QuadPart = AUTOPOWERDOWNTIMEOUT;
    KeSetTimer(&XapiAutoPowerDownGlobals.AutoPowerDownTimer, liDueTime, &XapiAutoPowerDownGlobals.AutoPowerDownDpc);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's powerdwn.obj).
ULONG XAutoPowerDownTimeRemaining()
{
    KIRQL  oldIrql;
    ULARGE_INTEGER uliTimeRemaining;
    ULONGLONG ullCurrentTime;
    if(!XapiAutoPowerDownGlobals.fAutoPowerDown)
    {
        return 0xFFFFFFFF;
    }

    oldIrql = KeRaiseIrqlToDpcLevel();

    ullCurrentTime = KeQueryInterruptTime();

    if((ULONGLONG)XapiAutoPowerDownGlobals.AutoPowerDownTimer.DueTime.QuadPart >= ullCurrentTime)
    {
        uliTimeRemaining.QuadPart = XapiAutoPowerDownGlobals.AutoPowerDownTimer.DueTime.QuadPart - ullCurrentTime;
    } else
    {
        uliTimeRemaining.QuadPart = 0;
    }

    KfLowerIrql(oldIrql);

    uliTimeRemaining.QuadPart /= 10000;

    return uliTimeRemaining.u.LowPart;
}

// Address: 0x0014B439
// Status: matching
VOID NTAPI XapiAutoPowerDownTimeout(PKDPC bogus1, PVOID bogus2, PVOID bogus3, PVOID bogus4)
{
    if(XapiAutoPowerDownGlobals.fAutoPowerDown)
    {
        HalInitiateShutdown();
    }
}

// Address: 0x0014B44B
// Status: matching
void XapiInitAutoPowerDown()
{
    ULONG ulSize, ulType;
    DWORD dwError, dwMiscFlags;

    KeInitializeDpc(&XapiAutoPowerDownGlobals.AutoPowerDownDpc, XapiAutoPowerDownTimeout, NULL);
    KeInitializeTimer(&XapiAutoPowerDownGlobals.AutoPowerDownTimer);

    XapiAutoPowerDownGlobals.fAutoPowerDown = FALSE;
    XapiAutoPowerDownGlobals.fReadWriteFailure = FALSE;

    dwError = XQueryValue(XC_MISC_FLAGS, &ulType, &dwMiscFlags, sizeof(dwMiscFlags), &ulSize);
    if(!dwError)
    {
        XapiAutoPowerDownGlobals.fAutoPowerDown = (dwMiscFlags&XC_MISC_FLAG_AUTOPOWERDOWN) ? TRUE : FALSE;
    } else
    {
        XapiAutoPowerDownGlobals.fReadWriteFailure = TRUE;
    }

    XAutoPowerDownResetTimer();
}
