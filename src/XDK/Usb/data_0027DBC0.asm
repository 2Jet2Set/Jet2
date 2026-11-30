; Layout: stand-in (commons of pool.c and ohcd.c, which come out here only from a library link; pinned by address)
; XDK/Usb/data_0027DBC0
; The head of xapilib's run of commons: pool.obj's, then ohcd.obj's (docs/layout.md, "`.bss` and commons").

	.386
	.model flat

_BSS segment dword public 'BSS'

; Address: 0x0027DBC0
; Symbol: ?OHCD_GlobalPool@@3U_OHCD_POOL@@A
	public ?OHCD_GlobalPool@@3U_OHCD_POOL@@A
?OHCD_GlobalPool@@3U_OHCD_POOL@@A db 64 dup (?)

; Address: 0x0027DC00
; Symbol: ?OHCD_InterruptObject@@3PAU_KINTERRUPT@@A
	public ?OHCD_InterruptObject@@3PAU_KINTERRUPT@@A
?OHCD_InterruptObject@@3PAU_KINTERRUPT@@A db 128 dup (?)

_BSS ends

	end
