// The game's memory, and main. Everything the game is given comes from here ("the arena"), so HostOwns can tell it
// from library memory: VirtualAlloc, the heap (crt.cpp's malloc) and thread stacks (kernel.cpp).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <thread>
#include "sys.h"
#include "host.h"
#include "p32.h"

// src/JSRF/Files/WideFiles.cpp: frees what the data file loaders built from this block
void WideBlockFreed(void * block, size_t size);

extern "C" {
void KernelCritical(int change);   // kernel.cpp
// the C library's heap (build.py links with --wrap)
void * __real_malloc(size_t bytes);
void * __real_calloc(size_t count, size_t bytes);
void __real_free(void * block);
}

namespace {

// Memory is handed out in runs of 64 KB pieces, each run its own mapping above 4 GB. Two bits per piece of the 47-bit
// address space say whether it is taken and whether a run starts there, in tables of 4 GB made on first use.

using sys::PIECE;
struct Pieces { uint8_t taken[0x10000 / 8], first[0x10000 / 8]; };
Pieces * s_pieces[1 << 15];
sys::Lock s_pagesLock;

bool Bit(uint8_t (Pieces::* map)[0x10000 / 8], uint64_t piece) {
	if (piece >> 31) return false;
	const Pieces * table = __atomic_load_n(&s_pieces[piece >> 16], __ATOMIC_ACQUIRE);
	return table && (__atomic_load_n(&(table->*map)[(piece & 0xFFFF) >> 3], __ATOMIC_RELAXED) >> (piece & 7) & 1);
}
bool SetBits(uint8_t (Pieces::* map)[0x10000 / 8], uint64_t piece, uint64_t count, bool on) {
	for (uint64_t i = piece; i < piece + count; i++) {
		Pieces *& table = s_pieces[i >> 16];
		if (!table) {
			Pieces * made = (Pieces *)sys::Map(sizeof(Pieces));
			if (!made) return false;
			__atomic_store_n(&table, made, __ATOMIC_RELEASE);
		}
		uint8_t * byte = &(table->*map)[(i & 0xFFFF) >> 3];
		if (on) __atomic_fetch_or(byte, (uint8_t)(1u << (i & 7)), __ATOMIC_RELAXED);
		else __atomic_fetch_and(byte, (uint8_t)~(1u << (i & 7)), __ATOMIC_RELAXED);
	}
	return true;
}

struct Locked {
	sys::Lock * lock;
	explicit Locked(sys::Lock * l) : lock(l) {
		KernelCritical(1);
		lock->Take();
	}
	~Locked() {
		lock->Give();
		KernelCritical(-1);
	}
};

bool InArena(const void * address) { return Bit(&Pieces::taken, (uint64_t)(uintptr_t)address >> 16); }
extern "C" bool HostOwns(const void * address) { return InArena(address); }

// Size of the run that starts at base, or 0
size_t RunBytes(const void * base) {
	uint64_t piece = (uint64_t)(uintptr_t)base >> 16;
	if ((uintptr_t)base & (PIECE - 1) || !Bit(&Pieces::first, piece)) return 0;
	uint64_t end = piece + 1;
	while (Bit(&Pieces::taken, end) && !Bit(&Pieces::first, end)) end++;
	return (size_t)(end - piece) * PIECE;
}

// Logs the lowest and highest address handed out. NoteSay does it after the heap's lock is released, because the
// first log line opens the log, which allocates and would deadlock.
static char s_notes[2][96];
static volatile int s_noted;
void Note(void * p, size_t bytes) {
	static volatile unsigned long long lowest = ~0ull, highest = 0;
	unsigned long long a = (unsigned long long)(uintptr_t)p;
	bool low = a + (1ull << 20) < lowest, high = a + bytes > highest + (1ull << 20);
	if (low) lowest = a;
	if (high) highest = a + bytes;
	if (low) snprintf(s_notes[0], sizeof s_notes[0], "wide: lowest address handed out 0x%llx (%llu bytes)", a, (unsigned long long)bytes);
	if (high) snprintf(s_notes[1], sizeof s_notes[1], "wide: highest address handed out 0x%llx (%llu bytes)", a + bytes, (unsigned long long)bytes);
	if (low || high) s_noted = 1;
}

static void NoteSay() {
	if (!s_noted) return;
	s_noted = 0;
	for (char * line : s_notes)
		if (line[0]) {
			char said[96];
			memcpy(said, line, sizeof said);
			line[0] = 0;
			HostLog("%s", said);
		}
}

void * TakePages(size_t bytes) {
	size_t size = (bytes + PIECE - 1) & ~(PIECE - 1);
	if (!size || size > ((size_t)1 << 40)) return nullptr;
	char * base;
	{
	Locked locked(&s_pagesLock);
	base = (char *)sys::Map(size);
	if (!base) return nullptr;
	uint64_t piece = (uint64_t)(uintptr_t)base >> 16;
	if (!SetBits(&Pieces::taken, piece, size / PIECE, true) || !SetBits(&Pieces::first, piece, 1, true)) return nullptr;
	}
	Note(base, size);   // logged later by NoteSay
	return base;
}

// Returns the pages to the system. They are zero when handed out again.
bool GivePages(void * base) {
	Locked locked(&s_pagesLock);
	size_t bytes = RunBytes(base);
	if (!bytes) return false;
	uint64_t piece = (uint64_t)(uintptr_t)base >> 16;
	SetBits(&Pieces::first, piece, 1, false);
	SetBits(&Pieces::taken, piece, bytes / PIECE, false);
	sys::Unmap(base, bytes);
	return true;
}

// The heap for the game's malloc (crt.cpp). Blocks lie end to end in chunks, each with its size and that of the block
// before it, so a freed one can merge with its neighbours. Free blocks are listed by size, 8 lists per power of two,
// and an allocation uses the first list where every block is large enough.

struct Block {
	size_t size;     // with this header, lowest bit set when free
	size_t before;
};
struct FreeBlock : Block {
	FreeBlock * next, * back;
};
const size_t FREE = 1, HEADER = sizeof(Block), SMALLEST = 32, CHUNK = 4u << 20;
const int LISTS = 256;
FreeBlock * s_lists[LISTS];
uint64_t s_listed[LISTS / 64];
sys::Lock s_heapLock;

int ListOf(size_t size) {
	int power = 63 - __builtin_clzll(size);
	return (power - 5) * 8 + (int)((size >> (power - 3)) & 7);
}

Block * After(Block * block) { return (Block *)((char *)block + (block->size & ~FREE)); }

void Insert(Block * block) {
	FreeBlock * free = (FreeBlock *)block;
	int list = ListOf(block->size);
	block->size |= FREE;
	free->back = nullptr;
	free->next = s_lists[list];
	if (free->next) free->next->back = free;
	s_lists[list] = free;
	s_listed[list / 64] |= 1ull << (list % 64);
}

void Remove(Block * block) {
	FreeBlock * free = (FreeBlock *)block;
	int list = ListOf(block->size & ~FREE);
	if (free->back) free->back->next = free->next;
	else s_lists[list] = free->next;
	if (free->next) free->next->back = free->back;
	if (!s_lists[list]) s_listed[list / 64] &= ~(1ull << (list % 64));
	block->size &= ~FREE;
}

static void * HeapTakeLocked(size_t bytes);
void * HeapTake(size_t bytes) {
	void * taken = HeapTakeLocked(bytes);
	NoteSay();
	return taken;
}

static void * HeapTakeLocked(size_t bytes) {
	if (bytes > 0x7FF00000) return nullptr;
	size_t size = (bytes + HEADER + 15) & ~(size_t)15;
	if (size < SMALLEST) size = SMALLEST;
	int power = 63 - __builtin_clzll(size);
	int from = ListOf(size + ((size_t)1 << (power - 3)) - 1);
	Locked locked(&s_heapLock);
	Block * found = nullptr;
	for (int word = from / 64; word < LISTS / 64 && !found; word++) {
		uint64_t bits = s_listed[word];
		if (word == from / 64) bits &= ~0ull << (from % 64);
		if (bits) found = s_lists[word * 64 + __builtin_ctzll(bits)];
	}
	if (found) {
		Remove(found);
	} else {
		// a new chunk: one free block, then an empty one that marks the end
		size_t chunk = size + 2 * HEADER + SMALLEST > CHUNK ? (size + 2 * HEADER + SMALLEST + PIECE - 1) & ~(PIECE - 1) : CHUNK;
		found = (Block *)TakePages(chunk);
		if (!found) return nullptr;
		found->size = chunk - HEADER;
		found->before = 0;
		Block * end = After(found);
		end->size = 0;
		end->before = found->size;
	}
	size_t rest = found->size - size;
	if (rest >= SMALLEST) {
		found->size = size;
		Block * split = After(found);
		split->size = rest;
		split->before = size;
		After(split)->before = rest;
		Insert(split);
	}
	memset(found + 1, 0, found->size - HEADER);
	return found + 1;
}

void HeapGive(void * memory) {
	Block * block = (Block *)memory - 1;
	Locked locked(&s_heapLock);
	Block * after = After(block);
	if (after->size & FREE) {
		Remove(after);
		block->size += after->size;
	}
	if (block->before) {
		Block * before = (Block *)((char *)block - block->before);
		if (before->size & FREE) {
			Remove(before);
			before->size += block->size;
			block = before;
		}
	}
	after = After(block);
	after->before = block->size;
	if (!block->before && !after->size && block->size + HEADER > CHUNK) {
		GivePages(block);
		return;
	}
	Insert(block);
}

void * const ARENA_HEAP = (void *)2;

}  // namespace

