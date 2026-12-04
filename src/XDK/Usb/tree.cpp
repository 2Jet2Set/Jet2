// CompileFlags: /O1giy /Gz /Gy
/* USBD tree.c: the device tree and the device enumeration state machine.
   Hand decompiled from the 4134 XBE; names, layouts and signatures come from the
   XDK 4361 debug library (CodeView types, local names, decorated symbols).
   One device at a time is enumerated: reset the port (stage 0/Pre1/Pre4), read the
   first 8 bytes of the device descriptor (1), assign an address (2/3), read the
   full device descriptor and the configuration (4/5), SET_CONFIGURATION (6), then
   hand the device or its interfaces to a class driver (LoadClassDriver). Every
   stage runs from a URB completion or from the enumeration timer.
   Built without /Ob0: the placement array new in CDeviceTree::Init must be inlined
   (the original calls the vector constructor iterator directly); every other
   function compiles the same either way (the accessors are defined after their
   callers, so they stay calls). */
#include "segments.h"
#include "usb.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) BOOLEAN __stdcall KeCancelTimer(KTIMER *Timer);
__declspec(dllimport) BOOLEAN __stdcall KeSetTimer(KTIMER *Timer, LARGE_INTEGER DueTime, KDPC *Dpc);
__declspec(dllimport) ULONGLONG __stdcall KeQueryInterruptTime(void);
__declspec(dllimport) PVOID __stdcall ExAllocatePool(ULONG NumberOfBytes);
__declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);
__declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, ULONG Type);
VOID __stdcall XdReportDeviceInsertionRemoval(XPP_DEVICE_TYPE *XppDeviceType, ULONG PortBit, BOOLEAN fInserted);
LONG __stdcall HCD_SubmitRequest(PVOID HcdExtension, URB *Urb);
LONG __stdcall HCD_CancelRequest(PVOID HcdExtension, URB *Urb);
void __stdcall HCD_ResetRootHubPort(PVOID HcdExtension, ULONG PortNumber, void (__stdcall *ResetCompleteProc)(LONG, PVOID), PVOID CompleteContext);
void __stdcall HCD_DisableRootHubPort(PVOID HcdExtension, ULONG PortNumber);
}
void __stdcall USBHUB_DisableResetPort(IUsbDevice *HubDevice, UCHAR PortNumber, PVOID Context, UCHAR Disable);
USB_CLASS_DRIVER_DESCRIPTION *__stdcall USBD_FindClassDriver(PNP_CLASS_ID ClassId);

#define EnumUrb (g_DeviceTree.m_EnumUrb)

inline void *__cdecl operator new[](unsigned int, void *Memory) { return Memory; }
void __stdcall USBD_DeviceEnumTimerProc(KDPC *Dpc, PVOID Context, PVOID Arg1, PVOID Arg2);

void __stdcall USBD_DeviceEnumStagePre1(LONG Status, PVOID Context);
void __stdcall USBD_DeviceEnumNextPending(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_DeviceAbortEnum(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_CompleteDeviceDisconnected(IUsbDevice *Device);
void __stdcall USBD_DeviceEnumStage0(void);
void __stdcall USBD_DeviceEnumStagePre4(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_DeviceEnumStage2(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_DeviceEnumStage3(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_DeviceEnumStage5(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_DeviceEnumStage6(URB *Urb, IUsbDevice *Device);
UCHAR __fastcall USBD_AllocateUsbAddress(USBD_HOST_CONTROLLER *HostController);
void __fastcall USBD_FreeUsbAddress(USBD_HOST_CONTROLLER *HostController, UCHAR Address);
void __fastcall USBD_LoadClassDriver(IUsbDevice *Device, PNP_CLASS_ID ClassId);
void __fastcall USBD_fDeviceAbortEnum2(IUsbDevice *Device);
void __fastcall USBD_fDeviceEnumStage1(IUsbDevice *Device);
void __fastcall USBD_fDeviceEnumStage4(URB *Urb, IUsbDevice *Device);
void __stdcall USBD_SetEnumWatchDog(void);

// Address: 0x001BD03B
// Status: matching
// Symbol: ??_H@YGXPAXIHP6EPAX0@Z@Z
// The vector constructor iterator the compiler writes for the placement array new below (`vector constructor iterator'), kept in this object.

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD05D
// Status: matching
// Allocates the device node array from the pool and constructs it with the
// placement array new (the compiler generates the vector constructor iterator at
// 0x1BD03B and the NULL check), then links the free list and sets up the timer.
void CDeviceTree::Init(ULONG NodeCount, ULONG MaxCompositeInterfaces)
{
    signed char index;

    m_NodeCount = (UCHAR)NodeCount;
    m_InProgress = 0;
    m_FirstFree = 0;
    m_FirstPendingEnum = NULL;
    m_CurrentEnum = NULL;
    m_Devices = new (ExAllocatePool(m_NodeCount * sizeof(IUsbDevice))) IUsbDevice[m_NodeCount];
    m_MaxCompositeInterfaces = (UCHAR)MaxCompositeInterfaces;
    for (index = 0; index < m_NodeCount - 1; index++) {
        m_Devices[index].m_NextFree = index + 1;
    }
    KeInitializeDpc(&m_EnumDpc, USBD_DeviceEnumTimerProc, NULL);
    KeInitializeTimerEx(&m_EnumTimer, 0);
}
#pragma code_seg(".XPPCODE")

