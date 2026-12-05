Sub0180	equ	$180
	org	p:$300
	dc	$D01B40		; add x0,a x0,x:(r3)+ y:(r4)+n4,y0
	dc	$000844
	dc	$020150
	dc	$72E809		; tfr a,b x:(r0+n0),n2
Entry0304
	move    x0,x:$95F
	move    r0,x:$962
	tst     b
	beq     L0310
	bsr     Sub0389
	bsr     Sub0AC5
	bsr     Sub0AFA
	bra     L0314
L0310
	bsr     Sub0AD0
	bsr     Sub0AEC
L0314
	bsr     Sub038D
	move    x:$962,r2
	move    #$FC2,r0
	move    x:(r2+5),n0
	move    #$0,x0
	move    x0,x:$960
	move    y:(r0+n0),a
	move    x:(r2+6),b
	tst     b
	beq     L0323
	add     #$1,a
L0323
	move    a1,x:$961
L0325
	move    x:$960,x0
	bsr     Sub03D9
	bsr     Sub0339
	move    x:$960,x0
	bsr     Sub0B0F
	move    x:$960,a
	add     #$1,a
	move    x:$961,x0
	move    a1,x:$960
	cmp     x0,a
	blt     L0325
	bsr     Sub0ADE
	rts
Sub0339
	move    x:$960,a
	move    x:$95F,x0
	insert  #$8020,x0,a
	move    a1,x:$93D
	move    x:$960,a
	tst     a
	bne     L037E
	move    x:$962,r2
	move    #$94D,r0
	move    #$80,x0
	dor     #$6,L034E
	move    x0,x:(r0)+
L034E
	move    x:(r2+5),a
	move    x:(r2+6),x0
	insert  #$101B,x0,a
	move    a1,x:$930
	clr     a               #$12,x0
	insert  #$5021,x0,a
	move    a1,x:$934
	move    x:(r2+8),a
	move    x:(r2+11),x0
	insert  #$1021,x0,a
	move    x:(r2+10),x0
	insert  #$1022,x0,a
	move    x:(r2+9),x0
	insert  #$1023,x0,a
	move    a1,x:$935
	clr     a
	move    x:(r2+18),x0
	insert  #$201A,x0,a
	move    a1,x:$941
	move    x:(r2+7),x0
	move    x0,x:$942
	clr     a
	move    x:(r2+14),x0
	insert  #$1018,x0,a
	move    x:(r2+12),x0
	insert  #$1019,x0,a
	move    a1,x:$93E
	move    x:(r2+15),x0
	move    x0,x:$940
	move    x:(r2+13),x0
	move    x0,x:$93F
L037E
	clr     a               #$92C,r0
	move    #$10,b
	bsr     Sub062B
	move    #>$0,x0
	cmp     x0,a
L0387
	bgt     L0387
	rts
Sub0389
	clr     b               #$0,r0
	bsr     Sub062B
	rts
Sub038D
	move    #$15,x0
	move    x0,x:$92C
	move    #$94D,x0
	move    x0,x:$92D
	move    #$959,x0
	move    x0,x:$92E
	move    #$953,x0
	move    x0,x:$92F
	move    #$FFFF,x0
	move    x0,x:$933
	move    #$941,x0
	move    x0,x:$936
	move    #$0,x0
	move    x0,x:$931
	move    x0,x:$932
	move    x0,x:$937
	move    x0,x:$938
	move    x0,x:$939
	move    x0,x:$93A
	move    x0,x:$93B
	move    x0,x:$93C
	move    #$947,r0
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
	move    #$959,r0
	move    #$1,x0
	dor     #$6,L03D1
	move    x0,x:(r0)+
L03D1
	move    #$953,r0
	move    #$FFFF,x0
	dor     #$6,L03D8
	move    x0,x:(r0)+
L03D8
	rts
Sub03D9
	move    x:$962,r2
	move    #$3,x1
	move    x:(r2+5),y0
	mpy     x1,y0,a
	move    #$F92,r2
	move    a0,a
	add     x0,a
	move    #>$80,r0
	move    a1,n2
	move    #$100,n0
	move    #$7,a
	move    y:(r2+n2),n1
	jsr     Sub0180
	tst     a
L03ED
	bne     L03ED
	rts
Sub03EF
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
	dor     n0,L0409
	rnd     b               x:(r1)+,x1
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	add     x1,b            x:(r0)+,a       a,y:(r5)
	rnd     b               y:(r1),y1
	subl    b,a
	move    b,x:(r4)+       y:(r0),b
	add     y1,b            a,x:(r5)+       y:(r0),a
L0409
	move    n0,a
	asr     a               r1,r0
	move    a1,n0
	move    r0,r4
	lua     (r0)+n0,r1
	move    r1,r5
	move    y:(r0),b
	move    y:(r1),y1
	add     y1,b            y:(r0),a
	dor     n0,L041C
	rnd     b               x:(r1)+,x1
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	add     x1,b            x:(r0)+,a       a,y:(r5)
	rnd     b               y:(r1),y1
	subl    b,a
	move    b,x:(r4)+       y:(r0),b
	add     y1,b            a,x:(r5)+       y:(r0),a
