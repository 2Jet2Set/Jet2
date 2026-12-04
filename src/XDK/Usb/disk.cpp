// CompileFlags: /O1giy /Ob1 /Gz /Gy
/* xapilib disk.c: memory unit disk driver (read, write, verify, drive capacity and
   the I/O completion routines of the mass storage request block). Hand decompiled
   from the 4134 XBE; names, layouts and signatures from the XDK 4361 debug library.
   A write that is not aligned to the media block is done as up to five steps whose
   state lives in the top nibble of DeviceFlags (see MU_DiskWriteBuildPartialRequest):
   read the head block (0x2), write the head (0x3), read the tail block (0x4), write
   the tail (0x5), done (0x6); DeviceFlags bits 0x02000000/0x04000000/0x08000000 say a
   partial head, a partial tail, or a transfer inside one block. Partial writes are
   serialized through MU_DriverExtension.PartialRequestQueue and share the 12 KiB
   WriteBuffer. Compiled with /Ob1: the word ReverseEndian is inlined in the original (the
   dword one is a real function).
   MU_DiskWriteBuildMiddlePartialRequest treats DeviceExtension as
   address-taken (the other two that did are written with an `mrb` pointer now, which is what does it): every store through it is assumed to change it, so fields are reloaded
   after each store (lea of a field address and reloads through it, flag updates as
   read-modify-write of memory, no loads hoisted above stores). Taking the parameter's
   address in a dead local reproduces that exactly; the construct that did it in the
   original is not known (in MU_fDiskVerify a store through a CDB pointer has the same
   effect and replaced the exposure local,). The dword ReverseEndian, IsPowerOf2 and WhichBit are
   __inline functions that /Ob1 left out of line: their callers treat them as calls that
   clobber ecx and edx (the value of a same-unit non-inline callee would be kept in ecx
   across the call), which is what the original's reloads after those calls show. */
#include "segments.h"
#include "mu.h"

// Layout: stand-in (the C library's functions declared by hand in the file)
extern "C" void *__cdecl memset(void *, int, unsigned int);
extern "C" void *__cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memset, memcpy)


#define MU_CORRUPT_SECTOR_PATTERN "951F0EF630DC46d9_CORRUPT_SECTOR"

// Layout: stand-in (the kernel header's list macros copied into the file)
#define RemoveEntryList(Entry) {     LIST_ENTRY *_EX_Blink; LIST_ENTRY *_EX_Flink;     _EX_Flink = (Entry)->Flink; _EX_Blink = (Entry)->Blink;     _EX_Blink->Flink = _EX_Flink; _EX_Flink->Blink = _EX_Blink; }

#define InsertHeadList(ListHead, Entry) {     LIST_ENTRY *_EX_Flink; LIST_ENTRY *_EX_ListHead;     _EX_ListHead = (ListHead); _EX_Flink = _EX_ListHead->Flink;     (Entry)->Flink = _EX_Flink; (Entry)->Blink = _EX_ListHead;     _EX_Flink->Blink = (Entry); _EX_ListHead->Flink = (Entry); }
#define InsertTailList(ListHead, Entry) {     LIST_ENTRY *_EX_Blink; LIST_ENTRY *_EX_ListHead;     _EX_ListHead = (ListHead); _EX_Blink = _EX_ListHead->Blink;     (Entry)->Flink = _EX_ListHead; (Entry)->Blink = _EX_Blink;     _EX_Blink->Flink = (Entry); _EX_ListHead->Blink = (Entry); }

#define IsListEmpty(ListHead) ((ListHead)->Flink == (ListHead))
#define RemoveHeadList(ListHead)     (ListHead)->Flink;    {RemoveEntryList((ListHead)->Flink)}

// Layout: stand-in (a second set of names for the write states that mu.h names)
#define MU_WRITE_STATE_MASK 0xF0000000
#define MU_WRITE_STATE_1 0x10000000
#define MU_WRITE_STATE_2 0x20000000
#define MU_WRITE_STATE_3 0x30000000
#define MU_WRITE_STATE_4 0x40000000
#define MU_WRITE_STATE_5 0x50000000
#define MU_WRITE_STATE_6 0x60000000

// Address: 0x001BEB15
// Status: matching
// Symbol: ?ReverseEndian@@YGKK@Z
__inline ULONG __stdcall ReverseEndian(ULONG Data)
{
    ULONG RetData;

    ((PUCHAR)&RetData)[0] = ((PUCHAR)&Data)[3];
    ((PUCHAR)&RetData)[1] = ((PUCHAR)&Data)[2];
    ((PUCHAR)&RetData)[2] = ((PUCHAR)&Data)[1];
    ((PUCHAR)&RetData)[3] = ((PUCHAR)&Data)[0];
    return RetData;
}

__inline USHORT ReverseEndian(USHORT Data)
{
    USHORT RetData;

    ((PUCHAR)&RetData)[0] = ((PUCHAR)&Data)[1];
    ((PUCHAR)&RetData)[1] = ((PUCHAR)&Data)[0];
    return RetData;
}

