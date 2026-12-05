Sub0180	equ	$180
	org	p:$300
	dc	$D01B40		; add x0,a x0,x:(r3)+ y:(r4)+n4,y0
	dc	$0006D3
	dc	$040150		; lua (r1+5),r0
	dc	$0FC6ED		; jsnr $6ED
Entry0304
	move    x0,x:$FB
	tst     b
	beq     L030A
	bsr     Sub09C8
L030A
	bsr     Sub0976
	move    x:$FB,b
	tst     b               #>$1F,r0
	bne     L0322
	move    #$0,x0
	move    x0,x:$B4F
	move    x0,x:$B50
	move    #$F87200,x0
	move    x0,x:(r0)+
	move    #$4E1F00,x0
	move    x0,x:(r0)+
	move    #$100,x0
	move    x0,x:(r0)+
	move    #>$500000,x0
	move    x0,x:(r0)+
L0322
	move    x:$B4F,a
	tst     a               x:$B50,x0
	beq     L0328
	move    x0,x:(r0)+
L0328
	move    #$10,b
	bsr     Sub04D0
	move    #>$0,x0
	cmp     x0,a
L032F
	bgt     L032F
	move    (r0)+
	move    x:(r0)+,a
	move    x:$FB,b
	tst     b               #$4,x0
	add     x0,a            ifeq
	move    x:$B4F,b
	tst     b               #$1,x0
	add     x0,a            ifne
	move    #$0,x0
	move    #$0,x1
	move    #>$1F,r0
	brclr   #0,a1,L0347
	bclr    #0,a1
	move    a1,n0
	move    #$1,x0
	move    x:(r0+n0),x1
L0347
	move    x0,x:$B4F
	move    x1,x:$B50
	move    a1,x0
	move    x:$FB,a
	bsr     Sub0984
	rts
Dead0351
	tfr     x1,a            #$10,y0
	move    n0,y1
	dor     n1,L035F
	sub     y1,b            x:(r1)+,a0
	bgt     L035E
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L035E
	asl     y1,a,a
L035F
	move    a1,x1
	rts
Sub0361
	tfr     x1,a            #$10,y0
	move    n0,y1
	sub     y1,b            x:(r1)+,a0
	bgt     L036C
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L036C
	asl     y1,a,a
	move    a1,x1
	rts
Sub036F
	move    #$10,y0
	move    n0,y1
	dor     n1,L0380
	move    x:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L037E
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L037E
	asl     y1,a,a
	move    a1,x1
L0380
	rts
Sub0381
	move    #$10,y0
	move    n0,y1
	dor     n1,L0392
	move    y:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L0390
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0390
	asl     y1,a,a
	move    a1,x1
L0392
	rts
Sub0393
	move    #$10,y0
	move    n0,y1
	move    x:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L03A0
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L03A0
	asl     y1,a,a
	move    a1,x1
	rts
Sub03A3
	move    #$10,y0
	move    n0,y1
	move    y:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L03B0
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L03B0
	asl     y1,a,a
	move    a1,x1
	rts
Sub03B3
	move    #$D12,r1
	move    #$FF,y0
	dor     n0,L03C6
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
L03C6
	lsl     #8,b
	move    b1,a
	asr     #8,a,b
	rts
Sub03CA
	clr     b               #$E12,r1
	move    #$FF,y0
	move    (r0)+n0
	dor     n0,L03DD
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
L03DD
	lsl     #8,b
	move    b1,a
	asr     #8,a,b
	rts
	dc	Sub0479
	dc	Sub03FA
	dc	Sub0417
	dc	Sub0434
	dc	Sub043B
	dc	Sub0454
	dc	Sub045B
	dc	Sub045E
	dc	Sub0461
	dc	Sub0464
	dc	Sub0467
	dc	Sub046A
	dc	Sub046D
	dc	Sub0470
	dc	Sub0473
	dc	Sub0476
Sub03F1
	move    #$3E1,n4
	dor     n0,L047A
	move    x:(r5)+,r4
	move    x:(r0),a
	movem   p:(r4+n4),r6
	move    a1,x1
	jmp     (r6)
