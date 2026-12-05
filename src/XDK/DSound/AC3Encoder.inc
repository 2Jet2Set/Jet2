; The memory the AC-3 encoder's three passes share: the frame's state in X memory, which travels between them
; through the scratch memory, and the encoder's constant tables in Y memory, which no program loads.

	include	'AC3Config.inc'

Loader	equ	$180

; Per frame and block, X memory. Arrays hold one word a full-bandwidth channel.
LfeBap	equ	$B39		; seven words
Block	equ	$B40		; 0 to 5
Channel	equ	$B41
InputList	equ	$B42
InputSteps	equ	$B43
InputModifiers	equ	$B44
OutputBuffer	equ	$B45
OutputSize_MAYBE	equ	$B46
OutputModifier	equ	$B47
OutputOffset	equ	$B48
Dialnorm	equ	$B49
Dynrnge	equ	$B4A
Dynrng	equ	$B4B
Compre	equ	$B4C
Compr	equ	$B4D
Dsurmod	equ	$B4E
CarryOn_MAYBE	equ	$B4F
CarryWord_MAYBE	equ	$B50
BsiBits	equ	$B51
AudioBits	equ	$B52		; what the frame has for the blocks
TrailerBits	equ	$B53		; auxdatae, crcrsv and crc2
Crc1Field	equ	$B54
PackPtr	equ	$B55
PackWord	equ	$B56
PackRoom	equ	$B57		; bits free in PackWord
BlockWords	equ	$B58
Crc1Ptr_MAYBE	equ	$B59
Crc	equ	$B5A
SkipCount	equ	$B5B
NumExps	equ	$B5C
Gainrng	equ	$B61
Skiple	equ	$B66
Skipl	equ	$B67
BlockBits	equ	$B68		; six words, a block each
AuxBits_MAYBE	equ	$B6E
Snroffste	equ	$B6F
SideBytes_MAYBE	equ	$B70
SideBits_MAYBE	equ	$B71
BapPtr	equ	$B72
Csnroffst	equ	$B73
Fsnroffst	equ	$B74
LfeFsnroffst	equ	$B79
MantissaBits	equ	$B7A
Fscod	equ	$B7B
Frmsizecod	equ	$B7C
Acmod	equ	$B7D
Lfeon	equ	$B7E
Blksw	equ	$B7F
Dithflag	equ	$B84
Cplstre	equ	$B89
Chexpstr	equ	$B8A
Lfeexpstr	equ	$B8F
Baie	equ	$B90
Ngrps	equ	$B91
Error	equ	$B96
Nfchans	equ	$B97
Nchans	equ	$B98		; with the low-frequency channel
BitrateIndex	equ	$B99
FrameWords	equ	$B9A
Crc1Words	equ	$B9B		; the first five eighths of the frame, which crc1 covers
RestWords	equ	$B9C
FrameBits	equ	$B9D		; also the bits packed so far
Crc1Bits	equ	$B9E
RestBits	equ	$B9F
Chbwcod	equ	$BA0
Endmant	equ	$BA5
StateWords	equ	$80

; Y memory: the exponents as they go into the frame, 31 words a channel
ExpGroups	equ	$0
LfeExpGroups	equ	ExpGroups+5*31

; filters of five coefficients a section
LfeFilter	equ	$800		; four sections
BandwidthFilters	equ	$814	; three sections each, for bandwidths 7 to 9
TransientFilter	equ	$8A2		; two sections
TransientRatios_MAYBE	equ	$8AC
TransientLevels_MAYBE	equ	$8AF
Window	equ	$8B2		; 256 words
LongCos	equ	$9B2		; the long transform's twiddles, 128 words each
LongSin	equ	$A32
ShortCos	equ	$AB2		; the short transforms', 64 words each
ShortSin	equ	$AF2
; the bit allocation's tables, as A/52 names them
Latab	equ	$B32
Fastdec	equ	$C04
Slowdec	equ	$C08
Fastgain	equ	$C0C
Slowgain	equ	$C14
Dbpbtab	equ	$C18
Hth	equ	$C1C		; 50 words for each sample rate
Floortab	equ	$CB2
Baptab	equ	$CBA
BapBits	equ	$CFA		; mantissa bits by bap
Group3	equ	$D0A		; weights of grouped mantissas and exponents
Group5	equ	$D0D
Group11	equ	$D10
CrcTable	equ	$D12		; crc2's, 256 words
CrcReverseTable	equ	$E12		; crc1 runs backwards from the five-eighths point
GroupSizes	equ	$F12		; by exponent strategy
GroupFactors_MAYBE	equ	$F16
Bndtab	equ	$F1A
FrameSizes_MAYBE	equ	$F4C
FftTwiddles	equ	$F52
ChannelMap	equ	$F92		; six words by acmod: the input of each coded channel
ChannelCounts	equ	$FC2		; full-bandwidth channels by acmod
