; Smilebit's matrix stack, written in assembly: the stack and transform functions.

	.386
	.686p
	.mmx
	.xmm

MMATRIX segment para public 'CODE'
	assume ds:flat

; Layout: stand-in (ml pads an ALIGN 16 gap with lea nops; the original assembler jumped over the gap)
; The macro writes the gap bytes the original assembler emitted: a short jmp over the gap, then nops.
fill macro n
	if n eq 1
	db 90h
	elseif n eq 2
	db 8Bh, 0FFh
	elseif n eq 3
	db 8Dh, 49h, 0
	elseif n eq 4
	db 8Dh, 64h, 24h, 0
	elseif n eq 5
	db 0EBh, 3, 8Dh, 49h, 0
	elseif n eq 6
	db 8Dh, 9Bh, 0, 0, 0, 0
	elseif n eq 7
	db 8Dh, 0A4h, 24h, 0, 0, 0, 0
	elseif n eq 8
	db 0EBh, 6, 8Dh, 9Bh, 0, 0, 0, 0
	elseif n eq 9
	db 0EBh, 7, 8Dh, 0A4h, 24h, 0, 0, 0, 0
	elseif n eq 10
	db 0EBh, 8, 8Dh, 0A4h, 24h, 0, 0, 0, 0, 90h
	elseif n eq 11
	db 0EBh, 9, 8Dh, 0A4h, 24h, 0, 0, 0, 0, 8Bh, 0FFh
	elseif n eq 12
	db 0EBh, 10, 8Dh, 0A4h, 24h, 0, 0, 0, 0, 8Dh, 49h, 0
	elseif n eq 13
	db 0EBh, 11, 8Dh, 0A4h, 24h, 0, 0, 0, 0, 8Dh, 64h, 24h, 0
	elseif n eq 14
	db 0EBh, 12, 8Dh, 0A4h, 24h, 0, 0, 0, 0, 0EBh, 3, 8Dh, 49h, 0
	elseif n eq 15
	db 0EBh, 13, 8Dh, 0A4h, 24h, 0, 0, 0, 0, 8Dh, 9Bh, 0, 0, 0, 0
	endif
endm


	extern ?g_MMatrixScratchVectors@@3PAY03MA:dword
	extern ?g_fNegZeros@@3QBKB:dword
	extern ?g_fThrees@@3QBMB:dword
	extern ?g_lpMMatrix1Vector@@3PAUD3DVECTOR4@@A:dword
	extern ?g_lpMMatrixLookAt@@3PAPAMA:dword
	extern ?g_lpMatrixStackBase@@3PAMA:dword
	extern ?g_lplpCurrentMatrix@@3PAPAMA:dword
	extern ?s_lpSinCosTable@@3PAUMGLSINCOS@@A:dword
; Address: 0x001BA8A0
; Status: matching
; Symbol: ?IdentityMatrix@@YAXXZ
; Replace the top of the stack with an identity matrix
	public ?IdentityMatrix@@YAXXZ
?IdentityMatrix@@YAXXZ proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; prefetch the matrix into 2 cachelines (a cacheline is 32-bytes here)
	prefetchnta [eax]
	prefetchnta [eax+32]

	; ecx = 0.0f, edx = 1.0f
	mov ecx, 000000000h
	mov edx, 03f800000h

	; [1.0f, 0.0f, 0.0f, 0.0f]
	mov [eax + 00h * 4], edx
	mov [eax + 01h * 4], ecx
	mov [eax + 02h * 4], ecx
	mov [eax + 03h * 4], ecx

	; [0.0f, 1.0f, 0.0f, 0.0f]
	mov [eax + 04h * 4], ecx
	mov [eax + 05h * 4], edx
	mov [eax + 06h * 4], ecx
	mov [eax + 07h * 4], ecx

	; [0.0f, 0.0f, 1.0f, 0.0f]
	mov [eax + 08h * 4], ecx
	mov [eax + 09h * 4], ecx
	mov [eax + 0Ah * 4], edx
	mov [eax + 0Bh * 4], ecx

	; [0.0f, 0.0f, 0.0f, 1.0f]
	mov [eax + 0Ch * 4], ecx
	mov [eax + 0Dh * 4], ecx
	mov [eax + 0Eh * 4], ecx
	mov [eax + 0Fh * 4], edx
	ret
?IdentityMatrix@@YAXXZ endp

	fill 8
; Address: 0x001BA8F0
; Status: matching
; Symbol: ?LoadMatrix@@YIXPAM@Z
; Replace the top of the stack with the given matrix
	public ?LoadMatrix@@YIXPAM@Z
?LoadMatrix@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; prefetch the matrix into 2 cachelines (a cacheline is 32-bytes here)
	prefetchnta [eax]
	prefetchnta [eax+32]

	; fall through to faster MOVAPS if we are aligned to 16-byte boundary
	test ecx, 0fh
	jne short use_movups

	; *g_lplpCurrentMatrix = m;
	movaps xmm0, [ecx + 0 * 16]
	movaps xmm1, [ecx + 1 * 16]
	movaps xmm2, [ecx + 2 * 16]
	movaps xmm3, [ecx + 3 * 16]
	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm1
	movaps [eax + 2 * 16], xmm2
	movaps [eax + 3 * 16], xmm3
	ret

fill 11
use_movups:
	; *g_lplpCurrentMatrix = m;
	movups xmm0, [ecx + 0 * 16]
	movups xmm1, [ecx + 1 * 16]
	movups xmm2, [ecx + 2 * 16]
	movups xmm3, [ecx + 3 * 16]
	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm1
	movaps [eax + 2 * 16], xmm2
	movaps [eax + 3 * 16], xmm3
	ret
?LoadMatrix@@YIXPAM@Z endp

	fill 1
; Address: 0x001BA950
; Status: matching
; Symbol: ?StoreMatrix@@YIXPAM@Z
; Copy the top of the matrix stack to out
	public ?StoreMatrix@@YIXPAM@Z
?StoreMatrix@@YIXPAM@Z proc near
	; prefetch the matrix into 2 cachelines (a cacheline is 32-bytes here)
	prefetchnta [ecx]
	prefetchnta [ecx+32]

	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; fall through to faster MOVAPS if we are aligned to 16-byte boundary
	test ecx, 0fh
	jne short use_movups

	; out = *g_lplpCurrentMatrix
	movaps xmm0, [eax + 0 * 16]
	movaps xmm1, [eax + 1 * 16]
	movaps xmm2, [eax + 2 * 16]
	movaps xmm3, [eax + 3 * 16]
	movaps [ecx + 0 * 16], xmm0
	movaps [ecx + 1 * 16], xmm1
	movaps [ecx + 2 * 16], xmm2
	movaps [ecx + 3 * 16], xmm3
	ret

fill 11
use_movups:
	; out = *g_lplpCurrentMatrix
	movaps xmm0, [eax + 0 * 16]
	movaps xmm1, [eax + 1 * 16]
	movaps xmm2, [eax + 2 * 16]
	movaps xmm3, [eax + 3 * 16]
	movups [ecx + 0 * 16], xmm0
	movups [ecx + 1 * 16], xmm1
	movups [ecx + 2 * 16], xmm2
	movups [ecx + 3 * 16], xmm3
	ret
?StoreMatrix@@YIXPAM@Z endp

	fill 1
; Address: 0x001BA9B0
; Status: matching
; Symbol: ?GetCurrentMatrixPointer@@YAPAMXZ
	public ?GetCurrentMatrixPointer@@YAPAMXZ
?GetCurrentMatrixPointer@@YAPAMXZ proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]
	ret
?GetCurrentMatrixPointer@@YAPAMXZ endp

	fill 8
