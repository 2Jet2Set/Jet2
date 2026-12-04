// CompileFlags: /O1giy /Gz /Gy
/* OHCD pool.c: endpoint and transfer-descriptor pool of the OHCI driver.
   Hand decompiled from the 4134 XBE; names and layouts from the XDK 4361 debug
   library. The pool is carved out of one contiguous, page-locked allocation:
   the HCCA page, then the isochronous and regular endpoints, then the TDs.
   The object's functions are not contiguous in the XBE: OHCD_fPoolInit is in the
   XPP init code (.XPPCINIT in the retail object), OHCD_PoolFreeTD with the other
   pool code before schedule.c. The XDK 4361 xapilib.lib pool.obj (C, with CodeView)
   holds only these and OHCD_PoolGetPhysicalAddress; the TD allocator and the quota
   debits are __inline functions of the pool header whose XBE copies come from
   transfer.obj (transfer.cpp). */
#include "segments.h"
#include "ohcd.h"

// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
extern "C" void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern "C" {
__declspec(dllimport) PVOID __stdcall MmAllocateContiguousMemory(ULONG NumberOfBytes);
__declspec(dllimport) void __stdcall MmLockUnlockBufferPages(PVOID BaseAddress, ULONG NumberOfBytes, BOOLEAN UnlockPages);
__declspec(dllimport) ULONG __stdcall MmGetPhysicalAddress(PVOID BaseAddress);
}

extern OHCD_POOL OHCD_GlobalPool;

