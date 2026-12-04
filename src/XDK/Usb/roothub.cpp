// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD roothub.c: the OHCI root hub (port reset and disable, hot plug detection).
   Hand decompiled from the 4134 XBE; names, layouts and signatures from the XDK
   4361 debug library. The release build leaves the unused half of the local port
   status dword uninitialised when it writes the port status register (the
   original defect is reproduced: PortStatus is set, PortStatusChange is whatever
   the stack held). */
#include "segments.h"
#include "ohcd.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) BOOLEAN __stdcall KeSetTimer(KTIMER *Timer, LARGE_INTEGER DueTime, KDPC *Dpc);
void __stdcall USBD_DeviceConnected(PVOID HcdExtension, UCHAR PortNumber);
void __stdcall USBD_DeviceDisconnected(PVOID HcdExtension, UCHAR PortNumber);
}

typedef struct _OHCD_PORT_INFO { USHORT PortsConnectionChanged; USHORT PortsConnected; } OHCD_PORT_INFO;

// Address: 0x001C2220
// Status: matching
// Reports root hub connection changes to USBD. The loop counts port indices
// from 0 and passes port + 1; VC7 strength-reduces that to a 1-based byte
// counter in a stack slot (the 1-based counter in source forced an ebp frame).
extern "C" void __fastcall OHCD_RootHubProcessHotPlug(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_PORT_INFO *PortInfo)
{
    UCHAR mask = 1;
    UCHAR port;

    for (port = 0; port < DeviceExtension->RootHubObject.NumberOfPorts; port++, mask <<= 1) {
        if (PortInfo->PortsConnectionChanged & mask) {
            if (PortInfo->PortsConnected & mask) {
                if (DeviceExtension->RootHubObject.DeviceDetectedBitmap & mask) {
                    USBD_DeviceDisconnected(DeviceExtension, port + 1);
                } else {
                    DeviceExtension->RootHubObject.DeviceDetectedBitmap |= mask;
                }
                USBD_DeviceConnected(DeviceExtension, port + 1);
            } else if (DeviceExtension->RootHubObject.DeviceDetectedBitmap & mask) {
                DeviceExtension->RootHubObject.DeviceDetectedBitmap &= ~mask;
                USBD_DeviceDisconnected(DeviceExtension, port + 1);
            }
        }
    }
}

// Address: 0x001C22AF
// Status: matching
extern "C" void __stdcall HCD_ResetRootHubPort(PVOID HcdDeviceExtension, ULONG PortNumber, void (__stdcall *ResetCompleteProc)(LONG, PVOID), PVOID CompleteContext)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)HcdDeviceExtension;
    HC_RH_PORT_STATUS rhPortStatus;
    LARGE_INTEGER due;

    deviceExtension->RootHubObject.ResetComplete = ResetCompleteProc;
    deviceExtension->RootHubObject.ResetContext = CompleteContext;
    rhPortStatus.PortStatus = 0x10;
    deviceExtension->OperationalRegisters->HcRhPortStatus[PortNumber - 1].ul = rhPortStatus.ul;
    due.QuadPart = -1000000;
    KeSetTimer(&deviceExtension->RootHubObject.ResetTimeoutTimer, due, &deviceExtension->RootHubObject.ResetTimeoutDPC);
}

// Address: 0x001C22FC
// Status: matching
extern "C" void __stdcall HCD_DisableRootHubPort(PVOID HcdExtension, ULONG PortNumber)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)HcdExtension;
    HC_RH_PORT_STATUS rhPortStatus;

    rhPortStatus.PortStatus = 1;
    deviceExtension->OperationalRegisters->HcRhPortStatus[PortNumber - 1].ul = rhPortStatus.ul;
}

// Address: 0x001C2319
// Status: matching
extern "C" void __stdcall OHCD_RootHubResetDpc(KDPC *Dpc, PVOID DeviceExtensionPtr, PVOID Bogus1, PVOID Bogus2)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)DeviceExtensionPtr;
    void (__stdcall *proc)(LONG, PVOID) = deviceExtension->RootHubObject.ResetComplete;
    PVOID context = deviceExtension->RootHubObject.ResetContext;

    if (proc) {
        deviceExtension->RootHubObject.ResetComplete = NULL;
        deviceExtension->RootHubObject.ResetContext = NULL;
        proc((LONG)0x80000600, context);
    }
}