; Address: 0x001BA9C0
; Status: matching
; Symbol: ?PushMatrix@@YIXXZ
; Push a new matrix onto the stack
; The new matrix is copied from the previous head of the stack.
	public ?PushMatrix@@YIXXZ
?PushMatrix@@YIXXZ proc near
	; eax = *g_lplpCurrentMatrix
	mov edx, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [edx]

	; newMatrix = *g_lplpCurrentMatrix + sizeof Matrix
	mov ecx, eax
	add ecx, 040h
	
	; prefetch the matrix into 2 cachelines (a cacheline is 32-bytes here)
	prefetchnta [ecx]
	prefetchnta [ecx+32]

	; g_lplpCurrentMatrix = newMatrix
	mov [edx], ecx

	; newMatrix = oldMatrix
	movaps xmm0, [eax + 0 * 16]
	movaps xmm1, [eax + 1 * 16]
	movaps xmm2, [eax + 2 * 16]
	movaps xmm3, [eax + 3 * 16]
	movaps [ecx + 0 * 16], xmm0
	movaps [ecx + 1 * 16], xmm1
	movaps [ecx + 2 * 16], xmm2
	movaps [ecx + 3 * 16], xmm3
	ret
?PushMatrix@@YIXXZ endp

	fill 11
; Address: 0x001BAA00
; Status: matching
; Symbol: ?PushIdentityMatrix@@YAXXZ
; Push an identity matrix onto the stack
	public ?PushIdentityMatrix@@YAXXZ
?PushIdentityMatrix@@YAXXZ proc near
	; eax = *g_lplpCurrentMatrix
	mov edx, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [edx]

	; prefetch the new matrix into 2 cachelines (a cacheline is 32-bytes here)
	prefetchnta [eax+64+0]
	prefetchnta [eax+64+32]

	; ecx = 0.0f
	xor ecx, ecx

	; g_lplpCurrentMatrix += sizeof Matrix
	add eax, 040h
	mov [edx], eax

	; edx = 1.0f
	mov edx, 03f800000h

	; [1.0f, 0.0f, 0.0f, 0.0f]
	mov [eax + 00h * 4], edx
	mov [eax + 01h * 4], ecx
	mov [eax + 02h * 4], ecx
	mov [eax + 03h * 4], ecx

	; [0.0f, 1.0f, 0.0f, 0.0f]
	mov [eax + 04h * 4], ecx
	mov [eax + 05h * 4], edx
	mov [eax + 06h * 4], ecx
	mov [eax + 07h * 4], ecx

	; [0.0f, 0.0f, 1.0f, 0.0f]
	mov [eax + 08h * 4], ecx
	mov [eax + 09h * 4], ecx
	mov [eax + 0Ah * 4], edx
	mov [eax + 0Bh * 4], ecx

	; [0.0f, 0.0f, 0.0f, 1.0f]
	mov [eax + 0Ch * 4], ecx
	mov [eax + 0Dh * 4], ecx
	mov [eax + 0Eh * 4], ecx
	mov [eax + 0Fh * 4], edx
	ret
?PushIdentityMatrix@@YAXXZ endp

	fill 4
; Address: 0x001BAA50
; Status: matching
; Symbol: ?PopMatrix@@YIXXZ
; Remove head of the matrix stack, making whatever was beneath the new head
	public ?PopMatrix@@YIXXZ
?PopMatrix@@YIXXZ proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov ecx, [eax]
	sub ecx, 040h
	mov [eax], ecx
	ret
?PopMatrix@@YIXXZ endp

	fill 3
; Address: 0x001BAA60
; Status: matching
; Symbol: ?SetTranslateTransformed@@YAXMMM@Z
; Set the translation of the current matrix, but apply the linear part of the
; matrix to the translation first
	public ?SetTranslateTransformed@@YAXMMM@Z
?SetTranslateTransformed@@YAXMMM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; load parameters to low 32-bit lanes of XMM registers
	movss xmm0, [esp + 1 * 4] ; xmm0 = x
	movss xmm1, [esp + 2 * 4] ; xmm1 = y
	movss xmm2, [esp + 3 * 4] ; xmm2 = z

	; move parameters into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	addps xmm0, [eax + 3 * 16]
	addps xmm1, xmm2
	addps xmm0, xmm1
	movaps [eax + 3 * 16], xmm0
	ret
?SetTranslateTransformed@@YAXMMM@Z endp

	fill 1
; Address: 0x001BAAA0
; Status: matching
; Symbol: ?SetTranslateTransformedCoord@@YIXPAM@Z
; Set the translation of the current matrix, but apply the linear part of the
; matrix to the translation first
	public ?SetTranslateTransformedCoord@@YIXPAM@Z
?SetTranslateTransformedCoord@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix;
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; load v[0], v[1], v[2] to low 32-bit lanes of XMM registers
	movss xmm0, [ecx + 0 * 4] ; xmm0 = x
	movss xmm1, [ecx + 1 * 4] ; xmm1 = y
	movss xmm2, [ecx + 2 * 4] ; xmm2 = z

	; move parameters into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	addps xmm0, [eax + 3 * 16]
	addps xmm1, xmm2
	addps xmm0, xmm1
	movaps [eax + 3 * 16], xmm0
	ret
?SetTranslateTransformedCoord@@YIXPAM@Z endp

	fill 5
; Address: 0x001BAAE0
; Status: matching
; Symbol: ?TranslateTransformed@@YIXPAM@Z
; Subtract v from the translation of the current matrix, but apply the linear
; part of the matrix to v first
	public ?TranslateTransformed@@YIXPAM@Z
?TranslateTransformed@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix;
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; load v[0], v[1], v[2] to low 32-bit lanes of XMM registers
	movss xmm0, [ecx + 0 * 4] ; xmm0 = x
	movss xmm1, [ecx + 1 * 4] ; xmm1 = y
	movss xmm2, [ecx + 2 * 4] ; xmm2 = z

	; move parameters into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	movaps xmm3, [eax + 3 * 16]
	subps xmm3, xmm0
	addps xmm1, xmm2
	subps xmm3, xmm1
	movaps [eax + 3 * 16], xmm3
	ret
?TranslateTransformed@@YIXPAM@Z endp

	fill 2
; Address: 0x001BAB20
; Status: matching
; Symbol: ?TransformVertex@@YIXPAM0@Z
; Apply the matrix to v and store the result in the out parameter
; If v is NULL, it is treated as a 0 vector (i.e. the output is just the matrix's
; translation).
	public ?TransformVertex@@YIXPAM0@Z
?TransformVertex@@YIXPAM0@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; v == NULL?
	test edx, edx
	je short zero_vector

	; load v[0], v[1], v[2] to low 32-bit lanes of XMM registers
	movss xmm0, [edx + 0 * 4]
	movss xmm1, [edx + 1 * 4]
	movss xmm2, [edx + 2 * 4]

	; move parameters into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	addps xmm0, [eax + 3 * 16]
	addps xmm1, xmm2
	addps xmm0, xmm1

	movaps xmm1, xmm0
	movaps xmm2, xmm0

	; copy lane 1 into all 4 lanes of XMM1
	shufps xmm1, xmm1, 055h

	; copy lane 2 into all 4 lanes of XMM2
	shufps xmm2, xmm2, 0aah

	movss [ecx + 0 * 4], xmm0
	movss [ecx + 1 * 4], xmm1
	movss [ecx + 2 * 4], xmm2
	ret

fill 9
zero_vector:
	; load currentMatrix[3]
	movss xmm0, [eax + (3 * 16) + (0 * 4)]
	movss xmm1, [eax + (3 * 16) + (1 * 4)]
	movss xmm2, [eax + (3 * 16) + (2 * 4)]

	; out = currentMatrix[3]
	movss [ecx + 0 * 4], xmm0
	movss [ecx + 1 * 4], xmm1
	movss [ecx + 2 * 4], xmm2
	ret
