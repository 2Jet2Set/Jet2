/* JSRF Decompilation: XDK/Usb/devenumstage.cpp
IUsbDevice, 0x001BFA3A-0x001C03B0.
*/

// CompileFlags: /O1giy /Gz /Gy
/* USBD tree.c: the device tree and the device enumeration state machine.
   Hand decompiled from the 4134 XBE; names, layouts and signatures come from the
   XDK 4361 debug library (CodeView types, local names, decorated symbols).
   One device at a time is enumerated: reset the port (stage 0/Pre1/Pre4), read the
   first 8 bytes of the device descriptor (1), assign an address (2/3), read the
   full device descriptor and the configuration (4/5), SET_CONFIGURATION (6), then
   hand the device or its interfaces to a class driver (LoadClassDriver). Every
   stage runs from a URB completion or from the enumeration timer.
   Built without /Ob0: the placement array new in CDeviceTree::Init must be inlined
   (the original calls the vector constructor iterator directly); every other
   function compiles the same either way (the accessors are defined after their
   callers, so they stay calls). */
#include "segments.h"
#include "usb.h"

// Layout: stand-in (the kernel's and the stack's functions declared by hand in the file; the drivers' headers declare them)
extern "C" {
__declspec(dllimport) BOOLEAN __stdcall KeCancelTimer(KTIMER *Timer);
__declspec(dllimport) BOOLEAN __stdcall KeSetTimer(KTIMER *Timer, LARGE_INTEGER DueTime, KDPC *Dpc);
__declspec(dllimport) ULONGLONG __stdcall KeQueryInterruptTime(void);
__declspec(dllimport) PVOID __stdcall ExAllocatePool(ULONG NumberOfBytes);
__declspec(dllimport) void __stdcall KeInitializeDpc(KDPC *Dpc, void (__stdcall *DeferredRoutine)(KDPC *, PVOID, PVOID, PVOID), PVOID DeferredContext);
__declspec(dllimport) void __stdcall KeInitializeTimerEx(KTIMER *Timer, ULONG Type);
VOID __stdcall XdReportDeviceInsertionRemoval(XPP_DEVICE_TYPE *XppDeviceType, ULONG PortBit, BOOLEAN fInserted);
LONG __stdcall HCD_SubmitRequest(PVOID HcdExtension, URB *Urb);
LONG __stdcall HCD_CancelRequest(PVOID HcdExtension, URB *Urb);
void __stdcall HCD_ResetRootHubPort(PVOID HcdExtension, ULONG PortNumber, void (__stdcall *ResetCompleteProc)(LONG, PVOID), PVOID CompleteContext);
void __stdcall HCD_DisableRootHubPort(PVOID HcdExtension, ULONG PortNumber);
}
void __stdcall USBHUB_DisableResetPort(IUsbDevice *HubDevice, UCHAR PortNumber, PVOID Context, UCHAR Disable);
USB_CLASS_DRIVER_DESCRIPTION *__stdcall USBD_FindClassDriver(PNP_CLASS_ID ClassId);

#define EnumUrb (g_DeviceTree.m_EnumUrb)


void __stdcall USBD_CompleteDeviceDisconnected(IUsbDevice *Device);
void __stdcall USBD_DeviceEnumStage0(void);
void __stdcall USBD_DeviceEnumStagePre4(URB *Urb, IUsbDevice *Device);
UCHAR __fastcall USBD_AllocateUsbAddress(USBD_HOST_CONTROLLER *HostController);
void __fastcall USBD_FreeUsbAddress(USBD_HOST_CONTROLLER *HostController, UCHAR Address);
void __fastcall USBD_LoadClassDriver(IUsbDevice *Device, PNP_CLASS_ID ClassId);
void __stdcall USBD_SetEnumWatchDog(void);

