Sub0180	equ	$180
	org	p:$300
	dc	$D01B40		; add x0,a x0,x:(r3)+ y:(r4)+n4,y0
	dc	$0002B3
	dc	$010160		; bset #0,y:$FFFF81
	dc	$B9C253		; eor y0,a x:(r2),a y1,y:(r6)+
Entry0304
	bra     L0324
	dc	$040C37		; lua (r4+19),r7
	dc	$048AA7		; bsset #7,x:$FFFF8A,$51B8A
	dc	$051884
	dc	$05B7B1		; movec #$B7,sc
	dc	$066A4A
	dc	$0732AE
	dc	$081385		; mpyr -x0,x0,a a,x:(r3)- x0,a
	dc	$090FCC		; mpy -x0,y1,b b,x:(r7)+n7 x0,b
	dc	$0A2ADB
	dc	$0B6873		; btst #19,y:(r0+n0)
	dc	$0CCCCD
	dc	$0E5CA1		; jec $CA1
	dc	$101D3F		; rol b x0,x:(r5)+ a,y0
	dc	$12149A		; mac y0,y0,b x0,x:(r4)- b,y0
	dc	$144961		; tfr x1,a a,x1 y0,y:(r1)+n1
	dc	$16C311		; rnd a a,x1 y:(r3)-n3,a
	dc	$198A13		; clr a x:(r2)+n2,a a,y1
	dc	$1CA7D7		; macr -y0,x0,a x:(r7),b a,y0
	dc	$2026F3		; macr y1,x1,a iflc
	dc	$241347		; cmpm x0,a #$130000,x0
	dc	$287A27		; ror a #$7A,a0
	dc	$2D6A86		; mac -x0,x0,a #$6A,b1
	dc	$32F52D		; sbc x,b #$F5,r2
	dc	$392CEE		; mac -x1,y0,b #$2C,n1
	dc	$4026E7		; macr -x1,y0,a a10,l:$26
	dc	$47FACD		; mpyr -x0,y1,b x:-(r2),y1
	dc	$50C336		; neg a x:(r3)-n3,a0
	dc	$5A9DF8		; mpy y1,x1,b y:$1D,a2
	dc	$65AC8C		; mpy -x0,x0,b x:$2C,r5
	dc	$721483		; macr x0,x0,a n2,x:$14
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
L0324
	move    r0,x:$62E
	tst     b
	beq     L032D
	move    #$8002,x0
	move    x0,x:$604
	bra     L0331
L032D
	move    #$2,x0
	move    x0,x:$604
L0331
	move    #$A,x0
	move    x0,x:$600
	move    #$60A,x0
	move    x0,x:$601
	move    #$610,x0
	move    x0,x:$602
	move    #$616,x0
	move    x0,x:$603
	move    #$61C,x0
	move    x0,x:$605
	move    #$622,x0
	move    x0,x:$606
	move    #$628,x0
	move    x0,x:$607
	move    #>$0,x0
	move    x0,x:$608
	move    #$100,x0
	move    x0,x:$609
	move    #$60A,r0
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
	move    #$610,r0
	move    #$1,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    #$0,x0
	move    x0,x:(r0)
	move    #$616,r0
	move    #$FFFFFF,x0
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)+
	move    x0,x:(r0)
	move    #$61C,r0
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
	move    #$622,r0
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
	move    #$628,r0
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
	clr     a               x:$62E,r2
	move    x:(r2+7),a1
	move    #$1,x0
	cmp     x0,a
	tfr     x0,a            iflt
	move    #$1F,x0
	cmp     x0,a
	tfr     x0,a            ifgt
	move    a1,n0
	move    #$305,r0
	movem   p:(r0+n0),x1
	bsr     Sub03FB
	clr     a               #$600,r0
	move    #$16,b
	bsr     >Sub0404
	move    #$8,a
	move    #$400,r0
	move    #$100,n0
	move    #$0,n1
	jsr     Sub0180
	move    #$8,a
	move    #$500,r0
	move    #$100,n0
	move    #$1,n1
	jsr     Sub0180
	rts
Sub03FB
	move    #>$0,r0
	dor     #$280,L0403
	move    x:(r0)+,x0
	mpyr    x1,x0,a         x:(r0)-,y0
	mpyr    x1,y0,b         a,x:(r0)+
	move    b,x:(r0)+
