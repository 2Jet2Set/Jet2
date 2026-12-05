; Program 1: the Dolby Surround encoder. It matrixes left, centre, right and the surrounds of a frame into a
; left and right total: the centre goes to both at -3 dB, the surround (the sum of the two at -3 dB) to both at
; -3 dB in opposite phase, after cascades of second-order filters that turn the surround 90 degrees from the
; front channels.

	include	'AC3Config.inc'

Loader	equ	$180

; The channel descriptor the program hands EncodeSurround
Descriptor	equ	$600		; ten words
InputList	equ	$60A		; left, centre, right, left and right surround
InputSteps	equ	$610
InputModifiers	equ	$616
OutputList	equ	$61C		; left total, right total
OutputSteps	equ	$622
OutputModifiers	equ	$628

ConfigPtr	equ	$62E
; EncodeSurround's copy of the descriptor
Inputs	equ	$62F
InStepsPtr	equ	$630
InModsPtr	equ	$631
Reset	equ	$632
SurroundPair	equ	$633		; the surround is the sum of two channels
Outputs	equ	$634
OutStepsPtr	equ	$635
OutModsPtr	equ	$636
RateCode_MAYBE	equ	$637		; picks one of the two sets of filters
Samples	equ	$638

; The filters' state, kept in the scratch memory between frames
FilterState	equ	$639
LeftState	equ	FilterState
RightState	equ	FilterState+$10
SurroundState	equ	FilterState+$20
LeftHistory	equ	FilterState+$34
RightHistory	equ	FilterState+$3C
SurroundHistory	equ	FilterState+$44
StateWords	equ	$4E
FrontCoefs	equ	$687		; where the front channels' coefficients are in Y memory
SurroundCoefs	equ	$688

	org	p:$300
	dc	$D01B40		; a program
	dc	$0002B3		; its length in words
	dc	$010160		; program 1
	dc	$B9C253		; makes the words sum to zero
DolbySurround
	bra     SurroundStart
; The gain the configuration's dialnorm picks, from -30 dB to 0 dB in steps of 1 dB. The index is held to 1
; to 31, so 31 reads the word behind the table.
GainTable
	dc	$040C37
	dc	$048AA7
	dc	$051884
	dc	$05B7B1
	dc	$066A4A
	dc	$0732AE
	dc	$081385
	dc	$090FCC
	dc	$0A2ADB
	dc	$0B6873
	dc	$0CCCCD
	dc	$0E5CA1
	dc	$101D3F
	dc	$12149A
	dc	$144961
	dc	$16C311
	dc	$198A13
	dc	$1CA7D7
	dc	$2026F3
	dc	$241347
	dc	$287A27
	dc	$2D6A86
	dc	$32F52D
	dc	$392CEE
	dc	$4026E7
	dc	$47FACD
	dc	$50C336
	dc	$5A9DF8
	dc	$65AC8C
	dc	$721483
	dc	$7FFFFF
SurroundStart
	move    r0,x:ConfigPtr
	tst     b
	beq     _keep
	move    #$8002,x0		; bit 15: reset the filters; bit 1: two surrounds
	move    x0,x:Descriptor+4
	bra     _describe
_keep
	move    #$2,x0
	move    x0,x:Descriptor+4