// Address: 0x001BFA3A
// Status: matching
// Quality: stand-in (the stage and the node type are bare numbers)
void __stdcall USBD_DeviceEnumNextPending(URB *Urb, IUsbDevice *Device)
{
    IUsbDevice *next;

    if (g_DeviceTree.m_DeviceRemoved) {
        USBD_CompleteDeviceDisconnected(Device);
    }
    next = g_DeviceTree.m_FirstPendingEnum;
    g_DeviceTree.m_DeviceRemoved = FALSE;
    if (next == NULL) {
        g_DeviceTree.m_CurrentEnum = NULL;
        g_DeviceTree.m_InProgress = FALSE;
    } else {
        g_DeviceTree.m_CurrentEnum = next;
        g_DeviceTree.m_FirstPendingEnum = next->m_NextPending;
        g_DeviceTree.m_RetryCount = next->m_Address;
        g_DeviceTree.m_EnumStage = 0x80;
        next->m_Type = 0xFD;
        g_DeviceTree.m_CurrentEnum->m_NextPending = NULL;
        g_DeviceTree.m_CurrentEnum->m_Address = 0;
        LARGE_INTEGER now;
        now.QuadPart = KeQueryInterruptTime();
        if (now.QuadPart > g_DeviceTree.m_CurrentEnum->m_EarliestEnumTime.QuadPart) {
            USBD_DeviceEnumStage0();
        } else {
            g_DeviceTree.m_TimerReason = 0;
            KeSetTimer(&g_DeviceTree.m_EnumTimer, g_DeviceTree.m_CurrentEnum->m_EarliestEnumTime, &g_DeviceTree.m_EnumDpc);
        }
    }
}

// Address: 0x001BFADB
// Status: matching
// Quality: stand-in (the pending node type is a bare number)
void IUsbDevice::DeviceDisconnected(UCHAR PortNumber)
{
    IUsbDevice *child = FindChild(PortNumber);

    if (child) {
        RemoveChild(child);
        if (child->m_Type == 0xFE) {
            IUsbDevice *p = g_DeviceTree.m_FirstPendingEnum;
            if (p == child) {
                g_DeviceTree.m_FirstPendingEnum = child->m_NextPending;
            } else {
                while (child != p->m_NextPending) {
                    p = p->m_NextPending;
                }
                p->m_NextPending = child->m_NextPending;
            }
            child->m_NextPending = NULL;
            g_DeviceTree.FreeDevice(child);
        } else if (g_DeviceTree.m_InProgress && g_DeviceTree.m_CurrentEnum == child) {
            g_DeviceTree.m_DeviceRemoved = TRUE;
        } else {
            USBD_CompleteDeviceDisconnected(child);
        }
    }
}

// Address: 0x001BFB52
// Status: matching
// Quality: stand-in (the interface node type is a bare number)
void IUsbDevice::DeviceNotResponding()
{
    IUsbDevice *device;
    IUsbDevice *parent;
    UCHAR port;

    if (m_Type == 5) {
        device = GetParent();
    } else {
        device = this;
    }
    parent = device->GetParent();
    if (parent) {
        port = device->m_PortNumber & 0x7F;
        parent->DeviceDisconnected(port);
        parent->DeviceConnected(port, 5);
    }
}

// Address: 0x001BFB97
// Status: matching
// Quality: stand-in (the stage is a bare number)
void __fastcall USBD_fDeviceAbortEnum2(IUsbDevice *Device)
{
    UCHAR retry = 0;
    UCHAR port = 0;
    IUsbDevice *parent = NULL;

    g_DeviceTree.m_EnumStage = 0xA;
    if (!g_DeviceTree.m_DeviceRemoved) {
        parent = Device->GetParent();
        parent->RemoveChild(Device);
        if (g_DeviceTree.m_RetryCount) {
            retry = g_DeviceTree.m_RetryCount;
            port = Device->m_PortNumber & 0x7F;
        }
    }
    if (Device->m_Address) {
        USBD_FreeUsbAddress(Device->m_HostController, Device->m_Address);
    }
    g_DeviceTree.FreeDevice(Device);
    if (retry) {
        retry--;
        parent->DeviceConnected(port, retry);
    }
    g_DeviceTree.m_DeviceRemoved = FALSE;
    USBD_DeviceEnumNextPending(NULL, Device);
}

// Address: 0x001BFC18
// Status: matching
// Quality: stand-in (the host controller is reached by a raw offset back from the HCD extension)
extern "C" void __stdcall USBD_DeviceDisconnected(PVOID HcdExtension, ULONG PortNumber)
{
    USBD_HOST_CONTROLLER *hc = (USBD_HOST_CONTROLLER *)((UCHAR *)HcdExtension - 0x18);

    hc->RootHub->DeviceDisconnected((UCHAR)PortNumber);
}

