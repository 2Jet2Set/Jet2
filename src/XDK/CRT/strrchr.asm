; strrchr: last occurrence of a character in a string
; Transcribed from CRT i386/strrchr.asm; the XBE bytes decide.

        include crtasm.inc

        CODESEG

; Address: 0x0017C850
; Status: matching
        public        strrchr
strrchr proc \
        uses edi, \
        string:ptr byte, \
        chr:byte

        mov        edi,[string]        ; di = string
        xor        eax,eax         ; al=null byte
        or        ecx,-1                ; cx = -1
repne        scasb                        ; find the null & count bytes
        inc        ecx                ; cx=-byte count (with null)
        neg        ecx                ; cx=+byte count (with null)
        dec        edi                ; di points to terminal null
        mov        al,chr                ; al=search byte
        std                        ; count 'down' on string this time
repne        scasb                        ; find that byte
        inc        edi                ; di points to byte which stopped scan

        cmp        [edi],al        ; see if we have a hit
        je        short returndi        ; yes, point to byte

        xor        eax,eax         ; no, return NULL
        jmp        short toend        ; do return sequence

returndi:
        mov        eax,edi         ; ax=pointer to byte

toend:
        cld

ifdef        _STDCALL_
        ret        DPSIZE + ISIZE        ; _stdcall return
else
        ret                        ; _cdecl return
endif

strrchr endp
        end
