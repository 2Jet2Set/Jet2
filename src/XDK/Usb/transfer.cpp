// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD transfer.c: queuing and programming of control, bulk and interrupt
   transfers into transfer descriptors of the OHCI host controller driver.
   Hand decompiled from the 4134 XBE; names, layouts and signatures from the XDK
   4361 debug library. A control transfer is a setup TD (Type 1, the setup packet
   lives in a second pool TD allocated from the "other" host controller number
   0xFE - n), the data TDs (Type 0), a status TD (Type 2, last) and a dummy tail TD
   (Type 3). Other transfers end in the dummy tail TD only. TD Flags bit 2 marks
   the last TD of an URB.
   OHCD_PoolAllocateTD and the TD quota debits (0x1C35BA-0x1C3617) are __inline
   functions of the pool header: the XDK 4361 xapilib.lib transfer.obj carries them
   as pick-any COMDATs (with OHCD_PoolTDFromPhysicalAddress and the quota getters,
   which the XBE does not contain), and the XBE copies sit directly before this
   object's code. Being inline, VC7 does not use their register use in the callers
   (with plain definitions it would keep the URB in ecx across the quota call in
   OHCD_fProgramBulkTransfer/ControlTransfer). */
#include "segments.h"
#include "ohcd.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);
__declspec(dllimport) void __stdcall MmLockUnlockBufferPages(PVOID BaseAddress, ULONG NumberOfBytes, BOOLEAN UnlockPages);
USHORT __fastcall OHCD_fGetTDsRequired(URB *Urb, OHCD_ENDPOINT *Endpoint);
ULONG __fastcall OHCD_fMapTransfer(PVOID *CurrentVa, ULONG *BytesRemaining, ULONG *BytesMapped);
void __fastcall OHCD_fProgramTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint, URB *Urb);
void __fastcall OHCD_fProgramInterruptTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_fProgramBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_fProgramControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension);
LONG __fastcall OHCD_fQueueInterruptTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint, URB *Urb);
LONG __fastcall OHCD_fQueueBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
LONG __fastcall OHCD_fQueueControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
}

// Address: 0x001C35BA
// Status: matching
// The free list head is dereferenced without a NULL check (original defect).
extern "C" __inline OHCD_TRANSFER_DESCRIPTOR *__stdcall OHCD_PoolAllocateTD(UCHAR HostControllerNumber)
{
    OHCD_TRANSFER_DESCRIPTOR *td = OHCD_GlobalPool.FreeTDs;

    if (td != NULL) {
        OHCD_GlobalPool.FreeTDs = td->NextFree;
    }
    td->HcTransferDescriptor.Format = 0;
    td->HostControllerNumber = HostControllerNumber;
    return td;
}

// Address: 0x001C35DA
// Status: matching
extern "C" __inline BOOL __stdcall OHCD_PoolDebitControlTDQuota(USHORT Count)
{
    if (OHCD_GlobalPool.ControlQuotaRemaining < Count) {
        return FALSE;
    }
    OHCD_GlobalPool.ControlQuotaRemaining -= Count;
    return TRUE;
}

// Address: 0x001C35F9
// Status: matching
extern "C" __inline BOOL __stdcall OHCD_PoolDebitBulkTDQuota(USHORT Count)
{
    if (OHCD_GlobalPool.BulkQuotaRemaining < Count) {
        return FALSE;
    }
    OHCD_GlobalPool.BulkQuotaRemaining -= Count;
    return TRUE;
}

