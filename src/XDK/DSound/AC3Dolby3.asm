; Program 3, the second pass: the bit allocation of A/52. It groups the exponents, counts the bits of the
; side information, computes each channel's masking curve from the power spectrum and searches the SNR offset
; whose mantissas fill the block's share of the frame.

	include	'AC3Encoder.inc'

Masks	equ	$0		; 50 words a channel
Exps	equ	$FA		; $B5 words a channel; ComputeMask turns them into the power spectrum
LfeExps	equ	$483
Fastleak	equ	$48A
Slowleak	equ	$48B
Fdecay	equ	$48C
Sdecay	equ	$48D
Fgain	equ	$48E
Sgain	equ	$48F
Dbknee	equ	$490
Lowcomp	equ	$491
LowcompBin	equ	$492
PrevPsd	equ	$493
SavedFastleak	equ	$494
SavedSlowleak	equ	$499
SearchSteps	equ	$49E
SnrTrial	equ	$49F
SnrHigh	equ	$4A0
SnrLow	equ	$4A1
Snroffset	equ	$4A2
SkipBits	equ	$4A4
BapCounts	equ	$4A5
Found	equ	$4B5
BestSnr	equ	$4B6
AllZero	equ	$4B7
LfeMask	equ	$4B8
Floor	equ	$4BF
MasksReady	equ	$4C0
MaskEnds	equ	$4C1
Baps	equ	$7B0

	org	p:$300
	dc	$D01B40		; a program
	dc	$000652		; its length in words
	dc	$030150		; program 3
	dc	$8C0B75		; makes the words sum to zero
AllocationPass
	tst     b
	bsne    ResetHook
	bsr     LoadExponents
	move    #$10,b
	move    #$0,r0
	bsr     AllocateBlock
	move    #>$0,x0
	cmp     x0,a
_hang
	bgt     _hang
	bsr     FinishHook
	rts
; The bit packers and CRCs of the third pass, which this pass carries without calling them
PackRawFields
	tfr     x1,a            #$10,y0
	move    n0,y1
	dor     n1,_done
	sub     y1,b            x:(r1)+,a0
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
_done
	move    a1,x1
	rts
PackRawField
	tfr     x1,a            #$10,y0
	move    n0,y1
	sub     y1,b            x:(r1)+,a0
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
	move    a1,x1
	rts
PackFieldsX
	move    #$10,y0
	move    n0,y1
	dor     n1,_done
	move    x:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
	move    a1,x1
_done
	rts
PackFieldsY
	move    #$10,y0
	move    n0,y1
	dor     n1,_done
	move    y:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
	move    a1,x1
_done
	rts
PackFieldX
	move    #$10,y0
	move    n0,y1
	move    x:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
	move    a1,x1
	rts
PackFieldY
	move    #$10,y0
	move    n0,y1
	move    y:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
	move    a1,x1
	rts
UpdateCrc
	move    #CrcTable,r1
	move    #$FF,y0
	dor     n0,_done
	asr     #8,b,a
	and     y0,a
	move    x:(r0)+,b0
	move    a1,n1
	asl     #8,b,b
	move    y:(r1+n1),x0
	eor     x0,b
	asr     #8,b,a
	and     y0,a
	move    a1,n1
	asl     #8,b,b
	move    y:(r1+n1),x0
	eor     x0,b
_done
	lsl     #8,b
	move    b1,a
	asr     #8,a,b
	rts
UpdateCrcBackward
	clr     b               #CrcReverseTable,r1
	move    #$FF,y0
	move    (r0)+n0
	dor     n0,_done
	and     y0,b            b1,a
	move    x:-(r0),x0
	move    b1,n1
	lsr     #8,a
	or      x0,a
	move    y:(r1+n1),x0
	eor     x0,a
	and     y0,a            a1,b
	move    a1,n1
	lsr     #8,b
	move    y:(r1+n1),x0
	eor     x0,b
_done
	lsl     #8,b
	move    b1,a
	asr     #8,a,b
	rts
