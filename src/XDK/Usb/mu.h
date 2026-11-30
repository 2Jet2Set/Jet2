/* Memory unit (MU) mass storage class driver of the xapilib USB stack (mu, disk, mrb).
   Layouts from the XDK 4361 debug library CodeView types. */
#ifndef JSRF_MU_H
#define JSRF_MU_H
#include "usb.h"

typedef struct _IRP IRP, *PIRP;
typedef struct _DRIVER_OBJECT DRIVER_OBJECT;
typedef struct _DEVICE_OBJECT DEVICE_OBJECT;
typedef struct _MU_DEVICE_EXTENSION MU_DEVICE_EXTENSION, *PMU_DEVICE_EXTENSION;
typedef struct _STRING { USHORT Length; USHORT MaximumLength; char *Buffer; } STRING, ANSI_STRING;
typedef struct _KDEVICE_QUEUE { short Type; UCHAR Size; UCHAR Busy; LIST_ENTRY DeviceListHead; } KDEVICE_QUEUE;
struct _DEVICE_OBJECT {
    short Type; USHORT Size; LONG ReferenceCount; DRIVER_OBJECT *DriverObject; DEVICE_OBJECT *MountedOrSelfDevice;
    IRP *CurrentIrp; ULONG Flags; PVOID DeviceExtension; UCHAR DeviceType; UCHAR StartIoFlags; char StackSize;
    UCHAR DeletePending; ULONG SectorSize; ULONG AlignmentRequirement; KDEVICE_QUEUE DeviceQueue; KEVENT DeviceLock;
    ULONG StartIoKey;
};
struct _DRIVER_OBJECT {
    void (__stdcall *DriverStartIo)(DEVICE_OBJECT *, IRP *);
    void (__stdcall *DriverDeleteDevice)(DEVICE_OBJECT *);
    LONG (__stdcall *DriverDismountVolume)(DEVICE_OBJECT *);
    LONG (__stdcall *MajorFunction[14])(DEVICE_OBJECT *, IRP *);
};
typedef struct _DISK_GEOMETRY { LARGE_INTEGER Cylinders; ULONG MediaType; ULONG TracksPerCylinder; ULONG SectorsPerTrack; ULONG BytesPerSector; } DISK_GEOMETRY, *PDISK_GEOMETRY;
typedef struct _PARTITION_INFORMATION {
    LARGE_INTEGER StartingOffset;
    LARGE_INTEGER PartitionLength;
    ULONG HiddenSectors;
    ULONG PartitionNumber;
    UCHAR PartitionType;
    BOOLEAN BootIndicator;
    BOOLEAN RecognizedPartition;
    BOOLEAN RewritePartition;
} PARTITION_INFORMATION, *PPARTITION_INFORMATION;
typedef struct _VERIFY_INFORMATION { LARGE_INTEGER StartingOffset; ULONG Length; } VERIFY_INFORMATION, *PVERIFY_INFORMATION;

#define IOCTL_DISK_GET_DRIVE_GEOMETRY 0x00070000
#define IOCTL_DISK_GET_PARTITION_INFO 0x00074004
#define IOCTL_DISK_VERIFY 0x00070014

#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#define STATUS_PENDING ((NTSTATUS)0x00000103L)
#define STATUS_DATA_ERROR ((NTSTATUS)0xC000003EL)
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#define STATUS_INVALID_DEVICE_REQUEST ((NTSTATUS)0xC0000010L)
#define IO_NO_INCREMENT 0

