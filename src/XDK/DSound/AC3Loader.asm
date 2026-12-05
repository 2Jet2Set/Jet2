	org	p:$180
Entry0180
	move    #$100,r2
	move    a1,n2
	move    #$1,n5
	cmp     #$0,a
	beq     L01F5
	move    (r2)+n2
	move    (r2)+n2
	movem   p:(r2)+,r1
	cmp     #$E,a
	bge     L01D9
	cmp     #$6,a
	ble     L01AC
	cmp     #$9,a
	beq     L01C6
	cmp     #$A,a
	beq     L01A7
	cmp     #$B,a
	beq     L01AF
	cmp     #$C,a
	beq     L01CA
	cmp     #$D,a
	beq     L01CF
	cmp     #$8,a
	beq     L01BF
	bra     L01B5
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000001		; pflushun
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
	dc	$000000		; nop
L01A7
	movem   p:(r2)+,a
	move    n0,x0
	cmp     x0,a            a1,n0
	bsr     Sub0205
	bra     L01F0
L01AC
	movem   p:(r2)+,n0
	bsr     Sub0241
	bra     L01F0
L01AF
	movem   p:$116,x0
	bchg    #8,x0
	movem   x0,p:$116
	bra     L01F0
L01B5
	move    n1,b
	asl     #9,b,b
	move    r1,x0
	add     x0,b
	movem   p:$116,a
	add     b,a
	move    a1,r1
	bsr     Sub0205
	bra     L01F0
L01BF
	move    n1,a
	cmp     #$0,a
	bne     L01F0
	move    #$1,n2
	move    #$0,n4
	bsr     Sub0219
	bra     L01F0
L01C6
	move    #$0,n2
	move    #$0,n4
	bsr     Sub0219
	bra     L01F0
L01CA
	move    #$0,n2
	move    #$1,n4
	move    #$0,n5
	bsr     Sub0219
	bra     L01F0
L01CF
	move    #$0,n2
	move    #$0,n4
	bsr     Sub0219
	bra     L01F0
	dc	Sub0205
	dc	Sub020F
	dc	Sub022B
	dc	Sub0236
	dc	Sub0241
	dc	Sub024C
L01D9
	cmp     #$0,b
	beq     L01E2
	move    b1,n4
	move    #$1D2,r4
	move    (r1)+n1
	movem   p:(r4+n4),r6
	jsr     (r6)
	bra     L01F0
L01E2
	move    n0,b
	movem   p:$19B,a
	movem   p:$19A,x0
	sub     b,a
	blt     L01F2
	add     x0,b            (r2)-
	movem   x0,p:(r2)+
	movem   n0,p:(r2)+
	movem   a1,p:$19B
	movem   b1,p:$19A
L01F0
	clr     a
	rts
L01F2
	move    #$4,a
	rts
L01F5
	movem   p:$11C,x0
	movem   x0,p:$19A
	movem   p:$11D,x0
	movem   x0,p:$19B
	clr     a               #$11C,r0
	dor     #$24,L0202
	movem   a,p:(r0)+
L0202
	bsr     >Sub02D0
	bra     L01F0
Sub0205
	move    #$19E,r4
	move    r0,a1
	add     #$0,a
	move    a1,r0
	jsr     >Sub0257
	jsr     >Sub02C2
	rts
Sub020F
	move    #$19E,r4
	move    r0,a1
	add     #$0,a
	move    a1,r0
	jsr     >Sub0269
	jsr     >Sub02C2
	rts
Sub0219
	move    #$19E,r4
	move    r0,a1
	add     #$0,a
	move    a1,r0
	move    n2,a
	cmp     #$0,a
	bne     >L0226
	jsr     >Sub027B
	bra     >L0228
L0226
	jsr     >Sub0292
L0228
	jsr     >Sub02C2
	rts
Sub022B
	move    #$19E,r4
	move    r0,a1
	add     #$1800,a
	move    a1,r0
	jsr     >Sub0257
	jsr     >Sub02C2
	rts
Sub0236
	move    #$19E,r4
	move    r0,a1
	add     #$1800,a
	move    a1,r0
	jsr     >Sub0269
	jsr     >Sub02C2
	rts
Sub0241
	move    #$19E,r4
	move    r0,a1
	add     #$2800,a
	move    a1,r0
	jsr     >Sub0257
	jsr     >Sub02C2
	rts
Sub024C
	move    #$19E,r4
	move    r0,a1
	add     #$2800,a
	move    a1,r0
	jsr     >Sub0269
	jsr     >Sub02C2
	rts
Sub0257
	jsr     >Sub02B1
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a
	movem   a1,p:(r5)+
	move    #$5BE0,a1
	movem   a1,p:(r5)+
	movem   n0,p:(r5)+
	movem   r0,p:(r5)+
	move    r1,a
	lsl     #2,a
	movem   a1,p:(r5)+
	rts
Sub0269
	jsr     >Sub02B1
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a
	movem   a1,p:(r5)+
	move    #$5BE2,a1
	movem   a1,p:(r5)+
	movem   n0,p:(r5)+
	movem   r0,p:(r5)+
	move    r1,a
	lsl     #2,a
	movem   a1,p:(r5)+
	rts
Sub027B
	jsr     >Sub02B1
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a
	movem   a1,p:(r5)+
	move    #$4602,a1
	move    r1,b
	lsl     #5,b
	move    b,x1
	or      x1,a
	movem   a1,p:(r5)+
	movem   n0,p:(r5)+
	move    n4,a
	lsl     #14,a
	move    r0,x0
	add     x0,a
	movem   a1,p:(r5)+
	rts
Sub0292
	jsr     >Sub02B1
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a
	movem   a1,p:(r5)+
	move    #$603,a1
	move    r1,b
	lsl     #5,b
	move    b,x1
	or      x1,a
	move    n0,b
	lsl     #14,b
	move    b,x1
	or      x1,a
	movem   a1,p:(r5)+
	move    n0,b
	lsl     #4,b
	move    n2,x1
	add     x1,b
	movem   b1,p:(r5)+
	move    n4,a
	lsl     #14,a
	move    r0,x0
	add     x0,a
	movem   a1,p:(r5)+
	rts
Sub02B1
	jset    #4,x:$FFFFD6,Sub02B1
	movep   #$80,x:$FFFFC5
	rts
Sub02B6
	movep   #$1,x:$FFFFD6
L02B8
	jclr    #4,x:$FFFFD6,L02B8
	rts
Sub02BB
	jset    #10,x:$FFFFC5,Sub02DF
	jclr    #7,x:$FFFFC5,Sub02BB
	movep   #$80,x:$FFFFC5
	rts
Sub02C2
	move    r4,a
	add     #$2800,a
	movep   a,x:$FFFFD4
	jsr     >Sub02B6
	clr     b
	move    n5,b
	cmp     #$0,b
	beq     >L02CF
	jsr     >Sub02BB
L02CF
	rts
Sub02D0
	movep   #$FFF,x:$FFFFC5
	movep   #$1,x:$FFFFC4
	movep   #$0,x:$FFFFCA
	move    #$4000,x0
	move    x0,x:$FFFFD5
	move    x0,x:$FFFFD4
	movep   #$0,x:$FFFFD7
	rts
Sub02DF
	bra     Sub02DF
