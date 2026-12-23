// <intrin.h> for every platform
#pragma once
#if defined(__x86_64__)
#include <immintrin.h>
#elif defined(__aarch64__)
#include <sse2neon.h>
#include "../../x64/arm64/sse_x86.h"
#undef __int64   // clang -fms-extensions has it built in
#define __rdtsc _rdtsc
#endif
