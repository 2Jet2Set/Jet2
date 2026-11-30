#include <windows.h>
#include <dbghelp.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdarg.h>
#include "host.h"

// The last lines logged, for a report (F12): RECENT of them, the oldest overwritten first.
static const int RECENT = 200;
static char s_recent[RECENT][256];
static int s_recentNext;
static SRWLOCK s_recentLock = SRWLOCK_INIT;

void HostRecentLog(FILE * out) {
	AcquireSRWLockExclusive(&s_recentLock);
	for (int i = 0; i < RECENT; i++) {
		const char * line = s_recent[(s_recentNext + i) % RECENT];
		if (*line) fprintf(out, "%s\n", line);
	}
	ReleaseSRWLockExclusive(&s_recentLock);
}

static void Print(const char * format, va_list args) {
	static FILE * file = fopen("jsrf.log", "w");
	char line[2048];
	vsnprintf(line, sizeof line, format, args);
	AcquireSRWLockExclusive(&s_recentLock);
	snprintf(s_recent[s_recentNext], sizeof s_recent[0], "%s", line);
	s_recentNext = (s_recentNext + 1) % RECENT;
	ReleaseSRWLockExclusive(&s_recentLock);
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

// For the C units of src/ (CRI): one line, as it is
extern "C" void HostLogLine(const char * line) {
	HostLog("%s", line);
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
	if (!got) {
		HostLog("  no context (%lu)", GetLastError());
		return;
	}
	// raw addresses, for the map: the symbol handler can wait on a lock the stuck thread holds
	HostLog("  eip %08lx esp %08lx ebp %08lx eax %08lx ecx %08lx", context.Eip, context.Esp, context.Ebp, context.Eax, context.Ecx);
	HMODULE module = GetModuleHandleA(nullptr);
	IMAGE_NT_HEADERS * nt = (IMAGE_NT_HEADERS *)((char *)module + ((IMAGE_DOS_HEADER *)module)->e_lfanew);
	DWORD low = (DWORD)module + nt->OptionalHeader.BaseOfCode, high = low + nt->OptionalHeader.SizeOfCode;
	HostLog(" frames:");
	DWORD frame = context.Ebp;
	for (int i = 0; i < 16 && frame; i++) {
		DWORD pair[2];
		if (!ReadProcessMemory(GetCurrentProcess(), (void *)frame, pair, 8, nullptr) || pair[0] <= frame) break;
		HostLog("  %08lx", pair[1]);
		frame = pair[0];
	}
	HostLog(" stack:");
	DWORD * sp = (DWORD *)context.Esp;
	for (int i = 0, shown = 0; i < 4096 && shown < 24; i++) {
		DWORD value;
		if (!ReadProcessMemory(GetCurrentProcess(), sp + i, &value, 4, nullptr)) break;
		if (value >= low && value < high) {
			HostLog("  %08lx", value);
			shown++;
		}
	}
}

// Every thread but the caller, with its suspend count.
void HostDumpOtherThreads() {
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	THREADENTRY32 entry = { sizeof entry };
	for (BOOL more = Thread32First(snapshot, &entry); more; more = Thread32Next(snapshot, &entry)) {
		if (entry.th32OwnerProcessID != GetCurrentProcessId() || entry.th32ThreadID == GetCurrentThreadId()) continue;
		HANDLE thread = OpenThread(THREAD_ALL_ACCESS, FALSE, entry.th32ThreadID);
		if (!thread) continue;
		DWORD count = SuspendThread(thread);
		ResumeThread(thread);
		HostLog("thread %lu, suspended %lu, priority %d:", entry.th32ThreadID, count, GetThreadPriority(thread));
		HostDumpThread(thread);
		CloseHandle(thread);
	}
	CloseHandle(snapshot);
	snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
	MODULEENTRY32 module = { sizeof module };
	for (BOOL more = Module32First(snapshot, &module); more; more = Module32Next(snapshot, &module))
		HostLog("module %p %08lx %s", module.modBaseAddr, module.modBaseSize, module.szModule);
	CloseHandle(snapshot);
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