Sub03FA
	move    #$3,x0
	mpy     x1,x0,a         #>$5,r2
	add     x0,a            x:>$2,n2
	asr     a               n2,b
	tst     b               #$1,n1
	move    a1,x:(r2+n2)
	bne     L0407
	move    r0,x:>$D
	bra     L0414
L0407
	move    #$D0A,r6
	move    n1,x0
	cmp     x0,b            #$2,n1
	beq     L0414
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>$D,r6
	asl     #18,a,a
	move    #$0,n1
	move    a0,x:(r6)
L0414
	clr     a               n1,x:>$2
	bra     Sub0479
Sub0417
	move    #$5,x0
	mpy     x1,x0,a         #>$8,r2
	add     x0,a            x:>$3,n2
	asr     a               n2,b
	tst     b               #$1,n1
	move    a1,x:(r2+n2)
	bne     L0424
	move    r0,x:>$E
	bra     L0431
L0424
	move    #$D0D,r6
	move    n1,x0
	cmp     x0,b            #$2,n1
	beq     L0431
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>$E,r6
	asl     #16,a,a
	move    #$0,n1
	move    a0,x:(r6)
L0431
	clr     a               n1,x:>$3
	bra     Sub0479
Sub0434
	move    #$7,x0
	mpy     x1,x0,a
	add     x0,a
	asl     #28,a,a
	asr     #8,a,a
	bra     Sub0479
Sub043B
	move    #$B,x0
	mpy     x1,x0,a         #>$B,r2
	add     x0,a            x:>$4,n2
	asr     a               n2,b
	tst     b               #$1,n1
	move    #$D10,r6
	move    a1,x:(r2+n2)
	bne     L044A
	move    r0,x:>$F
	bra     L0451
L044A
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>$F,r6
	asl     #16,a,a
	move    #$0,n1
	move    a0,x:(r6)
L0451
	clr     a               n1,x:>$4
	bra     Sub0479
Sub0454
	move    #$F,x0
	mpy     x1,x0,a
	add     x0,a
	asl     #27,a,a
	asr     #8,a,a
	bra     Sub0479
Sub045B
	move    #>$40000,a
	bra     L0478
Sub045E
	move    #>$20000,a
	bra     L0478
Sub0461
	move    #>$10000,a
	bra     L0478
Sub0464
	move    #$8000,a
	bra     L0478
Sub0467
	move    #$4000,a
	bra     L0478
Sub046A
	move    #$2000,a
	bra     L0478
Sub046D
	move    #$1000,a
	bra     L0478
Sub0470
	move    #$800,a
	bra     L0478
Sub0473
	move    #$400,a
	bra     L0478
Sub0476
	move    #$100,a
L0478
	add     x1,a
Sub0479
	move    a,x:(r0)+
L047A
	rts
	dc	Sub04C6
	dc	Sub04B2
	dc	Sub04A8
	dc	Sub04BB
	dc	Sub049E
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
	dc	Sub04BB
Sub048B
	move    x:$B55,r2
	movec   x:$B47,m2
	move    x:$B56,a
	move    x:$B57,x1
	move    #$10,y0
	move    #$47B,n4
	dor     n0,L04C7
	move    x:(r5)+,r4
	movem   p:(r4+n4),r6
	move    y:(r4+3322),y1
	jmp     (r6)
Sub049E
	move    x:>$4,b
	sub     #$1,b
	move    b1,x:>$4
	bne     Sub04C6
	move    #$2,n1
	move    n1,x:>$4
	bra     Sub04BB
Sub04A8
	move    x:>$3,b
	sub     #$1,b
	move    b1,x:>$3
	bne     Sub04C6
	move    #$3,n1
	move    n1,x:>$3
	bra     Sub04BB
Sub04B2
	move    x:>$2,b
	sub     #$1,b
	move    b1,x:>$2
	bne     Sub04C6
	move    #$3,n1
	move    n1,x:>$2
