/* OHCI host controller driver (xapilib ohcd, pool, schedule, transfer, isr, isoch,
   roothub, devsys). Layouts from the XDK 4361 debug library CodeView types. */
#ifndef JSRF_OHCD_H
#define JSRF_OHCD_H
#include "usb.h"

typedef union _OHCI_ENDPOINT_CONTROL {
    ULONG ul;
    struct {
        ULONG FunctionAddress : 7; ULONG EndpointAddress : 4; ULONG Direction : 2; ULONG Speed : 1;
        ULONG Skip : 1; ULONG Format : 1; ULONG MaximumPacketSize : 11; ULONG FutureSoftwareUse : 5;
    };
} OHCI_ENDPOINT_CONTROL;
typedef struct _OHCI_ENDPOINT_DESCRIPTOR { OHCI_ENDPOINT_CONTROL Control; ULONG TailP; ULONG HeadPHaltCarry; ULONG NextED; } OHCI_ENDPOINT_DESCRIPTOR;

/* HeadP shares its dword with the halted and toggle-carry bits. */
#define WRITE_HEADP(_endpoint_descriptor_pointer_, _HeadP_)\
            (_endpoint_descriptor_pointer_)->HeadPHaltCarry = (_HeadP_ & 0xFFFFFFF0) | \
            ((_endpoint_descriptor_pointer_)->HeadPHaltCarry & 0x0000000F);
#define READ_HEADP(_endpoint_descriptor_pointer_) ((_endpoint_descriptor_pointer_)->HeadPHaltCarry & 0xFFFFFFF0)

#define OHCI_CC_NOT_ACCESSED            0xE
#define OHCI_CC_NOT_ACCESSED2           0xF
typedef struct _OHCI_TRANSFER_DESCRIPTOR {
    ULONG FutureSoftwareUse1 : 16; ULONG Format : 1; ULONG FutureSoftwareUse2 : 1; ULONG BufferRounding : 1;
    ULONG Direction_PID : 2; ULONG DelayInterrupt : 3; ULONG DataToggle : 2; ULONG ErrorCount : 2; ULONG ConditionCode : 4;
    ULONG CurrentBufferPointer;
    union { ULONG NextTD; struct _OHCI_TRANSFER_DESCRIPTOR *NextTDVirtual; };
    ULONG BufferEnd;
} OHCI_TRANSFER_DESCRIPTOR;
typedef struct _OHCI_HCCA { ULONG InterruptTable[32]; USHORT FrameNumber; USHORT Pad1; ULONG DoneHead; UCHAR Reserved[120]; } OHCI_HCCA;

typedef struct _OHCD_ENDPOINT {
    OHCI_ENDPOINT_DESCRIPTOR HcEndpointDescriptor;
    UCHAR Flags; UCHAR EndpointType; UCHAR ScheduleIndex; UCHAR PollingInterval;
    ULONG PhysicalAddress;
    struct _OHCD_ENDPOINT *Next;
    ULONG PauseFrame;
    UCHAR PendingPauseCount; UCHAR Padding; USHORT Bandwidth; USHORT TDInUseCount;
    UCHAR QueuedUrbCount; UCHAR ProgrammedUrbCount;
    URB *PendingUrbHeadP; URB *PendingUrbTailP;
} OHCD_ENDPOINT, *POHCD_ENDPOINT;

