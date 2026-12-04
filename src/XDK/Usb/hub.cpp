// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* USBHUB hub.c: the USB hub class driver (device node state, port status handling,
   enumeration watchdog). Functions are in address order, as in the original object.
   Hand decompiled from the 4134 XBE; names, layouts and signatures from the XDK
   4361 debug library. */
#include "segments.h"
#include "usb.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) BOOLEAN __stdcall KeCancelTimer(KTIMER *Timer);
__declspec(dllimport) BOOLEAN __stdcall KeSetTimer(KTIMER *Timer, LARGE_INTEGER DueTime, KDPC *Dpc);
}

typedef struct _USBHUB_DEVICE_NODE {
    UCHAR InUse : 1; UCHAR RemovePending : 1; UCHAR PoweringPorts : 1; UCHAR NotResponding : 1; UCHAR Padding : 4;
    UCHAR InterruptEndpointAddress; UCHAR PortCount; UCHAR PortProcessIndex;
    UCHAR PortStatusChangeBitmap; UCHAR PortConnectedBitmap; UCHAR ErrorCount; UCHAR InterruptEndpointMaxPacket;
    URB Urb;
    union { UCHAR RequestBuffer[4]; struct { USHORT Status; USHORT StatusChange; } PortStatus; };
    PVOID InterruptEndpointHandle;
} USBHUB_DEVICE_NODE, *PUSBHUB_DEVICE_NODE;

typedef struct _USBHUB_ENUM_BLOCK {
    UCHAR EnumBuffer[48]; URB ResetUrb; PVOID ResetContext; ULONG Pad; KTIMER WatchdogTimer; KDPC WatchdogTimerDpc; ULONG WatchdogReason;
} USBHUB_ENUM_BLOCK;

typedef struct _USBHUB_INFO { USHORT NodeCount; USHORT NodesInUse; USBHUB_DEVICE_NODE Nodes[6]; PUCHAR EndpointMemory; } USBHUB_INFO;