Sub04BB
	tfr     x1,b
	sub     y1,b            x:(r0),a0
	bgt     L04C4
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L04C4
	asl     y1,a,a
	move    b1,x1
Sub04C6
	move    (r0)+
L04C7
	move    a1,x:$B56
	move    x1,x:$B57
	move    r2,x:$B55
	movec   #$FFFF,m2
	rts
Sub04D0
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m4
	movec   m0,m5
	movec   m0,m6
	andi    #$F3,mr
	move    #>$0,x0
	cmp     x0,b
	beq     L04E7
	move    #$10,x0
	cmp     x0,b
	beq     >L04EE
	move    #$0,r0
	move    #>$0,a
	move    #$FFFFFF,b
	rts
L04E7
	clr     a
	move    #$0,r0
	move    #>$0,a
	move    #$608,b
	rts
L04EE
	move    x:$B96,a
	tst     a
	bgt     L0529
	move    r0,x:$B45
	move    r0,x:$B55
	move    #$7B0,x1
	move    x1,x:$B72
	move    x:$B40,a
	tst     a               #$0,x0
	bne     L0506
	move    x0,x:$B56
	move    x0,x:$B57
	move    x0,x:$B9D
	bsr     >Sub0590
L0506
	bsr     Sub062F
	bsr     Sub06A6
	bsr     Sub0870
	move    x:$B40,a
	cmp     #$5,a
	bne     L0512
	bsr     Sub08A3
L0512
	move    x:$B55,a
	move    x:$B45,x0
	sub     x0,a
	move    a1,x:$B58
	bsr     Sub08E9
	move    x:$B40,a
	cmp     #$5,a
	beq     L0529
	move    x:$B58,x0
	move    #$10,x1
	mpy     x1,x0,a         x:$B9D,x0
	asl     #23,a,a
	add     x0,a
	move    a,x:$B9D
L0529
	bsr     >Sub0531
	rts
Dead052C
	move    #$100,x0
	move    x0,x:>$10
	rts
Sub0531
	move    x:$B96,a
	tst     a
	ble     L053B
	clr     a               x:$B45,x0
	move    x0,x:$B55
	move    a1,x:$B9A
L053B
	move    #>$11,r0
	move    #$D,x0
	move    x0,x:(r0)+
	move    x:$B55,a
	move    x:$B45,x0
	sub     x0,a
	move    a1,x:(r0)+
	move    x:$B55,x0
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	clr     a               #$9,x0
	move    x0,x:>$1E
	move    x:>$1E,x0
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
	clr     a               x:$B7D,b
	tst     b               #$80,x1
	bne     L0570
	clr     b
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8020,x0,a
L0570
	clr     b
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8018,x0,a
	move    a1,x:(r0)+
	clr     a               x:$B7D,b
	tst     b
	bne     L0581
	clr     b
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8020,x0,a
L0581
	asr     #16,b,b
	add     x1,b
	move    b1,x0
	insert  #$8018,x0,a
	move    a1,x:(r0)+
	clr     a
	move    a1,x:(r0)+
	move    #>$11,r0
	move    x:$B96,a
	move    #$608,b
	rts
Sub0590
	move    x:$B45,r2
	movec   x:$B47,m2
	move    #$10,b
	move    #$0,x1
	move    #$B77,x0
	move    x0,x:>$0
	move    #>$0,x0
	move    x0,x:$B54
	move    #>$0,r1
	move    #$10,n0
	jsr     Sub0393
	move    #$B54,r1
	move    #$10,n0
	jsr     Sub0393
	move    #$B7B,r1
	move    #$2,n0
	jsr     Sub0393
	move    #$B7C,r1
	move    #$6,n0
	jsr     Sub0393
	move    #$4,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$5,n0
	jsr     Sub0393
	move    #$0,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$3,n0
	jsr     Sub0393
	move    #$B7D,r1
	move    #$3,n0
	jsr     Sub0393
	move    x:$B7D,a
	cmp     #$1,a
	beq     L05CE
	and     #$1,a
	beq     L05CE
	move    #$0,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$2,n0
	jsr     Sub0393
