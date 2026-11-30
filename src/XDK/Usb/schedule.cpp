// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD schedule.c: the host controller's endpoint schedule (interrupt tree, control
   and bulk lists) and its bandwidth bookkeeping.
   Hand decompiled from the 4134 XBE; names and layouts from the XDK 4361 debug
   library. */
#include "segments.h"
#include "ohcd.h"

#define OHCD_GET_PARENT_INTERRUPT_INDEX(_index_)    ((_index_) >> 1)
#define OHCD_GET_CHILD1_INTERRUPT_INDEX(_index_)    ((_index_) << 1)
#define OHCD_GET_CHILD2_INTERRUPT_INDEX(_index_)    (((_index_) << 1) + 1)
#define OHCD_GET_SIBLING_INTERRUPT_INDEX(_index_)   ((_index_) ^ 1)

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD50A
// Status: matching
// The bandwidth fields are written through a schedule pointer: the compiler then
// cannot separate those stores from the OperationalRegisters member, so the register
// pointer is reloaded after the BandwidthTotal store as in the original.
extern "C" void __fastcall OHCD_ScheduleInitialize(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    OHCD_ENDPOINT_SCHEDULE *schedule = &DeviceExtension->Schedule;

    DeviceExtension->OperationalRegisters->HcHCCA = (ULONG)DeviceExtension->HCCA - OHCD_GlobalPool.VirtualToPhysical;
    DeviceExtension->OperationalRegisters->HcPeriodCurrentED = 0;
    DeviceExtension->OperationalRegisters->HcControlHeadED = 0;
    DeviceExtension->OperationalRegisters->HcControlCurrentED = 0;
    DeviceExtension->OperationalRegisters->HcBulkHeadED = 0;
    DeviceExtension->OperationalRegisters->HcBulkCurrentED = 0;
    DeviceExtension->OperationalRegisters->HcDoneHead = 0;
    schedule->BandwidthTotal = 0x2778;
    DeviceExtension->OperationalRegisters->HcPeriodicStart = 0x2A2F;
    schedule->BandwidthPeriodic = 0x2374;
    DeviceExtension->OperationalRegisters->HcLSThreshold = USBD_CalculateUsbBandwidth(8, 3, 1);
}
#pragma code_seg(".XPPCODE")

extern "C" {
void __fastcall OHCD_HookNewEndpointToChildren(OHCD_DEVICE_EXTENSION *DeviceExtension, ULONG PhysicalAddress, UCHAR Index);
ULONG __fastcall OHCD_ReverseBits(ULONG Count, ULONG Value);
}

// Address: 0x001C2420
// Status: matching
extern "C" void __fastcall OHCD_ScheduleAddEndpointControlOrBulk(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    OHCD_ENDPOINT **head;
    ULONG *headRegister;

    if (Endpoint->EndpointType == 0) {
        head = &DeviceExtension->Schedule.ControlHead;
        headRegister = &DeviceExtension->OperationalRegisters->HcControlHeadED;
    } else {
        head = &DeviceExtension->Schedule.BulkHead;
        headRegister = &DeviceExtension->OperationalRegisters->HcBulkHeadED;
    }
    Endpoint->Next = *head;
    *head = Endpoint;
    if (Endpoint->Next == NULL) {
        Endpoint->HcEndpointDescriptor.NextED = 0;
    } else {
        Endpoint->HcEndpointDescriptor.NextED = Endpoint->Next->PhysicalAddress;
    }
    *headRegister = Endpoint->PhysicalAddress;
}

// Address: 0x001C245D
// Status: matching
extern "C" void __fastcall OHCD_ScheduleRemoveEndpointControlOrBulk(OHCD_DEVICE_EXTENSION *DeviceExtension, OHCD_ENDPOINT *Endpoint)
{
    OHCD_ENDPOINT **head;
    ULONG *headRegister;
    OHCD_ENDPOINT *previous;
    OHCD_ENDPOINT *current;

    if (Endpoint->EndpointType == 0) {
        head = &DeviceExtension->Schedule.ControlHead;
        headRegister = &DeviceExtension->OperationalRegisters->HcControlHeadED;
    } else {
        head = &DeviceExtension->Schedule.BulkHead;
        headRegister = &DeviceExtension->OperationalRegisters->HcBulkHeadED;
    }
    previous = NULL;
    current = *head;
    do {
        if (Endpoint == current) {
            break;
        }
        previous = current;
        current = current->Next;
    } while (current != NULL);
    if (previous != NULL) {
        previous->Next = current->Next;
        previous->HcEndpointDescriptor.NextED = current->HcEndpointDescriptor.NextED;
    } else {
        *head = current->Next;
        *headRegister = current->HcEndpointDescriptor.NextED;
    }
}

