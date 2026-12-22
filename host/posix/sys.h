// What Jet2 asks of the operating system itself: sys_posix.cpp for Linux, macOS and Android, sys_windows.cpp for Windows.
// Everything else in the repository is the same code on every system.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <atomic>
#include <functional>
#include <string>
#include <vector>
#ifndef _WIN32
#include <pthread.h>
#endif

namespace sys {

// ---- locks: usable before any constructor has run ----

struct Lock {
#ifdef _WIN32
	void * word = nullptr;   // an SRWLOCK
	void Take();
	void Give();
#else
	pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
	void Take() { pthread_mutex_lock(&mutex); }
	void Give() { pthread_mutex_unlock(&mutex); }
#endif
};

// A lock its holder may take again
struct RecursiveLock {
	RecursiveLock();
	~RecursiveLock();
	void Take();
	void Give();
#ifdef _WIN32
	alignas(8) char section[40];   // a CRITICAL_SECTION
#else
	pthread_mutex_t mutex;
#endif
};

uint64_t Nanoseconds();   // a clock that only goes forward

struct Condition {
	Condition();
	~Condition();
	bool Wait(Lock & lock, uint64_t until = 0);   // until a time of Nanoseconds (0: for good); false when it came
	void WakeOne();
	void WakeAll();
#ifdef _WIN32
	Lock lock;
	struct Waiter * first = nullptr, * last = nullptr;
#else
	pthread_cond_t condition;
#endif
};

void Rest(uint64_t nanoseconds);

// ---- threads ----

// A thread that others can stop wherever it is, but not while it holds a lock of the host's (critical)
struct Stoppable {
	std::atomic<int> suspended { 0 };      // how many times it was asked to stop and not yet to go on
	std::atomic<int> critical { 0 };
	std::atomic<bool> pending { false };   // asked to stop while it was critical
	std::atomic<bool> parked { false };
	std::atomic<bool> done { false };
#ifdef _WIN32
	void * thread = nullptr, * wake = nullptr;
	bool held = false;                     // by Windows, not in Park
#else
	pthread_t thread {};
#endif
};

void ThisThread(Stoppable * self);   // called once on each thread, before anything below
bool StartThread(Stoppable * thread, void * (*main)(void *), void * data, void * stack, size_t bytes);
[[noreturn]] void EndThread();
void JoinThread(Stoppable * thread);
void Park(Stoppable * self);         // stops here while suspended > 0
void Stop(Stoppable * thread);       // returns once it has stopped
void Go(Stoppable * thread);
void Priority(Stoppable * thread, int priority);   // Windows' numbers, -15 to 15
void SoundThread();                  // this thread makes the sound: it has to run on time
// The return addresses on another thread's stack, 0 where the system has no way to read them
int Frames(Stoppable * thread, void ** frames, int most);

// ---- memory, in pages of 4 KB and pieces of 64 KB ----

const size_t PIECE = 0x10000;
void * Map(size_t bytes);            // zeros, at a multiple of PIECE
void Unmap(void * base, size_t bytes);
bool Clear(void * from, size_t bytes);   // zeros again, and no memory until it is written
bool Protect(void * from, size_t bytes, bool read, bool write);
bool Mapped(const void * address);
extern char * const image;           // where the program is loaded

// ---- crashes ----

struct Crash {
	const char * what;               // "signal 11", "exception c0000005"
	void * access;
	const char * registers;
	void * const * frames;
	int count;
};
void OnCrash(void (*report)(const Crash & crash));
int Backtrace(void ** frames, int most);
std::string Place(void * address);   // "image+0x1234", or the library it is in

// ---- the program and others ----

void Start();                        // once, as the program begins
std::string Executable();
bool FirstCopy(const char * name);   // whether no other copy of the program that asked this is running
bool StartAgain();                   // another process of this program, as this one ends
// A program with no window: what it ended with, 127 where there is none. waiting is called as it runs.
int Run(std::vector<std::string> words, const std::function<void()> & waiting = nullptr);
void Random(void * out, size_t bytes);

struct Machine { std::string system, processor; int threads; double memory; };   // gigabytes
Machine ThisMachine();

// The default sound device beyond what SDL says: its channels, which speakers they are (Windows' mask) and whether it
// is headphones. False where the system does not say.
struct SoundDevice { int channels; unsigned speakers; bool headphones; };
bool AskSoundDevice(SoundDevice & device);

// Behind every other window: what SDL has of the window, by the property's name
void WindowToBack(void * (*property)(const char * name));

// Discord's local connection
bool DiscordOpen();
void DiscordClose();
bool DiscordIsOpen();
bool DiscordWrite(const void * data, size_t bytes);
int DiscordRead(void * data, size_t bytes);   // 0: nothing yet, -1: closed

}