// Address: 0x001C3618
// Status: matching
// Number of TDs an URB needs: one per maximum-size packet, plus setup, status and
// tail TDs for a control transfer. The 11-bit packet size is read into a USHORT
// local before the length test, as in the original.
extern "C" USHORT __fastcall OHCD_fGetTDsRequired(URB *Urb, OHCD_ENDPOINT *Endpoint)
{
    USHORT numTDsRequired = 0;
    USHORT maxPacketSize = Endpoint->HcEndpointDescriptor.Control.MaximumPacketSize;

    if (Urb->CommonTransfer.TransferBufferLength != 0) {
        numTDsRequired = (USHORT)(Urb->CommonTransfer.TransferBufferLength / maxPacketSize);
        if (Urb->CommonTransfer.TransferBufferLength % maxPacketSize != 0) {
            numTDsRequired++;
        }
    }
    if (Endpoint->EndpointType == 0) {
        numTDsRequired += 3;
    }
    return numTDsRequired;
}


// Address: 0x001C364B
// Status: matching
extern "C" ULONG __fastcall OHCD_fMapTransfer(PVOID *CurrentVa, ULONG *BytesRemaining, ULONG *BytesMapped)
{
    ULONG physical = MmGetPhysicalAddress(*CurrentVa);

    *BytesMapped = 0x1000 - ((ULONG)*CurrentVa & 0xFFF);
    if (*BytesMapped > *BytesRemaining) {
        *BytesMapped = *BytesRemaining;
    }
    *BytesRemaining -= *BytesMapped;
    *CurrentVa = (UCHAR *)*CurrentVa + *BytesMapped;
    return physical;
}