extern "C" void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern "C" {
__declspec(dllimport) BOOLEAN __stdcall KeCancelTimer(KTIMER *Timer);
__declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, ULONG Type);
__declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);
void __stdcall OHCD_RootHubResetDpc(KDPC *Dpc, PVOID DeviceExtensionPtr, PVOID Bogus1, PVOID Bogus2);
void __fastcall OHCD_RootHubProcessHotPlug(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_PORT_INFO *PortInfo);
}

// Address: 0x001C2344
// Status: matching
// Collects connect changes per port, completes a pending port reset and
// acknowledges the change bits, then runs the hot plug pass. The original
// reads the first port status register once before the loop and discards the
// value; the volatile read below reproduces it (without it the load is gone
// and the prologue schedule differs). The port count is read into a local.
extern "C" void __fastcall OHCD_RootHubProcessInterrupt(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    OHCI_OPERATIONAL_REGISTERS *registers = DeviceExtension->OperationalRegisters;
    OHCD_PORT_INFO portInfo;
    ULONG mask;
    ULONG port;
    ULONG numberOfPorts = DeviceExtension->RootHubObject.NumberOfPorts;

    *(volatile ULONG *)&registers->HcRhPortStatus[0].ul;
    memset(&portInfo, 0, sizeof(portInfo));
    mask = 1;
    for (port = 0; port < numberOfPorts; port++, mask <<= 1) {
        HC_RH_PORT_STATUS rhPortStatus;

        rhPortStatus.ul = registers->HcRhPortStatus[port].ul;
        if (rhPortStatus.PortStatusChange & 0x10) {
            void (__stdcall *proc)(LONG, PVOID) = DeviceExtension->RootHubObject.ResetComplete;
            PVOID context = DeviceExtension->RootHubObject.ResetContext;

            if (proc != NULL) {
                KeCancelTimer(&DeviceExtension->RootHubObject.ResetTimeoutTimer);
                DeviceExtension->RootHubObject.ResetComplete = NULL;
                DeviceExtension->RootHubObject.ResetContext = NULL;
                proc((rhPortStatus.ul & 0x200) << 15, context);
            }
        }
        if (rhPortStatus.PortStatusChange & 1) {
            portInfo.PortsConnectionChanged |= (USHORT)mask;
            if (rhPortStatus.PortStatus & 1) {
                portInfo.PortsConnected |= (USHORT)mask;
            }
        }
        rhPortStatus.PortStatus = 0;
        registers->HcRhPortStatus[port].ul = rhPortStatus.ul;
    }
    OHCD_RootHubProcessHotPlug(DeviceExtension, &portInfo);
}

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD295
// Status: matching
extern "C" void __fastcall OHCD_RootHubInitialize(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    OHCI_OPERATIONAL_REGISTERS *registers = DeviceExtension->OperationalRegisters;
    OHCD_PORT_INFO portInfo;
    HC_RH_STATUS rhStatus;
    ULONG mask;
    ULONG port;
    KIRQL oldIrql;

    KeInitializeTimerEx(&DeviceExtension->RootHubObject.ResetTimeoutTimer, 0);
    KeInitializeDpc(&DeviceExtension->RootHubObject.ResetTimeoutDPC, OHCD_RootHubResetDpc, DeviceExtension);
    DeviceExtension->RootHubObject.NumberOfPorts = 4;
    rhStatus.ul = registers->HcRhStatus.ul;
    rhStatus.HubStatus = 0;
    registers->HcRhStatus.ul = rhStatus.ul;
    memset(&portInfo, 0, sizeof(portInfo));
    mask = 1;
    for (port = 0; port < DeviceExtension->RootHubObject.NumberOfPorts; port++, mask <<= 1) {
        HC_RH_PORT_STATUS rhPortStatus;

        rhPortStatus.ul = registers->HcRhPortStatus[port].ul;
        if (rhPortStatus.PortStatus & 1) {
            portInfo.PortsConnected |= (USHORT)mask;
            portInfo.PortsConnectionChanged |= (USHORT)mask;
        }
        rhPortStatus.PortStatus = 0;
        registers->HcRhPortStatus[port].ul = rhPortStatus.ul;
    }
    registers->HcInterruptEnable = 0x40;
    oldIrql = KeRaiseIrqlToDpcLevel();
    OHCD_RootHubProcessHotPlug(DeviceExtension, &portInfo);
    KfLowerIrql(oldIrql);
}
#pragma code_seg(".XPPCODE")
