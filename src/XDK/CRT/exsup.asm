; Structured-exception-handling support for the C runtime: _global_unwind2,
; _unwind_handler, _local_unwind2, _abnormal_termination, _NLG_Notify1, _NLG_Notify and
; the debugger notification block _NLG_Destination (CRT misc/i386/exsup.asm). The original is written with the cmacros.inc cProc macros; this
; spells out the frames those expand to (and the comments are the original's), with
; the default prologue switched off because every routine here builds its own.

        include crt386.inc

; Layout: stand-in (the constants and structure fields of the runtime's own include, written out as bare equates)
EXCEPTION_UNWIND_CONTEXT        equ     6       ; EXCEPTION_UNWINDING or EXCEPTION_EXIT_UNWIND
DISPOSITION_CONTINUE_SEARCH     equ     1
DISPOSITION_COLLIDED_UNWIND     equ     3
TRYLEVEL_INVALID                equ     -2
MAGIC_NUMBER1                   equ     019930520h

; EXCEPTION_RECORD.exception_flags
exception_flags                 equ     4
; C8/C9 EXCEPTION_REGISTRATION
handler                         equ     4
scopetable                      equ     8
trylevel                        equ     12
; SCOPETABLE_ENTRY
enclosing_level                 equ     0
filter                          equ     4
specific_handler                equ     8
; _NLG_INFO
dwSig                           equ     0
uoffDestination                 equ     4
dwCode                          equ     8
uoffFramePointer                equ     12

        extern  RtlUnwind@16:near

        .data

; Debugger notification block: signature, destination, code, frame pointer.
; Address: 0x0022ED38
; Symbol: __NLG_Destination
        public  _NLG_Destination
_NLG_Destination dd MAGIC_NUMBER1, 0, 0, 0

        CODESEG
        assume  fs:flat
        option  prologue:none
        option  epilogue:none

; Address: 0x0017C2F8
; Status: matching
; Quality: stand-in (the frame that the runtime's cProc macro makes is spelled out by hand)
; Unwinds the exception chain to the registration `stop`.
        public  _global_unwind2
_global_unwind2 proc
        push    ebp
        mov     ebp, esp
        push    ebx
        push    esi
        push    edi
        push    ebp
        push    0                       ; ReturnValue
        push    0                       ; ExceptionRecord
        push    offset flat:_gu_return  ; TargetIp
        push    dword ptr [ebp+8]       ; stop (TargetFrame)
        call    RtlUnwind@16
_gu_return:
        pop     ebp
        pop     edi
        pop     esi
        pop     ebx
        mov     esp, ebp
        pop     ebp
        ret
_global_unwind2 endp

; Address: 0x0017C318
; Status: matching
; Exception handler installed by _local_unwind2 to catch a collided unwind.
        public  _unwind_handler
_unwind_handler proc
        mov     ecx, dword ptr [esp+4]
        test    dword ptr [ecx+exception_flags], EXCEPTION_UNWIND_CONTEXT
        mov     eax, DISPOSITION_CONTINUE_SEARCH
        jz      short _uh_return
        mov     eax, [esp+8]            ; Our establisher is the one
        mov     edx, [esp+16]
        mov     [edx], eax              ; set dispatcher to local_unwind2
        mov     eax, DISPOSITION_COLLIDED_UNWIND
_uh_return:
        ret
_unwind_handler endp

; Address: 0x0017C33A
; Status: matching
; Runs the __finally/termination handlers of a frame down to level `stop`.
        public  _local_unwind2
_local_unwind2 proc
        .FPO    (0,2,3,3,0,0)
        push    ebx
        push    esi
        push    edi                     ; call to the handler may trash, so we must save it
        mov     eax, [esp+16]           ; (eax) = PEXCEPTION_REGISTRATION
        push    eax
        push    TRYLEVEL_INVALID
        push    OFFSET FLAT:_unwind_handler
        push    dword ptr fs:[0]
        mov     dword ptr fs:[0], esp
_lu_top:
        mov     eax, [esp+32]           ; (eax) = PEXCEPTION_REGISTRATION
        mov     ebx, [eax+scopetable]
        mov     esi, [eax+trylevel]
        cmp     esi, -1                 ; REVIEW: do we need this extra check?
        je      short _lu_done
        cmp     esi, [esp+36]
        je      short _lu_done
        lea     esi, [esi+esi*2]        ; esi*= 3
        mov     ecx, [ebx+esi*4+enclosing_level]
        mov     [esp+8], ecx            ; save enclosing level
        mov     [eax+trylevel], ecx
        cmp     dword ptr [ebx+esi*4+filter], 0
        jnz     short _lu_continue
        push    0101h
        mov     eax, [ebx+esi*4+specific_handler]
        call    _NLG_Notify
        call    dword ptr [ebx+esi*4+specific_handler]
__NLG_Return2::
_lu_continue:
        jmp     short _lu_top
_lu_done:
        pop     dword ptr fs:[0]
        add     esp, 4*3                ; cleanup stack
        pop     edi                     ; restore c-runtime registers
        pop     esi
        pop     ebx
        ret
_local_unwind2 endp

; Address: 0x0017C3A2
; Status: matching
; True while a __finally block runs because of an unwind (AbnormalTermination()).
        public  _abnormal_termination
_abnormal_termination proc
        .FPO    (0,0,0,0,0,0)
        xor     eax, eax                ; assume FALSE
        mov     ecx, dword ptr fs:[0]
        cmp     dword ptr [ecx+handler], offset FLAT:_unwind_handler
        jne     short _at_done          ; UnwindHandler first?
        mov     edx, [ecx+12]           ; establisher of local_unwind2
        mov     edx, [edx+trylevel]     ; is trylevel the same as the
        cmp     [ecx+8], edx            ; local_unwind level?
        jne     short _at_done          ; no - then FALSE
        mov     eax, 1                  ; currently in _abnormal_termination
_at_done:
        ret
_abnormal_termination endp

        public  __NLG_Dispatch

; Address: 0x0017C3C5
; Status: matching
; Debugger notification with ecx already holding the code (callers: _CallSettingFrame).
        public  _NLG_Notify1
_NLG_Notify1 proc
        push    ebx
        push    ecx
        mov     ebx, OFFSET _NLG_Destination
        jmp     short __NLG_go          ; ecx is already set
_NLG_Notify1 endp

; Debugger notification: eax = destination, ebp = frame pointer, dwInCode = code.
; Address: 0x0017C3CE
; Status: matching
; Symbol: __NLG_Notify
        public  _NLG_Notify
_NLG_Notify proc C, dwInCode:DWORD
        push    ebx
        push    ecx
        mov     ebx, OFFSET _NLG_Destination
        mov     ecx, dwInCode
__NLG_go::
        mov     [ebx+dwCode], ecx
        mov     [ebx+uoffDestination], eax
        mov     [ebx+uoffFramePointer], ebp
__NLG_Dispatch::
        pop     ecx
        pop     ebx
        ret     4
_NLG_Notify endp

; What compiled code names as an absolute value: the exception list in the thread block. (The TLS array's offset,
; __tls_array, is xapilib's: XDK/Xapi/xapiatls.asm.)
        public  _except_list
_except_list    equ     0

        end