; The step of the excitation each of the 50 bands takes, after A/52's bands of the low-frequency
; compensation
ExcitationSteps
	dc	ExciteStart
	dc	ExciteStart
	dc	ExciteStart
	dc	ExciteEarly
	dc	ExciteEarly
	dc	ExciteEarly
	dc	ExciteBand6
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteMiddle
	dc	ExciteUpper
	dc	ExciteUpper
	dc	ExciteUpper
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
	dc	ExciteLeak
ComputeMask
	move    r5,r1
	move    n0,n1
	move    (r0)+n0
	move    (r1)+n1
	clr     b               #$40,x1
	move    #$C00,b0
	tfr     b,a             x:(r0)+,x0
	dor     n4,_integrate
	mac     -x1,x0,a        x:(r0)+,x0
	tfr     b,a             a0,x:(r1)+
_integrate
	move    #$0,x0
	move    x0,x:LowcompBin
	move    #$0,x0
	move    x0,x:Lowcomp
	move    n0,r0
	move    r5,n0
	move    #ExcitationSteps,n4
	move    #Latab,r5
	move    x:Fscod,x0
	move    #$32,y0
	mpy     y0,x0,a         r2,x0
	asl     #23,a,a
	add     x0,a            #Hth,x0
	add     x0,a
	move    a1,r6
	move    #$1,n1
BandLoop
	move    y:(r2+Bndtab),a
	move    n6,x0
	cmp     x0,a            r0,y1
	tgt     x0,a
	sub     y1,a            n1,x0
	sub     x0,a            x:(r0+n0),b
	move    (r0)+
	move    x:(r0+n0),x1
	beq     _excite
	move    #$D1,y1
	dor     a1,_excite
	sub     x1,b            b,a
	tlt     x1,a
	abs     b               (r0)+
	lsr     b               x:(r0+n0),x1
	cmp     y1,b            b1,n5
	move    y:(r5+n5),x0
	add     x0,a            ifle
	move    a,b
_excite
	move    r2,r4
	tfr     x1,a            #$100,x0
	movem   p:(r4+n4),r4
	sub     x0,a            x:Lowcomp,y1
	jmp     (r4)
ExciteStart
	cmp     a,b             b,x:PrevPsd
	ble     _steep
	cmp     x1,b            y1,a
	ble     LeakStart
	sub     #$40,a
	clr     a               iflt
	move    a1,y1
	bra     LeakStart
_steep
	move    #$180,y1
	bra     LeakStart
ExciteBand6
	move    a1,y0
	move    n6,a
	cmp     #$7,a
	beq     CheckBegin
	move    y0,a
ExciteEarly
	cmp     a,b
	ble     _steep
	cmp     x1,b            y1,a
	ble     CheckBegin
	sub     #$40,a
	clr     a               iflt
	move    a1,y1
	bra     CheckBegin
_steep
	move    #$180,y1
CheckBegin
	move    x:PrevPsd,x0
	cmp     x0,b            x:LowcompBin,a
	move    b1,x:PrevPsd
	blt     _test
	move    n1,a
	move    n1,x:LowcompBin
_test
	tst     a
	beq     LeakStart
	bra     ExciteLeak
ExciteMiddle
	cmp     a,b
	ble     _steep
	cmp     x1,b            y1,a
	ble     ExciteLeak
	sub     #$40,a
	clr     a               iflt
	move    a1,y1
	bra     ExciteLeak
_steep
	move    #$140,y1
	bra     ExciteLeak
ExciteUpper
	tfr     y1,a
	sub     #$80,a
	clr     a               iflt
	move    a1,y1
	bra     ExciteLeak
LeakStart
	tfr     b,a             x:Sgain,x0
	sub     x0,a            x:Fgain,x0
	tfr     b,a             a1,x:Slowleak
	sub     x0,a            y1,x:Lowcomp
	sub     y1,a            a1,x:Fastleak
	bra     MaskBand