_describe
	move    #$A,x0
	move    x0,x:Descriptor
	move    #InputList,x0
	move    x0,x:Descriptor+1
	move    #InputSteps,x0
	move    x0,x:Descriptor+2
	move    #InputModifiers,x0
	move    x0,x:Descriptor+3
	move    #OutputList,x0
	move    x0,x:Descriptor+5
	move    #OutputSteps,x0
	move    x0,x:Descriptor+6
	move    #OutputModifiers,x0
	move    x0,x:Descriptor+7
	move    #>$0,x0
	move    x0,x:Descriptor+8
	move    #$100,x0
	move    x0,x:Descriptor+9
	move    #InputList,r0
	move    #>$0,x0
	move    x0,x:(r0)+
	move    #$100,x0
	move    x0,x:(r0)+
	move    #$200,x0
	move    x0,x:(r0)+
	move    #$300,x0
	move    x0,x:(r0)+
	move    #$400,x0
	move    x0,x:(r0)+
	move    #$FFFFFF,x0
	move    x0,x:(r0)
	move    #InputSteps,r0
	move    #$1,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)
	move    #InputModifiers,r0
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)
	move    #OutputList,r0
	move    #$400,x0
	move    x0,x:(r0)+
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    #$500,x0
	move    x0,x:(r0)+
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    #OutputSteps,r0
	move    #$1,x0
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	move    #$1,x0
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	move    #OutputModifiers,r0
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    #$7,a
	move    #>$0,r0
	move    #$100,n0
	move    #$0,n1
	jsr     Loader
	move    #$7,a
	move    #$100,r0
	move    #$100,n0
	move    #$1,n1
	jsr     Loader
	move    #$7,a
	move    #$200,r0
	move    #$100,n0
	move    #$2,n1
	jsr     Loader
	move    #$7,a
	move    #$300,r0
	move    #$100,n0
	move    #$3,n1
	jsr     Loader
	move    #$7,a
	move    #$400,r0
	move    #$100,n0
	move    #$4,n1
	jsr     Loader
	clr     a               x:ConfigPtr,r2
	move    x:(r2+CfgDialnorm),a1
	move    #$1,x0
	cmp     x0,a
	tfr     x0,a            iflt
	move    #$1F,x0
	cmp     x0,a
	tfr     x0,a            ifgt
	move    a1,n0
	move    #GainTable,r0
	movem   p:(r0+n0),x1
	bsr     ApplyGain
	clr     a               #Descriptor,r0
	move    #$16,b		; the call EncodeSurround answers
	bsr     >EncodeSurround
	move    #$8,a
	move    #$400,r0
	move    #$100,n0
	move    #$0,n1
	jsr     Loader
	move    #$8,a
	move    #$500,r0
	move    #$100,n0
	move    #$1,n1
	jsr     Loader
	rts
ApplyGain
	move    #>$0,r0
	dor     #$280,_end		; two words a pass, the five channels
	move    x:(r0)+,x0
	mpyr    x1,x0,a         x:(r0)-,y0
	mpyr    x1,y0,b         a,x:(r0)+
	move    b,x:(r0)+
_end
	rts
EncodeSurround
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m4
	movec   m0,m5
	movec   m0,m6
	andi    #$F3,mr
	move    #$16,x0
	cmp     x0,b
	beq     >_encode
	move    #$0,r0
	move    #>$0,a
	move    #$FFFFFF,b
	rts
_encode
	bsr     >ReadDescriptor
	move    x:Reset,a
	tst     a
	beq     _restore
	bsr     AllocState
	bsr     ClearState
	bra     _coefs
_restore
	bsr     LoadState
_coefs
	bsr     LoadCoefs
	move    x:SurroundPair,a
	cmp     #$0,a
	beq     _centre
	move    x:Inputs,r6
	move    #$3,n6
	move    x:(r6+n6),r0
	move    #$4,n6
	move    x:(r6+n6),r1
	move    x:InStepsPtr,r6
	move    #$3,n6
	move    x:(r6+n6),n0
	move    #$4,n6
	move    x:(r6+n6),n1
	move    #$5A827A,y0
	move    x:Samples,r2
	dor     r2,_centre
	move    x:(r0),x0
	mpy     y0,x0,a         x:(r1)+n1,x0
	macr    y0,x0,a
	move    a,x:(r0)+n0
