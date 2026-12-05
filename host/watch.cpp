// Memory whose writes Windows keeps track of (MEM_WRITE_WATCH), so the textures in it are hashed again only when a
// page of theirs was written, where every texture in use was hashed every frame. The game's VirtualAlloc reserves its
// blocks so (xapi_names.cpp), and so do the large blocks of its heap and of the runtime's (crt.cpp).
//
// Each page has a generation, raised when a write to it is seen; HostWatchChanged compares a range's highest with the
// one its caller saw last. Reading the writes resets them, so they are read only here, where every page written gets a
// new generation: two textures sharing a page each see the write. A block's writes are read once a frame, by the first
// texture in it looked at (after the game's logic, before its draws): a write between that and a later draw of the
// same frame is seen the frame after.
#include <windows.h>
#include <stdint.h>
#include <map>
#include <vector>
#include "host.h"

static const UINT PAGE = 4096, PAGES = 1u << 20;   // the 4 GB a 32-bit process with /largeaddressaware has
static uint32_t s_generation[PAGES];
static uint8_t s_watched[PAGES];
static uint32_t s_next = 1;
static SRWLOCK s_lock = SRWLOCK_INIT;
struct Region { DWORD bytes; DWORD frame; };   // its size, and the frame its writes were last read
static std::map<DWORD, Region> * s_regions;    // by base, the blocks reserved here
static DWORD s_frame = 1;

void HostWatchFrame() { s_frame++; }

static void Mark(void * base, SIZE_T bytes, bool watched) {
	DWORD first = (DWORD)(size_t)base / PAGE, last = (DWORD)(((size_t)base + bytes - 1) / PAGE);
	for (DWORD p = first; p <= last && p < PAGES; p++) {
		s_watched[p] = watched;
		s_generation[p] = s_next;   // its contents are new
	}
	s_next++;
}

// A block of write-watched memory, committed and zeroed; null if Windows has none.
extern "C" void * HostWatchAlloc(SIZE_T bytes) {
	void * base = VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH, PAGE_READWRITE);
	if (!base) return nullptr;
	AcquireSRWLockExclusive(&s_lock);
	if (!s_regions) s_regions = new std::map<DWORD, Region>;
	(*s_regions)[(DWORD)(size_t)base] = { (DWORD)bytes, 0 };
	Mark(base, bytes, true);
	ReleaseSRWLockExclusive(&s_lock);
	return base;
}

// Whether base is a block of HostWatchAlloc; if so it is released.
extern "C" bool HostWatchFree(void * base) {
	AcquireSRWLockExclusive(&s_lock);
	auto it = s_regions ? s_regions->find((DWORD)(size_t)base) : decltype(s_regions->end()){};
	bool ours = s_regions && it != s_regions->end();
	if (ours) {
		Mark(base, it->second.bytes, false);
		s_regions->erase(it);
	}
	ReleaseSRWLockExclusive(&s_lock);
	if (ours) VirtualFree(base, 0, MEM_RELEASE);
	return ours;
}

// The game's VirtualAlloc: what it reserves is watched; a commit inside it, and everything else, is as asked.
extern "C" void * __stdcall HostVirtualAlloc(void * address, SIZE_T bytes, DWORD type, DWORD protect) {
	if (!address && (type & MEM_RESERVE) && (type & MEM_COMMIT) && protect == PAGE_READWRITE)
		if (void * base = HostWatchAlloc(bytes)) return base;
	return VirtualAlloc(address, bytes, type, protect);
}

extern "C" int __stdcall HostVirtualFree(void * address, SIZE_T bytes, DWORD type) {
	if (type == MEM_RELEASE && HostWatchFree(address)) return TRUE;
	return VirtualFree(address, bytes, type);
}

// The game's HeapAlloc of the process heap: large blocks (file buffers, streams) are watched.
static const SIZE_T LARGE = 64 * 1024;
extern "C" void * __stdcall HostHeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes) {
	if (bytes >= LARGE)
		if (void * base = HostWatchAlloc(bytes)) return base;
	return HeapAlloc(heap, flags, bytes);
}

extern "C" int __stdcall HostHeapFree(HANDLE heap, DWORD flags, void * p) {
	if (p && HostWatchFree(p)) return TRUE;
	return HeapFree(heap, flags, p);
}

// 1 when [data, data + bytes) was written since the generation in seen (which it updates), 0 when not, -1 when the
// memory is not watched and the caller must look for itself.
int HostWatchChanged(const void * data, SIZE_T bytes, uint32_t & seen) {
	if (!bytes) return 0;
	DWORD first = (DWORD)(size_t)data / PAGE, last = (DWORD)(((size_t)data + bytes - 1) / PAGE);
	if (last >= PAGES) return -1;
	for (DWORD p = first; p <= last; p++)
		if (!s_watched[p]) return -1;
	AcquireSRWLockExclusive(&s_lock);
	auto it = s_regions->upper_bound((DWORD)(size_t)data);
	if (it == s_regions->begin()) {
		ReleaseSRWLockExclusive(&s_lock);
		return -1;
	}
	--it;
	DWORD base = it->first;
	Region & region = it->second;
	if ((DWORD)(size_t)data + bytes > base + region.bytes) {
		ReleaseSRWLockExclusive(&s_lock);
		return -1;
	}
	if (region.frame != s_frame) {
		region.frame = s_frame;
		static std::vector<void *> written;
		written.resize((region.bytes + PAGE - 1) / PAGE);
		ULONG_PTR count = written.size();
		ULONG granularity;
		if (GetWriteWatch(WRITE_WATCH_FLAG_RESET, (void *)(size_t)base, region.bytes, written.data(), &count, &granularity)) {
			ReleaseSRWLockExclusive(&s_lock);
			return -1;
		}
		if (count) {
			uint32_t generation = s_next++;
			for (ULONG_PTR i = 0; i < count; i++) s_generation[(DWORD)(size_t)written[i] / PAGE] = generation;
		}
	}
	ReleaseSRWLockExclusive(&s_lock);
	uint32_t newest = 0;
	for (DWORD p = first; p <= last; p++)
		if (s_generation[p] > newest) newest = s_generation[p];
	bool changed = newest != seen;
	seen = newest;
	return changed;
}
