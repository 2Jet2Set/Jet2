; Assembly unit fixture: _aullshr, unsigned 64-bit shift right by cl.
        .586
        .model  flat, C
        .code

; Address: 0x0017D2A0
; Status: matching
_aullshr proc
        cmp     cl,63
        jae     short RETZERO
        cmp     cl, 32
        jae     short MORE32
        shrd    eax,edx,cl
        shr     edx,cl
        ret
MORE32:
        mov     eax,edx
        xor     edx,edx
        and     cl,31
        shr     eax,cl
        ret
RETZERO:
        xor     eax,eax
        xor     edx,edx
        ret
_aullshr endp
        end
