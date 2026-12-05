; Program 4, the third pass: it quantises the mantissas and packs the block into the frame (the sync
; information and BSI on the first block, the auxiliary bits and crc2 on the last), keeps the CRCs and sends the
; words to the output.

	include	'AC3Encoder.inc'

Syncword	equ	$0
Bit	equ	$1
Count3	equ	$2		; mantissas waiting in each group
Count5	equ	$3
Count11	equ	$4
Pending3	equ	$5
Pending5	equ	$8
Pending11	equ	$B
Slot3	equ	$D		; where each group's word goes
Slot5	equ	$E
Slot11	equ	$F
Zero	equ	$10
Result	equ	$11
Field	equ	$1E
Preamble	equ	$1F
BlockArg	equ	$FB
SavedBlock	equ	$FD
SavedWords	equ	$FE
SavedOutput	equ	$FF
Mantissas	equ	$100
LfeMantissas	equ	$489
Baps	equ	$7B0

	org	p:$300
	dc	$D01B40		; a program
	dc	$0006D3		; its length in words
	dc	$040150		; program 4
	dc	$0FC6ED		; makes the words sum to zero
PackingPass
	move    x0,x:BlockArg
	tst     b
	beq     _load
	bsr     AllocFrame
_load
	bsr     LoadMantissas
	move    x:BlockArg,b
	tst     b               #>Preamble,r0
	bne     _carry
	move    #$0,x0
	move    x0,x:CarryOn_MAYBE
	move    x0,x:CarryWord_MAYBE
	move    #$F87200,x0		; the IEC 61937 burst preamble: Pa, Pb, Pc (AC-3) and Pd
	move    x0,x:(r0)+
	move    #$4E1F00,x0
	move    x0,x:(r0)+
	move    #$100,x0
	move    x0,x:(r0)+
	move    #>$500000,x0
	move    x0,x:(r0)+
_carry
	move    x:CarryOn_MAYBE,a
	tst     a               x:CarryWord_MAYBE,x0
	beq     _pack
	move    x0,x:(r0)+
_pack
	move    #$10,b
	bsr     PackBlock
	move    #>$0,x0
	cmp     x0,a
_hang
	bgt     _hang
	move    (r0)+
	move    x:(r0)+,a
	move    x:BlockArg,b
	tst     b               #$4,x0
	add     x0,a            ifeq
	move    x:CarryOn_MAYBE,b
	tst     b               #$1,x0
	add     x0,a            ifne
	move    #$0,x0
	move    #$0,x1
	move    #>Preamble,r0
	brclr   #0,a1,_keep
	bclr    #0,a1
	move    a1,n0
	move    #$1,x0
	move    x:(r0+n0),x1
_keep
	move    x0,x:CarryOn_MAYBE
	move    x1,x:CarryWord_MAYBE
	move    a1,x0
	move    x:BlockArg,a
	bsr     SendBlock
	rts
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
; The quantizer of each bap
Quantizers
	dc	StoreMantissa
	dc	QuantizeBap1
	dc	QuantizeBap2
	dc	QuantizeBap3
	dc	QuantizeBap4
	dc	QuantizeBap5
	dc	QuantizeBap6
	dc	QuantizeBap7
	dc	QuantizeBap8
	dc	QuantizeBap9
	dc	QuantizeBap10
	dc	QuantizeBap11
	dc	QuantizeBap12
	dc	QuantizeBap13
	dc	QuantizeBap14
	dc	QuantizeBap15
QuantizeMantissas
	move    #Quantizers,n4
	dor     n0,QuantizeLoopEnd
	move    x:(r5)+,r4
	move    x:(r0),a
	movem   p:(r4+n4),r6
	move    a1,x1
	jmp     (r6)
QuantizeBap1
	move    #$3,x0
	mpy     x1,x0,a         #>Pending3,r2
	add     x0,a            x:>Count3,n2
	asr     a               n2,b
	tst     b               #$1,n1
	move    a1,x:(r2+n2)
	bne     _group
	move    r0,x:>Slot3
	bra     _next
_group
	move    #Group3,r6
	move    n1,x0
	cmp     x0,b            #$2,n1
	beq     _next
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>Slot3,r6
	asl     #18,a,a
	move    #$0,n1
	move    a0,x:(r6)