// Address: 0x001C3685
// Status: matching
// Statement order is what decides the bytes here. A store through td stays when the next
// statement may read it: Urb->...TransferDirection is one such read, and so is the dataToggle
// xor, which leaves the three stores of the control dword in the data TDs. Direction_PID just
// before ErrorCount folds their masks into one and. dataToggle = 2 right after the third
// allocation overlaps the setupBuffer spill, which moves setupBuffer out of the dead Urb slot
// into the slot it shares with currentVa.
// Zero-length non-control transfers would dereference a NULL previousTD
// (original defect; the callers never queue them).
extern "C" void __fastcall OHCD_fProgramTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint, URB *Urb)
{
    ULONG maxPacketSize = Endpoint->HcEndpointDescriptor.Control.MaximumPacketSize;
    ULONG bytesRemaining = Urb->CommonTransfer.TransferBufferLength;
    ULONG bytesMapped = 0;
    UCHAR hostControllerNumber = DeviceExtension->HostControllerNumber;
    UCHAR dataToggle = 0;
    ULONG prevPageResidualPa = 0;
    ULONG prevPageResidualBytes = 0;
    OHCD_TRANSFER_DESCRIPTOR *previousTD = NULL;
    OHCD_TRANSFER_DESCRIPTOR *td;
    PVOID currentVa;
    ULONG currentPa;

    Endpoint->QueuedUrbCount--;
    Endpoint->ProgrammedUrbCount++;
    Urb->CommonTransfer.Hca.HcdUrbFlags = (Urb->CommonTransfer.Hca.HcdUrbFlags & ~2) | 4;
    if (Endpoint->HcEndpointDescriptor.TailP != 0) {
        td = (OHCD_TRANSFER_DESCRIPTOR *)(Endpoint->HcEndpointDescriptor.TailP + OHCD_GlobalPool.VirtualToPhysical);
    } else {
        td = OHCD_PoolAllocateTD(hostControllerNumber);
        Endpoint->HcEndpointDescriptor.HeadPHaltCarry = (td->PhysicalAddress & ~0xF) | (Endpoint->HcEndpointDescriptor.HeadPHaltCarry & 0xF);
    }
    {
        OHCD_TRANSFER_DESCRIPTOR *firstTD = td;
        OHCD_TRANSFER_DESCRIPTOR *setupBuffer;

        if (Endpoint->EndpointType == 0) {
            setupBuffer = OHCD_PoolAllocateTD(0xFE - hostControllerNumber);
            ((ULONG *)setupBuffer)[0] = *(ULONG *)&Urb->ControlTransfer.SetupPacket;
            ((ULONG *)setupBuffer)[1] = *((ULONG *)&Urb->ControlTransfer.SetupPacket + 1);
            td = OHCD_PoolAllocateTD(hostControllerNumber);
            dataToggle = 2;
            firstTD->HcTransferDescriptor.ConditionCode = 0xE;
            firstTD->HcTransferDescriptor.ErrorCount = 0;
            firstTD->HcTransferDescriptor.DataToggle = 2;
            firstTD->HcTransferDescriptor.DelayInterrupt = 7;
            firstTD->HcTransferDescriptor.Direction_PID = 0;
            firstTD->HcTransferDescriptor.BufferRounding = 0;
            firstTD->HcTransferDescriptor.CurrentBufferPointer = setupBuffer->PhysicalAddress;
            firstTD->HcTransferDescriptor.NextTD = td->PhysicalAddress;
            firstTD->HcTransferDescriptor.BufferEnd = setupBuffer->PhysicalAddress + 7;
            firstTD->Flags = 0;
            firstTD->Bytes = 0;
            firstTD->Endpoint = Endpoint;
            firstTD->Type = 1;
            firstTD->Urb = Urb;
        }
    }
    if (bytesRemaining != 0) {
        MmLockUnlockBufferPages(Urb->CommonTransfer.TransferBuffer, bytesRemaining, FALSE);
        currentVa = Urb->CommonTransfer.TransferBuffer;
    } else {
        Urb->CommonTransfer.TransferDirection = 1;
    }
    if (bytesRemaining != 0) {
        do {
            currentPa = OHCD_fMapTransfer(&currentVa, &bytesRemaining, &bytesMapped);
            while (prevPageResidualBytes + bytesMapped >= maxPacketSize || (bytesMapped != 0 && bytesRemaining == 0)) {
                if (prevPageResidualBytes != 0) {
                    ULONG needed = maxPacketSize - prevPageResidualBytes;

                    td->HcTransferDescriptor.CurrentBufferPointer = prevPageResidualPa;
                    if (bytesMapped < needed) {
                        needed = bytesMapped;
                    }
                    currentPa += needed;
                    td->Bytes = (UCHAR)(prevPageResidualBytes + needed);
                    bytesMapped -= needed;
                    prevPageResidualBytes = 0;
                } else {
                    td->HcTransferDescriptor.CurrentBufferPointer = currentPa;
                    if (bytesMapped < maxPacketSize) {
                        currentPa += bytesMapped;
                        td->Bytes = (UCHAR)bytesMapped;
                        bytesMapped = 0;
                    } else {
                        currentPa += maxPacketSize;
                        td->Bytes = (UCHAR)maxPacketSize;
                        bytesMapped -= maxPacketSize;
                    }
                }
                td->HcTransferDescriptor.BufferEnd = currentPa - 1;
                td->Flags = 0;
                td->Type = 0;
                td->HcTransferDescriptor.BufferRounding = 0;
                td->HcTransferDescriptor.ConditionCode = 0xE;
                dataToggle ^= 1;
                td->HcTransferDescriptor.DataToggle = dataToggle;
                td->HcTransferDescriptor.DelayInterrupt = 7;
                td->Endpoint = Endpoint;
                td->HcTransferDescriptor.Direction_PID = Urb->CommonTransfer.TransferDirection;
                td->HcTransferDescriptor.ErrorCount = 0;
                td->Urb = Urb;
                previousTD = td;
                td = OHCD_PoolAllocateTD(hostControllerNumber);
                previousTD->HcTransferDescriptor.NextTD = td->PhysicalAddress;
            }
            prevPageResidualPa = currentPa;
            prevPageResidualBytes = bytesMapped;
        } while (bytesRemaining != 0);
        if (previousTD != NULL && Urb->CommonTransfer.ShortTransferOK) {
            previousTD->HcTransferDescriptor.BufferRounding = 1;
        }
    }
    if (Endpoint->EndpointType == 0) {
        td->HcTransferDescriptor.BufferRounding = 0;
        td->HcTransferDescriptor.Direction_PID = (Urb->CommonTransfer.TransferDirection != 2) + 1;
        td->HcTransferDescriptor.DelayInterrupt = Urb->CommonTransfer.InterruptDelay;
        td->HcTransferDescriptor.DataToggle = 3;
        td->HcTransferDescriptor.ConditionCode = 0xE;
        td->HcTransferDescriptor.ErrorCount = 0;
        td->HcTransferDescriptor.CurrentBufferPointer = 0;
        td->HcTransferDescriptor.BufferEnd = 0;
        previousTD = td;
        td->Endpoint = Endpoint;
        td->Flags = 2;
        td->Bytes = 0;
        td->Type = 2;
        td->Urb = Urb;
        td = OHCD_PoolAllocateTD(hostControllerNumber);
        previousTD->HcTransferDescriptor.NextTD = td->PhysicalAddress;
    } else {
        previousTD->HcTransferDescriptor.DelayInterrupt = Urb->CommonTransfer.InterruptDelay;
        previousTD->Flags = 2;
    }
    td->Type = 3;
    Urb->CommonTransfer.Hca.HcdOriginalLength = (USHORT)Urb->CommonTransfer.TransferBufferLength;
    Urb->CommonTransfer.TransferBufferLength = 0;
    Endpoint->HcEndpointDescriptor.TailP = td->PhysicalAddress;
    if (Endpoint->PendingPauseCount == 0) {
        Endpoint->HcEndpointDescriptor.Control.Skip = 0;
    }
    if (Endpoint->EndpointType == 0) {
        DeviceExtension->OperationalRegisters->HcCommandStatus.ul = 2;
    } else if (Endpoint->EndpointType == 2) {
        DeviceExtension->OperationalRegisters->HcCommandStatus.ul = 4;
    }
}



