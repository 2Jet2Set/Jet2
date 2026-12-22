// sys.h for Linux, macOS and Android.
#ifndef _WIN32
#include "sys.h"
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#if defined(__GLIBC__) || defined(__APPLE__) || defined(__ANDROID__)
#include <execinfo.h>
#endif
#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <pthread/qos.h>
#include <sys/sysctl.h>
extern "C" void * sel_registerName(const char * name);
extern "C" void objc_msgSend(void);
#else
#include <sys/random.h>
#endif

extern char ** environ;

namespace sys {

// ---- locks ----

RecursiveLock::RecursiveLock() {
	pthread_mutexattr_t attributes;
	pthread_mutexattr_init(&attributes);
	pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&mutex, &attributes);
}
RecursiveLock::~RecursiveLock() { pthread_mutex_destroy(&mutex); }
void RecursiveLock::Take() { pthread_mutex_lock(&mutex); }
void RecursiveLock::Give() { pthread_mutex_unlock(&mutex); }

uint64_t Nanoseconds() {
	timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (uint64_t)now.tv_sec * 1000000000ull + now.tv_nsec;
}

Condition::Condition() {
	pthread_condattr_t attributes;
	pthread_condattr_init(&attributes);
#ifndef __APPLE__
	pthread_condattr_setclock(&attributes, CLOCK_MONOTONIC);
#endif
	pthread_cond_init(&condition, &attributes);
}
Condition::~Condition() { pthread_cond_destroy(&condition); }
void Condition::WakeOne() { pthread_cond_signal(&condition); }
void Condition::WakeAll() { pthread_cond_broadcast(&condition); }

bool Condition::Wait(Lock & lock, uint64_t until) {
	if (!until) return pthread_cond_wait(&condition, &lock.mutex) == 0;
#ifdef __APPLE__
	uint64_t now = Nanoseconds(), left = until > now ? until - now : 0;
	timespec span = { (time_t)(left / 1000000000ull), (long)(left % 1000000000ull) };
	return pthread_cond_timedwait_relative_np(&condition, &lock.mutex, &span) == 0;
#else
	timespec at = { (time_t)(until / 1000000000ull), (long)(until % 1000000000ull) };
	return pthread_cond_timedwait(&condition, &lock.mutex, &at) == 0;
#endif
}

void Rest(uint64_t nanoseconds) {
	if (!nanoseconds) {
		sched_yield();
		return;
	}
	timespec span = { (time_t)(nanoseconds / 1000000000ull), (long)(nanoseconds % 1000000000ull) };
	while (nanosleep(&span, &span) && errno == EINTR) {}
}

// ---- threads: stopped by a signal, whose handler waits for the signal that lets them go on ----

#ifdef __ANDROID__
// (Android's runtime keeps SIGUSR1 for itself, blocked in every thread it starts; SIGRTMIN is past the C library's own)
#define SIGNAL_SUSPEND (SIGRTMIN + 6)
#define SIGNAL_RESUME (SIGRTMIN + 7)
#else
static const int SIGNAL_SUSPEND = SIGUSR1, SIGNAL_RESUME = SIGUSR2;
#endif
static thread_local Stoppable * t_self;

void Park(Stoppable * self) {
	// the resuming signal is blocked but while it is waited for, so it is not lost between the test and the wait
	sigset_t resume, old, waiting;
	sigemptyset(&resume);
	sigaddset(&resume, SIGNAL_RESUME);
	pthread_sigmask(SIG_BLOCK, &resume, &old);
	waiting = old;
	sigdelset(&waiting, SIGNAL_RESUME);
	self->parked = true;
	while (self->suspended > 0) sigsuspend(&waiting);
	self->parked = false;
	pthread_sigmask(SIG_SETMASK, &old, nullptr);
}

static void OnSuspend(int) {
	int error = errno;
	Stoppable * self = t_self;
	if (self && self->suspended > 0) {
		if (self->critical > 0) self->pending = true;
		else Park(self);
	}
	errno = error;
}
static void OnResume(int) {}