?TransformVertex@@YIXPAM0@Z endp

	fill 2
; Address: 0x001BABA0
; Status: matching
; Symbol: ?TransformVertices@@YIXPAUMGLTRANSFORMVERTICES@@K@Z
; Transform n 3D vectors from the src member to the dst member of srcDst
	public ?TransformVertices@@YIXPAUMGLTRANSFORMVERTICES@@K@Z
?TransformVertices@@YIXPAUMGLTRANSFORMVERTICES@@K@Z proc near
	push ebx
	push esi
	push edi
	mov eax, [ecx + 0 * 4] ; eax = m_lpfDst
	mov ebx, [ecx + 1 * 4] ; ebx = m_lpfSrc
	mov esi, [ecx + 2 * 4] ; esi = m_lpfDstStrideBytes
	mov ecx, [ecx + 3 * 4] ; ecx = m_lpfSrcStrideBytes

	; edi = *g_lplpCurrentMatrix
	mov edi, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov edi, [edi]

transform_vertex:
	; load m_lpfSrc
	movss xmm0, [ebx + 0 * 4]
	movss xmm1, [ebx + 1 * 4]
	movss xmm2, [ebx + 2 * 4]

	; prefetch the matrix into a cacheline
	prefetchnta [eax]

	; move m_lpfSrc into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	; m_lpfSrc *= currentMatrix
	mulps xmm0, [edi + 0 * 16]
	mulps xmm1, [edi + 1 * 16]
	mulps xmm2, [edi + 2 * 16]

	addps xmm0, [edi + 3 * 16]
	addps xmm1, xmm2
	addps xmm0, xmm1
	movaps [eax], xmm0

	; loop to next vertex
	add ebx, ecx
	add eax, esi
	dec edx
	jne short transform_vertex
	pop edi
	pop esi
	pop ebx
	ret
?TransformVertices@@YIXPAUMGLTRANSFORMVERTICES@@K@Z endp

	fill 10
; Address: 0x001BAC00
; Status: matching
; Symbol: ?TransformNormal@@YIXPAM0@Z
; Apply linear part of the current matrix to v, storing the result in out
	public ?TransformNormal@@YIXPAM0@Z
?TransformNormal@@YIXPAM0@Z proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; load v
	movss xmm0, [edx + 0 * 4]
	movss xmm1, [edx + 1 * 4]
	movss xmm2, [edx + 2 * 4]

	; move v into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	addps xmm0, xmm1
	addps xmm0, xmm2

	movaps xmm1, xmm0
	movaps xmm2, xmm0

	; copy lane 1 into all 4 lanes of XMM1
	shufps xmm1, xmm1, 055h

	; copy lane 2 into all 4 lanes of XMM2
	shufps xmm2, xmm2, 0aah

	movss [ecx + 0 * 4], xmm0
	movss [ecx + 1 * 4], xmm1
	movss [ecx + 2 * 4], xmm2
	ret
?TransformNormal@@YIXPAM0@Z endp

	fill 1
; Address: 0x001BAC50
; Status: matching
; Symbol: ?RotateCoord@@YIXPAHH@Z
; Rotate the current matrix by three 16-bit angles pointed to by "angles" (about
; x-axis, y-axis, and then z-axis)
	public ?RotateCoord@@YIXPAHH@Z
?RotateCoord@@YIXPAHH@Z proc near
	mov eax, [ecx + 0 * 4] ; angles[0]
	mov edx, [ecx + 1 * 4] ; angles[1]
	mov ecx, [ecx + 2 * 4] ; angles[2]

	push eax
	push edx
	call ?RotateZ@@YIXH@Z ; ecx = angles[2]

	pop ecx
	call ?RotateY@@YIXH@Z ; ecx = angles[1]

	pop ecx
	call ?RotateX@@YIXH@Z ; ecx = angles[0]
	ret
?RotateCoord@@YIXPAHH@Z endp

	fill 4
; Address: 0x001BAC70
; Status: matching
; Symbol: ?Rotate@@YIXPAUMGLROTATE@@@Z
; Rotate current matrix the given 16-bit angle about the specified axis
; Uses Rodrigues' rotation formula.
	public ?Rotate@@YIXPAUMGLROTATE@@@Z
