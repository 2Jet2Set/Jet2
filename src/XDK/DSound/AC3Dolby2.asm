; Program 2, the AC-3 encoder's first pass. For each coded channel of the block it reads the input, runs the
; DC and bandwidth filters, detects transients (which pick the two short transforms over the long one), windows
; the block with the previous one and transforms it (pre-twiddle, FFT, post-twiddle), then extracts the
; exponents and chooses their strategy. The coefficients and exponents go to the scratch memory for the next
; passes.

	include	'AC3Encoder.inc'

Coefs	equ	$180
LfeCoefs	equ	$235
LowpassOn	equ	$23D
LfeLowpassOn	equ	$23E
DcFilterOn	equ	$23F
Bandwidth	equ	$240
Exps	equ	$241
LfeExps	equ	$2F6
Samples	equ	$2FD
Spectrum	equ	$3FD
SpectrumEnd	equ	$4FC
DcState	equ	$4FD
LfeState	equ	$509
LfeHistory	equ	$519
BandwidthState	equ	$521
BandwidthHistory	equ	$55D
TransientState	equ	$57B
PrevBlksw	equ	$5A3
PrevPeak	equ	$5A8
Segments	equ	$5AE
PrevEnergy	equ	$608
PrevAttack	equ	$60D
Overlap	equ	$612
Initialised	equ	$912
InputIndex	equ	$913
Peak	equ	$914
Energy	equ	$91A
Attack	equ	$926
ShortBlocks	equ	$92B
Descriptor	equ	$92C
DsurmodWord	equ	$941
ChannelOrder_MAYBE	equ	$947
Inputs	equ	$94D
InModifiers	equ	$953
InSteps	equ	$959
BlockArg	equ	$95F
CodedChannel	equ	$960
CodedCount	equ	$961
ConfigPtr	equ	$962
SavedChannel	equ	$963

	org	p:$300
	dc	$D01B40		; a program
	dc	$000844		; its length in words
	dc	$020150		; program 2
	dc	$72E809		; makes the words sum to zero
AnalysisPass
	move    x0,x:BlockArg
	move    r0,x:ConfigPtr
	tst     b
	beq     _restore
	bsr     InitEncoder
	bsr     AllocState
	bsr     AllocSpectra
	bra     _setup
_restore
	bsr     LoadState
	bsr     LoadFrame
_setup
	bsr     BuildDescriptor
	move    x:ConfigPtr,r2
	move    #ChannelCounts,r0
	move    x:(r2+CfgAcmod),n0
	move    #$0,x0
	move    x0,x:CodedChannel
	move    y:(r0+n0),a
	move    x:(r2+CfgLfeon),b
	tst     b
	beq     _count
	add     #$1,a
_count
	move    a1,x:CodedCount
_channel
	move    x:CodedChannel,x0
	bsr     ReadChannel
	bsr     RunEncoder
	move    x:CodedChannel,x0
	bsr     SaveChannel
	move    x:CodedChannel,a
	add     #$1,a
	move    x:CodedCount,x0
	move    a1,x:CodedChannel
	cmp     x0,a
	blt     _channel
	bsr     SaveState
	rts
RunEncoder
	move    x:CodedChannel,a
	move    x:BlockArg,x0
	insert  #$8020,x0,a
	move    a1,x:Descriptor+17
	move    x:CodedChannel,a
	tst     a
	bne     _call
	move    x:ConfigPtr,r2
	move    #Inputs,r0
	move    #$80,x0
	dor     #$6,_fields
	move    x0,x:(r0)+
_fields
	move    x:(r2+CfgAcmod),a
	move    x:(r2+CfgLfeon),x0
	insert  #$101B,x0,a
	move    a1,x:Descriptor+4
	clr     a               #$12,x0
	insert  #$5021,x0,a
	move    a1,x:Descriptor+8
	move    x:(r2+CfgBandwidth),a
	move    x:(r2+CfgDcFilter),x0
	insert  #$1021,x0,a
	move    x:(r2+CfgLfeLowpass),x0
	insert  #$1022,x0,a
	move    x:(r2+CfgLowpass),x0
	insert  #$1023,x0,a
	move    a1,x:Descriptor+9
	clr     a
	move    x:(r2+CfgDsurmod),x0
	insert  #$201A,x0,a
	move    a1,x:DsurmodWord
	move    x:(r2+CfgDialnorm),x0
	move    x0,x:DsurmodWord+1
	clr     a
	move    x:(r2+CfgCompre),x0
	insert  #$1018,x0,a
	move    x:(r2+CfgDynrnge),x0
	insert  #$1019,x0,a
	move    a1,x:Descriptor+18
	move    x:(r2+CfgCompr),x0
	move    x0,x:Descriptor+20
	move    x:(r2+CfgDynrng),x0
	move    x0,x:Descriptor+19
_call
	clr     a               #Descriptor,r0
	move    #$10,b
	bsr     EncodeBlock
	move    #>$0,x0
	cmp     x0,a
_hang
	bgt     _hang
	rts
InitEncoder
	clr     b               #$0,r0
	bsr     EncodeBlock
	rts
BuildDescriptor
	move    #$15,x0
	move    x0,x:Descriptor
	move    #Inputs,x0
	move    x0,x:Descriptor+1
	move    #InSteps,x0
	move    x0,x:Descriptor+2
	move    #InModifiers,x0
	move    x0,x:Descriptor+3
	move    #$FFFF,x0
	move    x0,x:Descriptor+7
	move    #DsurmodWord,x0
	move    x0,x:Descriptor+10
	move    #$0,x0
	move    x0,x:Descriptor+5
	move    x0,x:Descriptor+6
	move    x0,x:Descriptor+11
	move    x0,x:Descriptor+12
	move    x0,x:Descriptor+13
	move    x0,x:Descriptor+14
	move    x0,x:Descriptor+15
	move    x0,x:Descriptor+16
	move    #ChannelOrder_MAYBE,r0
	move    #>$0,x0
	move    x0,x:(r0)+
	move    #$2,x0
	move    x0,x:(r0)+
	move    #$3,x0
	move    x0,x:(r0)+
	move    #$4,x0
	move    x0,x:(r0)+
	move    #$1,x0
	move    x0,x:(r0)+
	move    #$5,x0
	move    x0,x:(r0)+
	move    #InSteps,r0
	move    #$1,x0
	dor     #$6,_modifiers
	move    x0,x:(r0)+