extern USBHUB_ENUM_BLOCK GLOBAL_HubEnum;
extern USBHUB_INFO GLOBAL_HubInfo;
extern "C" __declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, ULONG Type);
void __stdcall USBHUB_WatchdogTimerProc(KDPC *Dpc, PVOID pvHubDevice, PVOID Unused1, PVOID Unused2);
void __stdcall USBHUB_SetEnumWatchdog(ULONG dwReason);
void __stdcall USBHUB_EnumHubStage1(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_EnumHubStage2(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_EnumHubComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_PoweringPorts(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_ChangeNotifyComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_ClearInterruptStallComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_PortStatusChange2(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_PortStatusChange1(IUsbDevice *HubDevice);
void __stdcall USBHUB_HubStatusChange(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_ClearHubFeatureComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_PortProcessChange(IUsbDevice *HubDevice);
void __stdcall USBHUB_ClearPortFeatureComplete(URB *Urb, IUsbDevice *HubDevice);
extern "C" void __stdcall USBHUB_AddDevice(IUsbDevice *HubDevice);
extern "C" void __stdcall USBHUB_RemoveDevice(IUsbDevice *HubDevice);
void __stdcall USBHUB_RemoveHubStage1(IUsbDevice *HubDevice);
void __stdcall USBHUB_RemoveHubStage2(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_RemoveHubComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_DisableResetPort(IUsbDevice *HubDevice, UCHAR PortNumber, PVOID Context, UCHAR Disable);
void __stdcall USBHUB_ResetComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_DisableComplete(URB *Urb, IUsbDevice *HubDevice);
void __stdcall USBHUB_RelatchPortSpeed(IUsbDevice *HubDevice);
void __stdcall USBHUB_RelatchPortSpeedComplete(URB *Urb, IUsbDevice *HubDevice);
extern "C" __declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);

extern "C" void __stdcall USBHUB_Init(IUsbInit *Unused);

#pragma data_seg(".XPP$Data")
// Address: 0x001BC970
extern "C" XPP_DEVICE_TYPE *USBHUB_Types[1] = { NULL };

// Address: 0x001BC974
extern "C" USB_CLASS_DRIVER_DESCRIPTION USBHUB_Description = { 0x981, USBHUB_Init, USBHUB_AddDevice, USBHUB_RemoveDevice, 1, USBHUB_Types };

#pragma data_seg(".XPP$ClassHub")
// Address: 0x001BC7C4
extern "C" USB_CLASS_DRIVER_DESCRIPTION *USBHUB_DescriptionPointer = &USBHUB_Description;
#pragma data_seg(".XPP$Data")

// Address: 0x002649F0
USBHUB_INFO GLOBAL_HubInfo;

// Address: 0x00264940
USBHUB_ENUM_BLOCK GLOBAL_HubEnum;

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD274
// Status: matching
extern "C" void __stdcall USBHUB_Init(IUsbInit *Unused)
{
    GLOBAL_HubInfo.NodesInUse = 0;
    GLOBAL_HubInfo.NodeCount = 6;
    KeInitializeTimerEx(&GLOBAL_HubEnum.WatchdogTimer, 0);
}
#pragma code_seg(".XPPCODE")

// Address: 0x001C1661
// Status: matching
void __stdcall USBHUB_WatchdogTimerProc(KDPC *Dpc, PVOID pvHubDevice, PVOID Unused1, PVOID Unused2)
{
    IUsbDevice *hubDevice = (IUsbDevice *)pvHubDevice;
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)hubDevice->GetExtension();

    switch (GLOBAL_HubEnum.WatchdogReason) {
    case 0:
        hubDevice->CancelRequest(&node->Urb);
        break;
    case 1:
        hubDevice->ResetComplete((LONG)0x80000600, GLOBAL_HubEnum.ResetContext);
        break;
    case 2:
        hubDevice->DisableComplete((LONG)0x80000600, GLOBAL_HubEnum.ResetContext);
        break;
    }
}

// Address: 0x001C16B5
// Status: matching
void __stdcall USBHUB_SetEnumWatchdog(ULONG dwReason)
{
    LARGE_INTEGER due;

    due.QuadPart = -50000000;
    if (dwReason) {
        due.QuadPart = -5000000;
    }
    GLOBAL_HubEnum.WatchdogReason = dwReason;
    KeSetTimer(&GLOBAL_HubEnum.WatchdogTimer, due, &GLOBAL_HubEnum.WatchdogTimerDpc);
}

// Address: 0x001C213A
// Status: matching
extern "C" void __stdcall USBHUB_AddDevice(IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node;
    ULONG index = 0;

    if (GLOBAL_HubInfo.NodesInUse < GLOBAL_HubInfo.NodeCount) {
        node = GLOBAL_HubInfo.Nodes;
        if (node->InUse) {
            USBHUB_DEVICE_NODE *probe = node;

            do {
                probe++;
                index++;
            } while (probe->InUse);
        }
        GLOBAL_HubInfo.NodesInUse++;
        node = &node[index];
        HubDevice->SetExtension(node);
        node->InUse = TRUE;
        node->RemovePending = FALSE;
        node->NotResponding = FALSE;
        node->PortConnectedBitmap = 0;
        node->ErrorCount = 0;
        node->Urb.Header.Length = 0x20;
        node->Urb.Header.Function = 0x82;
        node->Urb.Header.CompleteProc = NULL;
        HubDevice->SubmitRequest(&node->Urb);
        node->Urb.Header.Length = 0x30;
        node->Urb.Header.Function = 0x40;
        node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_EnumHubStage1;
        node->Urb.Header.CompleteContext = HubDevice;
        node->Urb.ControlTransfer.EndpointHandle = NULL;
        node->Urb.ControlTransfer.TransferBuffer = GLOBAL_HubEnum.EnumBuffer;
        node->Urb.ControlTransfer.TransferBufferLength = 0x30;
        node->Urb.ControlTransfer.TransferDirection = 2;
        node->Urb.ControlTransfer.ShortTransferOK = 1;
        node->Urb.ControlTransfer.InterruptDelay = 0;
        node->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x80;
        node->Urb.ControlTransfer.SetupPacket.bRequest = 6;
        node->Urb.ControlTransfer.SetupPacket.wValue = 0x200;
        node->Urb.ControlTransfer.SetupPacket.wIndex = 0;
        node->Urb.ControlTransfer.SetupPacket.wLength = 0x30;
        KeInitializeDpc(&GLOBAL_HubEnum.WatchdogTimerDpc, USBHUB_WatchdogTimerProc, HubDevice);
        USBHUB_SetEnumWatchdog(0);
        HubDevice->SubmitRequest(&node->Urb);
    } else {
        HubDevice->AddComplete((LONG)0x80000100);
    }
}

// Address: 0x001C204E
// Status: matching
// Hub configuration descriptor read: find the interrupt endpoint, open it, then
// SET_CONFIGURATION(1). Both failure calls are written out; VC7 keeps the first
// copy (laid out right after the status test) and the open failure jumps back to it.
void __stdcall USBHUB_EnumHubStage1(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();
    ULONG offset;
    USB_ENDPOINT_DESCRIPTOR *endpoint;

    KeCancelTimer(&GLOBAL_HubEnum.WatchdogTimer);
    if (Urb->Header.Status < 0) {
        USBHUB_RemoveHubStage2(Urb, HubDevice);
    } else {
        endpoint = (USB_ENDPOINT_DESCRIPTOR *)GLOBAL_HubEnum.EnumBuffer;
        offset = 0;
        do {
            offset += endpoint->bLength;
            endpoint = (USB_ENDPOINT_DESCRIPTOR *)&GLOBAL_HubEnum.EnumBuffer[offset];
        } while (endpoint->bDescriptorType != 5);
        if (endpoint->wMaxPacketSize <= 4) {
            node->InterruptEndpointMaxPacket = (UCHAR)endpoint->wMaxPacketSize;
        } else {
            node->InterruptEndpointMaxPacket = 4;
        }
        node->InterruptEndpointAddress = endpoint->bEndpointAddress;
        Urb->Header.Length = 0x20;
        Urb->Header.Function = 2;
        Urb->Header.CompleteProc = NULL;
        Urb->OpenEndpoint.EndpointAddress = endpoint->bEndpointAddress;
        Urb->OpenEndpoint.EndpointType = endpoint->bmAttributes & 3;
        Urb->OpenEndpoint.Interval = 0x10;
        Urb->OpenEndpoint.MaxPacketSize = node->InterruptEndpointMaxPacket;
        if (HubDevice->SubmitRequest(Urb) < 0) {
            USBHUB_RemoveHubStage2(Urb, HubDevice);
        } else {
            node->InterruptEndpointHandle = Urb->OpenEndpoint.EndpointHandle;
            Urb->Header.Length = 0x30;
            Urb->Header.Function = 0x40;
            Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_EnumHubStage2;
            Urb->Header.CompleteContext = HubDevice;
            Urb->ControlTransfer.EndpointHandle = NULL;
            Urb->ControlTransfer.TransferBuffer = NULL;
            Urb->ControlTransfer.TransferBufferLength = 0;
            Urb->ControlTransfer.TransferDirection = 0;
            Urb->ControlTransfer.ShortTransferOK = 0;
            Urb->ControlTransfer.InterruptDelay = 0;
            Urb->ControlTransfer.SetupPacket.bmRequestType = 0;
            Urb->ControlTransfer.SetupPacket.bRequest = 9;
            Urb->ControlTransfer.SetupPacket.wValue = 1;
            Urb->ControlTransfer.SetupPacket.wIndex = 0;
            Urb->ControlTransfer.SetupPacket.wLength = 0;
            USBHUB_SetEnumWatchdog(0);
            HubDevice->SubmitRequest(Urb);
        }
    }
}


// Address: 0x001C1FD2
// Status: matching
void __stdcall USBHUB_EnumHubStage2(URB *Urb, IUsbDevice *HubDevice)
{
    KeCancelTimer(&GLOBAL_HubEnum.WatchdogTimer);
    if (Urb->Header.Status < 0) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else {
        Urb->Header.Length = 0x30;
        Urb->Header.Function = 0x40;
        Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_EnumHubComplete;
        Urb->Header.CompleteContext = HubDevice;
        Urb->ControlTransfer.EndpointHandle = NULL;
        Urb->ControlTransfer.TransferBuffer = GLOBAL_HubEnum.EnumBuffer;
        Urb->ControlTransfer.TransferBufferLength = 8;
        Urb->ControlTransfer.TransferDirection = 2;
        Urb->ControlTransfer.ShortTransferOK = 1;
        Urb->ControlTransfer.InterruptDelay = 0;
        Urb->ControlTransfer.SetupPacket.bmRequestType = 0xA0;
        Urb->ControlTransfer.SetupPacket.bRequest = 6;
        Urb->ControlTransfer.SetupPacket.wValue = 0x2900;
        Urb->ControlTransfer.SetupPacket.wIndex = 0;
        Urb->ControlTransfer.SetupPacket.wLength = 8;
        USBHUB_SetEnumWatchdog(0);
        HubDevice->SubmitRequest(Urb);
    }
}

// Address: 0x001C1F3C
// Status: matching
void __stdcall USBHUB_EnumHubComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    KeCancelTimer(&GLOBAL_HubEnum.WatchdogTimer);
    if (Urb->Header.Status < 0) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else {
        node->PortCount = GLOBAL_HubEnum.EnumBuffer[2];
        if (node->PortCount > 7) {
            node->PortCount = 7;
        }
        HubDevice->AddComplete(0);
        node->PortProcessIndex = 1;
        node->Urb.Header.Length = 0x30;
        node->Urb.Header.Function = 0x40;
        node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_PoweringPorts;
        node->Urb.Header.CompleteContext = HubDevice;
        node->Urb.ControlTransfer.EndpointHandle = NULL;
        node->Urb.ControlTransfer.TransferBuffer = NULL;
        node->Urb.ControlTransfer.TransferBufferLength = 0;
        node->Urb.ControlTransfer.TransferDirection = 0;
        node->Urb.ControlTransfer.ShortTransferOK = 0;
        node->Urb.ControlTransfer.InterruptDelay = 0;
        node->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x23;
        node->Urb.ControlTransfer.SetupPacket.bRequest = 3;
        node->Urb.ControlTransfer.SetupPacket.wValue = 8;
        node->Urb.ControlTransfer.SetupPacket.wIndex = 1;
        node->Urb.ControlTransfer.SetupPacket.wLength = 0;
        HubDevice->SubmitRequest(&node->Urb);
    }
}

// Address: 0x001C1D58
// Status: matching
void __stdcall USBHUB_PoweringPorts(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->PortProcessIndex == node->PortCount) {
        node->PortProcessIndex = 0;
        node->Urb.ControlTransfer.InterruptDelay = 0;
        node->Urb.ControlTransfer.EndpointHandle = node->InterruptEndpointHandle;
        node->Urb.ControlTransfer.TransferBuffer = node->RequestBuffer;
        node->Urb.Header.Length = 0x28;
        node->Urb.Header.Function = 0x41;
        node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_ChangeNotifyComplete;
        node->Urb.Header.CompleteContext = HubDevice;
        node->Urb.ControlTransfer.TransferBufferLength = node->InterruptEndpointMaxPacket;
        node->Urb.ControlTransfer.TransferDirection = 2;
        node->Urb.ControlTransfer.ShortTransferOK = 1;
    } else {
        node->PortProcessIndex++;
        Urb->ControlTransfer.SetupPacket.wIndex = node->PortProcessIndex;
    }
    HubDevice->SubmitRequest(&node->Urb);
}

// Address: 0x001C1BF1
// Status: matching
void __stdcall USBHUB_ChangeNotifyComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->RemovePending) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else if (Urb->Header.Status >= 0) {
        UCHAR bits;

        node->ErrorCount = 0;
        bits = 1 << (node->PortCount + 1);
        node->PortStatusChangeBitmap = (UCHAR)(bits - 1) & node->RequestBuffer[0];
        USBHUB_PortStatusChange1(HubDevice);
    } else {
        node->ErrorCount++;
        if (node->ErrorCount > 3) {
            node->NotResponding = TRUE;
            HubDevice->DeviceNotResponding();
        } else {
            Urb->Header.Length = 0x30;
            Urb->Header.Function = 0x40;
            Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_ClearInterruptStallComplete;
            Urb->Header.CompleteContext = HubDevice;
            Urb->ControlTransfer.EndpointHandle = NULL;
            Urb->ControlTransfer.TransferBuffer = NULL;
            Urb->ControlTransfer.TransferBufferLength = 0;
            Urb->ControlTransfer.TransferDirection = 0;
            Urb->ControlTransfer.ShortTransferOK = 0;
            Urb->ControlTransfer.InterruptDelay = 0;
            Urb->ControlTransfer.SetupPacket.bmRequestType = 2;
            Urb->ControlTransfer.SetupPacket.bRequest = 1;
            Urb->ControlTransfer.SetupPacket.wValue = 0;
            Urb->ControlTransfer.SetupPacket.wIndex = node->InterruptEndpointAddress;
            Urb->ControlTransfer.SetupPacket.wLength = 0;
            HubDevice->SubmitRequest(Urb);
        }
    }
}

