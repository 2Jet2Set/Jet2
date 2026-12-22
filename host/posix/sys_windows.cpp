// sys.h for Windows, and the POSIX calls mingw-w64 lacks (unixlike.h). The one file that sees Windows' own headers.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define INITGUID
#include <windows.h>
#include <mmsystem.h>
#include <avrt.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <propsys.h>
#include <io.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "sys.h"

static std::wstring Wide(const std::string & text) {
	std::wstring wide(MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0), 0);
	MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), wide.data(), (int)wide.size());
	return wide;
}
static std::string Utf8(const wchar_t * wide) {
	std::string text(WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr), 0);
	WideCharToMultiByte(CP_UTF8, 0, wide, -1, text.data(), (int)text.size(), nullptr, nullptr);
	if (!text.empty()) text.pop_back();
	return text;
}

namespace sys {

// ---- locks ----

void Lock::Take() { AcquireSRWLockExclusive((SRWLOCK *)&word); }
void Lock::Give() { ReleaseSRWLockExclusive((SRWLOCK *)&word); }

static_assert(sizeof(CRITICAL_SECTION) == sizeof(RecursiveLock::section));
RecursiveLock::RecursiveLock() { InitializeCriticalSection((CRITICAL_SECTION *)section); }
RecursiveLock::~RecursiveLock() { DeleteCriticalSection((CRITICAL_SECTION *)section); }
void RecursiveLock::Take() { EnterCriticalSection((CRITICAL_SECTION *)section); }
void RecursiveLock::Give() { LeaveCriticalSection((CRITICAL_SECTION *)section); }

uint64_t Nanoseconds() {
	static const uint64_t frequency = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return (uint64_t)f.QuadPart; }();
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	uint64_t count = (uint64_t)now.QuadPart;
	return count / frequency * 1000000000ull + count % frequency * 1000000000ull / frequency;
}

// Each thread waits on an event of its own, with a timer for the time: a condition variable's own time is only good to
// the system's tick, and the frames are paced by these.
struct Waiter {
	HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	Waiter * next = nullptr;
	Waiter() { if (!timer) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS); }
	~Waiter() { CloseHandle(event); CloseHandle(timer); }
	void Set(uint64_t nanoseconds) {
		LARGE_INTEGER due;
		due.QuadPart = -(LONGLONG)std::max<uint64_t>(nanoseconds / 100, 1);
		SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
	}
};
static Waiter & OwnWaiter() {
	static thread_local Waiter waiter;
	return waiter;
}

Condition::Condition() {}
Condition::~Condition() {}

bool Condition::Wait(Lock & held, uint64_t until) {
	Waiter & own = OwnWaiter();
	lock.Take();
	own.next = nullptr;
	(last ? last->next : first) = &own;
	last = &own;
	lock.Give();
	held.Give();
	if (until) {
		uint64_t now = Nanoseconds();
		HANDLE both[2] = { own.event, own.timer };
		if (until > now) own.Set(until - now);
		WaitForMultipleObjects(until > now ? 2 : 1, both, FALSE, until > now ? INFINITE : 0);
	} else {
		WaitForSingleObject(own.event, INFINITE);
	}
	// still in the list: nobody woke it
	bool woken = true;
	lock.Take();
	for (Waiter * each = first, * before = nullptr; each; before = each, each = each->next) {
		if (each != &own) continue;
		(before ? before->next : first) = own.next;
		if (last == &own) last = before;
		woken = false;
		break;
	}
	if (woken) ResetEvent(own.event);   // (woken as its time came)
	lock.Give();
	held.Take();
	return woken;
}
void Condition::WakeOne() {
	lock.Take();
	if (Waiter * one = first) {
		first = one->next;
		if (!first) last = nullptr;
		SetEvent(one->event);
	}
	lock.Give();
}
void Condition::WakeAll() {
	lock.Take();
	for (Waiter * each = first; each;) {
		Waiter * next = each->next;
		SetEvent(each->event);
		each = next;
	}
	first = last = nullptr;
	lock.Give();
}