_next
	clr     a               n1,x:>Count3
	bra     StoreMantissa
QuantizeBap2
	move    #$5,x0
	mpy     x1,x0,a         #>Pending5,r2
	add     x0,a            x:>Count5,n2
	asr     a               n2,b
	tst     b               #$1,n1
	move    a1,x:(r2+n2)
	bne     _group
	move    r0,x:>Slot5
	bra     _next
_group
	move    #Group5,r6
	move    n1,x0
	cmp     x0,b            #$2,n1
	beq     _next
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>Slot5,r6
	asl     #16,a,a
	move    #$0,n1
	move    a0,x:(r6)
_next
	clr     a               n1,x:>Count5
	bra     StoreMantissa
QuantizeBap3
	move    #$7,x0
	mpy     x1,x0,a
	add     x0,a
	asl     #28,a,a
	asr     #8,a,a
	bra     StoreMantissa
QuantizeBap4
	move    #$B,x0
	mpy     x1,x0,a         #>Pending11,r2
	add     x0,a            x:>Count11,n2
	asr     a               n2,b
	tst     b               #$1,n1
	move    #Group11,r6
	move    a1,x:(r2+n2)
	bne     _group
	move    r0,x:>Slot11
	bra     _next
_group
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>Slot11,r6
	asl     #16,a,a
	move    #$0,n1
	move    a0,x:(r6)
_next
	clr     a               n1,x:>Count11
	bra     StoreMantissa
QuantizeBap5
	move    #$F,x0
	mpy     x1,x0,a
	add     x0,a
	asl     #27,a,a
	asr     #8,a,a
	bra     StoreMantissa
QuantizeBap6
	move    #>$40000,a
	bra     RoundMantissa
QuantizeBap7
	move    #>$20000,a
	bra     RoundMantissa
QuantizeBap8
	move    #>$10000,a
	bra     RoundMantissa
QuantizeBap9
	move    #$8000,a
	bra     RoundMantissa
QuantizeBap10
	move    #$4000,a
	bra     RoundMantissa
QuantizeBap11
	move    #$2000,a
	bra     RoundMantissa
QuantizeBap12
	move    #$1000,a
	bra     RoundMantissa
QuantizeBap13
	move    #$800,a
	bra     RoundMantissa
QuantizeBap14
	move    #$400,a
	bra     RoundMantissa
QuantizeBap15
	move    #$100,a
RoundMantissa
	add     x1,a
StoreMantissa
	move    a,x:(r0)+
QuantizeLoopEnd
	rts
; The packer of each bap: the grouped ones pack a word for every two or three mantissas
Packers
	dc	NextMantissa
	dc	PackBap1
	dc	PackBap2
	dc	PackMantissa
	dc	PackBap4
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
	dc	PackMantissa
PackMantissas
	move    x:PackPtr,r2
	movec   x:OutputModifier,m2
	move    x:PackWord,a
	move    x:PackRoom,x1
	move    #$10,y0
	move    #Packers,n4
	dor     n0,PackLoopEnd
	move    x:(r5)+,r4
	movem   p:(r4+n4),r6
	move    y:(r4+BapBits),y1
	jmp     (r6)
PackBap4
	move    x:>Count11,b
	sub     #$1,b
	move    b1,x:>Count11
	bne     NextMantissa
	move    #$2,n1
	move    n1,x:>Count11
	bra     PackMantissa
PackBap2
	move    x:>Count5,b
	sub     #$1,b
	move    b1,x:>Count5
	bne     NextMantissa
	move    #$3,n1
	move    n1,x:>Count5
	bra     PackMantissa
PackBap1
	move    x:>Count3,b
	sub     #$1,b
	move    b1,x:>Count3
	bne     NextMantissa
	move    #$3,n1
	move    n1,x:>Count3
PackMantissa
	tfr     x1,b
	sub     y1,b            x:(r0),a0
	bgt     _fits
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
_fits
	asl     y1,a,a
	move    b1,x1
NextMantissa
	move    (r0)+