// Address: 0x001C1A5A
// Status: matching
void __stdcall USBHUB_ClearInterruptStallComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->RemovePending) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else if (Urb->Header.Status < 0) {
        node->NotResponding = TRUE;
        HubDevice->DeviceNotResponding();
    } else {
        Urb->Header.CompleteProc = NULL;
        Urb->Header.Length = 0x18;
        Urb->Header.Function = 5;
        Urb->GetSetEndpointState.EndpointHandle = node->InterruptEndpointHandle;
        Urb->GetSetEndpointState.EndpointState = 4;
        HubDevice->SubmitRequest(Urb);
        Urb->Header.Length = 0x28;
        Urb->Header.Function = 0x41;
        Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_ChangeNotifyComplete;
        Urb->Header.CompleteContext = HubDevice;
        Urb->ControlTransfer.EndpointHandle = node->InterruptEndpointHandle;
        Urb->ControlTransfer.TransferBuffer = node->RequestBuffer;
        Urb->ControlTransfer.TransferBufferLength = node->InterruptEndpointMaxPacket;
        Urb->ControlTransfer.TransferDirection = 2;
        Urb->ControlTransfer.ShortTransferOK = 1;
        Urb->ControlTransfer.InterruptDelay = 0;
        HubDevice->SubmitRequest(Urb);
    }
}