L041C
	move    r1,r0
	move    r0,r4
	lua     (r0)+n0,r1
	move    r1,r5
	move    y:(r0),b
	move    x:(r1),x1
	sub     x1,b            y:(r0),a
	dor     n0,L042D
	rnd     b               y:(r1)+,y1
	subl    b,a
	move    x:(r0),b        b,y:(r4)
	add     y1,b            x:(r0)+,a       a,y:(r5)
	rnd     b               x:(r1),x1
	subl    b,a
	move    b,x:(r4)+       y:(r0),b
	sub     x1,b            a,x:(r5)+       y:(r0),a
L042D
	move    n0,a
	asr     a               #$2,n2
	move    r1,r0
	move    a1,n1
L0431
	move    r0,r1
	move    n1,r2
	move    r0,r4
	move    #$F52,r6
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
	dor     n2,L0462
	dor     r2,L044B
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,y0,b        x:(r1),x1
	macr    x0,y1,b         x:(r0)+,a       a,y:(r5)
	subl    b,a             b,x:(r4)+       y:(r0),b
	mac     -x1,x0,b        y:(r1)+,y1
	macr    -y1,y0,b        a,x:(r5)+       y:(r0),a
L044B
	move    (r1)+n1
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,y0,b        x:(r0)+n0,a     a,y:(r5)
	macr    x0,y1,b         x:(r1),x1
	subl    b,a             b,x:(r4)+n4     y:(r0),b
	mac     x1,y0,b         y:(r1)+,y1
	macr    -x0,y1,b        a,x:(r5)+n5     y:(r0),a
	dor     r2,L045A
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,x0,b        x:(r1),x1
	macr    -y1,y0,b        x:(r0)+,a       a,y:(r5)
	subl    b,a             b,x:(r4)+       y:(r0),b
	mac     x1,y0,b         y:(r1)+,y1
	macr    -x0,y1,b        a,x:(r5)+       y:(r0),a
L045A
	move    (r1)+n1
	subl    b,a             x:(r0),b        b,y:(r4)
	mac     -x1,x0,b        x:(r0)+n0,a     a,y:(r5)
	macr    -y1,y0,b        x:(r1),x1       y:(r6)+,y0
	move    y:(r6)+,x0
	subl    b,a             b,x:(r4)+n4     y:(r0),b
	mac     -x1,x0,b        y:(r1)+,y1
	macr    -y1,y0,b        a,x:(r5)+n5     y:(r0),a
L0462
	move    n1,b
	asr     b               n2,a
	asl     a
	move    b1,n1
	move    a1,n2
	brclr   #0,b1,L0431
	move    #$2,n0
	move    r0,r4
	move    n0,n4
	move    n2,r2
	move    #$F52,r6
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
	dor     r2,L048F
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
L048F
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
Sub049E
	move    #$FFFFFE,n1
	move    #$FFFFFC,n5
	move    r4,r6
	dor     n2,L04BE
	move    x:(r1)+,x0      y:(r5)+,y0
	dor     n6,L04B1
	mpy     -y0,x0,a        x:(r1),x1
	mac     -y0,x0,a        x0,x:(r1)+      y:(r5)+,y0
	mac     -x1,y0,a        x:(r0)+n0,x0    y:(r5)+,y0
	mac     y0,x0,a         x:(r1),x1       y:(r5)+,y0
	mac     x1,y0,a         x0,x:(r1)+
	mac     x1,y0,a         x:(r1),x0       y:(r5)+n5,y0
	macr    y0,x0,a         x1,x:(r1)+n1
	move    a,x0            y:(r5)+,y0
	move    x0,x:(r4)+n4
L04B1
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
L04BE
	rts
Sub04BF
	move    #$FFFFFE,n1
	move    #$FFFFFC,n5
	move    r4,r6
	dor     n2,L04E6
	move    x:(r2)+,b
	move    x:(r2)-,b0
	move    x:(r1)+,x0      y:(r5)+,y0
	dor     n6,L04D5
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
L04D5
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
L04E6
	rts
Sub04E7
	move    x:(r0)+n0,x0
	mpy     x1,x0,a
	sub     b,a             x:(r0)+n0,x0
	rnd     a
	dor     n6,L04F1
	mpy     x1,x0,a         a,x:(r4)+n4     a,y0
	mac     y1,y0,b         x:(r0)+n0,x0
	sub     b,a
	rnd     a
L04F1
	move    a,x:(r4)        a,y0
	mac     y1,y0,b
	rts
Sub04F4
	clr     a               x:(r0)+n0,y0
	mpyr    x1,y0,a
	dor     n6,L04FA
	move    x:(r0)+n0,y0
	mpyr    x1,y0,a         a,x:(r4)+n4