// Address: 0x001BEB35
// Status: matching
// Quality: stand-in (STATUS_PENDING, the failure status and the removal flags are bare numbers)
LONG __stdcall MU_InternalIo(DEVICE_OBJECT *DeviceObject, IRP *Irp)
{
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)DeviceObject->DeviceExtension;
    LONG status = 0x103;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    if (deviceExtension->DeviceFlags & 6) {
        status = 0xC000009D;
        Irp->IoStatus.Status = status;
        IofCompleteRequest(Irp, 0);
    } else {
        Irp->Tail.CurrentStackLocation->Control |= 1;
        IoStartPacket(DeviceObject, Irp, NULL);
    }
    KfLowerIrql(oldIrql);
    return status;
}

// Address: 0x001BEB8F
// Status: matching
// Quality: stand-in (the request is completed with a bare 0 where the driver's own completion macro stands elsewhere)
void __stdcall MU_DiskIoComplete(MU_DEVICE_EXTENSION *DeviceExtension, LONG Status)
{
    DeviceExtension->PendingIrp->IoStatus.Status = Status;
    if (NT_ERROR(Status)) {
        DeviceExtension->PendingIrp->IoStatus.Information = 0;
    } else {
        DeviceExtension->PendingIrp->IoStatus.Information = DeviceExtension->Mrb.TransferLength;
    }
    IofCompleteRequest(DeviceExtension->PendingIrp, 0);
    IoStartNextPacket(DeviceExtension->DeviceObject);
}

// Address: 0x001BEBCF
// Status: matching
// Quality: stand-in (the IRP is recovered from its list entry by hand arithmetic)
void __stdcall MU_DiskWriteStartNextPartialRequest(void)
{
    IRP *irp;
    MU_DEVICE_EXTENSION *deviceExtension;

    if (MU_DriverExtension.PartialRequestQueue.Flink != &MU_DriverExtension.PartialRequestQueue) {
        irp = (IRP *)((PUCHAR)MU_DriverExtension.PartialRequestQueue.Flink - (ULONG)&((IRP *)0)->Tail.ListEntry);
        deviceExtension = (MU_DEVICE_EXTENSION *)irp->Tail.CurrentStackLocation->DeviceObject->DeviceExtension;
        deviceExtension->Mrb.CompletionRoutine(deviceExtension, 0);
    }
}

// Address: 0x001BEBEB
// Status: matching
// Quality: stand-in (the page size and the pattern's length are bare numbers)
void __fastcall MU_fMarkWriteBufferCorrupt(MU_REQUEST_BLOCK *Mrb)
{
    ULONG offset;

    for (offset = 0; offset < Mrb->TransferLength; offset += 0x1000) {
        memcpy(Mrb->DataBuffer + offset, MU_CORRUPT_SECTOR_PATTERN, 32);
    }
}

// Address: 0x001BEC12
// Status: matching
__inline int __stdcall IsPowerOf2(ULONG data)
{
    return data > 1 && (data & (data - 1)) == 0;
}

// Address: 0x001BEC2C
// Status: matching
// Quality: stand-in (the mask starts at 0 and is incremented at once, only to steer the register setup)
__inline UCHAR __stdcall WhichBit(ULONG data)
{
    ULONG mask = 0;
    UCHAR bit = 0;

    mask++;
    do {
        if (data & mask) {
            break;
        }
        bit++;
        mask <<= 1;
    } while (bit < 32);
    return bit;
}

