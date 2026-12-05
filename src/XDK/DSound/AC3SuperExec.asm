Sub0180	equ	$180
Sub0304	equ	$304
	org	p:$0
Entry0000
	bra     L0008
	dc	$000000		; nop
	dc	$000001		; pflushun
	dc	$000001		; pflushun
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$CCCCCC		; mpy -x0,y1,b x:(r4)+n4,b y:(r2),y0
	dc	$000000		; nop
L0008
	move    #$0,x0
	movem   x0,p:>$4
	movem   x0,p:>$5
	movep   #$FFFFFF,x:$FFFFB2
	movep   #$1,x:$FFFFB0
	movep   #$1,x:$FFFFB1
	movec   #$0,sp
	movec   #$BE0,ep
	movec   #$20,sz
	bset    #20,omr
	clr     a
	movem   a0,p:>$1
	inc     a
	movem   a0,p:>$2
	movem   a0,p:>$3
	move    #>$0,a
	jsr     >Sub0180
	tst     a
	bne     >L00C7
	movep   #$2,x:$FFFFC5
L0029
	movem   p:>$7,a
	add     #$1,a
	movem   a,p:>$7
	movep   #$1,x:$FFFFC4
	clr     a
L0031
	add     #$1,a
	jclr    #1,x:$FFFFC5,L0031
	move    x:$FFFFB3,x0
	movem   x0,p:>$5
	movep   #$2,x:$FFFFC5
	movem   p:>$1,a
	tst     a               #$BC0,r0
	bne     L0047
	move    #$A,a
	move    #$20,n0
	jsr     >Sub0180
	tst     a
	bne     >L00C7
L0047
	move    x:$BC1,a
	tst     a               #$300,r0
	beq     L005D
	move    #$1,a
	jsr     >Sub0180
	tst     a
	bne     >L00C7
	movem   p:>$2,b
	move    #$BC0,r0
	jsr     >Sub0304
	move    #$0,x0
	movem   x0,p:>$2
	bra     L0078
L005D
	move    x:$BC3,b
	tst     b               #$300,r0
	beq     L0078
	clr     a               #$5,x0
	cmp     #>$1,b
	tfr     x0,a            ifeq
	move    #$6,x0
	cmp     #>$2,b
	tfr     x0,a            ifeq
	tst     a
	beq     L0078
	jsr     >Sub0180
	tst     a
	bne     >L00C7
	move    #$BC0,r0
	jsr     >Sub0304
	bra     L0078
L0078
	move    x:$BC2,a
	tst     a               #$300,r0
	beq     L00AB
	move    #$2,a
	jsr     >Sub0180
	tst     a
	bne     >L00C7
	move    #$BC0,r0
	movem   p:>$3,b
	movem   p:>$1,x0
	jsr     >Sub0304
	move    #$300,r0
	move    #$3,a
	jsr     >Sub0180
	tst     a
	bne     >L00C7
	movem   p:>$3,b
	jsr     >Sub0304
	move    #$300,r0
	move    #$4,a
	jsr     >Sub0180
	tst     a
	bne     >L00C7
	movem   p:>$3,b
	movem   p:>$1,x0
	jsr     >Sub0304
	move    #$0,x0
	movem   x0,p:>$3
L00AB
	movem   p:>$1,a
	add     #$1,a
	cmp     #$6,a
	clr     a               ifge
	movem   a1,p:>$1
	move    #$B,a
	jsr     >Sub0180
	move    x:$FFFFB3,a
	movem   p:>$5,x0
	sub     x0,a
	movem   a1,p:>$4
	move    #$ACDA0,x0
	cmpu    x0,a
	blt     L0029
	move    #$BBBBBB,x0
	movem   x0,p:>$6
L00C5
	bra     L00C5
Dead00C6
	bra     L0029
L00C7
	bra     L0029