void Rest(uint64_t nanoseconds) {
	if (!nanoseconds) {
		SwitchToThread();
		return;
	}
	Waiter & own = OwnWaiter();
	own.Set(nanoseconds);
	WaitForSingleObject(own.timer, INFINITE);
}

// ---- threads ----

// Windows gives a thread a stack of its own choice, so the thread moves to the one it is to have as it starts, and back
// before it ends. HostEnterStack(top, main, data, back) keeps its place in back; HostLeaveStack(back) returns from it.
extern "C" void HostEnterStack(void * top, void * (*main)(void *), void * data, void ** back);
extern "C" [[noreturn]] void HostLeaveStack(void * back);
__asm__(R"(
	.intel_syntax noprefix
	.text
	.globl HostEnterStack
	.def HostEnterStack; .scl 2; .type 32; .endef
	.seh_proc HostEnterStack
HostEnterStack:
	push rbp
	.seh_pushreg rbp
	push rbx
	.seh_pushreg rbx
	push rsi
	.seh_pushreg rsi
	push rdi
	.seh_pushreg rdi
	push r12
	.seh_pushreg r12
	push r13
	.seh_pushreg r13
	push r14
	.seh_pushreg r14
	push r15
	.seh_pushreg r15
	mov rbp, rsp
	.seh_setframe rbp, 0
	.seh_endprologue
	mov qword ptr [r9], rsp
	mov rsp, rcx
	and rsp, -16
	sub rsp, 32
	mov rcx, r8
	call rdx
	mov rsp, rbp
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	pop rbp
	ret
	.seh_endproc
	.globl HostLeaveStack
HostLeaveStack:
	mov rsp, rcx
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	pop rbp
	ret
	.att_syntax
)");

struct Begin { Stoppable * thread; void * (*main)(void *); void * data; char * stack; size_t bytes; };
static thread_local void * t_back;

static void ** StackBounds() {   // base, limit; and where the stack was allocated, further on
	return (void **)&((NT_TIB *)NtCurrentTeb())->StackBase;
}
static void ** StackAllocation() { return (void **)((char *)NtCurrentTeb() + 0x1478); }

static DWORD WINAPI OnStack(void * argument) {
	Begin begin = *(Begin *)argument;
	delete (Begin *)argument;
	// Windows looks at a stack's bounds, for exceptions and as it grows
	void ** bounds = StackBounds(), ** allocation = StackAllocation();
	void * base = bounds[0], * limit = bounds[1], * whole = *allocation;
	bounds[0] = begin.stack + begin.bytes, bounds[1] = begin.stack, *allocation = begin.stack;
	HostEnterStack(begin.stack + begin.bytes - 64, begin.main, begin.data, &t_back);
	bounds = StackBounds(), allocation = StackAllocation();
	bounds[0] = base, bounds[1] = limit, *allocation = whole;
	return 0;
}

bool StartThread(Stoppable * thread, void * (*main)(void *), void * data, void * stack, size_t bytes) {
	Begin * begin = new Begin{ thread, main, data, (char *)stack, bytes };
	thread->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	thread->thread = CreateThread(nullptr, 1 << 16, OnStack, begin, CREATE_SUSPENDED | STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
	if (!thread->thread) {
		delete begin;
		return false;
	}
	ResumeThread(thread->thread);   // (its handle is known before it runs)
	return true;
}
void ThisThread(Stoppable * self) {
	if (self->thread) return;
	self->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &self->thread, 0, FALSE, DUPLICATE_SAME_ACCESS);
}
void EndThread() {
	if (t_back) HostLeaveStack(t_back);
	ExitThread(0);
}
void JoinThread(Stoppable * thread) {
	WaitForSingleObject(thread->thread, INFINITE);
	CloseHandle(thread->thread);
	CloseHandle(thread->wake);
}

static Lock s_stopping;   // held is changed, and Windows' own count with it