// Address: 0x001BEC42
// Status: matching
// Quality: stand-in (the partition information is filled by word and byte index, the control codes are bare numbers, and the swapped word is widened to dodge a helper call)
// bytesPerLogicalBlock is a ULONG holding the swapped word: with a USHORT the 64-bit
// product goes through _allmul, with a ULONG it is the widening 'mul ecx' of the original.
void __stdcall MU_DiskReadCapacityCompletion(MU_DEVICE_EXTENSION *DeviceExtension, LONG Status)
{
    READ_CAPACITY_DATA *readCapacityBuffer = (READ_CAPACITY_DATA *)DeviceExtension->Mrb.DataBuffer;
    IO_STACK_LOCATION *irpStack = DeviceExtension->PendingIrp->Tail.CurrentStackLocation;
    IRP *irp = DeviceExtension->PendingIrp;
    ULONG bytesPerLogicalBlock;
    ULONG mediaBlockSize;
    ULONG logicalBlockCount;
    ULONGLONG totalCapacity;

    if (NT_ERROR(Status)) {
        irp->IoStatus.Information = 0;
        DeviceExtension->PendingIrp->IoStatus.Status = Status;
    } else {
        bytesPerLogicalBlock = ReverseEndian((USHORT)readCapacityBuffer->BytesPerLogicalBlock);
        mediaBlockSize = ReverseEndian((USHORT)readCapacityBuffer->LogicalBlocksPerMediaBlock) * bytesPerLogicalBlock;
        logicalBlockCount = ReverseEndian(readCapacityBuffer->LogicalBlockAddress) + 1;
        totalCapacity = (ULONGLONG)logicalBlockCount * bytesPerLogicalBlock;
        if (mediaBlockSize == 0) {
            mediaBlockSize = 0x2000;
        }
        if (IsPowerOf2(bytesPerLogicalBlock) && bytesPerLogicalBlock <= 0x1000 && mediaBlockSize <= 0x4000
            && (mediaBlockSize & 0xFFF) == 0 && logicalBlockCount != 0 && totalCapacity >= mediaBlockSize
            && totalCapacity <= 0x100000000) {
            DeviceExtension->PartitionLength.QuadPart = totalCapacity;
            DeviceExtension->MediaBlockSize = mediaBlockSize;
            DeviceExtension->LogicalBlockShift = WhichBit(bytesPerLogicalBlock);
            DeviceExtension->DiskGeometry.MediaType = 0xC;
            DeviceExtension->DiskGeometry.Cylinders.QuadPart = totalCapacity / mediaBlockSize;
            DeviceExtension->DiskGeometry.TracksPerCylinder = 1;
            DeviceExtension->DiskGeometry.SectorsPerTrack = mediaBlockSize >> 12;
            DeviceExtension->DiskGeometry.BytesPerSector = 0x1000;
            switch (irpStack->Parameters.DeviceIoControl.IoControlCode) {
            case 0x70000:
                memcpy(irp->UserBuffer, &DeviceExtension->DiskGeometry, sizeof(DISK_GEOMETRY));
                DeviceExtension->PendingIrp->IoStatus.Information = sizeof(DISK_GEOMETRY);
                DeviceExtension->PendingIrp->IoStatus.Status = 0;
                break;
            case 0x74004: {
                ULONG *partitionInformation = (ULONG *)irp->UserBuffer;

                memset(partitionInformation, 0, 32);
                partitionInformation[2] = DeviceExtension->PartitionLength.LowPart;
                partitionInformation[3] = DeviceExtension->PartitionLength.HighPart;
                ((PUCHAR)partitionInformation)[0x1A] = 1;
                DeviceExtension->PendingIrp->IoStatus.Information = 32;
                DeviceExtension->PendingIrp->IoStatus.Status = 0;
                break;
            }
            }
        } else {
            irp->IoStatus.Information = 0;
            DeviceExtension->PendingIrp->IoStatus.Status = 0xC000014F;
        }
    }
    ExFreePool(readCapacityBuffer);
    IofCompleteRequest(DeviceExtension->PendingIrp, 0);
    IoStartNextPacket(DeviceExtension->DeviceObject);
}

// Address: 0x001BEE28
// Status: matching
// Quality: stand-in (the opcode is stored once ahead of the clear of the CDB, only to make the compiler reload through the pointer)
// Handles IOCTL_DISK_VERIFY.
void __fastcall MU_fDiskVerify(PMU_DEVICE_EXTENSION DeviceExtension, PIRP Irp)
{
    PIO_STACK_LOCATION irpStack = IoGetCurrentIrpStackLocation(Irp);
    PVERIFY_INFORMATION verifyInfo = (PVERIFY_INFORMATION)irpStack->Parameters.DeviceIoControl.InputBuffer;
    PMU_REQUEST_BLOCK    mrb = &DeviceExtension->Mrb;
    ULONG         logicalBlockOffset;
    USHORT        logicalBlockCount;

    //
    // Verify sectors
    //
    mrb->Cbw.Cdb.CDB10.OperationCode = SCSIOP_VERIFY;

    //
    // Convert byte offset to logical block offset.
    //
    logicalBlockOffset = (ULONG)(verifyInfo->StartingOffset.QuadPart >> DeviceExtension->LogicalBlockShift);

    //
    // Convert ULONG byte count to USHORT sector count.
    //
    logicalBlockCount = (USHORT)(verifyInfo->Length >> DeviceExtension->LogicalBlockShift);

    //
    // Fill out the mrb
    //
    mrb->DataBuffer = NULL;
    mrb->TransferLength = 0;
    mrb->CompletionRoutine = MU_DiskIoComplete;
    mrb->TimeOutValue = MRB_CALC_VERIFY_TIMEOUT(verifyInfo->Length);
    mrb->Retries = MRB_MAXIMUM_RETRIES;
    mrb->Flags = MRB_FLAGS_NO_DATA_TRANSFER;

    //
    //  Fill out the CDB
    //
    RtlZeroMemory(&mrb->Cbw.Cdb, sizeof(CDB));
    mrb->Cbw.Cdb.CDB10.OperationCode = SCSIOP_VERIFY;

    //
    // Move little endian values into CDB in big endian format.
    //
    mrb->Cbw.Cdb.CDB10.LogicalBlock = ReverseEndian(logicalBlockOffset);
    mrb->Cbw.Cdb.CDB10.TransferBlocks = ReverseEndian(logicalBlockCount);

    //
    //  Submit the MRB
    //
    MU_fStartMrb(DeviceExtension);
    return;
}

