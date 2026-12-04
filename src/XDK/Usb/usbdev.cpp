// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* USBD usbdev.c: IUsbDevice request submission, default endpoint sharing among the
   interfaces of a composite device, child links, status translation and the
   external (front panel) port number.
   Hand decompiled from the 4134 XBE; names and signatures from the XDK 4361 debug
   library. */
#include "segments.h"
#include "usb.h"

// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
typedef struct _XBOX_HARDWARE_INFO { ULONG Flags; UCHAR GpuRevision; UCHAR McpRevision; UCHAR reserved[2]; } XBOX_HARDWARE_INFO;

extern "C" {
__declspec(dllimport) XBOX_HARDWARE_INFO XboxHardwareInfo;
__declspec(dllimport) LONG __stdcall KeSetEvent(KEVENT *Event, LONG Increment, BOOLEAN Wait);
__declspec(dllimport) LONG __stdcall KeWaitForSingleObject(PVOID Object, int WaitReason, char WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Timeout);
LONG __stdcall HCD_SubmitRequest(PVOID HcdExtension, URB *Urb);
LONG __stdcall HCD_CancelRequest(PVOID HcdExtension, URB *Urb);
VOID __stdcall USBD_CompleteRequest(URB *Urb);
}


// Folded with 0x001BDF3C (xid.cpp's XID_SyncComplete) by identical-code folding
void __stdcall USBD_SubmitSynchronousRequestComplete(URB *Urb, KEVENT *Event)
{
    KeSetEvent(Event, 0, FALSE);
}

// Address: 0x001C0404
// Status: matching
LONG IUsbDevice::CancelRequest(URB *Urb)
{
    return HCD_CancelRequest(m_HostController->HcdExtension, Urb);
}

// Address: 0x001C0417
// Status: matching
void *IUsbDevice::GetExtension() const
{
    return m_ClassDriverExtension;
}

// Address: 0x001C041B
// Status: matching
void *IUsbDevice::SetExtension(void *Extension)
{
    void *old = m_ClassDriverExtension;

    m_ClassDriverExtension = Extension;
    return old;
}

// Address: 0x001C0428
// Status: matching
UCHAR IUsbDevice::GetInterfaceNumber() const
{
    return m_bInterfaceNumber;
}

// Address: 0x001C042C
// Status: matching
void IUsbDevice::SetClassSpecificType(UCHAR ClassSpecificType)
{
    m_ClassSpecificType = ClassSpecificType;
}

// Address: 0x001C0436
// Status: matching
// The original compare tree (pivot 0xC000000F, then a range test) is what the compiler builds for a
// switch whose cases include the whole run 0xC0000000..0xC000000E; an if chain gives a linear tree.
ULONG __stdcall IUsbDevice::Win32FromUsbdStatus(LONG UsbdStatus)
{
    ULONG result;

    switch (UsbdStatus) {
    default:
        result = 0x1F;
        break;
    case (LONG)0xC000000F:
        result = 0x4C7;
        break;
    case (LONG)0x80000000:
    case (LONG)0xC0000000:
    case (LONG)0xC0000001:
    case (LONG)0xC0000002:
    case (LONG)0xC0000003:
    case (LONG)0xC0000004:
    case (LONG)0xC0000005:
    case (LONG)0xC0000006:
    case (LONG)0xC0000007:
    case (LONG)0xC0000008:
    case (LONG)0xC0000009:
    case (LONG)0xC000000A:
    case (LONG)0xC000000B:
    case (LONG)0xC000000C:
    case (LONG)0xC000000D:
    case (LONG)0xC000000E:
    case (LONG)0xC0000010:
        result = 0x45D;
        break;
    case (LONG)0x80000100:
        result = 0xE;
        break;
    case (LONG)0x80000800:
        result = 0x5AA;
        break;
    case 0:
        result = 0;
        break;
    case 0x40000000:
        result = 0x3E5;
        break;
    }
    return result;
}