_modifiers
	move    #InModifiers,r0
	move    #$FFFF,x0
	dor     #$6,_done
	move    x0,x:(r0)+
_done
	rts
ReadChannel
	move    x:ConfigPtr,r2
	move    #$3,x1
	move    x:(r2+CfgAcmod),y0
	mpy     x1,y0,a
	move    #ChannelMap,r2
	move    a0,a
	add     x0,a
	move    #>$80,r0
	move    a1,n2
	move    #$100,n0
	move    #$7,a
	move    y:(r2+n2),n1
	jsr     Loader
	tst     a
_hang
	bne     _hang
	rts
Fft
	move    n0,a0
	dec     a
	movec   a0,m0
	movec   m0,m1
	movec   m0,m4
	movec   m0,m5
	ori     #$4,mr
	move    n0,a
	asr     a
	move    a1,n0
	move    r0,r4
	lua     (r0)+n0,r1
	move    r1,r5
	move    y:(r0),b
	move    y:(r1),y1
	add     y1,b            y:(r0),a
	dor     n0,_second
	rnd     b               x:(r1)+,x1
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	add     x1,b            x:(r0)+,a       a,y:(r5)
	rnd     b               y:(r1),y1
	subl    b,a
	move    b,x:(r4)+       y:(r0),b
	add     y1,b            a,x:(r5)+       y:(r0),a
_second
	move    n0,a
	asr     a               r1,r0
	move    a1,n0
	move    r0,r4
	lua     (r0)+n0,r1
	move    r1,r5
	move    y:(r0),b
	move    y:(r1),y1
	add     y1,b            y:(r0),a
	dor     n0,_third
	rnd     b               x:(r1)+,x1
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	add     x1,b            x:(r0)+,a       a,y:(r5)
	rnd     b               y:(r1),y1
	subl    b,a
	move    b,x:(r4)+       y:(r0),b
	add     y1,b            a,x:(r5)+       y:(r0),a
_third
	move    r1,r0
	move    r0,r4
	lua     (r0)+n0,r1
	move    r1,r5
	move    y:(r0),b
	move    x:(r1),x1
	sub     x1,b            y:(r0),a
	dor     n0,_stages
	rnd     b               y:(r1)+,y1
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	add     y1,b            x:(r0)+,a       a,y:(r5)
	rnd     b               x:(r1),x1
	subl    b,a
	move    b,x:(r4)+       y:(r0),b
	sub     x1,b            a,x:(r5)+       y:(r0),a
_stages
	move    n0,a
	asr     a               #$2,n2
	move    r1,r0
	move    a1,n1
_stage
	move    r0,r1
	move    n1,r2
	move    r0,r4
	move    #FftTwiddles,r6
	move    (r1)+n1
	move    r1,r5
	lua     (r2)+,n0
	move    n0,n4
	move    n0,n5
	move    (r2)-
	move    y:(r0),b
	move    x:(r1),x1       y:(r6)+,y0
	move    y:(r6)+,x0
	mac     -x1,x0,b        y:(r1)+,y1
	macr    -y1,y0,b        y:(r0),a
	dor     n2,_nextStage
	dor     r2,_groups
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,y0,b        x:(r1),x1
	macr    x0,y1,b         x:(r0)+,a       a,y:(r5)
	subl    b,a             b,x:(r4)+       y:(r0),b
	mac     -x1,x0,b        y:(r1)+,y1
	macr    -y1,y0,b        a,x:(r5)+       y:(r0),a
_groups
	move    (r1)+n1
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,y0,b        x:(r0)+n0,a     a,y:(r5)
	macr    x0,y1,b         x:(r1),x1
	subl    b,a             b,x:(r4)+n4     y:(r0),b
	mac     x1,y0,b         y:(r1)+,y1
	macr    -x0,y1,b        a,x:(r5)+n5     y:(r0),a
	dor     r2,_lastGroup
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,x0,b        x:(r1),x1
	macr    -y1,y0,b        x:(r0)+,a       a,y:(r5)
	subl    b,a             b,x:(r4)+       y:(r0),b
	mac     x1,y0,b         y:(r1)+,y1
	macr    -x0,y1,b        a,x:(r5)+       y:(r0),a
_lastGroup
	move    (r1)+n1
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,x0,b        x:(r0)+n0,a     a,y:(r5)
	macr    -y1,y0,b        x:(r1),x1       y:(r6)+,y0
	move    y:(r6)+,x0
	subl    b,a             b,x:(r4)+n4     y:(r0),b
	mac     -x1,x0,b        y:(r1)+,y1
	macr    -y1,y0,b        a,x:(r5)+n5     y:(r0),a
_nextStage
	move    n1,b
	asr     b               n2,a
	asl     a
	move    b1,n1
	move    a1,n2
	brclr   #0,b1,_stage
	move    #$2,n0
	move    r0,r4
	move    n0,n4
	move    n2,r2
	move    #FftTwiddles,r6
	lua     (r0)+,r1
	move    n0,n1
	move    r1,r5
	move    n0,n5
	move    (r2)-
	move    y:(r0),b
	move    x:(r1),x1       y:(r6)+,y0
	move    y:(r6)+,x0
	mac     -x1,x0,b        y:(r1)+n1,y1
	macr    -y1,y0,b        y:(r0),a
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	mac     -x1,y0,b        x:(r0)+n0,a     a,y:(r5)
	macr    x0,y1,b         x:(r1),x1
	subl    b,a             b,x:(r4)+n4     y:(r0),b
	dor     r2,_lastPair
	mac     x1,y0,b         y:(r1)+n1,y1
	macr    -x0,y1,b        a,x:(r5)+n5     y:(r0),a
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	mac     -x1,x0,b        x:(r0)+n0,a     a,y:(r5)
	macr    -y1,y0,b        x:(r1),x1       y:(r6)+,y0
	move    y:(r6)+,x0
	subl    b,a             b,x:(r4)+n4     y:(r0),b
	mac     -x1,x0,b        y:(r1)+n1,y1
	macr    -y1,y0,b        a,x:(r5)+n5     y:(r0),a
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	mac     -x1,y0,b        x:(r0)+n0,a     a,y:(r5)
	macr    x0,y1,b         x:(r1),x1
	subl    b,a             b,x:(r4)+n4     y:(r0),b