?Rotate@@YIXPAUMGLROTATE@@@Z proc near
	; MGLROTATE* eax = rotation
	mov eax, ecx
	mov edx, [?g_lpMMatrix1Vector@@3PAUD3DVECTOR4@@A]

	; angle = s_lpSinCosTable[(rotation->angle >> 1) & 0x7ff8]
	mov ecx, [eax + 0Ch] ; MGLROTATE.angle
	sar ecx, 01h
	and ecx, 07ff8h
	add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]

	; load sin/cos values from table
	movss xmm0, [ecx + 4] ; xmm0 = cos
	movss xmm1, [ecx]     ; xmm1 = sin

	; ecx = g_lpMatrixStackBase (0x264C08), unlike the other matrix functions,
	; which go through *g_lplpCurrentMatrix; the current matrix is reloaded
	; below. Whether 0x264C08 is really the stack base is an open naming question.
	mov ecx, [?g_lpMatrixStackBase@@3PAMA]
	movss [?g_MMatrixScratchVectors@@3PAY03MA], xmm0

	movaps xmm2, [edx]
	movups xmm3, [eax]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0

	subps xmm2, xmm0
	mulps xmm1, xmm3
	mulps xmm2, xmm3

	movaps [ecx + (3 * 16)], xmm1
	movaps xmm4, xmm3
	movaps xmm5, xmm3

	shufps xmm3, xmm3, 0
	shufps xmm4, xmm4, 055h
	shufps xmm5, xmm5, 0aah

	mulps xmm3, xmm2 
	mulps xmm4, xmm2
	mulps xmm5, xmm2

	movaps [ecx + 0 * 16], xmm3
	movaps [ecx + 1 * 16], xmm4
	movaps [ecx + 2 * 16], xmm5

	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	movss xmm0, [ecx]
	addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA]

	; xmm1 = currentMatrix[0][1] + currentMatrix[3][2]
	movss xmm1, [ecx + (0 * 16) + (1 * 4)]
	addss xmm1, [ecx + (3 * 16) + (2 * 4)]

	; xmm2 = currentMatrix[0][2] - currentMatrix[3][1]
	movss xmm2, [ecx + (0 * 16) + (2 * 4)]
	subss xmm2, [ecx + (3 * 16) + (1 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	addps xmm0, xmm1
	addps xmm0, xmm2
	
	; xmm1 = currentMatrix[1][0] - currentMatrix[3][2]
	movss xmm1, [ecx + (1 * 16) + (0 * 4)]
	subss xmm1, [ecx + (3 * 16) + (2 * 4)]

	; xmm2 = currentMatrix[1][1] + scratchVectors[0]
	movss xmm2, [ecx + (1 * 16) + (1 * 4)]
	addss xmm2, [?g_MMatrixScratchVectors@@3PAY03MA]

	; xmm3 = currentMatrix[1][2] + currentMatrix[3][0]
	movss xmm3, [ecx + (1 * 16) + (2 * 4)]
	addss xmm3, [ecx + (3 * 16) + (0 * 4)]

	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0

	mulps xmm1, [eax + 0 * 16]
	mulps xmm2, [eax + 1 * 16]
	mulps xmm3, [eax + 2 * 16]

	addps xmm1, xmm2
	addps xmm1, xmm3

	; xmm2 = currentMatrix[2][0] + currentMatrix[3][1]
	movss xmm2, [ecx + (2 * 16) + (0 * 4)]
	addss xmm2, [ecx + (3 * 16) + (1 * 4)]

	; xmm3 = currentMatrix[2][1] - currentMatrix[3][0]
	movss xmm3, [ecx + (2 * 16) + (1 * 4)]
	subss xmm3, [ecx + (3 * 16) + (0 * 4)]

	; xmm4 = currentMatrix[2][2] + scratchVectors[0]
	movss xmm4, [ecx + (2 * 16) + (2 * 4)]
	addss xmm4, [?g_MMatrixScratchVectors@@3PAY03MA]

	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0
	shufps xmm4, xmm4, 0

	mulps xmm2, [eax + 0 * 16]
	mulps xmm3, [eax + 1 * 16]
	mulps xmm4, [eax + 2 * 16]

	addps xmm2, xmm3
	addps xmm2, xmm4

	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm1
	movaps [eax + 2 * 16], xmm2
	ret
?Rotate@@YIXPAUMGLROTATE@@@Z endp

	fill 3
; Address: 0x001BADB0
; Status: matching
; Symbol: ?MultiMatrix@@YIXPAM@Z
; Multiply m and the matrix at the top of the stack, replacing the latter
	public ?MultiMatrix@@YIXPAM@Z
?MultiMatrix@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; xmm4 = currentMatrix[0]
	; xmm5 = currentMatrix[1]
	; xmm6 = currentMatrix[2]
	; xmm7 = currentMatrix[3]
	movaps xmm4, [eax + 0 * 16]
	movaps xmm5, [eax + 1 * 16]
	movaps xmm6, [eax + 2 * 16]
	movaps xmm7, [eax + 3 * 16]

	; xmm0 = m[0][0]
	; xmm1 = m[0][1]
	; xmm2 = m[0][2]
	movss xmm0, [ecx + (0 * 16) + (0 * 4)]
	movss xmm1, [ecx + (0 * 16) + (1 * 4)]
	movss xmm2, [ecx + (0 * 16) + (2 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	; xmm0 = m[0][0] * currentMatrix[0]
	; xmm1 = m[0][1] * currentMatrix[1]
	; xmm2 = m[0][2] * currentMatrix[2]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6

	; currentMatrix[0] = xmm0 + xmm1 + xmm2
	addps xmm0, xmm1
	addps xmm0, xmm2
	movaps [eax + 0 * 16], xmm0

	; xmm0 = m[1][0]
	; xmm1 = m[1][1]
	; xmm2 = m[1][2]
	movss xmm0, [ecx + (1 * 16) + (0 * 4)]
	movss xmm1, [ecx + (1 * 16) + (1 * 4)]
	movss xmm2, [ecx + (1 * 16) + (2 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	; xmm0 = m[1][0] * currentMatrix[0]
	; xmm1 = m[1][1] * currentMatrix[1]
	; xmm2 = m[1][2] * currentMatrix[2]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6

	; currentMatrix[1] = xmm0 + xmm1 + xmm2
	addps xmm0, xmm1
	addps xmm0, xmm2
	movaps [eax + 1 * 16], xmm0

	; xmm0 = m[2][0]
	; xmm1 = m[2][1]
	; xmm2 = m[2][2]
	movss xmm0, [ecx + (2 * 16) + (0 * 4)]
	movss xmm1, [ecx + (2 * 16) + (1 * 4)]
	movss xmm2, [ecx + (2 * 16) + (2 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	; xmm0 = m[2][0] * currentMatrix[0]
	; xmm1 = m[2][1] * currentMatrix[1]
	; xmm2 = m[2][2] * currentMatrix[2]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6

	; currentMatrix[2] = xmm0 + xmm1 + xmm2
	addps xmm0, xmm1
	addps xmm0, xmm2
	movaps [eax + 2 * 16], xmm0

	; xmm0 = m[3][0]
	; xmm1 = m[3][1]
	; xmm2 = m[3][2]
	; xmm3 = m[3][3]
	movss xmm0, [ecx + (3 * 16) + (0 * 4)]
	movss xmm1, [ecx + (3 * 16) + (1 * 4)]
	movss xmm2, [ecx + (3 * 16) + (2 * 4)]
	movss xmm3, [ecx + (3 * 16) + (3 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0

	; xmm0 = m[3][0] * currentMatrix[0]
	; xmm1 = m[3][1] * currentMatrix[1]
	; xmm2 = m[3][2] * currentMatrix[2]
	; xmm3 = m[3][3] * currentMatrix[3]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6
	mulps xmm3, xmm7

	; currentMatrix[3] = xmm0 + xmm1 + xmm2 + xmm3
	addps xmm0, xmm1
	addps xmm2, xmm3
	addps xmm0, xmm2
	movaps [eax + 3 * 16], xmm0
	ret
?MultiMatrix@@YIXPAM@Z endp

	fill 4
; Address: 0x001BAE90
; Status: matching
; Symbol: ?MultiMatrixReverse@@YIXPAM@Z
; Multiply the matrix at the top of the stack and m, replacing the former
; Effectively MultiMatrix() with multiplication order swapped (AB instead of BA
; for matrices A and B).
	public ?MultiMatrixReverse@@YIXPAM@Z
?MultiMatrixReverse@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; xmm4 = m[0]
	; xmm5 = m[1]
	; xmm6 = m[2]
	; xmm7 = m[3]
	movups xmm4, [ecx + 0 * 16]
	movups xmm5, [ecx + 1 * 16]
	movups xmm6, [ecx + 2 * 16]
	movups xmm7, [ecx + 3 * 16]

	; xmm0 = currentMatrix[0][0]
	; xmm1 = currentMatrix[0][1]
	; xmm2 = currentMatrix[0][2]
	movss xmm0, [eax + (0 * 16) + (0 * 4)]
	movss xmm1, [eax + (0 * 16) + (1 * 4)]
	movss xmm2, [eax + (0 * 16) + (2 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	; xmm0 = currentMatrix[0] * m[0][0]
	; xmm1 = currentMatrix[1] * m[0][1]
	; xmm2 = currentMatrix[2] * m[0][2]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6

	; currentMatrix[0] = xmm0 + xmm1 + xmm2
	addps xmm0, xmm1
	addps xmm0, xmm2
	movaps [eax + 0 * 16], xmm0

	; xmm0 = currentMatrix[1][0]
	; xmm1 = currentMatrix[1][1]
	; xmm2 = currentMatrix[1][2]
	movss xmm0, [eax + (1 * 16) + (0 * 4)]
	movss xmm1, [eax + (1 * 16) + (1 * 4)]
	movss xmm2, [eax + (1 * 16) + (2 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	; xmm0 = currentMatrix[0] * m[1][0]
	; xmm1 = currentMatrix[1] * m[1][1]
	; xmm2 = currentMatrix[2] * m[1][2]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6

	; currentMatrix[1] = xmm0 + xmm1 + xmm2
	addps xmm0, xmm1
	addps xmm0, xmm2
	movaps [eax + 1 * 16], xmm0

	; xmm0 = currentMatrix[2][0]
	; xmm1 = currentMatrix[2][1]
	; xmm2 = currentMatrix[2][2]
	movss xmm0, [eax + (2 * 16) + (0 * 4)]
	movss xmm1, [eax + (2 * 16) + (1 * 4)]
	movss xmm2, [eax + (2 * 16) + (2 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	
	; xmm0 = currentMatrix[0] * m[2][0]
	; xmm1 = currentMatrix[1] * m[2][1]
	; xmm2 = currentMatrix[2] * m[2][2]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6

	; currentMatrix[2] = xmm0 + xmm1 + xmm2
	addps xmm0, xmm1
	addps xmm0, xmm2
	movaps [eax + 2 * 16], xmm0

	; xmm0 = currentMatrix[3][0]
	; xmm1 = currentMatrix[3][1]
	; xmm2 = currentMatrix[3][2]
	; xmm3 = currentMatrix[3][3]
	movss xmm0, [eax + (3 * 16) + (0 * 4)]
	movss xmm1, [eax + (3 * 16) + (1 * 4)]
	movss xmm2, [eax + (3 * 16) + (2 * 4)]
	movss xmm3, [eax + (3 * 16) + (3 * 4)]

	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0
	
	; xmm0 = currentMatrix[0] * m[3][0]
	; xmm1 = currentMatrix[1] * m[3][1]
	; xmm2 = currentMatrix[2] * m[3][2]
	; xmm3 = currentMatrix[3] * m[3][3]
	mulps xmm0, xmm4
	mulps xmm1, xmm5
	mulps xmm2, xmm6
	mulps xmm3, xmm7

	; currentMatrix[3] = xmm0 + xmm1 + xmm2 + xmm3
	addps xmm0, xmm1
	addps xmm2, xmm3
	addps xmm0, xmm2
	movaps [eax + 3 * 16], xmm0
	ret
?MultiMatrixReverse@@YIXPAM@Z endp

	fill 4
; Address: 0x001BAF70
; Status: matching
; Symbol: ?LookAt@@YIXPAM0H@Z
; In practice, subtracts "from" from the translation of the current matrix
; Then spends a whole bunch more time modifying a statically allocated
; matrix that only this function appears to access.  Intention unclear,
; but it bears incredible similarity to LookAt() from Yakuza 1, which
; modifies the current matrix rather than this other statically
; allocated one, hence the name.
	public ?LookAt@@YIXPAM0H@Z
?LookAt@@YIXPAM0H@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; currentMatrix[3] = currentMatrix[3] - from
	movss xmm0, [eax + (3 * 16) + (0 * 4)]
	movss xmm1, [eax + (3 * 16) + (1 * 4)]
	movss xmm2, [eax + (3 * 16) + (2 * 4)]
	subss xmm0, [ecx + 0 * 4]
	subss xmm1, [ecx + 1 * 4]
	subss xmm2, [ecx + 2 * 4]
	movss [eax + (3 * 16) + (0 * 4)], xmm0
	movss [eax + (3 * 16) + (1 * 4)], xmm1
	movss [eax + (3 * 16) + (2 * 4)], xmm2

	; scratchVectors[1][2] = to[0] - from[0]
	; scratchVectors[0][1] = to[1] - from[1]
	; scratchVectors[1][0] = to[2] - from[2]
	movss xmm0, [edx + 0 * 4]
	movss xmm1, [edx + 1 * 4]
	movss xmm2, [edx + 2 * 4]
	subss xmm0, [ecx + 0 * 4]
	subss xmm1, [ecx + 1 * 4]
	subss xmm2, [ecx + 2 * 4]
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (2 * 4)], xmm0
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (1 * 4)], xmm1
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (0 * 4)], xmm2

	; scratchVectors[1][3] = (to[0] - from[0])^2
	; scratchVectors[0][2] = (to[1] - from[1])^2
	; scratchVectors[1][1] = (to[2] - from[2])^2
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (3 * 4)], xmm0
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (2 * 4)], xmm1
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (1 * 4)], xmm2

	; sqrt((to[0] - from[0]) + (to[2] - from[2])^2) > 10/3
	addss xmm0, xmm2
	rsqrtss xmm0, xmm0
	comiss xmm0, [?g_fThrees@@3QBMB]
	ja above_ten_thirds

	; not above 10/3, fallthrough to here
	rcpss xmm2, xmm0
	movss xmm1, xmm0
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)], xmm2
	mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (2 * 4)]
	mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (0 * 4)]
	movss xmm2, xmm0
	xorps xmm2, [?g_fNegZeros@@3QBKB]

	; lookAt = [xmm1, 0, xmm0]
	;          [0,    1,    0]
	;          [xmm2, 0, xmm1]
	mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	mov ecx, 000000000h ; 0.0f
	mov edx, 03f800000h ; 1.0f
	movss [eax + (0 * 16) + (0 * 4)], xmm1
	mov   [eax + (0 * 16) + (1 * 4)], ecx
	movss [eax + (0 * 16) + (2 * 4)], xmm0
	mov   [eax + (1 * 16) + (0 * 4)], ecx
	mov   [eax + (1 * 16) + (1 * 4)], edx
	mov   [eax + (1 * 16) + (2 * 4)], ecx
	movss [eax + (2 * 16) + (0 * 4)], xmm2
	mov   [eax + (2 * 16) + (1 * 4)], ecx
	movss [eax + (2 * 16) + (2 * 4)], xmm1

	; MultiMatrixReverse(lookAt)
	mov ecx, eax
	call ?MultiMatrixReverse@@YIXPAM@Z

	; xmm0 = sqrt(scratchVectors[1][3] + scratchVectors[0][2] + scratchVectors[1][1]) * scratchVectors[0][1]
	; xmm1 = sqrt(scratchVectors[1][3] + scratchVectors[0][2] + scratchVectors[1][1]) * scratchVectors[0][3]
	; xmm2 = sqrt(scratchVectors[1][3] + scratchVectors[0][2] + scratchVectors[1][1]) ^ -0.0f
	movss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (3 * 4)]
	addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (2 * 4)]
	addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (1 * 4)]
	rsqrtss xmm0, xmm0
	movss xmm1, xmm0
	mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (1 * 4)]
	mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)]
	movss xmm2, xmm0
	xorps xmm2, [?g_fNegZeros@@3QBKB]
	
	; lookAt = [1,    0,    0]
	;          [0, xmm1, xmm0]
	;          [0, xmm2, xmm1]
	mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	mov edx, 03f800000h ; 1.0f
	mov ecx, 000000000h ; 0.0f
	mov   [eax + (0 * 16) + (0 * 4)], edx
	mov   [eax + (0 * 16) + (1 * 4)], ecx
	mov   [eax + (0 * 16) + (2 * 4)], ecx
	mov   [eax + (1 * 16) + (0 * 4)], ecx
	movss [eax + (1 * 16) + (1 * 4)], xmm1
	movss [eax + (1 * 16) + (2 * 4)], xmm0
	mov   [eax + (2 * 16) + (0 * 4)], ecx
	movss [eax + (2 * 16) + (1 * 4)], xmm2
	movss [eax + (2 * 16) + (2 * 4)], xmm1

	; MultiMatrixReverse(lookAt)
	mov ecx, eax
	call ?MultiMatrixReverse@@YIXPAM@Z

	; skip else condition
	jmp after_sqrt_check

