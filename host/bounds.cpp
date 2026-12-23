// build.py --bounds: clang calls this before each out-of-range table read, which then goes ahead. Each place and
// index is logged once, to the file JSRF_BOUNDS names (several games can share it) or stderr.
#ifdef JET2_BOUNDS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mutex>

namespace {
// Layout of OutOfBoundsData in compiler-rt's ubsan_handlers.h
struct Place { const char * file; unsigned line, column; };
struct Type { unsigned short kind, info; char name[1]; };
struct Overrun { Place place; const Type * array, * index; };

void Say(const Overrun * o, long long index) {
	static std::mutex lock;
	static struct { const Overrun * at; long long index; } said[4096];
	static int count;
	std::lock_guard<std::mutex> guard(lock);
	for (int i = 0; i < count; i++)
		if (said[i].at == o && said[i].index == index) return;
	if (count == 4096) return;
	said[count++] = { o, index };
	const char * path = getenv("JSRF_BOUNDS");
	static FILE * file = path ? fopen(path, "a") : stderr;
	if (!file) return;
	const char * rel = strstr(o->place.file, "build/src-bounds/");
	fprintf(file, "BOUNDS %s:%u:%u index %lld of %s\n", rel ? rel + 17 : o->place.file, o->place.line, o->place.column, index, o->array->name);
	fflush(file);
}
}

extern "C" __attribute__((used)) void __ubsan_handle_out_of_bounds(const Overrun * o, unsigned long long index) { Say(o, (long long)index); }
#endif
