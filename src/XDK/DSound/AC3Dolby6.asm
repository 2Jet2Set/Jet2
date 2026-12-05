; Program 6: the five main channels of a frame mixed down to left and right.

	include	'AC3Config.inc'

Loader	equ	$180
ConfigPtr	equ	$700

	org	p:$300
	dc	$D01B40		; a program
	dc	$00008A		; its length in words
	dc	$060150		; program 6
	dc	$499517		; makes the words sum to zero
DownmixStereo
	move    r0,x:ConfigPtr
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
	; pairs of left and right weights for left, centre, right and the surrounds: the centre and a surround
	; at -3 dB
	move    #$7FFFFF,x0
	move    x0,y:>$0
	move    x0,y:>$5
	move    #$5A8279,x0
	move    x0,y:>$2
	move    x0,y:>$3
	move    #$5A8279,x0
	move    x0,y:>$6
	move    x0,y:>$9
	move    #>$0,x0
	move    x0,y:>$4
	move    x0,y:>$8
	move    x0,y:>$1
	move    x0,y:>$7
	move    x:ConfigPtr,r2
	nop
	nop
	move    x:(r2+CfgGain),x1
	move    x:(r2+CfgGainOn),a
	tst     a
	beq     _mix
	move    #>$0,r0			; scaled by the configuration's gain
	move    #$1,n0
	move    y:>$0,y0
	dor     #$A,_mix
	mpyr    x1,y0,a
	move    y:(r0+n0),y0
	move    a,y:(r0)+
_mix
	move    #$500,r2
	move    #$600,r6
	move    #$100,n0
	move    #>$0,r0
	move    #>$0,r4
	move    r0,r5
	dor     #$100,_send
	move    x:(r0)+n0,x0    y:(r4)+,y0
	mpy     y0,x0,a         y:(r4)+,y0
	mpy     y0,x0,b         x:(r0)+n0,x0    y:(r4)+,y0
	mac     y0,x0,a         y:(r4)+,y0
	mac     y0,x0,b         x:(r0)+n0,x0    y:(r4)+,y0
	mac     y0,x0,a         y:(r4)+,y0
	mac     y0,x0,b         x:(r0)+n0,x0    y:(r4)+,y0
	mac     y0,x0,a         y:(r4)+,y0
	mac     y0,x0,b         x:(r0)+n0,x0    y:(r4)+,y0
	macr    y0,x0,a         y:(r4)+,y0
	macr    y0,x0,b         y:(r5)+,y0
	move    r5,r0
	move    #>$0,r4
	move    a,x:(r2)+
	move    b,x:(r6)+
_send
	move    #$8,a
	move    #$500,r0
	move    #$100,n0
	move    #$0,n1
	jsr     Loader
	move    #$8,a
	move    #$600,r0
	move    #$100,n0
	move    #$1,n1
	jsr     Loader
	rts
