// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* xapilib mrb.c: mass storage request block of the memory unit driver. A request
   (MU_fStartMrb) is the bulk-only transport sequence CBW, data in 1 KiB pieces, CSW.
   DeviceFlags: 0x100 request timer armed, 0x200 URB submitted, 0x400 secondary URB
   submitted, 0x800 a URB failed and the other is being cancelled, 0x1000 endpoint reset
   in progress, 0x2000/0x4000 reset steps. A failed request clears the halt of the bulk-in
   endpoint (MU_fMrbErrorHandler -> MU_ResetDeviceCompletionRoutine). Hand decompiled
   from the 4134 XBE; names, layouts and signatures from the XDK 4361 debug library. */
#include "segments.h"
#include "mu.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) BOOLEAN __stdcall KeSetTimer(KTIMER *Timer, LARGE_INTEGER DueTime, KDPC *Dpc);
__declspec(dllimport) BOOLEAN __stdcall KeCancelTimer(KTIMER *Timer);
}
void __stdcall MU_CbwCompletion(URB *Urb, PVOID Context);
void __stdcall MU_ResetDeviceCompletionRoutine(URB *Urb, PVOID Context);
void __stdcall MU_CswCompletion(URB *Urb, PVOID Context);
void __stdcall MU_DataCompletion(URB *Urb, PVOID Context);
void __fastcall MU_fMrbErrorHandler(MU_DEVICE_EXTENSION *DeviceExtension, LONG Status);
void __fastcall MU_fCswTransfer(MU_DEVICE_EXTENSION *DeviceExtension);
void __fastcall MU_fDataTransfer(URB *Urb, MU_DEVICE_EXTENSION *DeviceExtension);
void __fastcall MU_fCbwTransfer(MU_DEVICE_EXTENSION *DeviceExtension);

// Address: 0x001C0938
// Status: matching
void __stdcall MU_MrbTimeout(KDPC *Dpc, PVOID DeferredContext, PVOID SystemArgument1, PVOID SystemArgument2)
{
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)DeferredContext;

    deviceExtension->DeviceFlags &= ~0x100;
    if (deviceExtension->DeviceFlags & 0x200) {
        deviceExtension->MuInstance->Device->CancelRequest(&deviceExtension->Urb);
    }
    if (deviceExtension->DeviceFlags & 0x400) {
        deviceExtension->MuInstance->Device->CancelRequest((URB *)&deviceExtension->BulkUrbSecondary);
    }
}

// Address: 0x001C0973
// Status: matching
void __fastcall MU_fMrbErrorHandler(MU_DEVICE_EXTENSION *DeviceExtension, LONG Status)
{
    MU_INSTANCE *muInstance = DeviceExtension->MuInstance;
    LARGE_INTEGER timeout;

    if (DeviceExtension->DeviceFlags & 0x100) {
        KeCancelTimer(&DeviceExtension->Mrb.Timer);
        DeviceExtension->DeviceFlags &= ~0x100;
    }
    if (DeviceExtension->DeviceFlags & 6) {
        DeviceExtension->Mrb.CompletionRoutine(DeviceExtension, 0xC000009D);
        return;
    }
    DeviceExtension->DeviceFlags |= 0x1000;
    DeviceExtension->Mrb.FailedStatus = Status;
    DeviceExtension->Urb.Header.Length = sizeof(URB_GET_SET_ENDPOINT_STATE);
    DeviceExtension->Urb.Header.Function = 5;
    DeviceExtension->Urb.Header.CompleteProc = NULL;
    DeviceExtension->Urb.GetSetEndpointState.EndpointHandle = DeviceExtension->BulkInEndpointHandle;
    DeviceExtension->Urb.GetSetEndpointState.EndpointState = 4;
    muInstance->Device->SubmitRequest(&DeviceExtension->Urb);
    DeviceExtension->DeviceFlags |= 0x300;
    timeout.QuadPart = -1000000;
    KeSetTimer(&DeviceExtension->Mrb.Timer, timeout, &DeviceExtension->Mrb.TimeoutDpcObject);
    DeviceExtension->Urb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
    DeviceExtension->Urb.Header.Function = 0x40;
    DeviceExtension->Urb.Header.CompleteProc = MU_ResetDeviceCompletionRoutine;
    DeviceExtension->Urb.Header.CompleteContext = DeviceExtension;
    DeviceExtension->Urb.ControlTransfer.EndpointHandle = NULL;
    DeviceExtension->Urb.ControlTransfer.TransferBuffer = NULL;
    DeviceExtension->Urb.ControlTransfer.TransferBufferLength = 0;
    DeviceExtension->Urb.ControlTransfer.TransferDirection = 0;
    DeviceExtension->Urb.ControlTransfer.ShortTransferOK = 0;
    DeviceExtension->Urb.ControlTransfer.InterruptDelay = 0;
    DeviceExtension->Urb.ControlTransfer.SetupPacket.bmRequestType = 2;
    DeviceExtension->Urb.ControlTransfer.SetupPacket.bRequest = 1;
    DeviceExtension->Urb.ControlTransfer.SetupPacket.wValue = 0;
    DeviceExtension->Urb.ControlTransfer.SetupPacket.wIndex = muInstance->BulkInEndpointAddress;
    DeviceExtension->Urb.ControlTransfer.SetupPacket.wLength = 0;
    muInstance->Device->SubmitRequest(&DeviceExtension->Urb);
}