L0403
	rts
Sub0404
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m4
	movec   m0,m5
	movec   m0,m6
	andi    #$F3,mr
	move    #$16,x0
	cmp     x0,b
	beq     >L0417
	move    #$0,r0
	move    #>$0,a
	move    #$FFFFFF,b
	rts
L0417
	bsr     >Sub04CF
	move    x:$632,a
	tst     a
	beq     L0422
	bsr     Sub056D
	bsr     Sub054E
	bra     L0424
L0422
	bsr     Sub0575
L0424
	bsr     Sub0554
	move    x:$633,a
	cmp     #$0,a
	beq     L0440
	move    x:$62F,r6
	move    #$3,n6
	move    x:(r6+n6),r0
	move    #$4,n6
	move    x:(r6+n6),r1
	move    x:$630,r6
	move    #$3,n6
	move    x:(r6+n6),n0
	move    #$4,n6
	move    x:(r6+n6),n1
	move    #$5A827A,y0
	move    x:$638,r2
	dor     r2,L0440
	move    x:(r0),x0
	mpy     y0,x0,a         x:(r1)+n1,x0
	macr    y0,x0,a
	move    a,x:(r0)+n0
L0440
	move    x:$62F,r6
	move    #$0,n6
	move    x:(r6+n6),r0
	move    #$2,n6
	move    x:(r6+n6),r1
	move    #$1,n6
	move    x:(r6+n6),r2
	move    x:$634,r6
	move    #$0,n6
	move    x:(r6+n6),r4
	move    #$2,n6
	move    x:(r6+n6),r5
	move    x:$630,r6
	move    #$0,n6
	move    x:(r6+n6),n0
	move    #$2,n6
	move    x:(r6+n6),n1
	move    #$1,n6
	move    x:(r6+n6),n2
	move    x:$635,r6
	move    #$0,n6
	move    x:(r6+n6),n4
	move    #>$2,n6
	move    x:(r6+n6),n5
	move    #$5A827A,x1
	move    x:$638,r6
	do      r6,L0468
	move    x:(r2)+n2,x0
	move    x:(r0)+n0,a
	macr    x1,x0,a         x:(r1)+n1,b
	macr    x1,x0,b         a,x:(r4)+n4
	move    b,x:(r5)+n5
L0468
	move    #$639,r1
	move    x:$687,r5
	move    #$66D,r2
	move    x:$634,r6
	move    #$0,n6
	move    x:(r6+n6),r0
	move    r0,r4
	move    x:$635,r6
	move    x:(r6+n6),n0
	move    n0,n4
	move    x:$638,a0
	dec     a
	move    a0,n6
	move    #>$4,n2
	jsr     >Sub058B
	move    #$649,r1
	move    x:$687,r5
	move    #$675,r2
	move    x:$634,r6
	move    #$2,n6
	move    x:(r6+n6),r0
	move    r0,r4
	move    x:$635,r6
	move    x:(r6+n6),n0
	move    n0,n4
	move    x:$638,a0
	dec     a
	move    a0,n6
	move    #>$4,n2
	jsr     >Sub058B
	move    #$659,r1
	move    x:$688,r5
	move    #$67D,r2
	move    x:$62F,r6
	move    #$3,n6
	move    x:(r6+n6),r0
	move    r0,r4
	move    x:$630,r6
	move    x:(r6+n6),n0
	move    n0,n4
	move    x:$638,a0
	dec     a
	move    a0,n6
	move    #>$5,n2
	jsr     >Sub058B
	move    x:$634,r6
	move    #$0,n6
	move    x:(r6+n6),r0
	move    #$2,n6
	move    x:(r6+n6),r1
	move    x:$62F,r6
	move    #$3,n6
	move    x:(r6+n6),r2
	move    x:$635,r6
	move    #$0,n6
	move    x:(r6+n6),n0
	move    #$2,n6
	move    x:(r6+n6),n1
	move    x:$630,r6
	move    #$3,n6
	move    x:(r6+n6),n2
	move    #$5A827A,x1
	move    x:$638,r4
	do      r4,L04CC
	move    x:(r2)+n2,x0
	move    x:(r0),a
	macr    x1,x0,a         x:(r1),b
	macr    -x1,x0,b        a,x:(r0)+n0
	move    b,x:(r1)+n1