L04FA
	move    a,x:(r4)
	rts
Sub04FC
	move    #$40,n1
	move    n1,n5
	move    (r1)+n1
	move    (r5)+n5
	lua     (r1)-,r2
	lua     (r5)-,r6
	dor     n1,L0507
	move    x:(r1)+,y0
	move    x:(r2)-,x0      y0,y:(r5)+
	move    x0,x:(r6)-
L0507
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
	dor     #$3F,L051E
	mpy     -y0,x0,a        x:(r2)+n2,x1    y:(r6)+n6,y1
	macr    y1,x1,a         b,x:(r5)+
	mpy     x0,y1,b         a,x:(r1)+
	macr    x1,y0,b         x:(r0)+n0,x0    y:(r4)+n4,y0
L051E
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
	dor     #$3F,L053C
	mpy     -y0,x0,a        x:(r2)+n2,x1    y:(r6)+n6,y1
	macr    y1,x1,a         b,y:-(r5)
	mpy     x0,y1,b         a,x:-(r1)
	macr    x1,y0,b         x:(r0)+n0,x0    y:(r4)+n4,y0
L053C
	move    b,y:-(r5)
	rts
Sub053E
	move    x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r0)+,y0
	macr    x1,y0,b
	mpy     y1,y0,a         b,y:(r4)
	dor     n2,L054A
	macr    -x1,x0,a        x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r0)+,y0
	macr    x1,y0,b         a,x:(r4)+
	mpy     y1,y0,a         b,y:(r4)
L054A
	macr    -x1,x0,a
	move    a,x:(r4)+
	rts
Sub054D
	move    x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r1),y0
	macr    x1,y0,b
	mpy     y1,y0,a         y:(r0)+,y0
	macr    -x1,x0,a        x:(r1)+,x0
	mpy     x0,y1,b         b,y:(r4)
	macr    x1,y0,b         a,x:(r4)+
	mpy     y1,y0,a         b,y:(r5)
	dor     n2,L0561
	macr    -x1,x0,a        x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x0,y1,b         y:(r1),y0
	macr    x1,y0,b         a,x:(r5)+
	mpy     y1,y0,a         y:(r0)+,y0
	macr    -x1,x0,a        x:(r1)+,x0
	mpy     x0,y1,b         b,y:(r4)
	macr    x1,y0,b         a,x:(r4)+
	mpy     y1,y0,a         b,y:(r5)
L0561
	macr    -x1,x0,a
	move    a,x:(r5)+
	rts
Sub0564
	move    x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x1,x0,b         y:(r0)+n0,y0
	macr    y1,y0,b
	mpy     x1,y0,a         b,x:(r5)+n5
	dor     n2,L0570
	macr    -x0,y1,a        x:(r0),x0       y:(r6)+,y1
	move    y:(r2)+,x1
	mpy     x1,x0,b         y:(r0)+n0,y0
	macr    y1,y0,b         a,x:(r4)+n4
	mpy     x1,y0,a         b,x:(r5)+n5
L0570
	macr    -x0,y1,a
	move    a,x:(r4)+n4
	rts
Sub0573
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
	dor     n2,L0589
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
L0589
	move    a,x:(r4)+n4
	rts
Sub058B
	move    x:(r0)+,a
	dor     n1,L0594
	clb     a,b
	neg     b
	tst     a               n5,x0
	teq     x0,b
	move    x:(r0)+,a
	move    b,x:(r1)+
L0594
	move    (r0)-
	rts
Sub0596
	move    #$1,y0
	move    n5,a
	cmp     y0,a            r1,r5
	beq     L05A7
	move    r5,r4
	dor     n4,L05A6
	move    #$7FFFFF,a
	dor     n5,L05A5
	move    x:(r4)+,x0
	cmp     x0,a
	tgt     x0,a
L05A5
	move    a1,x:(r5)+n5
L05A6
	move    r1,r5
L05A7
	move    n2,b
	tst     b               x:(r2),a
	bne     L05AF
	move    #$F,x0
	cmp     x0,a
	tgt     x0,a
	move    a1,x:(r2)
L05AF
	move    a1,x1
	dor     n4,L05B5
	move    x:(r5),a
	sub     x1,a            a1,x1
	move    a1,x:(r5)+n5
L05B5
	move    r1,r5
	tfr     y0,b            n4,y1
	move    #$2,x1
L05B9
	move    x:(r5),a
	cmp     x1,a            #$FFFFFE,x1
	bgt     L05D3
	cmp     x1,a            #$2,x1
	blt     L05D0
	add     y0,b            (r5)+n5
	cmp     y1,b
	bgt     L05EF
	blt     L05B9
L05C4
	move    x:(r5),a
	cmp     x1,a            #$FFFFFE,x1
	bgt     L05DA
	cmp     x1,a            #$2,x1
	blt     L05D0
	add     y0,b            (r5)+n5
	cmp     y1,b
	bgt     L05EF
	blt     L05B9
	beq     L05C4
