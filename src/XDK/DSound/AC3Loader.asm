; The loader moves blocks between the scratch memory and the processor's memories by DMA, on a command in a:
; 0 resets it, 1 to 6 load a program into P memory at r0, 7 reads input channel n1 into X memory, 8 and 9, 12
; and 13 write X memory to an output FIFO, $A loads the configuration, $B flips the halves of the input buffers,
; and from $E on the commands own blocks of the scratch heap. Each command has two words in the table at
; Programs (the scratch address and the length) that DirectSound fills in. a comes back 0, or 4 when the heap
; is full.

Interrupts	equ	$FFFFC5		; bit 7: the DMA reached the end of its list; bit 10: it failed
Idle	equ	$FFFFC4
InterruptEnable_MAYBE	equ	$FFFFCA
DmaNextBlock	equ	$FFFFD4
DmaStartBlock	equ	$FFFFD5
DmaControl	equ	$FFFFD6		; 1 starts the list; bit 4: running
DmaConfig	equ	$FFFFD7

Programs	equ	$100
InputHalf	equ	Programs+2*$B	; $100 words into the input buffers on every other frame
HeapEntry	equ	Programs+2*$E	; the heap's scratch address and length

; DMA addresses of the three memories
XBase	equ	$0
YBase	equ	$1800
PBase	equ	$2800

	org	p:$180
Loader
	move    #Programs,r2
	move    a1,n2
	move    #$1,n5
	cmp     #$0,a
	beq     ResetLoader
	move    (r2)+n2
	move    (r2)+n2
	movem   p:(r2)+,r1
	cmp     #$E,a
	bge     ScratchBlock
	cmp     #$6,a
	ble     LoadProgram
	cmp     #$9,a
	beq     Command9
	cmp     #$A,a
	beq     LoadConfig
	cmp     #$B,a
	beq     FlipInput
	cmp     #$C,a
	beq     Command12
	cmp     #$D,a
	beq     Command13
	cmp     #$8,a
	beq     WriteOutput
	bra     ReadInput
HeapNext
	dc	$000000
HeapFree
	dc	$000000
	dc	$000000
	dc	$000001
DmaNode
	dc	$000000		; next node
	dc	$000000		; control
	dc	$000000		; count
	dc	$000000		; DMA address of the processor's memory
	dc	$000000		; scratch address in bytes
	dc	$000000
	dc	$000000
	dc	$000000
	dc	$000000
LoadConfig
	movem   p:(r2)+,a
	move    n0,x0
	cmp     x0,a            a1,n0
	bsr     ReadX
	bra     CommandDone
LoadProgram
	movem   p:(r2)+,n0
	bsr     ReadP
	bra     CommandDone
FlipInput
	movem   p:InputHalf,x0
	bchg    #8,x0
	movem   x0,p:InputHalf
	bra     CommandDone
ReadInput
	move    n1,b
	asl     #9,b,b
	move    r1,x0
	add     x0,b
	movem   p:InputHalf,a
	add     b,a
	move    a1,r1
	bsr     ReadX
	bra     CommandDone
WriteOutput
	move    n1,a
	cmp     #$0,a
	bne     CommandDone
	move    #$1,n2
	move    #$0,n4
	bsr     WriteFifo
	bra     CommandDone
Command9
	move    #$0,n2
	move    #$0,n4
	bsr     WriteFifo
	bra     CommandDone
Command12
	move    #$0,n2
	move    #$1,n4
	move    #$0,n5
	bsr     WriteFifo
	bra     CommandDone
Command13
	move    #$0,n2
	move    #$0,n4
	bsr     WriteFifo
	bra     CommandDone
TransferTable
	dc	ReadX
	dc	WriteX
	dc	ReadY
	dc	WriteY
	dc	ReadP
	dc	WriteP
ScratchBlock
	cmp     #$0,b
	beq     _allocate
	move    b1,n4
	move    #TransferTable-1,r4	; b is 1 to 6
	move    (r1)+n1
	movem   p:(r4+n4),r6
	jsr     (r6)
	bra     CommandDone
_allocate
	move    n0,b
	movem   p:HeapFree,a
	movem   p:HeapNext,x0
	sub     b,a
	blt     HeapFull
	add     x0,b            (r2)-
	movem   x0,p:(r2)+
	movem   n0,p:(r2)+
	movem   a1,p:HeapFree
	movem   b1,p:HeapNext
