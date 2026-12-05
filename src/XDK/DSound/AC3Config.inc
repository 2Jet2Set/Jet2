; The encoder's configuration, DirectSound's DOLBY_CONFIG_TABLE: the loader puts it at Config, and the programs
; read its words by these offsets.

Config	equ	$BC0
CfgSize	equ	0
CfgSurround	equ	1		; run the Dolby Surround encoder
CfgEncode	equ	2		; run the AC-3 encoder
CfgDownmix	equ	3		; 1 mono, 2 stereo
CfgFscod	equ	4
CfgAcmod	equ	5
CfgLfeon	equ	6
CfgDialnorm	equ	7
CfgBandwidth	equ	8
CfgLowpass	equ	9
CfgLfeLowpass	equ	10
CfgDcFilter	equ	11
CfgDynrnge	equ	12
CfgDynrng	equ	13
CfgCompre	equ	14
CfgCompr	equ	15
CfgGainOn	equ	16		; the Dolby Surround gain, which the downmixes apply
CfgGain	equ	17
CfgDsurmod	equ	18