// Address: 0x001C1AEB
// Status: matching
void __stdcall USBHUB_PortStatusChange2(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->RemovePending) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else if (Urb->Header.Status >= 0) {
        node->ErrorCount = 0;
        USBHUB_PortProcessChange(HubDevice);
    } else {
        node->ErrorCount++;
        if (node->ErrorCount > 3) {
            node->NotResponding = TRUE;
            HubDevice->DeviceNotResponding();
        } else {
            Urb->ControlTransfer.TransferBufferLength = 4;
            HubDevice->SubmitRequest(Urb);
        }
    }
}

// Address: 0x001C1DC3
// Status: matching
// First of the routines that work through the status changes of a hub and its ports, one at a
// time: picks the next changed element and asks for its status, or for change notification again
// when none is left.
void __stdcall USBHUB_PortStatusChange1(IUsbDevice *HubDevice)
{
    PUSBHUB_DEVICE_NODE hubNode = (PUSBHUB_DEVICE_NODE)HubDevice->GetExtension();
    UCHAR mask = 1;

    //
    //  Find the the first bit set in
    //  PortStatusChangeBitmap, note bit 0 means the hub status
    //  has changed.  This is why there are portcount + 1, valid bits.
    //
    for(
        hubNode->PortProcessIndex=0;
        hubNode->PortProcessIndex <= hubNode->PortCount;
        hubNode->PortProcessIndex++, mask <<= 1
    )
    {
        if(hubNode->PortStatusChangeBitmap & mask)
        {
            //
            //  Clear the bit and break.
            //
            hubNode->PortStatusChangeBitmap &= ~mask;
            break;
        }
    }

    //
    //  1) No more changes: ask for change notification again
    //
    if(hubNode->PortProcessIndex > hubNode->PortCount)
    {
        USB_BUILD_BULK_OR_INTERRUPT_TRANSFER(
                (PURB_BULK_OR_INTERRUPT_TRANSFER)&hubNode->Urb,
                hubNode->InterruptEndpointHandle,
                hubNode->RequestBuffer,
                hubNode->InterruptEndpointMaxPacket,
                USB_TRANSFER_DIRECTION_IN,
                (PURB_COMPLETE_PROC)USBHUB_ChangeNotifyComplete,
                (PVOID)HubDevice,
                TRUE
                );
    }
    //
    //  2) Hub status changed
    //
    else if(0==hubNode->PortProcessIndex)
    {
        USB_BUILD_CONTROL_TRANSFER(
            (PURB_CONTROL_TRANSFER)&hubNode->Urb,
            NULL,
            hubNode->RequestBuffer,
            4,
            USB_TRANSFER_DIRECTION_IN,
            (PURB_COMPLETE_PROC)USBHUB_HubStatusChange,
            (PVOID)HubDevice,
            FALSE,
            USB_DEVICE_TO_HOST | USB_CLASS_COMMAND | USB_COMMAND_TO_DEVICE,
            USB_REQUEST_GET_STATUS,
            0,
            0,
            4
            );
    }
    //
    //  3) Port status changed
    //
    else
    {
        USB_BUILD_CONTROL_TRANSFER(
            (PURB_CONTROL_TRANSFER)&hubNode->Urb,
            NULL,
            hubNode->RequestBuffer,
            4,
            USB_TRANSFER_DIRECTION_IN,
            (PURB_COMPLETE_PROC)USBHUB_PortStatusChange2,
            (PVOID)HubDevice,
            FALSE,
            USB_DEVICE_TO_HOST | USB_CLASS_COMMAND | USB_COMMAND_TO_OTHER,
            USB_REQUEST_GET_STATUS,
            0,
            hubNode->PortProcessIndex,
            4
            );
    }

    //
    //  Submit the request that we have built
    //
    HubDevice->SubmitRequest(&hubNode->Urb);
}