L05D0
	sub     y0,b            (r5)-n5
	beq     L05DE
	move    x:(r5),a
L05D3
	sub     y0,a
	move    a1,x:(r5)+n5
	move    x:(r5),a
	add     y0,a            #$2,x1
	move    a1,x:(r5)-n5
	bra     L05B9
L05DA
	sub     y0,a            #$2,x1
	move    a1,x:(r5)
	bra     L05C4
L05DE
	move    n2,a
	tst     a               (r5)+n5
	beq     L05E7
	move    x:(r2),a
	sub     y0,a
	move    a1,x:(r2)
	move    x:(r5),a
	add     y0,a
	move    a1,x:(r5)
L05E7
	move    x:(r2),a
	sub     y0,a
	move    a1,x:(r2)
	move    x:(r5),a
	add     y0,a            #$2,x1
	add     y0,b            a1,x:(r5)
	bra     L05B9
L05EF
	move    r1,r5
	move    x:(r2),x1
	dor     n4,L05F7
	move    x:(r5),a
	add     x1,a
	move    a1,x1
	move    a1,x:(r5)+n5
L05F7
	move    n5,a
	cmp     y0,a            r1,r5
	beq     L0602
	move    r5,r4
	dor     n4,L0602
	move    x:(r5)+n5,x0
	dor     n5,L0601
	move    x0,x:(r4)+
L0601
	nop
L0602
	rts
Sub0603
	move    x:$B41,x0
	move    x:$B97,a
	cmp     x0,a
	beq     L061B
	move    x0,r6
	move    #$180,r0
	move    #$241,r1
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r2
	move    x:(r2),n1
	dor     n1,L061A
	move    x:(r1)+,x0
	move    x:(r0),a
	asl     x0,a,a
	move    a1,x:(r0)+
L061A
	bra     L062A
L061B
	move    x:$B7E,a
	tst     a
	beq     L062A
	move    #$235,r0
	move    #$2F6,r1
	move    #$7,n1
	dor     n1,L062A
	move    x:(r1)+,x0
	move    x:(r0),a
	asl     x0,a,a
	move    a1,x:(r0)+
L062A
	rts
Sub062B
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m4
	movec   m0,m5
	movec   m0,m6
	andi    #$F3,mr
	move    #>$0,x0
	cmp     x0,b
	beq     L0642
	move    #$10,x0
	cmp     x0,b
	beq     >L064B
	move    #$0,r0
	move    #>$0,a
	move    #$FFFFFF,b
	rts
L0642
	clr     a
	move    a,x:$912
	move    #$0,r0
	move    #>$0,a
	move    #$608,b
	rts
L064B
	bsr     Sub0687
	bsr     >Sub06E2
	move    x:$B96,a
	tst     a
	bgt     L0684
	bsr     >Sub0716
	move    x:$B96,a
	tst     a
	bgt     L0684
	bsr     Sub07C6
	bsr     Sub080B
	bsr     Sub0850
	move    #$0,x0
	move    x0,x:$92B
	move    x:$B41,a
	move    x:$B97,x0
	cmp     x0,a
	beq     L066F
	bsr     Sub07AD
	bsr     Sub0884
	move    b1,x:$92B
	bsr     Sub0970
L066F
	bsr     Sub098A
	bsr     Sub099B
	bsr     Sub09F8
	bsr     Sub09B6
	move    x:$B41,a
	tst     a
	bseq    Sub0AA6
	bsr     Sub0A0A
	bsr     Sub0A39
	bsr     Sub0A56
	bsr     >Sub0603
L0684
	clr     a
	clr     b               a0,r0
	rts
Sub0687
	move    (r0)+
	move    x:(r0)+,x0
	move    x0,x:$B42
	move    x:(r0)+,x0
	move    x0,x:$B43
	move    x:(r0)+,x0
	move    x0,x:$B44
	move    x:(r0)+,b
	extractu #$2024,b,a
	move    a0,x:$B7B
	extractu #$101B,b,a
	move    a0,x:$B7E
	extractu #$3018,b,a
	move    a0,x:$B7D
	move    x:(r0)+,x0
	move    x0,x:$B45
	move    x:(r0)+,x0
	move    x0,x:$B46
	move    x:(r0)+,x0
	move    x0,x:$B47
	move    x:(r0)+,b
	extractu #$6020,b,a
	move    a0,x:$B7C
	move    x:(r0)+,b
	extractu #$1023,b,a
	move    a0,x:$23D
	extractu #$1022,b,a
	move    a0,x:$23E
	extractu #$1021,b,a
	move    a0,x:$23F
	extractu #$4018,b,a
	move    a0,x:$240
	move    x:(r0)+,r1
	move    #$6,n0
	move    (r0)+n0
	move    x:(r1)+,b
	extractu #$201A,b,a
	move    a0,x:$B4E
	move    x:(r1)+,b
	and     #$1F,b
	move    b,x:$B49
	move    x:(r0)+,b
	extractu #$8018,b,a
	move    a0,x:$B41
	extractu #$8020,b,a
	move    a0,x:$B40
	move    x:(r0)+,b
	extractu #$1018,b,a
	move    a0,x:$B4C
	extractu #$1019,b,a
	move    a0,x:$B4A
	move    x:(r0)+,b
	move    b,x:$B4B
	move    x:(r0),b
	move    b,x:$B4D
	rts
