// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD ohcd.c: request dispatch of the OHCI host controller driver (open, close,
   abort, cancel and pause of endpoints, endpoint state).
   Hand decompiled from the 4134 XBE; names, layouts and signatures from the XDK
   4361 debug library. Endpoint Flags: 0x10 closing, 0x20 paused (skip set), 0x40
   paused while an interrupt was pending. Urb Hca flags: 1 cancelled, 2 queued
   but not yet programmed, 4 programmed. */
#include "segments.h"
#include "ohcd.h"

extern "C" {
LONG __fastcall OHCD_fOpenEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fIsochOpenEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fIsochAttachBuffer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fIsochStartTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fIsochStopTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fIsochCloseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fQueueTransferRequest(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fGetEndpointState(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fSetEndpointState(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
void __fastcall OHCD_fDequeueControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
void __fastcall OHCD_fDequeueBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
void __fastcall OHCD_fDequeueInterruptTransfer(OHCD_ENDPOINT *Endpoint, URB *Urb);
void __fastcall OHCD_fCancelQueuedUrbs(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_fPauseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
}

// Address: 0x001C1088
// Status: matching
extern "C" OHCD_ENDPOINT *OHCD_PoolAllocateEndpoint(void)
{
    OHCD_ENDPOINT *endpoint = OHCD_GlobalPool.FreeEndpoints;

    if (endpoint != NULL) {
        OHCD_GlobalPool.FreeEndpoints = endpoint->Next;
    }
    return endpoint;
}

extern "C" void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern "C" {
LONG __fastcall OHCD_ScheduleAddEndpointPeriodic(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_ScheduleAddEndpointControlOrBulk(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
}

// Address: 0x001C109B
// Status: matching
extern "C" LONG __fastcall OHCD_fOpenEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    LONG status = 0;
    OHCD_ENDPOINT *endpoint;

    endpoint = OHCD_PoolAllocateEndpoint();
    if (endpoint == NULL) {
        status = 0x80000100;
    } else {
        memset(endpoint, 0, sizeof(OHCD_ENDPOINT));
        endpoint->PhysicalAddress = (ULONG)endpoint - OHCD_GlobalPool.VirtualToPhysical;
        endpoint->EndpointType = Urb->OpenEndpoint.EndpointType;
        endpoint->PollingInterval = Urb->OpenEndpoint.Interval;
        endpoint->Bandwidth = USBD_CalculateUsbBandwidth(Urb->OpenEndpoint.MaxPacketSize, endpoint->EndpointType, Urb->OpenEndpoint.LowSpeed);
        endpoint->HcEndpointDescriptor.Control.FunctionAddress = Urb->OpenEndpoint.FunctionAddress;
        endpoint->HcEndpointDescriptor.Control.EndpointAddress = Urb->OpenEndpoint.EndpointAddress;
        if (endpoint->EndpointType == 0) {
            endpoint->HcEndpointDescriptor.Control.Direction = 0;
        } else {
            endpoint->HcEndpointDescriptor.Control.Direction = (Urb->OpenEndpoint.EndpointAddress & 0x80) ? 2 : 1;
        }
        endpoint->HcEndpointDescriptor.Control.Speed = Urb->OpenEndpoint.LowSpeed & 1;
        endpoint->HcEndpointDescriptor.Control.Skip = 1;
        endpoint->HcEndpointDescriptor.Control.Format = 0;
        endpoint->HcEndpointDescriptor.Control.MaximumPacketSize = Urb->OpenEndpoint.MaxPacketSize;
        endpoint->HcEndpointDescriptor.NextED = 0;
        endpoint->HcEndpointDescriptor.HeadPHaltCarry = 0;
        endpoint->HcEndpointDescriptor.TailP = 0;
        if (Urb->OpenEndpoint.DataToggleBits != NULL) {
            ULONG mask = 1 << endpoint->HcEndpointDescriptor.Control.EndpointAddress;
            if (endpoint->HcEndpointDescriptor.Control.Direction == 2) {
                mask <<= 16;
            }
            if (*Urb->OpenEndpoint.DataToggleBits & mask) {
                endpoint->HcEndpointDescriptor.HeadPHaltCarry = 2;
            }
        }
        if (endpoint->EndpointType != 0 && endpoint->EndpointType != 2) {
            status = OHCD_ScheduleAddEndpointPeriodic(DeviceExtension, endpoint);
        } else {
            OHCD_ScheduleAddEndpointControlOrBulk(DeviceExtension, endpoint);
        }
        if (status >= 0) {
            Urb->OpenEndpoint.EndpointHandle = endpoint;
        } else {
            Urb->OpenEndpoint.EndpointHandle = NULL;
            endpoint->Next = OHCD_GlobalPool.FreeEndpoints;
            OHCD_GlobalPool.FreeEndpoints = endpoint;
        }
    }
    Urb->Header.Status = status;
    return status;
}

// Address: 0x001C11FA
// Status: matching
extern "C" LONG __fastcall OHCD_fGetEndpointState(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ENDPOINT *endpoint = (OHCD_ENDPOINT *)Urb->GetSetEndpointState.EndpointHandle;
    ULONG state = endpoint->HcEndpointDescriptor.HeadPHaltCarry & 1;

    Urb->GetSetEndpointState.EndpointState = state;
    if (endpoint->QueuedUrbCount != 0 || endpoint->ProgrammedUrbCount != 0) {
        Urb->GetSetEndpointState.EndpointState = state | 2;
    }
    return 0;
}

// Address: 0x001C121B
// Status: matching
extern "C" LONG __fastcall OHCD_fSetEndpointState(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ENDPOINT *endpoint = (OHCD_ENDPOINT *)Urb->GetSetEndpointState.EndpointHandle;
    ULONG state = Urb->GetSetEndpointState.EndpointState;

    if (state & 4) {
        endpoint->HcEndpointDescriptor.HeadPHaltCarry &= ~2;
    }
    if (state & 8) {
        endpoint->HcEndpointDescriptor.HeadPHaltCarry |= 2;
    }
    if (!(state & 1)) {
        ULONG head = endpoint->HcEndpointDescriptor.HeadPHaltCarry;
        if (head & 1) {
            head &= ~1;
            endpoint->HcEndpointDescriptor.HeadPHaltCarry = head;
        }
    }
    return 0;
}

// Address: 0x001C1249
// Status: matching
extern "C" void __fastcall OHCD_fDequeueControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    URB *previous = NULL;
    URB *current = DeviceExtension->ControlUrbHeadP;

    while (current != Urb) {
        previous = current;
        current = current->CommonTransfer.Hca.HcdUrbLink;
    }
    if (previous == NULL) {
        DeviceExtension->ControlUrbHeadP = current->CommonTransfer.Hca.HcdUrbLink;
    } else {
        previous->CommonTransfer.Hca.HcdUrbLink = current->CommonTransfer.Hca.HcdUrbLink;
    }
    if (Urb == DeviceExtension->ControlUrbTailP) {
        DeviceExtension->ControlUrbTailP = previous;
    }
}

// Address: 0x001C1282
// Status: matching
extern "C" void __fastcall OHCD_fDequeueBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    URB *previous = NULL;
    URB *current = DeviceExtension->BulkUrbHeadP;

    while (current != Urb) {
        previous = current;
        current = current->CommonTransfer.Hca.HcdUrbLink;
    }
    if (previous == NULL) {
        DeviceExtension->BulkUrbHeadP = current->CommonTransfer.Hca.HcdUrbLink;
    } else {
        previous->CommonTransfer.Hca.HcdUrbLink = current->CommonTransfer.Hca.HcdUrbLink;
    }
    if (Urb == DeviceExtension->BulkUrbTailP) {
        DeviceExtension->BulkUrbTailP = previous;
    }
}

// Address: 0x001C12BB
// Status: matching
extern "C" void __fastcall OHCD_fDequeueInterruptTransfer(OHCD_ENDPOINT *Endpoint, URB *Urb)
{
    URB *previous = NULL;
    URB *current = Endpoint->PendingUrbHeadP;

    while (current != Urb) {
        previous = current;
        current = current->CommonTransfer.Hca.HcdUrbLink;
    }
    if (previous == NULL) {
        Endpoint->PendingUrbHeadP = current->CommonTransfer.Hca.HcdUrbLink;
    } else {
        previous->CommonTransfer.Hca.HcdUrbLink = current->CommonTransfer.Hca.HcdUrbLink;
    }
    if (Urb == Endpoint->PendingUrbTailP) {
        Endpoint->PendingUrbTailP = previous;
    }
}

// Address: 0x001C12EA
// Status: matching
// previousUrb is uninitialized when the first queued URB is the last one removed
// (original defect).
extern "C" void __fastcall OHCD_fCancelQueuedUrbs(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    URB *previousUrb;
    URB **head;
    URB **tail;
    URB *urb;

    if (Endpoint->QueuedUrbCount != 0) {
        switch (Endpoint->EndpointType) {
        case 0:
            head = &DeviceExtension->ControlUrbHeadP;
            tail = &DeviceExtension->ControlUrbTailP;
            break;
        case 2:
            head = &DeviceExtension->BulkUrbHeadP;
            tail = &DeviceExtension->BulkUrbTailP;
            break;
        case 3:
            head = &Endpoint->PendingUrbHeadP;
            tail = &Endpoint->PendingUrbTailP;
            break;
        default:
            return;
        }
        do {
            urb = *head;
            if (urb->CommonTransfer.EndpointHandle == Endpoint) {
                *head = urb->CommonTransfer.Hca.HcdUrbLink;
                urb->Header.Status = 0xC000000F;
                Endpoint->QueuedUrbCount--;
                USBD_CompleteRequest(urb);
            } else {
                previousUrb = urb;
                head = &urb->CommonTransfer.Hca.HcdUrbLink;
            }
        } while (*tail != urb);
        *tail = previousUrb;
    }
}

// Address: 0x001C1360
// Status: matching
extern "C" void __fastcall OHCD_fPauseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    Endpoint->PendingPauseCount++;
    if (!(Endpoint->Flags & 0x20)) {
        Endpoint->HcEndpointDescriptor.Control.Skip = 1;
        Endpoint->PauseFrame = OHCD_Get32BitFrameNumber(DeviceExtension) + 1;
        if (DeviceExtension->IsrDpc_Context.InterruptsSignaled != 0) {
            Endpoint->Flags |= 0x40;
        }
        DeviceExtension->OperationalRegisters->HcInterruptStatus = 4;
        DeviceExtension->OperationalRegisters->HcInterruptEnable = 4;
        Endpoint->Flags |= 0x20;
    }
}

// Address: 0x001C139D
// Status: matching
extern "C" void __stdcall OHCD_ShutDown(HAL_SHUTDOWN_REGISTRATION *ShutdownRegistration)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)((UCHAR *)ShutdownRegistration - 0x4C0);
    KIRQL oldIrql = KfRaiseIrql(OHCD_InterruptObject[deviceExtension->HostControllerNumber].Irql);

    deviceExtension->OperationalRegisters->HcInterruptDisable = 0x80000033;
    deviceExtension->OperationalRegisters->HcControl.ul = 2;
    KfLowerIrql(oldIrql);
}