// Address: 0x001C1C98
// Status: matching
void __stdcall USBHUB_HubStatusChange(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->RemovePending) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else if (Urb->Header.Status < 0) {
        node->ErrorCount++;
        if (node->ErrorCount > 3) {
            node->NotResponding = TRUE;
            HubDevice->DeviceNotResponding();
        } else {
            Urb->ControlTransfer.TransferBufferLength = 4;
            HubDevice->SubmitRequest(Urb);
        }
    } else {
        USHORT change = node->PortStatus.StatusChange;
        USHORT feature;

        node->ErrorCount = 0;
        if (change & 1) {
            feature = 0;
            node->PortStatus.StatusChange &= ~1;
        } else if (change & 2) {
            feature = 1;
            node->PortStatus.StatusChange &= ~2;
        } else {
            USBHUB_PortStatusChange1(HubDevice);
            return;
        }
        node->Urb.Header.Length = 0x30;
        node->Urb.Header.Function = 0x40;
        node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_ClearHubFeatureComplete;
        node->Urb.Header.CompleteContext = HubDevice;
        node->Urb.ControlTransfer.EndpointHandle = NULL;
        node->Urb.ControlTransfer.TransferBuffer = NULL;
        node->Urb.ControlTransfer.TransferBufferLength = 0;
        node->Urb.ControlTransfer.TransferDirection = 0;
        node->Urb.ControlTransfer.ShortTransferOK = 0;
        node->Urb.ControlTransfer.InterruptDelay = 0;
        node->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x20;
        node->Urb.ControlTransfer.SetupPacket.bRequest = 1;
        node->Urb.ControlTransfer.SetupPacket.wValue = feature;
        node->Urb.ControlTransfer.SetupPacket.wIndex = 0;
        node->Urb.ControlTransfer.SetupPacket.wLength = 0;
        HubDevice->SubmitRequest(&node->Urb);
    }
}

