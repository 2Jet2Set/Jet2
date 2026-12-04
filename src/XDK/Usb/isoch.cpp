// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD isoch.c: isochronous endpoints of the OHCI host controller driver (open,
   close, attach buffer, start and stop transfer, completion of one transfer
   descriptor). An isochronous endpoint lives in one pool block: MaxAttachedBuffers
   64-byte isochronous TDs followed by the 48-byte endpoint. The TDs form a ring of
   attached buffers (NextFreeTD is the next TD to attach, AttachedBuffers how many are
   attached). Endpoint Flags: 1 loop-back (copy the original offsets to the TD again
   when it completes), 2 transferring, 4 stopping. Hand decompiled from the 4134 XBE;
   names, layouts and signatures from the XDK 4361 debug library. */
#include "segments.h"
#include "ohcd.h"

// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
extern "C" void *__cdecl memset(void *, int, unsigned int);
extern "C" void *__cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memset, memcpy)

typedef struct _OHCI_ISOCHRONOUS_TRANSFER_DESCRIPTOR {
    ULONG StartingFrame : 16; ULONG Format : 1; ULONG FutureSoftwareUse : 4; ULONG DelayInterrupt : 3;
    ULONG FrameCount : 3; ULONG FutureSoftwareUse2 : 1; ULONG ConditionCode : 4;
    ULONG BufferPage0; ULONG NextTD; ULONG BufferEnd; USHORT Offset_PSW[8];
} OHCI_ISOCHRONOUS_TRANSFER_DESCRIPTOR;
struct _OHCD_ISOCH_ENDPOINT;
typedef struct _OHCD_ISOCH_TRANSFER_DESCRIPTOR {
    OHCI_ISOCHRONOUS_TRANSFER_DESCRIPTOR IsochTransferDescriptor;
    struct _OHCD_ISOCH_ENDPOINT *Endpoint;
    PFNUSBD_ISOCH_TRANSFER_COMPLETE TransferComplete;
    PVOID Context;
    UCHAR TdIndex; UCHAR TdIndexPrev; USHORT Pad;
    USHORT Offsets[8];
} OHCD_ISOCH_TRANSFER_DESCRIPTOR, *POHCD_ISOCH_TRANSFER_DESCRIPTOR;
typedef struct _OHCD_ISOCH_ENDPOINT {
    OHCI_ENDPOINT_DESCRIPTOR HcEndpointDescriptor;
    UCHAR Flags; UCHAR EndpointType; UCHAR ScheduleIndex; UCHAR PollingInterval;
    ULONG PhysicalAddress;
    struct _OHCD_ENDPOINT *Next;
    ULONG PauseFrame;
    UCHAR PendingPauseCount; UCHAR Padding; USHORT Bandwidth;
    UCHAR MaxAttachedBuffers; UCHAR AttachedBuffers; UCHAR NextFreeTD; UCHAR Alignment;
    ULONG NextUnusedFrame;
    OHCD_ISOCH_TRANSFER_DESCRIPTOR *TransferDescriptors;
} OHCD_ISOCH_ENDPOINT, *POHCD_ISOCH_ENDPOINT;

#define OHCD_ISOCH_EDFL_CIRCULAR_DMA 0x01
#define OHCD_ISOCH_EDFL_TRANSFERING  0x02
#define OHCD_ISOCH_EDFL_STOPPING     0x04
#define OHCD_ISOCH_EDFL_PAUSING      OHCD_ENDPOINT_FLAG_PAUSING


extern "C" {
__declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);
__declspec(dllimport) void __stdcall MmLockUnlockBufferPages(PVOID BaseAddress, ULONG NumberOfBytes, BOOLEAN UnlockPages);
__declspec(dllimport) void __stdcall MmLockUnlockPhysicalPage(ULONG PhysicalAddress, BOOLEAN UnlockPage);
__declspec(dllimport) LONG __stdcall KeDelayExecutionThread(UCHAR WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Interval);
LONG __fastcall OHCD_ScheduleAddEndpointPeriodic(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_fPauseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
}

