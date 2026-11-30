// CompileFlags: /O1giy /Gz /Gy
/* USBD usbinit.c: IUsbInit, the object XInitDevices uses to collect the resource
   needs of the class drivers (per connector slot) and turn them into the host
   controller's endpoint, transfer descriptor and device node counts.
   Hand decompiled from the 4134 XBE; names and layouts from the XDK 4361 debug
   library. */
#include "segments.h"
#include "usb.h"

#pragma code_seg(".XPPCINIT")
// Address: 0x001BCCD3
// Status: matching
// The NULL test returns 0 first and the loop is in the else arm (family 2: the failure return
// first keeps the pushes after the count test). Found by permute.py, reduced by llm_permute --tidy.
ULONG IUsbInit::GetMaxDeviceTypeCount(XPP_DEVICE_TYPE *XppDeviceType)
{
    ULONG i;

    if (!m_pDeviceTypes) {
        return 0;
    } else {
        for (i = 0; i < m_NumDeviceTypes; i++) {
            if (m_pDeviceTypes[i].DeviceType == XppDeviceType) {
                return m_pDeviceTypes[i].dwPreallocCount;
            }
        }
    }
    return 0;
}
#pragma code_seg(".XPPCODE")


#pragma code_seg(".XPPCINIT")
// The retail object keeps SetToMax as a static helper (the XDK 4361 xapilib.lib copy of
// usbinit.obj has it with a register calling convention and no callers); VC7 inlines it at
// every use, which only happens without /Ob0.
static void SetToMax(UCHAR &dest, UCHAR src)
{
    if (src > dest) {
        dest = src;
    }
}

// Address: 0x001BCD0A
// Status: matching
int IUsbInit::UseDefaultCount()
{
    return m_pDeviceTypes == NULL;
}

// Address: 0x001BCD16
// Status: matching
// Keeps, per connector (direct, top slots, bottom slots), the four largest per-device
// endpoint counts of each kind as a sorted list (the fifth entry is the shift overflow),
// and raises the global quotas. A two-connector requirement with more than four devices
// is split: the first four devices go to the top slots through a recursive call.
// Locals and their frame homes are those of the retail CodeView: ulSlotIndex and
// pConnectorResourceList share the parameter's home, so the default case (no
// assignment) reads pConnectorResourceList from [ebp+8].
void IUsbInit::RegisterResources(USB_RESOURCE_REQUIREMENTS *pResourceRequirements)
{
    ULONG ulMaxDevices = pResourceRequirements->MaxDevices;
    ULONG ulDeviceCount;
    ULONG ulSlotIndex;
    ULONG i;
    USB_RESOURCE_REQUIREMENTS *pConnectorResourceList;

    switch (pResourceRequirements->ConnectorType) {
    case 0:
        pConnectorResourceList = m_Direct;
        break;
    case 1:
        pConnectorResourceList = m_TopSlots;
        break;
    case 2:
        pConnectorResourceList = m_BottomSlots;
        SetToMax(m_TopSlots[0].MaxCompositeInterfaces, pResourceRequirements->MaxCompositeInterfaces);
        if (pResourceRequirements->MaxDevices > 4) {
            pResourceRequirements->MaxDevices -= 4;
            pResourceRequirements->ConnectorType = 1;
            RegisterResources(pResourceRequirements);
            pResourceRequirements->MaxDevices += 4;
            ulMaxDevices -= 4;
            pResourceRequirements->ConnectorType = 2;
        }
        break;
    }

    SetToMax(pConnectorResourceList->MaxCompositeInterfaces, pResourceRequirements->MaxCompositeInterfaces);

    ulSlotIndex = 0;
    ulDeviceCount = ulMaxDevices;
    while (ulDeviceCount && ulSlotIndex < 4) {
        if (pConnectorResourceList[ulSlotIndex].MaxControlEndpoints > pResourceRequirements->MaxControlEndpoints) {
            ulSlotIndex++;
            continue;
        }
        for (i = 4; i > ulSlotIndex; i--) {
            pConnectorResourceList[i].MaxControlEndpoints = pConnectorResourceList[i - 1].MaxControlEndpoints;
        }
        pConnectorResourceList[ulSlotIndex].MaxControlEndpoints = pResourceRequirements->MaxControlEndpoints;
        ulSlotIndex++;
        ulDeviceCount--;
    }

    ulSlotIndex = 0;
    ulDeviceCount = ulMaxDevices;
    while (ulDeviceCount && ulSlotIndex < 4) {
        if (pConnectorResourceList[ulSlotIndex].MaxBulkEndpoints > pResourceRequirements->MaxBulkEndpoints) {
            ulSlotIndex++;
            continue;
        }
        for (i = 4; i > ulSlotIndex; i--) {
            pConnectorResourceList[i].MaxBulkEndpoints = pConnectorResourceList[i - 1].MaxBulkEndpoints;
        }
        pConnectorResourceList[ulSlotIndex].MaxBulkEndpoints = pResourceRequirements->MaxBulkEndpoints;
        ulSlotIndex++;
        ulDeviceCount--;
    }

    ulSlotIndex = 0;
    ulDeviceCount = ulMaxDevices;
    while (ulDeviceCount && ulSlotIndex < 4) {
        if (pConnectorResourceList[ulSlotIndex].MaxInterruptEndpoints > pResourceRequirements->MaxInterruptEndpoints) {
            ulSlotIndex++;
            continue;
        }
        for (i = 4; i > ulSlotIndex; i--) {
            pConnectorResourceList[i].MaxInterruptEndpoints = pConnectorResourceList[i - 1].MaxInterruptEndpoints;
        }
        pConnectorResourceList[ulSlotIndex].MaxInterruptEndpoints = pResourceRequirements->MaxInterruptEndpoints;
        ulSlotIndex++;
        ulDeviceCount--;
    }

    ulSlotIndex = 0;
    ulDeviceCount = ulMaxDevices;
    while (ulDeviceCount && ulSlotIndex < 4) {
        if (pConnectorResourceList[ulSlotIndex].MaxIsochEndpoints > pResourceRequirements->MaxIsochEndpoints) {
            ulSlotIndex++;
            continue;
        }
        for (i = 4; i > ulSlotIndex; i--) {
            pConnectorResourceList[i].MaxIsochEndpoints = pConnectorResourceList[i - 1].MaxIsochEndpoints;
        }
        pConnectorResourceList[ulSlotIndex].MaxIsochEndpoints = pResourceRequirements->MaxIsochEndpoints;
        ulSlotIndex++;
        ulDeviceCount--;
    }

    SetToMax(m_HcdResources.ControlTDQuota, pResourceRequirements->MaxControlEndpoints);
    SetToMax(m_HcdResources.BulkTDQuota, pResourceRequirements->MaxBulkTDperTransfer);
    SetToMax(m_HcdResources.IsochMaxBuffers, pResourceRequirements->MaxIsochMaxBuffers);
}

