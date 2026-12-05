Sub0180	equ	$180
	org	p:$300
	dc	$D01B40		; add x0,a x0,x:(r3)+ y:(r4)+n4,y0
	dc	$000652
	dc	$030150		; tcc y0,a r1,r0
	dc	$8C0B75		; cmp y1,a b,x:(r3)+n3 y0,y:(r4)
Entry0304
	tst     b
	bsne    Sub0950
	bsr     Sub0942
	move    #$10,b
	move    #$0,r0
	bsr     Sub053F
	move    #>$0,x0
	cmp     x0,a
L0311
	bgt     L0311
	bsr     Sub0951
	rts
Dead0315
	tfr     x1,a            #$10,y0
	move    n0,y1
	dor     n1,L0323
	sub     y1,b            x:(r1)+,a0
	bgt     L0322
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0322
	asl     y1,a,a
L0323
	move    a1,x1
	rts
Dead0325
	tfr     x1,a            #$10,y0
	move    n0,y1
	sub     y1,b            x:(r1)+,a0
	bgt     L0330
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0330
	asl     y1,a,a
	move    a1,x1
	rts
Dead0333
	move    #$10,y0
	move    n0,y1
	dor     n1,L0344
	move    x:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L0342
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0342
	asl     y1,a,a
	move    a1,x1
L0344
	rts
Dead0345
	move    #$10,y0
	move    n0,y1
	dor     n1,L0356
	move    y:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L0354
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0354
	asl     y1,a,a
	move    a1,x1
L0356
	rts
Dead0357
	move    #$10,y0
	move    n0,y1
	move    x:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L0364
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0364
	asl     y1,a,a
	move    a1,x1
	rts
Dead0367
	move    #$10,y0
	move    n0,y1
	move    y:(r1)+,a
	asr     y1,a,a
	sub     y1,b            x1,a1
	bgt     L0374
	add     y1,b            b,x0
	asl     b1,a,a
	lsl     #8,a
	tfr     x0,b            b,x0
	add     y0,b            a1,x:(r2)+
	asr     x0,a,a
L0374
	asl     y1,a,a
	move    a1,x1
	rts
Dead0377
	move    #$D12,r1
	move    #$FF,y0
	dor     n0,L038A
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
L038A
	lsl     #8,b
	move    b1,a
	asr     #8,a,b
	rts
Dead038E
	clr     b               #$E12,r1
	move    #$FF,y0
	move    (r0)+n0
	dor     n0,L03A1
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
L03A1
	lsl     #8,b
	move    b1,a
	asr     #8,a,b
	rts
	dc	Sub0418
	dc	Sub0418
	dc	Sub0418
	dc	Sub042A
	dc	Sub042A
	dc	Sub042A
	dc	Sub0425
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub0442
	dc	Sub044E
	dc	Sub044E
	dc	Sub044E
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
	dc	Sub045F
Sub03D7
	move    r5,r1
	move    n0,n1
	move    (r0)+n0
	move    (r1)+n1
	clr     b               #$40,x1
	move    #$C00,b0
	tfr     b,a             x:(r0)+,x0
	dor     n4,L03E4
	mac     -x1,x0,a        x:(r0)+,x0
	tfr     b,a             a0,x:(r1)+
L03E4
	move    #$0,x0
	move    x0,x:$492
	move    #$0,x0
	move    x0,x:$491
	move    n0,r0
	move    r5,n0
	move    #$3A5,n4
	move    #$B32,r5
	move    x:$B7B,x0
	move    #$32,y0
	mpy     y0,x0,a         r2,x0
	asl     #23,a,a
	add     x0,a            #$C1C,x0
	add     x0,a
	move    a1,r6
	move    #$1,n1
L03FB
	move    y:(r2+3866),a
	move    n6,x0
	cmp     x0,a            r0,y1
	tgt     x0,a
	sub     y1,a            n1,x0
	sub     x0,a            x:(r0+n0),b
	move    (r0)+
	move    x:(r0+n0),x1
	beq     L0411
	move    #$D1,y1
	dor     a1,L0411
	sub     x1,b            b,a
	tlt     x1,a
	abs     b               (r0)+
	lsr     b               x:(r0+n0),x1
	cmp     y1,b            b1,n5
	move    y:(r5+n5),x0
	add     x0,a            ifle
	move    a,b