_lastPair
	mac     x1,y0,b         y:(r1)+n1,y1
	macr    -x0,y1,b        a,x:(r5)+n5     y:(r0),a
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	mac     -x1,x0,b        x:(r0)+n0,a     a,y:(r5)
	macr    -y1,y0,b
	movec   #$FFFF,m0
	subl    b,a             b,x:(r4)+n4
	movec   m0,m1
	move    a,x:(r5)+n5
	movec   m0,m4
	movec   m0,m5
	andi    #$F3,mr
	rts
FilterCascade
	move    #$FFFFFE,n1
	move    #$FFFFFC,n5
	move    r4,r6
	dor     n2,_done
	move    x:(r1)+,x0      y:(r5)+,y0
	dor     n6,_last
	mpy     -y0,x0,a        x:(r1),x1
	mac     -y0,x0,a        x0,x:(r1)+      y:(r5)+,y0
	mac     -x1,y0,a        x:(r0)+n0,x0    y:(r5)+,y0
	mac     y0,x0,a         x:(r1),x1       y:(r5)+,y0
	mac     x1,y0,a         x0,x:(r1)+
	mac     x1,y0,a         x:(r1),x0       y:(r5)+n5,y0
	macr    y0,x0,a         x1,x:(r1)+n1
	move    a,x0            y:(r5)+,y0
	move    x0,x:(r4)+n4
_last
	mpy     -y0,x0,a        x:(r1),x1
	mac     -y0,x0,a        x0,x:(r1)+      y:(r5)+,y0
	mac     -x1,y0,a        x:(r0)+n0,x0    y:(r5)+,y0
	mac     y0,x0,a         x:(r1),x1       y:(r5)+,y0
	mac     x1,y0,a         x0,x:(r1)+
	mac     x1,y0,a         x:(r1),x0       y:(r5)+,y0
	macr    y0,x0,a         x1,x:(r1)+
	move    a,x:(r4)+n4
	move    a,x:(r1-4)
	move    r6,r4
	move    r4,r0
	move    n4,n0
	movec   m4,m0
_done
	rts
FilterCascadeWide
	move    #$FFFFFE,n1
	move    #$FFFFFC,n5
	move    r4,r6
	dor     n2,_done
	move    x:(r2)+,b
	move    x:(r2)-,b0
	move    x:(r1)+,x0      y:(r5)+,y0
	dor     n6,_last
	mpy     -y0,x0,a        x:(r1),x1
	mac     -y0,x0,a        x0,x:(r1)+      y:(r5)+,y0
	mac     -x1,y0,a        x:(r0)+n0,x0    y:(r5)+,y0
	mac     y0,x0,a         x:(r1),x1       y:(r5)+,y0
	mac     x1,y0,a         x0,x:(r1)+
	mac     x1,y0,a         x:(r1),x0       y:(r5)+n5,y0
	mac     y0,x0,a         x1,x:(r1)+n1
	add     b,a
	tfr     a,b             a,x0            y:(r5)+,y0
	sub     x0,b            x0,x:(r4)+n4
_last
	mpy     -y0,x0,a        x:(r1),x1
	mac     -y0,x0,a        x0,x:(r1)+      y:(r5)+,y0
	mac     -x1,y0,a        x:(r0)+n0,x0    y:(r5)+,y0
	mac     y0,x0,a         x:(r1),x1       y:(r5)+,y0
	mac     x1,y0,a         x0,x:(r1)+
	mac     x1,y0,a         x:(r1),x0       y:(r5)+,y0
	mac     y0,x0,a         x1,x:(r1)+
	add     b,a
	tfr     a,b             a,x0
	sub     x0,b            x0,x:(r4)+n4
	move    x0,x:(r1-4)
	move    b1,x:(r2)+
	move    b0,x:(r2)+
	move    r6,r4
	move    r4,r0
	move    n4,n0
	movec   m4,m0
_done
	rts
DcFilter
	move    x:(r0)+n0,x0
	mpy     x1,x0,a
	sub     b,a             x:(r0)+n0,x0
	rnd     a
	dor     n6,_last
	mpy     x1,x0,a         a,x:(r4)+n4     a,y0
	mac     y1,y0,b         x:(r0)+n0,x0
	sub     b,a
	rnd     a
_last
	move    a,x:(r4)        a,y0
	mac     y1,y0,b
	rts
ScaleInput
	clr     a               x:(r0)+n0,y0
	mpyr    x1,y0,a
	dor     n6,_last
	move    x:(r0)+n0,y0
	mpyr    x1,y0,a         a,x:(r4)+n4
_last
	move    a,x:(r4)
	rts
WindowAndFold
	move    #$40,n1
	move    n1,n5
	move    (r1)+n1
	move    (r5)+n5
	lua     (r1)-,r2
	lua     (r5)-,r6
	dor     n1,_fold
	move    x:(r1)+,y0
	move    x:(r2)-,x0      y0,y:(r5)+
	move    x0,x:(r6)-
_fold
	move    #$FF,n0
	move    n0,n4
	move    (r1)-n1
	move    (r5)-n5
	lua     (r0)+n0,r2
	lua     (r4)+n4,r6
	move    #$2,n0
	move    #$FFFFFE,n2
	move    #$2,n4
	move    #$FFFFFE,n6
	move    x:(r0)+n0,x0    y:(r4)+n4,y0
	mpy     -y0,x0,a        x:(r2)+n2,x1    y:(r6)+n6,y1
	macr    y1,x1,a
	mpy     x0,y1,b         a,x:(r1)+
	macr    x1,y0,b         x:(r0)+n0,x0    y:(r4)+n4,y0
	dor     #$3F,_second
	mpy     -y0,x0,a        x:(r2)+n2,x1    y:(r6)+n6,y1
	macr    y1,x1,a         b,x:(r5)+
	mpy     x0,y1,b         a,x:(r1)+
	macr    x1,y0,b         x:(r0)+n0,x0    y:(r4)+n4,y0
