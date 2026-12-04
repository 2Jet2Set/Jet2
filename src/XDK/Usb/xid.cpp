// CompileFlags: /O1giy /Ob1 /Gz /Gy
/* xapilib xid.c: Xbox input device class driver (device nodes, open device handles,
   endpoint open and close, report processing). Hand decompiled from the 4134 XBE;
   names, layouts and signatures from the XDK 4361 debug library, adjusted to 4134:
   the type of a node or handle is a byte index into XID_TypeTable, and a node is 18
   bytes. Built with /Ob1: the handle allocator of xid.h and the watchdog's clear are
   expanded. usbdev's USBD_SubmitSynchronousRequestComplete folds into XID_SyncComplete. */
#include "segments.h"
#include "xid.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) KIRQL __stdcall KeRaiseIrqlToDpcLevel(void);
__declspec(dllimport) void __fastcall KfLowerIrql(KIRQL NewIrql);
__declspec(dllimport) BOOLEAN __stdcall KeSetTimer(KTIMER *Timer, LARGE_INTEGER DueTime, KDPC *Dpc);
__declspec(dllimport) LONG __stdcall KeSetEvent(KEVENT *Event, LONG Increment, BOOLEAN Wait);
__declspec(dllimport) LONG __stdcall KeWaitForSingleObject(PVOID Object, ULONG WaitReason, ULONG WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Timeout);
__declspec(dllimport) LONG __fastcall ObfDereferenceObject(PVOID Object);
__declspec(dllimport) BOOLEAN __stdcall KeCancelTimer(KTIMER *Timer);
__declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);
__declspec(dllimport) LONG __stdcall ObReferenceObjectByHandle(PVOID Handle, struct _OBJECT_TYPE *ObjectType, PVOID *Object);
struct _OBJECT_TYPE;
__declspec(dllimport) extern struct _OBJECT_TYPE ExEventObjectType;
void *__cdecl memcpy(void *, const void *, unsigned int);
void *__cdecl memset(void *, int, unsigned int);
void __stdcall XAutoPowerDownResetTimer(void);
}
#pragma intrinsic(memcpy, memset)

void __stdcall XID_SyncComplete(URB *Urb, KEVENT *SyncEvent);
void __stdcall XID_NewInterruptData(URB *Urb, XID_OPEN_DEVICE *OpenDevice);
void __stdcall XID_OutputComplete(URB *Urb, XINPUT_FEEDBACK_INTERNAL *OutputReport);
void __stdcall XID_EnumKeyboard(URB *Urb, XID_DEVICE_NODE *XidNode);
void __stdcall XID_EnumStage1(URB *Urb, XID_DEVICE_NODE *XidNode);
void __stdcall XID_ClearInputStallComplete(URB *Urb, XID_OPEN_DEVICE *OpenDevice);
void __stdcall XID_ClearOutputStallComplete(URB *Urb, XINPUT_FEEDBACK_INTERNAL *OutputReport);
void __stdcall XID_RegisterKeyboard(URB *Urb, XID_DEVICE_NODE *XidNode);
void __stdcall XID_EnumLegacy1(URB *Urb, XID_DEVICE_NODE *XidNode);
void __fastcall XID_fOutputComplete1(URB *Urb, XINPUT_FEEDBACK_INTERNAL *OutputReport);
void __fastcall XID_fRemoveDeviceComplete(XID_DEVICE_NODE *XidNode);
XID_DEVICE_NODE *__fastcall XID_fFindNode(UCHAR TypeIndex, ULONG Port);
LONG __fastcall XID_fOpenEndpoints(XID_OPEN_DEVICE *OpenDevice, XINPUT_POLLING_PARAMETERS *PollingParameters);
void __fastcall XID_fCloseDevice(XID_OPEN_DEVICE *OpenDevice);
void __fastcall XID_fCloseEndpoints(XID_OPEN_DEVICE *OpenDevice);
void __stdcall XID_CloseEndpointStateMachine(URB_CLOSE_ENDPOINT *CloseUrb, XID_OPEN_DEVICE *OpenDevice);

extern "C" {
__declspec(dllimport) PVOID __stdcall ExAllocatePool(ULONG NumberOfBytes);
__declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, ULONG Type);
}

extern USB_RESOURCE_REQUIREMENTS XID_gResourceRequirements;

extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;
extern "C" XPP_DEVICE_TYPE g_DeviceType_Keyboard;
extern "C" XPP_DEVICE_TYPE g_DeviceType_IRDongle;

void __fastcall XID_ProcessGamepadData(XID_OPEN_DEVICE *OpenDevice);
void __fastcall XID_ProcessNewKeyboardData(XID_OPEN_DEVICE *OpenDevice);
void __fastcall XID_ProcessIRRemoteData(XID_OPEN_DEVICE *OpenDevice);
extern "C" void __stdcall XID_AddDevice(IUsbDevice *Device);
extern "C" void __stdcall XID_RemoveDevice(IUsbDevice *Device);
extern "C" void __stdcall XID_Init(IUsbInit *UsbInit);

#pragma data_seg(".XPP$Data")
// Address: 0x001BC85C
XID_KEYBOARD_SERVICES * XID_pKeyboardServices = NULL;

// Address: 0x001BC860
extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE = { { 0, 0, 0 } };

// Address: 0x001BC86C
extern "C" XPP_DEVICE_TYPE g_DeviceType_Keyboard = { { 0, 0, 0 } };

// Address: 0x001BC878
extern "C" XPP_DEVICE_TYPE g_DeviceType_IRDongle = { { 0, 0, 0 } };

// Address: 0x001BC884
extern "C" XPP_DEVICE_TYPE *XID_Types[3] = { &XDEVICE_TYPE_GAMEPAD_TABLE, &g_DeviceType_Keyboard, &g_DeviceType_IRDongle };