L0411
	move    r2,r4
	tfr     x1,a            #$100,x0
	movem   p:(r4+n4),r4
	sub     x0,a            x:$491,y1
	jmp     (r4)
Sub0418
	cmp     a,b             b,x:$493
	ble     L0422
	cmp     x1,b            y1,a
	ble     L0454
	sub     #$40,a
	clr     a               iflt
	move    a1,y1
	bra     L0454
L0422
	move    #$180,y1
	bra     L0454
Sub0425
	move    a1,y0
	move    n6,a
	cmp     #$7,a
	beq     L0435
	move    y0,a
Sub042A
	cmp     a,b
	ble     L0433
	cmp     x1,b            y1,a
	ble     L0435
	sub     #$40,a
	clr     a               iflt
	move    a1,y1
	bra     L0435
L0433
	move    #$180,y1
L0435
	move    x:$493,x0
	cmp     x0,b            x:$492,a
	move    b1,x:$493
	blt     L043F
	move    n1,a
	move    n1,x:$492
L043F
	tst     a
	beq     L0454
	bra     Sub045F
Sub0442
	cmp     a,b
	ble     L044B
	cmp     x1,b            y1,a
	ble     Sub045F
	sub     #$40,a
	clr     a               iflt
	move    a1,y1
	bra     Sub045F
L044B
	move    #$140,y1
	bra     Sub045F
Sub044E
	tfr     y1,a
	sub     #$80,a
	clr     a               iflt
	move    a1,y1
	bra     Sub045F
L0454
	tfr     b,a             x:$48F,x0
	sub     x0,a            x:$48E,x0
	tfr     b,a             a1,x:$48B
	sub     x0,a            y1,x:$491
	sub     y1,a            a1,x:$48A
	bra     L0479
Sub045F
	move    x:$48B,a
	move    x:$48D,x0
	sub     x0,a            x:$48F,x0
	tfr     b,a             a1,y0
	sub     x0,a            x:$48A,x1
	cmp     y0,a            x:$48C,x0
	tlt     y0,a
	tfr     x1,a            a1,x:$48B
	sub     x0,a            x:$48E,x0
	tfr     b,a             a1,y0
	sub     x0,a            y1,x:$491
	cmp     y0,a            x:$48B,x0
	tlt     y0,a
	sub     y1,a            a1,x:$48A
	cmp     x0,a
	tlt     x0,a
L0479
	move    x:$490,x0
	sub     x0,b            y:(r6)+,y0
	asr     #2,b,b
	sub     b,a             iflt
	cmp     y0,a
	tlt     y0,a
	move    a1,x:(r2+n2)
	move    r0,a
	move    n6,x0
	cmp     x0,a            (r2)+
	blt     L03FB
	rts
Sub0486
	move    x:$4B7,a
	tst     a               x:$4A2,x0
	beq     L0491
	move    y1,a
	sub     x1,a            #$0,x0
	dor     a1,L0490
	move    x0,x:(r1)+
L0490
	bra     L04BD
L0491
	move    #$CBA,r4
	move    #$4A5,r6
L0495
	move    x:(r2)+,b
	sub     x0,b            x:$4BF,y0
	sub     y0,b
	clr     b               iflt
	and     #$1FE0,b
	add     y0,b            y:(r5)+,a
	cmp     y1,a
	tgt     y1,a
	sub     x1,a            a,x1
	sub     #$1,a
	move    a1,n6
	move    x:(r0)+,a
	sub     b,a             #$3F,y0
	clr     a               iflt
	lsr     #5,a
	cmp     y0,a
	tgt     y0,a
	move    a1,n4
	dor     n6,L04B6
	move    x:(r0)+,a
	sub     b,a             y:(r4+n4),n6
	clr     a               iflt
	lsr     #5,a
	cmp     y0,a            n6,x:(r1)+
	tgt     y0,a
	move    a1,n4
	move    x:(r6+n6),a
	add     #$1,a
	move    a1,x:(r6+n6)
L04B6
	move    y:(r4+n4),n6
	move    n6,x:(r1)+
	move    x:(r6+n6),a
	add     #$1,a
	tfr     y1,a            a1,x:(r6+n6)
	cmp     x1,a
	bgt     L0495