ExciteLeak
	move    x:Slowleak,a
	move    x:Sdecay,x0
	sub     x0,a            x:Sgain,x0
	tfr     b,a             a1,y0
	sub     x0,a            x:Fastleak,x1
	cmp     y0,a            x:Fdecay,x0
	tlt     y0,a
	tfr     x1,a            a1,x:Slowleak
	sub     x0,a            x:Fgain,x0
	tfr     b,a             a1,y0
	sub     x0,a            y1,x:Lowcomp
	cmp     y0,a            x:Slowleak,x0
	tlt     y0,a
	sub     y1,a            a1,x:Fastleak
	cmp     x0,a
	tlt     x0,a
MaskBand
	move    x:Dbknee,x0
	sub     x0,b            y:(r6)+,y0
	asr     #2,b,b
	sub     b,a             iflt
	cmp     y0,a
	tlt     y0,a
	move    a1,x:(r2+n2)
	move    r0,a
	move    n6,x0
	cmp     x0,a            (r2)+
	blt     BandLoop
	rts
ComputeBap
	move    x:AllZero,a
	tst     a               x:Snroffset,x0
	beq     _bands
	move    y1,a
	sub     x1,a            #$0,x0
	dor     a1,_zeroed
	move    x0,x:(r1)+
_zeroed
	bra     _done
_bands
	move    #Baptab,r4
	move    #BapCounts,r6
_band
	move    x:(r2)+,b
	sub     x0,b            x:Floor,y0
	sub     y0,b
	clr     b               iflt
	and     #$1FE0,b
	add     y0,b            y:(r5)+,a
	cmp     y1,a
	tgt     y1,a
	sub     x1,a            a,x1
	sub     #$1,a
	move    a1,n6
	move    x:(r0)+,a
	sub     b,a             #$3F,y0
	clr     a               iflt
	lsr     #5,a
	cmp     y0,a
	tgt     y0,a
	move    a1,n4
	dor     n6,_lastBin
	move    x:(r0)+,a
	sub     b,a             y:(r4+n4),n6
	clr     a               iflt
	lsr     #5,a
	cmp     y0,a            n6,x:(r1)+
	tgt     y0,a
	move    a1,n4
	move    x:(r6+n6),a
	add     #$1,a
	move    a1,x:(r6+n6)
_lastBin
	move    y:(r4+n4),n6
	move    n6,x:(r1)+
	move    x:(r6+n6),a
	add     #$1,a
	tfr     y1,a            a1,x:(r6+n6)
	cmp     x1,a
	bgt     _band
_done
	rts
ComputeSkip
	move    #BlockBits,r0
	move    x:Block,n0
	move    x:(r0+n0),b
	move    x:MantissaBits,x0
	sub     x0,b
	tst     b
	bge     _room
	clr     a
	move    a,x:Skiple
	move    a,x:Skipl
	move    a,x:SkipBits
	move    a,x:AuxBits_MAYBE
	bra     >_last
_room
	clr     a
	move    a,n0
	move    x:SideBytes_MAYBE,x0
	cmp     x0,a
	blt     _test
	move    #$9,a
	move    a,n0
_test
	cmp     b,a
	ble     _skip
	clr     a
	move    a,x:Skiple
	move    a,x:Skipl
	move    a,x:SkipBits
	bra     _last
_skip
	move    #$1,a
	move    a,x:Skiple
	move    b,a
	move    n0,x0
	sub     x0,a
	asr     #3,a,a
	move    #$0,a0
	move    a,x:Skipl
	asl     #3,a,a
	move    n0,x0
	add     x0,a
	move    a,x:SkipBits
	move    a,x0
	sub     x0,b
_last
	move    x:Block,a
	move    #$5,x0
	cmp     x0,a
	bne     _side
	move    x:RestBits,a
	move    x:MantissaBits,x0
	sub     x0,a
	move    x:TrailerBits,x0
	sub     x0,a
	move    a,n1
	move    b,x:AuxBits_MAYBE
	tst     a
	blt     _clip
	cmp     b,a
	ble     _clip
	bra     _side
