// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* xapilib mu.c: memory unit class driver, device object management (acquire,
   create, close and release of one MU device object per port and slot, and the
   asynchronous close of its endpoints). Hand decompiled from the 4134 XBE; names,
   layouts and signatures from the XDK 4361 debug library. A MU_INSTANCE is the
   per port/slot node; its device extension is the MU_DEVICE_EXTENSION of the
   "\Device\MU_n" device object. */
#include "segments.h"
#include "mu.h"

// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
extern "C" void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)

extern "C" {
__declspec(dllimport) void __stdcall RtlInitAnsiString(STRING *DestinationString, const char *SourceString);
__declspec(dllimport) LONG __stdcall IoCreateDevice(DRIVER_OBJECT *DriverObject, ULONG DeviceExtensionSize, STRING *DeviceName, ULONG DeviceType, BOOLEAN Exclusive, DEVICE_OBJECT **DeviceObject);
__declspec(dllimport) LONG __stdcall IoInvalidDeviceRequest(DEVICE_OBJECT *DeviceObject, IRP *Irp);
}

extern DRIVER_OBJECT MU_DriverObject;
extern USB_RESOURCE_REQUIREMENTS MU_gResourceRequirements;

extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_MEMORY_UNIT_TABLE;

// Address: 0x001BD68E
// Status: matching
// MU_AcquireDeviceObject and MU_ReleaseDeviceObject are inline: the retail mu.obj (XDK 4361
// xapilib.lib) holds them as pick-any COMDATs.
inline MU_DEVICE_EXTENSION *__stdcall MU_AcquireDeviceObject(void)
{
    MU_DEVICE_EXTENSION *deviceExtension = MU_DriverExtension.DeviceObjectFreeList;

    if (deviceExtension != NULL) {
        MU_DriverExtension.DeviceObjectFreeList = deviceExtension->NextFree;
        deviceExtension->DeviceFlags = 0;
        deviceExtension->NextFree = NULL;
    }
    return deviceExtension;
}

// Address: 0x001BD6A9
// Status: matching
inline void __stdcall MU_ReleaseDeviceObject(MU_DEVICE_EXTENSION *DeviceExtension)
{
    memset(&DeviceExtension->PendingIrp, 0, 0x160);
    DeviceExtension->DeviceFlags = 4;
    DeviceExtension->NextFree = MU_DriverExtension.DeviceObjectFreeList;
    MU_DriverExtension.DeviceObjectFreeList = DeviceExtension;
}

#pragma code_seg(".XPPCINIT")
// Class driver initialization: creates the pool of memory unit device objects (at
// most eight, one per port and slot, or as many as the application asked for with
// XInitDevices) and registers the USB resources they need. The digit of the device
// name "\Device\MU_0" is replaced per object.
// Address: 0x001BC98C
// Status: matching
extern "C" void __stdcall MU_Init(IUsbInit *UsbInit)
{
    STRING deviceName;
    DEVICE_OBJECT *deviceObject;
    MU_DEVICE_EXTENSION *deviceExtension;
    ULONG count;
    ULONG index;

    memset(&MU_DriverExtension, 0, sizeof(MU_DriverExtension));
    MU_DriverExtension.PartialRequestQueue.Flink = MU_DriverExtension.PartialRequestQueue.Blink = &MU_DriverExtension.PartialRequestQueue;
    MU_DriverExtension.Nodes = (MU_INSTANCE *)ExAllocatePool(sizeof(MU_INSTANCE) * 8);
    memset(MU_DriverExtension.Nodes, 0, sizeof(MU_INSTANCE) * 8);
    if (UsbInit->UseDefaultCount()) {
        count = 8;
    } else {
        count = UsbInit->GetMaxDeviceTypeCount(&XDEVICE_TYPE_MEMORY_UNIT_TABLE);
        if (count > 8) {
            count = 8;
        }
    }
    RtlInitAnsiString(&deviceName, "\\Device\\MU_0");
    for (index = 0; index < count; index++) {
        deviceName.Buffer[11] = index > 9 ? 'A' + index : '0' + index;
        if (IoCreateDevice(&MU_DriverObject, sizeof(MU_DEVICE_EXTENSION), &deviceName, 0x3A, FALSE, &deviceObject) < 0) {
            break;
        }
        deviceExtension = (MU_DEVICE_EXTENSION *)deviceObject->DeviceExtension;
        memset(deviceExtension, 0, sizeof(MU_DEVICE_EXTENSION));
        deviceExtension->DeviceObject = deviceObject;
        deviceExtension->DeviceObjectNumber = index;
        deviceExtension->DeviceFlags = 4;
        deviceObject->StackSize = 1;
        deviceObject->Flags |= 4;
        deviceObject->Flags &= ~0x10;
        MU_ReleaseDeviceObject(deviceExtension);
    }
    MU_gResourceRequirements.MaxDevices = (UCHAR)count;
    if (count > 1) {
        MU_gResourceRequirements.MaxBulkTDperTransfer <<= 1;
    }
    UsbInit->RegisterResources(&MU_gResourceRequirements);
}
#pragma code_seg(".XPPCODE")