_second
	move    b,x:(r5)+
	move    (r0)-n0
	move    (r4)-n4
	move    #$7F,n0
	move    n0,n2
	move    n0,n4
	move    n0,n6
	move    (r1)-n1
	move    (r5)-n5
	move    (r0)-n0
	move    (r2)+n2
	move    (r4)-n4
	move    (r6)+n6
	move    #$2,n0
	move    #$FFFFFE,n2
	move    #$2,n4
	move    #$FFFFFE,n6
	move    x:(r0)+n0,x0    y:(r4)+n4,y0
	mpy     -y0,x0,a        x:(r2)+n2,x1    y:(r6)+n6,y1
	macr    y1,x1,a
	mpy     x0,y1,b         a,x:-(r1)
	macr    x1,y0,b         x:(r0)+n0,x0    y:(r4)+n4,y0
	dor     #$3F,_done
	mpy     -y0,x0,a        x:(r2)+n2,x1    y:(r6)+n6,y1
	macr    y1,x1,a         b,y:-(r5)
	mpy     x0,y1,b         a,x:-(r1)
	macr    x1,y0,b         x:(r0)+n0,x0    y:(r4)+n4,y0
_done
	move    b,y:-(r5)
	rts
PreTwiddleLong
	move    x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r0)+,y0
	macr    x1,y0,b
	mpy     y1,y0,a         b,y:(r4)
	dor     n2,_last
	macr    -x1,x0,a        x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r0)+,y0
	macr    x1,y0,b         a,x:(r4)+
	mpy     y1,y0,a         b,y:(r4)
_last
	macr    -x1,x0,a
	move    a,x:(r4)+
	rts
PreTwiddleShort
	move    x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r1),y0
	macr    x1,y0,b
	mpy     y1,y0,a         y:(r0)+,y0
	macr    -x1,x0,a        x:(r1)+,x0
	mpy     x0,y1,b         b,y:(r4)
	macr    x1,y0,b         a,x:(r4)+
	mpy     y1,y0,a         b,y:(r5)
	dor     n2,_last
	macr    -x1,x0,a        x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r1),y0
	macr    x1,y0,b         a,x:(r5)+
	mpy     y1,y0,a         y:(r0)+,y0
	macr    -x1,x0,a        x:(r1)+,x0
	mpy     x0,y1,b         b,y:(r4)
	macr    x1,y0,b         a,x:(r4)+
	mpy     y1,y0,a         b,y:(r5)
_last
	macr    -x1,x0,a
	move    a,x:(r5)+
	rts
PostTwiddleLong
	move    x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x1,x0,b         y:(r0)+n0,y0
	macr    y1,y0,b
	mpy     x1,y0,a         b,x:(r5)+n5
	dor     n2,_last
	macr    -x0,y1,a        x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x1,x0,b         y:(r0)+n0,y0
	macr    y1,y0,b         a,x:(r4)+n4
	mpy     x1,y0,a         b,x:(r5)+n5
_last
	macr    -x0,y1,a
	move    a,x:(r4)+n4
	rts
PostTwiddleShort
	move    x:(r1),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x1,x0,b         y:(r1),y0
	macr    y1,y0,b         y:(r0),y0
	mpy     x1,y0,a         x:(r0)+n0,x0
	macr    -x0,y1,a        b,x:(r5)-
	mpy     y1,y0,b         y:(r1),y0
	macr    x1,x0,b         a,x:(r4)+
	mpy     x1,y0,a         x:(r1)+n1,x0
	macr    -x0,y1,a        b,x:(r5)+n5
	dor     n2,_last
	move    x:(r1),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x1,x0,b         y:(r1),y0
	macr    y1,y0,b         a,x:(r4)+n4     y:(r0),y0
	mpy     x1,y0,a         x:(r0)+n0,x0
	macr    -x0,y1,a        b,x:(r5)-
	mpy     y1,y0,b         y:(r1),y0
	macr    x1,x0,b         a,x:(r4)+
	mpy     x1,y0,a         x:(r1)+n1,x0
	macr    -x0,y1,a        b,x:(r5)+n5
_last
	move    a,x:(r4)+n4
	rts
ExtractExponents
	move    x:(r0)+,a
	dor     n1,_done
	clb     a,b
	neg     b
	tst     a               n5,x0
	teq     x0,b
	move    x:(r0)+,a
	move    b,x:(r1)+
_done
	move    (r0)-
	rts
LimitExponents
	move    #$1,y0
	move    n5,a
	cmp     y0,a            r1,r5
	beq     _cap
	move    r5,r4
	dor     n4,_grouped
	move    #$7FFFFF,a
	dor     n5,_maximum
	move    x:(r4)+,x0
	cmp     x0,a
	tgt     x0,a
_maximum
	move    a1,x:(r5)+n5
_grouped
	move    r1,r5
_cap
	move    n2,b
	tst     b               x:(r2),a
	bne     _offset
	move    #$F,x0
	cmp     x0,a
	tgt     x0,a
	move    a1,x:(r2)
_offset
	move    a1,x1
	dor     n4,_limit
	move    x:(r5),a
	sub     x1,a            a1,x1
	move    a1,x:(r5)+n5
_limit
	move    r1,r5
	tfr     y0,b            n4,y1
	move    #$2,x1
_up
	move    x:(r5),a
	cmp     x1,a            #$FFFFFE,x1
	bgt     _lower
	cmp     x1,a            #$2,x1
	blt     _back
	add     y0,b            (r5)+n5
	cmp     y1,b
	bgt     _restore
	blt     _up
_down
	move    x:(r5),a
	cmp     x1,a            #$FFFFFE,x1
	bgt     _lowerNext
	cmp     x1,a            #$2,x1
	blt     _back
	add     y0,b            (r5)+n5
	cmp     y1,b
	bgt     _restore
	blt     _up
	beq     _down
_back
	sub     y0,b            (r5)-n5
	beq     _first
	move    x:(r5),a
_lower
	sub     y0,a
	move    a1,x:(r5)+n5
	move    x:(r5),a
	add     y0,a            #$2,x1
	move    a1,x:(r5)-n5
	bra     _up
_lowerNext
	sub     y0,a            #$2,x1
	move    a1,x:(r5)
	bra     _down
_first
	move    n2,a
	tst     a               (r5)+n5
	beq     _raise
	move    x:(r2),a
	sub     y0,a
	move    a1,x:(r2)
	move    x:(r5),a
	add     y0,a
	move    a1,x:(r5)
_raise
	move    x:(r2),a
	sub     y0,a
	move    a1,x:(r2)
	move    x:(r5),a
	add     y0,a            #$2,x1
	add     y0,b            a1,x:(r5)
	bra     _up