// Address: 0x001BEEA9
// Status: matching
// Quality: stand-in (the pattern's first word, "FAIL", STATUS_DATA_ERROR and the protection bits are bare numbers)
// The first pattern dword is compared as a constant and the rest in a do/while on
// i != 8; the "FAIL" fill counts the same i back down. Written 2 == (protect & 6): the
// usual operand order gives 'and al, 6' where the original has 'and eax, 6'.
// A page that starts with the corrupt-sector pattern is reported as STATUS_DATA_ERROR
// (0xC000003E, when the read itself succeeded) and replaced with "FAIL" in its first 32
// bytes; read-only pages are made writable around the store.
void __stdcall MU_DiskReadComplete(MU_DEVICE_EXTENSION *DeviceExtension, LONG Status)
{
    UCHAR *buffer = DeviceExtension->Mrb.DataBuffer;
    UCHAR *bufferEnd = buffer + DeviceExtension->Mrb.TransferLength;
    ULONG protect;
    ULONG savedProtect;
    ULONG i;

    for (; buffer < bufferEnd; buffer += 0x1000) {
        i = 0;
        if (*(ULONG *)buffer == 0x46313539) {
            do {
                i++;
            } while (i != 8 && ((ULONG *)buffer)[i] == ((ULONG *)MU_CORRUPT_SECTOR_PATTERN)[i]);
            if (i == 8) {
                protect = MmQueryAddressProtect(buffer);
                savedProtect = 0xFFFFFFFF;
                if (Status >= 0) {
                    Status = 0xC000003E;
                }
                if (2 == (protect & 6)) {
                    savedProtect = (protect & ~2) | 4;
                    MmSetAddressProtect(buffer, 0x20, savedProtect);
                }
                while (i != 0) {
                    i--;
                    ((ULONG *)buffer)[i] = 0x4C494146;
                }
                if (savedProtect != 0xFFFFFFFF) {
                    MmSetAddressProtect(buffer, 0x20, protect);
                }
            }
        }
    }
    MU_DiskIoComplete(DeviceExtension, Status);
}