// Address: 0x001BC890
extern "C" USB_CLASS_DRIVER_DESCRIPTION XID_Description = { 0xFFFF0382, XID_Init, XID_AddDevice, XID_RemoveDevice, 3, XID_Types };

// Address: 0x001BC8A8
extern "C" USB_CLASS_DRIVER_DESCRIPTION XID_1Description = { 0xFFFF5882, XID_Init, XID_AddDevice, XID_RemoveDevice, 3, XID_Types };

// Address: 0x001BC8C0
USB_RESOURCE_REQUIREMENTS XID_gResourceRequirements = { 0, 0, 0, 1, 0, 2, 0xa, 0, 0, 0 };

// Address: 0x001BC8CC
int g_xidInitialized = 0;

#pragma data_seg(".XPP$ClassXID")
// Address: 0x001BC7CC
extern "C" USB_CLASS_DRIVER_DESCRIPTION *XID_DescriptionPointer = &XID_Description;

// Address: 0x001BC7D0
extern "C" USB_CLASS_DRIVER_DESCRIPTION *XID_1DescriptionPointer = &XID_1Description;
#pragma data_seg()

#pragma code_seg(".XPPCINIT")

// Class driver initialization (once): sizes the pool of open device handles from
// the application's preallocation counts (capped by the four device nodes), links
// the handles into the free list, clears the nodes, registers the USB resources
// and initializes the enumeration watchdog timer.
// Address: 0x001BCAA3
// Status: matching
// The free list is built by pushing each handle onto XID_Globals.DeviceHandles (the
// compiler keeps the head in ecx inside the loop); the application's counts are
// summed as they are stored, the default counts in the other order.
extern "C" void __stdcall XID_Init(IUsbInit *UsbInit)
{
    ULONG handleCount;
    XID_OPEN_DEVICE *handle;
    ULONG index;
    ULONG node;

    if (g_xidInitialized == 0) {
        g_xidInitialized = 1;
        XID_Globals.DeviceNodeCount = 4;
        if (!UsbInit->UseDefaultCount()) {
            handleCount = XID_TypeTable[0].bRemainingHandles = (UCHAR)UsbInit->GetMaxDeviceTypeCount(&XDEVICE_TYPE_GAMEPAD_TABLE);
            handleCount += XID_TypeTable[1].bRemainingHandles = (UCHAR)UsbInit->GetMaxDeviceTypeCount(&g_DeviceType_Keyboard);
            handleCount += XID_TypeTable[2].bRemainingHandles = (UCHAR)UsbInit->GetMaxDeviceTypeCount(&g_DeviceType_IRDongle);
        } else {
            handleCount = XID_TypeTable[2].bRemainingHandles + XID_TypeTable[1].bRemainingHandles + XID_TypeTable[0].bRemainingHandles;
        }
        if (handleCount > XID_Globals.DeviceNodeCount) {
            handleCount = XID_Globals.DeviceNodeCount;
        }
        handle = (XID_OPEN_DEVICE *)ExAllocatePool(handleCount * sizeof(XID_OPEN_DEVICE) + XID_Globals.DeviceNodeCount * sizeof(XID_DEVICE_NODE));
        XID_Globals.DeviceHandles = NULL;
        for (index = 0; index < handleCount; index++) {
            handle->NextOpenDevice = XID_Globals.DeviceHandles;
            XID_Globals.DeviceHandles = handle;
            handle++;
        }
        XID_Globals.DeviceNodeInUseCount = 0;
        XID_Globals.DeviceNodes = (XID_DEVICE_NODE *)handle;
        for (node = 0; node < XID_Globals.DeviceNodeCount; node++) {
            XID_Globals.DeviceNodes[node].InUse = 0;
        }
        XID_gResourceRequirements.MaxDevices = (UCHAR)handleCount;
        UsbInit->RegisterResources(&XID_gResourceRequirements);
        KeInitializeTimerEx(&XID_Globals.EnumWatchdogTimer, 0);
    }
}
#pragma code_seg(".XPPCODE")

// Address: 0x001BDAE1
// Status: matching
__inline void XID_SetEnumWatchdog(void)
{
    LARGE_INTEGER timeout;

    timeout.QuadPart = -50000000;
    KeSetTimer(&XID_Globals.EnumWatchdogTimer, timeout, &XID_Globals.EnumWatchdogTimerDpc);
}

__inline void XID_ClearEnumWatchdog(void)
{
    KeCancelTimer(&XID_Globals.EnumWatchdogTimer);
}

// Address: 0x001BDAFC
// Status: matching
void __stdcall XID_WatchdogTimerProc(KDPC *Dpc, PVOID pvDevice, PVOID SystemArgument1, PVOID SystemArgument2)
{
    ((IUsbDevice *)pvDevice)->CancelRequest(&XID_Globals.EnumUrb);
}

// Address: 0x001BDB0D
// Status: matching
void __fastcall XID_fRemoveDeviceComplete(XID_DEVICE_NODE *XidNode)
{
    XidNode->Device->SetExtension(NULL);
    XidNode->Device->RemoveComplete();
    XidNode->Device = NULL;
    XidNode->InUse = 0;
    XID_Globals.DeviceNodeInUseCount--;
}

// Address: 0x001BDB30
// Status: matching
XID_DEVICE_NODE *__fastcall XID_fFindNode(UCHAR TypeIndex, ULONG Port)
{
    XID_DEVICE_NODE *xidNode = NULL;
    UCHAR index;

    for (index = 0; index < XID_Globals.DeviceNodeCount; index++) {
        if (XID_Globals.DeviceNodes[index].InUse && XID_Globals.DeviceNodes[index].Device->GetPort() == Port
            && XID_Globals.DeviceNodes[index].TypeIndex == TypeIndex && XID_Globals.DeviceNodes[index].Ready
            && !XID_Globals.DeviceNodes[index].PendingRemove) {
            xidNode = &XID_Globals.DeviceNodes[index];
        }
    }
    return xidNode;
}