// Address: 0x001C2F5E
// Status: matching
extern "C" __inline ULONG_PTR __stdcall OHCD_IsochPoolAllocateEndpoint()
{
    ULONG_PTR retVal;
    retVal = OHCD_GlobalPool.IsochFreeEndpoints;
    if(retVal)
    {
        OHCD_GlobalPool.IsochFreeEndpoints = *((PULONG_PTR)retVal);
    }
    return retVal;
}

// Address: 0x001C2F70
// Status: matching
// OHCD_IsochPoolAllocateEndpoint is __inline and built with /Ob0: a function the caller knows nothing of, so maxBuffers goes
// to its stack slot across the call and esi is saved only after the allocation test. Speed = 0
// is written with Direction/Skip/Format (one combined RMW), the direction is a ternary (setne), there is one tdPhysical for HeadP/TailP,
// the next TD value is computed first in the loop, and the physical address is stored ahead of the type.
extern "C" LONG __fastcall OHCD_fIsochOpenEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    ULONG maxBuffers = OHCD_GlobalPool.IsochMaxBuffers;
    ULONG endpointMemory = OHCD_IsochPoolAllocateEndpoint();
    LONG status;
    KIRQL oldIrql;
    UCHAR index;
    OHCD_ISOCH_ENDPOINT *endpoint;
    ULONG tdPhysical;

    if (endpointMemory == 0) {
        status = 0x80000100;
    } else {
        memset((void *)endpointMemory, 0, maxBuffers * sizeof(OHCD_ISOCH_TRANSFER_DESCRIPTOR) + sizeof(OHCD_ISOCH_ENDPOINT));
        endpoint = (OHCD_ISOCH_ENDPOINT *)(endpointMemory + maxBuffers * sizeof(OHCD_ISOCH_TRANSFER_DESCRIPTOR));
        endpoint->TransferDescriptors = (OHCD_ISOCH_TRANSFER_DESCRIPTOR *)endpointMemory;
        endpoint->PhysicalAddress = (ULONG)endpoint - OHCD_GlobalPool.VirtualToPhysical;
        endpoint->EndpointType = 1;
        endpoint->PollingInterval = 1;
        endpoint->Bandwidth = USBD_CalculateUsbBandwidth(Urb->IsochOpenEndpoint.MaxPacketSize, 1, 0);
        endpoint->MaxAttachedBuffers = (UCHAR)maxBuffers;
        endpoint->Flags = (UCHAR)(Urb->IsochOpenEndpoint.Flags & 1);
        endpoint->HcEndpointDescriptor.Control.FunctionAddress = Urb->IsochOpenEndpoint.FunctionAddress;
        endpoint->HcEndpointDescriptor.Control.EndpointAddress = Urb->IsochOpenEndpoint.EndpointAddress;
        endpoint->HcEndpointDescriptor.Control.Direction = (Urb->IsochOpenEndpoint.EndpointAddress & 0x80) ? 2 : 1;
        endpoint->HcEndpointDescriptor.Control.Speed = 0;
        endpoint->HcEndpointDescriptor.Control.Skip = 1;
        endpoint->HcEndpointDescriptor.Control.Format = 1;
        endpoint->HcEndpointDescriptor.Control.MaximumPacketSize = Urb->IsochOpenEndpoint.MaxPacketSize;
        tdPhysical = (ULONG)endpoint->TransferDescriptors - OHCD_GlobalPool.VirtualToPhysical;
        endpoint->HcEndpointDescriptor.HeadPHaltCarry = (tdPhysical & ~0xF) | (endpoint->HcEndpointDescriptor.HeadPHaltCarry & 0xF);
        endpoint->HcEndpointDescriptor.TailP = tdPhysical;
        for (index = 0; index < maxBuffers; index++) {
            /* physical address of the next TD in the ring */
            tdPhysical = (ULONG)&endpoint->TransferDescriptors[index] - OHCD_GlobalPool.VirtualToPhysical + sizeof(OHCD_ISOCH_TRANSFER_DESCRIPTOR);
            endpoint->TransferDescriptors[index].TdIndexPrev = index - 1;
            endpoint->TransferDescriptors[index].TdIndex = index;
            endpoint->TransferDescriptors[index].Endpoint = endpoint;
            endpoint->TransferDescriptors[index].Context = NULL;
            endpoint->TransferDescriptors[index].TransferComplete = NULL;
            endpoint->TransferDescriptors[index].IsochTransferDescriptor.Format = 1;
            endpoint->TransferDescriptors[index].IsochTransferDescriptor.NextTD = tdPhysical;
        }
        endpoint->TransferDescriptors[index - 1].IsochTransferDescriptor.NextTD = 0;
        endpoint->TransferDescriptors[0].TdIndexPrev = index - 1;
        oldIrql = KeRaiseIrqlToDpcLevel();
        status = OHCD_ScheduleAddEndpointPeriodic(DeviceExtension, (OHCD_ENDPOINT *)endpoint);
        KfLowerIrql(oldIrql);
        if (status >= 0) {
            Urb->IsochOpenEndpoint.EndpointHandle = endpoint;
        } else {
            Urb->IsochOpenEndpoint.EndpointHandle = NULL;
            *(ULONG *)endpointMemory = OHCD_GlobalPool.IsochFreeEndpoints;
            OHCD_GlobalPool.IsochFreeEndpoints = endpointMemory;
        }
    }
    Urb->Header.Status = status;
    return status;
}