// Address: 0x001BEF77
// Status: matching
// Completion routine of each step of a partial write: read the head block, write it with the
// user's data, read the tail block, write it, complete the request.
void __stdcall MU_DiskWriteBuildPartialRequest(PMU_DEVICE_EXTENSION DeviceExtension, NTSTATUS Status)
{
        PIRP irp = DeviceExtension->PendingIrp;
        PIO_STACK_LOCATION irpStack = IoGetCurrentIrpStackLocation(irp);
        ULONG  byteOffset;
        ULONG  writeState = DeviceExtension->DeviceFlags&MU_WRITE_STATE_BITS;

        //
        //  Move to the next step, skipping the portions the write does not have.
        //
        if(NT_SUCCESS(Status))
        {
            writeState += MU_WRITE_STATE_INCREMENT;
            if(MU_WRITE_STATE_INITIAL_READ == writeState)
            {
                if(!TEST_FLAG(DeviceExtension->DeviceFlags, MU_WRITE_HAS_INITIAL_PORTION))
                {
                    writeState = MU_WRITE_STATE_FINAL_READ;
                }
            }
            if(MU_WRITE_STATE_FINAL_READ == writeState)
            {
                if(!TEST_FLAG(DeviceExtension->DeviceFlags, MU_WRITE_HAS_FINAL_PORTION))
                {
                    writeState = MU_WRITE_STATE_DONE;
                }
            }
        } else
        {
            //
            //  A block that cannot be read is written anyway, marked as corrupt.
            //
            if(
                ( (MU_WRITE_STATE_INITIAL_READ == writeState)
                  ||(MU_WRITE_STATE_FINAL_READ == writeState) ) &&
                (STATUS_DATA_ERROR == Status)
            )
            {
                MU_fMarkWriteBufferCorrupt(&DeviceExtension->Mrb);
                Status = STATUS_SUCCESS;
                writeState += MU_WRITE_STATE_INCREMENT;
            } else
            {
                writeState = MU_WRITE_STATE_DONE;
            }
        }

        CLEAR_FLAG(DeviceExtension->DeviceFlags,MU_WRITE_STATE_BITS);
        SET_FLAG(DeviceExtension->DeviceFlags,writeState);

        PMU_REQUEST_BLOCK mrb = &DeviceExtension->Mrb;
        switch(writeState)
        {
          case MU_WRITE_STATE_INITIAL_READ:
            mrb->DataBuffer = MU_DriverExtension.WriteBuffer;
            mrb->TransferLength = DeviceExtension->MediaBlockSize - DeviceExtension->InitialWriteByteCount;
            mrb->Flags = MRB_FLAGS_DATA_IN;
            mrb->Cbw.Cdb.CDB10.OperationCode = SCSIOP_READ;
            byteOffset = irpStack->Parameters.Read.ByteOffset.LowPart-mrb->TransferLength;
            break;
          case MU_WRITE_STATE_INITIAL_WRITE:
            mrb->Flags = MRB_FLAGS_DATA_OUT | MRB_FLAGS_SPLIT_WRITE;
            mrb->UserStartOffset = mrb->TransferLength;  //the UserStartOffset is the length we just read.
            mrb->UserEndOffset = DeviceExtension->MediaBlockSize; //The UserEndOffset is the end of the block
            mrb->DataBuffer = (PUCHAR)irpStack->Parameters.Read.BufferOffset;
            mrb->TransferLength = DeviceExtension->MediaBlockSize;
            mrb->Cbw.Cdb.CDB10.OperationCode = SCSIOP_WRITE;
            byteOffset = irpStack->Parameters.Read.ByteOffset.LowPart-mrb->UserStartOffset;
            break;
          case MU_WRITE_STATE_FINAL_READ:
            mrb->DataBuffer = MU_DriverExtension.WriteBuffer;
            mrb->TransferLength = DeviceExtension->MediaBlockSize - DeviceExtension->FinalWriteByteCount;
            mrb->Flags = MRB_FLAGS_DATA_IN;
            mrb->Cbw.Cdb.CDB10.OperationCode = SCSIOP_READ;
            byteOffset = irpStack->Parameters.Read.ByteOffset.LowPart +
                         irpStack->Parameters.Read.Length;
            break;
          case MU_WRITE_STATE_FINAL_WRITE:
            mrb->Flags = MRB_FLAGS_DATA_OUT | MRB_FLAGS_SPLIT_WRITE;
            mrb->UserStartOffset = 0;  //The UserStartOffset is the beginning of the write.
            mrb->UserEndOffset = DeviceExtension->FinalWriteByteCount; //The UserEndOffset is the size of the user data
            mrb->Cbw.Cdb.CDB10.OperationCode = SCSIOP_WRITE;
            mrb->DataBuffer = (PUCHAR) (irpStack->Parameters.Read.BufferOffset +
                                        irpStack->Parameters.Read.Length -
                                        DeviceExtension->FinalWriteByteCount);
            mrb->TransferLength = DeviceExtension->MediaBlockSize;
            byteOffset = irpStack->Parameters.Read.ByteOffset.LowPart +
                         irpStack->Parameters.Read.Length -
                         DeviceExtension->FinalWriteByteCount;
            break;
          case MU_WRITE_STATE_DONE:
            CLEAR_FLAG(DeviceExtension->DeviceFlags, MU_WRITE_STATE_BITS);
            RemoveHeadList(&MU_DriverExtension.PartialRequestQueue);
            irp->IoStatus.Information = irpStack->Parameters.Read.Length;
            irp->IoStatus.Status = Status;
            MU_COMPLETE_REQUEST(DeviceExtension, irp, IO_NO_INCREMENT);
            MU_DiskWriteStartNextPartialRequest();
            IoStartNextPacket(DeviceExtension->DeviceObject);
            return;
          default:
            return; //To avoid a compiler warning, without extra code.
        }

        //
        // Move little endian values into CDB in big endian format, and go.
        //
        mrb->Cbw.Cdb.CDB10.LogicalBlock = ReverseEndian(byteOffset >> DeviceExtension->LogicalBlockShift);
        mrb->Cbw.Cdb.CDB10.TransferBlocks = ReverseEndian((USHORT)(mrb->TransferLength >> DeviceExtension->LogicalBlockShift));
        MU_fStartMrb(DeviceExtension);
        return;
}