Sub06E2
	move    #>$0,x0
	move    x0,x:$B96
	move    x:$240,a
	move    #$9,x0
	cmp     x0,a
	tfr     x0,a            ifgt
	move    a1,x:$240
	move    x:$B49,a
	move    #$1F,x0
	cmp     x0,a            #>$0,x1
	tfr     x0,a            ifgt
	cmp     x1,a
	tfr     x1,a            iflt
	move    a1,x:$B49
	move    x:$B7D,a
	move    #$7,x0
	cmp     x0,a            #$6,x1
	beq     L0713
	cmp     x1,a            #$3,x0
	beq     L0713
	cmp     x0,a            #$2,x1
	beq     L0713
	cmp     x1,a            #$4,x0
	beq     L0713
	cmp     x0,a            #$5,x1
	beq     L0713
	cmp     x1,a            #$1,x0
	beq     L0713
	move    #$2,x0
	move    x0,x:$B96
L0713
	move    a1,x:$B7D
	rts
Sub0716
	move    x:$912,a
	move    #$20765,x0
	cmp     x0,a
	bne     L0721
	move    x:$B40,a
	tst     a
	beq     L075D
	rts
L0721
	clr     a               #$4FD,r0
	dor     #$6,L0727
	move    a1,x:(r0)+
	move    a1,x:(r0)+
L0727
	clr     a               #$5A8,r0
	dor     #$5,L072C
	move    a1,x:(r0)+
L072C
	clr     a               #$57B,r0
	dor     #$28,L0731
	move    a1,x:(r0)+
L0731
	clr     a               #$5AE,r0
	dor     #$5A,L0736
	move    a1,x:(r0)+
L0736
	clr     a               #$608,r0
	dor     #$5,L073B
	move    a1,x:(r0)+
L073B
	clr     a               #$60D,r0
	dor     #$5,L0740
	move    a1,x:(r0)+
L0740
	clr     a               #$509,r0
	dor     #$10,L0745
	move    a1,x:(r0)+
L0745
	clr     a               #$519,r0
	dor     #$8,L074A
	move    a1,x:(r0)+
L074A
	clr     a               #$521,r0
	dor     #$3C,L074F
	move    a1,x:(r0)+
L074F
	clr     a               #$55D,r0
	dor     #$1E,L0754
	move    a1,x:(r0)+
L0754
	clr     a               #$612,r0
	dor     #$300,L0759
	move    a1,x:(r0)+
L0759
	move    #$20765,x0
	move    x0,x:$912
L075D
	move    #>$0,x0
	move    x0,x:$B96
	move    #$FC2,r1
	move    x:$B7D,n1
	move    x:$B7E,x0
	move    y:(r1+n1),a
	add     x0,a            a1,x:$B97
	move    a1,x:$B98
	clr     b               x:$B97,x0
	clr     a               #$5,b1
	cmp     x0,b            #$2,a1
	blt     L07AA
	clr     b               x:$B98,x0
	clr     a               #$6,b1
	cmp     x0,b            #$2,a1
	blt     L07AA
	move    x:$B7C,a
	lsr     a
	move    a1,x:$B99
	clr     b               x:$B7B,x0
	clr     a               #$3,b1
	cmp     x0,b            #$4,a1
	blt     L07AA
	clr     b               x:$B99,x0
	clr     a               #$13,b1
	cmp     x0,b            #$3,a1
	blt     L07AA
	move    x:$B7C,a
	sub     #>$24,a
	move    a,n2
	move    x:$B7B,x0
	move    #$6,y0
	mpy     y0,x0,a         n2,x0
	asl     #23,a,a
	add     x0,a            #$F4C,x0
	add     x0,a
	move    a1,r1
	move    y:(r1),a
	asr     a               a,b
	asr     a               a1,x0
	asr     a
	add     x0,a            b,x:$B9A
	move    a1,x1
	sub     x1,b            b,x0
	move    #$8,y0
	mpy     y0,x0,a         b1,y1
	mpy     x1,y0,b         a0,x:$B9D
	move    x1,x:$B9B
	mpy     y1,y0,a         b0,x:$B9E
	move    y1,x:$B9C
	move    a0,x:$B9F
	bra     L07AC
L07AA
	move    a1,x:$B96
L07AC
	rts
Sub07AD
	move    #$914,a
	move    x:$B41,x0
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
	move    #$B61,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)
	rts
