; XAPI bitmapa.asm: RtlFindFirstSetRightMember, the runtime's bitmap helper xapilib carries as an object of its
; own (bitmapa.obj of the XDK 4361 xapilib.lib: one paragraph-aligned .text of four bytes).
; bitmapa.asm, with callconv.inc's cPublicFastCall,
; cPublicFpo, fstRET and fstENDP written out. The paragraph alignment of _TEXT puts the routine at 0x0014B6C0 behind
; one byte of padding after compstra's last function.

.486p

_TEXT   SEGMENT PARA PUBLIC 'CODE'
        ASSUME  DS:FLAT, ES:FLAT, SS:NOTHING, FS:NOTHING, GS:NOTHING

;++
;
; USHORT
; RtlFindFirstSetRightMember(
;    IN ULONG Set
;    )
;
; Routine Description:
;
;    Searches the Set for the lest signficant set bit.
;
; Arguments:
;
;    (ecx) Set - 32-bit value to operate on.
;
; Return Value:
;
;    Bit position of the first set right member.
;
;--

; Address: 0x0014B6C0
; Status: matching
        public  @RtlFindFirstSetRightMember@4
@RtlFindFirstSetRightMember@4 proc near
        .FPO    (0, 0, 0, 0, 0, 0)

        bsf     eax, ecx
        ret

@RtlFindFirstSetRightMember@4 endp

_TEXT   ends
        end