_restore
	move    r1,r5
	move    x:(r2),x1
	dor     n4,_spread
	move    x:(r5),a
	add     x1,a
	move    a1,x1
	move    a1,x:(r5)+n5
_spread
	move    n5,a
	cmp     y0,a            r1,r5
	beq     _done
	move    r5,r4
	dor     n4,_done
	move    x:(r5)+n5,x0
	dor     n5,_copy
	move    x0,x:(r4)+
_copy
	nop
_done
	rts
NormalizeMantissas
	move    x:Channel,x0
	move    x:Nfchans,a
	cmp     x0,a
	beq     _lfe
	move    x0,r6
	move    #Coefs,r0
	move    #Exps,r1
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r2
	move    x:(r2),n1
	dor     n1,_full
	move    x:(r1)+,x0
	move    x:(r0),a
	asl     x0,a,a
	move    a1,x:(r0)+
_full
	bra     _done
_lfe
	move    x:Lfeon,a
	tst     a
	beq     _done
	move    #LfeCoefs,r0
	move    #LfeExps,r1
	move    #$7,n1
	dor     n1,_done
	move    x:(r1)+,x0
	move    x:(r0),a
	asl     x0,a,a
	move    a1,x:(r0)+
_done
	rts
; The encoder's entry: b 0 sets it up, b $10 encodes a block of the channel the descriptor at r0 names.
; It answers in a, b and r0.
EncodeBlock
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
	move    a,x:Initialised
	move    #$0,r0
	move    #>$0,a
	move    #$608,b		; the words of state the encoder needs
	rts
_block
	bsr     ReadParams
	bsr     >CheckParams
	move    x:Error,a
	tst     a
	bgt     _done
	bsr     >SetupFrame
	move    x:Error,a
	tst     a
	bgt     _done
	bsr     CopyInput
	bsr     LowpassInput
	bsr     MeasureBlock
	move    #$0,x0
	move    x0,x:ShortBlocks
	move    x:Channel,a
	move    x:Nfchans,x0
	cmp     x0,a
	beq     _transform
	bsr     ComputeGainrng
	bsr     DetectTransient
	move    b1,x:ShortBlocks
	bsr     SetBlksw
_transform
	bsr     WindowBlock
	bsr     PreTwiddle
	bsr     Transform
	bsr     PostTwiddle
	move    x:Channel,a
	tst     a
	bseq    SetBandwidth
	bsr     ChooseStrategies
	bsr     GetExponents
	bsr     CodeExponents
	bsr     >NormalizeMantissas
_done
	clr     a
	clr     b               a0,r0
	rts
ReadParams
	move    (r0)+
	move    x:(r0)+,x0
	move    x0,x:InputList
	move    x:(r0)+,x0
	move    x0,x:InputSteps
	move    x:(r0)+,x0
	move    x0,x:InputModifiers
	move    x:(r0)+,b
	extractu #$2024,b,a
	move    a0,x:Fscod
	extractu #$101B,b,a
	move    a0,x:Lfeon
	extractu #$3018,b,a
	move    a0,x:Acmod
	move    x:(r0)+,x0
	move    x0,x:OutputBuffer
	move    x:(r0)+,x0
	move    x0,x:OutputSize_MAYBE
	move    x:(r0)+,x0
	move    x0,x:OutputModifier
	move    x:(r0)+,b
	extractu #$6020,b,a
	move    a0,x:Frmsizecod
	move    x:(r0)+,b
	extractu #$1023,b,a
	move    a0,x:LowpassOn
	extractu #$1022,b,a
	move    a0,x:LfeLowpassOn
	extractu #$1021,b,a
	move    a0,x:DcFilterOn
	extractu #$4018,b,a
	move    a0,x:Bandwidth
	move    x:(r0)+,r1
	move    #$6,n0
	move    (r0)+n0
	move    x:(r1)+,b
	extractu #$201A,b,a
	move    a0,x:Dsurmod
	move    x:(r1)+,b
	and     #$1F,b
	move    b,x:Dialnorm
	move    x:(r0)+,b
	extractu #$8018,b,a
	move    a0,x:Channel
	extractu #$8020,b,a
	move    a0,x:Block
	move    x:(r0)+,b
	extractu #$1018,b,a
	move    a0,x:Compre
	extractu #$1019,b,a
	move    a0,x:Dynrnge
	move    x:(r0)+,b
	move    b,x:Dynrng
	move    x:(r0),b
	move    b,x:Compr
	rts
CheckParams
	move    #>$0,x0
	move    x0,x:Error
	move    x:Bandwidth,a
	move    #$9,x0
	cmp     x0,a
	tfr     x0,a            ifgt
	move    a1,x:Bandwidth
	move    x:Dialnorm,a
	move    #$1F,x0
	cmp     x0,a            #>$0,x1
	tfr     x0,a            ifgt
	cmp     x1,a
	tfr     x1,a            iflt
	move    a1,x:Dialnorm
	move    x:Acmod,a
	move    #$7,x0
	cmp     x0,a            #$6,x1
	beq     _valid
	cmp     x1,a            #$3,x0
	beq     _valid
	cmp     x0,a            #$2,x1
	beq     _valid
	cmp     x1,a            #$4,x0
	beq     _valid
	cmp     x0,a            #$5,x1
	beq     _valid
	cmp     x1,a            #$1,x0
	beq     _valid
	move    #$2,x0
	move    x0,x:Error
_valid
	move    a1,x:Acmod
	rts
SetupFrame		; marks the state set up
	move    x:Initialised,a
	move    #$20765,x0
	cmp     x0,a
	bne     _reset
	move    x:Block,a
	tst     a
	beq     _frame
	rts
_reset
	clr     a               #DcState,r0
	dor     #$6,_prevPeak
	move    a1,x:(r0)+
	move    a1,x:(r0)+
_prevPeak
	clr     a               #PrevPeak,r0
	dor     #$5,_transient
	move    a1,x:(r0)+
_transient
	clr     a               #TransientState,r0
	dor     #$28,_segments
	move    a1,x:(r0)+
_segments
	clr     a               #Segments,r0
	dor     #$5A,_energy
	move    a1,x:(r0)+
_energy
	clr     a               #PrevEnergy,r0
	dor     #$5,_attack
	move    a1,x:(r0)+