L05CE
	move    x:$B7D,a
	and     #$4,a
	beq     L05D9
	move    #$0,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$2,n0
	jsr     Sub0393
L05D9
	move    x:$B7D,a
	cmp     #$2,a
	bne     L05E1
	move    #$B4E,r1
	move    #$2,n0
	jsr     Sub0393
L05E1
	move    #$B7E,r1
	move    #$1,n0
	jsr     Sub0393
	move    #$B49,r1
	move    #$5,n0
	jsr     Sub0393
	move    #$B4C,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:$B4C,a
	tst     a
	beq     L05F5
	move    #$B4D,r1
	move    #$8,n0
	jsr     Sub0393
L05F5
	move    #$0,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	move    #$0,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	move    #$0,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	move    #$1,a0
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	clr     a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	clr     a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	clr     a
	move    a0,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	move    x1,x:$B56
	move    b,x:$B57
	move    r2,x:$B55
	movec   #$FFFF,m2
	rts
Sub062F
	clr     a
	move    a,x:>$2
	move    a,x:>$3
	move    a,x:>$4
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L0657
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),n0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$100,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:$B72,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    r6,x:$B41
	jsr     Sub03F1
	move    x:$B41,r6
	move    (r6)+
L0657
	move    x:$B7E,a
	tst     a
	beq     L0661
	move    #$7,n0
	move    #$489,r0
	move    #$B39,r5
	jsr     Sub03F1
L0661
	move    x:>$2,b
	tst     b
	beq     L0678
	move    #>$5,r2
	move    #$D0A,r6
	move    r2,a
	add     b,a             #$1,x0
	sub     #$3,b
	neg     b               a,r0
	dor     b1,L0671
	move    x0,x:(r0)+
L0671
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>$D,r6
	asl     #18,a,a
	move    a0,x:(r6)
L0678
	move    x:>$3,b
	tst     b
	beq     L068F
	move    #>$8,r2
	move    #$D0D,r6
	move    r2,a
	add     b,a             #$2,x0
	sub     #$3,b
	neg     b               a,r0
	dor     b1,L0688
	move    x0,x:(r0)+
L0688
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>$E,r6
	asl     #16,a,a
	move    a0,x:(r6)
L068F
	move    x:>$4,b
	tst     b
	beq     L06A5
	move    #>$B,r2
	move    #$D10,r6
	move    r2,a
	add     b,a             #$5,x0
	sub     #$2,b
	neg     b               a,r0
	dor     b1,L069F
	move    x0,x:(r0)+
L069F
	move    x:(r2)+,x0      y:(r6)+,y0
	mpy     y0,x0,a         x:(r2)+,x0      y:(r6)+,y0
	mac     y0,x0,a         x:>$F,r6
	asl     #16,a,a
	move    a0,x:(r6)
L06A5
	rts
Sub06A6
	move    x:$B55,r2
	movec   x:$B47,m2
	move    x:$B57,b
	move    x:$B56,x1
	move    #$B7F,r1
	move    x:$B97,n1
	move    #$1,n0
	jsr     Sub036F
	move    #$B84,r1
	move    x:$B97,n1
	move    #$1,n0
	jsr     Sub036F
	move    #$B4A,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:$B4A,a
	tst     a
	beq     L06C6
	move    #$B4B,r1
	move    #$8,n0
	jsr     Sub0393
L06C6
	clr     a
	move    a,x:>$1E
	move    #$B89,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:-(r1),a
	tst     a
	beq     L06D4
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
L06D4
	move    x:$B7D,a
	cmp     #>$2,a
	bne     L06EA
	move    #$10,x0
	move    x0,x:>$1E
	move    x:$B40,a
	tst     a
	bne     L06E6
	move    #>$1E,r1
	move    #$5,n0
	jsr     Sub0393
	bra     L06EA
L06E6
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
L06EA
	move    #$B8A,r1
	move    x:$B97,n1
	move    #$2,n0
	jsr     Sub036F
	move    x:$B7E,a
	tst     a
	beq     L06F8
	move    #$B8F,r1
	move    #$1,n0
	jsr     Sub0393