_clip
	move    n1,x0
	move    x0,b
_side
	move    x:SideBytes_MAYBE,a
	tst     a
	ble     _done
	move    #$1,x0
	move    x0,x:Skiple
	move    x:Skipl,x0
	add     x0,a
	move    a,x:Skipl
_done
	rts
GroupExponents
	move    r0,r1
	move    r5,r2
	tfr     x1,b            #$2,y0
	dor     n0,_pad
	move    x:(r1)+n1,a
	sub     b,a             a1,b
	add     y0,a
	move    a1,x:(r2)+
_pad
	move    n2,a
	asl     a               n2,x0
	add     x0,a            n0,x0
	sub     x0,a            #$0,x0
	beq     _group
	dor     a1,_group
	move    x0,x:(r2)+
_group
	move    r5,r0
	move    r4,r1
	move    #Group5,r5
	move    #$FFFFFE,n5
	dor     n2,_done
	move    x:(r0)+,x0      y:(r5)+,y0
	mpy     y0,x0,a         x:(r0)+,x0      y:(r5)+,y0
	mac     y0,x0,a         x:(r0)+,x0      y:(r5)+n5,y0
	mac     y0,x0,a
	asr     a
	move    a0,y:(r1)+
_done
	rts
AllocateBlock
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m4
	movec   m0,m5
	movec   m0,m6
	andi    #$F3,mr
	move    #>$0,x0
	cmp     x0,b
	beq     _init
	move    #$10,x0
	cmp     x0,b
	beq     >_block
	move    #$0,r0
	move    #>$0,a
	move    #$FFFFFF,b
	rts
_init
	clr     a
	move    #$0,r0
	move    #>$0,a
	move    #$608,b		; the words of state the encoder needs
	rts
_block
	move    x:Error,a
	tst     a
	bgt     _done
	move    x:Block,a
	tst     a               #$0,a
	bne     _cplstre
	add     #$1,a
_cplstre
	move    a,x:Cplstre
	bsr     GroupAllExponents
	move    #Baps,x0
	move    x0,x:BapPtr
	bsr     >ComputeMasks
	move    x:Block,a
	tst     a               #$0,a
	bne     _side
	bsr     CountBsiBits
_side
	bsr     >CountSideBits
	move    x:Error,a
	tst     a
	bne     _done
	bsr     AllocateBits
_done
	clr     a
	clr     b               a0,r0
	rts
SpareHook
	rts
ComputeMasks
	move    #$1,x0
	move    x0,x:Snroffste
	clr     b               x:Block,a
	tst     a
	bne     _params
	inc     b
_params
	move    b0,x:MasksReady
	move    #$2,r0
	move    #$1,r1
	move    #$1,r2
	move    #$2,r5
	move    y:(r0+Slowdec),x0
	move    x0,x:Sdecay
	move    y:(r1+Fastdec),x0
	move    x0,x:Fdecay
	move    y:(r2+Slowgain),x0
	move    x0,x:Sgain
	move    y:(r5+Dbpbtab),x0
	move    x0,x:Dbknee
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfe
	move    #$1,a0
	move    a0,x:MasksReady
	move    #$4,r0
	move    y:(r0+Fastgain),x0
	move    x0,x:Fgain
	move    #$FF8000,x0
	move    x0,x:Fastleak
	move    #$FF8000,x0
	move    x0,x:Slowleak
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Exps,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Exps,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    r6,x0
	move    #$32,y0
	mpy     y0,x0,a         #>Masks,x0
	asl     #23,a,a
	add     x0,a
	move    a1,n2
	move    #$0,n0
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),n4
	move    x:(r1),n6
	move    #$0,r2
	move    r6,x:Channel
	jsr     ComputeMask
	move    x:Channel,r6
	move    #MaskEnds,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    r2,x:(r0)
	move    #SavedFastleak,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:Fastleak,x0
	move    x0,x:(r0)
	move    #SavedSlowleak,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:Slowleak,x0
	move    x0,x:(r0)
	move    (r6)+
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _done
	move    #$1,a0
	move    a0,x:MasksReady
	move    #$4,r0
	move    y:(r0+Fastgain),x0
	move    x0,x:Fgain
	move    #$FF8000,x0
	move    x0,x:Fastleak
	move    #$FF8000,x0
	move    x0,x:Slowleak
	move    #LfeExps,r0
	move    #LfeExps,r5
	move    #LfeMask,n2
	move    #$0,n0
	move    #$7,n4
	move    #$7,n6
	move    #$0,r2
	jsr     ComputeMask
