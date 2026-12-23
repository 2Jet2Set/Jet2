// For where the host reads a pointer from a field the game wrote, or hands the game one
#pragma once
#include <stdint.h>

inline void * P32Decode(uintptr_t value) { return (void *)value; }
inline uintptr_t P32Encode(const void * pointer) { return (uintptr_t)pointer; }
extern "C" bool HostOwns(const void * address);   // host/posix/memory.cpp: whether it's in the game's own memory