// Address: 0x001C13D8
// Status: matching
extern "C" LONG __stdcall HCD_CancelRequest(PVOID HcdDeviceExtension, URB *Urb)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)HcdDeviceExtension;
    OHCD_ENDPOINT *endpoint;
    LONG status;
    KIRQL oldIrql;

    if (Urb->CommonTransfer.Hca.HcdUrbFlags & 1) {
        return 0x40020000;
    }
    oldIrql = KeRaiseIrqlToDpcLevel();
    endpoint = (OHCD_ENDPOINT *)Urb->CommonTransfer.EndpointHandle;
    if (!(endpoint->Flags & 0x10)) {
        if (Urb->CommonTransfer.Hca.HcdUrbFlags & 2) {
            switch (endpoint->EndpointType) {
            case 0:
                OHCD_fDequeueControlTransfer(deviceExtension, Urb);
                break;
            case 2:
                OHCD_fDequeueBulkTransfer(deviceExtension, Urb);
                break;
            case 3:
                OHCD_fDequeueInterruptTransfer(endpoint, Urb);
                break;
            default:
                status = 0x80000600;
                goto done;
            }
            endpoint->QueuedUrbCount--;
            Urb->CommonTransfer.Hca.HcdUrbFlags |= 1;
            Urb->Header.Status = 0xC000000F;
            USBD_CompleteRequest(Urb);
            status = 0;
            goto done;
        }
        Urb->CommonTransfer.Hca.HcdUrbFlags |= 1;
        Urb->CommonTransfer.Hca.HcdUrbLink = deviceExtension->PendingCancels;
        deviceExtension->PendingCancels = Urb;
        OHCD_fPauseEndpoint(deviceExtension, endpoint);
    }
    status = 0x40020000;