// Address: 0x001BFC2B
// Status: matching
// Quality: stand-in (the stage is a bare number)
void IUsbDevice::DisableComplete(LONG status, PVOID Context)
{
    IUsbDevice *device = (IUsbDevice *)Context;

    g_DeviceTree.m_EnumStage = 9;
    if (status < 0) {
        if (!g_DeviceTree.m_DeviceRemoved) {
            device->m_Address = 0;
        }
    }
    if (g_DeviceTree.m_DeviceRemoved) {
        g_DeviceTree.m_RetryCount = 0;
    }
    USBD_fDeviceAbortEnum2(device);
}

// Address: 0x001BFC5E
// Status: matching
// Quality: stand-in (the stage and the root hub's node type are bare numbers)
void __stdcall USBD_DeviceAbortEnum(URB *Urb, IUsbDevice *Device)
{
    IUsbDevice *parent;

    g_DeviceTree.m_EnumStage = 8;
    if (!g_DeviceTree.m_DeviceRemoved) {
        parent = Device->GetParent();
        if (parent->m_Type == 0) {
            HCD_DisableRootHubPort(Device->m_HostController->HcdExtension, Device->m_PortNumber & 0x7F);
            Device->DisableComplete(0, Device);
        } else {
            USBHUB_DisableResetPort(parent, Device->m_PortNumber & ~0x80, Device, TRUE);
        }
    } else {
        g_DeviceTree.m_RetryCount = 0;
        USBD_fDeviceAbortEnum2(Device);
    }
}

// Address: 0x001BFCCB
// Status: matching
// Quality: stand-in (the close of the default endpoint is built from bare numbers; usb.h has the macro and the names)
void __stdcall USBD_DeviceEnumStage3(URB *Urb, IUsbDevice *Device)
{
    KeCancelTimer(&g_DeviceTree.m_EnumTimer);
    g_DeviceTree.m_EnumStage = 3;
    if (Urb->Header.Status < 0 || g_DeviceTree.m_DeviceRemoved) {
        EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_DeviceAbortEnum;
    } else {
        EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_DeviceEnumStagePre4;
    }
    EnumUrb.Header.Length = 0x1C;
    EnumUrb.Header.Function = 0x43;
    HCD_SubmitRequest(Device->m_HostController->HcdExtension, &EnumUrb);
    Device->m_DefaultEndpoint = NULL;
}