// Address: 0x001BD6D1
// Status: matching
// Each failure (endpoint missing, wrong packet size) completes the add with
// USBD_STATUS_UNSUPPORTED_DEVICE and returns, the missing-endpoint case in the else arm:
// the debug build's line table places those blocks after the packet-size checks, and
// VC7 merges the four failure tails into one call.
extern "C" void __stdcall MU_AddDevice(IUsbDevice *Device)
{
    ULONG port = Device->GetPort();
    ULONG slot = 0;
    MU_INSTANCE *muInstance;
    const USB_ENDPOINT_DESCRIPTOR *endpointDescriptor;

    if (port >= 0x10) {
        port -= 0x10;
        slot++;
    }
    muInstance = &MU_DriverExtension.Nodes[port * 2 + slot];
    endpointDescriptor = Device->GetEndpointDescriptor(2, 1, 0);
    if (endpointDescriptor) {
        muInstance->BulkInEndpointAddress = endpointDescriptor->bEndpointAddress;
        if (endpointDescriptor->wMaxPacketSize != 0x40) {
            Device->AddComplete(0x80000400);
            return;
        }
    } else {
        Device->AddComplete(0x80000400);
        return;
    }
    endpointDescriptor = Device->GetEndpointDescriptor(2, 0, 0);
    if (endpointDescriptor) {
        muInstance->BulkOutEndpointAddress = endpointDescriptor->bEndpointAddress;
        if (endpointDescriptor->wMaxPacketSize != 0x40) {
            Device->AddComplete(0x80000400);
            return;
        }
    } else {
        Device->AddComplete(0x80000400);
        return;
    }
    Device->SetExtension(muInstance);
    muInstance->Device = Device;
    muInstance->InterfaceNumber = Device->GetInterfaceNumber();
    Device->SetClassSpecificType(0);
    Device->AddComplete(0);
}

// Address: 0x001BD767
// Status: matching
// The stores of the URB are written in each arm and merged by VC7, and the bulk-in test goes through the nested
// else: that gives the original's registers.
// Closes the endpoints one at a time (bulk-out, bulk-in, default), resubmitting the
// close URB with itself as completion; when all are closed it wakes a waiter in
// MU_CloseDeviceObject and completes a pending USB device removal.
void __stdcall MU_CloseEndpointCompletion(URB *Urb, PVOID Context)
{
    ULONG deviceFlags;
    ULONG flags;
    PVOID endpointHandle;
    MU_DEVICE_EXTENSION *deviceExtension = (MU_DEVICE_EXTENSION *)Context;
    MU_INSTANCE *muInstance = deviceExtension->MuInstance;
    deviceFlags = deviceExtension->DeviceFlags;

    if (deviceFlags & 0x40000) {
        deviceExtension->CloseEndpointUrb.Hdr.CompleteProc = MU_CloseEndpointCompletion;
        deviceExtension->CloseEndpointUrb.Hdr.Length = sizeof(URB_CLOSE_ENDPOINT);
        endpointHandle = deviceExtension->BulkOutEndpointHandle;
        deviceExtension->BulkOutEndpointHandle = NULL;
        deviceExtension->CloseEndpointUrb.Hdr.Function = 0x43;
        deviceExtension->CloseEndpointUrb.EndpointHandle = endpointHandle;
        deviceFlags &= ~0x40000;
        deviceExtension->CloseEndpointUrb.Hdr.CompleteContext = deviceExtension;
        deviceExtension->DeviceFlags = deviceFlags;
    } else {
        if (deviceFlags & 0x20000) {
            endpointHandle = deviceExtension->BulkInEndpointHandle;
            deviceExtension->BulkInEndpointHandle = NULL;
            deviceExtension->CloseEndpointUrb.Hdr.Length = sizeof(URB_CLOSE_ENDPOINT);
            deviceExtension->CloseEndpointUrb.Hdr.Function = 0x43;
            deviceExtension->CloseEndpointUrb.EndpointHandle = endpointHandle;
            deviceFlags &= ~0x20000;
        } else {
            if (deviceFlags & 0x10000) {
                deviceExtension->CloseEndpointUrb.Hdr.Function = 0xC3;
                deviceFlags &= ~0x10000;
            } else {
                deviceFlags &= ~0x80000;
                deviceExtension->DeviceFlags = deviceFlags;
                deviceExtension->MuInstance = NULL;
                if (deviceFlags & 1) {
                    muInstance->DeviceExtension = NULL;
                    KeSetEvent(&deviceExtension->CloseEvent, 0, FALSE);
                    deviceExtension->DeviceFlags &= ~1;
                }
                if (deviceExtension->DeviceFlags & 2) {
                    muInstance->Device->RemoveComplete();
                    muInstance->Device = NULL;
                    flags = deviceExtension->DeviceFlags;
                    deviceExtension->DeviceFlags = (flags & ~2) | 4;
                    return;
                }
                return;
            }
            deviceExtension->CloseEndpointUrb.Hdr.Length = sizeof(URB_CLOSE_ENDPOINT);
        }
        deviceExtension->CloseEndpointUrb.Hdr.CompleteProc = MU_CloseEndpointCompletion;
        deviceExtension->CloseEndpointUrb.Hdr.CompleteContext = deviceExtension;
        deviceExtension->DeviceFlags = deviceFlags;
    }
    muInstance->Device->SubmitRequest((URB *)(&deviceExtension->CloseEndpointUrb));
}