void ThisThread(Stoppable * self) {
	static const bool set = [] {
		struct sigaction action = {};
		sigfillset(&action.sa_mask);
		action.sa_flags = SA_RESTART;
		action.sa_handler = OnSuspend;
		sigaction(SIGNAL_SUSPEND, &action, nullptr);
		action.sa_handler = OnResume;
		sigaction(SIGNAL_RESUME, &action, nullptr);
		return true;
	}();
	(void)set;
	self->thread = pthread_self();
	t_self = self;
}

bool StartThread(Stoppable * thread, void * (*main)(void *), void * data, void * stack, size_t bytes) {
	pthread_attr_t attributes;
	pthread_attr_init(&attributes);
	pthread_attr_setstack(&attributes, stack, bytes);
	int error = pthread_create(&thread->thread, &attributes, main, data);
	pthread_attr_destroy(&attributes);
	errno = error;
	return !error;
}
void EndThread() { pthread_exit(nullptr); }
void JoinThread(Stoppable * thread) { pthread_join(thread->thread, nullptr); }

void Stop(Stoppable * thread) {
	pthread_kill(thread->thread, SIGNAL_SUSPEND);
	while (!thread->parked && !thread->done && thread->suspended > 0) sched_yield();
}
void Go(Stoppable * thread) { pthread_kill(thread->thread, SIGNAL_RESUME); }
void Priority(Stoppable *, int) {}
int Frames(Stoppable *, void **, int) { return 0; }

void SoundThread() {
#ifdef __APPLE__
	pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);   // (the mix is late on an efficiency core under load)
#endif
}

// ---- memory ----