// Address: 0x001BDB9E
// Status: matching
LONG __fastcall XID_fOpenEndpoints(XID_OPEN_DEVICE *OpenDevice, XINPUT_POLLING_PARAMETERS *PollingParameters)
{
    XID_DEVICE_NODE *xidNode = OpenDevice->XidNode;
    LONG status;

    OpenDevice->Urb.Header.CompleteProc = NULL;
    OpenDevice->Urb.Header.Length = 0x20;
    OpenDevice->Urb.Header.Function = 0x82;
    status = xidNode->Device->SubmitRequest(&OpenDevice->Urb);
    if (status < 0) {
        return status;
    }
    OpenDevice->ControlEndpointOpen = 1;
    OpenDevice->Urb.Header.CompleteProc = NULL;
    OpenDevice->Urb.Header.Length = 0x20;
    OpenDevice->Urb.Header.Function = 2;
    OpenDevice->Urb.OpenEndpoint.EndpointAddress = xidNode->EndpointAddressIn;
    OpenDevice->Urb.OpenEndpoint.EndpointType = 3;
    OpenDevice->Urb.OpenEndpoint.Interval = PollingParameters->bInputInterval;
    OpenDevice->Urb.OpenEndpoint.MaxPacketSize = 0x20;
    status = xidNode->Device->SubmitRequest(&OpenDevice->Urb);
    if (status < 0) {
        return status;
    }
    OpenDevice->InterruptInEndpointHandle = OpenDevice->Urb.OpenEndpoint.EndpointHandle;
    if (PollingParameters->fInterruptOut && xidNode->EndpointAddressOut != 0) {
        OpenDevice->Urb.Header.CompleteProc = NULL;
        OpenDevice->Urb.Header.Length = 0x20;
        OpenDevice->Urb.Header.Function = 2;
        OpenDevice->Urb.OpenEndpoint.EndpointAddress = xidNode->EndpointAddressOut;
        OpenDevice->Urb.OpenEndpoint.EndpointType = 3;
        OpenDevice->Urb.OpenEndpoint.Interval = PollingParameters->bOutputInterval;
        OpenDevice->Urb.OpenEndpoint.MaxPacketSize = 0x20;
        status = xidNode->Device->SubmitRequest(&OpenDevice->Urb);
        if (status < 0) {
            return status;
        }
        OpenDevice->InterruptOutEndpointHandle = OpenDevice->Urb.OpenEndpoint.EndpointHandle;
    }
    return status;
}

// Address: 0x001BE0B4
// Status: matching
extern "C" void __stdcall XID_RemoveDevice(IUsbDevice *Device)
{
    XID_DEVICE_NODE *xidNode = (XID_DEVICE_NODE *)Device->GetExtension();

    xidNode->PendingRemove = 1;
    if (xidNode->OpenDevice != NULL) {
        if (xidNode->TypeIndex == 1 && XID_pKeyboardServices != NULL) {
            XID_pKeyboardServices->pfnRemove(xidNode->OpenDevice);
        }
        XID_fCloseEndpoints(xidNode->OpenDevice);
    } else {
        XID_fRemoveDeviceComplete(xidNode);
    }
}

// Address: 0x001BE388
// Status: matching
void __stdcall XID_EnumStage1(URB *Urb, XID_DEVICE_NODE *XidNode)
{
    /* The XID descriptor (bType, bSubType, bMaxInputReportSize, bMaxOutputReportSize) follows the
       4 byte bLength/bDescriptorType/bcdXid header in the enumeration buffer. */
    XID_ClearEnumWatchdog();
    if (Urb->Header.Status < 0) {
        XID_EnumLegacy1(Urb, XidNode);
        return;
    }
    XidNode->TypeIndex = XID_Globals.EnumXidDescriptor[4] - 1;
    XidNode->SubType = XID_Globals.EnumXidDescriptor[5];
    XidNode->bMaxInputReportSize = XID_Globals.EnumXidDescriptor[6];
    XidNode->bMaxOutputReportSize = XID_Globals.EnumXidDescriptor[7];
    if (XidNode->TypeIndex < 3 && XID_Globals.EnumXidDescriptor[6] >= 2 && XID_Globals.EnumXidDescriptor[6] <= 0x20
        && XidNode->bMaxInputReportSize <= XidNode->MaxPacketIn
        && (XidNode->EndpointAddressOut == 0 || XidNode->bMaxOutputReportSize <= XidNode->MaxPacketOut)) {
        XidNode->Device->SetClassSpecificType(XidNode->TypeIndex);
        XidNode->Device->AddComplete(0);
        XidNode->Ready = TRUE;
    } else {
        XidNode->Device->SetExtension(NULL);
        XidNode->Device->AddComplete((LONG)0x80000400);
        XidNode->InUse = FALSE;
        XidNode->Device = NULL;
        XID_Globals.DeviceNodeInUseCount--;
    }
}