// Address: 0x001BD839
// Status: matching
void __fastcall MU_fCloseEndpoints(MU_DEVICE_EXTENSION *DeviceExtension)
{
    if (!(DeviceExtension->DeviceFlags & 0x80000)) {
        DeviceExtension->DeviceFlags |= 0x80000;
        MU_CloseEndpointCompletion(NULL, DeviceExtension);
    }
}

// Address: 0x001BD853
// Status: matching
extern "C" void __stdcall MU_RemoveDevice(IUsbDevice *Device)
{
    MU_INSTANCE *muInstance = (MU_INSTANCE *)Device->GetExtension();
    MU_DEVICE_EXTENSION *deviceExtension = muInstance->DeviceExtension;

    if (deviceExtension != NULL && !(deviceExtension->DeviceFlags & 4)) {
        deviceExtension->DeviceFlags |= 2;
        MU_fCloseEndpoints(deviceExtension);
    } else {
        muInstance->Device->RemoveComplete();
        muInstance->Device = NULL;
    }
}

// Address: 0x001BD888
// Status: matching
extern "C" void __stdcall MU_CloseDeviceObject(ULONG Port, ULONG Slot)
{
    MU_INSTANCE *muInstance = &MU_DriverExtension.Nodes[Port * 2 + Slot];
    MU_DEVICE_EXTENSION *deviceExtension;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    deviceExtension = muInstance->DeviceExtension;
    if (deviceExtension->MuInstance != NULL) {
        deviceExtension->DeviceFlags |= 1;
        MU_fCloseEndpoints(deviceExtension);
        KfLowerIrql(oldIrql);
        KeWaitForSingleObject(&deviceExtension->CloseEvent, 0, 0, FALSE, NULL);
    } else {
        muInstance->DeviceExtension = NULL;
        KfLowerIrql(oldIrql);
    }
    MU_ReleaseDeviceObject(deviceExtension);
}