void Park(Stoppable * self) {
	self->parked = true;
	while (self->suspended > 0) WaitForSingleObject(self->wake, INFINITE);
	self->parked = false;
}
void Stop(Stoppable * thread) {
	s_stopping.Take();
	if (thread->suspended > 0 && !thread->done && !thread->parked && SuspendThread(thread->thread) != (DWORD)-1) {
		CONTEXT context = {};
		context.ContextFlags = CONTEXT_CONTROL;
		GetThreadContext(thread->thread, &context);   // (returns once it has really stopped)
		if (thread->critical > 0 || thread->parked) {
			thread->pending = true;   // it stops itself as it lets the last lock go
			ResumeThread(thread->thread);
		} else {
			thread->held = true;
		}
	}
	bool held = thread->held;
	s_stopping.Give();
	while (!held && !thread->parked && !thread->done && thread->suspended > 0) SwitchToThread();
}
void Go(Stoppable * thread) {
	s_stopping.Take();
	if (thread->held) {
		thread->held = false;
		ResumeThread(thread->thread);
	} else {
		SetEvent(thread->wake);
	}
	s_stopping.Give();
}
void Priority(Stoppable * thread, int priority) { SetThreadPriority(thread->thread, priority); }

// By the unwind data alone: a symbol handler can wait on a lock the thread holds
static int Walk(CONTEXT context, void ** frames, int most) {
	int n = 0;
	while (n < most && context.Rip) {
		frames[n++] = (void *)context.Rip;
		DWORD64 base = 0, frame = 0;
		void * data = nullptr;
		if (RUNTIME_FUNCTION * function = RtlLookupFunctionEntry(context.Rip, &base, nullptr)) {
			RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, function, &context, &data, &frame, nullptr);
			continue;
		}
		// a leaf: the return address is at the stack pointer
		if (!ReadProcessMemory(GetCurrentProcess(), (void *)context.Rsp, &context.Rip, 8, nullptr)) break;
		context.Rsp += 8;
	}
	return n;
}
int Frames(Stoppable * thread, void ** frames, int most) {
	CONTEXT context = {};
	context.ContextFlags = CONTEXT_FULL;
	if (SuspendThread(thread->thread) == (DWORD)-1) return 0;
	int n = GetThreadContext(thread->thread, &context) ? Walk(context, frames, most) : 0;
	ResumeThread(thread->thread);
	return n;
}

// The multimedia scheduler keeps the thread on time under load, and with the window in the background
void SoundThread() {
	DWORD task = 0;
	AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
}

// ---- memory ----

void * Map(size_t bytes) { return VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE); }
void Unmap(void * base, size_t) { VirtualFree(base, 0, MEM_RELEASE); }
bool Clear(void * from, size_t bytes) {
	return VirtualFree(from, bytes, MEM_DECOMMIT) && VirtualAlloc(from, bytes, MEM_COMMIT, PAGE_READWRITE);
}
bool Protect(void * from, size_t bytes, bool read, bool write) {
	DWORD old;
	return VirtualProtect(from, bytes, write ? PAGE_READWRITE : read ? PAGE_READONLY : PAGE_NOACCESS, &old);
}
bool Mapped(const void * address) {
	MEMORY_BASIC_INFORMATION m;
	return VirtualQuery(address, &m, sizeof m) && m.State == MEM_COMMIT && !(m.Protect & (PAGE_NOACCESS | PAGE_GUARD));
}

extern "C" char __ImageBase;
constinit char * const image = &__ImageBase;

// ---- crashes ----

static void (*s_report)(const Crash & crash);

int Backtrace(void ** frames, int most) {
	CONTEXT context = {};
	RtlCaptureContext(&context);
	return Walk(context, frames, most);
}

std::string Place(void * address) {
	wchar_t path[MAX_PATH] = L"";
	HMODULE module = nullptr;
	char text[40];
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)address, &module);
	if (!module) return "?";
	snprintf(text, sizeof text, "+%llx", (unsigned long long)((char *)address - (char *)module));
	if ((char *)module == image) return std::string("image") + text;
	GetModuleFileNameW(module, path, MAX_PATH);
	std::string name = Utf8(path);
	return name.substr(name.find_last_of('\\') + 1) + text;
}