/* Kernel I/O structures as used by the memory unit disk driver (4134 layouts). */
#pragma pack(push, 4)
typedef struct _IO_STACK_LOCATION {
    UCHAR MajorFunction; UCHAR MinorFunction; UCHAR Flags; UCHAR Control;
    union {
        struct { ULONG Length; ULONG BufferOffset; LARGE_INTEGER ByteOffset; } Read;
        struct { ULONG Length; ULONG BufferOffset; LARGE_INTEGER ByteOffset; } Write;
        struct { ULONG OutputBufferLength; PVOID InputBuffer; ULONG InputBufferLength; ULONG IoControlCode; } DeviceIoControl;
    } Parameters;
    DEVICE_OBJECT *DeviceObject;
    PVOID FileObject;
    PVOID CompletionRoutine;
    PVOID Context;
} IO_STACK_LOCATION, *PIO_STACK_LOCATION;
#pragma pack(pop)
struct _IRP {
    short Type; USHORT Size; ULONG Flags; LIST_ENTRY ThreadListEntry;
    struct { LONG Status; ULONG Information; } IoStatus;
    char StackCount; char CurrentLocation; UCHAR PendingReturned; UCHAR Cancel;
    PVOID UserIosb; PVOID UserEvent; ULONGLONG Overlay;
    PVOID UserBuffer; PVOID SegmentArray; ULONG LockedBufferLength;
    struct {
        ULONG DriverContext[5]; PVOID Thread; LIST_ENTRY ListEntry; IO_STACK_LOCATION *CurrentStackLocation; PVOID OriginalFileObject;
    } Tail;
};
typedef struct _READ_CAPACITY_DATA { ULONG LogicalBlockAddress; USHORT LogicalBlocksPerMediaBlock; USHORT BytesPerLogicalBlock; } READ_CAPACITY_DATA;
#define NT_ERROR(Status) (((ULONG)(Status) >> 30) == 3)

#pragma pack(push, 1)
/* scsi.h's command descriptor block: the form the memory unit uses. */
typedef union _CDB {
    struct _CDB10 {
        UCHAR OperationCode;
        UCHAR RelativeAddress : 1;
        UCHAR Reserved1 : 2;
        UCHAR ForceUnitAccess : 1;
        UCHAR DisablePageOut : 1;
        UCHAR LogicalUnitNumber : 3;
        union {
            struct {
                UCHAR LogicalBlockByte0;
                UCHAR LogicalBlockByte1;
                UCHAR LogicalBlockByte2;
                UCHAR LogicalBlockByte3;
            };
            ULONG LogicalBlock;
        };
        UCHAR Reserved2;
        union {
            struct {
                UCHAR TransferBlocksMsb;
                UCHAR TransferBlocksLsb;
            };
            USHORT TransferBlocks;
        };
        UCHAR Control;
    } CDB10, *PCDB10;
    ULONG AsUlong[4];
    UCHAR AsByte[16];
} CDB, *PCDB;

#define SCSIOP_READ_CAPACITY       0x25
#define SCSIOP_READ                0x28
#define SCSIOP_WRITE               0x2A
#define SCSIOP_VERIFY              0x2F

typedef struct _CBW {
    ULONG dCBWSignature; ULONG dCBWTag; ULONG dCBWDataTransferLength; UCHAR bCBWFlags; UCHAR bCBWLUN; UCHAR bCDBLength;
    union
    {
        UCHAR   CBWCDB[16];
        CDB     Cdb;
    };
} CBW, *PCBW;
typedef struct _CSW { ULONG dCSWSignature; ULONG dCSWTag; ULONG dCSWDataResidue; UCHAR bCSWStatus; } CSW;
#pragma pack(pop)

typedef struct _MU_INSTANCE {
    IUsbDevice *Device; UCHAR InterfaceNumber; UCHAR BulkInEndpointAddress; UCHAR BulkOutEndpointAddress; UCHAR AddRemoveCount;
    MU_DEVICE_EXTENSION *DeviceExtension;
} MU_INSTANCE;
typedef struct _MU_REQUEST_BLOCK {
    UCHAR *DataBuffer; ULONG TransferLength;
    void (__stdcall *CompletionRoutine)(MU_DEVICE_EXTENSION *, LONG);
    USHORT TimeOutValue; UCHAR Retries; UCHAR Flags; ULONG UserStartOffset; ULONG UserEndOffset;
    CBW Cbw; CSW Csw;
    union { LONG FailedStatus; ULONG BytesSubmitted; };
    KTIMER Timer; KDPC TimeoutDpcObject;
} MU_REQUEST_BLOCK, *PMU_REQUEST_BLOCK;