L06F8
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L070D
	move    #$B8A,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),a
	tst     a
	beq     L070C
	move    #$BA0,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    #$6,n0
	jsr     Sub0393
L070C
	move    (r6)+
L070D
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L0734
	move    #$B8A,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),a
	tst     a
	beq     L0733
	move    r6,x0
	move    #$1F,y0
	mpy     y0,x0,a         #>$0,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #$4,n0
	jsr     Sub03A3
	move    #$B91,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),n1
	move    #$7,n0
	jsr     Sub0381
	move    #$B61,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    #$2,n0
	jsr     Sub0393
L0733
	move    (r6)+
L0734
	move    x:$B7E,a
	tst     a
	beq     L0743
	move    x:$B8F,a
	tst     a
	beq     L0743
	move    #>$9B,r1
	move    #$4,n0
	jsr     Sub03A3
	move    #$2,n1
	move    #$7,n0
	jsr     Sub0381
L0743
	move    #$B90,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:-(r1),a
	tst     a
	beq     L0772
	move    #$2,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$2,n0
	jsr     Sub0393
	move    #$1,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$2,n0
	jsr     Sub0393
	move    #$1,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$2,n0
	jsr     Sub0393
	move    #$2,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$2,n0
	jsr     Sub0393
	move    #$7,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$3,n0
	jsr     Sub0393
L0772
	move    #$B6F,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:-(r1),a
	tst     a
	beq     L07A2
	move    #$B73,r1
	move    #$6,n0
	jsr     Sub0393
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L0792
	move    #$B74,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    #$4,n0
	jsr     Sub0393
	move    #$4,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$3,n0
	jsr     Sub0393
	move    (r6)+
L0792
	move    x:$B7E,a
	tst     a
	beq     L07A2
	move    #$B79,r1
	move    #$4,n0
	jsr     Sub0393
	move    #$4,a
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$3,n0
	jsr     Sub0393
L07A2
	clr     a               #>$1E,r1
	move    a,x:(r1)
	move    #$1,n0
	jsr     Sub0393
	bra     L07A8
L07A8
	move    x:$B40,a
	cmp     #$3,a
	bne     L07E0
	move    r2,a
	move    x:$B45,x0
	sub     x0,a            #$10,y0
	move    a,y1
	move    b,a
	neg     a               #$10,x0
	add     x0,a
	move    a,x0
	mpy     y1,y0,a         x:$B9D,y1
	asl     #23,a,a
	add     x0,a
	add     y1,a            x:$B67,x0
	tfr     x0,a            a,y1
	asl     #3,a,a
	move    x:$B9E,a        a,y0
	sub     y0,a            x:$B7A,x0
	sub     x0,a
	sub     y1,a
	tst     a
	ble     L07E0
	add     #$7,a
	move    x:$B67,x0
	asr     #3,a,a
	tfr     x0,a            a,x0
	add     x0,a
	move    a,x:$B67
	cmp     #$1FF,a
	ble     L07D3
	rts
L07D3
	move    x:$B71,a
	tfr     x0,a            a,x0
	asl     #3,a,a
	tfr     x0,a            a,x0
	add     x0,a
	move    a,x:$B71
	move    #$B6C,r0
	move    x:(r0),a
	sub     x0,a
	move    a,x:(r0)
L07E0
	move    #$B66,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:-(r1),a
	tst     a
	beq     L0867
	move    #$B67,r1
	move    #$9,n0
	jsr     Sub0393
	move    x:$B70,a
	tst     a
	ble     L084D
	move    #$1,x0
	move    x0,x:$B5B
	clr     a               #>$1E,r1
	move    a,x:(r1)
	move    #$1,n0
	jsr     Sub0393
	move    #$0,x0
	move    x0,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	move    x:$B5B,a
	add     #$1,a
	move    a,x:$B5B
	move    x:$B40,a
	cmp     #$3,a
	bne     L0828
	move    #$0,x0
	move    x0,x:>$1E
	move    b,a
	cmp     #$10,a
	beq     L0818
	move    x:$B5B,x0
	add     x0,a
	move    b,x0
	move    a,x:$B5B
	move    #>$1E,r1
	move    x0,n0
	jsr     Sub0393
