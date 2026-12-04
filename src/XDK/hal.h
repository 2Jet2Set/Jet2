/* JSRF Decompilation: XDK/hal.h
What the Direct3D and DirectSound libraries hand to the kernel's HalRegisterShutdownNotification: a routine the
kernel calls when the console shuts down, with its priority, linked into the kernel's list. */

#ifndef HAL_H
#define HAL_H

struct HAL_SHUTDOWN_REGISTRATION {
    void (__stdcall *NotificationRoutine)(HAL_SHUTDOWN_REGISTRATION *Registration);
    LONG Priority;
    // Layout: stand-in (the kernel's LIST_ENTRY is a pair of void pointers)
    void *ListEntry[2];
};

#endif
