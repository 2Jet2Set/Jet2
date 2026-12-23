// Included first in every game unit (build.py). The game expects a 32-bit long, so this includes the system's headers
// and then makes long an int.
#pragma once

// wchar_t is unsigned short, like VC7 (-fno-wchar in build.py)
#ifdef __cplusplus
typedef unsigned short wchar_t;
#endif

// the game packs by 4 (-fpack-struct=4), the system doesn't
#pragma pack(push, 8)
// glibc only defines its inline C++ functions for compilers it knows, which clang as MSVC isn't
#if defined(__GLIBC__) || defined(__linux__)
#define __extern_always_inline extern __always_inline __attribute__((__gnu_inline__))
#define __extern_inline extern __inline __attribute__((__gnu_inline__))
#endif
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <malloc.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#if defined(__x86_64__)
#include <x86intrin.h>
#elif defined(__aarch64__)
#include <sse2neon.h>
#include <sse_x86.h>
#define __rdtsc _rdtsc   // sse2neon's
#endif
#ifdef __cplusplus
#include <algorithm>
#include <list>
#include <new>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>
#endif
#pragma pack(pop)

#undef __forceinline   // mingw's macro, but clang has the keyword
#undef __int64   // clang has it as a keyword with -fms-extensions

typedef __SIZE_TYPE__ p32_size_t;

// in MSVC's C library, defined by the host
#ifdef __cplusplus
extern "C"
#endif
char * _gcvt(double value, int digits, char * text);

#define long int

// the game has its own functions with these math library names
#define rint game_rint
#define fmin game_fmin
#define fmax game_fmax
#define P32_LONG_IS_INT 1

// library functions with a long, redefined for the game's 32-bit one (host/posix/kernel.cpp). sprintf and vsprintf
// read %ld as 32 bits.
#ifdef __cplusplus
extern "C" {
#endif
int game_sprintf(char * out, const char * format, ...);
int game_vsprintf(char * out, const char * format, va_list arguments);
struct game_ldiv_t { int quot, rem; };
struct game_ldiv_t game_ldiv(int numerator, int denominator);
#ifdef __cplusplus
}
#endif
#define sprintf game_sprintf
#define vsprintf game_vsprintf
#define ldiv_t game_ldiv_t
#define ldiv game_ldiv

// the host's main (host/posix/memory.cpp) calls the game's
#define main game_main