// Address: 0x001BE43B
// Status: matching
// Makes the open device for a node: takes a handle, opens the endpoints and reads the first report.
DWORD __fastcall XID_fOpenDevice(UCHAR XidType, ULONG Port, PXID_OPEN_DEVICE *OpenDevice, PXINPUT_POLLING_PARAMETERS PollingParameters)
{
    USBD_STATUS         status;
    PXID_OPEN_DEVICE    openDevice;
    PXID_DEVICE_NODE    xidNode;
    KIRQL               oldIrql;
    DWORD               errorCode = ERROR_SUCCESS;
    BOOL                partiallyOpen = FALSE;

    //
    // By default we want to return NULL.
    //
    *OpenDevice = NULL;

    //
    //  Must be done at high Irql
    //
    oldIrql = KeRaiseIrqlToDpcLevel();

    //
    //  Find the node
    //
    xidNode = XID_fFindNode(XidType, Port);
    if(!xidNode)
    {
        errorCode = ERROR_DEVICE_NOT_CONNECTED;
        goto exit_open_device;
    }

    //
    //  Make sure that it is not already open
    //
    if(xidNode->OpenDevice)
    {
        errorCode = ERROR_SHARING_VIOLATION;
        goto exit_open_device;
    }

    if(0==XID_TypeTable[XidType].bRemainingHandles)
    {
        errorCode = ERROR_OUTOFMEMORY;
        goto exit_open_device;
    }

    //
    //  Allocate memory for the device handle
    //
    XID_TypeTable[XidType].bRemainingHandles--;
    openDevice = XID_AllocateHandle();

    //
    //  Initialize the basic stuff
    //
    RtlZeroMemory(openDevice, sizeof(XID_OPEN_DEVICE));
    openDevice->XidNode = xidNode;
    openDevice->TypeIndex = XidType;
    openDevice->AutoPoll = PollingParameters->fAutoPoll;

    //
    //  Tie the xidNode to our handle.
    //
    xidNode->OpenDevice = openDevice;

    //
    //  Any failure after here, requires closing the device.
    //
    partiallyOpen = TRUE;

    //
    //  Open the endpoints
    //
    status = XID_fOpenEndpoints(openDevice, PollingParameters);

    //
    //  If the endpoints were successfully opened
    //  then setup the initial state.
    //
    if(USBD_SUCCESS(status))
    {
        //
        //  Initialize the Report and the Report for URB
        //  with the default values;
        //
        RtlCopyMemory(
            (PVOID)(openDevice->ReportForUrb+XID_REPORT_HEADER),
            XID_TypeTable[xidNode->TypeIndex].pInputReportInfoList[0].pDefaultValues,
            XID_TypeTable[xidNode->TypeIndex].pInputReportInfoList[0].bCurrentSize
            );
        RtlCopyMemory(
            (PVOID)openDevice->Report,
            (PVOID)(openDevice->ReportForUrb+XID_REPORT_HEADER),
            sizeof(openDevice->Report)
            );

        //
        //  Initialize an event for synchronization
        //
        KEVENT   event;
        KeInitializeEvent(&event, SynchronizationEvent, FALSE);

        //
        //  Build a control transfer
        //
        WORD wReportTypeAndId = 0x0100;
        ULONG ulBufferSize = xidNode->bMaxInputReportSize;
        USB_BUILD_CONTROL_TRANSFER(
            &openDevice->Urb.ControlTransfer,
            NULL, //Default endpoint
            openDevice->ReportForUrb,
            ulBufferSize,
            USB_TRANSFER_DIRECTION_IN,
            (PURB_COMPLETE_PROC)XID_SyncComplete, //do it synchronously
            &event,  //the context is the event.
            TRUE,
            (USB_DEVICE_TO_HOST | USB_CLASS_COMMAND | USB_COMMAND_TO_INTERFACE),
            XID_COMMAND_GET_REPORT,
            wReportTypeAndId, //Input report 0
            xidNode->InterfaceNumber,
            ulBufferSize
            );

        //
        //  Submit the request
        //
        xidNode->Device->SubmitRequest(&openDevice->Urb);

        //
        //  Lower IRQL, and wait for transfer to complete.
        //  Then restore Irql to DPC level
        //
        KeLowerIrql(oldIrql);
        KeWaitForSingleObject(&event, Executive, KernelMode, FALSE, NULL);
        oldIrql = KeRaiseIrqlToDpcLevel();

        //
        //  During the transfer the device may have been removed:
        //  totally gone, or still pending remove.
        //
        if(NULL == openDevice->XidNode || xidNode->PendingRemove)
        {
            errorCode = ERROR_DEVICE_NOT_CONNECTED;
            goto exit_open_device;
        }

        //
        //  Process the GET_REPORT results, if it succeeded
        //
        if(USBD_SUCCESS(openDevice->Urb.Header.Status))
        {
            XID_TypeTable[xidNode->TypeIndex].pfnProcessNewData(openDevice);
        }

        //
        // Notify keyboard services of new open device.
        //
        if((XID_DEVTYPE_KEYBOARD==openDevice->TypeIndex) && XID_pKeyboardServices)
        {
          XID_pKeyboardServices->pfnOpen(openDevice);
        }

        //
        //  Prepare the URB for the interrupt-in endpoint.
        //
        USB_BUILD_BULK_OR_INTERRUPT_TRANSFER(
            (PURB_BULK_OR_INTERRUPT_TRANSFER)&openDevice->Urb,
            openDevice->InterruptInEndpointHandle,
            openDevice->ReportForUrb,
            xidNode->bMaxInputReportSize,
            USB_TRANSFER_DIRECTION_IN,
            (PURB_COMPLETE_PROC)XID_NewInterruptData,
            (PVOID)openDevice,
            TRUE
            );

        //
        //  If autopoll is set, start polling
        //
        if(openDevice->AutoPoll)
        {
          xidNode->Device->SubmitRequest(&openDevice->Urb);
        }

        //
        //  If we are here, the device was successfully opened.
        //
        *OpenDevice = openDevice;
        partiallyOpen = FALSE;
    }  else
    {
        errorCode = IUsbDevice::Win32FromUsbdStatus(status);
    }

exit_open_device:

    //
    //  Done with synchronization
    //
    KeLowerIrql(oldIrql);

    //
    //  Partially opened devices
    //  should be closed.
    //
    if(partiallyOpen)
    {
        XID_fCloseDevice(openDevice);
    }
    return errorCode;
}

// Address: 0x002647B0
XID_GLOBALS XID_Globals;