Sub07C6
	move    x:$B7D,x0
	move    #$6,y0
	mpy     y0,x0,a         x:$B41,x0
	asl     #23,a,a
	add     x0,a            #$F92,x0
	add     x0,a
	move    a1,r4
	move    x:$B44,a
	move    y:(r4),x0
	add     x0,a
	move    a1,r1
	movec   x:(r1),m0
	move    x:$B42,a
	move    y:(r4),x0
	add     x0,a
	move    a1,r1
	move    x:$B43,a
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
	move    #$2FD,r4
	move    #$1,n4
	move    #$FF,n6
	move    #$3FF7CF,x1
	move    x:$23F,a
	tst     a
	beq     L0807
	move    x:$B41,a
	asl     a               #$4FD,x0
	add     x0,a
	move    a1,r1
	move    #$347,y1
	move    x:(r1)+,b
	move    x:(r1)-,b0
	jsr     Sub04E7
	move    b1,x:(r1)+
	move    b0,x:(r1)
	bra     L0808
L0807
	jsr     Sub04F4
L0808
	movec   #$FFFF,m0
	rts
Sub080B
	move    x:$B41,a
	move    x:$B97,x0
	cmp     x0,a
	beq     L083D
	move    x:$23D,a
	tst     a
	beq     L084F
	move    #$2FD,r0
	move    r0,r4
	move    #$1,n0
	move    n0,n4
	move    x:$B41,x0
	move    #$C,y0
	mpy     y0,x0,a         #$521,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    x:$B41,x0
	move    #$6,y0
	mpy     y0,x0,a         #$55D,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r2
	move    x:$240,a
	sub     #>$7,a
	move    a,n2
	move    n2,x0
	move    #$F,y0
	mpy     y0,x0,a         #$814,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    #$3,n2
	move    #$FF,n6
	jsr     Sub049E
	bra     L084F
L083D
	move    x:$23E,a
	tst     a
	beq     L084F
	move    #$2FD,r0
	move    r0,r4
	move    #$1,n0
	move    n0,n4
	move    #$509,r1
	move    #$519,r2
	move    #$800,r5
	move    #$4,n2
	move    #$FF,n6
	jsr     Sub04BF
L084F
	rts
Sub0850
	move    x:$B7D,x0
	move    #$6,y0
	mpy     y0,x0,a         x:$B41,x0
	asl     #23,a,a
	add     x0,a            #$F92,x0
	add     x0,a
	move    a1,r1
	move    y:(r1),x0
	move    x0,x:$913
	move    #$2FD,r1
	clr     a
	clr     b               x:(r1)+,x0
	dor     #$100,L0867
	cmpm    x0,a
	tlt     x0,a
	mac     x0,x0,b         x:(r1)+,x0
L0867
	move    #$5A8,r0
	move    x:$B41,n0
	asl     a
	abs     a               x:(r0+n0),x0
	cmpm    x0,a            a,x:(r0+n0)
	tlt     x0,a
	move    a,y1
	move    #$914,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    y1,x:(r0)
	asr     #8,b,b
	move    x:$B41,x0
	move    #$2,y0
	mpy     y0,x0,a         #$91A,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)+
	move    b0,x:(r0)
	rts
Sub0884
	move    #$2FD,r0
	move    #$3FD,r4
	move    #$1,n0
	move    n0,n4
	move    x:$B41,x0
	move    #$8,y0
	mpy     y0,x0,a         #$57B,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #$8A2,r5
	move    #$2,n2
	move    #$FF,n6
	jsr     Sub049E
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$E,n0
	move    #$3FD,r1
	move    (r0)+n0
	dor     #$4,L08AF
	clr     a
	dor     #$40,L08AD
	move    x:(r1)+,x0
	cmpm    x0,a
	tlt     x0,a
L08AD
	abs     a
	move    a,x:(r0)+
L08AF
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$8,n0
	move    #$2,b
	move    (r0)+n0
	move    #$6,n0
	dor     #$2,L08C9
	move    r0,r1
	lua     (r0)+n0,r2
	dor     b1,L08C8
	move    x:(r2)+,x0
	move    x:(r2)+,a
	cmp     x0,a
	tlt     x0,a
	move    a,x:(r1)+
L08C8
	asr     b               (r0)-n0
L08C9
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$6,n0
	move    #$8AF,r2
	move    #$2,n1
	clr     b               #$1,x1
	move    x1,y0
	dor     #$3,L08E7
	move    r0,r1
	move    y:(r2)+,y1
	move    (r1)+n1
	move    x:(r1)-,x0
	dor     y0,L08E4
	mpy     x0,y1,a         x:(r1)+n1,x0
	cmp     x0,a            x:(r1)-,x0
	tgt     x1,b
L08E4
	move    y0,a
	asl     a               (r0)+n0
	move    a1,y0
