; Common definitions for the CRT assembly units built on the 386: those that include
; cmacros.inc (exsup.asm, exsup3.asm) and those of the floating-point library, whose cruntime.inc selects the 386
; (ftol2.asm). Under the 386 the flat model's segments are dword aligned, where crtasm.inc's 586 gives paragraphs.
        ; Layout: stand-in (a cut-down include of our own standing for the runtime's cruntime.inc and cmacros.inc)
        .386
        .model  flat, C

CODESEG macro
        .code
        assume  ds:flat
        assume  es:flat
        assume  ss:flat
        endm