_centre
	move    x:Inputs,r6
	move    #$0,n6
	move    x:(r6+n6),r0
	move    #$2,n6
	move    x:(r6+n6),r1
	move    #$1,n6
	move    x:(r6+n6),r2
	move    x:Outputs,r6
	move    #$0,n6
	move    x:(r6+n6),r4
	move    #$2,n6
	move    x:(r6+n6),r5
	move    x:InStepsPtr,r6
	move    #$0,n6
	move    x:(r6+n6),n0
	move    #$2,n6
	move    x:(r6+n6),n1
	move    #$1,n6
	move    x:(r6+n6),n2
	move    x:OutStepsPtr,r6
	move    #$0,n6
	move    x:(r6+n6),n4
	move    #>$2,n6
	move    x:(r6+n6),n5
	move    #$5A827A,x1
	move    x:Samples,r6
	do      r6,_filters
	move    x:(r2)+n2,x0
	move    x:(r0)+n0,a
	macr    x1,x0,a         x:(r1)+n1,b
	macr    x1,x0,b         a,x:(r4)+n4
	move    b,x:(r5)+n5
_filters
	move    #LeftState,r1
	move    x:FrontCoefs,r5
	move    #LeftHistory,r2
	move    x:Outputs,r6
	move    #$0,n6
	move    x:(r6+n6),r0
	move    r0,r4
	move    x:OutStepsPtr,r6
	move    x:(r6+n6),n0
	move    n0,n4
	move    x:Samples,a0
	dec     a
	move    a0,n6
	move    #>$4,n2
	jsr     >FilterCascade
	move    #RightState,r1
	move    x:FrontCoefs,r5
	move    #RightHistory,r2
	move    x:Outputs,r6
	move    #$2,n6
	move    x:(r6+n6),r0
	move    r0,r4
	move    x:OutStepsPtr,r6
	move    x:(r6+n6),n0
	move    n0,n4
	move    x:Samples,a0
	dec     a
	move    a0,n6
	move    #>$4,n2
	jsr     >FilterCascade
	move    #SurroundState,r1
	move    x:SurroundCoefs,r5
	move    #SurroundHistory,r2
	move    x:Inputs,r6
	move    #$3,n6
	move    x:(r6+n6),r0
	move    r0,r4
	move    x:InStepsPtr,r6
	move    x:(r6+n6),n0
	move    n0,n4
	move    x:Samples,a0
	dec     a
	move    a0,n6
	move    #>$5,n2
	jsr     >FilterCascade
	move    x:Outputs,r6
	move    #$0,n6
	move    x:(r6+n6),r0
	move    #$2,n6
	move    x:(r6+n6),r1
	move    x:Inputs,r6
	move    #$3,n6
	move    x:(r6+n6),r2
	move    x:OutStepsPtr,r6
	move    #$0,n6
	move    x:(r6+n6),n0
	move    #$2,n6
	move    x:(r6+n6),n1
	move    x:InStepsPtr,r6
	move    #$3,n6
	move    x:(r6+n6),n2
	move    #$5A827A,x1
	move    x:Samples,r4
	do      r4,_surround
	move    x:(r2)+n2,x0
	move    x:(r0),a
	macr    x1,x0,a         x:(r1),b
	macr    -x1,x0,b        a,x:(r0)+n0
	move    b,x:(r1)+n1
_surround
	bsr     >SaveState
	rts
ReadDescriptor
	move    (r0)+
	move    x:(r0)+,x0
	move    x0,x:Inputs
	move    x:(r0)+,x0
	move    x0,x:InStepsPtr
	move    x:(r0)+,x0
	move    x0,x:InModsPtr
	move    x:(r0)+,b
	extractu #$1027,b,a
	move    a0,x:Reset
	extractu #$1019,b,a
	move    a0,x:SurroundPair
	move    x:(r0)+,x0
	move    x0,x:Outputs
	move    x:(r0)+,x0
	move    x0,x:OutStepsPtr
	move    x:(r0)+,x0
	move    x0,x:OutModsPtr
	move    x:(r0)+,b
	extractu #$2024,b,a
	move    a0,x:RateCode_MAYBE
	move    x:(r0)+,x0
	move    x0,x:Samples
	rts