L04CC
	bsr     >Sub0580
	rts
Sub04CF
	move    (r0)+
	move    x:(r0)+,x0
	move    x0,x:$62F
	move    x:(r0)+,x0
	move    x0,x:$630
	move    x:(r0)+,x0
	move    x0,x:$631
	move    x:(r0)+,b
	extractu #$1027,b,a
	move    a0,x:$632
	extractu #$1019,b,a
	move    a0,x:$633
	move    x:(r0)+,x0
	move    x0,x:$634
	move    x:(r0)+,x0
	move    x0,x:$635
	move    x:(r0)+,x0
	move    x0,x:$636
	move    x:(r0)+,b
	extractu #$2024,b,a
	move    a0,x:$637
	move    x:(r0)+,x0
	move    x0,x:$638
	rts
	dc	$C0958D		; mpyr -x0,x0,b x:(r5)-,x0 y:(r0),y0
	dc	$000000		; nop
	dc	$7ED4E5		; mpyr -x1,y0,a y:(r4)-,n6
	dc	$C00000		; move x0,x:(r0) y:(r4),y0
	dc	$000000		; nop
	dc	$4FE24A		; or x0,b y:(r2),y1
	dc	$3F67CC		; mpy -x0,y1,b #$67,n7
	dc	$3F67CC		; mpy -x0,y1,b #$67,n7
	dc	$4FE24A		; or x0,b y:(r2),y1
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$855BE8		; mpy x1,y0,b x1,x:(r3)+ y1,y:(r6)
	dc	$756638		; add y,b n5,x:(r6)
	dc	$756638		; add y,b n5,x:(r6)
	dc	$855BE8		; mpy x1,y0,b x1,x:(r3)+ y1,y:(r6)
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$EA1F92		; mac y0,y0,a a,x:(r7)+ y:(r0)-,a
	dc	$E2404B		; eor x0,b x0,x:(r0) y:(r6)-,a
	dc	$E2404B		; eor x0,b x0,x:(r0) y:(r6)-,a
	dc	$EA1F92		; mac y0,y0,a a,x:(r7)+ y:(r0)-,a
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$812B1B		; clr b x0,x:(r3)+n3 y1,y:(r5)
	dc	$7DAC85		; mpyr -x0,x0,a y:$2C,n5
	dc	$7ED594		; mpy -y0,y0,a y:(r5)-,n6
	dc	$812A6C		; sub x1,b x0,x:(r2)+n2 y1,y:(r5)
	dc	$7ED594		; mpy -y0,y0,a y:(r5)-,n6
	dc	$4FE24A		; or x0,b y:(r2),y1
	dc	$3F67CC		; mpy -x0,y1,b #$67,n7
	dc	$579426		; abs a x:$14,b
	dc	$55FF7F		; cmpm y1,b x:-(r7),b1
	dc	$579426		; abs a x:$14,b
	dc	$4FE24A		; or x0,b y:(r2),y1
	dc	$3F67CC		; mpy -x0,y1,b #$67,n7
	dc	$579426		; abs a x:$14,b
	dc	$55FF7F		; cmpm y1,b x:-(r7),b1
	dc	$579426		; abs a x:$14,b
	dc	$823E22		; asr a x0,x:(r6)+ a,y:(r1)
	dc	$7B876D		; cmp x1,b y:$7,n3
	dc	$7B876D		; cmp x1,b y:$7,n3
	dc	$823E22		; asr a x0,x:(r6)+ a,y:(r1)
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$B23B5E		; and y0,b x0,x:(r3)+ a,y:(r5)+
	dc	$27F74F		; cmpm x0,b #$F70000,y1
	dc	$27F74F		; cmpm x0,b #$F70000,y1
	dc	$B23B5E		; and y0,b x0,x:(r3)+ a,y:(r5)+
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$C08974		; sub y1,a x:(r1)+n1,x0 y:(r4),y0
	dc	$000000		; nop
	dc	$7EED19		; rnd b y:(r5+n5),n6
	dc	$C00000		; move x0,x:(r0) y:(r4),y0
	dc	$000000		; nop
	dc	$462AF8		; mpy y1,x1,b y0,x:$2A
	dc	$378620		; add x,a #$86,r7
	dc	$378620		; add x,a #$86,r7
	dc	$462AF8		; mpy y1,x1,b y0,x:$2A
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$84EF9E		; mac -y0,y0,b x:(r7)+n7,x1 y0,y:(r3)
	dc	$763A35		; sbc y,a n6,x:$3A
	dc	$763A35		; sbc y,a n6,x:$3A
	dc	$84EF9E		; mac -y0,y0,b x:(r7)+n7,x1 y0,y:(r3)
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$E648FE		; mac -y1,x1,b x1,x:(r0)+n0 y:(r6)-,a
	dc	$E4B78A		; mac x0,x0,b x:(r7)-,x1 y:(r1)-,y0
	dc	$E4B78A		; mac x0,x0,b x:(r7)-,x1 y:(r1)-,y0
	dc	$E648FE		; mac -y1,x1,b x1,x:(r0)+n0 y:(r6)-,a
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$8112E7		; macr -x1,y0,a x0,x:(r2)- y1,y:(r4)
	dc	$7DDC7F		; cmpm y1,b y:(r4)+,n5
	dc	$7EEDAC		; mpy -x1,x0,b y:(r5+n5),n6
	dc	$811254		; sub y0,a x0,x:(r2)- y1,y:(r4)
	dc	$7EEDAC		; mpy -x1,x0,b y:(r5+n5),n6
	dc	$462AF8		; mpy y1,x1,b y0,x:$2A
	dc	$378620		; add x,a #$86,r7
	dc	$511DF3		; macr y1,x1,a b0,x:$1D
	dc	$4EF590
	dc	$511DF3		; macr y1,x1,a b0,x:$1D
	dc	$462AF8		; mpy y1,x1,b y0,x:$2A
	dc	$378620		; add x,a #$86,r7
	dc	$511DF3		; macr y1,x1,a b0,x:$1D
	dc	$4EF590
	dc	$511DF3		; macr y1,x1,a b0,x:$1D
	dc	$82101A		; addl a,b x0,x:(r0)- a,y:(r4)
	dc	$7BE2ED		; mpyr -x1,y0,b y:(r2),n3
	dc	$7BE2ED		; mpyr -x1,y0,b y:(r2),n3
	dc	$82101A		; addl a,b x0,x:(r0)- a,y:(r4)
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
	dc	$AF2EFC		; mpy -y1,x1,b b,x:(r6)+n6 b,y:(r1)-
	dc	$2C7800		; move #$78,a1
	dc	$2C7800		; move #$78,a1
	dc	$AF2EFC		; mpy -y1,x1,b b,x:(r6)+n6 b,y:(r1)-
	dc	$7FFFFF		; macr -y1,x1,b y:-(r7),n7
