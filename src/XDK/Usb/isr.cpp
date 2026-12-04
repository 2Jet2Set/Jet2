// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD isr.c: interrupt service routine and DPC of the OHCI host controller driver:
   the done-queue walk, completion of transfers and the deferred cancel, abort and
   close lists.
   Hand decompiled from the 4134 XBE; names, layouts and signatures from the XDK
   4361 debug library. TD Flags: 2 marks the last TD of an URB. TD Format bit 16
   (byte 2, bit 0) marks isochronous TDs. */
#include "segments.h"
#include "ohcd.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) void __stdcall MmLockUnlockBufferPages(PVOID BaseAddress, ULONG NumberOfBytes, BOOLEAN UnlockPages);
__declspec(dllimport) BOOLEAN __stdcall KeInsertQueueDpc(KDPC *Dpc, PVOID SystemArgument1, PVOID SystemArgument2);
void __fastcall OHCD_fProgramControlTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_fProgramBulkTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_fProgramInterruptTransfer(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_RootHubProcessInterrupt(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_fIsochProcessTD(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_TRANSFER_DESCRIPTOR *TransferDescriptor);
void __fastcall OHCD_fIsochCompleteCloseEndpoint(OHCD_DEVICE_EXTENSION *DeviceExtension, URB *Urb);
void __fastcall OHCD_fCompleteRequest(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint, URB *Urb);
void __fastcall OHCD_fCreditTDQuota(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_fProcessFailedTD(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_TRANSFER_DESCRIPTOR *TD);
void __fastcall OHCD_fProcessDoneTD(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_TRANSFER_DESCRIPTOR *TD);
void __fastcall OHCD_fCleanEndpointTDs(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
}

// Address: 0x00264B78
ULONG IsrEntryCount;

// Address: 0x001C288F
// Status: matching
extern "C" BOOLEAN __stdcall OHCD_InterruptService(KINTERRUPT *Interrupt, PVOID ServiceContext)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)ServiceContext;
    OHCI_OPERATIONAL_REGISTERS *registers = deviceExtension->OperationalRegisters;
    ULONG enabled;
    ULONG signaled;

    IsrEntryCount++;
    enabled = registers->HcInterruptEnable;
    signaled = registers->HcInterruptStatus & enabled;
    if (signaled != 0 && (enabled & 0x80000000)) {
        registers->HcInterruptDisable = 0x80000000;
        if (signaled & 1) {
            registers->HcInterruptStatus = 1;
            signaled &= ~1;
        }
        if (signaled & 0x20) {
            ULONG frame = deviceExtension->HCCA->FrameNumber;
            deviceExtension->FrameHighPart = deviceExtension->FrameHighPart - ((frame ^ deviceExtension->FrameHighPart) & 0x8000) + 0x10000;
            registers->HcInterruptStatus = 0x20;
            signaled &= ~0x20;
        }
        if (signaled != 0) {
            deviceExtension->IsrDpc_Context.InterruptsSignaled = signaled;
            KeInsertQueueDpc(&deviceExtension->IsrDpc, 0, 0);
        } else {
            deviceExtension->OperationalRegisters->HcInterruptEnable = 0x80000000;
        }
        return TRUE;
    }
    return FALSE;
}

// Address: 0x001C2925
// Status: matching
extern "C" ULONG __fastcall OHCD_Get32BitFrameNumber(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    ULONG high = DeviceExtension->FrameHighPart;
    ULONG frame = DeviceExtension->HCCA->FrameNumber;

    return ((frame & 0x7FFF) | high) + ((frame ^ high) & 0x8000);
}

// Address: 0x001C2949
// Status: matching
extern "C" void __fastcall OHCD_fCompleteRequest(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint, URB *Urb)
{
    Endpoint->ProgrammedUrbCount--;
    if (Urb->CommonTransfer.TransferBuffer != NULL) {
        MmLockUnlockBufferPages(Urb->CommonTransfer.TransferBuffer, Urb->CommonTransfer.Hca.HcdOriginalLength, TRUE);
    }
    if (Urb->CommonTransfer.Hca.HcdUrbFlags & 1) {
        URB *previous = NULL;
        URB *current = DeviceExtension->PendingCancels;

        while (current != NULL && Urb != current) {
            previous = current;
            current = current->CommonTransfer.Hca.HcdUrbLink;
        }
        if (current != NULL) {
            if (previous == NULL) {
                DeviceExtension->PendingCancels = current->CommonTransfer.Hca.HcdUrbLink;
            } else {
                previous->CommonTransfer.Hca.HcdUrbLink = current->CommonTransfer.Hca.HcdUrbLink;
            }
            current->CommonTransfer.Hca.HcdUrbLink = NULL;
            if (--Endpoint->PendingPauseCount == 0) {
                Endpoint->Flags &= ~0x20;
                Endpoint->HcEndpointDescriptor.Control.Skip = 0;
            }
        }
    }
    Urb->CommonTransfer.Hca.HcdUrbFlags |= 8;
    USBD_CompleteRequest(Urb);
}

// Address: 0x001C29C5
// Status: matching
extern "C" void __fastcall OHCD_fCreditTDQuota(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    switch (Endpoint->EndpointType) {
    case 0:
        OHCD_GlobalPool.ControlQuotaRemaining++;
        OHCD_fProgramControlTransfer(DeviceExtension);
        break;
    case 2:
        OHCD_GlobalPool.BulkQuotaRemaining++;
        OHCD_fProgramBulkTransfer(DeviceExtension);
        break;
    case 3:
        Endpoint->TDInUseCount--;
        OHCD_fProgramInterruptTransfer(DeviceExtension, Endpoint);
        break;
    }
}

// Address: 0x001C29F7
// Status: matching
// A completion code of 0xF (cancelled) is stored in the URB status and then
// overwritten by the generic code | 0xC0000000 below it (original defect).
extern "C" void __fastcall OHCD_fProcessFailedTD(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_TRANSFER_DESCRIPTOR *TD)
{
    URB *urb = TD->Urb;
    OHCD_ENDPOINT *endpoint = TD->Endpoint;
    UCHAR errorCondition = TRUE;
    ULONG head;
    UCHAR lastTD;

    if (TD->HcTransferDescriptor.ConditionCode == 9 && urb->CommonTransfer.ShortTransferOK) {
        ULONG transferred;

        if (TD->HcTransferDescriptor.CurrentBufferPointer != 0) {
            LONG low = TD->HcTransferDescriptor.CurrentBufferPointer & 0xFFF;
            LONG endLow = TD->HcTransferDescriptor.BufferEnd & 0xFFF;

            if (endLow >= low) {
                transferred = TD->Bytes - endLow + low;
            } else {
                transferred = TD->Bytes - endLow + low - 0x1000;
            }
            transferred--;
        } else {
            transferred = TD->Bytes;
        }
        urb->CommonTransfer.TransferBufferLength += transferred;
        urb->Header.Status = 0;
        errorCondition = FALSE;
    } else {
        if (TD->HcTransferDescriptor.ConditionCode == 0xF) {
            urb->Header.Status = 0xC000000F;
        }
        urb->Header.Status = TD->HcTransferDescriptor.ConditionCode | 0xC0000000;
    }
    head = endpoint->HcEndpointDescriptor.HeadPHaltCarry & ~0xF;
    do {
        lastTD = TD->Flags & 2;
        OHCD_PoolFreeTD(TD);
        OHCD_fCreditTDQuota(DeviceExtension, endpoint);
        TD = (OHCD_TRANSFER_DESCRIPTOR *)(OHCD_GlobalPool.VirtualToPhysical + head);
        head = TD->HcTransferDescriptor.NextTD;
    } while ((TD->Type != 2 || errorCondition) && !lastTD);
    endpoint->HcEndpointDescriptor.HeadPHaltCarry = (TD->PhysicalAddress & ~0xF) | (endpoint->HcEndpointDescriptor.HeadPHaltCarry & 0xF);
    if (lastTD) {
        OHCD_fCompleteRequest(DeviceExtension, endpoint, urb);
    }
    if (endpoint->EndpointType == 0 || !errorCondition) {
        endpoint->HcEndpointDescriptor.HeadPHaltCarry &= ~1;
    }
}

// Address: 0x001C2AEB
// Status: matching
extern "C" void __fastcall OHCD_fProcessDoneTD(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_TRANSFER_DESCRIPTOR *TD)
{
    URB *urb = TD->Urb;
    OHCD_ENDPOINT *endpoint = TD->Endpoint;
    ULONG transferred;
    UCHAR lastTD;

    if (TD->Type == 1) {
        OHCD_PoolFreeTD((OHCD_TRANSFER_DESCRIPTOR *)(TD->HcTransferDescriptor.BufferEnd + OHCD_GlobalPool.VirtualToPhysical - 7));
        OHCD_GlobalPool.ControlQuotaRemaining++;
    }
    if (TD->HcTransferDescriptor.ConditionCode != 0) {
        OHCD_fProcessFailedTD(DeviceExtension, TD);
        return;
    }
    if (TD->HcTransferDescriptor.CurrentBufferPointer != 0) {
        LONG low = TD->HcTransferDescriptor.CurrentBufferPointer & 0xFFF;
        LONG endLow = TD->HcTransferDescriptor.BufferEnd & 0xFFF;

        transferred = TD->Bytes - endLow;
        if (endLow >= low) {
            transferred += low;
        } else {
            transferred = transferred + low - 0x1000;
        }
        transferred--;
    } else {
        transferred = TD->Bytes;
    }
    urb->CommonTransfer.TransferBufferLength += transferred;
    lastTD = TD->Flags & 2;
    OHCD_PoolFreeTD(TD);
    OHCD_fCreditTDQuota(DeviceExtension, endpoint);
    if (lastTD) {
        urb->Header.Status = 0;
        OHCD_fCompleteRequest(DeviceExtension, endpoint, urb);
    }
}

// Address: 0x001C2B97
// Status: matching
// Called from the DPC to finish pending cancels: the endpoint must be paused for it.
extern "C" BOOLEAN __fastcall OHCD_fProcessCancelPendingList(POHCD_DEVICE_EXTENSION DeviceExtension, ULONG CurrentFrame)
{
    PURB            stillPending = NULL;
    PURB            urb;
    POHCD_ENDPOINT  endpoint;

    while(DeviceExtension->PendingCancels)
    {
        urb = DeviceExtension->PendingCancels;
        DeviceExtension->PendingCancels = urb->CommonTransfer.Hca.HcdUrbLink;
        endpoint = (POHCD_ENDPOINT)urb->CommonTransfer.EndpointHandle;
        if(CurrentFrame < endpoint->PauseFrame)
        {
            urb->CommonTransfer.Hca.HcdUrbLink = stillPending;
            stillPending = urb;
        } else if(endpoint->Flags&OHCD_ENDPOINT_FLAG_DELAY_PAUSE)
        {
            endpoint->PauseFrame = CurrentFrame+1;
            endpoint->Flags &= ~OHCD_ENDPOINT_FLAG_DELAY_PAUSE;
            urb->CommonTransfer.Hca.HcdUrbLink = stillPending;
            stillPending = urb;
        } else
        {
            ULONG                       firstTDPhysical;
            ULONG                       priorTDPhysical;
            ULONG                       currentTDPhysical;
            POHCD_TRANSFER_DESCRIPTOR   currentTD;

            //
            //  Find the URB's first TD on the endpoint's queue.
            //
            priorTDPhysical = 0;
            firstTDPhysical =
            currentTDPhysical = READ_HEADP(&endpoint->HcEndpointDescriptor);
            currentTD = OHCD_PoolTDFromPhysicalAddress(currentTDPhysical);
            while(
                (urb != currentTD->Urb) &&
                (currentTDPhysical != endpoint->HcEndpointDescriptor.TailP)
            )
            {
                priorTDPhysical = currentTDPhysical;
                currentTDPhysical = currentTD->HcTransferDescriptor.NextTD;
                currentTD = OHCD_PoolTDFromPhysicalAddress(currentTDPhysical);
            }

            //
            //  Complete it from the head of the queue as not accessed, then
            //  put the TDs that were ahead of it back in front.
            //
            WRITE_HEADP(&endpoint->HcEndpointDescriptor, currentTD->HcTransferDescriptor.NextTD);
            currentTD->HcTransferDescriptor.ConditionCode = OHCI_CC_NOT_ACCESSED2;
            OHCD_fProcessDoneTD(DeviceExtension, currentTD);
            if(0 != priorTDPhysical)
            {
                currentTD = OHCD_PoolTDFromPhysicalAddress(priorTDPhysical);
                currentTD->HcTransferDescriptor.NextTD = READ_HEADP(&endpoint->HcEndpointDescriptor);
                WRITE_HEADP(&endpoint->HcEndpointDescriptor, firstTDPhysical);
            }
            if( 0 == --endpoint->PendingPauseCount)
            {
                endpoint->Flags &= ~OHCD_ENDPOINT_FLAG_PAUSING;
                endpoint->HcEndpointDescriptor.Control.Skip = 0;
            }
        }
    }//Loop over all URBs pending cancel
    DeviceExtension->PendingCancels = stillPending;
    return stillPending ? TRUE : FALSE;
}


// Address: 0x001C2C99
// Status: matching
extern "C" void __fastcall OHCD_fCleanEndpointTDs(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    UCHAR done = FALSE;

    while (!done) {
        ULONG head = Endpoint->HcEndpointDescriptor.HeadPHaltCarry;
        ULONG current = head & ~0xF;
        OHCD_TRANSFER_DESCRIPTOR *td;

        if (current == 0) {
            break;
        }
        td = (OHCD_TRANSFER_DESCRIPTOR *)(OHCD_GlobalPool.VirtualToPhysical + current);
        if (current != Endpoint->HcEndpointDescriptor.TailP) {
            td->HcTransferDescriptor.ConditionCode |= 0xF;
            Endpoint->HcEndpointDescriptor.HeadPHaltCarry = (td->HcTransferDescriptor.NextTD & ~0xF) | (Endpoint->HcEndpointDescriptor.HeadPHaltCarry & 0xF);
            OHCD_fProcessDoneTD(DeviceExtension, td);
        } else {
            Endpoint->HcEndpointDescriptor.TailP = 0;
            Endpoint->HcEndpointDescriptor.HeadPHaltCarry = head & 0xF;
            OHCD_PoolFreeTD(td);
            done = TRUE;
        }
    }
}

// Address: 0x001C2CEF
// Status: matching
// The next abort URB is read from HcdUrbLink (+0x24) but written to HcdNextAbort (+0x14); the original is inconsistent
// (OHCD_fAbortEndpoint also links at +0x14) and the source reproduces it.
extern "C" BOOLEAN __fastcall OHCD_fProcessAbortPendingList(OHCD_DEVICE_EXTENSION *DeviceExtension, ULONG CurrentFrame)
{
    URB *stillPending = NULL;

    while (DeviceExtension->PendingAborts != NULL) {
        URB *urb = DeviceExtension->PendingAborts;
        OHCD_ENDPOINT *endpoint;

        DeviceExtension->PendingAborts = urb->CommonTransfer.Hca.HcdUrbLink;
        endpoint = (OHCD_ENDPOINT *)urb->AbortEndpoint.EndpointHandle;
        if (CurrentFrame < endpoint->PauseFrame) {
            urb->AbortEndpoint.HcdNextAbort = stillPending;
            stillPending = urb;
        } else if (endpoint->Flags & 0x40) {
            endpoint->PauseFrame = CurrentFrame + 1;
            endpoint->Flags &= ~0x40;
            urb->AbortEndpoint.HcdNextAbort = stillPending;
            stillPending = urb;
        } else {
            OHCD_fCleanEndpointTDs(DeviceExtension, endpoint);
            if (--endpoint->PendingPauseCount == 0) {
                endpoint->Flags &= ~0x20;
                endpoint->HcEndpointDescriptor.Control.Skip = 0;
            }
            urb->Header.Status = 0;
            USBD_CompleteRequest(urb);
        }
    }
    DeviceExtension->PendingAborts = stillPending;
    return stillPending ? TRUE : FALSE;
}

// Address: 0x001C2D76
// Status: matching
extern "C" BOOLEAN __fastcall OHCD_fProcessClosePendingList(OHCD_DEVICE_EXTENSION *DeviceExtension, ULONG CurrentFrame)
{
    URB *notClosedYet = NULL;

    while (DeviceExtension->PendingCloses != NULL) {
        URB *urb = DeviceExtension->PendingCloses;
        OHCD_ENDPOINT *endpoint;

        DeviceExtension->PendingCloses = urb->CloseEndpoint.HcdNextClose;
        endpoint = (OHCD_ENDPOINT *)urb->CloseEndpoint.EndpointHandle;
        if (CurrentFrame < endpoint->PauseFrame) {
            urb->CloseEndpoint.HcdNextClose = notClosedYet;
            notClosedYet = urb;
        } else if (endpoint->Flags & 0x40) {
            endpoint->Flags &= ~0x40;
            urb->CloseEndpoint.HcdNextClose = notClosedYet;
            notClosedYet = urb;
        } else if (urb->Header.Function == URB_FUNCTION_ISOCH_CLOSE_ENDPOINT) {
            OHCD_fIsochCompleteCloseEndpoint(DeviceExtension, urb);
        } else {
            OHCD_fCleanEndpointTDs(DeviceExtension, endpoint);
            if (urb->CloseEndpoint.DataToggleBits != NULL) {
                ULONG mask = 1 << endpoint->HcEndpointDescriptor.Control.EndpointAddress;

                if (endpoint->HcEndpointDescriptor.Control.Direction == 2) {
                    mask <<= 16;
                }
                if (endpoint->HcEndpointDescriptor.HeadPHaltCarry & 2) {
                    *urb->CloseEndpoint.DataToggleBits |= mask;
                } else {
                    *urb->CloseEndpoint.DataToggleBits &= ~mask;
                }
            }
            endpoint->Next = OHCD_GlobalPool.FreeEndpoints;
            OHCD_GlobalPool.FreeEndpoints = endpoint;
            urb->Header.Status = 0;
            USBD_CompleteRequest(urb);
        }
    }
    DeviceExtension->PendingCloses = notClosedYet;
    return notClosedYet ? TRUE : FALSE;
}

// Address: 0x001C2E50
// Status: matching
extern "C" void __stdcall OHCD_IsrDpc(KDPC *Dpc, PVOID DeviceExtensionPtr, PVOID Bogus1, PVOID Bogus2)
{
    OHCD_DEVICE_EXTENSION *deviceExtension = (OHCD_DEVICE_EXTENSION *)DeviceExtensionPtr;
    OHCI_OPERATIONAL_REGISTERS *registers = deviceExtension->OperationalRegisters;
    UCHAR fItemsStillPending = FALSE;
    ULONG interruptsSignaled = deviceExtension->IsrDpc_Context.InterruptsSignaled;
    ULONG currentFrame;
    OHCD_TRANSFER_DESCRIPTOR *completedTDs = NULL;

    deviceExtension->IsrDpc_Context.InterruptsSignaled = 0;
    if (interruptsSignaled & 2) {
        ULONG *doneHeadPointer = &deviceExtension->HCCA->DoneHead;
        ULONG physical = *doneHeadPointer & ~0xF;

        *doneHeadPointer = 0;
        while (physical != 0) {
            OHCD_TRANSFER_DESCRIPTOR *td = (OHCD_TRANSFER_DESCRIPTOR *)(OHCD_GlobalPool.VirtualToPhysical + physical);

            physical = td->HcTransferDescriptor.NextTD;
            td->HcTransferDescriptor.NextTDVirtual = (OHCI_TRANSFER_DESCRIPTOR *)completedTDs;
            completedTDs = td;
        }
        while (completedTDs != NULL) {
            OHCD_TRANSFER_DESCRIPTOR *td = completedTDs;

            completedTDs = (OHCD_TRANSFER_DESCRIPTOR *)td->HcTransferDescriptor.NextTDVirtual;
            if (td->HcTransferDescriptor.Format) {
                OHCD_fIsochProcessTD(deviceExtension, td);
            } else {
                OHCD_fProcessDoneTD(deviceExtension, td);
            }
        }
        interruptsSignaled &= ~2;
        registers->HcInterruptStatus = 2;
        deviceExtension->OperationalRegisters->HcCommandStatus.ul = 6;
    }
    if (interruptsSignaled & 4) {
        interruptsSignaled &= ~4;
        registers->HcInterruptStatus = 4;
        registers->HcInterruptDisable = 4;
    }
    currentFrame = OHCD_Get32BitFrameNumber(deviceExtension);
    if (OHCD_fProcessCancelPendingList(deviceExtension, currentFrame)) {
        fItemsStillPending = TRUE;
    }
    if (OHCD_fProcessAbortPendingList(deviceExtension, currentFrame)) {
        fItemsStillPending = TRUE;
    }
    if (OHCD_fProcessClosePendingList(deviceExtension, currentFrame)) {
        fItemsStillPending = TRUE;
    }
    if (fItemsStillPending) {
        deviceExtension->OperationalRegisters->HcInterruptStatus = 4;
        deviceExtension->OperationalRegisters->HcInterruptEnable = 4;
    }
    if (interruptsSignaled & 0x40) {
        OHCD_RootHubProcessInterrupt(deviceExtension);
        interruptsSignaled &= ~0x40;
        registers->HcInterruptStatus = 0x40;
    }
    if (interruptsSignaled != 0) {
        registers->HcInterruptStatus = interruptsSignaled;
    }
    registers->HcInterruptEnable = 0x80000000;
}