L0818
	move    r2,a
	move    a,x:$B59
	move    #>$1E,r1
	move    #$10,n0
	jsr     Sub0393
	move    #>$1E,r1
	move    #$10,n0
	jsr     Sub0393
	move    x:$B5B,a
	add     #$20,a
	move    a,x:$B5B
L0828
	move    #$0,x0
	move    x0,x:>$1E
	move    x:$B70,a
	asl     #3,a,a
	move    x:$B5B,x0
	sub     x0,a
	asr     #3,a,a
	dor     a1,L083D
	move    #>$1E,r1
	move    #$8,n0
	jsr     Sub0393
	move    x:$B5B,a
	add     #$8,a
	move    a,x:$B5B
L083D
	move    x:$B70,a
	asl     #3,a,a
	move    x:$B5B,x0
	sub     x0,a
	move    #>$1E,r1
	move    a1,n0
	jsr     Sub0393
	move    x:$B67,a
	move    x:$B70,x0
	sub     x0,a
	bra     L085B
L084D
	move    x:$B67,a
	tst     a               #$0,a
	ble     L085B
	move    #$0,x0
	move    x0,x:>$1E
	move    #>$1E,r1
	move    #$8,n0
	jsr     Sub0393
	move    x:$B67,a
	sub     #$1,a
L085B
	tst     a
	beq     L0867
	dor     a1,L0867
	clr     a
	move    a,x:>$10
	move    #>$10,r1
	move    #$8,n0
	jsr     Sub0361
	nop
L0867
	move    x1,x:$B56
	move    b,x:$B57
	move    r2,x:$B55
	movec   #$FFFF,m2
	rts
Sub0870
	move    #$1,n1
	move    n1,x:>$2
	move    n1,x:>$3
	move    n1,x:>$4
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L0898
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),n0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$100,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:$B72,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    r6,x:$B41
	jsr     Sub048B
	move    x:$B41,r6
	move    (r6)+
L0898
	move    x:$B7E,a
	tst     a
	beq     L08A2
	move    #$7,n0
	move    #$489,r0
	move    #$B39,r5
	jsr     Sub048B
L08A2
	rts
Sub08A3
	move    x:$B55,r2
	movec   x:$B47,m2
	move    x:$B57,b
	move    x:$B56,x1
	move    #$0,x0
	move    x0,x:>$1E
L08AE
	move    x:$B6E,a
	cmp     #$10,a
	blt     L08BA
	sub     #$10,a
	move    a1,x:$B6E
	move    #>$1E,r1
	move    #$10,n0
	jsr     Sub0393
	bra     L08AE
L08BA
	tst     a
	beq     L08C0
	move    #>$1E,r1
	move    a1,n0
	jsr     Sub0393
L08C0
	clr     a
	move    a,x:>$1
	move    a,x:>$1E
	move    #>$1E,r1
	move    #$1,n0
	jsr     Sub0393
	move    #>$1,r1
	move    #$1,n0
	jsr     Sub0393
	move    #>$1E,r1
	move    #$10,n0
	jsr     Sub0393
	move    x1,x:$B56
	move    b,x:$B57
	move    r2,x:$B55
	movec   #$FFFF,m2
	move    x:$B55,a
	move    x:$B45,x0
	sub     x0,a
	move    a,x0
	move    #$10,x1
	mpy     x1,x0,a
	asl     #23,a,a
	move    x:$B9D,x0
	add     x0,a
	move    a,x:$B9D
	rts
Sub08E9
	move    x:$B40,a
	cmp     #$0,a
	bne     L08FC
	move    x:$B45,r0
	move    (r0)+
	movec   x:$B47,m0
	move    x:$B58,a
	sub     #$1,a
	clr     b               a,n0
	jsr     Sub03B3
	move    b1,x:$B5A
	movec   #$FFFF,m0
	bra     L0975
