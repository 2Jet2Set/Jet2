; Smilebit's matrix stack, written in assembly: quaternions and axis scales.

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


	extern ?g_lpMatrixStackBase@@3PAMA:dword
	extern ?g_lplpCurrentMatrix@@3PAPAMA:dword
; Address: 0x001BB7C0
; Status: matching
; Symbol: ?Quaternion@@YIXPAUMGLQUATERNION@@@Z
; Rotate the current matrix by a quaternion
; Internally builds a matrix from a quaternion (stored at the bottom of the
; matrix stack) and then applies it to the current matrix.
	public ?Quaternion@@YIXPAUMGLQUATERNION@@@Z
?Quaternion@@YIXPAUMGLQUATERNION@@@Z proc near
	; eax = q
	mov edx, [?g_lplpCurrentMatrix@@3PAPAMA]
	mov eax, ecx

	; ecx  = 1
	; xmm4 = 1.0f
	mov ecx, 1
	cvtsi2ss xmm4, ecx

	; edx = *g_lplpCurrentMatrix
	; ecx = g_lpMatrixStackBase
	mov edx, [edx]
	mov ecx, [?g_lpMatrixStackBase@@3PAMA]

	; 1. build a rotation matrix in matrixStackBase from the quaternion
	; xmm0 = 2x²
	; xmm1 = 2y²
	; xmm2 = 2z²
	movss xmm0, [eax + 1 * 4]
	movss xmm1, [eax + 2 * 4]
	movss xmm2, [eax + 3 * 4]
	mulss xmm0, xmm0
	mulss xmm1, xmm1
	mulss xmm2, xmm2
	addss xmm0, xmm0
	addss xmm1, xmm1
	addss xmm2, xmm2

	; matrixStackBase[0][0] = 1 - 2y² - 2z²
	; matrixStackBase[1][1] = 1 - 2z² - 2x²
	; matrixStackBase[2][2] = 1 - 2x² - 2y²
	movss xmm5, xmm4
	movss xmm6, xmm4
	subss xmm4, xmm1
	subss xmm5, xmm2
	subss xmm6, xmm0
	subss xmm4, xmm2
	subss xmm5, xmm0
	subss xmm6, xmm1
	movss [ecx + (0 * 16) + (0 * 4)], xmm4
	movss [ecx + (1 * 16) + (1 * 4)], xmm5
	movss [ecx + (2 * 16) + (2 * 4)], xmm6

	; matrixStackBase[0][1] = 2xy - 2wz
	; matrixStackBase[1][0] = 2xy + 2wz
	movss xmm7, [eax + 0 * 4]
	movss xmm4, [eax + 1 * 4]
	movss xmm5, [eax + 2 * 4]
	movss xmm6, [eax + 3 * 4]
	movss xmm0, xmm4
	movss xmm2, xmm6
	mulss xmm0, xmm5
	mulss xmm2, xmm7
	addss xmm0, xmm0
	addss xmm2, xmm2
	movss xmm1, xmm0
	subss xmm0, xmm2
	addss xmm1, xmm2
	movss [ecx + (0 * 16) + (1 * 4)], xmm0
	movss [ecx + (1 * 16) + (0 * 4)], xmm1

	; matrixStackBase[2][0] = 2xz - 2wy
	; matrixStackBase[0][2] = 2xz + 2wy
	movss xmm0, xmm6
	movss xmm2, xmm5
	mulss xmm0, xmm4
	mulss xmm2, xmm7
	addss xmm0, xmm0
	addss xmm2, xmm2
	movss xmm1, xmm0
	subss xmm0, xmm2
	addss xmm1, xmm2
	movss [ecx + (2 * 16) + (0 * 4)], xmm0
	movss [ecx + (0 * 16) + (2 * 4)], xmm1

	; matrixStackBase[1][2] = 2yz - 2wx
	; matrixStackBase[2][1] = 2yz + 2wx
	movss xmm0, xmm5
	movss xmm2, xmm4
	mulss xmm0, xmm6
	mulss xmm2, xmm7
	addss xmm0, xmm0
	addss xmm2, xmm2
	movss xmm1, xmm0
	subss xmm0, xmm2
	addss xmm1, xmm2
	movss [ecx + (1 * 16) + (2 * 4)], xmm0
	movss [ecx + (2 * 16) + (1 * 4)], xmm1

	; 2. multiply the new rotation matrix into the vector into xmm0-2
	; xmm0 = matrixStackBase[0][0] * currentMatrix[0][0] + matrixStackBase[0][1] * currentMatrix[0][1] + matrixStackBase[0][2] * currentMatrix[0][2]
	movss xmm0, [ecx + (0 * 16) + (0 * 4)]
	movss xmm1, [ecx + (0 * 16) + (1 * 4)]
	movss xmm2, [ecx + (0 * 16) + (2 * 4)]
	shufps xmm0, xmm0, 0
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	mulps xmm0, [edx + 0 * 16]
	mulps xmm1, [edx + 1 * 16]
	mulps xmm2, [edx + 2 * 16]
	addps xmm0, xmm1
	addps xmm0, xmm2

	; xmm1 = matrixStackBase[1][0] * currentMatrix[1][0] + matrixStackBase[1][1] * currentMatrix[1][1] + matrixStackBase[1][2] * currentMatrix[1][2]
	movss xmm1, [ecx + (1 * 16) + (0 * 4)]
	movss xmm2, [ecx + (1 * 16) + (1 * 4)]
	movss xmm3, [ecx + (1 * 16) + (2 * 4)]
	shufps xmm1, xmm1, 0
	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0
	mulps xmm1, [edx + 0 * 16]
	mulps xmm2, [edx + 1 * 16]
	mulps xmm3, [edx + 2 * 16]
	addps xmm1, xmm2
	addps xmm1, xmm3

	; xmm2 = matrixStackBase[2][0] * currentMatrix[2][0] + matrixStackBase[2][1] * currentMatrix[2][1] + matrixStackBase[2][2] * currentMatrix[2][2]
	movss xmm2, [ecx + (2 * 16) + (0 * 4)]
	movss xmm3, [ecx + (2 * 16) + (1 * 4)]
	movss xmm4, [ecx + (2 * 16) + (2 * 4)]
	shufps xmm2, xmm2, 0
	shufps xmm3, xmm3, 0
	shufps xmm4, xmm4, 0
	mulps xmm2, [edx + 0 * 16]
	mulps xmm3, [edx + 1 * 16]
	mulps xmm4, [edx + 2 * 16]
	addps xmm2, xmm3
	addps xmm2, xmm4

	; 3. move xmm0-2 into m[0][0], m[1][0] and m[2][0]
	movaps [edx + 0 * 16], xmm0
	movaps [edx + 1 * 16], xmm1
	movaps [edx + 2 * 16], xmm2
	ret