// Address: 0x001C24AD
// Status: matching
extern "C" ULONG __fastcall OHCD_ReverseBits(ULONG Count, ULONG Value)
{
    ULONG result = 0;

    if (Count > 0) {
        do {
            result = (Value & 1) + result * 2;
            Value >>= 1;
        } while (--Count != 0);
    }
    return result;
}

// Address: 0x001C24C3
// Status: matching
// Hooks the endpoint list at PhysicalAddress under both children of interrupt node
// Index (recursing through empty nodes) or, for a leaf, into the HCCA table. The
// second child is written Index << 1: spelled Index * 2 it is CSE'd with the first
// child's Index * 2 + 1 and Index joins the child's callee-saved register.
extern "C" void __fastcall OHCD_HookNewEndpointToChildren(OHCD_DEVICE_EXTENSION *DeviceExtension, ULONG PhysicalAddress, UCHAR Index)
{
    UCHAR pass;
    UCHAR node;

    if (Index >= 0x20) {
        DeviceExtension->HCCA->InterruptTable[OHCD_ReverseBits(5, Index - 0x20)] = PhysicalAddress;
        return;
    }
    for (pass = 0, node = Index * 2 + 1; pass < 2; pass++) {
        OHCD_INTERRUPT_SCHEDULE_NODE *scheduleNode = &DeviceExtension->Schedule.InterruptSchedule[node];

        if (scheduleNode->EndpointHead == NULL) {
            OHCD_HookNewEndpointToChildren(DeviceExtension, PhysicalAddress, node);
        } else {
            scheduleNode->EndpointTail->HcEndpointDescriptor.NextED = PhysicalAddress;
        }
        node = Index << 1;
        if (node == 0) {
            break;
        }
    }
}


