; strncmp: compare at most n characters
; Transcribed from CRT i386/strncmp.asm; the XBE bytes decide.

        include crtasm.inc

        CODESEG

; Address: 0x0017CC70
; Status: matching
        public        strncmp
strncmp proc \
        uses edi esi ebx, \
        first:ptr byte, \
        last:ptr byte, \
        count:IWORD


        mov        ecx,[count]        ; cx=max number of bytes to compare
        jecxz        short toend        ; it's as if strings are equal

        mov        ebx,ecx         ; bx saves count

        mov        edi,[first]        ; di=first pointer (es=segment part)

        mov        esi,edi         ; si saves first pointer
        xor        eax,eax         ; ax=0
repne        scasb                        ; count bytes
        neg        ecx                ; cx=count - strlen
        add        ecx,ebx         ; strlen + count - strlen

okay:
        mov        edi,esi         ; restore first pointer
        mov        esi,[last]        ; si = last pointer
repe        cmpsb                        ; compare strings
        mov        al,[esi-1]
        xor        ecx,ecx         ; set return value = 0

        cmp        al,[edi-1]        ; last-first
        ja        short lastbig        ; <last is bigger>
        je        short toend        ; <equal>
        ;jb        short firstbig        ; <first is bigger>

firstbig:
        dec        ecx                ; first string is bigger
        dec        ecx                ; make FFFE so 'not' will give 0001

lastbig:                        ; last string is bigger
        not        ecx                ; return -1

toend:
        mov        eax,ecx         ; return value

ifdef        _STDCALL_
        ret        2*DPSIZE + ISIZE ; _stdcall return
else
        ret                        ; _cdecl return
endif

strncmp endp
        end