fill 5
above_ten_thirds:
	addss xmm1, xmm2
	rsqrtss xmm0, xmm1
	rcpss xmm2, xmm0
	movss xmm1, xmm0
	movss [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)], xmm2
	mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (1 * 4)]
	mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (0 * 4)]
	movss xmm2, xmm0
	xorps xmm2, [?g_fNegZeros@@3QBKB]

	; lookAt = [1,    0,    0]
	;          [0, xmm1, xmm0]
	;          [0, xmm2, xmm1]
	mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	mov edx, 03f800000h ; 1.0f
	mov ecx, 000000000h ; 0.0f
	mov   [eax + (0 * 16) + (0 * 4)], edx
	mov   [eax + (0 * 16) + (1 * 4)], ecx
	mov   [eax + (0 * 16) + (2 * 4)], ecx
	mov   [eax + (1 * 16) + (0 * 4)], ecx
	movss [eax + (1 * 16) + (1 * 4)], xmm1
	movss [eax + (1 * 16) + (2 * 4)], xmm0
	mov   [eax + (2 * 16) + (0 * 4)], ecx
	movss [eax + (2 * 16) + (1 * 4)], xmm2
	movss [eax + (2 * 16) + (2 * 4)], xmm1

	; MultiMatrixReverse(lookAt)
	mov ecx, eax
	call ?MultiMatrixReverse@@YIXPAM@Z

	; xmm0 = sqrt(scratchVectors[1][3] + scratchVectors[0][2] + scratchVectors[1][1]) * scratchVectors[1][2]
	; xmm1 = sqrt(scratchVectors[1][3] + scratchVectors[0][2] + scratchVectors[1][1]) * scratchVectors[0][3]
	; xmm2 = sqrt(scratchVectors[1][3] + scratchVectors[0][2] + scratchVectors[1][1]) ^ -0.0f
	movss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (3 * 4)]
	addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (2 * 4)]
	addss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (1 * 4)]
	rsqrtss xmm0, xmm0
	movss xmm1, xmm0
	mulss xmm0, [?g_MMatrixScratchVectors@@3PAY03MA + (1 * 16) + (2 * 4)]
	mulss xmm1, [?g_MMatrixScratchVectors@@3PAY03MA + (0 * 16) + (3 * 4)]
	movss xmm2, xmm0
	xorps xmm2, [?g_fNegZeros@@3QBKB]
	
	; lookAt = [xmm1, 0, xmm0]
	;          [0,    1,    0]
	;          [xmm2, 0, xmm1]
	mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	mov ecx, 000000000h ; 0.0f
	mov edx, 03f800000h ; 1.0f
	movss [eax + (0 * 16) + (0 * 4)], xmm1
	mov   [eax + (0 * 16) + (1 * 4)], ecx
	movss [eax + (0 * 16) + (2 * 4)], xmm0
	mov   [eax + (1 * 16) + (0 * 4)], ecx
	mov   [eax + (1 * 16) + (1 * 4)], edx
	mov   [eax + (1 * 16) + (2 * 4)], ecx
	movss [eax + (2 * 16) + (0 * 4)], xmm2
	mov   [eax + (2 * 16) + (1 * 4)], ecx
	movss [eax + (2 * 16) + (2 * 4)], xmm1

	; MultiMatrixReverse(lookAt)
	mov ecx, eax
	call ?MultiMatrixReverse@@YIXPAM@Z