void * Map(size_t bytes) {
	char * raw = (char *)mmap(nullptr, bytes + PIECE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (raw == MAP_FAILED) return nullptr;
	char * base = (char *)(((uintptr_t)raw + PIECE - 1) & ~(uintptr_t)(PIECE - 1));
	if (base > raw) munmap(raw, (size_t)(base - raw));
	if (base + bytes < raw + bytes + PIECE) munmap(base + bytes, (size_t)(raw + bytes + PIECE - (base + bytes)));
	return base;
}
void Unmap(void * base, size_t bytes) { munmap(base, bytes); }
bool Clear(void * from, size_t bytes) {
	return mmap(from, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != MAP_FAILED;
}
bool Protect(void * from, size_t bytes, bool read, bool write) {
	return mprotect(from, bytes, (read ? PROT_READ : PROT_NONE) | (write ? PROT_WRITE : PROT_NONE)) == 0;
}
bool Mapped(const void * address) {
#ifdef __APPLE__
	char in;
#else
	unsigned char in;
#endif
	return mincore((void *)((uintptr_t)address & ~(uintptr_t)4095), 4096, &in) == 0;
}

#ifdef __APPLE__
extern "C" const char s_imageFirst __asm("__mh_execute_header");
#elif defined(__ANDROID__)
extern "C" __attribute__((visibility("hidden"))) const char __ehdr_start;   // (the game is a library there)
#define s_imageFirst __ehdr_start
#else
extern "C" const char __executable_start;
#define s_imageFirst __executable_start
#endif
constinit char * const image = (char *)&s_imageFirst;

// ---- crashes ----

static void (*s_report)(const Crash & crash);

int Backtrace(void ** frames, int most) {
#if defined(__GLIBC__) || defined(__APPLE__) || defined(__ANDROID__)
	return backtrace(frames, most);
#else
	return 0;
#endif
}

std::string Place(void * address) {
	char text[40];
	snprintf(text, sizeof text, "image+%llx", (long long)((char *)address - image));
	return text;
}

// Then the system's own handling, which ends the program
static void Fault(int signal, siginfo_t * info, void * context) {
	static std::atomic<bool> once;
	if (!once.exchange(true)) {
		char what[32], registers[640] = "";
		snprintf(what, sizeof what, "signal %d", signal);
#if defined(__linux__) && defined(__x86_64__)
		greg_t * r = ((ucontext_t *)context)->uc_mcontext.gregs;
		snprintf(registers, sizeof registers, "rip=%llx rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx rbp=%llx rsp=%llx "
		         "r8=%llx r9=%llx r10=%llx r11=%llx r12=%llx r13=%llx r14=%llx r15=%llx", (long long)r[REG_RIP], (long long)r[REG_RAX],
		         (long long)r[REG_RBX], (long long)r[REG_RCX], (long long)r[REG_RDX], (long long)r[REG_RSI], (long long)r[REG_RDI],
		         (long long)r[REG_RBP], (long long)r[REG_RSP], (long long)r[REG_R8], (long long)r[REG_R9], (long long)r[REG_R10],
		         (long long)r[REG_R11], (long long)r[REG_R12], (long long)r[REG_R13], (long long)r[REG_R14], (long long)r[REG_R15]);
#endif
		void * frames[32];
		s_report({ what, info->si_addr, registers, frames, Backtrace(frames, 32) });
	}
	struct sigaction standard = {};
	standard.sa_handler = SIG_DFL;
	sigaction(signal, &standard, nullptr);
	raise(signal);
}

void OnCrash(void (*report)(const Crash & crash)) {
	s_report = report;
	static char stack[1 << 16];   // (a stack of its own: the fault may be the game's stack running out)
	stack_t alternate = {};
	alternate.ss_sp = stack;
	alternate.ss_size = sizeof stack;
	sigaltstack(&alternate, nullptr);
	struct sigaction action = {};
	action.sa_sigaction = Fault;
	action.sa_flags = SA_SIGINFO | SA_ONSTACK;
	sigemptyset(&action.sa_mask);
	for (int signal : { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT }) sigaction(signal, &action, nullptr);
}

// ---- the program and others ----

void Start() {}

std::string Executable() {
	char path[4096] = "";
#ifdef __APPLE__
	uint32_t room = sizeof path;
	_NSGetExecutablePath(path, &room);
	char real[4096];
	if (realpath(path, real)) strcpy(path, real);
#elif !defined(__ANDROID__)
	ssize_t got = readlink("/proc/self/exe", path, sizeof path - 1);
	path[got < 0 ? 0 : got] = 0;
#endif
	return path;
}

bool FirstCopy(const char * name) {   // a lock on a file of the user's, held while the program runs
	std::string lock = std::string(getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp/") + "/" + name + ".lock";
	int fd = open(lock.c_str(), O_RDWR | O_CREAT, 0600);
	return fd < 0 || !flock(fd, LOCK_EX | LOCK_NB);
}

bool StartAgain() {
	// The new process is left the three standard files and nothing else this one has open
	std::string exe = Executable(), folder = exe.substr(0, exe.find_last_of('/'));
	long files = sysconf(_SC_OPEN_MAX);
	for (int file = 3; file < (files > 0 && files < 65536 ? files : 65536); file++) {
		int flags = fcntl(file, F_GETFD);
		if (flags >= 0) fcntl(file, F_SETFD, flags | FD_CLOEXEC);
	}
	if (!folder.empty() && chdir(folder.c_str())) return false;
	char * arguments[] = { exe.data(), nullptr };
	pid_t started;
	return !posix_spawn(&started, exe.c_str(), nullptr, nullptr, arguments, environ);
}

int Run(std::vector<std::string> words, const std::function<void()> & waiting) {
	std::vector<char *> argv;
	for (std::string & word : words) argv.push_back(word.data());
	argv.push_back(nullptr);
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
	posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
	pid_t pid;
	int error = posix_spawnp(&pid, argv[0], &actions, nullptr, argv.data(), environ);
	posix_spawn_file_actions_destroy(&actions);
	if (error) return 127;
	for (int status = 0;;) {
		pid_t ended = waitpid(pid, &status, waiting ? WNOHANG : 0);
		if (ended == pid) return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
		if (ended < 0 && errno != EINTR) return -1;
		if (waiting) waiting(), Rest(30000000);
	}
}

void Random(void * out, size_t bytes) {
#ifdef __APPLE__
	arc4random_buf(out, bytes);
#else
	for (size_t got = 0; got < bytes;) {
		ssize_t n = getrandom((char *)out + got, bytes - got, 0);
		if (n > 0) got += (size_t)n;
	}
#endif
}

Machine ThisMachine() {
	Machine machine = { "", "a processor", (int)sysconf(_SC_NPROCESSORS_ONLN), 0 };
	char line[256], text[128] = "";
#ifndef __APPLE__
	if (FILE * info = fopen("/etc/os-release", "r")) {
		while (fgets(line, sizeof line, info))
			if (sscanf(line, "PRETTY_NAME=\"%80[^\"\r\n]", text) == 1) { machine.system = std::string(text) + ", "; break; }
		fclose(info);
	}
#endif
	struct utsname name;
	if (!uname(&name)) machine.system += std::string(name.sysname) + " " + name.release + ", " + name.machine;
#ifdef __APPLE__
	size_t size = sizeof text;
	if (!sysctlbyname("machdep.cpu.brand_string", text, &size, nullptr, 0)) machine.processor = text;
	unsigned long long memory = 0;
	size = sizeof memory;
	sysctlbyname("hw.memsize", &memory, &size, nullptr, 0);
	machine.memory = memory / 1073741824.0;
#else
	// (an Intel's or AMD's name; an ARM's chip, where its kernel says it)
	if (FILE * info = fopen("/proc/cpuinfo", "r")) {
		while (fgets(line, sizeof line, info)) {
			const char * colon = strchr(line, ':');
			if (!colon || (strncmp(line, "model name", 10) && strncmp(line, "Hardware", 8))) continue;
			line[strcspn(line, "\r\n")] = 0;
			machine.processor = colon + 1 + (colon[1] == ' ');
			break;
		}
		fclose(info);
	}
	machine.memory = (double)sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGESIZE) / 1073741824.0;
#endif
	return machine;
}

bool AskSoundDevice(SoundDevice &) { return false; }

void WindowToBack(void * (*property)(const char * name)) {
#ifdef __APPLE__
	if (void * window = property("SDL.window.cocoa.window"))
		((void (*)(void *, void *, void *))objc_msgSend)(window, sel_registerName("orderBack:"), nullptr);
#endif
}

// ---- Discord ----

static int s_discord = -1;
bool DiscordIsOpen() { return s_discord >= 0; }
void DiscordClose() {
	if (DiscordIsOpen()) close(s_discord);
	s_discord = -1;
}
bool DiscordOpen() {
	// the temporary folder as Discord finds it, and on Linux where a Flatpak's or a Snap's Discord has it
	const char * folder = nullptr;
	for (const char * name : { "XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP" })
		if (!folder || !folder[0]) folder = getenv(name);
	if (!folder || !folder[0]) folder = "/tmp";
	for (const char * under : { "", "app/com.discordapp.Discord/", "snap.discord/" })
		for (int n = 0; n < 10; n++) {
			sockaddr_un address = {};
			address.sun_family = AF_UNIX;
			if (snprintf(address.sun_path, sizeof address.sun_path, "%s/%sdiscord-ipc-%d", folder, under, n) >= (int)sizeof address.sun_path) continue;
			int s = socket(AF_UNIX, SOCK_STREAM, 0);
			if (s < 0) return false;
			if (connect(s, (sockaddr *)&address, sizeof address) != 0) { close(s); continue; }
			fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#ifdef SO_NOSIGPIPE
			int on = 1;
			setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
			s_discord = s;
			return true;
		}
	return false;
}
bool DiscordWrite(const void * data, size_t bytes) {
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
	const char * at = (const char *)data;
	for (int tries = 0; bytes && tries < 200;) {
		ssize_t done = send(s_discord, at, bytes, MSG_NOSIGNAL);
		if (done > 0) at += done, bytes -= (size_t)done;
		else if (done < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) tries++, Rest(10000000);
		else return false;
	}
	return bytes == 0;
}
int DiscordRead(void * data, size_t bytes) {
	ssize_t done = recv(s_discord, data, bytes, 0);
	if (done > 0) return (int)done;
	return done < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) ? 0 : -1;
}

}
#endif