L04BD
	rts
Sub04BE
	move    #$B68,r0
	move    x:$B40,n0
	move    x:(r0+n0),b
	move    x:$B7A,x0
	sub     x0,b
	tst     b
	bge     L04D3
	clr     a
	move    a,x:$B66
	move    a,x:$B67
	move    a,x:$4A4
	move    a,x:$B6E
	bra     >L04F8
L04D3
	clr     a
	move    a,n0
	move    x:$B70,x0
	cmp     x0,a
	blt     L04DC
	move    #$9,a
	move    a,n0
L04DC
	cmp     b,a
	ble     L04E6
	clr     a
	move    a,x:$B66
	move    a,x:$B67
	move    a,x:$4A4
	bra     L04F8
L04E6
	move    #$1,a
	move    a,x:$B66
	move    b,a
	move    n0,x0
	sub     x0,a
	asr     #3,a,a
	move    #$0,a0
	move    a,x:$B67
	asl     #3,a,a
	move    n0,x0
	add     x0,a
	move    a,x:$4A4
	move    a,x0
	sub     x0,b
L04F8
	move    x:$B40,a
	move    #$5,x0
	cmp     x0,a
	bne     L0510
	move    x:$B9F,a
	move    x:$B7A,x0
	sub     x0,a
	move    x:$B53,x0
	sub     x0,a
	move    a,n1
	move    b,x:$B6E
	tst     a
	blt     L050E
	cmp     b,a
	ble     L050E
	bra     L0510
L050E
	move    n1,x0
	move    x0,b
L0510
	move    x:$B70,a
	tst     a
	ble     L051D
	move    #$1,x0
	move    x0,x:$B66
	move    x:$B67,x0
	add     x0,a
	move    a,x:$B67
L051D
	rts
Sub051E
	move    r0,r1
	move    r5,r2
	tfr     x1,b            #$2,y0
	dor     n0,L0528
	move    x:(r1)+n1,a
	sub     b,a             a1,b
	add     y0,a
	move    a1,x:(r2)+
L0528
	move    n2,a
	asl     a               n2,x0
	add     x0,a            n0,x0
	sub     x0,a            #$0,x0
	beq     L0530
	dor     a1,L0530
	move    x0,x:(r2)+
L0530
	move    r5,r0
	move    r4,r1
	move    #$D0D,r5
	move    #$FFFFFE,n5
	dor     n2,L053E
	move    x:(r0)+,x0      y:(r5)+,y0
	mpy     y0,x0,a         x:(r0)+,x0      y:(r5)+,y0
	mac     y0,x0,a         x:(r0)+,x0      y:(r5)+n5,y0
	mac     y0,x0,a
	asr     a
	move    a0,y:(r1)+
L053E
	rts
Sub053F
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m4
	movec   m0,m5
	movec   m0,m6
	andi    #$F3,mr
	move    #>$0,x0
	cmp     x0,b
	beq     L0556
	move    #$10,x0
	cmp     x0,b
	beq     >L055D
	move    #$0,r0
	move    #>$0,a
	move    #$FFFFFF,b
	rts
L0556
	clr     a
	move    #$0,r0
	move    #>$0,a
	move    #$608,b
	rts
L055D
	move    x:$B96,a
	tst     a
	bgt     L057E
	move    x:$B40,a
	tst     a               #$0,a
	bne     L0566
	add     #$1,a
L0566
	move    a,x:$B89
	bsr     Sub08F3
	move    #$7B0,x0
	move    x0,x:$B72
	bsr     >Sub0582
	move    x:$B40,a
	tst     a               #$0,a
	bne     L0576
	bsr     Sub08C7
L0576
	bsr     >Sub0613
	move    x:$B96,a
	tst     a
	bne     L057E
	bsr     Sub0718
L057E
	clr     a
	clr     b               a0,r0
	rts
Dead0581
	rts
Sub0582
	move    #$1,x0
	move    x0,x:$B6F
	clr     b               x:$B40,a
	tst     a
	bne     L058B
	inc     b
