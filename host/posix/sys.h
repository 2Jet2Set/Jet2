// What Jet2 needs from the operating system (sys_posix.cpp, sys_windows.cpp). All other code is the same everywhere.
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

// Locks work before any constructor has run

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

// A lock its holder can take again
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

uint64_t Nanoseconds();   // monotonic

struct Condition {
	Condition();
	~Condition();
	bool Wait(Lock & lock, uint64_t until = 0);   // until a Nanoseconds time (0: forever), false on timeout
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

// A thread others can stop anywhere, except while it holds a host lock (critical)
struct Stoppable {
	std::atomic<int> suspended { 0 };      // stop requests not yet undone
	std::atomic<int> critical { 0 };
	std::atomic<bool> pending { false };   // asked to stop while critical
	std::atomic<bool> parked { false };
	std::atomic<bool> done { false };
#ifdef _WIN32
	void * thread = nullptr, * wake = nullptr;
	bool held = false;                     // stopped by Windows, not in Park
#else
	pthread_t thread {};
#endif
};

void ThisThread(Stoppable * self);   // call first on each thread
bool StartThread(Stoppable * thread, void * (*main)(void *), void * data, void * stack, size_t bytes);
[[noreturn]] void EndThread();
void JoinThread(Stoppable * thread);
void Park(Stoppable * self);         // waits while suspended > 0
void Stop(Stoppable * thread);       // returns once it has stopped
void Go(Stoppable * thread);
void Priority(Stoppable * thread, int priority);   // Windows' values, -15 to 15
void SoundThread();                  // this thread mixes the sound and has to run on time
// Return addresses on another thread's stack. Returns 0 where the system can't read them.
int Frames(Stoppable * thread, void ** frames, int most);

// Memory, in 4 KB pages and 64 KB pieces

const size_t PIECE = 0x10000;
void * Map(size_t bytes);            // zeroed, aligned to PIECE
void Unmap(void * base, size_t bytes);
bool Clear(void * from, size_t bytes);   // zeroes it and frees its memory until written
bool Protect(void * from, size_t bytes, bool read, bool write);
bool Mapped(const void * address);
extern char * const image;           // where the program is loaded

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

void Start();                        // call once at startup
std::string Executable();
bool FirstCopy(const char * name);   // whether no other running copy has asked
bool StartAgain();                   // starts a new copy as this one ends
// Runs a program without a window. Returns its exit code, 127 if missing. Calls waiting meanwhile.
int Run(std::vector<std::string> words, const std::function<void()> & waiting = nullptr);
void Random(void * out, size_t bytes);

struct Machine { std::string system, processor; int threads; double memory; };   // gigabytes
Machine ThisMachine();

// The default sound device. speakers is Windows' mask. False if the system doesn't say.
struct SoundDevice { int channels; unsigned speakers; bool headphones; };
bool AskSoundDevice(SoundDevice & device);

// Puts the window behind all others. property looks up SDL's window properties.
void WindowToBack(void * (*property)(const char * name));

// Discord's local connection
bool DiscordOpen();
void DiscordClose();
bool DiscordIsOpen();
bool DiscordWrite(const void * data, size_t bytes);
int DiscordRead(void * data, size_t bytes);   // 0: nothing yet, -1: closed

}