L08E7
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$2,n0
	move    #$3200,x0
	move    x:(r0+n0),a
	cmp     x0,a
	clr     b               iflt
	move    x:$B41,x0
	move    #$2,y0
	mpy     y0,x0,a         #$91A,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #$608,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    x:(r1),x0
	move    #$7FFFFF,y0
	mpy     y0,x0,a         x:(r0),x0
	cmp     x0,a
	clr     b               iflt
	move    #$926,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$6,n0
	move    #$8AC,r2
	move    #$2,n1
	clr     b               x1,y0
	dor     #$3,L092E
	move    r0,r1
	move    y:(r2)+,y1
	move    (r1)+n1
	move    x:(r1)-,x0
	dor     y0,L092B
	mpy     x0,y1,a         x:(r1)+n1,x0
	cmp     x0,a            x:(r1)-,x0
	tgt     x1,b
L092B
	move    y0,a
	asl     a               (r0)+n0
	move    a1,y0
L092E
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$2,n0
	move    #$3200,x0
	move    x:(r0+n0),a
	cmp     x0,a
	clr     b               iflt
	move    x:$B41,x0
	move    #$2,y0
	mpy     y0,x0,a         #$91A,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #$608,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    x:(r1),x0
	move    #>$400000,y0
	mpy     y0,x0,a         x:(r0),y0
	cmp     y0,a            x0,x:(r0)
	clr     b               iflt
	move    #$B7F,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    b1,x:(r0)
	move    x:$B41,x0
	move    #$12,y0
	mpy     y0,x0,a         #$5AE,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$6,n0
	move    x1,a
	dor     #$3,L096F
	move    r0,r1
	move    a1,n1
	move    r0,r2
	move    (r1)+n1
	move    x:(r1)+,x0
	move    x0,x:(r2)+
	move    x:(r1)+,x0
	move    x0,x:(r2)+
	asl     a               (r0)+n0
L096F
	rts
Sub0970
	move    #$B7F,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    #$60D,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r1
	move    #$B84,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r2
	clr     b               x:(r0),x0
	move    x:(r1),a
	or      x0,a            #$1,x1
	teq     x1,b
	move    b,x:(r2)
	move    x0,x:(r1)
	rts
Sub098A
	move    #$2FD,r0
	move    x:$B41,x0
	move    #$80,y0
	mpy     y0,x0,a         #$612,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    #$8B2,r4
	move    #>$0,r5
	jsr     Sub04FC
	rts
Sub099B
	move    x:$92B,a
	tst     a
	beq     L09AC
	move    #>$0,r0
	move    #>$40,r1
	move    r0,r4
	move    r1,r5
	move    #$AB2,r2
	move    #$AF2,r6
	move    #$3F,n2
	jsr     Sub054D
	bra     L09B5
L09AC
	move    #>$0,r0
	move    r0,r4
	move    #$9B2,r2
	move    #$A32,r6
	move    #$7F,n2
	jsr     Sub053E
L09B5
	rts
Sub09B6
	movec   #$0,m0
	movec   m0,m1
	move    x:$92B,a
	tst     a
	beq     L09D0
	move    #>$0,r0
	move    #>$40,r1
	move    #$3FD,r4
	move    #$4FC,r5
	move    #$AB2,r2
	move    #$AF2,r6
	move    #$20,n0
	move    n0,n1
	move    #$3F,n2
	move    #$3,n4
	move    #$FFFFFD,n5
	jsr     Sub0573
	bra     L09E0
L09D0
	move    #>$0,r0
	move    #$3FD,r4
	move    #$4FC,r5
	move    #$9B2,r2
	move    #$A32,r6
	move    #$40,n0
	move    #$7F,n2
	move    #$2,n4
	move    #$FFFFFE,n5
	jsr     Sub0564
L09E0
	movec   #$FFFF,m0
	movec   m0,m1
	move    x:$B41,a
	move    x:$B97,x0
	cmp     x0,a            #$3FD,r0
	beq     L09F1
	move    #$180,r1
	dor     #$B5,L09F0
	move    x:(r0)+,x0
	move    x0,x:(r1)+
L09F0
	bra     L09F7
L09F1
	move    #$235,r1
	dor     #$7,L09F7
	move    x:(r0)+,x0
	move    x0,x:(r1)+
L09F7
	rts
Sub09F8
	move    x:$92B,a
	tst     a
	beq     L0A05
	move    #>$0,r0
	move    #$40,n0
	jsr     Sub03EF
	move    #>$40,r0
	move    #$40,n0
	jsr     Sub03EF
	bra     L0A09
L0A05
	move    #>$0,r0
	move    #$80,n0
	jsr     Sub03EF
L0A09
	rts
Sub0A0A
	move    x:$B97,a
	move    x:$B41,x0
	cmp     x0,a            #$1,x1
	beq     L0A13
	bsr     Sub0A1E
	bra     L0A15
L0A13
	move    x1,x:$B8F
L0A15
	move    #$B7F,r0
	move    #$5A3,r1
	dor     #$5,L0A1D
	move    x:(r0)+,x0
	move    x0,x:(r1)+
L0A1D
	rts