; NOT aligned for some reason
after_sqrt_check:
	; return now if the angle is zero
	mov ecx, [esp + 04h]
	test ecx, ecx
	jne short continue
	ret 04h ; clean up angle (from/to are in ecx and edx)

fill 7
continue:
	; ecx = s_lpSinCosTable[(angle >> 1) & 0x7ff8]
	sar ecx, 01h
	and ecx, 07ff8h
	add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]
	fld dword ptr [ecx]     ; sine
	fld dword ptr [ecx + 4] ; cosine

	; lookAt = [cos(a), -sin(a), 0]
	;          [sin(a),  cos(a), 0]
	;          [0,       0,      1]
	mov eax, [?g_lpMMatrixLookAt@@3PAPAMA]
	mov ecx, 0
	mov edx, 03f800000h
	mov  [eax + (0 * 16) + (2 * 4)], ecx
	mov  [eax + (1 * 16) + (2 * 4)], ecx
	mov  [eax + (2 * 16) + (0 * 4)], ecx
	mov  [eax + (2 * 16) + (1 * 4)], ecx
	mov  [eax + (2 * 16) + (2 * 4)], edx
	fst  dword ptr [eax + (0 * 16) + (0 * 4)] ; cos(a)
	fstp dword ptr [eax + (1 * 16) + (1 * 4)] ; cos(a)
	fst  dword ptr [eax + (1 * 16) + (0 * 4)] ; sin(a)
	fchs                            ; <neg>
	fstp dword ptr [eax + (0 * 16) + (1 * 4)] ; -sin(a)

	; MultiMatrixReverse(lookAt)
	mov ecx, eax
	call ?MultiMatrixReverse@@YIXPAM@Z
	ret 4
?LookAt@@YIXPAM0H@Z endp

	fill 8
; Address: 0x001BB230
; Status: matching
; Symbol: ?Scale@@YAXMMM@Z
; Scale the current matrix by the given value in each dimension
	public ?Scale@@YAXMMM@Z
?Scale@@YAXMMM@Z proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	
	; load parameters
	movss xmm0, [esp + 1 * 4] ; xmm0 = x
	movss xmm1, [esp + 2 * 4] ; xmm1 = y
	movss xmm2, [esp + 3 * 4] ; xmm2 = z
	mov eax, [eax]            ; eax = *g_lplpCurrentMatrix

	; move parameters into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm1
	movaps [eax + 2 * 16], xmm2
	ret
?Scale@@YAXMMM@Z endp

	fill 4
; Address: 0x001BB270
; Status: matching
; Symbol: ?ScaleCoord@@YIXPAM@Z
; Scale the current matrix by the given value in each dimension (x, y, z)
	public ?ScaleCoord@@YIXPAM@Z
?ScaleCoord@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]
	
	; load v
	movss xmm0, [ecx + 0 * 4] ; xmm0 = v[0]
	movss xmm1, [ecx + 1 * 4] ; xmm1 = v[1]
	movss xmm2, [ecx + 2 * 4] ; xmm2 = v[2]

	; move v into all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm1
	movaps [eax + 2 * 16], xmm2
	ret
?ScaleCoord@@YIXPAM@Z endp

	fill 8
; Address: 0x001BB2B0
; Status: matching
; Symbol: ?ProportionalScale@@YAXM@Z
; Scale the current matrix by the given value
	public ?ProportionalScale@@YAXM@Z
?ProportionalScale@@YAXM@Z proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; load a into all 4 lanes of XMM0
	movss xmm0, [esp + 1 * 4]
	shufps xmm0, xmm0, 0

	movaps xmm1, xmm0
	movaps xmm2, xmm0

	mov eax, [eax] ; eax = *g_lplpCurrentMatrix

	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 2 * 16]

	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm1
	movaps [eax + 2 * 16], xmm2
	ret
?ProportionalScale@@YAXM@Z endp

	fill 2
; Address: 0x001BB2E0
; Status: matching
; Symbol: ?RotateX@@YIXH@Z
; Rotate the current matrix by the given 16-bit angle about the x-axis
	public ?RotateX@@YIXH@Z
?RotateX@@YIXH@Z proc near
	; exit early if angle is zero
	test ecx, ecx
	je short exit

	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; angle = s_lpSinCosTable[(angle >> 1) & 0x7ff8]
	sar ecx, 01h
	and ecx, 07ff8h
	add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]

	; load sin/cos values from table
	movss xmm0, [ecx + 4] ; xmm0 = cos
	movss xmm1, [ecx]     ; xmm1 = sin
	
	; eax = *g_lplpCurrentMatrix
	mov eax, [eax]

	; move sin/cos values to all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0

	; xmm2 = xmm0 (cosine)
	; xmm3 = xmm1 (sine)
	movaps xmm2, xmm0
	movaps xmm3, xmm1

	; currentMatrix[1] = (cos(angle) * currentMatrix[1]) + (sin(angle) * currentMatrix[2])
	; currentMatrix[2] = (cos(angle) * currentMatrix[2]) - (sin(angle) * currentMatrix[1])
	mulps xmm0, [eax + 1 * 16]
	mulps xmm1, [eax + 2 * 16]
	mulps xmm2, [eax + 2 * 16]
	mulps xmm3, [eax + 1 * 16]
	addps xmm0, xmm1
	subps xmm2, xmm3
	movaps [eax + 1 * 16], xmm0
	movaps [eax + 2 * 16], xmm2

exit:
	ret
?RotateX@@YIXH@Z endp

	fill 1
; Address: 0x001BB330
; Status: matching
; Symbol: ?RotateY@@YIXH@Z
; Rotate the current matrix by the given 16-bit angle about the y-axis
	public ?RotateY@@YIXH@Z
