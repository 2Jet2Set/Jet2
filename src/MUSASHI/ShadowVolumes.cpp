/* MUSASHI 0x0015AA70-: the set-up of the shadow volume code (InitShadowLight: the light vector) and the helpers of
the two shadow volume lists CShadowList and CShapeList. WriteSideFaces and WriteCap are hand written asm (naked
fastcall: ecx, edx and for the first one stack word). Part of the object that begins in CDrawBuffer.cpp, whose header
has the evidence for its edges.
*/
#include "fold_ShadowVolumes.h"
#include "CDrawBuffer.hpp"

void CopyRows(void * dest, const void * source, UINT rows, int stride);
static inline void * AllocateZeroed(UINT size) {
	void * memory = VirtualAlloc(NULL, size, 0x3000, 4);
	if (memory != NULL) {
		memset(memory, 0, size);
	}
	return memory;
}

// Address: 0x0015AA70
// Status: matching
// Sets up the light vector (a 16 byte aligned vector inside g_lightVectorStorage, (1, -1, 1) until
// SetLightVector changes it) and makes the shader object of the shadow volumes.
HRESULT __stdcall InitShadowLight(CDrawFactory * self) {
	g_lightVector = (float *)(((DWORD)g_lightVectorStorage + 15) & ~15);
	g_lightVector[0] = 1.0f;
	g_lightVector[1] = -1.0f;
	g_lightVector[2] = 1.0f;
	return CreateShadowVolumeShader(g_drawGraphics);
}

// Address: 0x0015AAB0
// Status: matching
void __stdcall ReleaseShadowShader(CDrawFactory * self) {
	ReleaseShadowVolumeShader();
}

// Address: 0x0015AAC0
// Status: matching
// Adds the light vector g_lightVector to `stride / 2` vectors of `source` and writes them to every
// second vector of `dest` (starting with the second). Hand written SSE (asm).
__declspec(naked) void __fastcall ExtrudeVertices(float * dest, const float * source, int stride) {
__asm {
	mov eax, g_lightVector
	movaps xmm1, [eax]
	mov eax, dword ptr [esp + 4]
	add ecx, 0x10
	sar eax, 1
L15aad1:
	movaps xmm0, [edx]
	addps xmm0, xmm1
	movaps [ecx], xmm0
	add edx, 0x10
	add ecx, 0x20
	dec eax
	jne L15aad1
	ret 4
	ALIGN 16
}
}

// Address: 0x0015AAF0
// Status: matching
// Sets the facing mark of each triangle: the dot product of its normal with the light vector
// g_lightVector is positive (0) or not (-1). Hand written SSE (asm).
__declspec(naked) void __fastcall MarkFacingTriangles(ShadowTriangle * triangles, UINT count) {
__asm {
	push ebx
	mov eax, g_lightVector
	movss xmm4, dword ptr [eax]
	movss xmm5, dword ptr [eax + 4]
	movss xmm6, dword ptr [eax + 8]
	xorps xmm7, xmm7
	mov ebx, 0xffffffff
L15ab0c:
	movss xmm0, dword ptr [ecx + 0x10]
	mulss xmm0, xmm4
	movss xmm1, dword ptr [ecx + 0x14]
	mulss xmm1, xmm5
	movss xmm2, dword ptr [ecx + 0x18]
	mulss xmm2, xmm6
	addss xmm0, xmm1
	addss xmm0, xmm2
	xor eax, eax
	comiss xmm0, xmm7
	cmovbe eax, ebx
	mov dword ptr [ecx + 0x1c], eax
	add ecx, 0x20
	dec edx
	jne L15ab0c
	pop ebx
	ret
	ALIGN 16
}
}