Sub0A1E
	move    #$3,b0
	move    x:$B41,n0
	move    #$B7F,r0
	move    x:(r0+n0),a
	cmp     #$1,a
	beq     L0A35
	move    #$926,r0
	move    x:(r0+n0),a
	cmp     #$1,a
	beq     L0A35
	move    x:$B40,a
	cmp     #$0,a
	beq     L0A34
	move    #$5A3,r0
	move    x:(r0+n0),a
	cmp     #$1,a
	beq     L0A35
L0A34
	move    #$2,b0
L0A35
	move    #$B8A,r0
	move    b0,x:(r0+n0)
	rts
Sub0A39
	move    #$18,n5
	move    x:$B41,x0
	move    x:$B97,a
	cmp     x0,a            #$180,r0
	beq     L0A4C
	move    x0,r6
	move    #$241,r1
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r2
	move    x:(r2),n1
	jsr     Sub058B
	bra     L0A55
L0A4C
	move    x:$B7E,a
	tst     a               #$235,r0
	beq     L0A55
	move    #$2F6,r1
	move    #$7,n1
	jsr     Sub058B
L0A55
	rts
Sub0A56
	move    x:$B41,x0
	move    x:$B97,a
	cmp     x0,a            #$241,r1
	beq     L0A95
	move    #$B8A,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    #$BA5,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r2
	move    x:(r0),a
	move    x:(r2),n1
	move    a1,r4
	move    r1,r6
	move    #$B5C,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r0
	move    #$B91,a
	move    x:$B41,x0
	add     x0,a
	move    a1,r2
	move    n1,a
	sub     #$1,a
	move    y:(r4+3862),x0
	move    a1,x1
	mpyr    -x1,x0,b        #$1,y1
	move    y:(r4+3858),x0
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
	jsr     Sub0596
	bra     L0AA5
L0A95
	move    x:$B7E,a
	tst     a               #$B8F,r0
	beq     L0AA5
	move    #$2F6,r1
	move    #$7,n1
	move    r1,r6
	move    r1,r2
	move    (r1)+
	move    #$0,n2
	move    #$6,n4
	move    y:$F13,n5
	jsr     Sub0596
L0AA5
	rts
Sub0AA6
	move    x:$240,a
	asl     #2,a,a
	move    a,y1
	move    #$3,y0
	mpy     y1,y0,a
	asl     #23,a,a
	add     #$49,a
	move    a,y0
	move    #$BA0,r1
	move    #$BA5,r2
	move    x:$B97,x1
	dor     x1,L0ABB
	move    y1,x:(r1)+
	move    y0,x:(r2)+
L0ABB
	move    #$1,b
	move    x:$B40,a
	tst     a
	beq     L0AC2
	clr     b
L0AC2
	move    b,x:$B90
	rts
Sub0AC5
	move    #$F,a
	move    #>$0,b
	move    #$416,n0
	jsr     >Sub0180
	tst     a
L0ACE
	bne     L0ACE
	rts
Sub0AD0
	move    #$F,a
	move    #$1,b
	move    #$4FD,r0
	move    #$416,n0
	move    #$0,n1
	jsr     >Sub0180
	tst     a
L0ADC
	bne     L0ADC
	rts
Sub0ADE
	move    #$F,a
	move    #$2,b
	move    #$4FD,r0
	move    #$416,n0
	move    #$0,n1
	jsr     >Sub0180
	tst     a
L0AEA
	bne     L0AEA
	rts
Sub0AEC
	move    #$16,a
	move    #$1,b
	move    #$0,n1
	move    #>$80,n0
	move    #$B40,r0
	jsr     >Sub0180
	tst     a
L0AF8
	bne     L0AF8
	rts
Sub0AFA
	move    #$12,a
	move    #>$0,b
	move    #$390,n0
	jsr     >Sub0180
	tst     a
L0B03
	bne     L0B03
	move    #$13,a
	move    #>$0,b
	move    #$390,n0
	jsr     >Sub0180
	tst     a
L0B0D
	bne     L0B0D
	rts
Sub0B0F
	move    x0,x:$963
	move    x:$B97,a
	cmp     x0,a
	bne     L0B1B
	move    #$389,n1
	move    #$7,n0
	move    #$235,r0
	bra     L0B21
L0B1B
	move    #$B5,y0
	mpy     y0,x0,a         y0,n0
	asr     a               #$180,r0
	move    a0,n1
L0B21
	move    #$12,a
	move    #$2,b
	jsr     >Sub0180
	tst     a
L0B28
	bne     L0B28
	move    x:$963,x0
	move    x:$B97,a
	cmp     x0,a
	bne     L0B35
	move    #$389,n1
	move    #$7,n0
	move    #$2F6,r0
	bra     L0B3B
L0B35
	move    #$B5,y0
	mpy     y0,x0,a         y0,n0
	asr     a               #$241,r0
	move    a0,n1
L0B3B
	move    #$13,a
	move    #$2,b
	jsr     >Sub0180
	tst     a
L0B42
	bne     L0B42
	rts