; Second-order sections of five coefficients each, copied to Y memory
FilterTable
; Set 1, for a RateCode_MAYBE other than 0: four sections for the fronts, five for the surround
FilterSet1
	dc	$C0958D
	dc	$000000
	dc	$7ED4E5
	dc	$C00000
	dc	$000000
	dc	$4FE24A
	dc	$3F67CC
	dc	$3F67CC
	dc	$4FE24A
	dc	$7FFFFF
	dc	$855BE8
	dc	$756638
	dc	$756638
	dc	$855BE8
	dc	$7FFFFF
	dc	$EA1F92
	dc	$E2404B
	dc	$E2404B
	dc	$EA1F92
	dc	$7FFFFF
	dc	$812B1B
	dc	$7DAC85
	dc	$7ED594
	dc	$812A6C
	dc	$7ED594
	dc	$4FE24A
	dc	$3F67CC
	dc	$579426
	dc	$55FF7F
	dc	$579426
	dc	$4FE24A
	dc	$3F67CC
	dc	$579426
	dc	$55FF7F
	dc	$579426
	dc	$823E22
	dc	$7B876D
	dc	$7B876D
	dc	$823E22
	dc	$7FFFFF
	dc	$B23B5E
	dc	$27F74F
	dc	$27F74F
	dc	$B23B5E
	dc	$7FFFFF
; Set 2, for a RateCode_MAYBE of 0: four sections for the fronts, five for the surround
FilterSet2
	dc	$C08974
	dc	$000000
	dc	$7EED19
	dc	$C00000
	dc	$000000
	dc	$462AF8
	dc	$378620
	dc	$378620
	dc	$462AF8
	dc	$7FFFFF
	dc	$84EF9E
	dc	$763A35
	dc	$763A35
	dc	$84EF9E
	dc	$7FFFFF
	dc	$E648FE
	dc	$E4B78A
	dc	$E4B78A
	dc	$E648FE
	dc	$7FFFFF
	dc	$8112E7
	dc	$7DDC7F
	dc	$7EEDAC
	dc	$811254
	dc	$7EEDAC
	dc	$462AF8
	dc	$378620
	dc	$511DF3
	dc	$4EF590
	dc	$511DF3
	dc	$462AF8
	dc	$378620
	dc	$511DF3
	dc	$4EF590
	dc	$511DF3
	dc	$82101A
	dc	$7BE2ED
	dc	$7BE2ED
	dc	$82101A
	dc	$7FFFFF
	dc	$AF2EFC
	dc	$2C7800
	dc	$2C7800
	dc	$AF2EFC
	dc	$7FFFFF
ClearState
	clr     a               #FilterState,r1
	dor     #StateWords,_end
	move    a,x:(r1)+
_end
	rts
LoadCoefs
	move    #FilterTable,r0
	move    #>$0,r1
	dor     #2*9*5,_rate		; to Y:0
	movem   p:(r0)+,x0
	move    x0,y:(r1)+
_rate
	move    x:RateCode_MAYBE,a
	move    #$0,x0
	move    #>FilterSet2-FilterTable,r0
	cmp     x0,a            #>FilterSet2-FilterTable+4*5,r1
	beq     _set
	move    #>$0,r0
	move    #>4*5,r1
_set
	move    r0,x:FrontCoefs
	move    r1,x:SurroundCoefs
	rts
AllocState
	move    #$E,a
	move    #>$0,b
	move    #StateWords,n0
	jsr     >Loader
	rts
LoadState
	move    #$E,a
	move    #$1,b
	move    #FilterState,r0
	move    #StateWords,n0
	move    #$0,n1
	jsr     >Loader
	rts
SaveState
	move    #$E,a
	move    #$2,b
	move    #FilterState,r0
	move    #StateWords,n0
	move    #$0,n1
	jsr     >Loader
	rts
FilterCascade
	move    #$FFFFFE,n1
	move    #$FFFFFC,n5
	move    r4,r6
	dor     n2,_end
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
_end
	rts