// Address: 0x001BF15D
// Status: matching
// Quality: stand-in (a dead local takes the parameter's address, only to make the compiler reload every field)
// Steps 0x2 read head block, 0x3 read tail block (after the head data in WriteBuffer),
// 0x4 write the merged block, 0x5 done. DeviceExtension is address-exposed (unit header).
void __stdcall MU_DiskWriteBuildMiddlePartialRequest(MU_DEVICE_EXTENSION *DeviceExtension, LONG Status)
{
    IRP *irp = DeviceExtension->PendingIrp;
    IO_STACK_LOCATION *irpStack = irp->Tail.CurrentStackLocation;
    ULONG state = DeviceExtension->DeviceFlags & MU_WRITE_STATE_MASK;
    ULONG lba;
    MU_DEVICE_EXTENSION **exposed = &DeviceExtension; /* see the unit header */

    if (Status >= 0) {
        state += MU_WRITE_STATE_1;
    } else if ((state == MU_WRITE_STATE_2 || state == MU_WRITE_STATE_3) && Status == 0xC000003E) {
        MU_fMarkWriteBufferCorrupt(&DeviceExtension->Mrb);
        Status = 0;
        state += MU_WRITE_STATE_1;
    } else {
        state = MU_WRITE_STATE_5;
    }
    DeviceExtension->DeviceFlags = (DeviceExtension->DeviceFlags & ~MU_WRITE_STATE_MASK) | state;
    switch (state) {
    case MU_WRITE_STATE_2:
        DeviceExtension->Mrb.Flags = 1;
        DeviceExtension->Mrb.Cbw.CBWCDB[0] = 0x28;
        DeviceExtension->Mrb.DataBuffer = MU_DriverExtension.WriteBuffer;
        DeviceExtension->Mrb.TransferLength = DeviceExtension->MediaBlockSize - DeviceExtension->InitialWriteByteCount;
        lba = irpStack->Parameters.Write.ByteOffset.LowPart - DeviceExtension->Mrb.TransferLength;
        break;
    case MU_WRITE_STATE_3:
        DeviceExtension->Mrb.DataBuffer = MU_DriverExtension.WriteBuffer + DeviceExtension->Mrb.TransferLength;
        DeviceExtension->Mrb.TransferLength = DeviceExtension->FinalWriteByteCount;
        lba = irpStack->Parameters.Write.ByteOffset.LowPart + irpStack->Parameters.Write.Length;
        break;
    case MU_WRITE_STATE_4:
        DeviceExtension->Mrb.Cbw.CBWCDB[0] = 0x2A;
        DeviceExtension->Mrb.Flags = 6;
        DeviceExtension->Mrb.UserStartOffset = DeviceExtension->MediaBlockSize - DeviceExtension->InitialWriteByteCount;
        DeviceExtension->Mrb.UserEndOffset = DeviceExtension->MediaBlockSize - DeviceExtension->FinalWriteByteCount;
        DeviceExtension->Mrb.DataBuffer = (UCHAR *)irpStack->Parameters.Write.BufferOffset;
        DeviceExtension->Mrb.TransferLength = DeviceExtension->MediaBlockSize;
        lba = irpStack->Parameters.Write.ByteOffset.LowPart - DeviceExtension->Mrb.UserStartOffset;
        break;
    case MU_WRITE_STATE_5:
        DeviceExtension->DeviceFlags &= ~MU_WRITE_STATE_MASK;
        RemoveEntryList(MU_DriverExtension.PartialRequestQueue.Flink);
        irp->IoStatus.Information = irpStack->Parameters.Write.Length;
        irp->IoStatus.Status = Status;
        IofCompleteRequest(irp, 0);
        MU_DiskWriteStartNextPartialRequest();
        IoStartNextPacket(DeviceExtension->DeviceObject);
        return;
    default:
        return;
    }
    *(ULONG *)&DeviceExtension->Mrb.Cbw.CBWCDB[2] = ReverseEndian(lba >> DeviceExtension->LogicalBlockShift);
    *(USHORT *)&DeviceExtension->Mrb.Cbw.CBWCDB[7] = ReverseEndian((USHORT)(DeviceExtension->Mrb.TransferLength >> DeviceExtension->LogicalBlockShift));
    MU_fStartMrb(DeviceExtension);
}

// Address: 0x001BF2D8
// Status: matching
// Quality: stand-in (status codes, the timeout, the flags and the opcode are bare numbers)
LONG __fastcall MU_fDiskReadDriveCapacity(MU_DEVICE_EXTENSION *DeviceExtension, IRP *Irp)
{
    PVOID readCapacityBuffer = ExAllocatePool(8);

    if (readCapacityBuffer == NULL) {
        DeviceExtension->PendingIrp->IoStatus.Information = 0;
        return 0xC000009A;
    }
    DeviceExtension->Mrb.DataBuffer = (UCHAR *)readCapacityBuffer;
    DeviceExtension->Mrb.TransferLength = 8;
    DeviceExtension->Mrb.CompletionRoutine = MU_DiskReadCapacityCompletion;
    DeviceExtension->Mrb.TimeOutValue = 10;
    DeviceExtension->Mrb.Retries = 2;
    DeviceExtension->Mrb.Flags = 1;
    memset(DeviceExtension->Mrb.Cbw.CBWCDB, 0, 16);
    DeviceExtension->Mrb.Cbw.CBWCDB[0] = 0x25;
    MU_fStartMrb(DeviceExtension);
    return 0x103;
}

