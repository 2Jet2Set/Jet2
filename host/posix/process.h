// The C runtime's way of starting a thread, which the host's units use for their own threads.
#pragma once
#ifdef _WIN32
#include_next <process.h>
#endif
#include <windows.h>

static inline uintptr_t KernelBeginThread(void * security, unsigned stack, unsigned (* routine)(void *), void * parameter, unsigned flags, unsigned * id) {
	return (uintptr_t)KernelCreateThread((SECURITY_ATTRIBUTES *)security, stack, (LPTHREAD_START_ROUTINE)routine, parameter, flags, (DWORD *)id);
}
#define _beginthreadex KernelBeginThread
