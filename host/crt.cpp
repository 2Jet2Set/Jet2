// The runtime the game was built against: its exception base class, the string's throwers, and a heap that aligns to
// sixteen bytes as the Xbox's does, which the SSE code counts on.
#include <malloc.h>
#include <string.h>
#include "host.h"

class exception {
public:
	exception();
	exception(const exception & other);
	virtual ~exception();
	virtual const char * what() const;
private:
	const char * message;
	int owns;
};

exception::exception() : message(nullptr), owns(0) {}
exception::exception(const exception & other) : message(other.message), owns(0) {}
exception::~exception() {}
const char * exception::what() const { return message ? message : "exception"; }

namespace std {
class _String_base {
public:
	void _Xlen() const;
	void _Xran() const;
};
void _String_base::_Xlen() const { HostFatal("string too long"); }
void _String_base::_Xran() const { HostFatal("string position out of range"); }
}

extern "C" {
__declspec(dllimport) void * __stdcall GetProcessHeap();
__declspec(dllimport) void * __stdcall HeapAlloc(void * heap, unsigned long flags, size_t bytes);
__declspec(dllimport) int __stdcall HeapFree(void * heap, unsigned long flags, void * p);
}

// In front of every block: what HeapAlloc returned, the size asked for and a mark of ours.
struct Header {
	void * raw;
	size_t bytes;
	unsigned mark;
};
constexpr unsigned MARK = 0x31366C41;
constexpr unsigned MARK_WATCHED = 0x57366C41;   // a block of its own, write-watched (watch.cpp)
constexpr size_t LARGE = 256 * 1024;   // smaller ones come and go too often for a block each

extern "C" void * HostWatchAlloc(size_t bytes);
extern "C" bool HostWatchFree(void * base);

extern "C" {

void * __cdecl malloc(size_t bytes) {
	if (bytes > 0x7FFF0000) return nullptr;
	// large blocks, the files the game loads its textures from among them, are watched for writes
	if (bytes >= LARGE) {
		// the header's room in front, a multiple of sixteen
		constexpr size_t FRONT = (sizeof(Header) + 15) & ~(size_t)15;
		if (char * raw = (char *)HostWatchAlloc(bytes + FRONT)) {
			char * p = raw + FRONT;
			((Header *)p)[-1] = { raw, bytes, MARK_WATCHED };
			return p;
		}
	}
	char * raw = (char *)HeapAlloc(GetProcessHeap(), 8 /* zeroed */, bytes + sizeof(Header) + 16);
	if (!raw) return nullptr;
	char * p = (char *)(((size_t)raw + sizeof(Header) + 15) & ~(size_t)15);
	((Header *)p)[-1] = { raw, bytes, MARK };
	return p;
}

void __cdecl free(void * p) {
	if (!p) return;
	Header * header = (Header *)p - 1;
	if (header->mark == MARK_WATCHED) {
		header->mark = 0;
		HostWatchFree(header->raw);
		return;
	}
	if (header->mark != MARK) {
		HeapFree(GetProcessHeap(), 0, p);
		return;
	}
	header->mark = 0;
	HeapFree(GetProcessHeap(), 0, header->raw);
}

void * __cdecl calloc(size_t count, size_t bytes) { return malloc(count * bytes); }

void * __cdecl realloc(void * p, size_t bytes) {
	if (!p) return malloc(bytes);
	void * q = malloc(bytes);
	if (q) {
		size_t old = ((Header *)p - 1)->bytes;
		memcpy(q, p, old < bytes ? old : bytes);
		free(p);
	}
	return q;
}

size_t __cdecl _msize(void * p) { return p ? ((Header *)p - 1)->bytes : 0; }   // either kind

}

void * operator new(size_t bytes) { return malloc(bytes); }
void * operator new[](size_t bytes) { return malloc(bytes); }
void operator delete(void * p) noexcept { free(p); }
void operator delete[](void * p) noexcept { free(p); }
void operator delete(void * p, size_t) noexcept { free(p); }
void operator delete[](void * p, size_t) noexcept { free(p); }