// Address: 0x001BE0F3
// Status: matching
void __fastcall XID_fCloseDevice(XID_OPEN_DEVICE *OpenDevice)
{
    KEVENT event;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    if (OpenDevice->XidNode != NULL) {
        if (OpenDevice->TypeIndex == 1 && XID_pKeyboardServices != NULL) {
            XID_pKeyboardServices->pfnClose(OpenDevice);
        }
        OpenDevice->ClosePending = 1;
        event.Header.WaitListHead.Blink = &event.Header.WaitListHead;
        event.Header.WaitListHead.Flink = &event.Header.WaitListHead;
        event.Header.Type = 0;
        event.Header.Size = 4;
        event.Header.SignalState = 0;
        OpenDevice->CloseEvent = &event;
        XID_fCloseEndpoints(OpenDevice);
        KfLowerIrql(oldIrql);
        KeWaitForSingleObject(&event, 0, 0, FALSE, NULL);
    } else {
        KfLowerIrql(oldIrql);
    }
    XID_TypeTable[OpenDevice->TypeIndex].bRemainingHandles++;
    XID_FreeHandle(OpenDevice);
}

// Address: 0x001BDF87
// Status: matching
void __fastcall XID_fCloseEndpoints(XID_OPEN_DEVICE *OpenDevice)
{
    if (!OpenDevice->EndpointsPendingClose) {
        OpenDevice->EndpointsPendingClose = 1;
        XID_CloseEndpointStateMachine(&OpenDevice->CloseUrb, OpenDevice);
    }
}

// Address: 0x001BDC49
// Status: matching
void __stdcall XID_CloseEndpointStateMachine(URB_CLOSE_ENDPOINT *CloseUrb, XID_OPEN_DEVICE *OpenDevice)
{
    XID_DEVICE_NODE *xidNode = OpenDevice->XidNode;
    IUsbDevice *device = xidNode->Device;

    if (OpenDevice->ControlEndpointOpen) {
        CloseUrb->Hdr.Length = sizeof(URB_CLOSE_ENDPOINT);
        CloseUrb->Hdr.Function = 0xC3;
        CloseUrb->Hdr.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_CloseEndpointStateMachine;
        CloseUrb->Hdr.CompleteContext = OpenDevice;
        OpenDevice->ControlEndpointOpen = 0;
    } else if (OpenDevice->InterruptInEndpointHandle != NULL) {
        CloseUrb->Hdr.Length = sizeof(URB_CLOSE_ENDPOINT);
        CloseUrb->Hdr.Function = 0x43;
        CloseUrb->Hdr.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_CloseEndpointStateMachine;
        CloseUrb->Hdr.CompleteContext = OpenDevice;
        CloseUrb->EndpointHandle = OpenDevice->InterruptInEndpointHandle;
        OpenDevice->InterruptInEndpointHandle = NULL;
    } else if (OpenDevice->InterruptOutEndpointHandle != NULL) {
        CloseUrb->Hdr.Length = sizeof(URB_CLOSE_ENDPOINT);
        CloseUrb->Hdr.Function = 0x43;
        CloseUrb->Hdr.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_CloseEndpointStateMachine;
        CloseUrb->Hdr.CompleteContext = OpenDevice;
        CloseUrb->EndpointHandle = OpenDevice->InterruptOutEndpointHandle;
        OpenDevice->InterruptOutEndpointHandle = NULL;
    } else {
        xidNode->OpenDevice = NULL;
        OpenDevice->XidNode = NULL;
        if (xidNode->PendingRemove) {
            XID_fRemoveDeviceComplete(xidNode);
        }
        if (OpenDevice->ClosePending) {
            KeSetEvent(OpenDevice->CloseEvent, 0, FALSE);
        }
        return;
    }
    device->SubmitRequest((URB *)CloseUrb);
}

// Address: 0x001BDCFA
// Status: matching
void __stdcall XID_NewInterruptData(URB *Urb, XID_OPEN_DEVICE *OpenDevice)
{
    XID_DEVICE_NODE *xidNode = OpenDevice->XidNode;

    if (OpenDevice->ClosePending || xidNode->PendingRemove) {
        return;
    }
    if (Urb->Header.Status >= 0) {
        XID_TypeTable[xidNode->TypeIndex].pfnProcessNewData(OpenDevice);
        OpenDevice->PacketNumber++;
        OpenDevice->OutstandingPoll = 0;
        Urb->CommonTransfer.TransferBufferLength = xidNode->bMaxInputReportSize;
        if (!OpenDevice->AutoPoll) {
            return;
        }
    } else {
        Urb->CommonTransfer.TransferDirection = 0;
        Urb->CommonTransfer.ShortTransferOK = 0;
        Urb->CommonTransfer.InterruptDelay = 0;
        Urb->Header.Length = sizeof(URB_CONTROL_TRANSFER);
        Urb->Header.Function = 0x40;
        Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_ClearInputStallComplete;
        Urb->Header.CompleteContext = OpenDevice;
        Urb->ControlTransfer.EndpointHandle = NULL;
        Urb->ControlTransfer.TransferBuffer = NULL;
        Urb->ControlTransfer.TransferBufferLength = 0;
        Urb->ControlTransfer.SetupPacket.bmRequestType = 2;
        Urb->ControlTransfer.SetupPacket.bRequest = 1;
        Urb->ControlTransfer.SetupPacket.wValue = 0;
        Urb->ControlTransfer.SetupPacket.wIndex = xidNode->EndpointAddressIn;
        Urb->ControlTransfer.SetupPacket.wLength = 0;
    }
    xidNode->Device->SubmitRequest(Urb);
}