// Address: 0x001C311D
// Status: matching
extern "C" LONG __fastcall OHCD_fIsochCloseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ENDPOINT *endpoint = (OHCD_ENDPOINT *)Urb->IsochCloseEndpoint.EndpointHandle;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    OHCD_ScheduleRemoveEndpointPeriodic(DeviceExtension, endpoint);
    OHCD_fPauseEndpoint(DeviceExtension, endpoint);
    Urb->IsochCloseEndpoint.HcdNextClose = DeviceExtension->PendingCloses;
    DeviceExtension->PendingCloses = Urb;
    KfLowerIrql(oldIrql);
    return 0x40000000;
}

// Address: 0x001C3161
// Status: matching
// Unlocks the pages of every buffer still attached, oldest first. The loop is
// `while (AttachedBuffers--)`: the count is decremented in memory and wraps to 0xFF
// on exit (the endpoint is freed right after).
extern "C" void __fastcall OHCD_fIsochCompleteCloseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ISOCH_ENDPOINT *endpoint = (OHCD_ISOCH_ENDPOINT *)Urb->CloseEndpoint.EndpointHandle;
    ULONG index = endpoint->NextFreeTD - endpoint->AttachedBuffers + endpoint->MaxAttachedBuffers;
    OHCD_ISOCH_TRANSFER_DESCRIPTOR *td;
    ULONG *endpointMemory;

    while (endpoint->AttachedBuffers--) {
        index %= endpoint->MaxAttachedBuffers;
        td = &endpoint->TransferDescriptors[index];
        index++;
        MmLockUnlockPhysicalPage(td->IsochTransferDescriptor.BufferPage0, TRUE);
        if (((td->IsochTransferDescriptor.BufferPage0 ^ td->IsochTransferDescriptor.BufferEnd) & 0xFFFFF000) != 0) {
            MmLockUnlockPhysicalPage(td->IsochTransferDescriptor.BufferEnd, TRUE);
        }
    }
    endpointMemory = (ULONG *)((ULONG)endpoint - endpoint->MaxAttachedBuffers * sizeof(OHCD_ISOCH_TRANSFER_DESCRIPTOR));
    *endpointMemory = OHCD_GlobalPool.IsochFreeEndpoints;
    OHCD_GlobalPool.IsochFreeEndpoints = (ULONG)endpointMemory;
    Urb->Header.Status = 0;
    USBD_CompleteRequest(Urb);
}