// Address: 0x001C0A79
// Status: matching
void __stdcall MU_CswCompletion(URB *Urb, PVOID Context)
{
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)Context;
    LONG status = 0;

    if (deviceExtension->DeviceFlags & 0x100) {
        KeCancelTimer(&deviceExtension->Mrb.Timer);
        deviceExtension->DeviceFlags &= ~0x100;
    }
    deviceExtension->DeviceFlags &= ~0x200;
    if (Urb->Header.Status < 0) {
        status = IUsbDevice::NtStatusFromUsbdStatus(Urb->Header.Status);
    }
    if (deviceExtension->Mrb.Csw.dCSWSignature != 0x53425355) {
        status = 0xC0000001;
    }
    if (deviceExtension->Mrb.Csw.dCSWTag != deviceExtension->Mrb.Cbw.dCBWTag) {
        status = 0xC0000001;
    }
    if (deviceExtension->Mrb.Csw.bCSWStatus == 2) {
        status = 0xC0000001;
    }
    if (deviceExtension->Mrb.Csw.bCSWStatus == 1) {
        status = 0xC000003E;
    }
    if (NT_ERROR(status)) {
        MU_fMrbErrorHandler(deviceExtension, status);
    } else {
        deviceExtension->Mrb.CompletionRoutine(deviceExtension, 0);
    }
}

// Address: 0x001C0AFD
// Status: matching
void __fastcall MU_fCswTransfer(MU_DEVICE_EXTENSION *DeviceExtension)
{
    LARGE_INTEGER timeout;

    DeviceExtension->Urb.CommonTransfer.EndpointHandle = DeviceExtension->BulkInEndpointHandle;
    DeviceExtension->Urb.CommonTransfer.ShortTransferOK = 0;
    DeviceExtension->Urb.CommonTransfer.InterruptDelay = 0;
    DeviceExtension->Urb.CommonTransfer.TransferBuffer = &DeviceExtension->Mrb.Csw;
    DeviceExtension->Urb.Header.Length = sizeof(URB_BULK_OR_INTERRUPT_TRANSFER);
    DeviceExtension->Urb.Header.Function = 0x41;
    DeviceExtension->Urb.Header.CompleteProc = MU_CswCompletion;
    DeviceExtension->Urb.Header.CompleteContext = DeviceExtension;
    DeviceExtension->Urb.CommonTransfer.TransferBufferLength = sizeof(CSW);
    DeviceExtension->Urb.CommonTransfer.TransferDirection = 2;
    timeout.QuadPart = (LONGLONG)DeviceExtension->Mrb.TimeOutValue * -100000;
    KeSetTimer(&DeviceExtension->Mrb.Timer, timeout, &DeviceExtension->Mrb.TimeoutDpcObject);
    DeviceExtension->MuInstance->Device->SubmitRequest(&DeviceExtension->Urb);
}