// Address: 0x001BDD97
// Status: matching
void __stdcall XID_ClearInputStallComplete(URB *Urb, XID_OPEN_DEVICE *OpenDevice)
{
    XID_DEVICE_NODE *xidNode = OpenDevice->XidNode;

    if (xidNode->PendingRemove || OpenDevice->ClosePending) {
        return;
    }
    if (Urb->Header.Status >= 0) {
        Urb->Header.CompleteProc = NULL;
        Urb->Header.Length = sizeof(URB_GET_SET_ENDPOINT_STATE);
        Urb->Header.Function = 5;
        Urb->GetSetEndpointState.EndpointHandle = OpenDevice->InterruptInEndpointHandle;
        Urb->GetSetEndpointState.EndpointState = 4;
        xidNode->Device->SubmitRequest(Urb);
        OpenDevice->Urb.CommonTransfer.EndpointHandle = OpenDevice->InterruptInEndpointHandle;
        OpenDevice->Urb.Header.Length = sizeof(URB_BULK_OR_INTERRUPT_TRANSFER);
        OpenDevice->Urb.Header.Function = 0x41;
        OpenDevice->Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_NewInterruptData;
        OpenDevice->Urb.Header.CompleteContext = OpenDevice;
        OpenDevice->Urb.CommonTransfer.TransferBuffer = OpenDevice->ReportForUrb;
        OpenDevice->Urb.CommonTransfer.TransferBufferLength = xidNode->bMaxInputReportSize;
        OpenDevice->Urb.CommonTransfer.InterruptDelay = 0;
        OpenDevice->Urb.CommonTransfer.TransferDirection = 2;
        OpenDevice->Urb.CommonTransfer.ShortTransferOK = 1;
        xidNode->Device->SubmitRequest(Urb);
    } else {
        xidNode->Device->DeviceNotResponding();
    }
}

// Address: 0x001BDE21
// Status: matching
void __fastcall XID_ProcessGamepadData(XID_OPEN_DEVICE *OpenDevice)
{
    ULONG size = OpenDevice->Urb.CommonTransfer.TransferBufferLength;
    XINPUT_GAMEPAD *gamepad = (XINPUT_GAMEPAD *)OpenDevice->Report;
    int i;

    if (size >= 2) {
        size -= 2;
        memcpy(gamepad, OpenDevice->ReportForUrb + 2, size);
        if ((gamepad->wButtons & 0x3F) == 0) {
            for (i = 0; i <= 7; i++) {
                if (gamepad->bAnalogButtons[i] != 0) {
                    XAutoPowerDownResetTimer();
                    return;
                }
            }
            return;
        }
        XAutoPowerDownResetTimer();
    }
}

// Address: 0x001BDE62
// Status: matching
void __fastcall XID_ProcessIRRemoteData(XID_OPEN_DEVICE *OpenDevice)
{
    memcpy(OpenDevice->Report, OpenDevice->ReportForUrb + 2, OpenDevice->Urb.CommonTransfer.TransferBufferLength - 2);
    XAutoPowerDownResetTimer();
}

// Address: 0x001BDE86
// Status: matching
void __fastcall XID_ProcessNewKeyboardData(XID_OPEN_DEVICE *OpenDevice)
{
    ULONG *report = (ULONG *)OpenDevice->Report;

    report[0] = ((ULONG *)OpenDevice->ReportForUrb)[0];
    report[1] = ((ULONG *)OpenDevice->ReportForUrb)[1];
    if (XID_pKeyboardServices != NULL) {
        XID_pKeyboardServices->pfnNewData(OpenDevice, report);
        XAutoPowerDownResetTimer();
    }
}

// Address: 0x001BDEA9
// Status: matching
void __fastcall XID_fOutputComplete1(URB *Urb, XINPUT_FEEDBACK_INTERNAL *OutputReport)
{
    KEVENT *event = OutputReport->Internal.CompletionEvent;

    OutputReport->dwStatus = IUsbDevice::Win32FromUsbdStatus(Urb->Header.Status);
    if (event != NULL) {
        KeSetEvent(event, 0, FALSE);
        ObfDereferenceObject(event);
    }
}

// Address: 0x001BE198
// Status: matching
// CompleteProc and CompleteContext are written in both arms and VC7 hoists them over the test, as the USB_BUILD_* macro of
// the 4361 library's line table suggests. The zero stores of the arms stay in the arms.
ULONG __fastcall XID_fSendDeviceReport(XID_OPEN_DEVICE *OpenDevice, XINPUT_FEEDBACK_INTERNAL *OutputReport)
{
    LONG tmp;
    XID_DEVICE_NODE *xidNode = OpenDevice->XidNode;
    UCHAR *reportData;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    if (!xidNode || xidNode->PendingRemove) {
        OutputReport->dwStatus = 0x48F;
    } else if (xidNode->bMaxOutputReportSize == 0) {
        OutputReport->dwStatus = 0x32;
    } else {
        if (OutputReport->hEvent) {
            if (ObReferenceObjectByHandle(OutputReport->hEvent, &ExEventObjectType, (PVOID *)&OutputReport->Internal.CompletionEvent) < 0) {
                OutputReport->hEvent = NULL;
                OutputReport->Internal.CompletionEvent = NULL;
            }
        } else {
            OutputReport->Internal.CompletionEvent = NULL;
        }
        if (xidNode->bMaxOutputReportSize < OutputReport->Internal.bSize) {
            OutputReport->Internal.bSize = xidNode->bMaxOutputReportSize;
        }
        if (XID_TypeTable[xidNode->TypeIndex].ulFlags & 2) {
            reportData = (UCHAR *)OutputReport + 0x42;
        } else {
            reportData = (UCHAR *)OutputReport + 0x40;
        }
        if (OpenDevice->InterruptOutEndpointHandle) {
            OutputReport->Internal.Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_OutputComplete;
            OutputReport->Internal.Urb.Header.CompleteContext = OutputReport;
            OutputReport->Internal.Urb.Header.Length = sizeof(URB_BULK_OR_INTERRUPT_TRANSFER);
            OutputReport->Internal.Urb.Header.Function = 0x41;
            OutputReport->Internal.Urb.CommonTransfer.EndpointHandle = OpenDevice->InterruptOutEndpointHandle;
            OutputReport->Internal.Urb.CommonTransfer.TransferBuffer = reportData;
            OutputReport->Internal.Urb.CommonTransfer.ShortTransferOK = 0;
            OutputReport->Internal.Urb.CommonTransfer.TransferBufferLength = OutputReport->Internal.bSize;
            OutputReport->Internal.Urb.CommonTransfer.TransferDirection = 1;
            OutputReport->Internal.Urb.CommonTransfer.InterruptDelay = 0;
        } else {
            OutputReport->Internal.Urb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_OutputComplete;
            OutputReport->Internal.Urb.Header.CompleteContext = OutputReport;
            OutputReport->Internal.Urb.ControlTransfer.EndpointHandle = NULL;
            OutputReport->Internal.Urb.ControlTransfer.ShortTransferOK = 0;
            OutputReport->Internal.Urb.ControlTransfer.InterruptDelay = 0;
            OutputReport->Internal.Urb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
            OutputReport->Internal.Urb.ControlTransfer.TransferBuffer = reportData;
            OutputReport->Internal.Urb.ControlTransfer.TransferBufferLength = OutputReport->Internal.bSize;
            OutputReport->Internal.Urb.Header.Function = 0x40;
            OutputReport->Internal.Urb.ControlTransfer.TransferDirection = 1;
            OutputReport->Internal.Urb.ControlTransfer.SetupPacket.bmRequestType = 0x21;
            OutputReport->Internal.Urb.ControlTransfer.SetupPacket.bRequest = 9;
            OutputReport->Internal.Urb.ControlTransfer.SetupPacket.wValue = (USHORT)(OutputReport->Internal.bReportId | 0x200);
            OutputReport->Internal.Urb.ControlTransfer.SetupPacket.wIndex = xidNode->InterfaceNumber;
            OutputReport->Internal.Urb.ControlTransfer.SetupPacket.wLength = OutputReport->Internal.bSize;
        }
        OutputReport->Internal.OpenDevice = OpenDevice;
        tmp = xidNode->Device->SubmitRequest(&OutputReport->Internal.Urb);
        OutputReport->dwStatus = IUsbDevice::Win32FromUsbdStatus(tmp);
    }
    KfLowerIrql(oldIrql);
    return OutputReport->dwStatus;
}