extern "C" {

void * HostLowAlloc(void * address, SIZE_T bytes, DWORD type, DWORD protect) {
	if (address) return address;   // committing part of a reservation, which is usable already
	return TakePages(bytes);
}

void * HostLowHeapAlloc(SIZE_T bytes, void ** heap) {
	*heap = ARENA_HEAP;
	return HeapTake(bytes);
}

void * KernelVirtualAlloc(void * address, SIZE_T bytes, DWORD type, DWORD protect) { return HostLowAlloc(address, bytes, type, protect); }

BOOL KernelVirtualFree(void * address, SIZE_T bytes, DWORD type) {
	if (type & MEM_RELEASE) {
		if (size_t run = RunBytes(address)) WideBlockFreed(address, run);
		return GivePages(address);
	}
	if (!InArena(address)) return FALSE;
	// decommitted memory reads as zeros when next used
	char * from = (char *)((uintptr_t)address & ~(uintptr_t)4095);
	size_t length = ((char *)address + bytes - from + 4095) & ~(size_t)4095;
	return sys::Clear(from, length);
}

BOOL VirtualProtect(void * address, SIZE_T bytes, DWORD protect, DWORD * old) {
	if (old) *old = PAGE_READWRITE;
	char * from = (char *)((uintptr_t)address & ~(uintptr_t)4095);
	size_t length = ((char *)address + bytes - from + 4095) & ~(size_t)4095;
	return sys::Protect(from, length, protect != PAGE_NOACCESS, protect != PAGE_NOACCESS && protect != PAGE_READONLY);
}

static bool Mapped(const void * address) { return InArena(address) || sys::Mapped(address); }

SIZE_T VirtualQuery(const void * address, MEMORY_BASIC_INFORMATION * information, SIZE_T size) {
	memset(information, 0, sizeof *information);
	information->BaseAddress = (void *)((uintptr_t)address & ~(uintptr_t)4095);
	information->RegionSize = 4096;
	information->State = Mapped(address) ? MEM_COMMIT : MEM_FREE;
	information->Protect = PAGE_READWRITE;
	return sizeof *information;
}

BOOL IsBadReadPtr(const void * address, UINT_PTR bytes) {
	for (uintptr_t page = (uintptr_t)address & ~(uintptr_t)4095; page < (uintptr_t)address + bytes;) {
		if (InArena((void *)page)) {
			page = (page | (PIECE - 1)) + 1;
			continue;
		}
		if (!sys::Mapped((void *)page)) return TRUE;
		page += 4096;
	}
	return FALSE;
}

// A heap is the arena's or, for the host's own data, the C library's
HANDLE GetProcessHeap(void) { return (HANDLE)1; }
void * KernelHeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes) {
	if (heap == ARENA_HEAP) return HeapTake(bytes);
	return __real_calloc(1, bytes ? bytes : 1);
}
BOOL KernelHeapFree(HANDLE heap, DWORD, void * block) {
	if (!block) return TRUE;
	if (heap == ARENA_HEAP) HeapGive(block);
	else __real_free(block);
	return TRUE;
}
BOOL HeapDestroy(HANDLE) { return TRUE; }

void GetSystemInfo(SYSTEM_INFO * information) {
	memset(information, 0, sizeof *information);
	information->dwPageSize = 4096;
	information->dwNumberOfProcessors = std::thread::hardware_concurrency();
	information->dwAllocationGranularity = (DWORD)PIECE;
}

}

int game_main();   // the game's main (x64/include/posix.h)

#ifdef __ANDROID__
// called by SDL's activity, on a thread with a large enough stack (tools/android.py)
extern "C" int SDL_main(int, char **) { return game_main(); }
#else
int main() { return game_main(); }
#endif