// Address: 0x001C1B46
// Status: matching
void __stdcall USBHUB_ClearHubFeatureComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->RemovePending) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else if (Urb->Header.Status < 0) {
        node->ErrorCount++;
        if (node->ErrorCount > 3) {
            node->NotResponding = TRUE;
            HubDevice->DeviceNotResponding();
        } else {
            Urb->ControlTransfer.TransferBufferLength = 4;
            HubDevice->SubmitRequest(Urb);
        }
    } else {
        node->ErrorCount = 0;
        USBHUB_PortStatusChange1(HubDevice);
    }
}

// Address: 0x001C17D1
// Status: matching
void __stdcall USBHUB_PortProcessChange(IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();
    USHORT change = node->PortStatus.StatusChange;
    USHORT feature;

    if (change & 0x10) {
        if (GLOBAL_HubEnum.WatchdogReason == 1 && GLOBAL_HubEnum.ResetContext != NULL) {
            LONG resetStatus = 0;
            PVOID context;

            KeCancelTimer(&GLOBAL_HubEnum.WatchdogTimer);
            if ((node->PortStatus.Status & 2) && !(node->PortStatus.Status & 0x10)) {
                if (node->PortStatus.Status & 0x200) {
                    resetStatus = 0x1000000;
                }
            } else {
                resetStatus = (LONG)0x80000600;
            }
            context = GLOBAL_HubEnum.ResetContext;
            GLOBAL_HubEnum.ResetContext = NULL;
            HubDevice->ResetComplete(resetStatus, context);
        }
        node->PortStatus.StatusChange &= ~0x10;
        feature = 0x14;
    } else if (change & 1) {
        UCHAR port = node->PortProcessIndex;
        UCHAR mask = (UCHAR)(1 << (port - 1));

        if (node->PortStatus.Status & 1) {
            if (node->PortConnectedBitmap & mask) {
                HubDevice->DeviceDisconnected(port);
            }
            USBHUB_RelatchPortSpeed(HubDevice);
            return;
        }
        if (mask & node->PortConnectedBitmap) {
            node->PortConnectedBitmap &= ~mask;
            HubDevice->DeviceDisconnected(port);
        }
        node->PortStatus.StatusChange &= ~1;
        feature = 0x10;
    } else if (change & 2) {
        node->PortStatus.StatusChange &= ~2;
        feature = 0x11;
    } else if (change & 4) {
        node->PortStatus.StatusChange &= ~4;
        feature = 0x12;
    } else if (change & 8) {
        node->PortStatus.StatusChange &= ~8;
        feature = 0x13;
    } else {
        node->PortStatus.StatusChange = 0;
        USBHUB_ClearPortFeatureComplete(&node->Urb, HubDevice);
        return;
    }
    node->Urb.Header.Length = 0x30;
    node->Urb.Header.Function = 0x40;
    node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_ClearPortFeatureComplete;
    node->Urb.Header.CompleteContext = HubDevice;
    node->Urb.ControlTransfer.EndpointHandle = NULL;
    node->Urb.ControlTransfer.TransferBuffer = NULL;
    node->Urb.ControlTransfer.TransferBufferLength = 0;
    node->Urb.ControlTransfer.TransferDirection = 0;
    node->Urb.ControlTransfer.ShortTransferOK = 0;
    node->Urb.ControlTransfer.InterruptDelay = 0;
    node->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x23;
    node->Urb.ControlTransfer.SetupPacket.bRequest = 1;
    node->Urb.ControlTransfer.SetupPacket.wValue = feature;
    node->Urb.ControlTransfer.SetupPacket.wIndex = node->PortProcessIndex;
    node->Urb.ControlTransfer.SetupPacket.wLength = 0;
    HubDevice->SubmitRequest(&node->Urb);
}