L058B
	move    b0,x:$4C0
	move    #$2,r0
	move    #$1,r1
	move    #$1,r2
	move    #$2,r5
	move    y:(r0+3080),x0
	move    x0,x:$48D
	move    y:(r1+3076),x0
	move    x0,x:$48C
	move    y:(r2+3092),x0
	move    x0,x:$48F
	move    y:(r5+3096),x0
	move    x0,x:$490
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L05F3
	move    #$1,a0
	move    a0,x:$4C0
	move    #$4,r0
	move    y:(r0+3084),x0
	move    x0,x:$48E
	move    #$FF8000,x0
	move    x0,x:$48A
	move    #$FF8000,x0
	move    x0,x:$48B
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$FA,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$FA,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    r6,x0
	move    #$32,y0
	mpy     y0,x0,a         #>$0,x0
	asl     #23,a,a
	add     x0,a
	move    a1,n2
	move    #$0,n0
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),n4
	move    x:(r1),n6
	move    #$0,r2
	move    r6,x:$B41
	jsr     Sub03D7
	move    x:$B41,r6
	move    #$4C1,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    r2,x:(r0)
	move    #$494,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:$48A,x0
	move    x0,x:(r0)
	move    #$499,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:$48B,x0
	move    x0,x:(r0)
	move    (r6)+
L05F3
	move    x:$B7E,a
	tst     a
	beq     L0612
	move    #$1,a0
	move    a0,x:$4C0
	move    #$4,r0
	move    y:(r0+3084),x0
	move    x0,x:$48E
	move    #$FF8000,x0
	move    x0,x:$48A
	move    #$FF8000,x0
	move    x0,x:$48B
	move    #$483,r0
	move    #$483,r5
	move    #$4B8,n2
	move    #$0,n0
	move    #$7,n4
	move    #$7,n6
	move    #$0,r2
	jsr     Sub03D7
L0612
	rts
Sub0613
	move    x:$B40,a
	tst     a
	bne     L061A
	move    #$0,x0
	move    x0,x:$B6E
L061A
	move    #$0,r4
	clr     b
	move    x:$B97,x0
	dor     x0,L0622
	add     #$1,b
	add     #$1,b
L0622
	add     #$1,b
	move    x:$B7D,a
	tst     a
	bne     L0628
	add     #$1,b
L0628
	move    x:$B4A,a
	tst     a               #$8,x0
	beq     L062E
	add     x0,b
L062E
	add     #$1,b
	move    x:$B89,a
	tst     a
	beq     L0634
	add     #$1,b
L0634
	move    x:$B7D,a
	cmp     #$2,a
	bne     L063E
	add     #$1,b
	move    x:$B40,a
	tst     a               #$4,x0
	add     x0,b            ifeq
L063E
	move    x:$B97,x0
	dor     x0,L0643
	add     #$2,b
L0643
	move    x:$B7E,a
	tst     a
	beq     L0648
	add     #$1,b
L0648
	move    #$B8A,a
	move    #$0,x0
	add     x0,a
	move    a1,r0
	move    x:$B97,x0
	dor     x0,L0656
	move    x:(r0)+,a
	tst     a
	beq     L0655
	add     #$6,b
L0655
	nop
L0656
	move    #$B8A,r0
	move    #$B91,r1
	move    #$7,y0
	move    x:$B97,x0
	dor     x0,L0669
	move    x:(r0)+,a
	tst     a               x:(r1)+,x0
	beq     L0668
	add     #$4,b
	mpy     y0,x0,a
	asl     #23,a,a
	add     a,b
	add     #$2,b
L0668
	nop
L0669
	move    x:$B7E,a
	tst     a
	beq     L0674
	move    x:$B8F,a
	tst     a               #$E,x0
	beq     L0674
	add     #$4,b
	add     x0,b
L0674
	add     #$1,b
	move    x:$B90,a
	tst     a
	beq     L067E
	add     #$2,b
	add     #$2,b
	add     #$2,b
	add     #$2,b
	add     #$3,b
L067E
	add     #$1,b
	move    x:$B6F,a
	tst     a
	beq     L0690
	add     #$6,b
	move    x:$B97,x0
	dor     x0,L068A
	add     #$4,b
	add     #$3,b
L068A
	move    x:$B7E,a
	tst     a
	beq     L0690
	add     #$4,b
	add     #$3,b