// Address: 0x001BFD30
// Status: matching
// Quality: stand-in (USBD_STATUS_UNSUPPORTED_DEVICE, node types, the descriptor type and the close URB are bare numbers)
// Statement structure from the line table of the retail tree.obj (XDK 4361 xapilib.lib,
// CodeView): device = this and CompleteProc = USBD_DeviceEnumNextPending are set before
// the type 5 test (CompleteProc is a frame local of the debug build, ebx in retail), the
// failing non-hub case only replaces CompleteProc, and the interface fields are read
// through g_DeviceTree.m_InterfaceDescriptor (reloaded after the sibling store).
void IUsbDevice::AddComplete(LONG Status)
{
    g_DeviceTree.m_EnumStage = 7;
    if (Status == 0x80000400) {
        m_ClassDriver = NULL;
    } else if (m_ClassSpecificType != 0xFF) {
        XPP_DEVICE_TYPE *type = m_ClassDriver->DeviceTypes[m_ClassSpecificType];
        if (type) {
            XdReportDeviceInsertionRemoval(type, m_ExternalPort, TRUE);
        }
    }
    if (m_Type == 2 || m_Type == 1) {
        if (Status < 0) {
            if (!m_ClassDriver) g_DeviceTree.m_RetryCount = 0;
            USBD_DeviceAbortEnum(NULL, this);
        } else {
            USBD_DeviceEnumNextPending(NULL, this);
        }
    } else {
        PVOID endpointHandle = m_DefaultEndpoint;
        IUsbDevice *device;
        void (__stdcall *CompleteProc)(URB *, IUsbDevice *);

        m_DefaultEndpoint = NULL;
        device = this;
        CompleteProc = USBD_DeviceEnumNextPending;
        if (m_Type == 5) {
            IUsbDevice *sibling = GetSibling();
            if (sibling) {
                UCHAR *currentParseLocation = (UCHAR *)g_DeviceTree.m_InterfaceDescriptor;
                PNP_CLASS_ID classId;

                do {
                    currentParseLocation += currentParseLocation[0];
                } while (currentParseLocation[1] != 4);
                g_DeviceTree.m_InterfaceDescriptor = (USB_INTERFACE_DESCRIPTOR *)currentParseLocation;
                sibling->m_bInterfaceNumber = g_DeviceTree.m_InterfaceDescriptor->bInterfaceNumber;
                classId.USB.bClass = g_DeviceTree.m_InterfaceDescriptor->bInterfaceClass;
                classId.USB.bSubClass = g_DeviceTree.m_InterfaceDescriptor->bInterfaceSubClass;
                classId.USB.bProtocol = g_DeviceTree.m_InterfaceDescriptor->bInterfaceProtocol;
                classId.USB.bClassSpecificType = 0x82;
                USBD_LoadClassDriver(sibling, classId);
                return;
            }
            device = GetParent();
        } else if (Status < 0) {
            if (!m_ClassDriver) g_DeviceTree.m_RetryCount = 0;
            CompleteProc = USBD_DeviceAbortEnum;
        }
        EnumUrb.Header.CompleteContext = device;
        EnumUrb.Header.Length = 0x1C;
        EnumUrb.Header.Function = 0x43;
        EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))CompleteProc;
        EnumUrb.CloseEndpoint.EndpointHandle = endpointHandle;
        HCD_SubmitRequest(device->m_HostController->HcdExtension, &EnumUrb);
    }
}

// Address: 0x001BFE63
// Status: matching
// Quality: stand-in (USBD_STATUS_UNSUPPORTED_DEVICE and the port value are bare numbers)
void __fastcall USBD_LoadClassDriver(IUsbDevice *Device, PNP_CLASS_ID ClassId)
{
    Device->SetExternalPort();
    if (Device->m_ExternalPort != 0x20) {
        Device->m_ClassDriver = USBD_FindClassDriver(ClassId);
        if (Device->m_ClassDriver) {
            Device->m_ClassDriver->AddDevice(Device);
        } else {
            Device->AddComplete(0x80000400);
        }
    } else {
        Device->AddComplete(0x80000400);
    }
}

// Address: 0x001BFE97
// Status: matching
// Quality: stand-in (the SET_ADDRESS request and USBD_STATUS_REQUEST_FAILED are bare numbers)
void __stdcall USBD_DeviceEnumStage2(URB *Urb, IUsbDevice *Device)
{
    KeCancelTimer(&g_DeviceTree.m_EnumTimer);
    g_DeviceTree.m_EnumStage = 2;
    if (Urb->Header.Status >= 0 && !g_DeviceTree.m_DeviceRemoved) {
        if (Urb->ControlTransfer.TransferBufferLength >= 8
            && g_DeviceTree.m_DeviceDescriptor.bMaxPacketSize0 <= 0x40
            && g_DeviceTree.m_DeviceDescriptor.bDescriptorType == 1
            && (g_DeviceTree.m_DeviceDescriptor.bLength == 8 || g_DeviceTree.m_DeviceDescriptor.bLength == 0x12)) {
            Device->m_MaxPacket0 = g_DeviceTree.m_DeviceDescriptor.bMaxPacketSize0;
            Device->m_Address = USBD_AllocateUsbAddress(Device->m_HostController);
            EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_DeviceEnumStage3;
            EnumUrb.ControlTransfer.TransferBuffer = NULL;
            EnumUrb.ControlTransfer.TransferBufferLength = 0;
            EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0;
            EnumUrb.ControlTransfer.SetupPacket.bRequest = 5;
            EnumUrb.ControlTransfer.SetupPacket.wValue = Device->m_Address;
            EnumUrb.ControlTransfer.SetupPacket.wIndex = 0;
            EnumUrb.ControlTransfer.SetupPacket.wLength = 0;
            USBD_SetEnumWatchDog();
            HCD_SubmitRequest(Device->m_HostController->HcdExtension, &EnumUrb);
            return;
        }
        Urb->Header.Status = 0x80000600;
    }
    USBD_DeviceEnumStage3(Urb, Device);
}