// Address: 0x001BF330
// Status: matching
// Begins the writes of partial media blocks. They share one write buffer, so they are
// serialized across all memory units: the request starts at once or is queued.
void __stdcall MU_DiskStartPartialWrite(PMU_DEVICE_EXTENSION DeviceExtension, NTSTATUS Status)
{
    PIRP irp = DeviceExtension->PendingIrp;

    CLEAR_FLAG(DeviceExtension->DeviceFlags,MU_WRITE_STATE_BITS);

    //
    //  The contiguous portion failed: the whole write did.
    //
    if(NT_ERROR(Status))
    {
       irp->IoStatus.Status = Status;
       irp->IoStatus.Information = 0;
       MU_COMPLETE_REQUEST(DeviceExtension, irp, IO_NO_INCREMENT);
       IoStartNextPacket(DeviceExtension->DeviceObject);
       return;
    }

    //
    //  Set up what every step of the partial write has in common.
    //
    PMU_REQUEST_BLOCK mrb = &DeviceExtension->Mrb;
    RtlZeroMemory(&mrb->Cbw.Cdb, sizeof(CDB));
    mrb->TimeOutValue = MRB_STANDARD_TIMEOUT;
    mrb->Retries = MRB_MAXIMUM_RETRIES;
    if(TEST_FLAG(DeviceExtension->DeviceFlags,MU_WRITE_HAS_MIDDLE_PORTION))
    {
        mrb->CompletionRoutine = MU_DiskWriteBuildMiddlePartialRequest;
        SET_FLAG(DeviceExtension->DeviceFlags,MU_WRITE_STATE_MIDDLE_START);
    } else
    {
        mrb->CompletionRoutine = MU_DiskWriteBuildPartialRequest;
        SET_FLAG(DeviceExtension->DeviceFlags,MU_WRITE_STATE_START);
    }

    //
    //  Partial writes share one buffer, so they queue up: the head of the
    //  queue is the one in progress.
    //
    if (IsListEmpty(&MU_DriverExtension.PartialRequestQueue))
    {
        InsertHeadList(&MU_DriverExtension.PartialRequestQueue,
                       &irp->Tail.ListEntry);
        mrb->CompletionRoutine(DeviceExtension, STATUS_SUCCESS);
        return;
    } else {
        InsertTailList(&MU_DriverExtension.PartialRequestQueue, &irp->Tail.ListEntry);
    }
}

// Address: 0x001BF3D2
// Status: matching
// Called by MU_StartIo for IRP_MJ_DEVICE_CONTROL: drive geometry and partition information from what the
// read capacity cached (read first when it is not there yet), and verify.
void __stdcall MU_fDiskDeviceControl(PMU_DEVICE_EXTENSION DeviceExtension, PIRP Irp)
{
    NTSTATUS               status;
    PDISK_GEOMETRY         diskGeometry;
    PPARTITION_INFORMATION partitionInformation;
    PIO_STACK_LOCATION     irpStack = IoGetCurrentIrpStackLocation(Irp);

    status = STATUS_PENDING;

    switch (irpStack->Parameters.DeviceIoControl.IoControlCode)
    {
      case IOCTL_DISK_GET_DRIVE_GEOMETRY:

        diskGeometry = (PDISK_GEOMETRY)Irp->UserBuffer;

        //
        //  Answer from the cached geometry once the capacity has been read.
        //
        if (DeviceExtension->PartitionLength.QuadPart == 0)
        {
            status = MU_fDiskReadDriveCapacity(DeviceExtension,Irp);
        } else
        {
            RtlCopyMemory(diskGeometry, &DeviceExtension->DiskGeometry,
                          sizeof(DISK_GEOMETRY));
            status = STATUS_SUCCESS;
            Irp->IoStatus.Information = sizeof(DISK_GEOMETRY);
        }
        break;

      case IOCTL_DISK_GET_PARTITION_INFO:

        partitionInformation = (PPARTITION_INFORMATION)Irp->UserBuffer;
        RtlZeroMemory(partitionInformation, sizeof(PARTITION_INFORMATION));

        if (DeviceExtension->PartitionLength.QuadPart == 0) {
            status = MU_fDiskReadDriveCapacity(DeviceExtension,Irp);
        } else
        {
            partitionInformation->PartitionLength = DeviceExtension->PartitionLength;
            partitionInformation->RecognizedPartition = TRUE;
            status = STATUS_SUCCESS;
            Irp->IoStatus.Information = sizeof(PARTITION_INFORMATION);
        }
        break;

      case IOCTL_DISK_VERIFY:
        MU_fDiskVerify(DeviceExtension, Irp);
        break;

      default:
        Irp->IoStatus.Information = 0;
        status = STATUS_INVALID_DEVICE_REQUEST;
        break;
    }

    //
    //  Complete the request here unless an MRB was started for it.
    //
    if(status != STATUS_PENDING)
    {
        Irp->IoStatus.Status = status;
        MU_COMPLETE_REQUEST(DeviceExtension, Irp, IO_NO_INCREMENT);
        IoStartNextPacket(DeviceExtension->DeviceObject);
    }
    return;
}