L0690
	add     #$1,b
	add     #$1,b
	clr     b               b,y1
	move    x:$B40,a
	cmp     #>$3,a
	bne     >L06A4
	tfr     y1,b            b,y1
	add     #$9,b
	tfr     y1,b            b,y1
	add     #$1,b
	add     #$1,b
	move    x:$B40,a
	cmp     #>$3,a
	bne     L06A4
	add     #$2F,b
L06A4
	add     #$7,b
	lsr     #3,b
	move    b1,x:$B70
	lsl     #3,b
	tfr     y1,b            b,x0
	add     x0,b
	move    b1,x:$B71
	move    x:$B40,a
	tst     a
	bne     L06B7
	clr     b
	add     #$1,b
	add     #$1,b
	add     #$10,b
	move    b1,x:$B53
L06B7
	move    x:$B40,a
	tst     a
	bne     L0706
	move    x:$B51,b
	move    x:$B53,x0
	add     x0,b
	move    x:$B9A,x0
	move    #$8,y0
	mpy     y0,x0,a
	move    a0,a
	sub     b,a
	move    a1,x:$B52
	move    x:$B53,a
	move    x:$B9F,x0
	cmp     x0,a
	bgt     L0713
	clr     b               #$155555,x0
	move    x:$B52,a
	sub     #>$2F,a
	move    a1,x1
	mpy     x1,x0,b
	move    b1,b
	move    x:$B71,x0
	cmp     x0,b
	ble     L0713
	move    b1,x1
	move    #$6,x0
	mpy     x1,x0,a
	asl     #23,a,a
	neg     a               x:$B52,x0
	add     x0,a
	sub     #>$2F,a
	move    a,y1
	add     #>$1,b
	move    #$B68,a
	move    #$0,x0
	add     x0,a
	move    a1,r0
	move    y1,n0
	dor     n0,L06F2
	move    b,x:(r0)+
L06F2
	sub     #>$1,b
	move    #$6,a
	sub     y1,a
	tst     a
	ble     L06FD
	move    a,n0
	dor     n0,L06FD
	move    b,x:(r0)+
L06FD
	move    #$B68,a
	move    #$3,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),a
	add     #$2F,a
	move    a,x:(r0)
L0706
	move    #$B68,a
	move    #$0,x0
	add     x0,a
	move    a1,r0
	move    x:$B40,n0
	move    x:(r0+n0),a
	move    x:$B71,x0
	sub     x0,a
	move    a,x:(r0+n0)
	rts
L0713
	move    #$1,x0
	move    x0,x:$B96
	rts
Sub0718
	bsr     >Sub073B
	tst     a
	beq     L0736
	bsr     Sub04BE
	move    #$5,a
	move    x:$B40,x0
	cmp     x0,a
	ble     L073A
	move    #$B68,a
	move    x:$B40,x0
	add     x0,a
	add     #>$1,a
	move    a,r0
	move    x:(r0)-,a
	move    x:(r0)+,x0
	add     x0,a
	move    x:$B7A,x0
	sub     x0,a            x:$4A4,x1
	sub     x1,a
	move    a,x:(r0)
	bra     L073A
L0736
	bsr     Sub088E
	bsr     Sub04BE
L073A
	rts
Sub073B
	move    #$FFFF90,x1
	move    x1,x:$49F
	bsr     >Sub07BB
	move    #$8,x0
	move    x0,x:$49E
	move    #$0,x0
	move    x0,x:$4B5
	move    x:$49E,a0
	dec     a
	move    a0,x:$49E
	bsr     >Sub07D4
	tst     b
	blt     L0759
	move    #$1,x0
	move    x0,x:$4B5
	move    x:$49F,x0
	move    x0,x:$4B6
L0759
	move    x:$4B5,a
	tst     a
	beq     L076B
	move    #$10,a
	move    a,x0
	move    a,x:$4A0
	move    x:$49F,a
	move    a,x:$4A1
	add     x0,a
	asr     a
	move    a,x:$49F
	bra     L0778
L076B
	move    #$FFFF10,a
	move    a,x0
	move    a,x:$4A1
	move    x:$49F,a
	move    a,x:$4A0
	add     x0,a
	asr     a
	move    a,x:$49F
