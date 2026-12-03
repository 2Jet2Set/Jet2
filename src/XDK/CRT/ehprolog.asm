; __EH_prolog: links the exception frame of a C++ function built for size (CRT eh/i386/ehprolog.asm).

        .386P

.model FLAT

        ASSUME        FS: FLAT

PUBLIC        __EH_prolog

_TEXT        SEGMENT


; eax: the function's handler. The frame is (-1, handler, the old head of the list), and ebp points at
; the caller's saved ebp behind it.

; Address: 0x00186B80
; Status: matching
__EH_prolog PROC NEAR
        push        -1
        push        eax                                ; the handler
        mov        eax, DWORD PTR fs:0
        push        eax                                ; the old head of the exception list
        mov        eax, DWORD PTR [esp+12]                ; the return address
        mov        DWORD PTR fs:0, esp
        mov        DWORD PTR [esp+12], ebp
        lea        ebp, [esp+12]
        push        eax
        ret        0
__EH_prolog ENDP

_TEXT        ENDS
END
