; _except_handler3 and _seh_longjmp_unwind: the exception handler of C9.0 (VC 2.0 style)
; try/except frames and the longjmp unwinder (CRT misc/i386/exsup3.asm; comments are the original's). Registration layout: +8 scopetable, +12 trylevel,
; -4 xpointers.

        include crt386.inc

; Layout: stand-in (the constants and structure fields of the runtime's own include, written out as bare equates)
DISPOSITION_DISMISS             equ     0
DISPOSITION_CONTINUE_SEARCH     equ     1
EXCEPTION_UNWIND_CONTEXT        equ     6
FRAME_EBP_OFFSET                equ     16
exception_flags                 equ     4
scopetable                      equ     8
trylevel                        equ     12
enclosing_level                 equ     0
filter                          equ     4
specific_handler                equ     8

        extern  _global_unwind2:near
        extern  _local_unwind2:near
        extern  _NLG_Notify:near

xrecord      equ [ebp+8]
registration equ [ebp+12]
context      equ [ebp+16]
dispatcher   equ [ebp+20]
xp           equ [ebp-8]

        CODESEG
        option  prologue:none
        option  epilogue:none

; The 4 bytes after `db` identify the proc to the debugger, in front of it:
        db      'VC20'
        db      'XC00'

; Address: 0x001804A0
; Status: matching
; Exception handler of VC 2.0 style (C9.0) frames: runs filters and handlers by try level.
        public  _except_handler3
_except_handler3 proc
        ; FPO = 0 dwords locals allocated in prolog
        ;       3 dword parameters
        ;       10 bytes in prolog
        ;       7 registers saved (includes locals to work around debugger bug)
        ;       1 EBP is used
        ;       0 frame type = FPO
        .FPO    (0,3,10,7,1,0)
        push        ebp
        mov        ebp, esp
        sub        esp, 8
        push        ebx
        push        esi
        push        edi
        push        ebp

        ;4*4b for callee saves + 4b return address + 4b param = 24

        ;DF in indeterminate state at time of exception, so clear it
        cld

        mov     ebx, registration               ;ebx= PEXCEPTION_REGISTRATION
        mov     eax, xrecord

        test    dword ptr [eax+exception_flags], EXCEPTION_UNWIND_CONTEXT
        jnz     _lh_unwinding

        ;build the EXCEPTION_POINTERS locally store its address in the
        ; registration record. this is the pointer that is returned by
        ; the _eception_info intrinsic.
        mov     xp, eax
        mov     eax, context
        mov     xp+4, eax
        lea     eax, xp
        mov     [ebx-4], eax

        mov     esi, [ebx+trylevel]             ;esi= try level
        mov     edi, [ebx+scopetable]           ;edi= scope table base
_lh_top:
        cmp     esi, -1
        je      short _lh_bagit
        lea     ecx, [esi+esi*2]                ;ecx= trylevel*3
        cmp     dword ptr [edi+ecx*4+filter], 0
        je      short _lh_continue              ;term handler, so keep looking

        ;filter may trash *all* registers, so save ebp and scopetable offset
        push    esi
        push    ebp

        lea     ebp, FRAME_EBP_OFFSET[ebx]
        call    dword ptr [edi+ecx*4+filter]            ;call the filter

        pop     ebp
        pop     esi
        ;ebx may have been trashed by the filter, so we must reload
        mov     ebx, registration

        ; Accept <0, 0, >0 instead of just -1, 0, +1
        or        eax, eax
        jz        short _lh_continue
        js        short _lh_dismiss
        ;assert(eax==FILTER_ACCEPT)

        ;reload xscope base, cuz it was trashed by the filter call
        mov     edi, [ebx+scopetable]
        ;load handler address before we loose components of address mode
        push    ebx                             ;registration*
        call    _global_unwind2                ;run term handlers
        add     esp, 4

        ;setup ebp for the local unwinder and the specific handler
        lea     ebp, FRAME_EBP_OFFSET[ebx]

        ;the stop try level == accepting except level
        push    esi                             ;stop try level
        push    ebx                             ;registration*
        call    _local_unwind2
        add     esp, 8
        lea     ecx, [esi+esi*2]                ;ecx=trylevel*3

        push    01h
        mov     eax, [edi+ecx*4+specific_handler]
        call    _NLG_Notify

; set the current trylevel to our enclosing level immediately
; before giving control to the handler. it is the enclosing
; level, if any, that guards the handler.
        mov     eax, [edi+ecx*4+enclosing_level]
        mov     [ebx+trylevel], eax
        call    dword ptr [edi+ecx*4+specific_handler]  ;call the except handler
        ;assert(0)                              ;(NB! should not return)

_lh_continue:
        ;reload the scope table base, possibly trashed by call to filter
        mov     edi, [ebx+scopetable]
        lea     ecx, [esi+esi*2]
        mov     esi, [edi+ecx*4+0]              ;load the enclosing trylevel
        jmp     short _lh_top

_lh_dismiss:
        mov     eax, DISPOSITION_DISMISS        ;dismiss the exception
        jmp     short _lh_return

_lh_bagit:
        mov     eax, DISPOSITION_CONTINUE_SEARCH
        jmp     short _lh_return

_lh_unwinding:
        push    ebp
        lea     ebp, FRAME_EBP_OFFSET[ebx]
        push    -1
        push    ebx
        call    _local_unwind2
        add     esp, 8
        pop     ebp
        ;the return value is not really relevent in an unwind context
        mov     eax, DISPOSITION_CONTINUE_SEARCH

_lh_return:
        pop        ebp
        pop        edi
        pop        esi
        pop        ebx
        mov        esp,ebp
        pop        ebp
        ret
_except_handler3 endp

; Address: 0x0018055D
; Status: matching
; Unwinds the try levels back to the registration saved in a jmp_buf before longjmp.
        public  _seh_longjmp_unwind@4
_seh_longjmp_unwind@4 proc near
        push        ebp
        mov        ecx, 8[esp]
        mov        ebp, [ecx]
        mov        eax, [ecx+1ch]
        push        eax
        mov        eax, [ecx+18h]
        push        eax
        call    _local_unwind2
        add        esp, 8
        pop        ebp
        ret        4
_seh_longjmp_unwind@4 endp

        end