PackLoopEnd
	move    a1,x:PackWord
	move    x1,x:PackRoom
	move    r2,x:PackPtr
	movec   #$FFFF,m2
	rts
PackBlock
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
	bgt     _result
	move    r0,x:OutputBuffer
	move    r0,x:PackPtr
	move    #Baps,x1
	move    x1,x:BapPtr
	move    x:Block,a
	tst     a               #$0,x0
	bne     _audblk
	move    x0,x:PackWord
	move    x0,x:PackRoom
	move    x0,x:FrameBits
	bsr     >PackSyncAndBsi
_audblk
	bsr     QuantizeAll
	bsr     PackAudioBlock
	bsr     PackAllMantissas
	move    x:Block,a
	cmp     #$5,a
	bne     _crc
	bsr     PackFrameEnd
_crc
	move    x:PackPtr,a
	move    x:OutputBuffer,x0
	sub     x0,a
	move    a1,x:BlockWords
	bsr     UpdateFrameCrc
	move    x:Block,a
	cmp     #$5,a
	beq     _result
	move    x:BlockWords,x0
	move    #$10,x1
	mpy     x1,x0,a         x:FrameBits,x0
	asl     #23,a,a
	add     x0,a
	move    a,x:FrameBits
_result
	bsr     >DescribeResult_MAYBE
	rts
SetZeroWord_MAYBE
	move    #$100,x0
	move    x0,x:>Zero
	rts
DescribeResult_MAYBE
	move    x:Error,a
	tst     a
	ble     _fill
	clr     a               x:OutputBuffer,x0
	move    x0,x:PackPtr
	move    a1,x:FrameWords
_fill
	move    #>Result,r0
	move    #$D,x0
	move    x0,x:(r0)+
	move    x:PackPtr,a
	move    x:OutputBuffer,x0
	sub     x0,a
	move    a1,x:(r0)+
	move    x:PackPtr,x0
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	clr     a               #$9,x0
	move    x0,x:>Field
	move    x:>Field,x0
	insert  #$4018,x0,a
	move    a1,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	clr     b
	clr     a
	lsr     #15,b
	move    b1,x0
	insert  #$8020,x0,a
	clr     b
	lsr     #15,b
	move    b1,x0
	insert  #$8018,x0,a
	move    a1,x:(r0)+
	clr     a               x:Acmod,b
	tst     b               #$80,x1
	bne     _second
	clr     b
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8020,x0,a
_second
	clr     b
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8018,x0,a
	move    a1,x:(r0)+
	clr     a               x:Acmod,b
	tst     b
	bne     _third
	clr     b
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8020,x0,a
_third
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8018,x0,a
	move    a1,x:(r0)+
	clr     a
	move    a1,x:(r0)+
	move    #>Result,r0
	move    x:Error,a
	move    #$608,b
	rts
PackSyncAndBsi
	move    x:OutputBuffer,r2
	movec   x:OutputModifier,m2
	move    #$10,b
	move    #$0,x1
	move    #$B77,x0		; the sync word
	move    x0,x:>Syncword
	move    #>$0,x0
	move    x0,x:Crc1Field
	move    #>Syncword,r1
	move    #$10,n0
	jsr     PackFieldX
	move    #Crc1Field,r1
	move    #$10,n0
	jsr     PackFieldX
	move    #Fscod,r1
	move    #$2,n0
	jsr     PackFieldX
	move    #Frmsizecod,r1
	move    #$6,n0
	jsr     PackFieldX
	move    #$4,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$5,n0
	jsr     PackFieldX
	move    #$0,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$3,n0
	jsr     PackFieldX
	move    #Acmod,r1
	move    #$3,n0
	jsr     PackFieldX
	move    x:Acmod,a
	cmp     #$1,a
	beq     _surmixlev
	and     #$1,a
	beq     _surmixlev
	move    #$0,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$2,n0
	jsr     PackFieldX
_surmixlev
	move    x:Acmod,a
	and     #$4,a
	beq     _dsurmod
	move    #$0,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$2,n0
	jsr     PackFieldX
_dsurmod
	move    x:Acmod,a
	cmp     #$2,a
	bne     _lfeon
	move    #Dsurmod,r1
	move    #$2,n0
	jsr     PackFieldX
