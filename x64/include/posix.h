// The first thing a unit of the game sees (build.py includes it ahead of ptr32.h).
//
// The game was written for a compiler whose long is 32 bits, and says so everywhere. On these systems a long is 64
// bits. The system's own headers are included here, as they are, and after them long is a name for int: every
// structure and every sum of the game's is then as the Xbox has it. A header of the system's that a unit includes later was read here already.
#pragma once

// wchar_t is a name for unsigned short, as the game's compiler had it (build.py: -fno-wchar): a wide string is an
// array of unsigned short to the game
#ifdef __cplusplus
typedef unsigned short wchar_t;
#endif

// The game's structures are packed by four (build.py: -fpack-struct=4); the system's are as the system's libraries
// were compiled
#pragma pack(push, 8)
// glibc defines its inline functions of C++ (strchr and the like, when optimizing) with a word it only sets for
// compilers it knows the inline rules of, which clang as MSVC is not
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
#define __rdtsc _rdtsc   // sse2neon's: the system counter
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

#undef __forceinline   // (mingw's macro: clang has the word)
#undef __int64   // sse2neon and mingw-w64 name MSVC's type, which clang -fms-extensions has as its own

typedef __SIZE_TYPE__ p32_size_t;

// MSVC's C library has it: a number as text, with so many significant digits (the host defines it)
#ifdef __cplusplus
extern "C"
#endif
char * _gcvt(double value, int digits, char * text);

#define long int

// The game has functions of its own by three of the math library's names (int rint(float), which rounds as the
// Xbox's processor was set to): the library's were declared above, and from here the names are the game's
#define rint game_rint
#define fmin game_fmin
#define fmax game_fmax
#define P32_LONG_IS_INT 1

// The library's functions that take or give a long, which is the game's int: the host has them for the game
// (host/posix/kernel.cpp). Its sprintf and vsprintf read a format as Windows' do, where %ld is 32 bits.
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

// The program's main is the host's (host/posix/memory.cpp), which calls the game's
#define main game_main