CommandDone
	clr     a
	rts
HeapFull
	move    #$4,a
	rts
ResetLoader
	movem   p:HeapEntry,x0
	movem   x0,p:HeapNext
	movem   p:HeapEntry+1,x0
	movem   x0,p:HeapFree
	clr     a               #HeapEntry,r0
	dor     #$24,_cleared
	movem   a,p:(r0)+
_cleared
	bsr     >InitDma
	bra     CommandDone
ReadX
	move    #DmaNode,r4
	move    r0,a1
	add     #XBase,a
	move    a1,r0
	jsr     >MakeReadNode
	jsr     >RunNode
	rts
WriteX
	move    #DmaNode,r4
	move    r0,a1
	add     #XBase,a
	move    a1,r0
	jsr     >MakeWriteNode
	jsr     >RunNode
	rts
WriteFifo
	move    #DmaNode,r4
	move    r0,a1
	add     #XBase,a
	move    a1,r0
	move    n2,a
	cmp     #$0,a
	bne     >_interleaved
	jsr     >MakeFifoNode
	bra     >_run
_interleaved
	jsr     >MakeInterleavedNode
_run
	jsr     >RunNode
	rts
ReadY
	move    #DmaNode,r4
	move    r0,a1
	add     #YBase,a
	move    a1,r0
	jsr     >MakeReadNode
	jsr     >RunNode
	rts
WriteY
	move    #DmaNode,r4
	move    r0,a1
	add     #YBase,a
	move    a1,r0
	jsr     >MakeWriteNode
	jsr     >RunNode
	rts
ReadP
	move    #DmaNode,r4
	move    r0,a1
	add     #PBase,a
	move    a1,r0
	jsr     >MakeReadNode
	jsr     >RunNode
	rts
WriteP
	move    #DmaNode,r4
	move    r0,a1
	add     #PBase,a
	move    a1,r0
	jsr     >MakeWriteNode
	jsr     >RunNode
	rts
MakeReadNode
	jsr     >WaitDmaIdle
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a		; the node is the last of its list
	movem   a1,p:(r5)+
	move    #$5BE0,a1		; scratch to the processor
	movem   a1,p:(r5)+
	movem   n0,p:(r5)+
	movem   r0,p:(r5)+
	move    r1,a
	lsl     #2,a
	movem   a1,p:(r5)+
	rts
MakeWriteNode
	jsr     >WaitDmaIdle
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a		; the node is the last of its list
	movem   a1,p:(r5)+
	move    #$5BE2,a1		; the processor to scratch
	movem   a1,p:(r5)+
	movem   n0,p:(r5)+
	movem   r0,p:(r5)+
	move    r1,a
	lsl     #2,a
	movem   a1,p:(r5)+
	rts
MakeFifoNode
	jsr     >WaitDmaIdle
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a		; the node is the last of its list
	movem   a1,p:(r5)+
	move    #$4602,a1		; to the FIFO in r1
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
MakeInterleavedNode
	jsr     >WaitDmaIdle
	move    r4,r5
	move    r4,a1
	and     #$3FFF,a
	or      #$4000,a		; the node is the last of its list
	movem   a1,p:(r5)+
	move    #$603,a1		; interleaved, to the FIFO in r1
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
WaitDmaIdle
	jset    #4,x:DmaControl,WaitDmaIdle
	movep   #$80,x:Interrupts
	rts
StartDma
	movep   #$1,x:DmaControl
_wait
	jclr    #4,x:DmaControl,_wait
	rts
WaitDmaEnd
	jset    #10,x:Interrupts,DmaError
	jclr    #7,x:Interrupts,WaitDmaEnd
	movep   #$80,x:Interrupts
	rts
RunNode
	move    r4,a
	add     #PBase,a
	movep   a,x:DmaNextBlock
	jsr     >StartDma
	clr     b
	move    n5,b
	cmp     #$0,b
	beq     >_done
	jsr     >WaitDmaEnd
_done
	rts
InitDma
	movep   #$FFF,x:Interrupts
	movep   #$1,x:Idle
	movep   #$0,x:InterruptEnable_MAYBE
	move    #$4000,x0
	move    x0,x:DmaStartBlock
	move    x0,x:DmaNextBlock
	movep   #$0,x:DmaConfig
	rts
DmaError
	bra     DmaError
