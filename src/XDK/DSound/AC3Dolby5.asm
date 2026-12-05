Sub0180	equ	$180
	org	p:$300
	dc	$D01B40		; add x0,a x0,x:(r3)+ y:(r4)+n4,y0
	dc	$00007D
	dc	$050150		; bscc $3B2
	dc	$3F2E8D		; mpyr -x0,x0,b #$2E,n7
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
	move    x:$700,r2
	nop
	nop
	move    x:(r2+17),x1
	move    x:(r2+16),a
	tst     a
	beq     L0354
	move    #>$0,r0
	move    #$1,n0
	move    y:>$0,y0
	dor     #$5,L0354
	mpyr    x1,y0,a
	move    y:(r0+n0),y0
	move    a,y:(r0)+
L0354
	move    #$500,r2
	move    #$600,r6
	move    #$100,n0
	move    #>$0,r0
	move    #>$0,r4
	move    r0,r5
	dor     #$100,L036C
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
L036C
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