#define MRB_VERIFY_TIMEOUT_PER_64K            (100)
#define MRB_CALC_VERIFY_TIMEOUT(VerifyLength) ((USHORT)(MRB_VERIFY_TIMEOUT_PER_64K*((VerifyLength) >> 16)))
#define MRB_MAXIMUM_RETRIES                    2

#define MRB_TIMEOUT_UNIT                      (-100000)
#define MRB_STANDARD_TIMEOUT                  (8)
#define MRB_DATA_TIMEOUT                      (15)
#define MRB_RESET_TIMEOUT                     (10)
#define MRB_READ_CAPACITY_TIMEOUT             (10)

#define MRB_FLAGS_NO_DATA_TRANSFER  0x00
#define MRB_FLAGS_DATA_IN           0x01
#define MRB_FLAGS_DATA_OUT          0x02
#define MRB_FLAGS_SPLIT_WRITE       0x04
struct _MU_DEVICE_EXTENSION {
    DEVICE_OBJECT *DeviceObject; ULONG DeviceObjectNumber;
    union { MU_INSTANCE *MuInstance; MU_DEVICE_EXTENSION *NextFree; };
    ULONG DeviceFlags; IRP *PendingIrp; ULONG IrpCount; ULONG InitialWriteByteCount; ULONG FinalWriteByteCount;
    PVOID BulkInEndpointHandle; PVOID BulkOutEndpointHandle;
    MU_REQUEST_BLOCK Mrb;
    URB Urb;
    URB_BULK_OR_INTERRUPT_TRANSFER BulkUrbSecondary;
    URB_CLOSE_ENDPOINT CloseEndpointUrb;
    KEVENT CloseEvent;
    DISK_GEOMETRY DiskGeometry;
    ULONG LogicalBlockShift; ULONG Pad15C; LARGE_INTEGER PartitionLength; ULONG MediaBlockSize; ULONG Pad16C;
};
typedef struct _MU_DRIVER_EXTENSION {
    MU_DEVICE_EXTENSION *DeviceObjectFreeList;
    LIST_ENTRY PartialRequestQueue;
    UCHAR WriteBuffer[12288];
    MU_INSTANCE *Nodes;
} MU_DRIVER_EXTENSION;
extern MU_DRIVER_EXTENSION MU_DriverExtension;

#define SET_FLAG(Flags, Bit)    ((Flags) |= (Bit))
#define CLEAR_FLAG(Flags, Bit)  ((Flags) &= ~(Bit))
#define TEST_FLAG(Flags, Bit)   ((Flags) & (Bit))
#define TEST_ALL_FLAGS(Flags, Bits) ((Bits) == ((Flags) & (Bits)))

#define DF_PENDING_CLOSE           0x00000001
#define DF_PENDING_REMOVE          0x00000002
#define DF_REMOVED                 0x00000004
#define DF_MRB_TIMER_RUNNING       0x00000100
#define DF_PRIMARY_URB_PENDING     0x00000200
#define DF_SECONDARY_URB_PENDING   0x00000400
#define DF_ERROR_PENDING           0x00000800
#define DF_ANY_URB_PENDING (DF_PRIMARY_URB_PENDING|DF_SECONDARY_URB_PENDING)
#define DF_ENDPOINT_FLAGS          0x000F0000