// Address: 0x001C1E8C
// Status: matching
void __stdcall USBHUB_ClearPortFeatureComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    if (node->RemovePending) {
        USBHUB_RemoveHubStage1(HubDevice);
    } else if (node->PortStatus.StatusChange != 0) {
        USBHUB_PortProcessChange(HubDevice);
    } else {
        USBHUB_PortStatusChange1(HubDevice);
    }
}

// Address: 0x001C1BA1
// Status: matching
extern "C" void __stdcall USBHUB_RemoveDevice(IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();
    ULONG mask;
    UCHAR portIndex;

    node->RemovePending = TRUE;
    mask = 1;
    portIndex = 1;
    do {
        if (node->PortConnectedBitmap & mask) {
            HubDevice->DeviceDisconnected(portIndex);
            node->PortConnectedBitmap &= ~mask;
        }
        mask <<= 1;
        portIndex++;
    } while (portIndex <= node->PortCount);
    if (node->NotResponding) {
        USBHUB_RemoveHubStage1(HubDevice);
    }
}

// Address: 0x001C1A28
// Status: matching
void __stdcall USBHUB_RemoveHubStage1(IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    node->Urb.Header.Length = 0x1C;
    node->Urb.Header.Function = 0x43;
    node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_RemoveHubStage2;
    node->Urb.Header.CompleteContext = HubDevice;
    node->Urb.CloseEndpoint.EndpointHandle = node->InterruptEndpointHandle;
    HubDevice->SubmitRequest(&node->Urb);
}

// Address: 0x001C191F
// Status: matching
void __stdcall USBHUB_RemoveHubStage2(URB *Urb, IUsbDevice *HubDevice)
{
    Urb->Header.Length = 0x1C;
    Urb->Header.Function = 0xC3;
    Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_RemoveHubComplete;
    Urb->Header.CompleteContext = HubDevice;
    HubDevice->SubmitRequest(Urb);
}

// Address: 0x001C16E5
// Status: matching
void __stdcall USBHUB_RemoveHubComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();

    HubDevice->SetExtension(NULL);
    node->InUse = FALSE;
    GLOBAL_HubInfo.NodesInUse--;
    if (node->RemovePending) {
        HubDevice->RemoveComplete();
    } else {
        HubDevice->AddComplete((LONG)0x80000100);
    }
}

// Address: 0x001C1941
// Status: matching
void __stdcall USBHUB_DisableResetPort(IUsbDevice *HubDevice, UCHAR PortNumber, PVOID Context, UCHAR Disable)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();
    UCHAR request = 3;
    USHORT feature = 4;
    ULONG reason = 1;
    void (__stdcall *proc)(URB *, IUsbDevice *) = USBHUB_ResetComplete;

    if (node == NULL || node->PortCount < PortNumber) {
        HubDevice->ResetComplete((LONG)0x80000300, Context);
        return;
    }
    GLOBAL_HubEnum.ResetContext = Context;
    if (Disable) {
        feature = request = 1;
        proc = USBHUB_DisableComplete;
        reason = 2;
    }
    GLOBAL_HubEnum.ResetUrb.Header.Length = 0x30;
    GLOBAL_HubEnum.ResetUrb.Header.Function = 0x40;
    GLOBAL_HubEnum.ResetUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))proc;
    GLOBAL_HubEnum.ResetUrb.Header.CompleteContext = HubDevice;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.EndpointHandle = NULL;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.TransferBuffer = NULL;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.TransferBufferLength = 0;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.TransferDirection = 0;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.ShortTransferOK = 0;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.InterruptDelay = 0;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.SetupPacket.bmRequestType = 0x23;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.SetupPacket.bRequest = request;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.SetupPacket.wValue = feature;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.SetupPacket.wIndex = PortNumber;
    GLOBAL_HubEnum.ResetUrb.ControlTransfer.SetupPacket.wLength = 0;
    USBHUB_SetEnumWatchdog(reason);
    HubDevice->SubmitRequest(&GLOBAL_HubEnum.ResetUrb);
}