// Address: 0x001C31EA
// Status: matching
extern "C" USBD_STATUS __fastcall OHCD_fIsochAttachBuffer(POHCD_DEVICE_EXTENSION DeviceExtension, PURB Urb)
{
    POHCD_ISOCH_ENDPOINT endpoint = (POHCD_ISOCH_ENDPOINT)Urb->IsochAttachBuffer.EndpointHandle;
    USBD_STATUS status = USBD_STATUS_SUCCESS;
    POHCD_ISOCH_TRANSFER_DESCRIPTOR transferDescriptor;
    PUSBD_ISOCH_BUFFER_DESCRIPTOR bufferDescriptor;
    ULONG_PTR physicalAddress;
    ULONG initialByteOffset, byteOffset;
    ULONG frameIndex;
    ULONG tdIndex;
    ULONG bufferSize;
    KIRQL oldIrql;

    //
    //  Raise IRQL for synchronization purposes.
    //
    oldIrql = KeRaiseIrqlToDpcLevel();

    //
    //  make sure we have transfer descriptors for the buffers.
    //
    if(endpoint->MaxAttachedBuffers == endpoint->AttachedBuffers)
    {
        status = USBD_STATUS_ISOCH_TOO_MANY_BUFFERS;
        goto ExitIsochAttachBuffers;
    }

    //
    //  Get a pointer to the buffer descriptor and transfer descriptor
    //
    bufferDescriptor = Urb->IsochAttachBuffer.BufferDescriptor;
    tdIndex = endpoint->NextFreeTD;
    transferDescriptor =  endpoint->TransferDescriptors + tdIndex;
    endpoint->NextFreeTD = (endpoint->NextFreeTD+1)%endpoint->MaxAttachedBuffers;

    //
    //  Fill out the software section of the TD.
    //
    transferDescriptor->TransferComplete = bufferDescriptor->TransferComplete;
    transferDescriptor->Context = bufferDescriptor->Context;
    transferDescriptor->Endpoint = endpoint;

    transferDescriptor->IsochTransferDescriptor.DelayInterrupt = Urb->IsochAttachBuffer.InterruptDelay;

    //
    //  Fill out the offset from the pattern.
    //
    transferDescriptor->IsochTransferDescriptor.FrameCount = bufferDescriptor->FrameCount-1;
    initialByteOffset = byteOffset = BYTE_OFFSET(bufferDescriptor->TransferBuffer);
    for(frameIndex = 0; frameIndex < bufferDescriptor->FrameCount; frameIndex++)
    {
        transferDescriptor->IsochTransferDescriptor.Offset_PSW[frameIndex] = (USHORT)(byteOffset|(OHCI_CC_NOT_ACCESSED << 12));
        byteOffset += bufferDescriptor->Pattern[frameIndex];
    }
    bufferSize = (byteOffset-initialByteOffset);

    //
    //  Fillout the start address (and lock it)
    //
    MmLockUnlockBufferPages(bufferDescriptor->TransferBuffer, bufferSize, FALSE);
    physicalAddress = MmGetPhysicalAddress(bufferDescriptor->TransferBuffer);
    transferDescriptor->IsochTransferDescriptor.BufferPage0 = physicalAddress;

    //
    //  Fill out the end address
    //
    physicalAddress = ((ULONG_PTR)(bufferDescriptor->TransferBuffer)) + bufferSize - 1;
    physicalAddress = MmGetPhysicalAddress((PVOID)physicalAddress);
    transferDescriptor->IsochTransferDescriptor.BufferEnd = physicalAddress;

    //
    //   If we are in circular DMA mode, cache the offset information.
    //
    if(endpoint->Flags&OHCD_ISOCH_EDFL_CIRCULAR_DMA)
    {
        RtlCopyMemory((PVOID)(&transferDescriptor->Offsets), (PVOID)transferDescriptor->IsochTransferDescriptor.Offset_PSW, sizeof(USHORT)*8);
    }

    //
    //  If the endpoint is running than we need to deal with the starting frame stuff.
    //
    if(endpoint->Flags&OHCD_ISOCH_EDFL_TRANSFERING)
    {
        //
        //  If the next unused frame is not in the past, use it.
        //  Otherwise, use the current frame (plus one for safety).
        //
        ULONG frame = OHCD_Get32BitFrameNumber(DeviceExtension)+1;
        if( 0 < (((LONG)endpoint->NextUnusedFrame) - ((LONG)frame)) )
        {
            frame = endpoint->NextUnusedFrame;
        }
        transferDescriptor->IsochTransferDescriptor.StartingFrame = frame;
        endpoint->NextUnusedFrame = frame + bufferDescriptor->FrameCount;
    }

    //
    //   Mark that we used a TD
    //
    endpoint->AttachedBuffers++;

    //
    //   Move the tail pointer, if we can, if we cannot, the completion routine
    //   will get it.
    if(endpoint->AttachedBuffers == endpoint->MaxAttachedBuffers)
    {
    } else
    {
        endpoint->HcEndpointDescriptor.TailP = transferDescriptor->IsochTransferDescriptor.NextTD;
    }

ExitIsochAttachBuffers:
    //
    //  Done, we can lower the IRQL again.
    //
    KeLowerIrql(oldIrql);
    Urb->Header.Status = status;
    USBD_CompleteRequest(Urb);
    return status;
}

