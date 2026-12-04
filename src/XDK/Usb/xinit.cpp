// CompileFlags: /O1giy /Ob1 /Gz /Gy
/* xapilib USBD_Init: what XInitDevices (xpp.cpp), the entry point a title calls once, does to initialize the USB
   stack. It collects the resource needs of every class driver in the class driver
   table (each driver's Init registers its needs with the IUsbInit), derives the host
   controller and device tree sizes, and enumerates the hardware. Hand decompiled from
   the 4134 XBE; names and signatures from the XDK 4361 debug library. */
#include "segments.h"
#include "usb.h"

extern "C" {
// Layout: stand-in (the kernel's and the SDK's prototypes and types, written out in the file)
__declspec(dllimport) PVOID __stdcall ExAllocatePool(ULONG NumberOfBytes);
__declspec(dllimport) void __stdcall ExFreePool(PVOID Pointer);
void __stdcall HCD_DriverEntry(HCD_RESOURCE_REQUIREMENTS *ResourceRequirements);
void __stdcall HCD_EnumHardware(void);
}
inline void *operator new(unsigned int, void *Memory) { return Memory; }

extern "C" USB_CLASS_DRIVER_DESCRIPTION *USBD_BeginClassDescriptionTable;
extern "C" USB_CLASS_DRIVER_DESCRIPTION *USBD_EndClassDescriptionTable[3];
extern UCHAR GLOBAL_HostControllerCount;

#pragma code_seg(".XPPCINIT")
// Address: 0x001BCBCC
// Status: matching
extern "C" void __stdcall USBD_Init(ULONG dwPreallocTypeCount, XDEVICE_PREALLOC_TYPE *PreallocTypes)
{
    IUsbInit *pUsbInit;
    void *memory;
    USB_CLASS_DRIVER_DESCRIPTION **driver;

    memory = ExAllocatePool(sizeof(IUsbInit));
    if (memory != NULL) {
        pUsbInit = new (memory) IUsbInit(dwPreallocTypeCount, PreallocTypes);
    } else {
        pUsbInit = NULL;
    }
    for (driver = &USBD_BeginClassDescriptionTable + 1; driver < USBD_EndClassDescriptionTable; driver++) {
        if (*driver != NULL) {
            (*driver)->Init(pUsbInit);
        }
    }
    pUsbInit->Process();
    HCD_DriverEntry(pUsbInit->GetHcdResourcePtr());
    g_DeviceTree.Init(pUsbInit->GetNodeCount(), pUsbInit->GetMaxCompositeInterfaces());
    ExFreePool(pUsbInit);
    GLOBAL_HostControllerCount = 0;
    HCD_EnumHardware();
}
#pragma code_seg(".XPPCODE")
