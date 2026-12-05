"""Writes the Pentium III's rcpss and rsqrtss (x64/include/piii.h for the x64 build, host/x86/piii.asm for Authentic).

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

static __inline float PiiiRcp(float x) {
	unsigned u = *(unsigned *)&x, r = PiiiRcpBits(u);
	return *(float *)&r;
}

static __inline float PiiiRsqrt(float x) {
	unsigned u = *(unsigned *)&x, r = PiiiRsqrtBits(u);
	return *(float *)&r;
}

// _mm_rcp_ss and _mm_rsqrt_ss: the low lane estimated, the others a's
static __inline __m128 PiiiRcpSS(__m128 a) { return _mm_move_ss(a, _mm_set_ss(PiiiRcp(_mm_cvtss_f32(a)))); }
static __inline __m128 PiiiRsqrtSS(__m128 a) { return _mm_move_ss(a, _mm_set_ss(PiiiRsqrt(_mm_cvtss_f32(a)))); }

#endif
'''

ASM = '''; The Pentium III's rcpss and rsqrtss for Authentic (jsrf_x86.exe): written by tools/piii_tables.py (see there).
; tools/build_x86.py puts, in place of each rcpss and rsqrtss of Jet2's assembly, a call of these with the source's
; dword at [esp+4]; each writes the value at [esp+8] (the low lane of the destination, kept there whole by the caller)
; and keeps every register and the flags, as the instruction does. The special cases are x64/include/piii.h's.
\t.686p
\t.model flat
\t.xmm

PUBLIC _PiiiRcpInplace
PUBLIC _PiiiRsqrtInplace

.const
piii_rcp LABEL WORD
%s
piii_rsqrt0 LABEL WORD
%s
piii_rsqrt1 LABEL WORD
%s

.code
_PiiiRcpInplace PROC
\tpushfd
\tpush eax
\tpush ecx
\tpush edx
\tmov eax, [esp+20]
\tmov edx, eax
\tand edx, 80000000h
\tmov ecx, eax
\tshr ecx, 23
\tand ecx, 0FFh
\tjz rcp_inf
\tcmp ecx, 0FFh
\tje rcp_special
\tcmp ecx, 253
\tjae rcp_zero
\tand eax, 7FFFFFh
\tshr eax, 12
\tmovzx eax, word ptr piii_rcp[eax*2]
\tshl eax, 8
\tneg ecx
\tadd ecx, 253
\tshl ecx, 23
\tor eax, ecx
\tor eax, edx
\tjmp rcp_done
rcp_inf:
\tlea eax, [edx+7F800000h]
\tjmp rcp_done
rcp_special:
\ttest eax, 7FFFFFh
\tjz rcp_zero
\tor eax, 400000h
\tjmp rcp_done
rcp_zero:
\tmov eax, edx
rcp_done:
\tmov [esp+24], eax
\tpop edx
\tpop ecx
\tpop eax
\tpopfd
\tret
_PiiiRcpInplace ENDP

_PiiiRsqrtInplace PROC
\tpushfd
\tpush eax
\tpush ecx
\tpush edx
\tmov eax, [esp+20]
\tmov edx, eax
\tand edx, 80000000h
\tmov ecx, eax
\tshr ecx, 23
\tand ecx, 0FFh
\tjz rsq_inf
\tcmp ecx, 0FFh
\tje rsq_special
\ttest edx, edx
\tjnz rsq_indefinite
\tand eax, 7FFFFFh
\tshr eax, 13
\ttest ecx, 1
\tjnz rsq_odd
\tmovzx eax, word ptr piii_rsqrt0[eax*2]
\tjmp rsq_exp
rsq_odd:
\tmovzx eax, word ptr piii_rsqrt1[eax*2]
rsq_exp:
\tshl eax, 8
\tsub ecx, 7Fh
\tsar ecx, 1
\tneg ecx
\tadd ecx, 7Eh
\tshl ecx, 23
\tor eax, ecx
\tjmp rsq_done
rsq_inf:
\tlea eax, [edx+7F800000h]
\tjmp rsq_done
rsq_special:
\ttest eax, 7FFFFFh
\tjz rsq_infinity
\tor eax, 400000h
\tjmp rsq_done
rsq_infinity:
\txor eax, eax
\ttest edx, edx
\tjz rsq_done
rsq_indefinite:
\tmov eax, 0FFC00000h
rsq_done:
\tmov [esp+24], eax
\tpop edx
\tpop ecx
\tpop eax
\tpopfd
\tret
_PiiiRsqrtInplace ENDP

end
'''


def main():
    c = lambda t: f'0x{t:04X}'
    (ROOT / 'x64/include/piii.h').write_text(HEADER % (
        ',\n'.join('\t' + r for r in rows(RCP, c, 16)),
        ',\n'.join('\t' + r for r in rows(RSQRT[0], c, 16)),
        ',\n'.join('\t' + r for r in rows(RSQRT[1], c, 16))), newline='\n')
    a = lambda t: f'0{t:04X}h'
    table = lambda values: '\n'.join('\tdw ' + r for r in rows(values, a, 16))
    (ROOT / 'host/x86/piii.asm').write_text(ASM % (table(RCP), table(RSQRT[0]), table(RSQRT[1])), newline='\n')
    print('wrote x64/include/piii.h and host/x86/piii.asm')


if __name__ == '__main__':
    main()
