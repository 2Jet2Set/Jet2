/* JSRF Decompilation: XDK/Usb/devconnect.cpp
IUsbDevice, CDeviceTree, 0x001BF6A3-0x001BF9E8.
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



void __stdcall USBD_DeviceAbortEnum(URB *Urb, IUsbDevice *Device);

// Address: 0x001BF6A3
// Status: matching
// Quality: stand-in (the unused node type and the no-link index are bare numbers)
IUsbDevice::IUsbDevice()
{
    m_Type = 0xFF;
    m_Parent = 0x80;
    m_FirstChild = 0x80;
    m_Sibling = 0x80;
}

// Address: 0x001BF6B5
// Status: matching
// Quality: stand-in (the unused node type is a bare number)
void CDeviceTree::FreeDevice(IUsbDevice *Device)
{
    UCHAR index = (UCHAR)(Device - m_Devices);

    m_Devices[index].m_Type = 0xFF;
    m_Devices[index].m_NextFree = m_FirstFree;
    m_FirstFree = index;
}

// Address: 0x001BF6E7
// Status: matching
// Quality: stand-in (the no-link index is a bare number, and the accessor is an inline defined behind its callers)
inline IUsbDevice *IUsbDevice::GetParent() const
{
    if (m_Parent != 0x80) {
        return &g_DeviceTree.m_Devices[m_Parent];
    }
    return NULL;
}

// Address: 0x001BF6FE
// Status: matching
// Quality: stand-in (the no-link index is a bare number, and the accessor is an inline defined behind its callers)
inline IUsbDevice *IUsbDevice::GetFirstChild() const
{
    if (m_FirstChild != 0x80) {
        return &g_DeviceTree.m_Devices[m_FirstChild];
    }
    return NULL;
}

// Address: 0x001BF715
// Status: matching
// Quality: stand-in (the no-link index is a bare number, and the accessor is an inline defined behind its callers)
inline IUsbDevice *IUsbDevice::GetSibling() const
{
    if (m_Sibling != 0x80) {
        return &g_DeviceTree.m_Devices[m_Sibling];
    }
    return NULL;
}

// Address: 0x001BF72C
// Status: matching
// Quality: stand-in (node types, the enumeration stage and the timer reason are bare numbers)
void IUsbDevice::DeviceConnected(UCHAR PortNumber, UCHAR RetryCount)
{
    IUsbDevice *device = g_DeviceTree.AllocDevice();

    if (device) {
        device->m_Type = 0xFE;
        device->m_PortNumber = PortNumber;
        device->m_NextPending = NULL;
        device->m_HostController = m_HostController;
        InsertChild(device);
        if (g_DeviceTree.m_InProgress) {
            device->m_Address = RetryCount;
            device->m_EarliestEnumTime.QuadPart = KeQueryInterruptTime();
            device->m_NextPending = NULL;
            device->m_EarliestEnumTime.QuadPart += 100000;
            if (g_DeviceTree.m_FirstPendingEnum == NULL) {
                g_DeviceTree.m_FirstPendingEnum = device;
            } else {
                IUsbDevice *last = g_DeviceTree.m_FirstPendingEnum;
                while (last->m_NextPending != NULL) {
                    last = last->m_NextPending;
                }
                last->m_NextPending = device;
            }
        } else {
            LARGE_INTEGER due;
            device->m_Type = 0xFD;
            g_DeviceTree.m_RetryCount = RetryCount;
            g_DeviceTree.m_InProgress = TRUE;
            g_DeviceTree.m_DeviceRemoved = FALSE;
            g_DeviceTree.m_CurrentEnum = device;
            g_DeviceTree.m_EnumStage = 0x80;
            device->m_Address = 0;
            g_DeviceTree.m_TimerReason = 0;
            due.QuadPart = -1000000;
            KeSetTimer(&g_DeviceTree.m_EnumTimer, due, &g_DeviceTree.m_EnumDpc);
        }
    }
}

// Address: 0x001BF7F3
// Status: matching
void __stdcall USBD_SetEnumWatchDog(void)
{
    LARGE_INTEGER due;

    g_DeviceTree.m_TimerReason = 1;
    due.QuadPart = -50000000;
    KeSetTimer(&g_DeviceTree.m_EnumTimer, due, &g_DeviceTree.m_EnumDpc);
}

// Address: 0x001BF815
// Status: matching
// Quality: stand-in (the stage and USBD_STATUS_LOWSPEED are bare numbers)
void __stdcall USBD_DeviceEnumStagePre1(LONG Status, PVOID Context)
{
    LARGE_INTEGER due;

    g_DeviceTree.m_EnumStage = 0x81;
    if (Status < 0) {
        USBD_DeviceAbortEnum(NULL, (IUsbDevice *)Context);
    } else {
        if (Status == 0x1000000) {
            ((IUsbDevice *)Context)->m_PortNumber |= 0x80;
        }
        g_DeviceTree.m_TimerReason = 2;
        due.QuadPart = -100000;
        KeSetTimer(&g_DeviceTree.m_EnumTimer, due, &g_DeviceTree.m_EnumDpc);
    }
}

// Address: 0x001BF866
// Status: matching
// Quality: stand-in (the stage and the timer reason are bare numbers)
void __stdcall USBD_DeviceEnumStagePre4(URB *Urb, IUsbDevice *Device)
{
    LARGE_INTEGER due;

    due.QuadPart = -20000;
    g_DeviceTree.m_EnumStage = 0x84;
    g_DeviceTree.m_TimerReason = 3;
    KeSetTimer(&g_DeviceTree.m_EnumTimer, due, &g_DeviceTree.m_EnumDpc);
}

// Address: 0x001BF891
// Status: matching
UCHAR __fastcall USBD_AllocateUsbAddress(USBD_HOST_CONTROLLER *HostController)
{
    UCHAR address;
    UCHAR index = 0;
    ULONG mask = 1;

    for (address = 1; address < 0x80; address++) {
        if (!(HostController->AddressList[index] & mask)) {
            HostController->AddressList[index] |= mask;
            break;
        }
        mask <<= 1;
        if (mask == 0) {
            index++;
            mask = 1;
        }
    }
    address &= 0x7F;
    return address;
}

// Address: 0x001BF8C2
// Status: matching
void __fastcall USBD_FreeUsbAddress(USBD_HOST_CONTROLLER *HostController, UCHAR Address)
{
    UCHAR index = 0;

    Address--;
    while (Address > 0x1F) {
        index++;
        Address -= 0x20;
    }
    HostController->AddressList[index] &= ~(1 << Address);
}

// Address: 0x001BF8F6
// Status: matching
// Quality: stand-in (the host controller is reached by a raw offset back from the HCD extension)
extern "C" void __stdcall USBD_DeviceConnected(PVOID HcdExtension, ULONG PortNumber)
{
    USBD_HOST_CONTROLLER *hc = (USBD_HOST_CONTROLLER *)((UCHAR *)HcdExtension - 0x18);

    hc->RootHub->DeviceConnected((UCHAR)PortNumber, 5);
}

// Address: 0x001BF90B
// Status: matching
// Quality: stand-in (the root hub's node type is a bare number)
void __stdcall USBD_DeviceEnumStage0(void)
{
    IUsbDevice *device = g_DeviceTree.m_CurrentEnum;
    PVOID hcd = device->m_HostController->HcdExtension;
    IUsbDevice *parent;

    if (g_DeviceTree.m_DeviceRemoved) {
        USBD_DeviceAbortEnum(NULL, device);
    } else {
        g_DeviceTree.m_EnumStage = 0;
        parent = device->GetParent();
        if (parent->m_Type == 0) {
            HCD_ResetRootHubPort(hcd, device->m_PortNumber & 0x7F, USBD_DeviceEnumStagePre1, device);
        } else {
            USBHUB_DisableResetPort(parent, device->m_PortNumber & ~0x80, device, FALSE);
        }
    }
}

// Address: 0x001BF96D
// Status: matching
// A tail call; the hub and the root hub finish a port reset here.
void IUsbDevice::ResetComplete(LONG status, PVOID Context)
{
    USBD_DeviceEnumStagePre1(status, Context);
}

// Address: 0x001BF972
// Status: matching
// Quality: stand-in (node types are bare numbers)
void IUsbDevice::RemoveComplete()
{
    IUsbDevice *parent;

    if (m_ClassSpecificType != 0xFF) {
        XPP_DEVICE_TYPE *type = m_ClassDriver->DeviceTypes[m_ClassSpecificType];
        if (type) {
            XdReportDeviceInsertionRemoval(type, m_ExternalPort, FALSE);
        }
    }
    if (m_Type == 5) {
        parent = GetParent();
        if (!parent->RemoveChild(this)) {
            USBD_FreeUsbAddress(parent->m_HostController, parent->m_Address);
            g_DeviceTree.FreeDevice(parent);
        }
    } else if (m_Address) {
        USBD_FreeUsbAddress(m_HostController, m_Address);
    }
    g_DeviceTree.FreeDevice(this);
}

// Address: 0x001BF9E8
// Status: matching
// Quality: stand-in (the composite node type is a bare number)
void __stdcall USBD_CompleteDeviceDisconnected(IUsbDevice *Device)
{
    if (Device->m_Type == 4) {
        IUsbDevice *child = Device->GetFirstChild();
        while (child) {
            IUsbDevice *next = child->GetSibling();
            if (child->m_ClassDriver) {
                child->m_ClassDriver->RemoveDevice(child);
            } else {
                child->RemoveComplete();
            }
            child = next;
        }
    } else if (Device->m_ClassDriver) {
        Device->m_ClassDriver->RemoveDevice(Device);
    } else {
        Device->RemoveComplete();
    }
}