done:
    KfLowerIrql(oldIrql);
    return status;
}

// Address: 0x001C148F
// Status: matching
extern "C" LONG __fastcall OHCD_fCloseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ENDPOINT *endpoint = (OHCD_ENDPOINT *)Urb->CloseEndpoint.EndpointHandle;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    endpoint->Flags |= 0x10;
    OHCD_fCancelQueuedUrbs(DeviceExtension, endpoint);
    if (endpoint->EndpointType != 0 && endpoint->EndpointType != 2) {
        OHCD_ScheduleRemoveEndpointPeriodic(DeviceExtension, endpoint);
    } else {
        OHCD_ScheduleRemoveEndpointControlOrBulk(DeviceExtension, endpoint);
    }
    OHCD_fPauseEndpoint(DeviceExtension, endpoint);
    Urb->CloseEndpoint.HcdNextClose = DeviceExtension->PendingCloses;
    DeviceExtension->PendingCloses = Urb;
    KfLowerIrql(oldIrql);
    return 0x40000000;
}

// Address: 0x001C14F6
// Status: matching
extern "C" LONG __fastcall OHCD_fAbortEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ENDPOINT *endpoint = (OHCD_ENDPOINT *)Urb->AbortEndpoint.EndpointHandle;
    LONG status = 0;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    OHCD_fCancelQueuedUrbs(DeviceExtension, endpoint);
    if (endpoint->ProgrammedUrbCount != 0) {
        Urb->AbortEndpoint.HcdNextAbort = DeviceExtension->PendingAborts;
        DeviceExtension->PendingAborts = Urb;
        OHCD_fPauseEndpoint(DeviceExtension, endpoint);
        status = 0x40000000;
    }
    KfLowerIrql(oldIrql);
    return status;
}