// Address: 0x001BFF72
// Status: matching
// Quality: stand-in (the descriptor is walked as raw bytes, and status, node types and descriptor type are bare numbers)
// SET_CONFIGURATION completed: find the first interface descriptor; a composite
// device (several interfaces, composite nodes available) gets one child node per
// interface (type 5) and the first child is loaded; otherwise the device itself
// (type 3) is handed to its class driver. The child loop checks the composite
// limit at the top of each pass, as the original does (cmp against i in ebx).
void __stdcall USBD_DeviceEnumStage6(URB *Urb, IUsbDevice *Device)
{
    KeCancelTimer(&g_DeviceTree.m_EnumTimer);
    g_DeviceTree.m_EnumStage = 6;
    if (Urb->Header.Status >= 0 && !g_DeviceTree.m_DeviceRemoved) {
        UCHAR *desc;
        PNP_CLASS_ID classId;
        ULONG i;

        Device->m_DataToggleBits = 0;
        desc = g_DeviceTree.m_ConfigurationDescriptorBuffer;
        do {
            desc += desc[0];
            if (desc >= (UCHAR *)&g_DeviceTree.m_InterfaceDescriptor || desc[0] == 0) {
                g_DeviceTree.m_RetryCount = 0;
                Urb->Header.Status = 0x80000400;
                USBD_DeviceEnumStage3(Urb, Device);
                return;
            }
        } while (desc[1] != 4);
        g_DeviceTree.m_InterfaceDescriptor = (USB_INTERFACE_DESCRIPTOR *)desc;
        if (g_DeviceTree.m_ConfigurationDescriptorBuffer[4] != 1 && g_DeviceTree.m_MaxCompositeInterfaces != 0) {
            Device->m_Type = 4;
            Device->m_FirstChild = 0x80;
            for (i = 0; i < g_DeviceTree.m_ConfigurationDescriptorBuffer[4]; i++) {
                IUsbDevice *child;

                if (g_DeviceTree.m_MaxCompositeInterfaces <= i) {
                    break;
                }
                child = g_DeviceTree.AllocDevice();
                if (!child) {
                    break;
                }
                child->m_Type = 5;
                child->m_PortNumber = (Device->m_PortNumber & 0x80) | (UCHAR)(i + 1);
                child->m_Address = Device->m_Address;
                child->m_DefaultEndpoint = Device->m_DefaultEndpoint;
                child->m_HostController = Device->m_HostController;
                child->m_MaxPacket0 = Device->m_MaxPacket0;
                Device->InsertChild(child);
            }
            Device->m_DefaultEndpoint = NULL;
            Device = Device->GetFirstChild();
        } else {
            Device->m_Type = 3;
        }
        Device->m_bInterfaceNumber = g_DeviceTree.m_InterfaceDescriptor->bInterfaceNumber;
        classId.USB.bClassSpecificType = 0x82;
        classId.USB.bClass = g_DeviceTree.m_InterfaceDescriptor->bInterfaceClass;
        classId.USB.bSubClass = g_DeviceTree.m_InterfaceDescriptor->bInterfaceSubClass;
        classId.USB.bProtocol = g_DeviceTree.m_InterfaceDescriptor->bInterfaceProtocol;
        USBD_LoadClassDriver(Device, classId);
    } else {
        USBD_DeviceEnumStage3(Urb, Device);
    }
}


