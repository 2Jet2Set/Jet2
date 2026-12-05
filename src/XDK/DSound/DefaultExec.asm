; The global processor's default program. Every frame of 32 samples it reads DirectSound's mailbox from the
; scratch memory, loads the code and state it is sent, runs that code at ProcessFrame and sends the six speaker
; mix bins to the encode processor's input buffers and the twenty effect sends to the scratch memory.

TimerEnable_MAYBE	equ	$FFFFB0
TimerReset_MAYBE	equ	$FFFFB1
TimerLimit_MAYBE	equ	$FFFFB2
TimerCount	equ	$FFFFB3		; counts processor cycles
Idle	equ	$FFFFC4
Interrupts	equ	$FFFFC5		; bit 1: a frame starts; bit 7: the DMA reached the end of its list
DmaNextBlock	equ	$FFFFD4
DmaStartBlock	equ	$FFFFD5
DmaControl	equ	$FFFFD6		; 1 start, 2 stop, 3 freeze, 4 unfreeze; bit 3: frozen, bit 4: running
DmaConfig	equ	$FFFFD7

PBase	equ	$2800		; DMA address of P memory

; The mailbox, six words DirectSound keeps at scratch $800
StateOffset	equ	$0		; where the state goes, from X:$80
CodeLength	equ	$1
StateAddress	equ	$2
StateLength	equ	$3
Commands	equ	$4		; bit 0: new code, bit 1: new state

; DMA nodes, seven words each
MailboxIn	equ	$6
StateIn	equ	$C
CodeIn	equ	$12
MailboxOut	equ	$18
FxSendNode	equ	$1E
ScratchCursor	equ	$24
OutputList	equ	$25		; six nodes, one per speaker

ProcessCycles	equ	$7C
FrameCycles	equ	$7E
ProcessStart	equ	$7D
FrameStart	equ	$7F

MixBins	equ	$1400		; 32 words a bin
FxSendBins	equ	MixBins+11*$20

	org	p:$0
Start
	jsr     >ClearMemory
	move    #MailboxIn,r0
	move    #$0,r1
	move    #$800,r2
	move    #$6,r3
	jsr     >MakeReadNode
	move    #MailboxOut,r0
	move    #$0,r1
	move    #$800,r2
	move    #$6,r3
	jsr     >MakeWriteNode
	jsr     >BuildOutputList
	move    #FxSendNode,r0
	move    #FxSendBins,r1
	move    #$B000,r2
	move    #20*$20,r3
	jsr     >MakeWriteNode
	move    #$49E2,x0
	move    x0,x:(r0+1)
	move    #$0,x0
	move    x0,x:FrameStart
	move    x0,x:FrameCycles
	movep   #$FFFFFF,x:TimerLimit_MAYBE
	movep   #$1,x:TimerEnable_MAYBE
	movep   #$1,x:TimerReset_MAYBE
FrameLoop
	movep   #$1,x:Idle
	jsr     >WaitFrame
	move    x:TimerCount,x0
	move    x0,x:FrameStart
	jsr     >ServiceHost
	move    x:TimerCount,x0
	move    x0,x:ProcessStart
	jsr     >ProcessFrame
	clr     a
	move    x:TimerCount,a1
	move    x:ProcessStart,x0
	cmpu    x0,a
	blt     _send
	move    a1,a
	sub     x0,a
	move    a1,x:ProcessCycles
_send
	move    #OutputList,a
	jsr     >RunList
	move    #FxSendNode,a
	jsr     >RunList
	clr     a
	move    x:TimerCount,a1
	move    x:FrameStart,x0
	cmpu    x0,a
	blt     FrameLoop
	move    a1,a
	sub     x0,a
	move    a1,x:FrameCycles
	move    #$19E10,x0		; the frame's budget of cycles
	cmpu    x0,a
	blt     FrameLoop
	bra     FrameLoop
