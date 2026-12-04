// CompileFlags: /O1giy /Ob0 /Gz /Gy
/* OHCD devsys.c: taking the OHCI host controller away from the system management
   (SMM/BIOS) driver and bringing it out of suspend before the Xbox driver uses it.
   Hand decompiled from the 4134 XBE; names from the XDK 4361 debug library. */
#include "segments.h"
#include "ohcd.h"

// Layout: stand-in (the kernel's function declared by hand in the file)
extern "C" {
__declspec(dllimport) LONG __stdcall KeDelayExecutionThread(char WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Interval);
}

#define HC_CONTROL_INTERRUPT_ROUTING 0x100
#define HC_COMMAND_OWNERSHIP_CHANGE_REQUEST 0x8
#define HC_STATE_RESUME 0x40

#pragma code_seg(".XPPCINIT")
// Address: 0x001BD56B
// Status: matching
// Reads the OHCI HcRevision register; the caller (HCD_NewHostController) ignores the result.
extern "C" ULONG __stdcall OHCD_DevSysCheckHardware(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    return DeviceExtension->OperationalRegisters->HcRevision;
}

// Address: 0x001BD576
// Status: matching
// Quality: stand-in (the controller's states and the remote wakeup bit are bare numbers beside three named ones)
extern "C" void __stdcall OHCD_DevSysTakeControl(OHCD_DEVICE_EXTENSION *DeviceExtension)
{
    volatile OHCI_OPERATIONAL_REGISTERS *registers = DeviceExtension->OperationalRegisters;
    ULONG control = registers->HcControl.ul;
    ULONG state;
    LARGE_INTEGER interval;

    if (HC_CONTROL_INTERRUPT_ROUTING & control) {
        ULONG commandStatus = registers->HcCommandStatus.ul;
        volatile OHCI_OPERATIONAL_REGISTERS *current;

        commandStatus |= HC_COMMAND_OWNERSHIP_CHANGE_REQUEST;
        registers->HcCommandStatus.ul = commandStatus;
        current = DeviceExtension->OperationalRegisters;
        while (HC_CONTROL_INTERRUPT_ROUTING & current->HcControl.ul) {
        }
    } else {
        state = (control >> 6) & 3;
        if (state != 0 && state != 2) {
            registers->HcControl.ul = (control & ~0x80) | HC_STATE_RESUME;
            interval.QuadPart = -200000;
            KeDelayExecutionThread(0, FALSE, &interval);
        }
    }
}
#pragma code_seg(".XPPCODE")