// Address: 0x001C00AF
// Status: matching
// Quality: stand-in (both URBs are filled from bare numbers; usb.h has the build macros and the names)
void __fastcall USBD_fDeviceEnumStage1(IUsbDevice *Device)
{
    PVOID hcd = Device->m_HostController->HcdExtension;

    g_DeviceTree.m_EnumStage = 1;
    if (g_DeviceTree.m_DeviceRemoved) {
        USBD_DeviceAbortEnum(NULL, Device);
        return;
    }
    EnumUrb.Header.Length = 0x20;
    EnumUrb.Header.Function = 2;
    EnumUrb.Header.CompleteProc = NULL;
    EnumUrb.OpenEndpoint.EndpointAddress = 0;
    EnumUrb.OpenEndpoint.EndpointType = 0;
    EnumUrb.OpenEndpoint.Interval = 0;
    EnumUrb.OpenEndpoint.MaxPacketSize = 8;
    EnumUrb.OpenEndpoint.LowSpeed = Device->m_PortNumber >> 7;
    EnumUrb.OpenEndpoint.FunctionAddress = 0;
    HCD_SubmitRequest(hcd, &EnumUrb);
    Device->m_DefaultEndpoint = EnumUrb.OpenEndpoint.EndpointHandle;
    EnumUrb.Header.Length = 0x30;
    EnumUrb.Header.Function = 0x40;
    EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_DeviceEnumStage2;
    EnumUrb.Header.CompleteContext = Device;
    EnumUrb.ControlTransfer.EndpointHandle = Device->m_DefaultEndpoint;
    EnumUrb.ControlTransfer.TransferBuffer = &g_DeviceTree.m_DeviceDescriptor;
    EnumUrb.ControlTransfer.TransferBufferLength = 8;
    EnumUrb.ControlTransfer.TransferDirection = 2;
    EnumUrb.ControlTransfer.ShortTransferOK = 0;
    EnumUrb.ControlTransfer.InterruptDelay = 0;
    EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0x80;
    EnumUrb.ControlTransfer.SetupPacket.bRequest = 6;
    EnumUrb.ControlTransfer.SetupPacket.wValue = 0x100;
    EnumUrb.ControlTransfer.SetupPacket.wIndex = 0;
    EnumUrb.ControlTransfer.SetupPacket.wLength = 8;
    USBD_SetEnumWatchDog();
    HCD_SubmitRequest(hcd, &EnumUrb);
}

// Address: 0x001C01AC
// Status: matching
// Quality: stand-in (status codes, the request and the buffer size are bare numbers)
// Each failure calls USBD_DeviceEnumStage3 and returns; VC7 merges the three calls into one,
// but the parameter references of the copies still make /O1 choose the ebp frame of the
// original (the frame without locals). The descriptor is read through a
// USB_CONFIGURATION_DESCRIPTOR view (wTotalLength twice: a 16-bit load, as in the original).
void __stdcall USBD_DeviceEnumStage5(URB *Urb, IUsbDevice *Device)
{
    KeCancelTimer(&g_DeviceTree.m_EnumTimer);
    g_DeviceTree.m_EnumStage = 5;
    if (Urb->Header.Status >= 0 && !g_DeviceTree.m_DeviceRemoved) {
        USB_CONFIGURATION_DESCRIPTOR *configurationDescriptor = (USB_CONFIGURATION_DESCRIPTOR *)g_DeviceTree.m_ConfigurationDescriptorBuffer;

        if (configurationDescriptor->wTotalLength > 0x50) {
            g_DeviceTree.m_RetryCount = 0;
            Urb->Header.Status = 0x80000400;
            USBD_DeviceEnumStage3(Urb, Device);
            return;
        } else if (configurationDescriptor->wTotalLength != Urb->ControlTransfer.TransferBufferLength) {
            Urb->Header.Status = 0x80000000;
            USBD_DeviceEnumStage3(Urb, Device);
            return;
        } else {
            EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_DeviceEnumStage6;
            EnumUrb.ControlTransfer.TransferBuffer = NULL;
            EnumUrb.ControlTransfer.TransferBufferLength = 0;
            EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0;
            EnumUrb.ControlTransfer.SetupPacket.bRequest = 9;
            EnumUrb.ControlTransfer.SetupPacket.wValue = configurationDescriptor->bConfigurationValue;

            EnumUrb.ControlTransfer.SetupPacket.wIndex = 0;
            EnumUrb.ControlTransfer.SetupPacket.wLength = 0;
            USBD_SetEnumWatchDog();
            HCD_SubmitRequest(Device->m_HostController->HcdExtension, &EnumUrb);
            return;
        }
    }
    USBD_DeviceEnumStage3(Urb, Device);
}