// Only the first thread to crash reports: another's crash does not end the process in the middle of it
static void Report(EXCEPTION_POINTERS * info, const char * how) {
	static std::atomic<bool> once;
	if (once.exchange(true)) {
		Sleep(10000);
		return;
	}
	const EXCEPTION_RECORD & record = *info->ExceptionRecord;
	const CONTEXT & c = *info->ContextRecord;
	char what[96], registers[640];
	snprintf(what, sizeof what, "exception %08lx (%s)", record.ExceptionCode, how);
	snprintf(registers, sizeof registers, "rip=%llx rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx rbp=%llx rsp=%llx "
	         "r8=%llx r9=%llx r10=%llx r11=%llx r12=%llx r13=%llx r14=%llx r15=%llx", c.Rip, c.Rax, c.Rbx, c.Rcx, c.Rdx, c.Rsi, c.Rdi,
	         c.Rbp, c.Rsp, c.R8, c.R9, c.R10, c.R11, c.R12, c.R13, c.R14, c.R15);
	void * frames[32];
	s_report({ what, record.NumberParameters > 1 ? (void *)record.ExceptionInformation[1] : nullptr, registers, frames, Walk(c, frames, 32) });
}

static LONG WINAPI Unhandled(EXCEPTION_POINTERS * info) {
	Report(info, "unhandled");
	return EXCEPTION_EXECUTE_HANDLER;
}
// A stack overflow is reported by another thread (the one it happened on has no stack left), and what Windows ends a
// process for without asking the filter is reported here
static LONG CALLBACK First(EXCEPTION_POINTERS * info) {
	DWORD code = info->ExceptionRecord->ExceptionCode;
	if (code == EXCEPTION_STACK_OVERFLOW) {
		HANDLE thread = CreateThread(nullptr, 0, [](void * p) -> DWORD { Report((EXCEPTION_POINTERS *)p, "stack overflow"); return 0; }, info, 0, nullptr);
		if (thread) WaitForSingleObject(thread, 30000);
	}
	if (code == 0xC0000374 || code == 0xC0000409) Report(info, code == 0xC0000374 ? "heap corruption" : "fail fast");
	return EXCEPTION_CONTINUE_SEARCH;
}
static void FromLibrary(DWORD code, const char * how) {
	CONTEXT context = {};
	RtlCaptureContext(&context);
	EXCEPTION_RECORD record = {};
	record.ExceptionCode = code;
	EXCEPTION_POINTERS info = { &record, &context };
	Report(&info, how);
	TerminateProcess(GetCurrentProcess(), code);
}

void OnCrash(void (*report)(const Crash & crash)) {
	s_report = report;
	SetUnhandledExceptionFilter(Unhandled);
	AddVectoredExceptionHandler(1, First);
	signal(SIGABRT, [](int) { FromLibrary(0xE0000004, "abort"); });
	_set_invalid_parameter_handler([](const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t) { FromLibrary(0xE0000001, "invalid parameter"); });
	_set_purecall_handler([] { FromLibrary(0xE0000002, "pure virtual call"); });
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}

// ---- the program and others ----

void Start() {
	// Windows 11 slows a process whose window is behind others; the game's sound and frames fell behind after an Alt+Tab
	PROCESS_POWER_THROTTLING_STATE throttling = { PROCESS_POWER_THROTTLING_CURRENT_VERSION,
		PROCESS_POWER_THROTTLING_EXECUTION_SPEED | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION, 0 };
	SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &throttling, sizeof throttling);
	timeBeginPeriod(1);
	// loaded later, by SDL from a thread of the game's, it can deadlock on the loader's lock
	LoadLibraryW(L"xinput1_4.dll");
}

std::string Executable() {
	std::wstring path(32768, 0);
	path.resize(GetModuleFileNameW(nullptr, path.data(), (DWORD)path.size()));
	std::string text = Utf8(path.c_str());
	std::replace(text.begin(), text.end(), '\\', '/');
	return text;
}

