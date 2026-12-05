	org	p:$0
Entry0000
	jsr     >Sub0155
	move    #$6,r0
	move    #$0,r1
	move    #$800,r2
	move    #$6,r3
	jsr     >Sub00DB
	move    #$18,r0
	move    #$0,r1
	move    #$800,r2
	move    #$6,r3
	jsr     >Sub00EB
	jsr     >Sub009E
	move    #$1E,r0
	move    #$1560,r1
	move    #$B000,r2
	move    #$280,r3
	jsr     >Sub00EB
	move    #$49E2,x0
	move    x0,x:(r0+1)
	move    #$0,x0
	move    x0,x:$7F
	move    x0,x:$7E
	movep   #$FFFFFF,x:$FFFFB2
	movep   #$1,x:$FFFFB0
	movep   #$1,x:$FFFFB1
L0029
	movep   #$1,x:$FFFFC4
	jsr     >Sub0160
	move    x:$FFFFB3,x0
	move    x0,x:$7F
	jsr     >Sub005C
	move    x:$FFFFB3,x0
	move    x0,x:$7D
	jsr     >Sub0171
	clr     a
	move    x:$FFFFB3,a1
	move    x:$7D,x0
	cmpu    x0,a
	blt     L0044
	move    a1,a
	sub     x0,a
	move    a1,x:$7C
L0044
	move    #$25,a
	jsr     >Sub0126
	move    #$1E,a
	jsr     >Sub0126
	clr     a
	move    x:$FFFFB3,a1
	move    x:$7F,x0
	cmpu    x0,a
	blt     L0029
	move    a1,a
	sub     x0,a
	move    a1,x:$7E
	move    #$19E10,x0
	cmpu    x0,a
	blt     L0029
	bra     L0029
Sub005C
	move    #$6,a
	jsr     >Sub0126
	move    x:$4,x0
	move    #>$0,a
	cmp     x0,a
	beq     >L009D
	jclr    #0,x:$4,L0084
	move    #>$80,r0
	move    #$F80,x0
	jsr     >Sub0165
	jsr     >Sub0169
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m3
	movec   m0,m4
	movec   m0,m5
	move    #>$12,r0
	move    #$2971,r1
	move    #$818,r2
	move    x:$1,r3
	jsr     >Sub00DB
	move    #$12,a
	jsr     >Sub0126
L0084
	jclr    #1,x:$4,L009D
	move    #>$C,r0
	move    #$80,a
	move    x:$0,x0
	add     x0,a
	move    a,r1
	move    x:$2,x0
	move    x0,r2
	move    x:$3,r3
	jsr     >Sub00DB
	move    #$C,a
	jsr     >Sub0126
	move    #>$0,x0
	move    x0,x:$4
	move    #$18,a
	jsr     >Sub0126
L009D
	rts
Sub009E
	move    #>$25,r4
	move    #$8000,x0
	move    #>$24,r1
	move    x0,x:(r1)
	move    #$2C,a
	move    #>$CC,r2
	dor     #$6,L00C1
	move    a,x:(r4)+
	add     #>$7,a
	move    #$59D2,x0
	move    x0,x:(r4)+
	move    #$20,x0
	move    x0,x:(r4)+
	movem   p:(r2)+,x0
	move    x0,x:(r4)+
	move    #>$0,x0
	move    x0,x:(r4)+
	move    x:(r1),b
	move    b,x:(r4)+
	add     #$800,b
	move    b,x:(r1)
	move    #$7FF,x0
	move    x0,x:(r4)+
L00C1
	move    #$25,a
	jsr     >Sub00D2
	add     #>$23,a
	move    a,r4
	move    #$4000,x0
	move    x0,x:(r4)+
	rts
	dc	$001400
	dc	$001440
	dc	$001420
	dc	$001480
	dc	$0014A0
	dc	$001460
Sub00D2
	bsr     >Sub010A
	movep   #$0,x:$FFFFD7
	and     #$3FFF,a
	movep   a,x:$FFFFD5
	movep   a,x:$FFFFD4
	rts
Sub00DB
	move    r0,a
	and     #$3FFF,a
	or      #$4000,a
	move    a,x:(r0+0)
	move    #$59E0,a
	move    a,x:(r0+1)
	move    r3,x:(r0+2)
	move    r1,x:(r0+3)
	move    r2,x:(r0+4)
	rts
Sub00EB
	move    r0,a
	and     #$3FFF,a
	or      #$4000,a
	move    a,x:(r0+0)
	move    #$59E2,a
	move    a,x:(r0+1)
	move    r3,x:(r0+2)
	move    r1,x:(r0+3)
	move    r2,x:(r0+4)
	rts
Dead00FB
	movep   #$1,x:$FFFFD6
L00FD
	brclr   #4,x:$FFFFD6,L00FD
	rts
Dead0100
	movep   #$2,x:$FFFFD6
L0102
	brset   #4,x:$FFFFD6,L0102
	rts
Dead0105
	movep   #$3,x:$FFFFD6
L0107
	brclr   #3,x:$FFFFD6,L0107
	rts
Sub010A
	movep   #$2,x:$FFFFD6
L010C
	brset   #4,x:$FFFFD6,L010C
	movep   #$3,x:$FFFFD6
L0110
	brclr   #3,x:$FFFFD6,L0110
	rts
Dead0113
	movep   #$4,x:$FFFFD6
L0115
	brset   #3,x:$FFFFD6,L0115
	rts
Sub0118
	movep   #$4,x:$FFFFD6
L011A
	brset   #3,x:$FFFFD6,L011A
	movep   #$1,x:$FFFFD6
L011E
	brclr   #4,x:$FFFFD6,L011E
	rts
Sub0121
	brclr   #7,x:$FFFFC5,Sub0121
	movep   #$80,x:$FFFFC5
	rts
Sub0126
	bsr     Sub010A
	and     #$FFDFFF,a
	movep   a,x:$FFFFD4
	bsr     Sub0118
	bsr     Sub0121
	rts
Dead012D
	bsr     Sub010A
	and     #$FFDFFF,a
	movep   a,x:$FFFFD4
	bsr     Sub0118
	rts
Dead0133
	move    r0,a
	and     #$3FFF,a
	or      #$4000,a
	move    a,x:(r0+0)
	move    #$5BE2,a
	move    a,x:(r0+1)
	move    #$20,a
	move    a,x:(r0+2)
	move    r1,x:(r0+3)
	move    r2,x:(r0+4)
	rts
Dead0144
	move    r0,a
	and     #$3FFF,a
	or      #$4000,a
	move    a,x:(r0+0)
	move    #$5BE0,a
	move    a,x:(r0+1)
	move    #$20,a
	move    a,x:(r0+2)
	move    r1,x:(r0+3)
	move    r2,x:(r0+4)
	rts
Sub0155
	movep   #$FFF,x:$FFFFC5
	move    #>$0,r0
	move    #$1000,x0
	jsr     >Sub0165
	jsr     >Sub0169
	rts
Sub0160
	jclr    #1,x:$FFFFC5,Sub0160
	movep   #$2,x:$FFFFC5
	rts
Sub0165
	clr     a
	rep     x0
	move    a,x:(r0)+
	rts
Sub0169
	move    #>$0,r0
	move    #$800,x0
	clr     a
	rep     x0
	move    a,y:(r0)+
	rts
Sub0171
	nop
	rts