_attack
	clr     a               #PrevAttack,r0
	dor     #$5,_lfe
	move    a1,x:(r0)+
_lfe
	clr     a               #LfeState,r0
	dor     #$10,_lfeHistory
	move    a1,x:(r0)+
_lfeHistory
	clr     a               #LfeHistory,r0
	dor     #$8,_bandwidth
	move    a1,x:(r0)+
_bandwidth
	clr     a               #BandwidthState,r0
	dor     #$3C,_bandwidthHistory
	move    a1,x:(r0)+
_bandwidthHistory
	clr     a               #BandwidthHistory,r0
	dor     #$1E,_overlap
	move    a1,x:(r0)+
_overlap
	clr     a               #Overlap,r0
	dor     #$300,_mark
	move    a1,x:(r0)+
_mark
	move    #$20765,x0
	move    x0,x:Initialised
_frame
	move    #>$0,x0
	move    x0,x:Error
	move    #ChannelCounts,r1
	move    x:Acmod,n1
	move    x:Lfeon,x0
	move    y:(r1+n1),a
	add     x0,a            a1,x:Nfchans
	move    a1,x:Nchans
	clr     b               x:Nfchans,x0
	clr     a               #$5,b1
	cmp     x0,b            #$2,a1
	blt     _bad
	clr     b               x:Nchans,x0
	clr     a               #$6,b1
	cmp     x0,b            #$2,a1
	blt     _bad
	move    x:Frmsizecod,a
	lsr     a
	move    a1,x:BitrateIndex
	clr     b               x:Fscod,x0
	clr     a               #$3,b1
	cmp     x0,b            #$4,a1
	blt     _bad
	clr     b               x:BitrateIndex,x0
	clr     a               #$13,b1
	cmp     x0,b            #$3,a1
	blt     _bad
	move    x:Frmsizecod,a
	sub     #>$24,a
	move    a,n2
	move    x:Fscod,x0
	move    #$6,y0
	mpy     y0,x0,a         n2,x0
	asl     #23,a,a
	add     x0,a            #FrameSizes_MAYBE,x0
	add     x0,a
	move    a1,r1
	move    y:(r1),a
	asr     a               a,b
	asr     a               a1,x0
	asr     a
	add     x0,a            b,x:FrameWords
	move    a1,x1
	sub     x1,b            b,x0
	move    #$8,y0
	mpy     y0,x0,a         b1,y1
	mpy     x1,y0,b         a0,x:FrameBits
	move    x1,x:Crc1Words
	mpy     y1,y0,a         b0,x:Crc1Bits
	move    y1,x:RestWords
	move    a0,x:RestBits
	bra     _done
_bad
	move    a1,x:Error
_done
	rts
ComputeGainrng
	move    #Peak,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),a
	clb     a,b
	neg     b               #$1,x0
	sub     x0,b
	clr     b               iflt
	tst     a               #$3,x1
	teq     x1,b
	cmp     x1,b
	tgt     x1,b
	move    #Gainrng,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)
	rts
CopyInput
	move    x:Acmod,x0
	move    #$6,y0
	mpy     y0,x0,a         x:Channel,x0
	asl     #23,a,a
	add     x0,a            #ChannelMap,x0
	add     x0,a
	move    a1,r4
	move    x:InputModifiers,a
	move    y:(r4),x0
	add     x0,a
	move    a1,r1
	movec   x:(r1),m0
	move    x:InputList,a
	move    y:(r4),x0
	add     x0,a
	move    a1,r1
	move    x:InputSteps,a
	move    y:(r4),x0
	add     x0,a
	move    a1,r2
	move    #$100,x0
	move    x:(r2),y0
	mpy     y0,x0,a
	asr     a               #$0,x0
	move    a0,y0
	mpy     y0,x0,a         #$0,x0
	move    x:(r2),y0
	mac     y0,x0,a         #$0,x0
	asl     #23,a,a
	add     x0,a            x:(r1),x0
	add     x0,a
	move    a1,r0
	move    x:(r2),n0
	move    #Samples,r4
	move    #$1,n4
	move    #$FF,n6
	move    #$3FF7CF,x1
	move    x:DcFilterOn,a
	tst     a
	beq     _scale
	move    x:Channel,a
	asl     a               #DcState,x0
	add     x0,a
	move    a1,r1
	move    #$347,y1
	move    x:(r1)+,b
	move    x:(r1)-,b0
	jsr     DcFilter
	move    b1,x:(r1)+
	move    b0,x:(r1)
	bra     _done
_scale
	jsr     ScaleInput
_done
	movec   #$FFFF,m0
	rts
LowpassInput
	move    x:Channel,a
	move    x:Nfchans,x0
	cmp     x0,a
	beq     _lfe
	move    x:LowpassOn,a
	tst     a
	beq     _done
	move    #Samples,r0
	move    r0,r4
	move    #$1,n0
	move    n0,n4
	move    x:Channel,x0
	move    #$C,y0
	mpy     y0,x0,a         #BandwidthState,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    x:Channel,x0
	move    #$6,y0
	mpy     y0,x0,a         #BandwidthHistory,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r2
	move    x:Bandwidth,a
	sub     #>$7,a
	move    a,n2
	move    n2,x0
	move    #$F,y0
	mpy     y0,x0,a         #BandwidthFilters,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    #$3,n2
	move    #$FF,n6
	jsr     FilterCascade
	bra     _done
_lfe
	move    x:LfeLowpassOn,a
	tst     a
	beq     _done
	move    #Samples,r0
	move    r0,r4
	move    #$1,n0
	move    n0,n4
	move    #LfeState,r1
	move    #LfeHistory,r2
	move    #LfeFilter,r5
	move    #$4,n2
	move    #$FF,n6
	jsr     FilterCascadeWide
_done
	rts
MeasureBlock
	move    x:Acmod,x0
	move    #$6,y0
	mpy     y0,x0,a         x:Channel,x0
	asl     #23,a,a
	add     x0,a            #ChannelMap,x0
	add     x0,a
	move    a1,r1
	move    y:(r1),x0
	move    x0,x:InputIndex
	move    #Samples,r1
	clr     a
	clr     b               x:(r1)+,x0
	dor     #$100,_peak
	cmpm    x0,a
	tlt     x0,a
	mac     x0,x0,b         x:(r1)+,x0