bool FirstCopy(const char * name) {
	CreateMutexW(nullptr, FALSE, Wide(name).c_str());
	return GetLastError() != ERROR_ALREADY_EXISTS;
}

static bool Launch(const wchar_t * program, std::wstring line, const wchar_t * folder, DWORD flags, PROCESS_INFORMATION & pi) {
	STARTUPINFOW si = {};
	si.cb = sizeof si;
	return CreateProcessW(program, line.data(), nullptr, nullptr, FALSE, flags, nullptr, folder, &si, &pi);
}

bool StartAgain() {
	std::wstring exe = Wide(Executable()), folder = exe.substr(0, exe.find_last_of(L'/'));
	PROCESS_INFORMATION pi;
	return Launch(exe.c_str(), L"\"" + exe + L"\"", folder.c_str(), 0, pi);
}

int Run(std::vector<std::string> words, const std::function<void()> & waiting) {
	std::wstring line;
	for (const std::string & word : words) line += (line.empty() ? L"\"" : L" \"") + Wide(word) + L"\"";
	PROCESS_INFORMATION pi;
	if (!Launch(nullptr, line, nullptr, CREATE_NO_WINDOW, pi)) return 127;
	while (WaitForSingleObject(pi.hProcess, waiting ? 30 : INFINITE) == WAIT_TIMEOUT) waiting();
	DWORD code = 1;
	GetExitCodeProcess(pi.hProcess, &code);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return (int)code;
}

void Random(void * out, size_t bytes) { BCryptGenRandom(nullptr, (UCHAR *)out, (ULONG)bytes, BCRYPT_USE_SYSTEM_PREFERRED_RNG); }

static std::string RegistryText(const wchar_t * key, const wchar_t * value) {
	wchar_t text[128] = L"";
	DWORD size = sizeof text;
	return RegGetValueW(HKEY_LOCAL_MACHINE, key, value, RRF_RT_REG_SZ, nullptr, text, &size) ? "" : Utf8(text);
}

Machine ThisMachine() {
	const wchar_t * nt = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
	std::string product = RegistryText(nt, L"ProductName"), build = RegistryText(nt, L"CurrentBuildNumber");
	if (atoi(build.c_str()) >= 22000 && product.starts_with("Windows 10")) product.replace(8, 2, "11");   // (its name says 10 on 11 too)
	DWORD update = 0, size = sizeof update;
	RegGetValueW(HKEY_LOCAL_MACHINE, nt, L"UBR", RRF_RT_REG_DWORD, nullptr, &update, &size);
	HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
	std::string processor = RegistryText(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString");
	while (!processor.empty() && processor.back() == ' ') processor.pop_back();
	MEMORYSTATUSEX memory = {};
	memory.dwLength = sizeof memory;
	GlobalMemoryStatusEx(&memory);
	return { product + " " + RegistryText(nt, L"DisplayVersion") + ", build " + build + "." + std::to_string(update) +
	         (ntdll && GetProcAddress(ntdll, "wine_get_version") ? " (Wine)" : ""),
	         processor, (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS), memory.ullTotalPhys / 1073741824.0 };
}

bool AskSoundDevice(SoundDevice & out) {
	static thread_local const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	(void)com;
	static const PROPERTYKEY formFactor = { { 0x1da5d803, 0xd492, 0x4edd, { 0x8c, 0x23, 0xe0, 0xc0, 0xff, 0xee, 0x7f, 0x0e } }, 0 };
	IMMDeviceEnumerator * enumerator = nullptr;
	IMMDevice * device = nullptr;
	IAudioClient * client = nullptr;
	IPropertyStore * store = nullptr;
	WAVEFORMATEX * format = nullptr;
	out = {};
	if (SUCCEEDED(CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, IID_IMMDeviceEnumerator, (void **)&enumerator)) &&
	    SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device)) &&
	    SUCCEEDED(device->Activate(IID_IAudioClient, CLSCTX_ALL, nullptr, (void **)&client)) &&
	    SUCCEEDED(client->GetMixFormat(&format)) && format) {
		out.channels = format->nChannels;
		if (format->wFormatTag == WAVE_FORMAT_EXTENSIBLE && format->cbSize >= 22) out.speakers = ((WAVEFORMATEXTENSIBLE *)format)->dwChannelMask;
		PROPVARIANT value = {};
		if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &store)) && SUCCEEDED(store->GetValue(formFactor, &value)))
			out.headphones = value.vt == VT_UI4 && (value.ulVal == Headphones || value.ulVal == Headset);
		PropVariantClear(&value);
	}
	if (format) CoTaskMemFree(format);
	if (store) store->Release();
	if (client) client->Release();
	if (device) device->Release();
	if (enumerator) enumerator->Release();
	return true;
}

