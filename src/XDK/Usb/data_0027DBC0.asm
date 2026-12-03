; Layout: stand-in (XAPI's commons, defined in one object; each is a tentative definition of the member that owns it)
; XDK/Usb/data_0027DBC0
; The commons of the USB stack's pool.obj and ohcd.obj and of XAPI's powerdwn.obj, xapiheap.obj, heap.obj and
; thread.obj, last address first, each with the room up to the next (docs/layout.md, "`.bss` and commons").
; _xapi_commons is the name the link loads this object by.
	.386

; Address: 0x0027DCE0
; Symbol: _XapiTlsSize
COMM NEAR _XapiTlsSize:BYTE:8

; Address: 0x0027DCDC
; Symbol: _XapiCurrentTopLevelFilter
COMM NEAR _XapiCurrentTopLevelFilter:BYTE:4

; Address: 0x0027DCD8
; Symbol: _NtGlobalFlag
COMM NEAR _NtGlobalFlag:BYTE:4

; Address: 0x0027DCD4
; Symbol: _XapiProcessHeap
COMM NEAR _XapiProcessHeap:BYTE:4

; Address: 0x0027DC80
; Symbol: _XapiAutoPowerDownGlobals
COMM NEAR _XapiAutoPowerDownGlobals:BYTE:84

; Address: 0x0027DC00
; Symbol: ?OHCD_InterruptObject@@3PAU_KINTERRUPT@@A
COMM NEAR ?OHCD_InterruptObject@@3PAU_KINTERRUPT@@A:BYTE:128

; Address: 0x0027DBC0
; Symbol: ?OHCD_GlobalPool@@3U_OHCD_POOL@@A
COMM NEAR ?OHCD_GlobalPool@@3U_OHCD_POOL@@A:BYTE:64

PUBLIC _xapi_commons
_xapi_commons = 0

	end
