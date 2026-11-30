// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Private floating-point routines; claims checked against the 4134 XBE.  Log has no range check in
   the retail build. */
#include "segments.h"
#include "../Win32.h"

namespace D3D {

// Converts a floating point value to a long (truncates).
// Address: 0x00192A80
// Status: matching
_declspec(naked) long __stdcall FloatToLong(float f)
{
    _asm
    {
        cvttss2si eax, [esp+4]
        ret 4
    }
}

// Cosine.
// Address: 0x00192A90
// Status: matching
_declspec(naked) float __stdcall Cos(float e)
{
    _asm
    {
        fld [esp+4]
        fcos
        ret 4
    }
}

// Exponent.
// Address: 0x00192AA0
// Status: matching
float __stdcall Exp(float e)
{
    WORD istat;
    WORD fstat;

    _asm
    {
        fld [e]

        xor ch,ch               ; result is always positive
        fldl2e
        fmul                    ; convert log base e to log base 2

        fld st(0)               ; copy TOS
        frndint                 ; near round to integer
        ftst
        fstsw [istat]           ; save integer part status
        fwait
        fxch                    ; NOS gets integer part
        fsub st,st(1)           ; TOS gets fraction
        ftst
        fstsw [fstat]           ; save fraction part status
        fabs
        f2xm1

        fld1
        fadd
        test [fstat+1],1        ; if fraction > 0 (TOS > 0)
        jz ExpNoInvert          ;  bypass 2^x invert

        fld1
        fdivrp st(1),st(0)

    ExpNoInvert:
        test [istat+1],040h     ; if integer part was zero
        jnz ExpScaled           ;  bypass scaling to avoid bug
        fscale                  ; now TOS = 2^x

    ExpScaled:
        or ch,ch                ; check for negate flag
        jz expret
        fchs                    ; negate result (negreal ^ odd integer)

    expret:
        fxch
        fstp st(0)
    }
}

// Natural log.
// Address: 0x00192B00
// Status: matching
_declspec(naked) float __stdcall Log(float e)
{
    _asm
    {
        fldln2
        fld [esp+4]
        fyl2x
        ret 4
    }
}

}