void WindowToBack(void * (*property)(const char * name)) {
	if (void * window = property("SDL.window.win32.hwnd"))
		SetWindowPos((HWND)window, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

// ---- Discord ----

static HANDLE s_discord = INVALID_HANDLE_VALUE;
bool DiscordIsOpen() { return s_discord != INVALID_HANDLE_VALUE; }
void DiscordClose() {
	if (DiscordIsOpen()) CloseHandle(s_discord);
	s_discord = INVALID_HANDLE_VALUE;
}
bool DiscordOpen() {
	for (int n = 0; n < 10 && !DiscordIsOpen(); n++)
		s_discord = CreateFileW((L"\\\\.\\pipe\\discord-ipc-" + std::to_wstring(n)).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
	return DiscordIsOpen();
}
bool DiscordWrite(const void * data, size_t bytes) {
	DWORD done = 0;
	return WriteFile(s_discord, data, (DWORD)bytes, &done, nullptr) && done == bytes;
}
int DiscordRead(void * data, size_t bytes) {
	DWORD here = 0, done = 0;
	if (!PeekNamedPipe(s_discord, nullptr, 0, nullptr, &here, nullptr)) return -1;
	if (!here) return 0;
	return ReadFile(s_discord, data, (DWORD)std::min<size_t>(bytes, here), &done, nullptr) ? (int)done : -1;
}

}

// ---- unixlike.h ----

extern "C" {

static long long At(int fd, void * buffer, size_t bytes, long long offset, bool write) {
	HANDLE file = (HANDLE)_get_osfhandle(fd);
	OVERLAPPED where = {};
	where.Offset = (DWORD)offset, where.OffsetHigh = (DWORD)(offset >> 32);
	DWORD done = 0;
	// (Windows moves the file's own pointer too, which pread leaves alone)
	LARGE_INTEGER zero = {}, pointer;
	bool known = SetFilePointerEx(file, zero, &pointer, FILE_CURRENT);
	BOOL ok = write ? WriteFile(file, buffer, (DWORD)bytes, &done, &where) : ReadFile(file, buffer, (DWORD)bytes, &done, &where);
	DWORD error = GetLastError();
	if (known) SetFilePointerEx(file, pointer, nullptr, FILE_BEGIN);
	if (ok || error == ERROR_HANDLE_EOF) return done;
	errno = error == ERROR_ACCESS_DENIED ? EACCES : error == ERROR_INVALID_HANDLE ? EBADF : EIO;
	return -1;
}
long long pread(int fd, void * buffer, size_t bytes, long long offset) { return At(fd, buffer, bytes, offset, false); }
long long pwrite(int fd, const void * buffer, size_t bytes, long long offset) { return At(fd, (void *)buffer, bytes, offset, true); }
int fsync(int fd) { return _commit(fd); }
int setenv(const char * name, const char * value, int) { return _putenv_s(name, value); }
int unsetenv(const char * name) { return _putenv_s(name, ""); }
// rename takes the place of a file that is there, as it does elsewhere
int HostRename(const char * from, const char * to) {
	if (MoveFileExW(Wide(from).c_str(), Wide(to).c_str(), MOVEFILE_REPLACE_EXISTING)) return 0;
	DWORD error = GetLastError();
	errno = error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? ENOENT : EACCES;
	return -1;
}

}
#endif