// Address: 0x001C04A4
// Status: matching
LONG __stdcall IUsbDevice::NtStatusFromUsbdStatus(LONG UsbdStatus)
{
    LONG result;

    switch (UsbdStatus) {
    case (LONG)0xC000000F:
        result = (LONG)0xC0000120;
        break;
    case (LONG)0x80000000:
    case (LONG)0xC0000000:
    case (LONG)0xC0000001:
    case (LONG)0xC0000002:
    case (LONG)0xC0000003:
    case (LONG)0xC0000004:
    case (LONG)0xC0000005:
    case (LONG)0xC0000006:
    case (LONG)0xC0000007:
    case (LONG)0xC0000008:
    case (LONG)0xC0000009:
    case (LONG)0xC000000A:
    case (LONG)0xC000000B:
    case (LONG)0xC000000C:
    case (LONG)0xC000000D:
    case (LONG)0xC000000E:
    case (LONG)0xC0000010:
        result = (LONG)0xC0000185;
        break;
    case (LONG)0x80000100:
    case (LONG)0x80000800:
        result = (LONG)0xC000009A;
        break;
    case 0:
        result = 0;
        break;
    case 0x40000000:
        result = 0x103;
        break;
    default:
        result = (LONG)0xC0000001;
        break;
    }
    return result;
}

// Address: 0x001C0510
// Status: matching
const USB_INTERFACE_DESCRIPTOR *IUsbDevice::GetInterfaceDescriptor() const
{
    return g_DeviceTree.m_InterfaceDescriptor;
}

// Address: 0x001C0516
// Status: matching
const USB_ENDPOINT_DESCRIPTOR *IUsbDevice::GetEndpointDescriptor(UCHAR EndpointType, UCHAR InDirection, UCHAR Index) const
{
    const UCHAR *descriptor = (const UCHAR *)g_DeviceTree.m_InterfaceDescriptor;
    const UCHAR *end = g_DeviceTree.m_ConfigurationDescriptorBuffer + *(USHORT *)&g_DeviceTree.m_ConfigurationDescriptorBuffer[2];
    const USB_ENDPOINT_DESCRIPTOR *found = NULL;
    UCHAR type;

    do {
        if (descriptor[0] == 0) {
            break;
        }
        descriptor += descriptor[0];
        if (descriptor >= end) {
            break;
        }
        type = descriptor[1];
        if (type == 5 && (descriptor[3] & 3) == EndpointType && EndpointType != 0
            && ((~(descriptor[2] >> 7)) & 1) == (InDirection == 0)) {
            if (Index-- == 0) {
                found = (const USB_ENDPOINT_DESCRIPTOR *)descriptor;
                break;
            }
        }
    } while (descriptor[1] != 4);
    return found;
}

// Address: 0x001C058C
// Status: matching
ULONG IUsbDevice::GetPort() const
{
    return m_ExternalPort;
}

// Address: 0x001C0590
// Status: matching
LONG IUsbDevice::OpenDefaultEndpoint(URB *Urb)
{
    IUsbDevice *parent = NULL;
    LONG status;

    if (m_Type == 5) {
        parent = GetParent();
        if (parent->m_DefaultEndpoint) {
            m_DefaultEndpoint = parent->m_DefaultEndpoint;
            Urb->Header.Status = 0;
            USBD_CompleteRequest(Urb);
            return 0;
        }
    }
    Urb->OpenEndpoint.FunctionAddress = m_Address;
    Urb->OpenEndpoint.EndpointAddress = 0;
    Urb->OpenEndpoint.EndpointType = 0;
    Urb->OpenEndpoint.MaxPacketSize = m_MaxPacket0;
    UCHAR lowSpeed = m_PortNumber >> 7;
    Urb->OpenEndpoint.DataToggleBits = NULL;
    Urb->OpenEndpoint.LowSpeed = lowSpeed;
    Urb->Header.Function = 2;
    status = HCD_SubmitRequest(m_HostController->HcdExtension, Urb);
    if (status >= 0) {
        m_DefaultEndpoint = Urb->OpenEndpoint.EndpointHandle;
        if (parent) {
            parent->m_DefaultEndpoint = Urb->OpenEndpoint.EndpointHandle;
        }
    }
    Urb->OpenEndpoint.EndpointHandle = NULL;
    return status;
}