_peak
	move    #PrevPeak,r0
	move    x:Channel,n0
	asl     a
	abs     a               x:(r0+n0),x0
	cmpm    x0,a            a,x:(r0+n0)
	tlt     x0,a
	move    a,y1
	move    #Peak,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    y1,x:(r0)
	asr     #8,b,b
	move    x:Channel,x0
	move    #$2,y0
	mpy     y0,x0,a         #Energy,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)+
	move    b0,x:(r0)
	rts
DetectTransient
	move    #Samples,r0
	move    #Spectrum,r4
	move    #$1,n0
	move    n0,n4
	move    x:Channel,x0
	move    #$8,y0
	mpy     y0,x0,a         #TransientState,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #TransientFilter,r5
	move    #$2,n2
	move    #$FF,n6
	jsr     FilterCascade
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$E,n0
	move    #Spectrum,r1
	move    (r0)+n0
	dor     #$4,_halves
	clr     a
	dor     #$40,_segment
	move    x:(r1)+,x0
	cmpm    x0,a
	tlt     x0,a
_segment
	abs     a
	move    a,x:(r0)+
_halves
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$8,n0
	move    #$2,b
	move    (r0)+n0
	move    #$6,n0
	dor     #$2,_ratios
	move    r0,r1
	lua     (r0)+n0,r2
	dor     b1,_pair
	move    x:(r2)+,x0
	move    x:(r2)+,a
	cmp     x0,a
	tlt     x0,a
	move    a,x:(r1)+
_pair
	asr     b               (r0)-n0
_ratios
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$6,n0
	move    #TransientLevels_MAYBE,r2
	move    #$2,n1
	clr     b               #$1,x1
	move    x1,y0
	dor     #$3,_energy
	move    r0,r1
	move    y:(r2)+,y1
	move    (r1)+n1
	move    x:(r1)-,x0
	dor     y0,_ratioNext
	mpy     x0,y1,a         x:(r1)+n1,x0
	cmp     x0,a            x:(r1)-,x0
	tgt     x1,b
_ratioNext
	move    y0,a
	asl     a               (r0)+n0
	move    a1,y0
_energy
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$2,n0
	move    #$3200,x0
	move    x:(r0+n0),a
	cmp     x0,a
	clr     b               iflt
	move    x:Channel,x0
	move    #$2,y0
	mpy     y0,x0,a         #Energy,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #PrevEnergy,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    x:(r1),x0
	move    #$7FFFFF,y0
	mpy     y0,x0,a         x:(r0),x0
	cmp     x0,a
	clr     b               iflt
	move    #Attack,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$6,n0
	move    #TransientRatios_MAYBE,r2
	move    #$2,n1
	clr     b               x1,y0
	dor     #$3,_attack
	move    r0,r1
	move    y:(r2)+,y1
	move    (r1)+n1
	move    x:(r1)-,x0
	dor     y0,_levelNext
	mpy     x0,y1,a         x:(r1)+n1,x0
	cmp     x0,a            x:(r1)-,x0
	tgt     x1,b
_levelNext
	move    y0,a
	asl     a               (r0)+n0
	move    a1,y0
_attack
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$2,n0
	move    #$3200,x0
	move    x:(r0+n0),a
	cmp     x0,a
	clr     b               iflt
	move    x:Channel,x0
	move    #$2,y0
	mpy     y0,x0,a         #Energy,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #PrevEnergy,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    x:(r1),x0
	move    #>$400000,y0
	mpy     y0,x0,a         x:(r0),y0
	cmp     y0,a            x0,x:(r0)
	clr     b               iflt
	move    #Blksw,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)
	move    x:Channel,x0
	move    #$12,y0
	mpy     y0,x0,a         #Segments,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$6,n0
	move    x1,a
	dor     #$3,_done
	move    r0,r1
	move    a1,n1
	move    r0,r2
	move    (r1)+n1
	move    x:(r1)+,x0
	move    x0,x:(r2)+
	move    x:(r1)+,x0
	move    x0,x:(r2)+
	asl     a               (r0)+n0
_done
	rts
SetBlksw
	move    #Blksw,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    #PrevAttack,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r1
	move    #Dithflag,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r2
	clr     b               x:(r0),x0
	move    x:(r1),a
	or      x0,a            #$1,x1
	teq     x1,b
	move    b,x:(r2)
	move    x0,x:(r1)
	rts
WindowBlock
	move    #Samples,r0
	move    x:Channel,x0
	move    #$80,y0
	mpy     y0,x0,a         #Overlap,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #Window,r4
	move    #>$0,r5
	jsr     WindowAndFold
	rts
PreTwiddle
	move    x:ShortBlocks,a
	tst     a
	beq     _long
	move    #>$0,r0
	move    #>$40,r1
	move    r0,r4
	move    r1,r5
	move    #ShortCos,r2
	move    #ShortSin,r6
	move    #$3F,n2
	jsr     PreTwiddleShort
	bra     _done
_long
	move    #>$0,r0
	move    r0,r4
	move    #LongCos,r2
	move    #LongSin,r6
	move    #$7F,n2
	jsr     PreTwiddleLong
_done
	rts
PostTwiddle
	movec   #$0,m0
	movec   m0,m1
	move    x:ShortBlocks,a
	tst     a
	beq     _long
	move    #>$0,r0
	move    #>$40,r1
	move    #Spectrum,r4
	move    #SpectrumEnd,r5
	move    #ShortCos,r2
	move    #ShortSin,r6
	move    #$20,n0
	move    n0,n1
	move    #$3F,n2
	move    #$3,n4
	move    #$FFFFFD,n5
	jsr     PostTwiddleShort
	bra     _copy
_long
	move    #>$0,r0
	move    #Spectrum,r4
	move    #SpectrumEnd,r5
	move    #LongCos,r2
	move    #LongSin,r6
	move    #$40,n0
	move    #$7F,n2
	move    #$2,n4
	move    #$FFFFFE,n5
	jsr     PostTwiddleLong
_copy
	movec   #$FFFF,m0
	movec   m0,m1
	move    x:Channel,a
	move    x:Nfchans,x0
	cmp     x0,a            #Spectrum,r0
	beq     _lfe
	move    #Coefs,r1
	dor     #$B5,_full
	move    x:(r0)+,x0
	move    x0,x:(r1)+
_full
	bra     _done
