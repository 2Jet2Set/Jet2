; The encode processor's executive. Once a frame of 256 samples it loads the encoder's configuration (on the
; first of the six blocks of an AC-3 frame), then loads and runs the programs it asks for: the Dolby Surround
; encoder or a downmix, and the AC-3 encoder's three passes.

TimerEnable_MAYBE	equ	$FFFFB0
TimerReset_MAYBE	equ	$FFFFB1
TimerLimit_MAYBE	equ	$FFFFB2
TimerCount	equ	$FFFFB3		; counts processor cycles
Idle	equ	$FFFFC4
Interrupts	equ	$FFFFC5		; bit 1: a frame starts; a 1 written clears a bit

Loader	equ	$180
ProgramBase	equ	$300		; where the loader puts a program
ProgramEntry	equ	ProgramBase+4	; behind its four-word header

	include	'AC3Config.inc'	; loaded by the loader's command $A

	org	p:$0
SuperExec
	bra     Start
BlockIndex
	dc	$000000		; the block of the AC-3 frame, 0 to 5
SurroundReset
	dc	$000001		; the surround encoder's first call
EncodeReset
	dc	$000001		; the AC-3 encoder's first call
FrameCycles
	dc	$000000
FrameStart
	dc	$000000
OverrunMark
	dc	$CCCCCC		; $BBBBBB once a frame took too long
FrameCount
	dc	$000000
Start
	move    #$0,x0
	movem   x0,p:>FrameCycles
	movem   x0,p:>FrameStart
	movep   #$FFFFFF,x:TimerLimit_MAYBE
	movep   #$1,x:TimerEnable_MAYBE
	movep   #$1,x:TimerReset_MAYBE
	movec   #$0,sp
	movec   #$BE0,ep
	movec   #$20,sz
	bset    #20,omr
	clr     a
	movem   a0,p:>BlockIndex
	inc     a
	movem   a0,p:>SurroundReset
	movem   a0,p:>EncodeReset
	move    #>$0,a
	jsr     >Loader
	tst     a
	bne     >LoadFailed
	movep   #$2,x:Interrupts
FrameLoop
	movem   p:>FrameCount,a
	add     #$1,a
	movem   a,p:>FrameCount
	movep   #$1,x:Idle
	clr     a
_wait
	add     #$1,a
	jclr    #1,x:Interrupts,_wait
	move    x:TimerCount,x0
	movem   x0,p:>FrameStart
	movep   #$2,x:Interrupts
	movem   p:>BlockIndex,a
	tst     a               #Config,r0
	bne     _surround
	move    #$A,a
	move    #$20,n0
	jsr     >Loader
	tst     a
	bne     >LoadFailed
_surround
	move    x:Config+CfgSurround,a
	tst     a               #ProgramBase,r0
	beq     _downmix
	move    #$1,a
	jsr     >Loader
	tst     a
	bne     >LoadFailed
	movem   p:>SurroundReset,b
	move    #Config,r0
	jsr     >ProgramEntry
	move    #$0,x0
	movem   x0,p:>SurroundReset
	bra     _encode
_downmix
	move    x:Config+CfgDownmix,b
	tst     b               #ProgramBase,r0
	beq     _encode
	clr     a               #$5,x0
	cmp     #>$1,b
	tfr     x0,a            ifeq
	move    #$6,x0
	cmp     #>$2,b
	tfr     x0,a            ifeq
	tst     a
	beq     _encode
	jsr     >Loader
	tst     a
	bne     >LoadFailed
	move    #Config,r0
	jsr     >ProgramEntry
	bra     _encode
_encode
	move    x:Config+CfgEncode,a
	tst     a               #ProgramBase,r0
	beq     _next
	move    #$2,a
	jsr     >Loader
	tst     a
	bne     >LoadFailed
	move    #Config,r0
	movem   p:>EncodeReset,b
	movem   p:>BlockIndex,x0
	jsr     >ProgramEntry
	move    #ProgramBase,r0
	move    #$3,a
	jsr     >Loader
	tst     a
	bne     >LoadFailed
	movem   p:>EncodeReset,b
	jsr     >ProgramEntry
	move    #ProgramBase,r0
	move    #$4,a
	jsr     >Loader
	tst     a
	bne     >LoadFailed
	movem   p:>EncodeReset,b
	movem   p:>BlockIndex,x0
	jsr     >ProgramEntry
	move    #$0,x0
	movem   x0,p:>EncodeReset
_next
	movem   p:>BlockIndex,a
	add     #$1,a
	cmp     #$6,a
	clr     a               ifge
	movem   a1,p:>BlockIndex
	move    #$B,a
	jsr     >Loader
	move    x:TimerCount,a
	movem   p:>FrameStart,x0
	sub     x0,a
	movem   a1,p:>FrameCycles
	move    #$ACDA0,x0		; the frame's budget of cycles
	cmpu    x0,a
	blt     FrameLoop
	move    #$BBBBBB,x0
	movem   x0,p:>OverrunMark
Overrun
	bra     Overrun
_resume
	bra     FrameLoop
LoadFailed
	bra     FrameLoop
