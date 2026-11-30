; XAPI xapiatls.asm: __tls_array, the offset of the TLS array in the thread block, which compiled code that reads
; thread local data names as an absolute value. xapiatls.asm
;; xapilib.lib's xapiatls.obj defines it (not the runtime's exsup.obj).
; The small model gives the object an empty .text and .data aligned to two bytes; the link pulls it in right ahead of
; xapiinit, whose first function the empty .text moves from 0x0014A8CF to 0x0014A8D0 as in the original.

%       .model small, C

                public  _tls_array
_tls_array      equ     04h               ; TIB.StackBase

end
