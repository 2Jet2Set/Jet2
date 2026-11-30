; _allmul: 64-bit multiply
; Transcribed from CRT i386/llmul.asm; the XBE bytes decide.

        include crtasm.inc

        CODESEG

; Address: 0x0017CA70
; Status: matching
_allmul        PROC NEAR

A        EQU        [esp + 4]        ; stack address of a
B        EQU        [esp + 12]        ; stack address of b

;
;        AHI, BHI : upper 32 bits of A and B
;        ALO, BLO : lower 32 bits of A and B
;
;              ALO * BLO
;        ALO * BHI
; +        BLO * AHI
; ---------------------
;

        mov        eax,HIWORD(A)
        mov        ecx,HIWORD(B)
        or        ecx,eax                ;test for both hiwords zero.
        mov        ecx,LOWORD(B)
        jnz        short hard        ;both are zero, just mult ALO and BLO

        mov        eax,LOWORD(A)
        mul        ecx

        ret        16                ; callee restores the stack

hard:
        push        ebx

; must redefine A and B since esp has been altered

A2        EQU        [esp + 8]        ; stack address of a
B2        EQU        [esp + 16]        ; stack address of b

        mul        ecx                ;eax has AHI, ecx has BLO, so AHI * BLO
        mov        ebx,eax                ;save result

        mov        eax,LOWORD(A2)
        mul        dword ptr HIWORD(B2) ;ALO * BHI
        add        ebx,eax                ;ebx = ((ALO * BHI) + (AHI * BLO))

        mov        eax,LOWORD(A2)        ;ecx = BLO
        mul        ecx                ;so edx:eax = ALO*BLO
        add        edx,ebx                ;now edx has all the LO*HI stuff

        pop        ebx

        ret        16                ; callee restores the stack

_allmul        ENDP

        end