_done
	rts
CountSideBits
	move    x:Block,a
	tst     a
	bne     _count
	move    #$0,x0
	move    x0,x:AuxBits_MAYBE
_count
	move    #$0,r4
	clr     b
	move    x:Nfchans,x0
	dor     x0,_acmod
	add     #$1,b
	add     #$1,b
_acmod
	add     #$1,b
	move    x:Acmod,a
	tst     a
	bne     _dynrng
	add     #$1,b
_dynrng
	move    x:Dynrnge,a
	tst     a               #$8,x0
	beq     _cpl
	add     x0,b
_cpl
	add     #$1,b
	move    x:Cplstre,a
	tst     a
	beq     _rematrix
	add     #$1,b
_rematrix
	move    x:Acmod,a
	cmp     #$2,a
	bne     _expstr
	add     #$1,b
	move    x:Block,a
	tst     a               #$4,x0
	add     x0,b            ifeq
_expstr
	move    x:Nfchans,x0
	dor     x0,_lfeexpstr
	add     #$2,b
_lfeexpstr
	move    x:Lfeon,a
	tst     a
	beq     _chbwcod
	add     #$1,b
_chbwcod
	move    #Chexpstr,a
	move    #$0,x0
	add     x0,a
	move    a1,r0
	move    x:Nfchans,x0
	dor     x0,_exponents
	move    x:(r0)+,a
	tst     a
	beq     _nextChbwcod
	add     #$6,b
_nextChbwcod
	nop
_exponents
	move    #Chexpstr,r0
	move    #Ngrps,r1
	move    #$7,y0
	move    x:Nfchans,x0
	dor     x0,_lfeExps
	move    x:(r0)+,a
	tst     a               x:(r1)+,x0
	beq     _nextExps
	add     #$4,b
	mpy     y0,x0,a
	asl     #23,a,a
	add     a,b
	add     #$2,b
_nextExps
	nop
_lfeExps
	move    x:Lfeon,a
	tst     a
	beq     _baie
	move    x:Lfeexpstr,a
	tst     a               #$E,x0
	beq     _baie
	add     #$4,b
	add     x0,b
_baie
	add     #$1,b
	move    x:Baie,a
	tst     a
	beq     _snroffste
	add     #$2,b
	add     #$2,b
	add     #$2,b
	add     #$2,b
	add     #$3,b
_snroffste
	add     #$1,b
	move    x:Snroffste,a
	tst     a
	beq     _deltbaie
	add     #$6,b
	move    x:Nfchans,x0
	dor     x0,_lfeSnr
	add     #$4,b
	add     #$3,b
_lfeSnr
	move    x:Lfeon,a
	tst     a
	beq     _deltbaie
	add     #$4,b
	add     #$3,b
_deltbaie
	add     #$1,b
	add     #$1,b
	clr     b               b,y1
	move    x:Block,a
	cmp     #>$3,a
	bne     >_round
	tfr     y1,b            b,y1
	add     #$9,b
	tfr     y1,b            b,y1
	add     #$1,b
	add     #$1,b
	move    x:Block,a
	cmp     #>$3,a
	bne     _round
	add     #$2F,b
_round
	add     #$7,b
	lsr     #3,b
	move    b1,x:SideBytes_MAYBE
	lsl     #3,b
	tfr     y1,b            b,x0
	add     x0,b
	move    b1,x:SideBits_MAYBE
	move    x:Block,a
	tst     a
	bne     _share
	clr     b
	add     #$1,b
	add     #$1,b
	add     #$10,b
	move    b1,x:TrailerBits