L0778
	bsr     >Sub07BB
	bsr     >Sub07D4
	tst     b
	blt     L078B
	move    x:$49F,x0
	move    x0,x:$4A1
	move    #$1,x0
	move    x0,x:$4B5
	move    x:$49F,x0
	move    x0,x:$4B6
	bra     L078F
L078B
	move    x:$49F,x0
	move    x0,x:$4A0
L078F
	move    x:$4A0,a
	move    x:$4A1,x0
	sub     x0,a            a,y0
	cmp     #>$1,a
	bne     L079E
	bsr     Sub08BF
	move    #$1,x0
	move    x0,x:$4B5
	bra     L07B8
L079E
	tfr     y0,a
	add     x0,a
	asr     a
	cmp     x0,a
	bgt     L07A6
	move    x0,a
	add     #$1,a
	bra     L07AA
L07A6
	cmp     y0,a
	blt     L07AA
	move    y0,a
	sub     #$1,a
L07AA
	move    a1,x:$49F
	move    x:$49E,a
	sub     #$1,a
	move    a1,x:$49E
	bgt     L0778
	move    x:$4B5,a
	cmp     #$1,a
	bne     L07B8
	bsr     Sub08BF
L07B8
	move    x:$4B5,a
	rts
Sub07BB
	move    x:$49F,a
	add     #$F0,a
	asr     #4,a,a
	move    a1,x0
	move    #$0,a1
	asl     #4,a,a
	move    a1,y0
	move    #$B73,r0
	move    #$B79,r2
	move    #$B74,r4
	move    #$5,n4
	move    x:$B97,n0
	move    r4,r5
	move    x0,x:(r0)+
	move    y0,x:(r2)+
	dor     n0,L07D3
	move    y0,x:(r5)+
L07D3
	rts
Sub07D4
	move    x:$B40,n0
	move    #$B68,r0
	move    x:(r0+n0),b
	move    b,n2
	move    x:$4C0,a
	tst     a
	beq     L0882
	move    #$1,a
	move    a,x:$4B7
	move    #>$0,a
	move    x:$B73,x0
	cmp     x0,a
	beq     L07EB
	move    #$0,x0
	move    x0,x:$4B7
L07EB
	move    #>$0,y0
	move    #$B74,r0
	move    x:$B97,x0
	dor     x0,L07FA
	move    x:(r0)+,a
	cmp     y0,a
	beq     L07F9
	clr     a
	move    a,x:$4B7
L07F9
	nop
L07FA
	move    x:$B7E,a
	tst     a
	beq     L0805
	move    x:$B79,a
	cmp     y0,a
	beq     L0805
	clr     a
	move    a,x:$4B7
L0805
	move    #$7,r0
	move    y:(r0+3250),x0
	move    x0,x:$4BF
	clr     a               #$4A5,r0
	dor     #$10,L080F
	move    a,x:(r0)+
L080F
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L0849
	move    #$B74,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:$B73,a
	move    x:(r0),x0
	sub     #$F,a
	asl     #4,a,a
	add     x0,a
	asl     #2,a,a
	move    a1,x:$4A2
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    #$0,x1
	move    x:(r0),y1
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$FA,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:$B72,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r1
	move    r6,x0
	move    #$32,y0
	mpy     y0,x0,a         #>$0,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r2
	move    #$F1A,r5
	move    r6,x:$B41
	jsr     Sub0486
	move    x:$B41,r6
	move    (r6)+
L0849
	move    x:$B7E,a
	tst     a
	beq     L0863
	move    x:$B73,a
	move    x:$B79,x0
	sub     #$F,a
	asl     #4,a,a
	add     x0,a
	asl     #2,a,a
	move    a1,x:$4A2
	move    #$0,x1
	move    #$7,y1
	move    #$483,r0
	move    #$B39,r1
	move    #$4B8,r2
	move    #$F1A,r5
	jsr     Sub0486
L0863
	move    #$4A6,r0
	clr     b               #$CFB,r6
	move    x:(r0)+,x0
	clr     a               #$D55555,y1
	move    y1,a0
	mac     -x0,y1,a        y:(r6)+,y0
	clr     a               a1,x0
	mac     y0,x0,b         x:(r0)+,x0
	move    y1,a0
	mac     -x0,y1,a        y:(r6)+,y0
	move    a1,x0
	mac     y0,x0,b         x:(r0)+,x0      y:(r6)+,y0
	mac     y0,x0,b         x:(r0)+,x0
	clr     a               #>$C00000,y1
	move    y1,a0
	mac     -x0,y1,a        y:(r6)+,y0
	move    a1,x0
	mac     y0,x0,b
	move    x:(r0)+,x0      y:(r6)+,y0
	dor     #$A,L087D
	mac     y0,x0,b         x:(r0)+,x0      y:(r6)+,y0