_lfeon
	move    #Lfeon,r1
	move    #$1,n0
	jsr     PackFieldX
	move    #Dialnorm,r1
	move    #$5,n0
	jsr     PackFieldX
	move    #Compre,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:Compre,a
	tst     a
	beq     _flags
	move    #Compr,r1
	move    #$8,n0
	jsr     PackFieldX
_flags
	move    #$0,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	move    #$0,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	move    #$0,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	move    #$1,a0
	move    a0,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	clr     a
	move    a,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	clr     a
	move    a,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	clr     a
	move    a0,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x1,x:PackWord
	move    b,x:PackRoom
	move    r2,x:PackPtr
	movec   #$FFFF,m2
	rts
QuantizeAll
	clr     a
	move    a,x:>Count3
	move    a,x:>Count5
	move    a,x:>Count11
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfe
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),n0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Mantissas,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:BapPtr,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    r6,x:Channel
	jsr     QuantizeMantissas
	move    x:Channel,r6
	move    (r6)+
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _flush3
	move    #$7,n0
	move    #LfeMantissas,r0
	move    #LfeBap,r5
	jsr     QuantizeMantissas
_flush3
	move    x:>Count3,b
	tst     b
	beq     _flush5
	move    #>Pending3,r2
	move    #Group3,r6
	move    r2,a
	add     b,a             #$1,x0
	sub     #$3,b
	neg     b               a,r0
	dor     b1,_group3
	move    x0,x:(r0)+
_group3
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>Slot3,r6
	asl     #18,a,a
	move    a0,x:(r6)
_flush5
	move    x:>Count5,b
	tst     b
	beq     _flush11
	move    #>Pending5,r2
	move    #Group5,r6
	move    r2,a
	add     b,a             #$2,x0
	sub     #$3,b
	neg     b               a,r0
	dor     b1,_group5
	move    x0,x:(r0)+
_group5
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>Slot5,r6
	asl     #16,a,a
	move    a0,x:(r6)
_flush11
	move    x:>Count11,b
	tst     b
	beq     _done
	move    #>Pending11,r2
	move    #Group11,r6
	move    r2,a
	add     b,a             #$5,x0
	sub     #$2,b
	neg     b               a,r0
	dor     b1,_group11
	move    x0,x:(r0)+
_group11
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>Slot11,r6
	asl     #16,a,a
	move    a0,x:(r6)
_done
	rts
PackAudioBlock
	move    x:PackPtr,r2
	movec   x:OutputModifier,m2
	move    x:PackRoom,b
	move    x:PackWord,x1
	move    #Blksw,r1
	move    x:Nfchans,n1
	move    #$1,n0
	jsr     PackFieldsX
	move    #Dithflag,r1
	move    x:Nfchans,n1
	move    #$1,n0
	jsr     PackFieldsX
	move    #Dynrnge,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:Dynrnge,a
	tst     a
	beq     _cplstre
	move    #Dynrng,r1
	move    #$8,n0
	jsr     PackFieldX
_cplstre
	clr     a
	move    a,x:>Field
	move    #Cplstre,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:-(r1),a
	tst     a
	beq     _rematrix
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
_rematrix
	move    x:Acmod,a
	cmp     #>$2,a
	bne     _expstr
	move    #$10,x0
	move    x0,x:>Field
	move    x:Block,a
	tst     a
	bne     _rematflg
	move    #>Field,r1
	move    #$5,n0
	jsr     PackFieldX
	bra     _expstr
_rematflg
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
_expstr
	move    #Chexpstr,r1
	move    x:Nfchans,n1
	move    #$2,n0
	jsr     PackFieldsX
	move    x:Lfeon,a
	tst     a
	beq     _chbwcod
	move    #Lfeexpstr,r1
	move    #$1,n0
	jsr     PackFieldX
_chbwcod
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_exponents
	move    #Chexpstr,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),a
	tst     a
	beq     _nextChbwcod
	move    #Chbwcod,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    #$6,n0
	jsr     PackFieldX
_nextChbwcod
	move    (r6)+