// Address: 0x001C3351
// Status: matching
// The start frame is its own variable (the current frame stays in eax, the start
// frame goes to ecx), and the first TD index is reduced in a UCHAR before the modulo
// (byte sub/add, then movzx).
extern "C" LONG __fastcall OHCD_fIsochStartTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    LONG status = 0;
    OHCD_ISOCH_ENDPOINT *endpoint = (OHCD_ISOCH_ENDPOINT *)Urb->IsochStartTransfer.EndpointHandle;
    ULONG frame;
    ULONG startFrame;
    LONG delta;
    UCHAR index;
    LARGE_INTEGER wait;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    if (endpoint->Flags & 2) {
        status = 0xC0000E00;
    } else {
        frame = OHCD_Get32BitFrameNumber(DeviceExtension);
        if (endpoint->Flags & 4) {
            endpoint->Flags &= ~4;
            if (endpoint->PauseFrame == frame) {
                KfLowerIrql(oldIrql);
                wait.HighPart = -1;
                wait.LowPart = 0xFFFFD8F0;
                KeDelayExecutionThread(0, FALSE, &wait);
                oldIrql = KeRaiseIrqlToDpcLevel();
            }
            frame = OHCD_Get32BitFrameNumber(DeviceExtension);
        }
        if ((endpoint->Flags & 1) && endpoint->MaxAttachedBuffers != endpoint->AttachedBuffers) {
            status = 0xC0001000;
        } else {
            startFrame = frame + 1;
            if (!(Urb->IsochStartTransfer.Flags & 1)) {
                delta = Urb->IsochStartTransfer.FrameNumber - startFrame;
                if (delta < 0 || delta > 0x400) {
                    status = 0xC0000B00;
                    goto done;
                }
                startFrame = Urb->IsochStartTransfer.FrameNumber;
            }
            index = endpoint->MaxAttachedBuffers - endpoint->AttachedBuffers + endpoint->NextFreeTD;
            index %= endpoint->MaxAttachedBuffers;
            do {
                endpoint->TransferDescriptors[index].IsochTransferDescriptor.StartingFrame = startFrame;
                startFrame += endpoint->TransferDescriptors[index].IsochTransferDescriptor.FrameCount + 1;
                index = (index + 1) % endpoint->MaxAttachedBuffers;
            } while (index != endpoint->NextFreeTD);
            endpoint->HcEndpointDescriptor.Control.Skip = 0;
            endpoint->Flags |= 2;
            endpoint->NextUnusedFrame = startFrame;
        }
    }
done:
    KfLowerIrql(oldIrql);
    Urb->Header.Status = status;
    USBD_CompleteRequest(Urb);
    return status;
}