// Address: 0x001C0616
// Status: matching
LONG IUsbDevice::CloseDefaultEndpoint(URB *Urb)
{
    PVOID endpoint = m_DefaultEndpoint;

    m_DefaultEndpoint = NULL;
    if (m_Type == 5) {
        IUsbDevice *sibling = GetParent()->GetFirstChild();
        while (sibling) {
            if (sibling->m_DefaultEndpoint == endpoint) {
                Urb->Header.Status = 0;
                USBD_CompleteRequest(Urb);
                return 0;
            }
            sibling = sibling->GetSibling();
        }
        GetParent()->m_DefaultEndpoint = NULL;
    }
    Urb->CloseEndpoint.DataToggleBits = NULL;
    Urb->Header.Function = 0x43;
    Urb->CloseEndpoint.EndpointHandle = endpoint;
    return HCD_SubmitRequest(m_HostController->HcdExtension, Urb);
}

// Address: 0x001C0682
// Status: matching
IUsbDevice *IUsbDevice::FindChild(UCHAR PortNumber) const
{
    IUsbDevice *child = GetFirstChild();

    while (child) {
        if ((child->m_PortNumber & ~0x80) == (PortNumber & ~0x80)) {
            break;
        }
        child = child->GetSibling();
    }
    return child;
}

// Address: 0x001C06B3
// Status: matching
void IUsbDevice::InsertChild(IUsbDevice *child)
{
    UCHAR nodeIndex = (UCHAR)(child - g_DeviceTree.m_Devices);
    IUsbDevice *last;

    child->m_Sibling = 0x80;
    child->m_Parent = (UCHAR)(this - g_DeviceTree.m_Devices);
    last = GetFirstChild();
    if (last == NULL) {
        m_FirstChild = nodeIndex;
    } else {
        while (last->m_Sibling != 0x80) {
            last = last->GetSibling();
        }
        last->m_Sibling = nodeIndex;
    }
}

// Address: 0x001C06FB
// Status: matching
UCHAR IUsbDevice::RemoveChild(IUsbDevice *child)
{
    IUsbDevice *previous = GetFirstChild();
    UCHAR moreChildren = TRUE;

    if (previous == child) {
        UCHAR next = child->m_Sibling;
        m_FirstChild = next;
        if (next == 0x80) {
            moreChildren = FALSE;
        }
    } else {
        for (; previous != NULL; previous = previous->GetSibling()) {
            if (previous->GetSibling() == child) {
                break;
            }
        }
        if (previous) {
            previous->m_Sibling = child->m_Sibling;
        }
    }
    child->m_Sibling = 0x80;
    child->m_Parent = 0x80;
    return moreChildren;
}

// Address: 0x001C0757
// Status: matching
void IUsbDevice::SetExternalPortWithoutHub(IUsbDevice **pParentArray, unsigned int DeviceIndex)
{
    LONG port = (pParentArray[1]->m_PortNumber & 0x7F) - 1;

    m_ExternalPort = port;
    if (port >= 4) {
        m_ExternalPort = 0x20;
        return;
    }
    m_ExternalPort = port ^ 2;
    if (pParentArray[DeviceIndex]->m_Type == 1) {
        if (DeviceIndex != 1) {
            m_ExternalPort = 0x20;
        }
    } else if (DeviceIndex > 1) {
        unsigned int hubPort = (pParentArray[2]->m_PortNumber & 0x7F) - 1;
        if (hubPort > 3) {
            m_ExternalPort = 0x20;
        } else if (hubPort == 2) {
            m_ExternalPort = (port ^ 2) + 0x10;
        }
    }
}