ServiceHost
	move    #MailboxIn,a
	jsr     >RunList
	move    x:Commands,x0
	move    #>$0,a
	cmp     x0,a
	beq     >_done
	jclr    #0,x:Commands,_state
	move    #>$80,r0
	move    #$F80,x0
	jsr     >ClearXFrom
	jsr     >ClearY
	movec   #$FFFFFF,m0
	movec   m0,m1
	movec   m0,m2
	movec   m0,m3
	movec   m0,m4
	movec   m0,m5
	move    #>CodeIn,r0
	move    #PBase+ProcessFrame,r1
	move    #$818,r2
	move    x:CodeLength,r3
	jsr     >MakeReadNode
	move    #CodeIn,a
	jsr     >RunList
_state
	jclr    #1,x:Commands,_done
	move    #>StateIn,r0
	move    #$80,a
	move    x:StateOffset,x0
	add     x0,a
	move    a,r1
	move    x:StateAddress,x0
	move    x0,r2
	move    x:StateLength,r3
	jsr     >MakeReadNode
	move    #StateIn,a
	jsr     >RunList
	move    #>$0,x0
	move    x0,x:Commands
	move    #MailboxOut,a
	jsr     >RunList
_done
	rts
; Each speaker's node copies a frame of its bin to a circular buffer of $800 bytes in the scratch memory.
BuildOutputList
	move    #>OutputList,r4
	move    #$8000,x0
	move    #>ScratchCursor,r1
	move    x0,x:(r1)
	move    #OutputList+7,a
	move    #>SpeakerBins,r2
	dor     #$6,_last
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
_last
	move    #OutputList,a
	jsr     >StartList
	add     #>5*7,a
	move    a,r4
	move    #$4000,x0		; the sixth node ends the list
	move    x0,x:(r4)+
	rts
; The speakers in the AC-3 encoder's order: left, centre, right, left and right surround, low frequencies
SpeakerBins
	dc	MixBins+0*$20
	dc	MixBins+2*$20
	dc	MixBins+1*$20
	dc	MixBins+4*$20
	dc	MixBins+5*$20
	dc	MixBins+3*$20
StartList
	bsr     >HaltDma
	movep   #$0,x:DmaConfig
	and     #$3FFF,a
	movep   a,x:DmaStartBlock
	movep   a,x:DmaNextBlock
	rts
MakeReadNode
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
MakeWriteNode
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
StartDma
	movep   #$1,x:DmaControl
_wait
	brclr   #4,x:DmaControl,_wait
	rts
StopDma
	movep   #$2,x:DmaControl
_wait
	brset   #4,x:DmaControl,_wait
	rts
FreezeDma
	movep   #$3,x:DmaControl
_wait
	brclr   #3,x:DmaControl,_wait
	rts
HaltDma
	movep   #$2,x:DmaControl
_stop
	brset   #4,x:DmaControl,_stop
	movep   #$3,x:DmaControl
_freeze
	brclr   #3,x:DmaControl,_freeze
	rts
UnfreezeDma
	movep   #$4,x:DmaControl
_wait
	brset   #3,x:DmaControl,_wait
	rts
ResumeDma
	movep   #$4,x:DmaControl
_unfreeze
	brset   #3,x:DmaControl,_unfreeze
	movep   #$1,x:DmaControl
_start
	brclr   #4,x:DmaControl,_start
	rts
WaitDmaEnd
	brclr   #7,x:Interrupts,WaitDmaEnd
	movep   #$80,x:Interrupts
	rts
RunList
	bsr     HaltDma
	and     #$FFDFFF,a
	movep   a,x:DmaNextBlock
	bsr     ResumeDma
	bsr     WaitDmaEnd
	rts
StartRunList
	bsr     HaltDma
	and     #$FFDFFF,a
	movep   a,x:DmaNextBlock
	bsr     ResumeDma
	rts
MakeFrameWriteNode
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
MakeFrameReadNode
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
ClearMemory
	movep   #$FFF,x:Interrupts
	move    #>$0,r0
	move    #$1000,x0
	jsr     >ClearXFrom
	jsr     >ClearY
	rts
WaitFrame
	jclr    #1,x:Interrupts,WaitFrame
	movep   #$2,x:Interrupts
	rts
ClearXFrom
	clr     a
	rep     x0
	move    a,x:(r0)+
	rts
ClearY
	move    #>$0,r0
	move    #$800,x0
	clr     a
	rep     x0
	move    a,y:(r0)+
	rts
; DirectSound loads the frame's processing here.
ProcessFrame
	nop
	rts
