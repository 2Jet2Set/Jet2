Sub0180	equ	$180
	org	p:$300
	dc	$D01B40		; add x0,a x0,x:(r3)+ y:(r4)+n4,y0
	dc	$00008A
	dc	$060150		; dor y:$1,$49981A
	dc	$499517		; not a l:$15,b
Entry0304
	move    r0,x:$700
	move    #$7,a
	move    #>$0,r0
	move    #$100,n0
	move    #$0,n1
	jsr     Sub0180
	move    #$7,a
	move    #$100,r0
	move    #$100,n0
	move    #$1,n1
	jsr     Sub0180
	move    #$7,a
	move    #$200,r0
	move    #$100,n0
	move    #$2,n1
	jsr     Sub0180
	move    #$7,a
	move    #$300,r0
	move    #$100,n0
	move    #$3,n1
	jsr     Sub0180
	move    #$7,a
	move    #$400,r0
	move    #$100,n0
	move    #$4,n1
	jsr     Sub0180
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
	move    x:$700,r2
	nop
	nop
	move    x:(r2+17),x1
	move    x:(r2+16),a
	tst     a
	beq     L035C
	move    #>$0,r0
	move    #$1,n0
	move    y:>$0,y0
	dor     #$A,L035C
	mpyr    x1,y0,a
	move    y:(r0+n0),y0
	move    a,y:(r0)+
L035C
	move    #$500,r2
	move    #$600,r6
	move    #$100,n0
	move    #>$0,r0
	move    #>$0,r4
	move    r0,r5
	dor     #$100,L0379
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
L0379
	move    #$8,a
	move    #$500,r0
	move    #$100,n0
	move    #$0,n1
	jsr     Sub0180
	move    #$8,a
	move    #$600,r0
	move    #$100,n0
	move    #$1,n1
	jsr     Sub0180
	rts