?RotateY@@YIXH@Z proc near
	; exit early if angle is zero
	test ecx, ecx
	je short exit

	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; angle = s_lpSinCosTable[(angle >> 1) & 0x7ff8]
	sar ecx, 01h
	and ecx, 07ff8h
	add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]

	; load sin/cos values from table
	movss xmm0, [ecx + 4] ; xmm0 = cos
	movss xmm1, [ecx]     ; xmm1 = sin
	
	; eax = *g_lplpCurrentMatrix
	mov eax, [eax]

	; move sin/cos values to all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0

	; xmm2 = xmm0 (cosine)
	; xmm3 = xmm1 (sine)
	movaps xmm2, xmm0
	movaps xmm3, xmm1

	; currentMatrix[0] = (cos(angle) * currentMatrix[0]) - (sin(angle) * currentMatrix[2])
	; currentMatrix[2] = (cos(angle) * currentMatrix[2]) + (sin(angle) * currentMatrix[0])
	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 2 * 16]
	mulps xmm2, [eax + 2 * 16]
	mulps xmm3, [eax + 0 * 16]
	subps xmm0, xmm1
	addps xmm2, xmm3
	movaps [eax + 0 * 16], xmm0
	movaps [eax + 2 * 16], xmm2

exit:
	ret
?RotateY@@YIXH@Z endp

	fill 4
; Address: 0x001BB380
; Status: matching
; Symbol: ?RotateZ@@YIXH@Z
; Rotate the current matrix by the given 16-bit angle about the z-axis
	public ?RotateZ@@YIXH@Z
?RotateZ@@YIXH@Z proc near
	; exit early if angle is zero
	test ecx, ecx
	je short exit

	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; angle = s_lpSinCosTable[(angle >> 1) & 0x7ff8]
	sar ecx, 01h
	and ecx, 07ff8h
	add ecx, [?s_lpSinCosTable@@3PAUMGLSINCOS@@A]

	; load sin/cos values from table
	movss xmm0, [ecx + 4] ; xmm0 = cos
	movss xmm1, [ecx]     ; xmm1 = sin
	
	; eax = *g_lplpCurrentMatrix
	mov eax, [eax]

	; move sin/cos values to all 4 lanes of XMM registers
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0

	; xmm2 = xmm0 (cosine)
	; xmm3 = xmm1 (sine)
	movaps xmm2, xmm0
	movaps xmm3, xmm1

	; currentMatrix[0] = (cos(angle) * currentMatrix[0]) + (sin(angle) * currentMatrix[0])
	; currentMatrix[1] = (cos(angle) * currentMatrix[1]) - (sin(angle) * currentMatrix[1])
	mulps xmm0, [eax + 0 * 16]
	mulps xmm1, [eax + 1 * 16]
	mulps xmm2, [eax + 1 * 16]
	mulps xmm3, [eax + 0 * 16]
	addps xmm0, xmm1
	subps xmm2, xmm3
	movaps [eax + 0 * 16], xmm0
	movaps [eax + 1 * 16], xmm2

exit:
	ret
?RotateZ@@YIXH@Z endp

	fill 4
; Address: 0x001BB3D0
; Status: matching
; Symbol: ?IdentityRotate@@YAXXZ
; Set the non-translation part of the current matrix to the identity matrix
	public ?IdentityRotate@@YAXXZ
?IdentityRotate@@YAXXZ proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; prefetch the matrix into 2 cachelines (a cacheline is 32-bytes here)
	prefetchnta [eax]
	prefetchnta [eax + 32]

	; ecx = 0.0f, edx = 1.0f
	mov ecx, 000000000h
	mov edx, 03f800000h
	
	; [1.0f, 0.0f, 0.0f, 0.0f]
	mov [eax + 00h * 4], edx
	mov [eax + 01h * 4], ecx
	mov [eax + 02h * 4], ecx
	mov [eax + 03h * 4], ecx

	; [0.0f, 1.0f, 0.0f, 0.0f]
	mov [eax + 04h * 4], ecx
	mov [eax + 05h * 4], edx
	mov [eax + 06h * 4], ecx
	mov [eax + 07h * 4], ecx

	; [0.0f, 0.0f, 1.0f, 0.0f]
	mov [eax + 08h * 4], ecx
	mov [eax + 09h * 4], ecx
	mov [eax + 0Ah * 4], edx
	mov [eax + 0Bh * 4], ecx
	ret
?IdentityRotate@@YAXXZ endp

	fill 4
; Address: 0x001BB410
; Status: matching
; Symbol: ?GetTranslate@@YIXPAM@Z
; Pull the translation vector from the current matrix
	public ?GetTranslate@@YIXPAM@Z
?GetTranslate@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; load currentMatrix[3]
	fld dword ptr [eax + (3 * 16) + (0 * 4)]      ; st  <- currentMatrix[3][0]
	mov edx, [eax + (3 * 16) + (1 * 4)] ; edx <- currentMatrix[3][1]
	mov eax, [eax + (3 * 16) + (2 * 4)] ; eax <- currentMatrix[3][2]

	; out = currentMatrix[3]
	fstp dword ptr [ecx + (0 * 4)]                ; out[0] = st
	mov [ecx + (1 * 4)], edx            ; out[1] = edx
	mov [ecx + (2 * 4)], eax            ; out[2] = eax
	ret
?GetTranslate@@YIXPAM@Z endp

	db 7 dup (90h)
; Address: 0x001BB430
; Status: matching
; Symbol: ?SetTranslate@@YIXPAM@Z
; Set the translation part of the current matrix
	public ?SetTranslate@@YIXPAM@Z
?SetTranslate@@YIXPAM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; v == NULL?
	test ecx, ecx
	je short zero_vector
	
	; load v
	fld dword ptr [ecx + 0 * 4]      ; st  <- v[0]
	mov edx, [ecx + 1 * 4] ; edx <- v[1]
	mov ecx, [ecx + 2 * 4] ; edx <- v[2]

	; currentMatrix[3] = v
	fstp dword ptr [eax + (3 * 16) + (0 * 4)]
	mov [eax + (3 * 16) + (1 * 4)], edx
	mov [eax + (3 * 16) + (2 * 4)], ecx
	ret

zero_vector:
	; currentMatrix[3] = [0, 0, 0, ?]
	mov [eax + (3 * 16) + (0 * 4)], ecx
	mov [eax + (3 * 16) + (1 * 4)], ecx
	mov [eax + (3 * 16) + (2 * 4)], ecx
	ret
?SetTranslate@@YIXPAM@Z endp

	db 9 dup (90h)
; Address: 0x001BB460
; Status: matching
; Symbol: ?InverseMatrix@@YAXXZ
; Invert the current matrix
; Appears to use the Gauss Jordan inversion method in-place.
	public ?InverseMatrix@@YAXXZ