// Address: 0x001C0B86
// Status: matching
// Completion of a data-phase URB: starts the next data chunk or, once both bulk URBs are
// done, the CSW; on failure cancels the sibling URB or reports the error.
void __stdcall MU_DataCompletion(PURB Urb, PVOID Context)
{
    PMU_DEVICE_EXTENSION    deviceExtension = (PMU_DEVICE_EXTENSION) Context;
    PMU_REQUEST_BLOCK       mrb;

    mrb = &deviceExtension->Mrb;

    //
    //  The other URB failed and this one was cancelled for it.
    //
    if(TEST_FLAG(deviceExtension->DeviceFlags,DF_ERROR_PENDING))
    {
        USBD_STATUS usbdStatus;
        CLEAR_FLAG(deviceExtension->DeviceFlags,DF_ERROR_PENDING);
        if(Urb == &deviceExtension->Urb)
        {
            usbdStatus = deviceExtension->BulkUrbSecondary.Hdr.Status;
        } else
        {
            usbdStatus = deviceExtension->Urb.Header.Status;
        }
        CLEAR_FLAG(deviceExtension->DeviceFlags, DF_PRIMARY_URB_PENDING|DF_SECONDARY_URB_PENDING);
        MU_fMrbErrorHandler(deviceExtension, IUsbDevice::NtStatusFromUsbdStatus(usbdStatus));
        return;
    }

    //
    //  This URB failed: cancel the other one if it is out, otherwise report.
    //
    if(USBD_ERROR(Urb->Header.Status) ||
       TEST_FLAG(deviceExtension->DeviceFlags, DF_REMOVED|DF_PENDING_REMOVE)
    )
    {
        if(Urb == &deviceExtension->Urb)
        {
            CLEAR_FLAG(deviceExtension->DeviceFlags,DF_PRIMARY_URB_PENDING);
            if(TEST_FLAG(deviceExtension->DeviceFlags,DF_SECONDARY_URB_PENDING))
            {
               SET_FLAG(deviceExtension->DeviceFlags,DF_ERROR_PENDING);
               deviceExtension->MuInstance->Device->CancelRequest((PURB)&deviceExtension->BulkUrbSecondary);
               return;
            }
        } else
        {
            CLEAR_FLAG(deviceExtension->DeviceFlags,DF_SECONDARY_URB_PENDING);
            if(TEST_FLAG(deviceExtension->DeviceFlags,DF_PRIMARY_URB_PENDING))
            {
                SET_FLAG(deviceExtension->DeviceFlags,DF_ERROR_PENDING);
                deviceExtension->MuInstance->Device->CancelRequest(&deviceExtension->Urb);
                return;
            }
        }
        MU_fMrbErrorHandler(deviceExtension, IUsbDevice::NtStatusFromUsbdStatus(Urb->Header.Status));
        return;
    }

    //
    //  More data to move.
    //
    if(mrb->BytesSubmitted < mrb->TransferLength)
    {
        MU_fDataTransfer(Urb, deviceExtension);
        return;
    }

    //
    //  Done with this URB; when both are, go on to the CSW.
    //
    if(Urb == &deviceExtension->Urb)
    {
        CLEAR_FLAG(deviceExtension->DeviceFlags,DF_PRIMARY_URB_PENDING);
        if(TEST_FLAG(deviceExtension->DeviceFlags,DF_SECONDARY_URB_PENDING))
        {
            return;
        }
    } else
    {
        CLEAR_FLAG(deviceExtension->DeviceFlags,DF_SECONDARY_URB_PENDING);
        if(TEST_FLAG(deviceExtension->DeviceFlags,DF_PRIMARY_URB_PENDING))
        {
            return;
        }
    }
    SET_FLAG(deviceExtension->DeviceFlags,DF_PRIMARY_URB_PENDING);
    MU_fCswTransfer(deviceExtension);
    return;
}