_exponents
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfeExps
	move    #Chexpstr,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),a
	tst     a
	beq     _nextExps
	move    r6,x0
	move    #$1F,y0
	mpy     y0,x0,a         #>ExpGroups,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #$4,n0
	jsr     PackFieldY
	move    #Ngrps,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),n1
	move    #$7,n0
	jsr     PackFieldsY
	move    #Gainrng,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    #$2,n0
	jsr     PackFieldX
_nextExps
	move    (r6)+
_lfeExps
	move    x:Lfeon,a
	tst     a
	beq     _baie
	move    x:Lfeexpstr,a
	tst     a
	beq     _baie
	move    #>LfeExpGroups,r1
	move    #$4,n0
	jsr     PackFieldY
	move    #$2,n1
	move    #$7,n0
	jsr     PackFieldsY
_baie
	move    #Baie,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:-(r1),a
	tst     a
	beq     _snroffste
	move    #$2,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$2,n0
	jsr     PackFieldX
	move    #$1,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$2,n0
	jsr     PackFieldX
	move    #$1,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$2,n0
	jsr     PackFieldX
	move    #$2,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$2,n0
	jsr     PackFieldX
	move    #$7,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$3,n0
	jsr     PackFieldX
_snroffste
	move    #Snroffste,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:-(r1),a
	tst     a
	beq     _deltbaie
	move    #Csnroffst,r1
	move    #$6,n0
	jsr     PackFieldX
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfeSnr
	move    #Fsnroffst,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    #$4,n0
	jsr     PackFieldX
	move    #$4,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$3,n0
	jsr     PackFieldX
	move    (r6)+
_lfeSnr
	move    x:Lfeon,a
	tst     a
	beq     _deltbaie
	move    #LfeFsnroffst,r1
	move    #$4,n0
	jsr     PackFieldX
	move    #$4,a
	move    a,x:>Field
	move    #>Field,r1
	move    #$3,n0
	jsr     PackFieldX
_deltbaie
	clr     a               #>Field,r1
	move    a,x:(r1)
	move    #$1,n0
	jsr     PackFieldX
	bra     _skip
_skip
	move    x:Block,a
	cmp     #$3,a
	bne     _skiple
	move    r2,a
	move    x:OutputBuffer,x0
	sub     x0,a            #$10,y0
	move    a,y1
	move    b,a
	neg     a               #$10,x0
	add     x0,a
	move    a,x0
	mpy     y1,y0,a         x:FrameBits,y1
	asl     #23,a,a
	add     x0,a
	add     y1,a            x:Skipl,x0
	tfr     x0,a            a,y1
	asl     #3,a,a
	move    x:Crc1Bits,a        a,y0
	sub     y0,a            x:MantissaBits,x0
	sub     x0,a
	sub     y1,a
	tst     a
	ble     _skiple
	add     #$7,a
	move    x:Skipl,x0
	asr     #3,a,a
	tfr     x0,a            a,x0
	add     x0,a
	move    a,x:Skipl
	cmp     #$1FF,a
	ble     _grow
	rts
_grow
	move    x:SideBits_MAYBE,a
	tfr     x0,a            a,x0
	asl     #3,a,a
	tfr     x0,a            a,x0
	add     x0,a
	move    a,x:SideBits_MAYBE
	move    #BlockBits+4,r0
	move    x:(r0),a
	sub     x0,a
	move    a,x:(r0)
_skiple
	move    #Skiple,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:-(r1),a
	tst     a
	beq     _done
	move    #Skipl,r1
	move    #$9,n0
	jsr     PackFieldX
	move    x:SideBytes_MAYBE,a
	tst     a
	ble     _noSide
	move    #$1,x0
	move    x0,x:SkipCount
	clr     a               #>Field,r1
	move    a,x:(r1)
	move    #$1,n0
	jsr     PackFieldX
	move    #$0,x0
	move    x0,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	move    x:SkipCount,a
	add     #$1,a
	move    a,x:SkipCount
	move    x:Block,a
	cmp     #$3,a
	bne     _fill
	move    #$0,x0
	move    x0,x:>Field
	move    b,a
	cmp     #$10,a
	beq     _crc1Words
	move    x:SkipCount,x0
	add     x0,a
	move    b,x0
	move    a,x:SkipCount
	move    #>Field,r1
	move    x0,n0
	jsr     PackFieldX