// Address: 0x001C3983
// Status: matching
extern "C" void __fastcall OHCD_fProgramInterruptTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    while (Endpoint->PendingUrbHeadP != NULL) {
        URB *urb = Endpoint->PendingUrbHeadP;

        if (Endpoint->TDInUseCount + urb->CommonTransfer.Hca.HcdTDCount > 3) {
            break;
        }
        Endpoint->PendingUrbHeadP = urb->CommonTransfer.Hca.HcdUrbLink;
        if (Endpoint->PendingUrbHeadP == NULL) {
            Endpoint->PendingUrbTailP = NULL;
        }
        Endpoint->TDInUseCount += urb->CommonTransfer.Hca.HcdTDCount;
        OHCD_fProgramTransfer(DeviceExtension, Endpoint, urb);
    }
}

// Address: 0x001C39D6
// Status: matching
// Programs queued bulk URBs while the bulk TD quota lasts.
extern "C" void __fastcall OHCD_fProgramBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    while (DeviceExtension->BulkUrbHeadP != NULL) {
        URB *urb = DeviceExtension->BulkUrbHeadP;

        if (!(BOOLEAN)OHCD_PoolDebitBulkTDQuota(urb->CommonTransfer.Hca.HcdTDCount)) {
            break;
        }
        DeviceExtension->BulkUrbHeadP = urb->CommonTransfer.Hca.HcdUrbLink;
        if (DeviceExtension->BulkUrbHeadP == NULL) {
            DeviceExtension->BulkUrbTailP = NULL;
        }
        OHCD_fProgramTransfer(DeviceExtension, (OHCD_ENDPOINT *)urb->CommonTransfer.EndpointHandle, urb);
    }
}