// Address: 0x0015AB50
// Status: matching
// Hand written asm in the original, like the SSE builders: it saves ebx, esi, edi, ebp in that order (VC7
// pushes ebx, ebp, esi, edi) and uses ebp as a plain register. ecx: out, edx: t (0x20 byte records,
// `facing` at +0x1C), one stack word: count; returns the count in eax.
// Writes the side faces of the shadow volume: for each triangle that does not face the light
// (facing is 0) and each of its edges whose neighbouring triangle does, two triangles that join
// the edge to the same edge on the vertices behind it (index + 1). Returns the number of triangles.
__declspec(naked) int __fastcall WriteSideFaces(WORD * out, const ShadowTriangle * t, UINT count) {
__asm {
	push ebx
	push esi
	push edi
	push ebp
	mov esi, edx
	mov edi, ecx
	mov ecx, [esp + 0x14]
	xor ebx, ebx
next:
	mov eax, [edx + 0x1c]
	test eax, eax
	jne skip
	movzx eax, word ptr [edx + 8]
	shl eax, 5
	mov eax, [esi + eax + 0x1c]
	test eax, eax
	je edge1
	mov eax, [edx]
	mov [edi], eax
	inc eax
	mov [edi + 4], eax
	rol eax, 0x10
	inc eax
	mov [edi + 8], eax
	add edi, 0xc
	add ebx, 2
edge1:
	movzx eax, word ptr [edx + 0xa]
	shl eax, 5
	mov eax, [esi + eax + 0x1c]
	test eax, eax
	je edge2
	movzx eax, word ptr [edx + 4]
	movzx ebp, word ptr [edx + 2]
	shl eax, 0x10
	or eax, ebp
	mov [edi], eax
	inc eax
	mov [edi + 4], eax
	rol eax, 0x10
	inc eax
	mov [edi + 8], eax
	add edi, 0xc
	add ebx, 2
edge2:
	movzx eax, word ptr [edx + 0xc]
	shl eax, 5
	mov eax, [esi + eax + 0x1c]
	test eax, eax
	je skip
	mov eax, [edx + 4]
	mov [edi], eax
	inc eax
	mov [edi + 4], eax
	rol eax, 0x10
	inc eax
	mov [edi + 8], eax
	add edi, 0xc
	add ebx, 2
skip:
	add edx, 0x20
	dec ecx
	jne next
	mov eax, ebx
	pop ebp
	pop edi
	pop esi
	pop ebx
	ret 4
}
}

// Address: 0x0015ABF0
// Status: matching
// Hand written asm in the original (push order ebx, esi, edi, ebp; loops closed by `jmp`; the align fill
// after its `ret` is an assembler jmp over a lea, not the compiler's nops). ecx: out, edx: edges.
// Writes the triangles that close one end of the volume: starting from the edge (a, b) at the
// start of `edges` (records of six words from WriteSideFaces) it follows the edges that continue
// from b to their end and emits the triangle (a, c, b) for each. Returns the number of triangles.
__declspec(naked) int __fastcall WriteCap(WORD * out, const WORD * edges) {
__asm {
	push ebx
	push esi
	push edi
	push ebp
	mov edi, ecx
	mov ebx, [edx]
	mov ecx, ebx
	and ebx, 0xffff
	shr ecx, 0x10
	xor eax, eax
	lea ebp, [edx + 0xc]
again:
	mov esi, ebp
search:
	mov edx, [esi]
	cmp dx, cx
	je found
	add esi, 0xc
	jmp search
found:
	shr edx, 0x10
	cmp dx, bx
	je done
	mov [edi], bx
	mov [edi + 2], dx
	mov [edi + 4], cx
	mov ecx, edx
	inc eax
	add edi, 6
	jmp again
done:
	pop ebp
	pop edi
	pop esi
	pop ebx
	ret
	ALIGN 16
}
}