// Address: 0x001BF4A2
// Status: matching
// Quality: stand-in (the CDB is written through casts of its bytes, and status codes, flags and opcodes are bare numbers)
void __fastcall MU_fDiskReadWrite(MU_DEVICE_EXTENSION *DeviceExtension, IRP *Irp)
{
    IO_STACK_LOCATION *irpStack = Irp->Tail.CurrentStackLocation;
    ULONG byteOffset = irpStack->Parameters.Write.ByteOffset.LowPart;
    ULONG transferLength = irpStack->Parameters.Write.Length;
    UCHAR *virtualAddress = NULL;
    ULONG blockSize;
    ULONG remainder;
    ULONG initial;

    if ((byteOffset & 0xFFF) == 0 && (transferLength & 0xFFF) == 0
        && (LONGLONG)(irpStack->Parameters.Write.ByteOffset.QuadPart + transferLength) <= DeviceExtension->PartitionLength.QuadPart) {
        if (transferLength == 0) {
            Irp->IoStatus.Status = 0;
        } else {
            if (irpStack->Flags & 0x80) {
                virtualAddress = (UCHAR *)irpStack->Parameters.Write.BufferOffset;
            } else {
                virtualAddress = (UCHAR *)Irp->UserBuffer + irpStack->Parameters.Write.BufferOffset;
            }
            irpStack->Parameters.Write.BufferOffset = (ULONG)virtualAddress;
        }
    } else {
        Irp->IoStatus.Status = 0xC000000D;
    }
    if (virtualAddress == NULL) {
        Irp->IoStatus.Information = 0;
        IofCompleteRequest(Irp, 0);
        IoStartNextPacket(DeviceExtension->DeviceObject);
        return;
    }
    memset(DeviceExtension->Mrb.Cbw.CBWCDB, 0, 16);
    if (irpStack->MajorFunction == 3) {
        blockSize = DeviceExtension->MediaBlockSize;
        remainder = byteOffset % blockSize;
        DeviceExtension->DeviceFlags &= 0xF1FFFFFF;
        if (remainder != 0) {
            initial = blockSize - remainder;
            DeviceExtension->InitialWriteByteCount = initial;
            if (initial > transferLength) {
                DeviceExtension->DeviceFlags |= 0x08000000;
                DeviceExtension->FinalWriteByteCount = initial - transferLength;
                MU_DiskStartPartialWrite(DeviceExtension, 0);
                return;
            }
            byteOffset += initial;
            virtualAddress += initial;
            transferLength -= initial;
            DeviceExtension->DeviceFlags |= 0x02000000;
        }
        remainder = transferLength % blockSize;
        if (remainder != 0) {
            transferLength -= remainder;
            DeviceExtension->DeviceFlags |= 0x04000000;
            DeviceExtension->FinalWriteByteCount = remainder;
        }
        if (transferLength == 0) {
            MU_DiskStartPartialWrite(DeviceExtension, 0);
            return;
        }
        if (DeviceExtension->DeviceFlags & 0x0E000000) {
            DeviceExtension->Mrb.CompletionRoutine = MU_DiskStartPartialWrite;
        } else {
            DeviceExtension->Mrb.CompletionRoutine = MU_DiskIoComplete;
        }
        DeviceExtension->Mrb.Flags = 2;
        DeviceExtension->Mrb.Cbw.CBWCDB[0] = 0x2A;
    } else {
        DeviceExtension->Mrb.CompletionRoutine = MU_DiskReadComplete;
        DeviceExtension->Mrb.Flags = 1;
        DeviceExtension->Mrb.Cbw.CBWCDB[0] = 0x28;
    }
    blockSize = DeviceExtension->LogicalBlockShift;
    DeviceExtension->Mrb.DataBuffer = virtualAddress;
    DeviceExtension->Mrb.TransferLength = transferLength;
    DeviceExtension->Mrb.TimeOutValue = 8;
    DeviceExtension->Mrb.Retries = 2;
    *(ULONG *)&DeviceExtension->Mrb.Cbw.CBWCDB[2] = ReverseEndian(byteOffset >> blockSize);
    *(USHORT *)&DeviceExtension->Mrb.Cbw.CBWCDB[7] = ReverseEndian((USHORT)(transferLength >> blockSize));
    MU_fStartMrb(DeviceExtension);
}

// Address: 0x001BF632
// Status: matching
// Quality: stand-in (the failure status and the major function codes are bare numbers)
void __stdcall MU_StartIo(DEVICE_OBJECT *DeviceObject, IRP *Irp)
{
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)DeviceObject->DeviceExtension;
    IO_STACK_LOCATION *irpStack = Irp->Tail.CurrentStackLocation;

    if (HalIsResetOrShutdownPending()) {
        Irp->IoStatus.Status = 0xC0000240;
        IofCompleteRequest(Irp, 0);
        IoStartNextPacket(DeviceObject);
        return;
    }
    irpStack->DeviceObject = DeviceObject;
    deviceExtension->PendingIrp = Irp;
    switch (irpStack->MajorFunction) {
    case 3:
        IoMarkIrpMustComplete(Irp);
    case 2:
        MU_fDiskReadWrite(deviceExtension, Irp);
        break;
    case 10:
        MU_fDiskDeviceControl(deviceExtension, Irp);
        break;
    }
}