_crc1Words
	move    r2,a
	move    a,x:Crc1Ptr_MAYBE
	move    #>Field,r1
	move    #$10,n0
	jsr     PackFieldX
	move    #>Field,r1
	move    #$10,n0
	jsr     PackFieldX
	move    x:SkipCount,a
	add     #$20,a
	move    a,x:SkipCount
_fill
	move    #$0,x0
	move    x0,x:>Field
	move    x:SideBytes_MAYBE,a
	asl     #3,a,a
	move    x:SkipCount,x0
	sub     x0,a
	asr     #3,a,a
	dor     a1,_rest
	move    #>Field,r1
	move    #$8,n0
	jsr     PackFieldX
	move    x:SkipCount,a
	add     #$8,a
	move    a,x:SkipCount
_rest
	move    x:SideBytes_MAYBE,a
	asl     #3,a,a
	move    x:SkipCount,x0
	sub     x0,a
	move    #>Field,r1
	move    a1,n0
	jsr     PackFieldX
	move    x:Skipl,a
	move    x:SideBytes_MAYBE,x0
	sub     x0,a
	bra     _pad
_noSide
	move    x:Skipl,a
	tst     a               #$0,a
	ble     _pad
	move    #$0,x0
	move    x0,x:>Field
	move    #>Field,r1
	move    #$8,n0
	jsr     PackFieldX
	move    x:Skipl,a
	sub     #$1,a
_pad
	tst     a
	beq     _done
	dor     a1,_done
	clr     a
	move    a,x:>Zero
	move    #>Zero,r1
	move    #$8,n0
	jsr     PackRawField
	nop
_done
	move    x1,x:PackWord
	move    b,x:PackRoom
	move    r2,x:PackPtr
	movec   #$FFFF,m2
	rts
PackAllMantissas
	move    #$1,n1
	move    n1,x:>Count3
	move    n1,x:>Count5
	move    n1,x:>Count11
	move    #$0,r6
	move    x:Nfchans,x0
	dor     x0,_lfe
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),n0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #Mantissas,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:BapPtr,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    r6,x:Channel
	jsr     PackMantissas
	move    x:Channel,r6
	move    (r6)+
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _done
	move    #$7,n0
	move    #LfeMantissas,r0
	move    #LfeBap,r5
	jsr     PackMantissas
_done
	rts
PackFrameEnd
	move    x:PackPtr,r2
	movec   x:OutputModifier,m2
	move    x:PackRoom,b
	move    x:PackWord,x1
	move    #$0,x0
	move    x0,x:>Field
_aux
	move    x:AuxBits_MAYBE,a
	cmp     #$10,a
	blt     _auxRest
	sub     #$10,a
	move    a1,x:AuxBits_MAYBE
	move    #>Field,r1
	move    #$10,n0
	jsr     PackFieldX
	bra     _aux
_auxRest
	tst     a
	beq     _crc2
	move    #>Field,r1
	move    a1,n0
	jsr     PackFieldX
_crc2
	clr     a
	move    a,x:>Bit
	move    a,x:>Field
	move    #>Field,r1
	move    #$1,n0
	jsr     PackFieldX
	move    #>Bit,r1
	move    #$1,n0
	jsr     PackFieldX
	move    #>Field,r1
	move    #$10,n0
	jsr     PackFieldX
	move    x1,x:PackWord
	move    b,x:PackRoom
	move    r2,x:PackPtr
	movec   #$FFFF,m2
	move    x:PackPtr,a
	move    x:OutputBuffer,x0
	sub     x0,a
	move    a,x0
	move    #$10,x1
	mpy     x1,x0,a
	asl     #23,a,a
	move    x:FrameBits,x0
	add     x0,a
	move    a,x:FrameBits
	rts
UpdateFrameCrc
	move    x:Block,a
	cmp     #$0,a
	bne     _block1
	move    x:OutputBuffer,r0
	move    (r0)+
	movec   x:OutputModifier,m0
	move    x:BlockWords,a
	sub     #$1,a
	clr     b               a,n0
	jsr     UpdateCrc
	move    b1,x:Crc
	movec   #$FFFF,m0
	bra     _done
