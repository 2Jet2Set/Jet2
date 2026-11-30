; _aullshr: unsigned 64-bit shift right
; Transcribed from CRT i386/ullshr.asm; the XBE bytes decide.

        include crtasm.inc

        CODESEG

; Address: 0x0017D2A0
; Status: matching
_aullshr        PROC NEAR

;
; Handle shifts of 64 bits or more (if shifting 64 bits or more, the result
; depends only on the high order bit of edx).
;
        cmp        cl,64
        jae        short RETZERO

;
; Handle shifts of between 0 and 31 bits
;
        cmp        cl, 32
        jae        short MORE32
        shrd        eax,edx,cl
        shr        edx,cl
        ret

;
; Handle shifts of between 32 and 63 bits
;
MORE32:
        mov        eax,edx
        xor        edx,edx
        and        cl,31
        shr        eax,cl
        ret

;
; return 0 in edx:eax
;
RETZERO:
        xor        eax,eax
        xor        edx,edx
        ret

_aullshr        ENDP

        end