_share
	move    x:Block,a
	tst     a
	bne     _take
	move    x:BsiBits,b
	move    x:TrailerBits,x0
	add     x0,b
	move    x:FrameWords,x0
	move    #$8,y0
	mpy     y0,x0,a
	move    a0,a
	sub     b,a
	move    a1,x:AudioBits
	move    x:TrailerBits,a
	move    x:RestBits,x0
	cmp     x0,a
	bgt     _overflow
	clr     b               #$155555,x0
	move    x:AudioBits,a
	sub     #>$2F,a
	move    a1,x1
	mpy     x1,x0,b
	move    b1,b
	move    x:SideBits_MAYBE,x0
	cmp     x0,b
	ble     _overflow
	move    b1,x1
	move    #$6,x0
	mpy     x1,x0,a
	asl     #23,a,a
	neg     a               x:AudioBits,x0
	add     x0,a
	sub     #>$2F,a
	move    a,y1
	add     #>$1,b
	move    #BlockBits,a
	move    #$0,x0
	add     x0,a
	move    a1,r0
	move    y1,n0
	dor     n0,_rest
	move    b,x:(r0)+
_rest
	sub     #>$1,b
	move    #$6,a
	sub     y1,a
	tst     a
	ble     _block3
	move    a,n0
	dor     n0,_block3
	move    b,x:(r0)+
_block3
	move    #BlockBits,a
	move    #$3,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),a
	add     #$2F,a
	move    a,x:(r0)
_take
	move    #BlockBits,a
	move    #$0,x0
	add     x0,a
	move    a1,r0
	move    x:Block,n0
	move    x:(r0+n0),a
	move    x:SideBits_MAYBE,x0
	sub     x0,a
	move    a,x:(r0+n0)
	rts
_overflow
	move    #$1,x0
	move    x0,x:Error
	rts
AllocateBits
	bsr     >SearchSnr
	tst     a
	beq     _none
	bsr     ComputeSkip
	move    #$5,a
	move    x:Block,x0
	cmp     x0,a
	ble     _done
	move    #BlockBits,a
	move    x:Block,x0
	add     x0,a
	add     #>$1,a
	move    a,r0
	move    x:(r0)-,a
	move    x:(r0)+,x0
	add     x0,a
	move    x:MantissaBits,x0
	sub     x0,a            x:SkipBits,x1
	sub     x1,a
	move    a,x:(r0)
	bra     _done
_none
	bsr     ClearAllocation
	bsr     ComputeSkip
_done
	rts
SearchSnr
	move    #$FFFF90,x1
	move    x1,x:SnrTrial
	bsr     >SetSnrOffsets
	move    #$8,x0
	move    x0,x:SearchSteps
	move    #$0,x0
	move    x0,x:Found
	move    x:SearchSteps,a0
	dec     a
	move    a0,x:SearchSteps
	bsr     >CountBits
	tst     b
	blt     _direction
	move    #$1,x0
	move    x0,x:Found
	move    x:SnrTrial,x0
	move    x0,x:BestSnr
_direction
	move    x:Found,a
	tst     a
	beq     _down
	move    #$10,a
	move    a,x0
	move    a,x:SnrHigh
	move    x:SnrTrial,a
	move    a,x:SnrLow
	add     x0,a
	asr     a
	move    a,x:SnrTrial
	bra     _try
_down
	move    #$FFFF10,a
	move    a,x0
	move    a,x:SnrLow
	move    x:SnrTrial,a
	move    a,x:SnrHigh
	add     x0,a
	asr     a
	move    a,x:SnrTrial
_try
	bsr     >SetSnrOffsets
	bsr     >CountBits
	tst     b
	blt     _tooMany
	move    x:SnrTrial,x0
	move    x0,x:SnrLow
	move    #$1,x0
	move    x0,x:Found
	move    x:SnrTrial,x0
	move    x0,x:BestSnr
	bra     _narrow