#define OHCD_ENDPOINT_FLAG_CLOSING      0x10
#define OHCD_ENDPOINT_FLAG_PAUSING      0x20
#define OHCD_ENDPOINT_FLAG_DELAY_PAUSE  0x40
typedef struct _OHCD_TRANSFER_DESCRIPTOR {
    OHCI_TRANSFER_DESCRIPTOR HcTransferDescriptor;
    ULONG PhysicalAddress;
    union { struct _OHCD_TRANSFER_DESCRIPTOR *NextFree; OHCD_ENDPOINT *Endpoint; };
    URB *Urb;
    UCHAR Flags; UCHAR Bytes; UCHAR Type; UCHAR HostControllerNumber;
} OHCD_TRANSFER_DESCRIPTOR, *POHCD_TRANSFER_DESCRIPTOR;
typedef struct _OHCD_POOL {
    ULONG VirtualToPhysical;
    OHCI_HCCA *Hcca[1];
    OHCD_ENDPOINT *FreeEndpoints;
    OHCD_TRANSFER_DESCRIPTOR *FreeTDs;
    OHCD_TRANSFER_DESCRIPTOR *FirstTD;
    OHCD_TRANSFER_DESCRIPTOR *LastTD;
    ULONG LostDoneHeadCount;
    ULONG LostMinimumDoneListLength;
    USHORT ControlQuota; USHORT ControlQuotaRemaining; USHORT BulkQuota; USHORT BulkQuotaRemaining;
    ULONG IsochFreeEndpoints;
    ULONG IsochMaxBuffers;
} OHCD_POOL;
extern OHCD_POOL OHCD_GlobalPool;

#define OHCD_PoolTDFromPhysicalAddress(PhysicalAddress) \
            ((POHCD_TRANSFER_DESCRIPTOR)(OHCD_GlobalPool.VirtualToPhysical + (PhysicalAddress)))

typedef union _HC_CONTROL_REGISTER { ULONG ul; } HC_CONTROL_REGISTER;
typedef union _HC_COMMAND_STATUS { ULONG ul; } HC_COMMAND_STATUS;
typedef union _HC_FRAME_INTERVAL {
    ULONG ul;
    struct { ULONG FrameInterval : 14; ULONG Reserved : 2; ULONG FSLargestDataPacket : 15; ULONG FrameIntervalToggle : 1; };
} HC_FRAME_INTERVAL;
typedef struct _PCI_DEVICE_ADDRESS { UCHAR Type; UCHAR Pad[3]; ULONG Base; ULONG Length; } PCI_DEVICE_ADDRESS;
typedef struct _PCI_DEVICE_DESCRIPTOR {
    ULONG Bus; ULONG Slot; USHORT VendorID; USHORT DeviceID; UCHAR BaseClass; UCHAR SubClass; UCHAR ProgIf; UCHAR Reserved[1];
    struct {
        PCI_DEVICE_ADDRESS Address[1];
        struct { ULONG Vector; ULONG Affinity; UCHAR Irql; } Interrupt;
    } ResourceData;
} PCI_DEVICE_DESCRIPTOR;
typedef struct _KINTERRUPT {
    BOOLEAN (__stdcall *ServiceRoutine)(struct _KINTERRUPT *, PVOID);
    PVOID ServiceContext; ULONG BusInterruptLevel; KIRQL Irql; BOOLEAN Connected; BOOLEAN ShareVector; UCHAR Mode;
    ULONG ServiceCount; UCHAR DispatchCode[0x5C];
} KINTERRUPT;
extern KINTERRUPT OHCD_InterruptObject[1];
typedef union _HC_RH_DESCRIPTOR_A { ULONG ul; struct { UCHAR NumberDownstreamPorts; UCHAR Flags; UCHAR Reserved; UCHAR PowerOnToPowerGoodTime; }; } HC_RH_DESCRIPTOR_A;
typedef union _HC_RH_DESCRIPTOR_B { ULONG ul; struct { USHORT DeviceRemovable; USHORT PortPowerControlMask; }; } HC_RH_DESCRIPTOR_B;
typedef union _HC_RH_STATUS { ULONG ul; struct { USHORT HubStatus; USHORT HubStatusChange; }; } HC_RH_STATUS;
typedef union _HC_RH_PORT_STATUS { ULONG ul; struct { USHORT PortStatus; USHORT PortStatusChange; }; } HC_RH_PORT_STATUS;
typedef struct _OHCI_OPERATIONAL_REGISTERS {
    ULONG HcRevision; HC_CONTROL_REGISTER HcControl; HC_COMMAND_STATUS HcCommandStatus;
    ULONG HcInterruptStatus; ULONG HcInterruptEnable; ULONG HcInterruptDisable; ULONG HcHCCA;
    ULONG HcPeriodCurrentED; ULONG HcControlHeadED; ULONG HcControlCurrentED; ULONG HcBulkHeadED;
    ULONG HcBulkCurrentED; ULONG HcDoneHead; HC_FRAME_INTERVAL HcFmInterval; ULONG HcFmRemaining;
    ULONG HcFmNumber; ULONG HcPeriodicStart; ULONG HcLSThreshold; HC_RH_DESCRIPTOR_A HcRhDescriptorA;
    HC_RH_DESCRIPTOR_B HcRhDescriptorB; HC_RH_STATUS HcRhStatus; HC_RH_PORT_STATUS HcRhPortStatus[4];
} OHCI_OPERATIONAL_REGISTERS;