// Address: 0x001C3A23
// Status: matching
// Programs queued control URBs while the control TD quota lasts.
extern "C" void __fastcall OHCD_fProgramControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    while (DeviceExtension->ControlUrbHeadP != NULL) {
        URB *urb = DeviceExtension->ControlUrbHeadP;

        if (!(BOOLEAN)OHCD_PoolDebitControlTDQuota(urb->CommonTransfer.Hca.HcdTDCount)) {
            break;
        }
        DeviceExtension->ControlUrbHeadP = urb->CommonTransfer.Hca.HcdUrbLink;
        if (DeviceExtension->ControlUrbHeadP == NULL) {
            DeviceExtension->ControlUrbTailP = NULL;
        }
        OHCD_fProgramTransfer(DeviceExtension, (OHCD_ENDPOINT *)urb->CommonTransfer.EndpointHandle, urb);
    }
}

// Address: 0x001C3A70
// Status: matching
extern "C" LONG __fastcall OHCD_fQueueInterruptTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint, URB *Urb)
{
    if (Urb->CommonTransfer.Hca.HcdTDCount > 3) {
        return 0x80000500;
    }
    if (Endpoint->PendingUrbTailP != NULL) {
        Endpoint->PendingUrbTailP->CommonTransfer.Hca.HcdUrbLink = Urb;
    } else {
        Endpoint->PendingUrbHeadP = Urb;
    }
    Endpoint->PendingUrbTailP = Urb;
    OHCD_fProgramInterruptTransfer(DeviceExtension, Endpoint);
    return 0x40000000;
}

// Address: 0x001C3AA3
// Status: matching
extern "C" LONG __fastcall OHCD_fQueueBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    if (Urb->CommonTransfer.Hca.HcdTDCount > OHCD_GlobalPool.BulkQuota) {
        return 0x80000500;
    }
    if (DeviceExtension->BulkUrbHeadP != NULL) {
        DeviceExtension->BulkUrbTailP->CommonTransfer.Hca.HcdUrbLink = Urb;
    } else {
        DeviceExtension->BulkUrbHeadP = Urb;
    }
    DeviceExtension->BulkUrbTailP = Urb;
    OHCD_fProgramBulkTransfer(DeviceExtension);
    return 0x40000000;
}

// Address: 0x001C3ADF
// Status: matching
extern "C" LONG __fastcall OHCD_fQueueControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    if (Urb->CommonTransfer.Hca.HcdTDCount > OHCD_GlobalPool.ControlQuota) {
        return 0x80000500;
    }
    if (DeviceExtension->ControlUrbHeadP != NULL) {
        DeviceExtension->ControlUrbTailP->CommonTransfer.Hca.HcdUrbLink = Urb;
    } else {
        DeviceExtension->ControlUrbHeadP = Urb;
    }
    DeviceExtension->ControlUrbTailP = Urb;
    OHCD_fProgramControlTransfer(DeviceExtension);
    return 0x40000000;
}

// Address: 0x001C3B1B
// Status: matching
extern "C" LONG __fastcall OHCD_fQueueTransferRequest(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb)
{
    OHCD_ENDPOINT *endpoint = (OHCD_ENDPOINT *)Urb->CommonTransfer.EndpointHandle;
    LONG status;
    KIRQL oldIrql;

    Urb->CommonTransfer.Hca.HcdTDCount = OHCD_fGetTDsRequired(Urb, endpoint);
    oldIrql = KeRaiseIrqlToDpcLevel();
    endpoint->QueuedUrbCount++;
    Urb->CommonTransfer.Hca.HcdUrbLink = NULL;
    Urb->CommonTransfer.Hca.HcdUrbFlags = 2;
    switch (endpoint->EndpointType) {
    case 0:
        status = OHCD_fQueueControlTransfer(DeviceExtension, Urb);
        break;
    case 2:
        status = OHCD_fQueueBulkTransfer(DeviceExtension, Urb);
        break;
    case 3:
        status = OHCD_fQueueInterruptTransfer(DeviceExtension, endpoint, Urb);
        break;
    default:
        status = 0x80000600;
        goto failed;
    }
    if (status < 0) {
failed:
        Urb->CommonTransfer.Hca.HcdUrbFlags = 0;
        endpoint->QueuedUrbCount--;
    }
    KfLowerIrql(oldIrql);
    return status;
}