L08FC
	cmp     #$1,a
	beq     L0900
	cmp     #$2,a
	bne     L090E
L0900
	move    x:$B45,r0
	movec   x:$B47,m0
	clr     b               x:$B58,n0
	move    x:$B5A,b1
	jsr     Sub03B3
	move    b1,x:$B5A
	movec   #$FFFF,m0
	bra     L0975
L090E
	cmp     #$3,a
	bne     L0951
	move    x:$B59,a
	move    x:$B45,x0
	sub     x0,a
	add     #$1,a
	move    a,n0
	move    x0,r0
	movec   x:$B47,m0
	move    x:$B5A,b1
	jsr     Sub03B3
	lsl     #8,b
	move    x:$B59,r1
	move    b1,x:(r1)
	asr     #8,b,b
	move    x:$B9D,x0
	move    #$80000,x1
	mpy     x1,x0,a
	move    x:$B9B,x0
	tfr     x0,a            a,x0
	sub     x0,a
	move    n0,x0
	sub     x0,a
	move    x0,n2
	move    a,n0
	move    x:$B59,a
	add     #$1,a
	move    a,r0
	jsr     Sub03CA
	move    x:$B59,a
	add     #$1,a
	move    a,r0
	lsl     #8,b
	move    b1,x:(r0)
	asr     #8,b,b
	move    x:$B55,a
	move    x:$B45,x0
	sub     x0,a
	move    n2,x0
	sub     x0,a
	move    n0,x0
	sub     x0,a
	move    a,n0
	move    x:$B45,a
	add     x0,a
	move    n2,x0
	add     x0,a
	move    a,r0
	clr     b
	jsr     Sub03B3
	move    b1,x:$B5A
	movec   #$FFFF,m0
	bra     L0975
L0951
	cmp     #$4,a
	bne     L0961
	movec   x:$B47,m0
	move    x:$B45,r0
	move    x:$B58,n0
	move    x:$B5A,b
	jsr     Sub03B3
	move    b1,x:$B5A
	movec   #$FFFF,m0
	bra     L0975
L0961
	cmp     #$5,a
	bne     L0975
	movec   x:$B47,m0
	move    x:$B45,r0
	move    x:$B58,n0
	move    x:$B5A,b
	jsr     Sub03B3
	move    x:$B55,a
	sub     #$1,a
	move    a,r0
	lsl     #8,b
	move    b1,x:(r0)
	asr     #8,b,b
	movec   #$FFFF,m0
L0975
	rts
Sub0976
	move    #$12,a
	move    #$1,b
	move    #$390,n0
	move    #$0,n1
	move    #$100,r0
	jsr     >Sub0180
	tst     a
L0982
	bne     L0982
	rts
Sub0984
	move    a1,x:$FD
	move    x0,x:$FE
	move    r0,x:$FF
	tst     a
	bne     L099B
	move    #$C,a
	move    #$5DA,n0
	move    #$0,n1
	jsr     >Sub0180
	tst     a
L0994
	bne     L0994
	move    x:$FD,a
	move    x:$FF,r0
	move    x:$FE,x0
L099B
	tst     a               #$5DA,x1
	bne     L09A0
	move    x1,x:$B48
L09A0
	move    x0,n0
	move    x:$B48,a
	add     x0,a            a1,n1
	move    a1,x:$B48
	move    #$9,a
	move    #$2,b
	jsr     >Sub0180
	tst     a
L09AD
	bne     L09AD
	move    x:$FD,a
	cmp     #$5,a
	bne     L09BA
	move    #$C,a
	move    #$122,n0
	move    #$ADE,n1
	jsr     >Sub0180
L09BA
	move    #$16,a
	move    #$2,b
	move    #$0,n1
	move    #>$80,n0
	move    #$B40,r0
	jsr     >Sub0180
	tst     a
L09C6
	bne     L09C6
	rts
Sub09C8
	move    #$16,a
	move    #>$0,b
	move    #>$80,n0
	jsr     >Sub0180
	tst     a
L09D1
	bne     L09D1
	rts