// Address: 0x001BD8F5
// Status: matching
// The close event is initialized field by field (type, size, signal state, wait list) and
// the default-endpoint URB as length, completion, function: in that order the completion
// NULL is an immediate store while the signal state takes the zero register.
// Opens the default, bulk-in and bulk-out endpoints of the memory unit. On failure the
// device object is closed again; on success the device name "\Device\MU_n" is formatted.
extern "C" LONG __stdcall MU_CreateDeviceObject(ULONG Port, ULONG Slot, STRING *DeviceName)
{
    LONG status = 0;
    MU_INSTANCE *muInstance = &MU_DriverExtension.Nodes[Port * 2 + Slot];
    MU_DEVICE_EXTENSION *deviceExtension;
    LONG usbdStatus;
    KIRQL oldIrql;

    oldIrql = KeRaiseIrqlToDpcLevel();
    deviceExtension = MU_AcquireDeviceObject();
    if (deviceExtension == NULL) {
        status = 0xC0000017;
        KfLowerIrql(oldIrql);
        return status;
    }
    if (muInstance->Device == NULL) {
        MU_ReleaseDeviceObject(deviceExtension);
        status = 0xC000009D;
        KfLowerIrql(oldIrql);
        return status;
    }
    muInstance->DeviceExtension = deviceExtension;
    deviceExtension->MuInstance = muInstance;
    KeInitializeDpc(&deviceExtension->Mrb.TimeoutDpcObject, MU_MrbTimeout, deviceExtension);
    KeInitializeTimerEx(&deviceExtension->Mrb.Timer, 0);
    deviceExtension->CloseEvent.Header.Type = 0;
    deviceExtension->CloseEvent.Header.Size = 4;
    deviceExtension->CloseEvent.Header.SignalState = FALSE;
    deviceExtension->CloseEvent.Header.WaitListHead.Flink = deviceExtension->CloseEvent.Header.WaitListHead.Blink = &deviceExtension->CloseEvent.Header.WaitListHead;
    deviceExtension->Urb.Header.Length = 0x20;
    deviceExtension->Urb.Header.CompleteProc = NULL;
    deviceExtension->Urb.Header.Function = 0x82;

    usbdStatus = muInstance->Device->SubmitRequest(&deviceExtension->Urb);
    if (usbdStatus >= 0) {
        deviceExtension->DeviceFlags |= 0x10000;
        deviceExtension->Urb.Header.CompleteProc = NULL;
        deviceExtension->Urb.Header.Length = 0x20;
        deviceExtension->Urb.Header.Function = 2;
        deviceExtension->Urb.OpenEndpoint.EndpointAddress = muInstance->BulkInEndpointAddress;
        deviceExtension->Urb.OpenEndpoint.Interval = 0;
        deviceExtension->Urb.OpenEndpoint.EndpointType = 2;
        deviceExtension->Urb.OpenEndpoint.MaxPacketSize = 0x40;
        usbdStatus = muInstance->Device->SubmitRequest(&deviceExtension->Urb);
        if (usbdStatus >= 0) {
            deviceExtension->DeviceFlags |= 0x20000;
            deviceExtension->Urb.Header.CompleteProc = NULL;
            deviceExtension->BulkInEndpointHandle = deviceExtension->Urb.OpenEndpoint.EndpointHandle;
            deviceExtension->Urb.Header.Length = 0x20;
            deviceExtension->Urb.Header.Function = 2;
            deviceExtension->Urb.OpenEndpoint.EndpointAddress = muInstance->BulkOutEndpointAddress;
            deviceExtension->Urb.OpenEndpoint.Interval = 0;
            deviceExtension->Urb.OpenEndpoint.EndpointType = 2;
            deviceExtension->Urb.OpenEndpoint.MaxPacketSize = 0x40;
            usbdStatus = muInstance->Device->SubmitRequest(&deviceExtension->Urb);
            if (usbdStatus >= 0) {
                deviceExtension->DeviceFlags |= 0x40000;
                deviceExtension->BulkOutEndpointHandle = deviceExtension->Urb.OpenEndpoint.EndpointHandle;
                goto opened;
            }
        }
    }
    status = IUsbDevice::NtStatusFromUsbdStatus(usbdStatus);
opened:
    KfLowerIrql(oldIrql);
    if ((status & 0xC0000000) == 0xC0000000) {
        MU_CloseDeviceObject(Port, Slot);
    } else {
        DeviceName->Length = 0xC;
        sprintf(DeviceName->Buffer, "\\Device\\MU_%x", deviceExtension->DeviceObjectNumber);
    }
    return status;
}

// Address: 0x002617A0
MU_DRIVER_EXTENSION MU_DriverExtension;


void __stdcall MU_StartIo(DEVICE_OBJECT *DeviceObject, IRP *Irp);
LONG __stdcall MU_InternalIo(DEVICE_OBJECT *DeviceObject, IRP *Irp);

#pragma data_seg(".XPP$Data")
// Address: 0x001BC7E0
extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_MEMORY_UNIT_TABLE = { { 0, 0, 0 } };

// Address: 0x001BC7EC
extern "C" XPP_DEVICE_TYPE *MU_Types[1] = { &XDEVICE_TYPE_MEMORY_UNIT_TABLE };

// Address: 0x001BC7F0
extern "C" USB_CLASS_DRIVER_DESCRIPTION MU_Description = { 0xFFFF0882, MU_Init, MU_AddDevice, MU_RemoveDevice, 1, MU_Types };

// Address: 0x001BC808
USB_RESOURCE_REQUIREMENTS MU_gResourceRequirements = { 2, 0, 0, 1, 2, 0, 0, 0x20, 0, 0 };

// Dynamic initializer of the driver object: the major functions without a handler of their own are
// the kernel's IoInvalidDeviceRequest, an import whose address is not a link time constant.
// Address: 0x001BDAA9
// Status: matching
// Symbol: _$E1
DRIVER_OBJECT MU_DriverObject = {
    MU_StartIo,
    NULL,
    NULL,
    {
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, MU_InternalIo, MU_InternalIo,
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, IoInvalidDeviceRequest, IoInvalidDeviceRequest,
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, MU_InternalIo, MU_InternalIo,
        IoInvalidDeviceRequest, IoInvalidDeviceRequest
    }
};

#pragma data_seg(".XPP$ClassMU")
// Address: 0x001BC7C8
extern "C" USB_CLASS_DRIVER_DESCRIPTION *MU_DescriptionPointer = &MU_Description;
#pragma data_seg()
