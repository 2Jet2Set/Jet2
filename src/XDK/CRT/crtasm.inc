; Common definitions for the CRT assembly units (replaces the original cruntime.inc and
; mm.inc, which define many more macros than these routines use). 32-bit flat model with
; C naming (so `_alldiv` is the symbol `__alldiv`); `proc` with parameters gets the
; default ebp prologue and epilogue.
        ; Layout: stand-in (a cut-down include of our own standing for the runtime's cruntime.inc and mm.inc)
        .586
        .model  flat, C

CODESEG macro
        .code
        assume  ds:flat
        assume  es:flat
        assume  ss:flat
        endm

IWORD   equ     <dword>
ISIZE   equ     4
DPSIZE  equ     4
LOWORD  equ     [0]
HIWORD  equ     [4]