_block1
	cmp     #$1,a
	beq     _middle
	cmp     #$2,a
	bne     _block3
_middle
	move    x:OutputBuffer,r0
	movec   x:OutputModifier,m0
	clr     b               x:BlockWords,n0
	move    x:Crc,b1
	jsr     UpdateCrc
	move    b1,x:Crc
	movec   #$FFFF,m0
	bra     _done
_block3
	cmp     #$3,a
	bne     _block4
	move    x:Crc1Ptr_MAYBE,a
	move    x:OutputBuffer,x0
	sub     x0,a
	add     #$1,a
	move    a,n0
	move    x0,r0
	movec   x:OutputModifier,m0
	move    x:Crc,b1
	jsr     UpdateCrc
	lsl     #8,b
	move    x:Crc1Ptr_MAYBE,r1
	move    b1,x:(r1)
	asr     #8,b,b
	move    x:FrameBits,x0
	move    #$80000,x1
	mpy     x1,x0,a
	move    x:Crc1Words,x0
	tfr     x0,a            a,x0
	sub     x0,a
	move    n0,x0
	sub     x0,a
	move    x0,n2
	move    a,n0
	move    x:Crc1Ptr_MAYBE,a
	add     #$1,a
	move    a,r0
	jsr     UpdateCrcBackward
	move    x:Crc1Ptr_MAYBE,a
	add     #$1,a
	move    a,r0
	lsl     #8,b
	move    b1,x:(r0)
	asr     #8,b,b
	move    x:PackPtr,a
	move    x:OutputBuffer,x0
	sub     x0,a
	move    n2,x0
	sub     x0,a
	move    n0,x0
	sub     x0,a
	move    a,n0
	move    x:OutputBuffer,a
	add     x0,a
	move    n2,x0
	add     x0,a
	move    a,r0
	clr     b
	jsr     UpdateCrc
	move    b1,x:Crc
	movec   #$FFFF,m0
	bra     _done
_block4
	cmp     #$4,a
	bne     _block5
	movec   x:OutputModifier,m0
	move    x:OutputBuffer,r0
	move    x:BlockWords,n0
	move    x:Crc,b
	jsr     UpdateCrc
	move    b1,x:Crc
	movec   #$FFFF,m0
	bra     _done
_block5
	cmp     #$5,a
	bne     _done
	movec   x:OutputModifier,m0
	move    x:OutputBuffer,r0
	move    x:BlockWords,n0
	move    x:Crc,b
	jsr     UpdateCrc
	move    x:PackPtr,a
	sub     #$1,a
	move    a,r0
	lsl     #8,b
	move    b1,x:(r0)
	asr     #8,b,b
	movec   #$FFFF,m0
_done
	rts
LoadMantissas
	move    #$12,a
	move    #$1,b
	move    #$390,n0
	move    #$0,n1
	move    #Mantissas,r0
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
SendBlock
	move    a1,x:SavedBlock
	move    x0,x:SavedWords
	move    r0,x:SavedOutput
	tst     a
	bne     _offset
	move    #$C,a
	move    #$5DA,n0
	move    #$0,n1
	jsr     >Loader
	tst     a
_padFailed
	bne     _padFailed
	move    x:SavedBlock,a
	move    x:SavedOutput,r0
	move    x:SavedWords,x0
_offset
	tst     a               #$5DA,x1
	bne     _send
	move    x1,x:OutputOffset
_send
	move    x0,n0
	move    x:OutputOffset,a
	add     x0,a            a1,n1
	move    a1,x:OutputOffset
	move    #$9,a
	move    #$2,b
	jsr     >Loader
	tst     a
_sendFailed
	bne     _sendFailed
	move    x:SavedBlock,a
	cmp     #$5,a
	bne     _save
	move    #$C,a
	move    #$122,n0
	move    #$ADE,n1
	jsr     >Loader
_save
	move    #$16,a
	move    #$2,b
	move    #$0,n1
	move    #>$80,n0
	move    #Block,r0
	jsr     >Loader
	tst     a
_saveFailed
	bne     _saveFailed
	rts
AllocFrame
	move    #$16,a
	move    #>$0,b
	move    #>$80,n0
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