// Address: 0x001BDFA5
// Status: matching
void __stdcall XID_OutputComplete(URB *Urb, XINPUT_FEEDBACK_INTERNAL *OutputReport)
{
    XID_OPEN_DEVICE *openDevice = OutputReport->Internal.OpenDevice;
    XID_DEVICE_NODE *xidNode = openDevice->XidNode;

    if (openDevice->ClosePending || xidNode->PendingRemove) {
        Urb->Header.Status = 0x80000700;
    }
    if (Urb->Header.Status == 0xC0000004 && Urb->Header.Function == 0x41) {
        Urb->Header.CompleteContext = OutputReport;
        Urb->Header.Length = sizeof(URB_CONTROL_TRANSFER);
        Urb->Header.Function = 0x40;
        Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_ClearOutputStallComplete;
        Urb->ControlTransfer.EndpointHandle = NULL;
        Urb->ControlTransfer.TransferBuffer = NULL;
        Urb->ControlTransfer.TransferBufferLength = 0;
        Urb->CommonTransfer.TransferDirection = 0;
        Urb->CommonTransfer.ShortTransferOK = 0;
        Urb->CommonTransfer.InterruptDelay = 0;
        Urb->ControlTransfer.SetupPacket.bmRequestType = 2;
        Urb->ControlTransfer.SetupPacket.bRequest = 1;
        Urb->ControlTransfer.SetupPacket.wValue = 0;
        Urb->ControlTransfer.SetupPacket.wIndex = xidNode->EndpointAddressOut;
        Urb->ControlTransfer.SetupPacket.wLength = 0;
        xidNode->Device->SubmitRequest(Urb);
    } else {
        XID_fOutputComplete1(Urb, OutputReport);
    }
}

// Address: 0x001BDED6
// Status: matching
void __stdcall XID_ClearOutputStallComplete(URB *Urb, XINPUT_FEEDBACK_INTERNAL *OutputReport)
{
    XID_OPEN_DEVICE *openDevice = OutputReport->Internal.OpenDevice;
    XID_DEVICE_NODE *xidNode = openDevice->XidNode;

    if (openDevice->ClosePending || xidNode->PendingRemove) {
        Urb->Header.Status = 0x80000700;
    } else {
        if (Urb->Header.Status >= 0) {
            Urb->Header.CompleteProc = NULL;
            Urb->Header.Length = sizeof(URB_GET_SET_ENDPOINT_STATE);
            Urb->Header.Function = 5;
            Urb->GetSetEndpointState.EndpointHandle = openDevice->InterruptOutEndpointHandle;
            Urb->GetSetEndpointState.EndpointState = 4;
            xidNode->Device->SubmitRequest(Urb);
        }
        Urb->Header.Status = 0xC0000004;
    }
    XID_fOutputComplete1(Urb, OutputReport);
}

// Address: 0x001BDF3C
// Status: matching
void __stdcall XID_SyncComplete(URB *Urb, KEVENT *SyncEvent)
{
    KeSetEvent(SyncEvent, 0, FALSE);
}

// Address: 0x001BE2C4
// Status: matching
void __stdcall XID_EnumLegacy1(URB *Urb, XID_DEVICE_NODE *XidNode)
{
    const USB_INTERFACE_DESCRIPTOR *interfaceDescriptor = XidNode->Device->GetInterfaceDescriptor();

    if (interfaceDescriptor->bInterfaceClass == 3 && interfaceDescriptor->bInterfaceProtocol == 1) {
        XID_Globals.EnumUrb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
        XID_Globals.EnumUrb.Header.Function = 0x40;
        XID_Globals.EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_EnumKeyboard;
        XID_Globals.EnumUrb.Header.CompleteContext = XidNode;
        XID_Globals.EnumUrb.ControlTransfer.EndpointHandle = NULL;
        XID_Globals.EnumUrb.ControlTransfer.TransferBuffer = NULL;
        XID_Globals.EnumUrb.ControlTransfer.TransferBufferLength = 0;
        XID_Globals.EnumUrb.ControlTransfer.TransferDirection = 0;
        XID_Globals.EnumUrb.ControlTransfer.ShortTransferOK = 1;
        XID_Globals.EnumUrb.ControlTransfer.InterruptDelay = 0;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0x21;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.bRequest = 0xB;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wValue = 0;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wIndex = XidNode->InterfaceNumber;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wLength = 0;
        XID_SetEnumWatchdog();
        XidNode->Device->SubmitRequest(&XID_Globals.EnumUrb);
    } else {
        XidNode->Device->SetExtension(NULL);
        XidNode->Device->AddComplete(0x80000400);
        XidNode->InUse = 0;
        XidNode->Device = NULL;
        XID_Globals.DeviceNodeInUseCount--;
    }
}