L087D
	mac     y0,x0,b
	asl     #23,b,a
	move    a,x:$B7A
	bra     L0883
L0882
	bra     L0882
L0883
	clr     b               x:$B7A,x0
	move    n2,b
	sub     x0,b
	move    b,n2
	tst     b
	bge     L088B
	bra     L088D
L088B
	bsr     Sub04BE
L088D
	rts
Sub088E
	clr     b               #$B7A,r0
	move    b,x:(r0)
	move    #$B73,r0
	move    #$B79,r2
	move    #$B74,r4
	move    x:$B97,n0
	move    r4,r5
	move    b,x:(r0)
	move    b,x:(r2)
	dor     n0,L089F
	move    b,x:(r5)+
L089F
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L08B5
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         x:$B72,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$BA5,a
	move    r6,x0
	add     x0,a
	move    a1,r2
	dor     x:(r2),L08B4
	move    b,x:(r0)+
L08B4
	move    (r6)+
L08B5
	move    x:$B7E,a
	tst     a
	beq     L08BE
	move    #$B39,r0
	dor     #$7,L08BE
	move    b,x:(r0)+
L08BE
	rts
Sub08BF
	move    x:$4B6,x0
	move    x0,x:$49F
	bsr     Sub07BB
	bsr     Sub07D4
	rts
Sub08C7
	clr     b
	add     #$10,b
	add     #$10,b
	add     #$2,b
	add     #$6,b
	add     #$5,b
	add     #$3,b
	add     #$3,b
	move    x:$B7D,a
	cmp     #$1,a
	beq     L08D6
	and     #$1,a
	beq     L08D6
	add     #$2,b
L08D6
	move    x:$B7D,a
	and     #$4,a
	beq     L08DB
	add     #$2,b
L08DB
	move    x:$B7D,a
	cmp     #$2,a
	bne     L08E0
	add     #$2,b
L08E0
	add     #$1,b
	add     #$5,b
	add     #$1,b
	move    x:$B4C,a
	tst     a               #$8,x0
	beq     L08E9
	add     x0,b
L08E9
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	add     #$1,b
	move    b,x:$B51
	rts
Sub08F3
	move    #$0,r6
	move    x:$B97,x0
	dor     x0,L092B
	move    #$B8A,a
	move    r6,x0
	add     x0,a
	move    a1,r0
	move    x:(r0),a
	tst     a               a1,r2
	beq     L092A
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$FA,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r0
	move    #$B5C,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),n0
	move    y:(r2+3858),n1
	move    #$B91,a
	move    r6,x0
	add     x0,a
	move    a1,r1
	move    x:(r1),n2
	move    x:(r0)+,x1
	move    r6,x0
	move    #$B5,y0
	mpy     y0,x0,a         #$7B0,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r5
	move    x1,x:(r5)+
	move    r6,x0
	move    #$1F,y0
	mpy     y0,x0,a         #>$0,x0
	asl     #23,a,a
	add     x0,a
	move    a1,r4
	move    x1,y:(r4)+
	jsr     Sub051E
L092A
	move    (r6)+
L092B
	move    x:$B7E,a
	tst     a
	beq     L0941
	move    x:$B8F,a
	tst     a
	beq     L0941
	move    #$483,r0
	move    #$6,n0
	move    y:$F13,n1
	move    #$2,n2
	move    x:(r0)+,x1
	move    #$B39,r5
	move    x1,x:(r5)+
	move    #>$9B,r4
	move    x1,y:(r4)+
	jsr     Sub051E
L0941
	rts
Sub0942
	move    #$13,a
	move    #$1,b
	move    #$390,n0
	move    #$0,n1
	move    #>$FA,r0
	jsr     >Sub0180
	tst     a
L094E
	bne     L094E
	rts
Sub0950
	rts
Sub0951
	rts