/* A write that is not aligned to the media block: which portions it has, and the step it is at. */
#define MU_WRITE_HAS_INITIAL_PORTION 0x02000000
#define MU_WRITE_HAS_FINAL_PORTION   0x04000000
#define MU_WRITE_HAS_MIDDLE_PORTION  0x08000000
#define MU_WRITE_STATE_START         0x10000000
#define MU_WRITE_STATE_INITIAL_READ  0x20000000
#define MU_WRITE_STATE_INITIAL_WRITE 0x30000000
#define MU_WRITE_STATE_FINAL_READ    0x40000000
#define MU_WRITE_STATE_FINAL_WRITE   0x50000000
#define MU_WRITE_STATE_DONE          0x60000000
#define MU_WRITE_STATE_BITS          0xF0000000
#define MU_WRITE_STATE_INCREMENT     0x10000000
#define MU_WRITE_STATE_MIDDLE_START        0x10000000
#define MU_WRITE_STATE_MIDDLE_READ_BEFORE  0x20000000
#define MU_WRITE_STATE_MIDDLE_READ_AFTER   0x30000000
#define MU_WRITE_STATE_MIDDLE_WRITE        0x40000000
#define MU_WRITE_STATE_MIDDLE_DONE         0x50000000
#define DF_DEFAULT_ENDPOINT_OPEN   0x00010000
#define DF_BULK_IN_ENDPOINT_OPEN   0x00020000
#define DF_BULK_OUT_ENDPOINT_OPEN  0x00040000
#define DF_CLOSING_ENDPOINTS       0x00080000
#define DF_ENDPOINTS_READY         0x00070000

/* Device flags: 1 closing for removal of the device object, 2 removal of the USB
   device pending, 4 removed, 0x80000 endpoints already being closed, 0x10000/0x20000/
   0x40000 default, bulk-in and bulk-out endpoint open. Mrb.Flags and DeviceFlags
   0x100/0x200/0x400: timeout armed, URB and secondary URB submitted. */

extern "C" {
__declspec(dllimport) PVOID __stdcall ExAllocatePool(ULONG NumberOfBytes);
__declspec(dllimport) void __stdcall ExFreePool(PVOID Pointer);
__declspec(dllimport) void __fastcall IofCompleteRequest(IRP *Irp, char PriorityBoost);
__declspec(dllimport) void __stdcall IoStartNextPacket(DEVICE_OBJECT *DeviceObject);
#define IoCompleteRequest(a, b) IofCompleteRequest(a, b)
#define IoGetCurrentIrpStackLocation(Irp) ((Irp)->Tail.CurrentStackLocation)
#define MU_COMPLETE_REQUEST(DeviceExtension, Irp, PriorityBoost) IoCompleteRequest((Irp), (PriorityBoost))
__declspec(dllimport) void __stdcall IoStartPacket(DEVICE_OBJECT *DeviceObject, IRP *Irp, ULONG *Key);
__declspec(dllimport) void __stdcall IoMarkIrpMustComplete(IRP *Irp);
__declspec(dllimport) ULONG __stdcall MmQueryAddressProtect(PVOID VirtualAddress);
__declspec(dllimport) void __stdcall MmSetAddressProtect(PVOID BaseAddress, ULONG NumberOfBytes, ULONG NewProtect);
__declspec(dllimport) BOOLEAN __stdcall HalIsResetOrShutdownPending(void);
__declspec(dllimport) KIRQL __stdcall KeRaiseIrqlToDpcLevel(void);
__declspec(dllimport) void __fastcall KfLowerIrql(KIRQL NewIrql);
__declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);
__declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, ULONG Type);
__declspec(dllimport) LONG __stdcall KeSetEvent(KEVENT *Event, LONG Increment, BOOLEAN Wait);
__declspec(dllimport) LONG __stdcall KeWaitForSingleObject(PVOID Object, ULONG WaitReason, ULONG WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Timeout);
int __cdecl sprintf(char *buffer, const char *format, ...);
}
void __fastcall MU_fStartMrb(MU_DEVICE_EXTENSION *DeviceExtension);
MU_DEVICE_EXTENSION *__stdcall MU_AcquireDeviceObject(void);
void __stdcall MU_ReleaseDeviceObject(MU_DEVICE_EXTENSION *DeviceExtension);
void __stdcall MU_MrbTimeout(KDPC *Dpc, PVOID DeferredContext, PVOID SystemArgument1, PVOID SystemArgument2);
void __stdcall MU_CloseEndpointCompletion(URB *Urb, PVOID Context);
void __fastcall MU_fCloseEndpoints(MU_DEVICE_EXTENSION *DeviceExtension);
extern "C" void __stdcall MU_CloseDeviceObject(ULONG Port, ULONG Slot);

#endif
