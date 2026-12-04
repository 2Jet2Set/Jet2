// CompileFlags: /O1giy /Gz /Gy
/* XAPI xpp.c: Xbox peripheral port device tables.
   xpp.c, checked
   against the 4134 XBE. Release build: the XInitDevices-called RIP checks are gone. */
#include "../Usb/segments.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned long ULONG, DWORD, *PDWORD;
typedef int BOOL;
typedef unsigned char BOOLEAN, UCHAR, KIRQL;
#define VOID void
#define FALSE 0
#define TRUE 1

typedef struct _XPP_DEVICE_TYPE XPP_DEVICE_TYPE, *PXPP_DEVICE_TYPE;
typedef struct _XPP_DEVICE_TYPE_INTERNAL {
    ULONG CurrentConnected;
    ULONG ChangeConnected;
    ULONG PreviousConnected;
} XPP_DEVICE_TYPE_INTERNAL, *PXPP_DEVICE_TYPE_INTERNAL;

extern "C" {
__declspec(dllimport) KIRQL __stdcall KeRaiseIrqlToDpcLevel(void);
__declspec(dllimport) VOID __fastcall KfLowerIrql(KIRQL NewIrql);
}
#define KeLowerIrql(x) KfLowerIrql(x)

// Address: 0x001BD5D8
// Status: matching
extern "C" VOID __stdcall XdReportDeviceInsertionRemoval(PXPP_DEVICE_TYPE XppDeviceType, ULONG PortBit, BOOLEAN fInserted)
{
    DWORD dwPortMask = 1 << PortBit;
    PXPP_DEVICE_TYPE_INTERNAL pXppTypeInternal = (PXPP_DEVICE_TYPE_INTERNAL)XppDeviceType;

    pXppTypeInternal->ChangeConnected |= dwPortMask;
    if (fInserted) {
        pXppTypeInternal->CurrentConnected |= dwPortMask;
    } else {
        pXppTypeInternal->CurrentConnected &= ~dwPortMask;
    }
}

struct _XDEVICE_PREALLOC_TYPE;
extern "C" VOID __stdcall USBD_Init(ULONG dwPreallocTypeCount, struct _XDEVICE_PREALLOC_TYPE *PreallocTypes);

// Address: 0x001BD5FA
// Status: matching
extern "C" VOID __stdcall XInitDevices(ULONG NumDeviceTypes, struct _XDEVICE_PREALLOC_TYPE *DeviceTypes)
{
    USBD_Init(NumDeviceTypes, DeviceTypes);
}


// Address: 0x001BD5FF
// Status: matching
extern "C" DWORD __stdcall XGetDevices(PXPP_DEVICE_TYPE DeviceType)
{
    KIRQL oldIrql;
    DWORD dwRetVal;
    PXPP_DEVICE_TYPE_INTERNAL pXppTypeInternal = (PXPP_DEVICE_TYPE_INTERNAL)DeviceType;

    oldIrql = KeRaiseIrqlToDpcLevel();
    dwRetVal = pXppTypeInternal->CurrentConnected;
    pXppTypeInternal->ChangeConnected = 0;
    pXppTypeInternal->PreviousConnected = pXppTypeInternal->CurrentConnected;
    KeLowerIrql(oldIrql);
    return dwRetVal;
}

// Address: 0x001BD621
// Status: matching
extern "C" BOOL __stdcall XGetDeviceChanges(PXPP_DEVICE_TYPE DeviceType, PDWORD pInsertions, PDWORD pRemovals)
{
    KIRQL oldIrql;
    PXPP_DEVICE_TYPE_INTERNAL pXppTypeInternal = (PXPP_DEVICE_TYPE_INTERNAL)DeviceType;

    if (!pXppTypeInternal->ChangeConnected) {
        *pInsertions = 0;
        *pRemovals = 0;
        return FALSE;
    } else {
        ULONG RemoveInsert;

        oldIrql = KeRaiseIrqlToDpcLevel();
        *pInsertions = (pXppTypeInternal->CurrentConnected & ~pXppTypeInternal->PreviousConnected);
        *pRemovals = (pXppTypeInternal->PreviousConnected & ~pXppTypeInternal->CurrentConnected);
        RemoveInsert = pXppTypeInternal->ChangeConnected & pXppTypeInternal->CurrentConnected & pXppTypeInternal->PreviousConnected;
        *pRemovals |= RemoveInsert;
        *pInsertions |= RemoveInsert;
        pXppTypeInternal->ChangeConnected = 0;
        pXppTypeInternal->PreviousConnected = pXppTypeInternal->CurrentConnected;
        KeLowerIrql(oldIrql);
        return (*pInsertions | *pRemovals) ? TRUE : FALSE;
    }
}