_tooMany
	move    x:SnrTrial,x0
	move    x0,x:SnrHigh
_narrow
	move    x:SnrHigh,a
	move    x:SnrLow,x0
	sub     x0,a            a,y0
	cmp     #>$1,a
	bne     _middle
	bsr     UseBestSnr
	move    #$1,x0
	move    x0,x:Found
	bra     _done
_middle
	tfr     y0,a
	add     x0,a
	asr     a
	cmp     x0,a
	bgt     _belowHigh
	move    x0,a
	add     #$1,a
	bra     _next
_belowHigh
	cmp     y0,a
	blt     _next
	move    y0,a
	sub     #$1,a
_next
	move    a1,x:SnrTrial
	move    x:SearchSteps,a
	sub     #$1,a
	move    a1,x:SearchSteps
	bgt     _try
	move    x:Found,a
	cmp     #$1,a
	bne     _done
	bsr     UseBestSnr
_done
	move    x:Found,a
	rts
SetSnrOffsets
	move    x:SnrTrial,a
	add     #$F0,a
	asr     #4,a,a
	move    a1,x0
	move    #$0,a1
	asl     #4,a,a
	move    a1,y0
	move    #Csnroffst,r0
	move    #LfeFsnroffst,r2
	move    #Fsnroffst,r4
	move    #$5,n4
	move    x:Nfchans,n0
	move    r4,r5
	move    x0,x:(r0)+
	move    y0,x:(r2)+
	dor     n0,_done
	move    y0,x:(r5)+
_done
	rts
CountBits
	move    x:Block,n0
	move    #BlockBits,r0
	move    x:(r0+n0),b
	move    b,n2
	move    x:MasksReady,a
	tst     a
	beq     _hang
	move    #$1,a
	move    a,x:AllZero
	move    #>$0,a
	move    x:Csnroffst,x0
	cmp     x0,a
	beq     _fine
	move    #$0,x0
	move    x0,x:AllZero
_fine
	move    #>$0,y0
	move    #Fsnroffst,r0
	move    x:Nfchans,x0
	dor     x0,_lfe
	move    x:(r0)+,a
	cmp     y0,a
	beq     _nextFine
	clr     a
	move    a,x:AllZero
_nextFine
	nop
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _floor
	move    x:LfeFsnroffst,a
	cmp     y0,a
	beq     _floor
	clr     a
	move    a,x:AllZero
_floor
	move    #$7,r0
	move    y:(r0+Floortab),x0
	move    x0,x:Floor
	clr     a               #BapCounts,r0
	dor     #$10,_channels
	move    a,x:(r0)+
_channels
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfeBap
	move    #Fsnroffst,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:Csnroffst,a
	move    x:(r0),x0
	sub     #$F,a
	asl     #4,a,a
	add     x0,a
	asl     #2,a,a
	move    a1,x:Snroffset
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    #$0,x1
	move    x:(r0),y1
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Exps,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:BapPtr,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    r6,x0
	move    #$32,y0
	mpy     y0,x0,a         #>Masks,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r2
	move    #Bndtab,r5
	move    r6,x:Channel
	jsr     ComputeBap
	move    x:Channel,r6
	move    (r6)+
_lfeBap
	move    x:Lfeon,a
	tst     a
	beq     _sum
	move    x:Csnroffst,a
	move    x:LfeFsnroffst,x0
	sub     #$F,a
	asl     #4,a,a
	add     x0,a
	asl     #2,a,a
	move    a1,x:Snroffset
	move    #$0,x1
	move    #$7,y1
	move    #LfeExps,r0
	move    #LfeBap,r1
	move    #LfeMask,r2
	move    #Bndtab,r5
	jsr     ComputeBap