// Address: 0x001C253A
// Status: matching
// The interrupt schedule is a binary tree of 64 nodes (node n has children 2n and
// 2n+1; nodes 32..63 are the leaves hooked into the HCCA). An interrupt endpoint
// goes into the least loaded node of the level matching its polling interval.
extern "C" USBD_STATUS __fastcall OHCD_ScheduleAddEndpointPeriodic(POHCD_DEVICE_EXTENSION DeviceExtension, POHCD_ENDPOINT Endpoint)
{
    POHCD_ENDPOINT_SCHEDULE schedule = &DeviceExtension->Schedule;
    UCHAR   node, nodeTemp, nodeMin, nodeMax, nodeBest;
    USHORT  bestBandwidth, nodeBandwidth;

    if(USB_ENDPOINT_TYPE_INTERRUPT == Endpoint->EndpointType)
    {
        //
        //  The polling interval is a maximum: find the level of the tree with
        //  the longest interval that is not longer.
        //
        for(nodeMin = 32; nodeMin > Endpoint->PollingInterval; nodeMin >>= 1);
        nodeMax = 2*nodeMin - 1;
        bestBandwidth = 12000;  //Certainly larger than the available bandwidth
        for(node = nodeMin; node <= nodeMax; node++)
        {
            nodeBandwidth = schedule->InterruptSchedule[node].BandwidthChildren +
                            schedule->InterruptSchedule[node].Bandwidth +
                            schedule->InterruptSchedule[node].BandwidthParents;
            if(nodeBandwidth < bestBandwidth)
            {
                bestBandwidth = nodeBandwidth;
                nodeBest = node;
            }
        }
    }
    else
    {
        //
        //  Isochronous endpoints go in node 0.
        //
        bestBandwidth = schedule->InterruptSchedule[0].BandwidthChildren +
                        schedule->InterruptSchedule[0].Bandwidth;
        nodeBest = 0;
    }

    if( (bestBandwidth + Endpoint->Bandwidth) > schedule->BandwidthPeriodic )
    {
        return USBD_STATUS_NO_BANDWIDTH;
    }

    Endpoint->ScheduleIndex = nodeBest;
    schedule->InterruptSchedule[nodeBest].Bandwidth += Endpoint->Bandwidth;

    //
    //  Every node below the new one has it as a parent.
    //
    if(nodeBest == 0)
    {
        nodeMin = nodeMax = 1;
    }
    else
    {
        nodeMin = OHCD_GET_CHILD1_INTERRUPT_INDEX(nodeBest);
        nodeMax = OHCD_GET_CHILD2_INTERRUPT_INDEX(nodeBest);
    }
    while(nodeMax <=64)
    {
        for(node = nodeMin; node <= nodeMax; node++)
        {
            schedule->InterruptSchedule[node].BandwidthParents += Endpoint->Bandwidth;
        }
        nodeMin = OHCD_GET_CHILD1_INTERRUPT_INDEX(nodeMin);
        nodeMax = OHCD_GET_CHILD2_INTERRUPT_INDEX(nodeMax);
    }

    //
    //  A parent carries the bandwidth of its heavier child.
    //
    node = nodeBest;
    while(node > 1)
    {
        nodeTemp = OHCD_GET_SIBLING_INTERRUPT_INDEX(node);
        if(
            (schedule->InterruptSchedule[node].BandwidthChildren
            + schedule->InterruptSchedule[node].Bandwidth)
            <=
            (schedule->InterruptSchedule[nodeTemp].BandwidthChildren
            + schedule->InterruptSchedule[nodeTemp].Bandwidth)
        ) break;
        nodeTemp = OHCD_GET_PARENT_INTERRUPT_INDEX(node);
        schedule->InterruptSchedule[nodeTemp].BandwidthChildren =
            schedule->InterruptSchedule[node].BandwidthChildren +
            schedule->InterruptSchedule[node].Bandwidth;
        node = nodeTemp;
    }
    if(node == 1)
    {
        schedule->InterruptSchedule[0].BandwidthChildren =
                schedule->InterruptSchedule[1].BandwidthChildren +
                schedule->InterruptSchedule[1].Bandwidth;
    }

    if(NULL == schedule->InterruptSchedule[nodeBest].EndpointHead)
    {
        //
        //  First endpoint of the node: it leads to the head of the nearest
        //  parent that has one.
        //
        node = OHCD_GET_PARENT_INTERRUPT_INDEX(nodeBest);
        while( !schedule->InterruptSchedule[node].EndpointHead && node)
        {
            node = OHCD_GET_PARENT_INTERRUPT_INDEX(node);
        }
        if(schedule->InterruptSchedule[node].EndpointHead)
        {
            Endpoint->HcEndpointDescriptor.NextED = schedule->InterruptSchedule[node].EndpointHead->PhysicalAddress;
        }
        schedule->InterruptSchedule[nodeBest].EndpointHead = Endpoint;
        schedule->InterruptSchedule[nodeBest].EndpointTail = Endpoint;
        Endpoint->Next = NULL;
    }
    else
    {
        Endpoint->Next = schedule->InterruptSchedule[nodeBest].EndpointHead;
        schedule->InterruptSchedule[nodeBest].EndpointHead = Endpoint;
        Endpoint->HcEndpointDescriptor.NextED = Endpoint->Next->PhysicalAddress;
    }

    OHCD_HookNewEndpointToChildren(DeviceExtension, Endpoint->PhysicalAddress, nodeBest);
    return USBD_STATUS_SUCCESS;
}

