"""Writes the Pentium III's rcpss and rsqrtss (x64/include/piii.h).

The two are estimates, and each make of CPU gives its own: an AMD's differ from an Intel's in the low bits, so the
game's sums (the normals, the lights, the collision planes, the matrix stack) came out a little differently from the
Xbox's on an AMD. The Xbox's Pentium III takes the first 11 bits of the mantissa (10 and the exponent's parity for the
square root), and gives the reciprocal (square root) of the middle of that interval, rounded to the nearest 12 bits:
the tables below are that. This is the model Bochs has from Intel's hardware (cpu/sse_rcp.cc), here worked out
again rather than copied; it gives 0x3F7FF000 for the reciprocal of 1, as Intel's and not AMD's.

    python tools/piii_tables.py"""
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def nearest(v):
    return math.floor(v + 0.5)


# the 15 bits of the mantissa below the result's top ones (the last three zero), the result being (1 + t / 2^15) / 2
# of a power of two
RCP = [nearest((2 / (1 + (i + 0.5) / 2048) - 1) * 2 ** 15 / 8) * 8 for i in range(2048)]
# [0]: an even exponent (the value is 2 * 1.f of a power of 4), [1]: an odd one (1.f)
RSQRT = [[nearest((2 / math.sqrt(scale * (1 + (i + 0.5) / 1024)) - 1) * 2 ** 15 / 8) * 8 for i in range(1024)]
         for scale in (2, 1)]
assert RCP[0] == 0x7FF0 and RCP[-1] == 0x0008 and RSQRT[0][0] == 0x34F8 and RSQRT[1][0] == 0x7FF0
assert all(0 <= t < 0x8000 for t in RCP + RSQRT[0] + RSQRT[1])


def rows(values, fmt, per):
    return [', '.join(fmt(v) for v in values[k:k + per]) for k in range(0, len(values), per)]


HEADER = '''/* The Pentium III's rcpss and rsqrtss, which the Xbox ran: written by tools/piii_tables.py (see there). The CPU's own
   differ in the low bits on an AMD. Each gives the value of the instruction for x, its special cases as Intel's:
   0 and a denormal give an infinity of their sign, an infinity 0 (rsqrt of -inf the indefinite), a NaN itself
   made quiet, a negative the indefinite (rsqrt), a reciprocal too small for a normal 0 of the sign. */
#ifndef PIII_H
#define PIII_H

#include <intrin.h>
#include <math.h>

static const unsigned short g_piiiRcp[2048] = {
%s
};

static const unsigned short g_piiiRsqrt[2][1024] = { {
%s
}, {
%s
} };

static __inline unsigned PiiiRcpBits(unsigned u) {
	unsigned sign = u & 0x80000000u, e = (u >> 23) & 0xFF, f = u & 0x7FFFFF;
	if (e == 0) return sign | 0x7F800000u;
	if (e == 0xFF) return f ? u | 0x400000u : sign;
	if (e >= 253) return sign;
	return sign | (253 - e) << 23 | (unsigned)g_piiiRcp[f >> 12] << 8;
}

static __inline unsigned PiiiRsqrtBits(unsigned u) {
	unsigned sign = u & 0x80000000u, e = (u >> 23) & 0xFF, f = u & 0x7FFFFF;
	if (e == 0) return sign | 0x7F800000u;
	if (e == 0xFF) return f ? u | 0x400000u : sign ? 0xFFC00000u : 0;
	if (sign) return 0xFFC00000u;
	return (unsigned)(0x7E - (((int)e - 0x7F) >> 1)) << 23 | (unsigned)g_piiiRsqrt[e & 1][f >> 13] << 8;
}

// port: the true reciprocal and root. The Xbox's estimates (PiiiRcpBits, PiiiRsqrtBits, kept above) are right to 12
// bits and move in steps: the view's rotation was a part in a few thousand off true size and jumped by as much when
// the eye turned a little, which on a screen of today shimmers every fine texture far away.
static __inline float PiiiRcp(float x) { return 1.0f / x; }

static __inline float PiiiRsqrt(float x) { return 1.0f / sqrtf(x); }

// _mm_rcp_ss and _mm_rsqrt_ss: the low lane estimated, the others a's
static __inline __m128 PiiiRcpSS(__m128 a) { return _mm_move_ss(a, _mm_set_ss(PiiiRcp(_mm_cvtss_f32(a)))); }
static __inline __m128 PiiiRsqrtSS(__m128 a) { return _mm_move_ss(a, _mm_set_ss(PiiiRsqrt(_mm_cvtss_f32(a)))); }

#endif
'''


def main():
    c = lambda t: f'0x{t:04X}'
    (ROOT / 'x64/include/piii.h').write_text(HEADER % (
        ',\n'.join('\t' + r for r in rows(RCP, c, 16)),
        ',\n'.join('\t' + r for r in rows(RSQRT[0], c, 16)),
        ',\n'.join('\t' + r for r in rows(RSQRT[1], c, 16))), newline='\n')
    print('wrote x64/include/piii.h')


if __name__ == '__main__':
    main()