// Address: 0x001C2403
// Status: matching
// An __inline function of the pool header (a pick-any COMDAT in pool.obj and isr.obj; the XBE
// copy is pool.obj's). VC7 does not use the register use of an inline callee in its callers:
// OHCD_fPoolInit keeps edx clobbered across the call only because this is __inline.
extern "C" __inline void __stdcall OHCD_PoolFreeTD(OHCD_TRANSFER_DESCRIPTOR *TD)
{
    TD->HcTransferDescriptor.NextTD = 0xFFFFFFFF;
    TD->HostControllerNumber = 0xFF;
    TD->NextFree = OHCD_GlobalPool.FreeTDs;
    OHCD_GlobalPool.FreeTDs = TD;
}

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD345
// Status: matching
// Carves the pool out of one contiguous, locked allocation: the HCCA page, then each
// isochronous endpoint (with its buffers) followed by its regular endpoint, the remaining
// endpoints, and as many TDs as fit (at least the TDCount asked for, the page rounding
// reserves 16 bytes per page). Extra TDs raise the quotas: half to bulk if there is a bulk
// quota, the rest to control. Local names from the XDK 4361 CodeView of pool.c.
// The retail build inlines OHCD_PoolGetPhysicalAddress (not in the XBE) for the TD
// physical addresses. poolMemory and poolEnd are ULONG addresses (poolEnd's CodeView type;
// the debug build asserts poolEnd > poolMemory). index = 0 is its own statement before the
// endpoint lists, as in the debug build's line table; written in the for, the isochronous
// buffer count is stored before poolMemory moves past the HCCA. LastTD is the last TD freed;
// with no room for any TD it would read transferDescriptor uninitialized (original defect,
// its frame slot is isochEndpointSize's).
extern "C" void __fastcall OHCD_fPoolInit(HCD_RESOURCE_REQUIREMENTS *pResourceRequirements)
{
    ULONG isochEndpointSize = pResourceRequirements->IsochMaxBuffers * sizeof(OHCI_TRANSFER_DESCRIPTOR) * 4 + sizeof(OHCD_ENDPOINT);
    ULONG poolSize;
    ULONG pageCount;
    ULONG poolMemory;
    ULONG poolEnd;
    ULONG index;
    ULONG transferDescriptorsCount;
    OHCD_TRANSFER_DESCRIPTOR *transferDescriptor;

    if (pResourceRequirements->EndpointCount < pResourceRequirements->IsochEndpointCount) {
        pResourceRequirements->EndpointCount = pResourceRequirements->IsochEndpointCount;
    }
    poolSize = pResourceRequirements->IsochEndpointCount * isochEndpointSize
             + (pResourceRequirements->TDCount + 8) * sizeof(OHCD_TRANSFER_DESCRIPTOR)
             + pResourceRequirements->EndpointCount * sizeof(OHCD_ENDPOINT);
    pageCount = (poolSize + 0xFFF) >> 12;
    if ((pageCount << 12) < poolSize + pageCount * 16) {
        pageCount++;
    }
    poolSize = pageCount << 12;

    poolMemory = (ULONG)MmAllocateContiguousMemory(poolSize);
    MmLockUnlockBufferPages((PVOID)poolMemory, poolSize, FALSE);
    OHCD_GlobalPool.VirtualToPhysical = poolMemory - MmGetPhysicalAddress((PVOID)poolMemory);
    memset((PVOID)poolMemory, 0, poolSize);
    poolEnd = poolMemory + poolSize;
    OHCD_GlobalPool.Hcca[0] = (OHCI_HCCA *)poolMemory;
    poolMemory += 0x100;

    index = 0;
    OHCD_GlobalPool.FreeEndpoints = NULL;
    OHCD_GlobalPool.IsochMaxBuffers = pResourceRequirements->IsochMaxBuffers;
    OHCD_GlobalPool.IsochFreeEndpoints = 0;
    for (; index < pResourceRequirements->IsochEndpointCount; index++) {

        *(ULONG *)poolMemory = OHCD_GlobalPool.IsochFreeEndpoints;
        OHCD_GlobalPool.IsochFreeEndpoints = poolMemory;
        poolMemory += isochEndpointSize;
        ((OHCD_ENDPOINT *)poolMemory)->Next = OHCD_GlobalPool.FreeEndpoints;
        OHCD_GlobalPool.FreeEndpoints = (OHCD_ENDPOINT *)poolMemory;
        poolMemory += sizeof(OHCD_ENDPOINT);
    }
    for (; index < pResourceRequirements->EndpointCount; index++) {
        ((OHCD_ENDPOINT *)poolMemory)->Next = OHCD_GlobalPool.FreeEndpoints;
        OHCD_GlobalPool.FreeEndpoints = (OHCD_ENDPOINT *)poolMemory;
        poolMemory += sizeof(OHCD_ENDPOINT);
    }

    transferDescriptorsCount = 0;
    OHCD_GlobalPool.FreeTDs = NULL;
    OHCD_GlobalPool.FirstTD = (OHCD_TRANSFER_DESCRIPTOR *)poolMemory;
    while (poolMemory + sizeof(OHCD_TRANSFER_DESCRIPTOR) <= poolEnd) {
        transferDescriptor = (OHCD_TRANSFER_DESCRIPTOR *)poolMemory;
        transferDescriptor->PhysicalAddress = (ULONG)transferDescriptor - OHCD_GlobalPool.VirtualToPhysical;
        OHCD_PoolFreeTD(transferDescriptor);
        poolMemory += sizeof(OHCD_TRANSFER_DESCRIPTOR);
        transferDescriptorsCount++;
    }
    OHCD_GlobalPool.LastTD = transferDescriptor;
    OHCD_GlobalPool.LostDoneHeadCount = 0;
    OHCD_GlobalPool.LostMinimumDoneListLength = 1000;
    OHCD_GlobalPool.ControlQuota = pResourceRequirements->ControlTDQuota;
    OHCD_GlobalPool.BulkQuota = pResourceRequirements->BulkTDQuota;
    if (transferDescriptorsCount > pResourceRequirements->TDCount) {
        UCHAR extra = (UCHAR)(transferDescriptorsCount - pResourceRequirements->TDCount);
        if (OHCD_GlobalPool.BulkQuota != 0) {
            UCHAR half = extra >> 1;
            OHCD_GlobalPool.BulkQuota += half;
            extra -= half;
        }
        OHCD_GlobalPool.ControlQuota += extra;
        pResourceRequirements->TDCount = transferDescriptorsCount;
    }
    OHCD_GlobalPool.ControlQuotaRemaining = OHCD_GlobalPool.ControlQuota;
    OHCD_GlobalPool.BulkQuotaRemaining = OHCD_GlobalPool.BulkQuota;
}
#pragma code_seg(".XPPCODE")