// Address: 0x001C1549
// Status: matching
extern "C" LONG __stdcall HCD_SubmitRequest(PVOID HcdDeviceExtension, URB *Urb)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)HcdDeviceExtension;
    LONG status;

    switch (Urb->Header.Function) {
    case URB_FUNCTION_OPEN_ENDPOINT:
        status = OHCD_fOpenEndpoint(deviceExtension, Urb);
        break;
    case URB_FUNCTION_GET_ENDPOINT_STATE:
        status = OHCD_fGetEndpointState(deviceExtension, Urb);
        break;
    case URB_FUNCTION_SET_ENDPOINT_STATE:
        status = OHCD_fSetEndpointState(deviceExtension, Urb);
        break;
    case URB_FUNCTION_GET_FRAME_NUMBER:
        Urb->GetFrame.FrameNumber = OHCD_Get32BitFrameNumber(deviceExtension);
        status = 0;
        goto complete;
    case URB_FUNCTION_ISOCH_OPEN_ENDPOINT:
        status = OHCD_fIsochOpenEndpoint(deviceExtension, Urb);
        break;
    case URB_FUNCTION_ISOCH_ATTACH_BUFFER:
        status = OHCD_fIsochAttachBuffer(deviceExtension, Urb);
        break;
    case URB_FUNCTION_ISOCH_START_TRANSFER:
        status = OHCD_fIsochStartTransfer(deviceExtension, Urb);
        break;
    case URB_FUNCTION_ISOCH_STOP_TRANSFER:
        status = OHCD_fIsochStopTransfer(deviceExtension, Urb);
        break;
    case 0x40:
    case 0x41:
        status = OHCD_fQueueTransferRequest(deviceExtension, Urb);
        break;
    case URB_FUNCTION_CLOSE_ENDPOINT:
        status = OHCD_fCloseEndpoint(deviceExtension, Urb);
        break;
    case URB_FUNCTION_ABORT_ENDPOINT:
        status = OHCD_fAbortEndpoint(deviceExtension, Urb);
        break;
    case URB_FUNCTION_ISOCH_CLOSE_ENDPOINT:
        status = OHCD_fIsochCloseEndpoint(deviceExtension, Urb);
        break;
    default:
        status = 0x80000200;
        goto complete;
    }
