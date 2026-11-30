; Layout: stand-in (commons of XAPI and the runtime, which come out here only from a library link; pinned by address)
; XDK/CRT/data_0027DC80
; The rest of xapilib's run of commons, powerdwn.obj's to thread.obj's, then libcmt's, _file.obj's to tidtable.obj's
; (docs/layout.md, "`.bss` and commons").

	.386
	.model flat

_BSS segment dword public 'BSS'

; Address: 0x0027DC80
; Symbol: _XapiAutoPowerDownGlobals
	public _XapiAutoPowerDownGlobals
_XapiAutoPowerDownGlobals db 84 dup (?)

; Address: 0x0027DCD4
; Symbol: _XapiProcessHeap
	public _XapiProcessHeap
_XapiProcessHeap db 4 dup (?)

; Address: 0x0027DCD8
; Symbol: _NtGlobalFlag
	public _NtGlobalFlag
_NtGlobalFlag db 4 dup (?)

; Address: 0x0027DCDC
; Symbol: _XapiCurrentTopLevelFilter
	public _XapiCurrentTopLevelFilter
_XapiCurrentTopLevelFilter db 4 dup (?)

; Address: 0x0027DCE0
; Symbol: _XapiTlsSize
	public _XapiTlsSize
_XapiTlsSize db 8 dup (?)

; Address: 0x0027DCE8
; Symbol: ___piob
	public ___piob
___piob db 4 dup (?)

; Address: 0x0027DCEC
; Symbol: __nstream
	public __nstream
__nstream db 4 dup (?)

; Address: 0x0027DCF0
; Symbol: __nhandle
	public __nhandle
__nhandle db 16 dup (?)

; Address: 0x0027DD00
; Symbol: ___pioinfo
	public ___pioinfo
___pioinfo db 256 dup (?)

; Address: 0x0027DE00
; Symbol: ___mblcid
	public ___mblcid
___mblcid db 4 dup (?)

; Address: 0x0027DE04
; Symbol: ___ptmbcinfo
	public ___ptmbcinfo
___ptmbcinfo db 4 dup (?)

; Address: 0x0027DE08
; Symbol: ___ismbcodepage
	public ___ismbcodepage
___ismbcodepage db 24 dup (?)

; Address: 0x0027DE20
; Symbol: __mbctype
	public __mbctype
__mbctype db 260 dup (?)

; Address: 0x0027DF24
; Symbol: ___mbcodepage
	public ___mbcodepage
___mbcodepage db 28 dup (?)

; Address: 0x0027DF40
; Symbol: ___mbulinfo
	public ___mbulinfo
___mbulinfo db 32 dup (?)

; Address: 0x0027DF60
; Symbol: __mbcasemap
	public __mbcasemap
__mbcasemap db 256 dup (?)

; Address: 0x0027E060
; Symbol: ___active_heap
	public ___active_heap
___active_heap db 4 dup (?)

; Address: 0x0027E064
; Symbol: ___onexitend
	public ___onexitend
___onexitend db 4 dup (?)

; Address: 0x0027E068
; Symbol: ___onexitbegin
	public ___onexitbegin
___onexitbegin db 4 dup (?)

; Address: 0x0027E06C
; Symbol: ___mbctype_initialized
	public ___mbctype_initialized
___mbctype_initialized db 4 dup (?)

; Address: 0x0027E070
; Symbol: ___ptd_glob
	public ___ptd_glob
___ptd_glob db 4 dup (?)

_BSS ends

	end