typedef struct _OHCD_INTERRUPT_SCHEDULE_NODE {
    UCHAR RegisterHead; UCHAR Pad; USHORT Bandwidth; USHORT BandwidthChildren; USHORT BandwidthParents;
    OHCD_ENDPOINT *EndpointHead; OHCD_ENDPOINT *EndpointTail;
} OHCD_INTERRUPT_SCHEDULE_NODE, *POHCD_INTERRUPT_SCHEDULE_NODE;
typedef struct _OHCD_ENDPOINT_SCHEDULE {
    OHCD_INTERRUPT_SCHEDULE_NODE InterruptSchedule[64];
    OHCD_ENDPOINT *ControlHead; OHCD_ENDPOINT *BulkHead; USHORT BandwidthPeriodic; USHORT BandwidthTotal;
} OHCD_ENDPOINT_SCHEDULE, *POHCD_ENDPOINT_SCHEDULE;
typedef struct _HAL_SHUTDOWN_REGISTRATION {
    void (__stdcall *NotificationRoutine)(struct _HAL_SHUTDOWN_REGISTRATION *); LONG Priority; LIST_ENTRY ListEntry;
} HAL_SHUTDOWN_REGISTRATION;
typedef struct _OHCD_ROOT_HUB_OBJECT {
    UCHAR NumberOfPorts; UCHAR DeviceDetectedBitmap; LARGE_INTEGER PowerOnToGoodTime;
    void (__stdcall *ResetComplete)(LONG, PVOID); PVOID ResetContext; KTIMER ResetTimeoutTimer; KDPC ResetTimeoutDPC;
} OHCD_ROOT_HUB_OBJECT;
typedef struct _OHCD_DEVICE_EXTENSION {
    OHCI_OPERATIONAL_REGISTERS *OperationalRegisters;
    ULONG OperationalRegistersLength;
    OHCI_HCCA *HCCA;
    OHCD_ENDPOINT_SCHEDULE Schedule;
    ULONG FrameHighPart;
    URB *ControlUrbHeadP; URB *ControlUrbTailP; URB *BulkUrbHeadP; URB *BulkUrbTailP;
    URB *PendingCancels; URB *PendingAborts; URB *PendingCloses;
    struct { ULONG InterruptsSignaled; ULONG Frame; } IsrDpc_Context;
    KDPC IsrDpc;
    ULONG HostControllerNumber;
    OHCD_ROOT_HUB_OBJECT RootHubObject;
    HAL_SHUTDOWN_REGISTRATION ShutdownRegistration;
} OHCD_DEVICE_EXTENSION, *POHCD_DEVICE_EXTENSION;

extern "C" {
USHORT __stdcall USBD_CalculateUsbBandwidth(USHORT MaxPacketSize, UCHAR EndpointType, UCHAR LowSpeed);
void __stdcall OHCD_PoolFreeTD(OHCD_TRANSFER_DESCRIPTOR *TD);
void __stdcall USBD_CompleteRequest(URB *Urb);
ULONG __fastcall OHCD_Get32BitFrameNumber(OHCD_DEVICE_EXTENSION *DeviceExtension);
void __fastcall OHCD_ScheduleRemoveEndpointControlOrBulk(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
void __fastcall OHCD_ScheduleRemoveEndpointPeriodic(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint);
__declspec(dllimport) KIRQL __stdcall KeRaiseIrqlToDpcLevel(void);
__declspec(dllimport) KIRQL __fastcall KfRaiseIrql(KIRQL NewIrql);
__declspec(dllimport) void __fastcall KfLowerIrql(KIRQL NewIrql);
}

#endif
