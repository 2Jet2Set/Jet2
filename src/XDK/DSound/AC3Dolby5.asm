; Program 5: the five main channels of a frame mixed down to one, sent to both outputs.

	include	'AC3Config.inc'

Loader	equ	$180
ConfigPtr	equ	$700

	org	p:$300
	dc	$D01B40		; a program
	dc	$00007D		; its length in words
	dc	$050150		; program 5
	dc	$3F2E8D		; makes the words sum to zero
DownmixMono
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
	; left and right at -6 dB, centre at -3 dB, the surrounds at -9 dB
	move    #>$400000,x0
	move    x0,y:>$0
	move    #$5A8279,x0
	move    x0,y:>$1
	move    #>$400000,x0
	move    x0,y:>$2
	move    #$2D413C,x0
	move    x0,y:>$3
	move    #$2D413C,x0
	move    x0,y:>$4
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
	dor     #$5,_mix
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
	mpy     y0,x0,a         x:(r0)+n0,x0    y:(r4)+,y0
	mac     y0,x0,a         x:(r0)+n0,x0    y:(r4)+,y0
	mac     y0,x0,a         x:(r0)+n0,x0    y:(r4)+,y0
	mac     y0,x0,a         x:(r0),x0       y:(r4),y0
	macr    y0,x0,a         y:(r5)+,y0
	move    r5,r0
	move    #>$0,r4
	move    a,x:(r2)+
	move    a,x:(r6)+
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