// Address: 0x0015AC40
// Status: matching
// Transforms `vector` by the 3x3 of `matrix`, scales the result to `length` (reciprocal estimate
// of its squared norm) and stores it in the light vector g_lightVector. Hand written SSE (asm).
__declspec(naked) void __fastcall SetLightVector(const float * vector, const float * matrix, float length) {
__asm {
	mov eax, g_lightVector
	movss xmm5, dword ptr [ecx]
	movss xmm6, dword ptr [ecx + 4]
	movss xmm7, dword ptr [ecx + 8]
	movss xmm0, dword ptr [edx]
	mulss xmm0, xmm5
	movss xmm1, dword ptr [edx + 4]
	mulss xmm1, xmm6
	movss xmm2, dword ptr [edx + 8]
	mulss xmm2, xmm7
	addss xmm0, xmm1
	addss xmm0, xmm2
	movss xmm1, dword ptr [edx + 0x10]
	mulss xmm1, xmm5
	movss xmm2, dword ptr [edx + 0x14]
	mulss xmm2, xmm6
	movss xmm3, dword ptr [edx + 0x18]
	mulss xmm3, xmm7
	addss xmm1, xmm2
	addss xmm1, xmm3
	movss xmm2, dword ptr [edx + 0x20]
	mulss xmm2, xmm5
	movss xmm3, dword ptr [edx + 0x24]
	mulss xmm3, xmm6
	movss xmm4, dword ptr [edx + 0x28]
	mulss xmm4, xmm7
	addss xmm2, xmm3
	addss xmm2, xmm4
	movss xmm4, xmm0
	movss xmm5, xmm1
	movss xmm6, xmm2
	mulss xmm4, xmm4
	mulss xmm5, xmm5
	mulss xmm6, xmm6
	addss xmm4, xmm5
	addss xmm4, xmm6
	rcpss xmm4, xmm4
	mulss xmm4, dword ptr [esp + 4]
	mulss xmm0, xmm4
	mulss xmm1, xmm4
	mulss xmm2, xmm4
	movss dword ptr [eax], xmm0
	movss dword ptr [eax + 4], xmm1
	movss dword ptr [eax + 8], xmm2
	ret 4
	ALIGN 16
}
}

// Address: 0x0015AD10
// Status: matching
// Quality: stand-in (the second cap's edges are reached at a raw byte offset of the indices through a cast)
// The two locks' out values are block-scope locals: VC7 then homes both in the dead slot of `entry`
// (held in edi) and the function has no frame of its own; at function scope one of them takes a slot.
// Draws the shadow volume of an entry for the light of the current matrix: moves the volume's
// vertices along the light vector (ExtrudeVertices), marks the triangles that face away from the light
// (MarkFacingTriangles), writes the side faces and the two caps as indexed triangles (WriteSideFaces and
// WriteCap, the caps when bits 1 and 4 of caps are set) and draws them without a cull
// mode; the triangle count is kept in the entry for RedrawShadowVolume. The scale is the length of the
// light vector. The object itself is not used.
void __stdcall CShadowList::DrawShadowVolume(MeshEntry * entry, float scale) {
	CVertexBuffer * buffer = entry->buffer;
	float * light = (float *)g_drawGraphics->getManyThings(7, 0);
	SetLightVector(light, GetCurrentMatrixPointer(), scale);
	{
		BYTE * data = NULL;
		if (buffer->LockVertices(&data, 0) >= 0) {
			ExtrudeVertices((float *)data, (const float *)entry->vertices, buffer->GetBufferProperty(3));
			buffer->UnlockVertices();
		}
	}
	MarkFacingTriangles(entry->block, entry->triangleCount);
	int triangles = 0;
	{
		WORD * indices;
		if (entry->buffer->GetIndexData(&indices, 0) >= 0) {
			triangles = WriteSideFaces(indices, entry->block, entry->triangleCount);
			if (this->caps & 1) {
				triangles += WriteCap(indices + triangles * 3, indices);
			}
			if (this->caps & 4) {
				triangles += WriteCap(indices + triangles * 3, (WORD *)((BYTE *)indices + 8));
			}
			entry->buffer->UnlockIndices();
		}
	}
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	g_drawGraphics->setLighting(0);
	buffer->SelectVertexShader();
	buffer->SetStreamSource(0);
	buffer->DrawIndexedTriangleList(triangles, 0);
	entry->drawnTriangleCount = triangles;
}

// Address: 0x0015AE20
// Status: matching
// Draws the triangles that DrawShadowVolume wrote for the entry again.
void __stdcall CShadowList::RedrawShadowVolume(MeshEntry * entry) {
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	g_drawGraphics->setLighting(0);
	CVertexBuffer * buffer = entry->buffer;
	buffer->SelectVertexShader();
	buffer->SetStreamSource(0);
	buffer->DrawIndexedTriangleList(entry->drawnTriangleCount, 0);
}

// Address: 0x0015AE70
// Status: matching
// Selects the caps DrawShadowVolume writes (bit 1: one end, bit 4: the other).
void __stdcall CShadowList::SetCaps(DWORD caps) {
	this->caps = caps;
}