// Address: 0x001C3470
// Status: matching
extern "C" LONG __fastcall OHCD_fIsochStopTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ISOCH_ENDPOINT *endpoint = (OHCD_ISOCH_ENDPOINT *)Urb->IsochStopTransfer.EndpointHandle;
    LONG status = 0;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    if (endpoint->Flags & 2) {
        endpoint->HcEndpointDescriptor.Control.Skip = 1;
        endpoint->PauseFrame = OHCD_Get32BitFrameNumber(DeviceExtension) + 2;
        endpoint->Flags &= ~2;
        endpoint->Flags |= 4;
    } else {
        status = 0xC0000F00;
    }
    KfLowerIrql(oldIrql);
    Urb->Header.Status = status;
    USBD_CompleteRequest(Urb);
    return status;
}

// Address: 0x001C34CA
// Status: matching
// The loop-back arm always moves the endpoint tail to this TD, the other arm only when
// the ring was full before this TD completed (flag taken before the decrement: `sete`,
// then `dec`). One TailP store after the if/else gives the original's shared tail;
// NextTD is cleared after the status reads, which fixes the prologue's load order.
extern "C" void __fastcall OHCD_fIsochProcessTD(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ISOCH_TRANSFER_DESCRIPTOR *TransferDescriptor)
{
    OHCD_ISOCH_ENDPOINT *endpoint = TransferDescriptor->Endpoint;
    USBD_ISOCH_TRANSFER_STATUS transferStatus;
    void (__stdcall *transferComplete)(USBD_ISOCH_TRANSFER_STATUS *, PVOID);
    PVOID callbackContext;
    ULONG tdPhysical;
    ULONG frame;
    BOOLEAN wasFull;

    transferStatus.Status = TransferDescriptor->IsochTransferDescriptor.ConditionCode;
    transferStatus.FrameCount = TransferDescriptor->IsochTransferDescriptor.FrameCount + 1;
    TransferDescriptor->IsochTransferDescriptor.NextTD = 0;
    memcpy(transferStatus.PacketStatus, TransferDescriptor->IsochTransferDescriptor.Offset_PSW, sizeof(transferStatus.PacketStatus));
    callbackContext = TransferDescriptor->Context;
    transferComplete = TransferDescriptor->TransferComplete;
    tdPhysical = (ULONG)TransferDescriptor - OHCD_GlobalPool.VirtualToPhysical;
    endpoint->TransferDescriptors[TransferDescriptor->TdIndexPrev].IsochTransferDescriptor.NextTD = tdPhysical;
    if (endpoint->Flags & 1) {
        frame = OHCD_Get32BitFrameNumber(DeviceExtension) + 1;
        if ((LONG)(endpoint->NextUnusedFrame - frame) >= 0) {
            frame = endpoint->NextUnusedFrame;
        }
        TransferDescriptor->IsochTransferDescriptor.StartingFrame = frame;
        endpoint->NextUnusedFrame = TransferDescriptor->IsochTransferDescriptor.FrameCount + frame + 1;
        memcpy(TransferDescriptor->IsochTransferDescriptor.Offset_PSW, TransferDescriptor->Offsets, sizeof(TransferDescriptor->Offsets));
        endpoint->NextFreeTD = (endpoint->NextFreeTD + 1) % endpoint->MaxAttachedBuffers;
        wasFull = TRUE;
    } else {
        MmLockUnlockPhysicalPage(TransferDescriptor->IsochTransferDescriptor.BufferPage0, TRUE);
        if (((TransferDescriptor->IsochTransferDescriptor.BufferPage0 ^ TransferDescriptor->IsochTransferDescriptor.BufferEnd) & 0xFFFFF000) != 0) {
            MmLockUnlockPhysicalPage(TransferDescriptor->IsochTransferDescriptor.BufferEnd, TRUE);
        }
        wasFull = endpoint->AttachedBuffers == endpoint->MaxAttachedBuffers;
        endpoint->AttachedBuffers--;
    }
    if (wasFull) {
        endpoint->HcEndpointDescriptor.TailP = tdPhysical;
    }
    transferComplete(&transferStatus, callbackContext);
}