// Address: 0x001C1724
// Status: matching
void __stdcall USBHUB_ResetComplete(URB *Urb, IUsbDevice *HubDevice)
{
    if (Urb->Header.Status < 0) {
        KeCancelTimer(&GLOBAL_HubEnum.WatchdogTimer);
        HubDevice->ResetComplete(Urb->Header.Status, GLOBAL_HubEnum.ResetContext);
    }
}

// Address: 0x001C1750
// Status: matching
void __stdcall USBHUB_DisableComplete(URB *Urb, IUsbDevice *HubDevice)
{
    KeCancelTimer(&GLOBAL_HubEnum.WatchdogTimer);
    HubDevice->DisableComplete(Urb->Header.Status, GLOBAL_HubEnum.ResetContext);
}

// Address: 0x001C1774
// Status: matching
void __stdcall USBHUB_RelatchPortSpeed(IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();
    USHORT port = node->PortProcessIndex;

    node->Urb.Header.Length = 0x30;
    node->Urb.Header.Function = 0x40;
    node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_RelatchPortSpeedComplete;
    node->Urb.Header.CompleteContext = HubDevice;
    node->Urb.ControlTransfer.EndpointHandle = NULL;
    node->Urb.ControlTransfer.TransferBuffer = NULL;
    node->Urb.ControlTransfer.TransferBufferLength = 0;
    node->Urb.ControlTransfer.TransferDirection = 0;
    node->Urb.ControlTransfer.ShortTransferOK = 0;
    node->Urb.ControlTransfer.InterruptDelay = 0;
    node->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x23;
    node->Urb.ControlTransfer.SetupPacket.bRequest = 1;
    node->Urb.ControlTransfer.SetupPacket.wValue = 1;
    node->Urb.ControlTransfer.SetupPacket.wIndex = port;
    node->Urb.ControlTransfer.SetupPacket.wLength = 0;
    HubDevice->SubmitRequest(&node->Urb);
}

// Address: 0x001C1EBC
// Status: matching
// The relatch reset finished: report the device on the port, mark the port
// connected and acknowledge C_PORT_RESET (feature 0x10). The port mask is computed
// from node->PortProcessIndex before the call, and the URB is filled in the same
// field order as USBHUB_PortProcessChange.
void __stdcall USBHUB_RelatchPortSpeedComplete(URB *Urb, IUsbDevice *HubDevice)
{
    USBHUB_DEVICE_NODE *node = (USBHUB_DEVICE_NODE *)HubDevice->GetExtension();
    ULONG port;
    UCHAR mask;

    node->PortStatus.StatusChange &= ~1;
    port = node->PortProcessIndex;
    mask = 1 << (node->PortProcessIndex - 1);
    HubDevice->DeviceConnected(port, 5);
    node->PortConnectedBitmap |= mask;
    node->Urb.Header.Length = 0x30;
    node->Urb.Header.Function = 0x40;
    node->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBHUB_ClearPortFeatureComplete;
    node->Urb.Header.CompleteContext = HubDevice;
    node->Urb.ControlTransfer.EndpointHandle = NULL;
    node->Urb.ControlTransfer.TransferBuffer = NULL;
    node->Urb.ControlTransfer.TransferBufferLength = 0;
    node->Urb.ControlTransfer.TransferDirection = 0;
    node->Urb.ControlTransfer.ShortTransferOK = 0;
    node->Urb.ControlTransfer.InterruptDelay = 0;
    node->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x23;
    node->Urb.ControlTransfer.SetupPacket.bRequest = 1;
    node->Urb.ControlTransfer.SetupPacket.wValue = 0x10;
    node->Urb.ControlTransfer.SetupPacket.wIndex = node->PortProcessIndex;
    node->Urb.ControlTransfer.SetupPacket.wLength = 0;
    HubDevice->SubmitRequest(&node->Urb);
}