Sub054E
	clr     a               #$639,r1
	dor     #$4E,L0553
	move    a,x:(r1)+
L0553
	rts
Sub0554
	move    #$4F4,r0
	move    #>$0,r1
	dor     #$5A,L055C
	movem   p:(r0)+,x0
	move    x0,y:(r1)+
L055C
	move    x:$637,a
	move    #$0,x0
	move    #>$2D,r0
	cmp     x0,a            #>$41,r1
	beq     L0568
	move    #>$0,r0
	move    #>$14,r1
L0568
	move    r0,x:$687
	move    r1,x:$688
	rts
Sub056D
	move    #$E,a
	move    #>$0,b
	move    #$4E,n0
	jsr     >Sub0180
	rts
Sub0575
	move    #$E,a
	move    #$1,b
	move    #$639,r0
	move    #$4E,n0
	move    #$0,n1
	jsr     >Sub0180
	rts
Sub0580
	move    #$E,a
	move    #$2,b
	move    #$639,r0
	move    #$4E,n0
	move    #$0,n1
	jsr     >Sub0180
	rts
Sub058B
	move    #$FFFFFE,n1
	move    #$FFFFFC,n5
	move    r4,r6
	dor     n2,L05B2
	move    x:(r2)+,b
	move    x:(r2)-,b0
	move    x:(r1)+,x0      y:(r5)+,y0
	dor     n6,L05A1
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
L05A1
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
L05B2
	rts