complete:
    if ((status & 0xC0000000) != 0x40000000) {
        Urb->Header.Status = status;
        USBD_CompleteRequest(Urb);
    }
    return status;
}

typedef struct _XBOX_HARDWARE_INFO { ULONG Flags; UCHAR GpuRevision; UCHAR McpRevision; UCHAR reserved[2]; } XBOX_HARDWARE_INFO;
extern "C" {
__declspec(dllimport) XBOX_HARDWARE_INFO XboxHardwareInfo;
__declspec(dllimport) ULONG __stdcall HalGetInterruptVector(ULONG BusInterruptLevel, KIRQL *Irql);
__declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);
__declspec(dllimport) void __stdcall KeStallExecutionProcessor(ULONG MicroSeconds);
__declspec(dllimport) void __stdcall KeInitializeInterrupt(KINTERRUPT *Interrupt, BOOLEAN (__stdcall *ServiceRoutine)(KINTERRUPT *, PVOID), PVOID ServiceContext, ULONG Vector, KIRQL Irql, ULONG InterruptMode, BOOLEAN ShareVector);
__declspec(dllimport) BOOLEAN __stdcall KeConnectInterrupt(KINTERRUPT *Interrupt);
__declspec(dllimport) void __stdcall HalRegisterShutdownNotification(HAL_SHUTDOWN_REGISTRATION *ShutdownRegistration, BOOLEAN Register);
LONG __stdcall USBD_NewHostController(PCI_DEVICE_DESCRIPTOR *PciDevice, ULONG HcdExtensionSize);
void __stdcall OHCD_DevSysTakeControl(OHCD_DEVICE_EXTENSION *DeviceExtension);
ULONG __stdcall OHCD_DevSysCheckHardware(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_fPoolInit(HCD_RESOURCE_REQUIREMENTS *ResourceRequirements);
void __fastcall OHCD_ScheduleInitialize(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_RootHubInitialize(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __stdcall OHCD_IsrDpc(KDPC *Dpc, PVOID DeviceExtensionPtr, PVOID Bogus1, PVOID Bogus2);
BOOLEAN __stdcall OHCD_InterruptService(KINTERRUPT *Interrupt, PVOID ServiceContext);
}

extern KINTERRUPT OHCD_InterruptObject[1];

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD0FC
// Status: matching
extern "C" void __stdcall HCD_DriverEntry(HCD_RESOURCE_REQUIREMENTS *ResourceRequirements)
{
    OHCD_fPoolInit(ResourceRequirements);
}

// Address: 0x001BD108
// Status: matching
extern "C" void __stdcall HCD_EnumHardware(void)
{
    PCI_DEVICE_DESCRIPTOR pciDevice;

    if (XboxHardwareInfo.McpRevision != 0xA1) {
        pciDevice.ResourceData.Address[0].Type = 3;
        pciDevice.ResourceData.Address[0].Length = 0x1000;
        pciDevice.ResourceData.Address[0].Base = 0xFED00000;
        pciDevice.ResourceData.Interrupt.Vector = HalGetInterruptVector(1, &pciDevice.ResourceData.Interrupt.Irql);
        USBD_NewHostController(&pciDevice, 0x4D0);
    }
}

// Address: 0x001BD14A
// Status: matching
extern "C" LONG __stdcall HCD_NewHostController(PVOID HcdExtension, UCHAR HostControllerNumber, PCI_DEVICE_DESCRIPTOR *PciDevice)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)HcdExtension;
    volatile OHCI_OPERATIONAL_REGISTERS *registers;
    HC_COMMAND_STATUS HcCommandStatus;
    HC_FRAME_INTERVAL interval;
    KIRQL oldIrql;

    HostControllerNumber--;
    deviceExtension->HostControllerNumber = HostControllerNumber;
    deviceExtension->OperationalRegistersLength = PciDevice->ResourceData.Address[0].Length;
    deviceExtension->OperationalRegisters = (OHCI_OPERATIONAL_REGISTERS *)PciDevice->ResourceData.Address[0].Base;
    OHCD_DevSysCheckHardware(deviceExtension);
    OHCD_DevSysTakeControl(deviceExtension);
    registers = (volatile OHCI_OPERATIONAL_REGISTERS *)deviceExtension->OperationalRegisters;
    registers->HcRhDescriptorA.ul = 0x1200;
    registers->HcRhDescriptorB.ul = 0;
    registers->HcRhStatus.ul = 0x80000000;
    KeInitializeDpc(&deviceExtension->IsrDpc, OHCD_IsrDpc, deviceExtension);
    deviceExtension->HCCA = OHCD_GlobalPool.Hcca[HostControllerNumber];
    HcCommandStatus.ul = registers->HcCommandStatus.ul;
    oldIrql = KeRaiseIrqlToDpcLevel();
    registers->HcCommandStatus.ul = HcCommandStatus.ul | 1;
    KeStallExecutionProcessor(10);
    OHCD_ScheduleInitialize(deviceExtension);
    registers->HcControl.ul = 0xBE;
    interval.ul = registers->HcFmInterval.ul;
    interval.FrameInterval = 0x2EDF;
    interval.FSLargestDataPacket = 0x2778;
    interval.FrameIntervalToggle ^= 1;
    registers->HcFmInterval.ul = interval.ul;
    KfLowerIrql(oldIrql);
    KeInitializeInterrupt(&OHCD_InterruptObject[HostControllerNumber], OHCD_InterruptService, deviceExtension,
                          PciDevice->ResourceData.Interrupt.Vector, PciDevice->ResourceData.Interrupt.Irql, 0, TRUE);
    KeConnectInterrupt(&OHCD_InterruptObject[HostControllerNumber]);
    deviceExtension->ShutdownRegistration.NotificationRoutine = OHCD_ShutDown;
    deviceExtension->ShutdownRegistration.Priority = 1;
    deviceExtension->ShutdownRegistration.ListEntry.Blink = &deviceExtension->ShutdownRegistration.ListEntry;
    deviceExtension->ShutdownRegistration.ListEntry.Flink = &deviceExtension->ShutdownRegistration.ListEntry;
    HalRegisterShutdownNotification(&deviceExtension->ShutdownRegistration, TRUE);
    registers->HcInterruptEnable = 0x80000033;
    OHCD_RootHubInitialize(deviceExtension);
    return 0;
}

#pragma code_seg(".XPPCODE")
