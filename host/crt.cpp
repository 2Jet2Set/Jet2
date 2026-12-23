// The game's heap. Blocks are 16-byte aligned, as on the Xbox, because the SSE code relies on it.
#include <malloc.h>
#include <string.h>
#include <stdio.h>
#include "host.h"

// build.py's --wrap renames these four for our own objects only, so libraries (the graphics driver) keep the C
// library's. A block that isn't ours (posix/memory.cpp) goes back to the C library.
#include <windows.h>
#include "p32.h"
#include "posix/sys.h"
#define malloc __wrap_malloc
#define free __wrap_free
#define calloc __wrap_calloc
#define realloc __wrap_realloc
extern "C" {
void * __real_malloc(size_t bytes);
void __real_free(void * p);
void * __real_realloc(void * p, size_t bytes);
}
static bool Foreign(void * p) { return !HostOwns(p); }

// Above 4 GB (host/posix/memory.cpp)
extern "C" void * HostLowHeapAlloc(size_t bytes, void ** heap);

// Sits in front of every block. maker is the caller's address, place the block's index in s_blocks.
struct Header {
	void * heap;
	void * raw;
	size_t bytes;
	unsigned mark;
	unsigned place;
	void * maker;
};
constexpr unsigned MARK = 0x31366C41;

// JSRF_GUARD=1: each block ends against an inaccessible page, so a write past its end faults on the spot. Slow, and
// each block takes 64 KB.
constexpr unsigned MARK_GUARD = 0x47366C41;
static bool Guarding() {
	static const bool on = getenv("JSRF_GUARD") && atoi(getenv("JSRF_GUARD"));
	return on;
}
static void * GuardAlloc(size_t bytes) {
	constexpr size_t PAGE = 16384, FRONT = (sizeof(Header) + 15) & ~(size_t)15;   // Apple's pages are 16 KB
	size_t body = (bytes + 15) & ~(size_t)15;   // 16-aligned, so overruns smaller than the padding are missed
	size_t span = (FRONT + body + PAGE - 1) & ~(PAGE - 1);
	char * raw = (char *)VirtualAlloc(nullptr, span + PAGE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	DWORD old;
	if (!raw || !VirtualProtect(raw + span, PAGE, PAGE_NOACCESS, &old)) return nullptr;
	char * p = raw + span - body;
	((Header *)p)[-1] = { nullptr, raw, bytes, MARK_GUARD };
	return p;
}

// Overrun detection. Every block of the game's heap ends with TAIL. It's checked when the block is freed, and for all
// blocks in crash and F12 reports (Recorder in host/log.cpp). The log gives the block's size and its maker as a
// program offset.
#define CALLER __builtin_return_address(0)
static void Lock(volatile long * lock) { while (__sync_lock_test_and_set(lock, 1)) {} }
static void Unlock(volatile long * lock) { __sync_lock_release(lock); }
static const unsigned char TAIL[8] = { 0x4A, 0x65, 0x74, 0x32, 0xE7, 0x1D, 0xB1, 0x0C };
constexpr unsigned PLACES = 1u << 20;   // blocks beyond this many aren't tracked
static void * s_blocks[PLACES];         // a block, or the next free place if below PLACES. Place 0 is unused.
static unsigned s_freePlace, s_usedPlaces = 1;
static volatile long s_blocksLock;

static unsigned Keep(void * p) {
	Lock(&s_blocksLock);
	unsigned place = s_freePlace;
	if (place) s_freePlace = (unsigned)(size_t)s_blocks[place];
	else if (s_usedPlaces < PLACES) place = s_usedPlaces++;
	if (place) s_blocks[place] = p;
	Unlock(&s_blocksLock);
	return place;
}

static void Forget(void * p, unsigned place) {
	if (!place || place >= PLACES) return;
	Lock(&s_blocksLock);
	if (s_blocks[place] == p) {
		s_blocks[place] = (void *)(size_t)s_freePlace;
		s_freePlace = place;
	}
	Unlock(&s_blocksLock);
}

static bool Whole(const void * p, size_t bytes) { return !memcmp((const char *)p + bytes, TAIL, sizeof TAIL); }

static void Overrun(char * line, size_t size, const void * p, const Header * header) {
	const unsigned char * end = (const unsigned char *)p + header->bytes;
	snprintf(line, size, "memory: the block at %p of %llu bytes, made by image+0x%llx, was written past its end: after it "
	         "%02x %02x %02x %02x %02x %02x %02x %02x", p, (unsigned long long)header->bytes,
	         (unsigned long long)((char *)header->maker - sys::image), end[0], end[1], end[2], end[3], end[4], end[5], end[6], end[7]);
}

// Logs the first 16 overwritten blocks and the totals. Takes no lock, since a crashed thread may hold it.
extern "C" void HostHeapCheck(void (*put)(const char * line)) {
	char line[200];
	unsigned blocks = 0, broken = 0;
	unsigned long long total = 0;
	for (unsigned place = 1; place < s_usedPlaces && place < PLACES; place++) {
		void * p = s_blocks[place];
		if ((size_t)p < PLACES) continue;
		const Header * header = (const Header *)p - 1;
		blocks++;
		if (header->mark != MARK || header->place != place) {
			if (broken++ < 16) {
				snprintf(line, sizeof line, "memory: the block at %p has an overwritten header (by the block before it)", p);
				put(line);
			}
			continue;
		}
		total += header->bytes;
		if (Whole(p, header->bytes)) continue;
		if (broken++ < 16) {
			Overrun(line, sizeof line, p, header);
			put(line);
		}
	}
	snprintf(line, sizeof line, "memory: %u blocks of the game's heap, %llu bytes; %u written past their end or over", blocks, total, broken);
	put(line);
}

// src/JSRF/Files/WideFiles.cpp: frees what the loaders built from [block, block + size)
void WideBlockFreed(void * block, size_t size);

extern "C" {

static void * Allocate(size_t bytes, void * maker) {
	if (bytes > 0x7FFF0000) return nullptr;
	if (Guarding()) return GuardAlloc(bytes);
	void * heap = nullptr;
	char * raw = (char *)HostLowHeapAlloc(bytes + sizeof(Header) + 16 + sizeof TAIL, &heap);
	if (!raw) return nullptr;
	char * p = (char *)(((size_t)raw + sizeof(Header) + 15) & ~(size_t)15);
	memcpy(p + bytes, TAIL, sizeof TAIL);
	((Header *)p)[-1] = { heap, raw, bytes, MARK, 0, maker };
	((Header *)p)[-1].place = Keep(p);
	return p;
}

void * __cdecl malloc(size_t bytes) { return Allocate(bytes, CALLER); }

void __cdecl free(void * p) {
	if (!p) return;
	if (Foreign(p)) {
		__real_free(p);
		return;
	}
	Header * header = (Header *)p - 1;
	if (header->mark == MARK || header->mark == MARK_GUARD)
		WideBlockFreed(p, header->bytes);
	if (header->mark == MARK_GUARD) {
		header->mark = 0;
		VirtualFree(header->raw, 0, MEM_RELEASE);
		return;
	}
	if (header->mark != MARK) {
		HeapFree(GetProcessHeap(), 0, p);
		return;
	}
	if (!Whole(p, header->bytes)) {
		static int told;
		if (told < 16) {
			told++;
			char line[200];
			Overrun(line, sizeof line, p, header);
			HostLog("%s (seen as it is freed)", line);
		}
	}
	Forget(p, header->place);
	header->mark = 0;
	HeapFree(header->heap, 0, header->raw);
}

void * __cdecl calloc(size_t count, size_t bytes) { return Allocate(count * bytes, CALLER); }

void * __cdecl realloc(void * p, size_t bytes) {
	if (!p) return Allocate(bytes, CALLER);
	if (Foreign(p)) return __real_realloc(p, bytes);
	void * q = Allocate(bytes, CALLER);
	if (q) {
		size_t old = ((Header *)p - 1)->bytes;
		memcpy(q, p, old < bytes ? old : bytes);
		free(p);
	}
	return q;
}

size_t __cdecl _msize(void * p) { return p ? ((Header *)p - 1)->bytes : 0; }

}

thread_local bool g_systemHeap;   // set on threads that would hold up the game's heap (CompileThread)
void * operator new(size_t bytes) { return g_systemHeap ? __real_malloc(bytes) : Allocate(bytes, CALLER); }
void * operator new[](size_t bytes) { return g_systemHeap ? __real_malloc(bytes) : Allocate(bytes, CALLER); }
void operator delete(void * p) noexcept { free(p); }
void operator delete[](void * p) noexcept { free(p); }
void operator delete(void * p, size_t) noexcept { free(p); }
void operator delete[](void * p, size_t) noexcept { free(p); }