// Address: 0x001C0C83
// Status: matching
void __fastcall MU_fDataTransfer(URB *Urb, MU_DEVICE_EXTENSION *DeviceExtension)
{
    PVOID endpointHandle;
    UCHAR direction;
    ULONG offset;
    ULONG count;
    UCHAR *buffer;
    LARGE_INTEGER timeout;

    if ((DeviceExtension->Mrb.Flags & 3) == 1) {
        endpointHandle = DeviceExtension->BulkInEndpointHandle;
        direction = 2;
    } else {
        endpointHandle = DeviceExtension->BulkOutEndpointHandle;
        direction = 1;
    }
    offset = DeviceExtension->Mrb.BytesSubmitted;
    if (DeviceExtension->Mrb.Flags & 4) {
        if (offset < DeviceExtension->Mrb.UserStartOffset) {
            buffer = MU_DriverExtension.WriteBuffer + offset;
        } else if (offset < DeviceExtension->Mrb.UserEndOffset) {
            buffer = DeviceExtension->Mrb.DataBuffer - DeviceExtension->Mrb.UserStartOffset + offset;
        } else {
            buffer = MU_DriverExtension.WriteBuffer + offset + (DeviceExtension->Mrb.UserStartOffset - DeviceExtension->Mrb.UserEndOffset);
        }
    } else {
        buffer = DeviceExtension->Mrb.DataBuffer + offset;
    }
    count = DeviceExtension->Mrb.TransferLength - offset;
    if (count > 0x400) {
        count = 0x400;
    }
    DeviceExtension->Mrb.BytesSubmitted = offset + count;
    Urb->CommonTransfer.ShortTransferOK = 0;
    Urb->CommonTransfer.InterruptDelay = 0;
    Urb->CommonTransfer.TransferBuffer = buffer;
    Urb->CommonTransfer.TransferBufferLength = count;
    Urb->CommonTransfer.TransferDirection = direction;
    timeout.QuadPart = -1500000;
    Urb->Header.Length = sizeof(URB_BULK_OR_INTERRUPT_TRANSFER);
    Urb->Header.Function = 0x41;
    Urb->Header.CompleteProc = MU_DataCompletion;
    Urb->Header.CompleteContext = DeviceExtension;
    Urb->CommonTransfer.EndpointHandle = endpointHandle;
    KeSetTimer(&DeviceExtension->Mrb.Timer, timeout, &DeviceExtension->Mrb.TimeoutDpcObject);
    DeviceExtension->MuInstance->Device->SubmitRequest(Urb);
}

// Address: 0x001C0D49
// Status: matching
void __stdcall MU_CbwCompletion(URB *Urb, PVOID Context)
{
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)Context;

    if (Urb->Header.Status >= 0 && !(deviceExtension->DeviceFlags & 6)) {
        if (deviceExtension->Mrb.DataBuffer != NULL) {
            deviceExtension->Mrb.BytesSubmitted = 0;
            MU_fDataTransfer(&deviceExtension->Urb, deviceExtension);
            if (deviceExtension->Mrb.BytesSubmitted < deviceExtension->Mrb.TransferLength) {
                deviceExtension->DeviceFlags |= 0x400;
                MU_fDataTransfer((URB *)&deviceExtension->BulkUrbSecondary, deviceExtension);
            }
        } else {
            MU_fCswTransfer(deviceExtension);
        }
    } else {
        deviceExtension->DeviceFlags &= ~0x200;
        MU_fMrbErrorHandler(deviceExtension, IUsbDevice::NtStatusFromUsbdStatus(Urb->Header.Status));
    }
}

// Address: 0x001C105A
// Status: matching
void __fastcall MU_fStartMrb(MU_DEVICE_EXTENSION *DeviceExtension)
{
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    if (DeviceExtension->DeviceFlags & 6) {
        DeviceExtension->Mrb.CompletionRoutine(DeviceExtension, 0xC000009D);
    } else {
        MU_fCbwTransfer(DeviceExtension);
    }
    KfLowerIrql(oldIrql);
}