?InverseMatrix@@YAXXZ proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; currentMatrix[0]
	xorps xmm7, xmm7
	movaps xmm0, [eax + 0 * 16]
	rcpss xmm1, xmm0
	shufps xmm1, xmm1, 0
	mulps xmm0, xmm1
	movss xmm0, xmm1 ; discard multiplication?
	movaps [eax + 0 * 16], xmm0

	; currentMatrix[1]
	movaps xmm1, [eax + 1 * 16]
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	movaps [eax + 1 * 16], xmm1

	; currentMatrix[2]
	movaps xmm1, [eax + 2 * 16]
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	movaps [eax + 2 * 16], xmm1

	; currentMatrix[3]
	movaps xmm1, [eax + 3 * 16]
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	movaps [eax + 3 * 16], xmm1

	movaps xmm0, [eax + 1 * 16]
	shufps xmm0, xmm0, 0e1h
	rcpss xmm1, xmm0
	shufps xmm1, xmm1, 0
	mulps xmm0, xmm1
	movss xmm0, xmm1 ; discard multiplication?

	; currentMatrix[0] lanes 0xe1
	movaps xmm1, [eax + 0 * 16]
	shufps xmm1, xmm1, 0e1h
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	shufps xmm1, xmm1, 0e1h
	movaps [eax + 0 * 16], xmm1

	; currentMatrix[2] lanes 0xe1
	movaps xmm1, [eax + 2 * 16]
	shufps xmm1, xmm1, 0e1h
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	shufps xmm1, xmm1, 0e1h
	movaps [eax + 2 * 16], xmm1

	; currentMatrix[3] lanes 0xe1
	movaps xmm1, [eax + 3 * 16]
	shufps xmm1, xmm1, 0e1h
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	shufps xmm1, xmm1, 0e1h
	movaps [eax + 3 * 16], xmm1

	; currentMatrix[1] lanes 0xe1
	shufps xmm0, xmm0, 0e1h
	movaps [eax + 1 * 16], xmm0

	movaps xmm0, [eax + 2 * 16]
	shufps xmm0, xmm0, 0c6h
	rcpss xmm1, xmm0
	shufps xmm1, xmm1, 0
	mulps xmm0, xmm1
	movss xmm0, xmm1 ; discard multiplication?

	; currentMatrix[0] lanes 0xc6
	movaps xmm1, [eax + 0 * 16]
	shufps xmm1, xmm1, 0c6h
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	shufps xmm1, xmm1, 0c6h
	movaps [eax + 0 * 16], xmm1

	; currentMatrix[1] lanes 0xc6
	movaps xmm1, [eax + 1 * 16]
	shufps xmm1, xmm1, 0c6h
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	shufps xmm1, xmm1, 0c6h
	movaps [eax + 1 * 16], xmm1

	; currentMatrix[3] lanes 0xc6
	movaps xmm1, [eax + 3 * 16]
	shufps xmm1, xmm1, 0c6h
	movss xmm2, xmm1
	movss xmm1, xmm7
	shufps xmm2, xmm2, 0
	mulps xmm2, xmm0
	subps xmm1, xmm2
	shufps xmm1, xmm1, 0c6h
	movaps [eax + 3 * 16], xmm1

	; currentMatrix[2] lanes 0xc6
	shufps xmm0, xmm0, 0c6h
	movaps [eax + 2 * 16], xmm0
	ret
?InverseMatrix@@YAXXZ endp

	fill 12
; Address: 0x001BB5E0
; Status: matching
; Symbol: ?TransposeMatrix@@YAXXZ
; Turn the current matrix into its transpose
	public ?TransposeMatrix@@YAXXZ
?TransposeMatrix@@YAXXZ proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; currentMatrix[0][1] swaps with currentMatrix[1][0]
	mov ecx, [eax + (0 * 16) + (1 * 4)]      ; ecx = currentMatrix[0][1]
	mov edx, [eax + (1 * 16) + (0 * 4)]      ; edx = currentMatrix[1][0]
	mov      [eax + (1 * 16) + (0 * 4)], ecx ; currentMatrix[1][0] = ecx
	mov      [eax + (0 * 16) + (1 * 4)], edx ; currentMatrix[0][1] = edx

	; currentMatrix[0][2] swaps with currentMatrix[2][0]
	mov ecx, [eax + (0 * 16) + (2 * 4)]      ; ecx = currentMatrix[0][2]
	mov edx, [eax + (2 * 16) + (0 * 4)]      ; edx = currentMatrix[2][0]
	mov      [eax + (2 * 16) + (0 * 4)], ecx ; currentMatrix[2][0] = ecx
	mov      [eax + (0 * 16) + (2 * 4)], edx ; currentMatrix[0][2] = edx

	; currentMatrix[0][3] swaps with currentMatrix[3][0]
	mov ecx, [eax + (0 * 16) + (3 * 4)]      ; ecx = currentMatrix[0][3]
	mov edx, [eax + (3 * 16) + (0 * 4)]      ; edx = currentMatrix[3][0]
	mov      [eax + (3 * 16) + (0 * 4)], ecx ; currentMatrix[3][0] = ecx
	mov      [eax + (0 * 16) + (3 * 4)], edx ; currentMatrix[0][3] = edx

	; currentMatrix[1][2] swaps with currentMatrix[2][1]
	mov ecx, [eax + (1 * 16) + (2 * 4)]      ; ecx = currentMatrix[1][2]
	mov edx, [eax + (2 * 16) + (1 * 4)]      ; edx = currentMatrix[2][1]
	mov      [eax + (2 * 16) + (1 * 4)], ecx ; currentMatrix[2][1] = ecx
	mov      [eax + (1 * 16) + (2 * 4)], edx ; currentMatrix[1][2] = edx
	
	; currentMatrix[1][3] swaps with currentMatrix[3][1]
	mov ecx, [eax + (1 * 16) + (3 * 4)]      ; ecx = currentMatrix[1][3]
	mov edx, [eax + (3 * 16) + (1 * 4)]      ; edx = currentMatrix[3][1]
	mov      [eax + (3 * 16) + (1 * 4)], ecx ; currentMatrix[3][1] = ecx
	mov      [eax + (1 * 16) + (3 * 4)], edx ; currentMatrix[1][3] = edx

	; currentMatrix[2][3] swaps with currentMatrix[3][2]
	mov ecx, [eax + (2 * 16) + (3 * 4)]      ; ecx = currentMatrix[2][3]
	mov edx, [eax + (3 * 16) + (2 * 4)]      ; edx = currentMatrix[3][2]
	mov      [eax + (3 * 16) + (2 * 4)], ecx ; currentMatrix[3][2] = ecx
	mov      [eax + (2 * 16) + (3 * 4)], edx ; currentMatrix[2][3] = edx
	ret
?TransposeMatrix@@YAXXZ endp

; Address: 0x001BB630
; Status: matching
; Symbol: ?TranslateX@@YAXM@Z
; Shift the current matrix's x translation by a
	public ?TranslateX@@YAXM@Z
?TranslateX@@YAXM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; move a into all 4 lanes of XMM0
	movss xmm0, [esp + 1 * 4]
	shufps xmm0, xmm0, 0

	; currentMatrix[3] = a * currentMatrix[0] + currentMatrix[3]
	mulps xmm0, [eax + 0 * 16]
	addps xmm0, [eax + 3 * 16]
	movaps [eax + 3 * 16], xmm0
	ret
?TranslateX@@YAXM@Z endp

	fill 3
; Address: 0x001BB650
; Status: matching
; Symbol: ?TranslateY@@YAXM@Z
; Shift the current matrix's y translation by a
	public ?TranslateY@@YAXM@Z
?TranslateY@@YAXM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; move a into all 4 lanes of XMM0
	movss xmm0, [esp + 1 * 4]
	shufps xmm0, xmm0, 0

	; currentMatrix[3] = a * currentMatrix[1] + currentMatrix[3]
	mulps xmm0, [eax + 1 * 16]
	addps xmm0, [eax + 3 * 16]
	movaps [eax + 3 * 16], xmm0
	ret
?TranslateY@@YAXM@Z endp

	fill 2
; Address: 0x001BB670
; Status: matching
; Symbol: ?TranslateZ@@YAXM@Z
; Shift the current matrix's z translation by a
	public ?TranslateZ@@YAXM@Z
?TranslateZ@@YAXM@Z proc near
	; eax = *g_lplpCurrentMatrix
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, [eax]

	; move a into all 4 lanes of XMM0
	movss xmm0, [esp + 1 * 4]
	shufps xmm0, xmm0, 0

	; currentMatrix[3] = a * currentMatrix[2] + currentMatrix[3]
	mulps xmm0, [eax + 2 * 16]
	addps xmm0, [eax + 3 * 16]
	movaps [eax + 3 * 16], xmm0
	ret
?TranslateZ@@YAXM@Z endp

	fill 2
MMATRIX ends

	end
