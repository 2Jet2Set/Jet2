#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>
#include <stdarg.h>
#include "host.h"

static void Print(const char * format, va_list args) {
	static FILE * file = fopen("jsrf.log", "w");
	char line[2048];
	vsnprintf(line, sizeof line, format, args);
	printf("%s\n", line);
	fflush(stdout);
	if (file) {
		fprintf(file, "%s\n", line);
		fflush(file);
	}
}

void HostLog(const char * format, ...) {
	va_list args;
	va_start(args, format);
	Print(format, args);
	va_end(args);
}

void HostFatal(const char * format, ...) {
	va_list args;
	va_start(args, format);
	Print(format, args);
	va_end(args);
	ExitProcess(1);
}

static void Describe(void * address) {
	HANDLE process = GetCurrentProcess();
	char buffer[sizeof(SYMBOL_INFO) + 512] = {};
	SYMBOL_INFO * symbol = (SYMBOL_INFO *)buffer;
	symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
	symbol->MaxNameLen = 511;
	DWORD64 offset = 0;
	if (SymFromAddr(process, (DWORD64)(DWORD_PTR)address, &offset, symbol))
		HostLog("  %p %s+0x%llx", address, symbol->Name, offset);
	else
		HostLog("  %p", address);
}

static void Walk(const CONTEXT & context) {
	HANDLE process = GetCurrentProcess();
	static bool symbols;
	if (!symbols) {
		SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
		SymInitialize(process, nullptr, TRUE);
		symbols = true;
	}
	Describe((void *)context.Eip);
	HostLog(" stack:");
	DWORD * sp = (DWORD *)context.Esp;
	HMODULE module = GetModuleHandleA(nullptr);
	IMAGE_NT_HEADERS * nt = (IMAGE_NT_HEADERS *)((char *)module + ((IMAGE_DOS_HEADER *)module)->e_lfanew);
	DWORD low = (DWORD)module + nt->OptionalHeader.BaseOfCode, high = low + nt->OptionalHeader.SizeOfCode;
	int shown = 0;
	for (int i = 0; i < 4096 && shown < 24; i++) {
		DWORD value;
		if (!ReadProcessMemory(process, sp + i, &value, 4, nullptr)) break;
		if (value >= low && value < high) {
			Describe((void *)value);
			shown++;
		}
	}
}

// Where the thread is, when it has stopped presenting.
void HostDumpThread(void * thread) {
	CONTEXT context = {};
	context.ContextFlags = CONTEXT_FULL;
	SuspendThread(thread);
	bool got = GetThreadContext(thread, &context) != 0;
	ResumeThread(thread);
	if (got) Walk(context);
}

static LONG WINAPI Crash(EXCEPTION_POINTERS * info) {
	static bool once;
	if (once) return EXCEPTION_EXECUTE_HANDLER;
	once = true;
	EXCEPTION_RECORD * record = info->ExceptionRecord;
	CONTEXT context = *info->ContextRecord;
	HostLog("CRASH %08lx at %p, access %p", record->ExceptionCode, record->ExceptionAddress,
	        record->NumberParameters > 1 ? (void *)record->ExceptionInformation[1] : nullptr);
	HostLog("  eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx ebp=%08lx esp=%08lx", context.Eax,
	        context.Ebx, context.Ecx, context.Edx, context.Esi, context.Edi, context.Ebp, context.Esp);
	Walk(context);
	return EXCEPTION_EXECUTE_HANDLER;
}

static struct CrashInstaller {
	CrashInstaller() { SetUnhandledExceptionFilter(Crash); }
} installer;