// Address: 0x001C07BE
// Status: matching
LONG IUsbDevice::SubmitRequest(URB *Urb)
{
    UCHAR block = FALSE;
    KEVENT SyncEvent;
    LONG status;

    if ((Urb->Header.Function & 0x40) && Urb->Header.CompleteProc == NULL) {
        block = TRUE;
        SyncEvent.Header.Type = 0;
        SyncEvent.Header.Size = 4;
        SyncEvent.Header.SignalState = 0;
        SyncEvent.Header.WaitListHead.Flink = SyncEvent.Header.WaitListHead.Blink = &SyncEvent.Header.WaitListHead;
        Urb->Header.CompleteProc = (void (__stdcall *)(URB *, PVOID))USBD_SubmitSynchronousRequestComplete;
        Urb->Header.CompleteContext = &SyncEvent;
    }
    switch (Urb->Header.Function) {
    case 2:
        Urb->OpenEndpoint.FunctionAddress = m_Address;
        Urb->OpenEndpoint.DataToggleBits = &m_DataToggleBits;
        Urb->OpenEndpoint.LowSpeed = m_PortNumber >> 7;
        break;
    case 9:
        Urb->IsochOpenEndpoint.FunctionAddress = m_Address;
        break;
    case 0x40:
        if (Urb->ControlTransfer.EndpointHandle == NULL) {
            Urb->ControlTransfer.EndpointHandle = m_DefaultEndpoint;
        }
        if (Urb->ControlTransfer.SetupPacket.bRequest == 9) {
            m_DataToggleBits = 0;
        }
        break;
    case 0x43:
        Urb->CloseEndpoint.DataToggleBits = &m_DataToggleBits;
        break;
    case 0x82:
        status = OpenDefaultEndpoint(Urb);
        goto done;
    case 0xC3:
        status = CloseDefaultEndpoint(Urb);
        goto done;
    }
    status = HCD_SubmitRequest(m_HostController->HcdExtension, Urb);
done:
    if (block) {
        if ((status & 0xC0000000) == 0x40000000) {
            KeWaitForSingleObject(&SyncEvent, 0, 0, 0, NULL);
            status = Urb->Header.Status;
        }
        Urb->Header.CompleteProc = NULL;
        Urb->Header.CompleteContext = NULL;
    }
    return status;
}

// Address: 0x001C08AB
// Status: matching
// The hub test is negated with the 0x20 store as its then-arm (BOOL form): VC7 then places that
// block right after the second test, as the original does.
void IUsbDevice::SetExternalPortWithHub(IUsbDevice **pParentArray, unsigned int DeviceIndex)
{
    IUsbDevice **top = &pParentArray[1];

    BOOL external = !((*top)->m_Type == 1 && ((*top)->m_PortNumber & 0x7F) == 1);
    if (external) {
        m_ExternalPort = 0x20;
    } else {
        if (DeviceIndex == 1) {
            m_ExternalPort = 0;
        } else {
            *top = pParentArray[0];
            SetExternalPortWithoutHub(top, DeviceIndex - 1);
        }
    }
}

// Address: 0x001C08ED
// Status: matching
// Collects the chain of parents up to the root hub (index 5 is the device, lower
// indices its ancestors) and lets the console-specific routine derive the external
// port. The two calls share their arguments through locals: the original pushes
// them once before the branch.
void IUsbDevice::SetExternalPort()
{
    IUsbDevice *pParentArrayBuffer[6];
    int i = 5;

    pParentArrayBuffer[5] = this;
    do {
        i--;
        pParentArrayBuffer[i] = pParentArrayBuffer[i + 1]->GetParent();
    } while (pParentArrayBuffer[i]->m_Type != 0);
    {
        unsigned int deviceIndex = 5 - i;
        IUsbDevice **parents = &pParentArrayBuffer[i];

        if (XboxHardwareInfo.Flags & 1) {
            SetExternalPortWithHub(parents, deviceIndex);
        } else {
            SetExternalPortWithoutHub(parents, deviceIndex);
        }
    }
}