?Quaternion@@YIXPAUMGLQUATERNION@@@Z endp

	fill 6
; Address: 0x001BB960
; Status: matching
; Symbol: ?ScaleX@@YAXM@Z
; Scale the current matrix along the x-axis
	public ?ScaleX@@YAXM@Z
?ScaleX@@YAXM@Z proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; load a
	movss xmm0, [esp + 1 * 4]

	; eax = *g_lplpCurrentMatrix
	mov eax, [eax]

	; move a into all 4 lanes of XMM0
	shufps xmm0, xmm0, 0

	; currentMatrix[0] *= a
	mulps xmm0, [eax + 0 * 16]
	movaps [eax + 0 * 16], xmm0
	ret
?ScaleX@@YAXM@Z endp

	fill 8
; Address: 0x001BB980
; Status: matching
; Symbol: ?ScaleY@@YAXM@Z
; Scale the current matrix along the y-axis
	public ?ScaleY@@YAXM@Z
?ScaleY@@YAXM@Z proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; load a
	movss xmm0, [esp + 1 * 4]

	; eax = *g_lplpCurrentMatrix
	mov eax, [eax]

	; move a into all 4 lanes of XMM0
	shufps xmm0, xmm0, 0

	; currentMatrix[1] *= a
	mulps xmm0, [eax + 1 * 16]
	movaps [eax + 1 * 16], xmm0
	ret
?ScaleY@@YAXM@Z endp

	fill 6
; Address: 0x001BB9A0
; Status: matching
; Symbol: ?ScaleZ@@YAXM@Z
; Scale the current matrix along the z-axis
	public ?ScaleZ@@YAXM@Z
?ScaleZ@@YAXM@Z proc near
	mov eax, [?g_lplpCurrentMatrix@@3PAPAMA]

	; load a
	movss xmm0, [esp + 1 * 4]

	; eax = *g_lplpCurrentMatrix
	mov eax, [eax]

	; move a into all 4 lanes of XMM0
	shufps xmm0, xmm0, 0

	; currentMatrix[2] *= a
	mulps xmm0, [eax + 2 * 16]
	movaps [eax + 2 * 16], xmm0
	ret
?ScaleZ@@YAXM@Z endp

	fill 6
MMATRIX ends

	end