// Address: 0x001C0DB1
// Status: matching
void __fastcall MU_fCbwTransfer(MU_DEVICE_EXTENSION *DeviceExtension)
{
    CBW *cbw = &DeviceExtension->Mrb.Cbw;
    LARGE_INTEGER timeout;

    cbw->dCBWSignature = 0x43425355;
    cbw->dCBWTag = (ULONG)DeviceExtension->PendingIrp;
    cbw->dCBWDataTransferLength = DeviceExtension->Mrb.TransferLength;
    cbw->bCBWFlags = (UCHAR)(DeviceExtension->Mrb.Flags << 7);
    cbw->bCBWLUN = 0;
    cbw->bCDBLength = 10;
    timeout.QuadPart = -800000;
    DeviceExtension->DeviceFlags |= 0x100;
    KeSetTimer(&DeviceExtension->Mrb.Timer, timeout, &DeviceExtension->Mrb.TimeoutDpcObject);
    DeviceExtension->DeviceFlags |= 0x200;
    DeviceExtension->Urb.CommonTransfer.ShortTransferOK = 0;
    DeviceExtension->Urb.CommonTransfer.InterruptDelay = 0;
    DeviceExtension->Urb.Header.Length = sizeof(URB_BULK_OR_INTERRUPT_TRANSFER);
    DeviceExtension->Urb.Header.Function = 0x41;
    DeviceExtension->Urb.Header.CompleteProc = MU_CbwCompletion;
    DeviceExtension->Urb.Header.CompleteContext = DeviceExtension;
    DeviceExtension->Urb.CommonTransfer.EndpointHandle = DeviceExtension->BulkOutEndpointHandle;
    DeviceExtension->Urb.CommonTransfer.TransferBuffer = cbw;
    DeviceExtension->Urb.CommonTransfer.TransferBufferLength = sizeof(CBW);
    DeviceExtension->Urb.CommonTransfer.TransferDirection = 1;
    DeviceExtension->MuInstance->Device->SubmitRequest(&DeviceExtension->Urb);
}