// Address: 0x001BE029
// Status: matching
// Keyboard enumeration: SET_IDLE (class request 0x0A) with a zero duration, then XID_RegisterKeyboard
// registers the keyboard node.
void __stdcall XID_EnumKeyboard(URB *Urb, XID_DEVICE_NODE *XidNode)
{
    XID_ClearEnumWatchdog();
    XID_Globals.EnumUrb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
    XID_Globals.EnumUrb.Header.Function = 0x40;
    XID_Globals.EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_RegisterKeyboard;
    XID_Globals.EnumUrb.Header.CompleteContext = XidNode;
    XID_Globals.EnumUrb.ControlTransfer.EndpointHandle = NULL;
    XID_Globals.EnumUrb.ControlTransfer.TransferBuffer = NULL;
    XID_Globals.EnumUrb.ControlTransfer.TransferBufferLength = 0;
    XID_Globals.EnumUrb.ControlTransfer.TransferDirection = 0;
    XID_Globals.EnumUrb.ControlTransfer.ShortTransferOK = 1;
    XID_Globals.EnumUrb.ControlTransfer.InterruptDelay = 0;
    XID_Globals.EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0x21;
    XID_Globals.EnumUrb.ControlTransfer.SetupPacket.bRequest = 0x0A;
    XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wValue = 0;
    XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wIndex = XidNode->InterfaceNumber;
    XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wLength = 0;
    XID_SetEnumWatchdog();
    XidNode->Device->SubmitRequest(&XID_Globals.EnumUrb);
}

// Address: 0x001BDF4D
// Status: matching
void __stdcall XID_RegisterKeyboard(URB *Urb, XID_DEVICE_NODE *XidNode)
{
    XID_ClearEnumWatchdog();
    XidNode->SubType = 0;
    XidNode->TypeIndex = 1;
    XidNode->bMaxInputReportSize = 8;
    XidNode->bMaxOutputReportSize = 1;
    XidNode->Device->SetClassSpecificType(1);
    XidNode->Device->AddComplete(0);
    XidNode->Ready = TRUE;
}

// Address: 0x001BE689
// Status: matching
extern "C" void __stdcall XID_AddDevice(IUsbDevice *Device)
{
    XID_DEVICE_NODE *xidNode;
    const USB_ENDPOINT_DESCRIPTOR *endpointDescriptor;
    UCHAR index = 0;

    if (XID_Globals.DeviceNodeInUseCount < XID_Globals.DeviceNodeCount) {
        if (XID_Globals.DeviceNodes[0].InUse) {
            do {
                index++;
            } while (XID_Globals.DeviceNodes[index].InUse);
        }
        XID_Globals.DeviceNodeInUseCount++;
        XID_Globals.EnumNode = index;
        xidNode = &XID_Globals.DeviceNodes[index];
        Device->SetExtension(xidNode);
        xidNode->Device = Device;
        xidNode->InUse = 1;
        xidNode->PendingRemove = 0;
        xidNode->Opened = 0;
        xidNode->Ready = 0;
        xidNode->InterfaceNumber = Device->GetInterfaceNumber();
        xidNode->OpenDevice = NULL;
        endpointDescriptor = Device->GetEndpointDescriptor(3, 1, 0);
        xidNode->EndpointAddressIn = endpointDescriptor->bEndpointAddress;
        xidNode->MaxPacketIn = (UCHAR)endpointDescriptor->wMaxPacketSize;
        endpointDescriptor = Device->GetEndpointDescriptor(3, 0, 0);
        if (endpointDescriptor != NULL) {
            xidNode->EndpointAddressOut = endpointDescriptor->bEndpointAddress;
            xidNode->MaxPacketOut = (UCHAR)endpointDescriptor->wMaxPacketSize;
        } else {
            xidNode->EndpointAddressOut = 0;
            xidNode->MaxPacketOut = 0;
        }
        XID_Globals.EnumUrb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
        XID_Globals.EnumUrb.Header.Function = 0x40;
        XID_Globals.EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))XID_EnumStage1;
        XID_Globals.EnumUrb.Header.CompleteContext = xidNode;
        XID_Globals.EnumUrb.ControlTransfer.EndpointHandle = NULL;
        XID_Globals.EnumUrb.ControlTransfer.TransferBuffer = XID_Globals.EnumXidDescriptor;
        XID_Globals.EnumUrb.ControlTransfer.TransferBufferLength = 0x10;
        XID_Globals.EnumUrb.ControlTransfer.TransferDirection = 2;
        XID_Globals.EnumUrb.ControlTransfer.ShortTransferOK = 1;
        XID_Globals.EnumUrb.ControlTransfer.InterruptDelay = 0;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0xC1;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.bRequest = 6;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wValue = 0x4200;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wIndex = xidNode->InterfaceNumber;
        XID_Globals.EnumUrb.ControlTransfer.SetupPacket.wLength = 0x10;
        KeInitializeDpc(&XID_Globals.EnumWatchdogTimerDpc, XID_WatchdogTimerProc, Device);
        XID_SetEnumWatchdog();
        Device->SubmitRequest(&XID_Globals.EnumUrb);
    } else {
        Device->AddComplete(0x80000100);
    }
}