_lfe
	move    #LfeCoefs,r1
	dor     #$7,_done
	move    x:(r0)+,x0
	move    x0,x:(r1)+
_done
	rts
Transform
	move    x:ShortBlocks,a
	tst     a
	beq     _long
	move    #>$0,r0
	move    #$40,n0
	jsr     Fft
	move    #>$40,r0
	move    #$40,n0
	jsr     Fft
	bra     _done
_long
	move    #>$0,r0
	move    #$80,n0
	jsr     Fft
_done
	rts
ChooseStrategies
	move    x:Nfchans,a
	move    x:Channel,x0
	cmp     x0,a            #$1,x1
	beq     _lfe
	bsr     ChooseExpstr
	bra     _keep
_lfe
	move    x1,x:Lfeexpstr
_keep
	move    #Blksw,r0
	move    #PrevBlksw,r1
	dor     #$5,_done
	move    x:(r0)+,x0
	move    x0,x:(r1)+
_done
	rts
ChooseExpstr
	move    #$3,b0
	move    x:Channel,n0
	move    #Blksw,r0
	move    x:(r0+n0),a
	cmp     #$1,a
	beq     _store
	move    #Attack,r0
	move    x:(r0+n0),a
	cmp     #$1,a
	beq     _store
	move    x:Block,a
	cmp     #$0,a
	beq     _d25
	move    #PrevBlksw,r0
	move    x:(r0+n0),a
	cmp     #$1,a
	beq     _store
_d25
	move    #$2,b0
_store
	move    #Chexpstr,r0
	move    b0,x:(r0+n0)
	rts
GetExponents
	move    #$18,n5
	move    x:Channel,x0
	move    x:Nfchans,a
	cmp     x0,a            #Coefs,r0
	beq     _lfe
	move    x0,r6
	move    #Exps,r1
	move    #Endmant,a
	move    r6,x0
	add     x0,a
	move    a1,r2
	move    x:(r2),n1
	jsr     ExtractExponents
	bra     _done
_lfe
	move    x:Lfeon,a
	tst     a               #LfeCoefs,r0
	beq     _done
	move    #LfeExps,r1
	move    #$7,n1
	jsr     ExtractExponents
_done
	rts
CodeExponents
	move    x:Channel,x0
	move    x:Nfchans,a
	cmp     x0,a            #Exps,r1
	beq     _lfe
	move    #Chexpstr,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    #Endmant,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r2
	move    x:(r0),a
	move    x:(r2),n1
	move    a1,r4
	move    r1,r6
	move    #NumExps,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r0
	move    #Ngrps,a
	move    x:Channel,x0
	add     x0,a
	move    a1,r2
	move    n1,a
	sub     #$1,a
	move    y:(r4+GroupFactors_MAYBE),x0
	move    a1,x1
	mpyr    -x1,x0,b        #$1,y1
	move    y:(r4+GroupSizes),x0
	move    b,y0
	mpy     y0,x0,a         x0,n5
	asl     #23,a,a
	cmp     x1,a            #$2AAAAB,y0
	add     y1,b            iflt
	move    b1,x:(r0)
	move    b1,x1
	mpyr    x1,y0,b         b1,n4
	asl     #1,b,a
	add     b,a
	cmp     x1,a
	add     y1,b            iflt
	move    b1,x:(r2)
	move    r1,r2
	move    (r1)+
	move    #$0,n2
	jsr     LimitExponents
	bra     _done
_lfe
	move    x:Lfeon,a
	tst     a               #Lfeexpstr,r0
	beq     _done
	move    #LfeExps,r1
	move    #$7,n1
	move    r1,r6
	move    r1,r2
	move    (r1)+
	move    #$0,n2
	move    #$6,n4
	move    y:GroupSizes+1,n5
	jsr     LimitExponents
_done
	rts
SetBandwidth
	move    x:Bandwidth,a
	asl     #2,a,a
	move    a,y1
	move    #$3,y0
	mpy     y1,y0,a
	asl     #23,a,a
	add     #$49,a
	move    a,y0
	move    #Chbwcod,r1
	move    #Endmant,r2
	move    x:Nfchans,x1
	dor     x1,_baie
	move    y1,x:(r1)+
	move    y0,x:(r2)+
_baie
	move    #$1,b
	move    x:Block,a
	tst     a
	beq     _store
	clr     b
_store
	move    b,x:Baie
	rts
AllocState
	move    #$F,a
	move    #>$0,b
	move    #$416,n0
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
LoadState
	move    #$F,a
	move    #$1,b
	move    #DcState,r0
	move    #$416,n0
	move    #$0,n1
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
SaveState
	move    #$F,a
	move    #$2,b
	move    #DcState,r0
	move    #$416,n0
	move    #$0,n1
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
LoadFrame
	move    #$16,a
	move    #$1,b
	move    #$0,n1
	move    #>$80,n0
	move    #Block,r0
	jsr     >Loader
	tst     a
_hang
	bne     _hang
	rts
AllocSpectra
	move    #$12,a
	move    #>$0,b
	move    #$390,n0
	jsr     >Loader
	tst     a
_coefsFailed
	bne     _coefsFailed
	move    #$13,a
	move    #>$0,b
	move    #$390,n0
	jsr     >Loader
	tst     a
_expsFailed
	bne     _expsFailed
	rts
SaveChannel
	move    x0,x:SavedChannel
	move    x:Nfchans,a
	cmp     x0,a
	bne     _fullCoefs
	move    #$389,n1
	move    #$7,n0
	move    #LfeCoefs,r0
	bra     _storeCoefs
_fullCoefs
	move    #$B5,y0
	mpy     y0,x0,a         y0,n0
	asr     a               #Coefs,r0
	move    a0,n1
_storeCoefs
	move    #$12,a
	move    #$2,b
	jsr     >Loader
	tst     a
_coefsFailed
	bne     _coefsFailed
	move    x:SavedChannel,x0
	move    x:Nfchans,a
	cmp     x0,a
	bne     _fullExps
	move    #$389,n1
	move    #$7,n0
	move    #LfeExps,r0
	bra     _storeExps
_fullExps
	move    #$B5,y0
	mpy     y0,x0,a         y0,n0
	asr     a               #Exps,r0
	move    a0,n1
_storeExps
	move    #$13,a
	move    #$2,b
	jsr     >Loader
	tst     a
_expsFailed
	bne     _expsFailed
	rts