// Address: 0x001C2716
// Status: matching
extern "C" void __fastcall OHCD_ScheduleRemoveEndpointPeriodic(POHCD_DEVICE_EXTENSION DeviceExtension, POHCD_ENDPOINT Endpoint)
{
    POHCD_ENDPOINT_SCHEDULE schedule = &DeviceExtension->Schedule;
    UCHAR node = Endpoint->ScheduleIndex;
    UCHAR nodeMin, nodeMax, nodeTemp, nodeParent;
    POHCD_ENDPOINT previousEndpoint, currentEndpoint;
    ULONG nextPhysicalAddress;
    USHORT endpointBandwidth = Endpoint->Bandwidth;

    //
    //  Find the endpoint in its node.
    //
    previousEndpoint = NULL;
    currentEndpoint = schedule->InterruptSchedule[node].EndpointHead;
    do
    {
        if(currentEndpoint == Endpoint) break;
        previousEndpoint = currentEndpoint;
        currentEndpoint = currentEndpoint->Next;
    } while(currentEndpoint);

    //
    //  What follows it: the next one of the node, or the head of the nearest
    //  parent that has one.
    //
    if(NULL == currentEndpoint->Next)
    {
        schedule->InterruptSchedule[node].EndpointTail = previousEndpoint;
        nextPhysicalAddress = 0;
        if(node)  // The tail of the node 0, never has an endpoint after it.
        {
            nodeTemp = OHCD_GET_PARENT_INTERRUPT_INDEX(node);
            while( !schedule->InterruptSchedule[nodeTemp].EndpointHead && nodeTemp)
            {
                nodeTemp = OHCD_GET_PARENT_INTERRUPT_INDEX(nodeTemp);
            }
            if(schedule->InterruptSchedule[nodeTemp].EndpointHead)
            {
                nextPhysicalAddress = schedule->InterruptSchedule[nodeTemp].EndpointHead->PhysicalAddress;
            }
        }
    } else
    {
        nextPhysicalAddress = currentEndpoint->Next->PhysicalAddress;
    }

    if(NULL == previousEndpoint)
    {
        schedule->InterruptSchedule[node].EndpointHead = currentEndpoint->Next;
        OHCD_HookNewEndpointToChildren(
                    DeviceExtension,
                    nextPhysicalAddress,
                    node
                    );
    }
    else
    {
        previousEndpoint->Next = currentEndpoint->Next;
        previousEndpoint->HcEndpointDescriptor.NextED = nextPhysicalAddress;
    }

    //
    //  Give the bandwidth back.
    //
    schedule->InterruptSchedule[node].Bandwidth -= endpointBandwidth;
    if(node == 0)
    {
        nodeMin = nodeMax = 1;
    }
    else
    {
        nodeMin = OHCD_GET_CHILD1_INTERRUPT_INDEX(node);
        nodeMax = OHCD_GET_CHILD2_INTERRUPT_INDEX(node);
    }
    while(nodeMax <=64)
    {
        for(nodeTemp = nodeMin; nodeTemp <= nodeMax; nodeTemp++)
        {
            schedule->InterruptSchedule[nodeTemp].BandwidthParents -= Endpoint->Bandwidth;
        }
        nodeMin = OHCD_GET_CHILD1_INTERRUPT_INDEX(nodeMin);
        nodeMax = OHCD_GET_CHILD2_INTERRUPT_INDEX(nodeMax);
    }
    while(node > 1)
    {
        nodeTemp = OHCD_GET_SIBLING_INTERRUPT_INDEX(node);
        nodeParent = OHCD_GET_PARENT_INTERRUPT_INDEX(node);
        if(
            (schedule->InterruptSchedule[node].BandwidthChildren
            + schedule->InterruptSchedule[node].Bandwidth)
            <=
            (schedule->InterruptSchedule[nodeTemp].BandwidthChildren
            + schedule->InterruptSchedule[nodeTemp].Bandwidth)
        )
        {
            if(
                (schedule->InterruptSchedule[nodeTemp].BandwidthChildren + schedule->InterruptSchedule[nodeTemp].Bandwidth)
                == schedule->InterruptSchedule[nodeParent].BandwidthChildren
            ) {
             break;
            } else
            {
                node = nodeTemp;
            }
        }
        schedule->InterruptSchedule[nodeParent].BandwidthChildren =
            schedule->InterruptSchedule[node].BandwidthChildren +
            schedule->InterruptSchedule[node].Bandwidth;
        node = nodeParent;
    }
    if(node == 1)
    {
        schedule->InterruptSchedule[0].BandwidthChildren =
                schedule->InterruptSchedule[1].BandwidthChildren +
                schedule->InterruptSchedule[1].Bandwidth;
    }
}