// Address: 0x001BCF18
// Status: matching
// Totals the per-slot needs into the controller's endpoint and TD counts; the constants add
// the root hub's and the default endpoints' own needs. Local names from the retail
// CodeView (ulControlEndpoints and ulBulkEndpoints have frame homes, ulInterruptEndpoints
// lives in esi). The control-plus-bulk sum is a named local: written inside both totals,
// VC7 reassociates them separately and keeps ulControlEndpoints in memory.
void IUsbInit::Process()
{
    ULONG ulInterruptEndpoints = 0;
    ULONG ulControlEndpoints = 0;
    ULONG ulBulkEndpoints = 0;
    ULONG ulEndpoints;
    ULONG i;

    m_NodeCount = (m_Direct[0].MaxCompositeInterfaces + m_TopSlots[0].MaxCompositeInterfaces + m_BottomSlots[0].MaxCompositeInterfaces) * 4 + 19;
    SetToMax(m_MaxCompositeInterfaces, m_Direct[0].MaxCompositeInterfaces);
    SetToMax(m_MaxCompositeInterfaces, m_BottomSlots[0].MaxCompositeInterfaces);
    SetToMax(m_MaxCompositeInterfaces, m_TopSlots[0].MaxCompositeInterfaces);
    m_NodeCount += m_MaxCompositeInterfaces;
    for (i = 0; i < 4; i++) {
        ulInterruptEndpoints += m_Direct[i].MaxInterruptEndpoints + m_TopSlots[i].MaxInterruptEndpoints + m_BottomSlots[i].MaxInterruptEndpoints;
        ulControlEndpoints += m_Direct[i].MaxControlEndpoints + m_TopSlots[i].MaxControlEndpoints + m_BottomSlots[i].MaxControlEndpoints;
        ulBulkEndpoints += m_Direct[i].MaxBulkEndpoints + m_TopSlots[i].MaxBulkEndpoints + m_BottomSlots[i].MaxBulkEndpoints;
        m_HcdResources.IsochEndpointCount += m_Direct[i].MaxIsochEndpoints;
        m_HcdResources.IsochEndpointCount += m_BottomSlots[i].MaxIsochEndpoints;
        m_HcdResources.IsochEndpointCount += m_TopSlots[i].MaxIsochEndpoints;
    }
    ulInterruptEndpoints += 5;
    ulControlEndpoints += 6;
    if (m_HcdResources.ControlTDQuota < 13) {
        m_HcdResources.ControlTDQuota = 13;
    }
    ulEndpoints = ulControlEndpoints + ulBulkEndpoints;
    m_HcdResources.TDCount = ulEndpoints + ulInterruptEndpoints * 3 + m_HcdResources.BulkTDQuota + m_HcdResources.ControlTDQuota;
    m_HcdResources.EndpointCount = ulEndpoints + ulInterruptEndpoints;
}
#pragma code_seg(".XPPCODE")