_sum
	move    #BapCounts+1,r0
	clr     b               #BapBits+1,r6
	move    x:(r0)+,x0
	clr     a               #$D55555,y1
	move    y1,a0
	mac     -x0,y1,a        y:(r6)+,y0
	clr     a               a1,x0
	mac     y0,x0,b         x:(r0)+,x0
	move    y1,a0
	mac     -x0,y1,a        y:(r6)+,y0
	move    a1,x0
	mac     y0,x0,b         x:(r0)+,x0      y:(r6)+,y0
	mac     y0,x0,b         x:(r0)+,x0
	clr     a               #>$C00000,y1
	move    y1,a0
	mac     -x0,y1,a        y:(r6)+,y0
	move    a1,x0
	mac     y0,x0,b
	move    x:(r0)+,x0      y:(r6)+,y0
	dor     #$A,_total
	mac     y0,x0,b         x:(r0)+,x0      y:(r6)+,y0
_total
	mac     y0,x0,b
	asl     #23,b,a
	move    a,x:MantissaBits
	bra     _compare
_hang
	bra     _hang
_compare
	clr     b               x:MantissaBits,x0
	move    n2,b
	sub     x0,b
	move    b,n2
	tst     b
	bge     _fits
	bra     _done
_fits
	bsr     ComputeSkip
_done
	rts
ClearAllocation
	clr     b               #MantissaBits,r0
	move    b,x:(r0)
	move    #Csnroffst,r0
	move    #LfeFsnroffst,r2
	move    #Fsnroffst,r4
	move    x:Nfchans,n0
	move    r4,r5
	move    b,x:(r0)
	move    b,x:(r2)
	dor     n0,_baps
	move    b,x:(r5)+
_baps
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfe
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:BapPtr,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r2
	dor     x:(r2),_next
	move    b,x:(r0)+
_next
	move    (r6)+
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _done
	move    #LfeBap,r0
	dor     #$7,_done
	move    b,x:(r0)+
_done
	rts
UseBestSnr
	move    x:BestSnr,x0
	move    x0,x:SnrTrial
	bsr     SetSnrOffsets
	bsr     CountBits
	rts
CountBsiBits
	clr     b
	add     #$10,b
	add     #$10,b
	add     #$2,b
	add     #$6,b
	add     #$5,b
	add     #$3,b
	add     #$3,b
	move    x:Acmod,a
	cmp     #$1,a
	beq     _surmixlev
	and     #$1,a
	beq     _surmixlev
	add     #$2,b
_surmixlev
	move    x:Acmod,a
	and     #$4,a
	beq     _dsurmod
	add     #$2,b
_dsurmod
	move    x:Acmod,a
	cmp     #$2,a
	bne     _lfeon
	add     #$2,b
_lfeon
	add     #$1,b
	add     #$5,b
	add     #$1,b
	move    x:Compre,a
	tst     a               #$8,x0
	beq     _flags
	add     x0,b
_flags
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	move    b,x:BsiBits
	rts
GroupAllExponents
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfe
	move    #Chexpstr,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),a
	tst     a               a1,r2
	beq     _next
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Exps,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #NumExps,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),n0
	move    y:(r2+GroupSizes),n1
	move    #Ngrps,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),n2
	move    x:(r0)+,x1
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Baps,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    x1,x:(r5)+
	move    r6,x0
	move    #$1F,y0
	mpy     y0,x0,a         #>ExpGroups,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r4
	move    x1,y:(r4)+
	jsr     GroupExponents
_next
	move    (r6)+
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _done
	move    x:Lfeexpstr,a
	tst     a
	beq     _done
	move    #LfeExps,r0
	move    #$6,n0
	move    y:GroupSizes+1,n1
	move    #$2,n2
	move    x:(r0)+,x1
	move    #LfeBap,r5
	move    x1,x:(r5)+
	move    #>LfeExpGroups,r4
	move    x1,y:(r4)+
	jsr     GroupExponents
_done
	rts
LoadExponents
	move    #$13,a
	move    #$1,b
	move    #$390,n0
	move    #$0,n1
	move    #>Exps,r0
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
ResetHook
	rts
FinishHook
	rts