// Address: 0x001C0E5A
// Status: matching
// The endpoint reset sequence started by MU_fMrbErrorHandler: DeviceFlags 0x1000 means the
// bulk-in endpoint halt was cleared (next: clear the bulk-out halt, 0x2000), 0x2000 means
// that was done (next: mass storage reset class request, 0x4000), 0x4000 means the reset
// completed (retry the request through MU_fCbwTransfer or fail it).
void __stdcall MU_ResetDeviceCompletionRoutine(URB *Urb, PVOID Context)
{
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)Context;
    MU_INSTANCE *muInstance = deviceExtension->MuInstance;
    ULONG flags = deviceExtension->DeviceFlags;
    ULONG step = flags & 0x7000;
    UCHAR retries;
    LARGE_INTEGER timeout;

    deviceExtension->DeviceFlags = flags & ~0x200;
    if (deviceExtension->DeviceFlags & 0x100) {
        KeCancelTimer(&deviceExtension->Mrb.Timer);
        deviceExtension->DeviceFlags &= ~0x100;
    }
    if (deviceExtension->DeviceFlags & 6) {
        deviceExtension->Mrb.CompletionRoutine(deviceExtension, 0xC000009D);
        return;
    }
    if (Urb->Header.Status < 0) {
        deviceExtension->DeviceFlags &= ~0x7000;
        muInstance->Device->DeviceNotResponding();
        deviceExtension->Mrb.CompletionRoutine(deviceExtension, 0xC000009D);
        return;
    }
    switch (step) {
    case 0x4000:
        deviceExtension->DeviceFlags &= ~0x4000;
        retries = deviceExtension->Mrb.Retries;
        deviceExtension->Mrb.Retries = retries - 1;
        if (retries != 0) {
            MU_fCbwTransfer(deviceExtension);
        } else {
            deviceExtension->Mrb.CompletionRoutine(deviceExtension, deviceExtension->Mrb.FailedStatus);
        }
        return;
    case 0x2000:
        deviceExtension->Urb.ControlTransfer.ShortTransferOK = 0;
        deviceExtension->Urb.ControlTransfer.InterruptDelay = 0;
        deviceExtension->DeviceFlags = (deviceExtension->DeviceFlags & ~0x2000) | 0x4000;
        deviceExtension->Urb.ControlTransfer.SetupPacket.bRequest = 0xFF;
        deviceExtension->Urb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
        deviceExtension->Urb.Header.Function = 0x40;
        deviceExtension->Urb.Header.CompleteProc = MU_ResetDeviceCompletionRoutine;
        deviceExtension->Urb.Header.CompleteContext = deviceExtension;
        deviceExtension->Urb.ControlTransfer.EndpointHandle = NULL;
        deviceExtension->Urb.ControlTransfer.TransferBuffer = NULL;
        deviceExtension->Urb.ControlTransfer.TransferBufferLength = 0;
        deviceExtension->Urb.ControlTransfer.TransferDirection = 1;
        deviceExtension->Urb.ControlTransfer.SetupPacket.bmRequestType = 0x21;
        deviceExtension->Urb.ControlTransfer.SetupPacket.wValue = 0;
        deviceExtension->Urb.ControlTransfer.SetupPacket.wIndex = muInstance->InterfaceNumber;
        deviceExtension->Urb.ControlTransfer.SetupPacket.wLength = 0;
        break;
    case 0x1000:
        deviceExtension->DeviceFlags = (deviceExtension->DeviceFlags & ~0x1000) | 0x2000;
        deviceExtension->Urb.Header.Length = sizeof(URB_GET_SET_ENDPOINT_STATE);
        deviceExtension->Urb.Header.Function = 5;
        deviceExtension->Urb.Header.CompleteProc = NULL;
        deviceExtension->Urb.GetSetEndpointState.EndpointHandle = deviceExtension->BulkOutEndpointHandle;
        deviceExtension->Urb.GetSetEndpointState.EndpointState = 4;
        muInstance->Device->SubmitRequest(&deviceExtension->Urb);
        deviceExtension->Urb.Header.Length = sizeof(URB_CONTROL_TRANSFER);
        deviceExtension->Urb.Header.Function = 0x40;
        deviceExtension->Urb.Header.CompleteProc = MU_ResetDeviceCompletionRoutine;
        deviceExtension->Urb.Header.CompleteContext = deviceExtension;
        deviceExtension->Urb.ControlTransfer.EndpointHandle = NULL;
        deviceExtension->Urb.ControlTransfer.TransferBuffer = NULL;
        deviceExtension->Urb.ControlTransfer.TransferBufferLength = 0;
        deviceExtension->Urb.ControlTransfer.TransferDirection = 0;
        deviceExtension->Urb.ControlTransfer.ShortTransferOK = 0;
        deviceExtension->Urb.ControlTransfer.InterruptDelay = 0;
        deviceExtension->Urb.ControlTransfer.SetupPacket.bmRequestType = 2;
        deviceExtension->Urb.ControlTransfer.SetupPacket.bRequest = 1;
        deviceExtension->Urb.ControlTransfer.SetupPacket.wValue = 0;
        deviceExtension->Urb.ControlTransfer.SetupPacket.wIndex = muInstance->BulkOutEndpointAddress;
        deviceExtension->Urb.ControlTransfer.SetupPacket.wLength = 0;
        break;
    default:
        return;
    }
    deviceExtension->DeviceFlags |= 0x300;
    timeout.QuadPart = -1000000;
    KeSetTimer(&deviceExtension->Mrb.Timer, timeout, &deviceExtension->Mrb.TimeoutDpcObject);
    deviceExtension->DeviceFlags |= 0x200;
    muInstance->Device->SubmitRequest(&deviceExtension->Urb);
}