// Address: 0x001C0265
// Status: matching
// Quality: stand-in (both URBs are filled from bare numbers; usb.h has the build macros and the names)
void __fastcall USBD_fDeviceEnumStage4(URB *Urb, IUsbDevice *Device)
{
    PNP_CLASS_ID classId;
    PVOID hcd;

    g_DeviceTree.m_EnumStage = 4;
    if (g_DeviceTree.m_DeviceRemoved) {
        USBD_DeviceAbortEnum(NULL, Device);
        return;
    }
    if (g_DeviceTree.m_DeviceDescriptor.bDeviceClass != 0) {
        Device->m_Type = (g_DeviceTree.m_DeviceDescriptor.bDeviceClass != 9) + 1;
        classId.USB.bClassSpecificType = 0x81;
        classId.USB.bClass = g_DeviceTree.m_DeviceDescriptor.bDeviceClass;
        classId.USB.bSubClass = g_DeviceTree.m_DeviceDescriptor.bDeviceSubClass;
        classId.USB.bProtocol = g_DeviceTree.m_DeviceDescriptor.bDeviceProtocol;
        USBD_LoadClassDriver(Device, classId);
        return;
    }
    EnumUrb.OpenEndpoint.MaxPacketSize = g_DeviceTree.m_DeviceDescriptor.bMaxPacketSize0;
    EnumUrb.Header.Length = 0x20;
    EnumUrb.Header.Function = 2;
    EnumUrb.Header.CompleteProc = NULL;
    EnumUrb.OpenEndpoint.EndpointAddress = 0;
    EnumUrb.OpenEndpoint.EndpointType = 0;
    EnumUrb.OpenEndpoint.Interval = 0;
    EnumUrb.OpenEndpoint.LowSpeed = Device->m_PortNumber >> 7;
    EnumUrb.OpenEndpoint.FunctionAddress = Device->m_Address;
    hcd = Device->m_HostController->HcdExtension;
    HCD_SubmitRequest(hcd, &EnumUrb);
    Device->m_DefaultEndpoint = EnumUrb.OpenEndpoint.EndpointHandle;
    EnumUrb.Header.Length = 0x30;
    EnumUrb.Header.Function = 0x40;
    EnumUrb.Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_DeviceEnumStage5;
    EnumUrb.Header.CompleteContext = Device;
    EnumUrb.ControlTransfer.EndpointHandle = Device->m_DefaultEndpoint;
    EnumUrb.ControlTransfer.TransferBuffer = g_DeviceTree.m_ConfigurationDescriptorBuffer;
    EnumUrb.ControlTransfer.TransferBufferLength = 0x50;
    EnumUrb.ControlTransfer.TransferDirection = 2;
    EnumUrb.ControlTransfer.ShortTransferOK = 1;
    EnumUrb.ControlTransfer.InterruptDelay = 0;
    EnumUrb.ControlTransfer.SetupPacket.bmRequestType = 0x80;
    EnumUrb.ControlTransfer.SetupPacket.bRequest = 6;
    EnumUrb.ControlTransfer.SetupPacket.wValue = 0x200;
    EnumUrb.ControlTransfer.SetupPacket.wIndex = 0;
    EnumUrb.ControlTransfer.SetupPacket.wLength = 0x50;
    USBD_SetEnumWatchDog();
    HCD_SubmitRequest(Device->m_HostController->HcdExtension, &EnumUrb);
}

// Address: 0x001C03B0
// Status: matching
void __stdcall USBD_DeviceEnumTimerProc(KDPC *Dpc, PVOID Context, PVOID Arg1, PVOID Arg2)
{
    switch (g_DeviceTree.m_TimerReason) {
    case 0:
        USBD_DeviceEnumStage0();
        break;
    case 1:
        HCD_CancelRequest(g_DeviceTree.m_CurrentEnum->m_HostController->HcdExtension, &EnumUrb);
        break;
    case 2:
        USBD_fDeviceEnumStage1(g_DeviceTree.m_CurrentEnum);
        break;
    case 3:
        USBD_fDeviceEnumStage4(&EnumUrb, g_DeviceTree.m_CurrentEnum);
        break;
    }
}

// Address: 0x00264858
CDeviceTree g_DeviceTree;
