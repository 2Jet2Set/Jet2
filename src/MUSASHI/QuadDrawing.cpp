/* MUSASHI 0x00159E90-: the registry of the draw factory's objects, CDrawFactory's set-up, and the glyph drawing of
the quad CQuad (DrawString) and the quad list CQuadBatch (its writers AppendQuads, WriteQuad, DrawQuad and the SSE
vertex builders they call). The builders are hand written asm in the original, as is CopyGlyphColours, with register
conventions: written here as naked fastcall functions. Part of the object that begins in CDrawBuffer.cpp, whose header
has the evidence for its edges.
The registry (0x00159E20/0x00159E90/0x00159F30, the globals 0x00265120/0x00265124) and the globals
0x00265110-0x0026511C belong to the CDrawFactory object: CDrawFactory::Setup sets them up with eight steps, in which
only the first (the registry) and the third (InitShadowLight) are code; the others are folded stubs (CMGameGL::return0,
LTCG::Nop1Arg) and CDrawFactory::Shutdown undoes them in reverse.
Identical exits that VC7 cross-jumps keep the copy written first when every arm returns itself (AppendQuads,
WriteQuad). A lock result that a later test reads again is compared with the zero register (`cmp eax, edi`), a result
tested once with `test eax, eax`.
*/
#include "fold_QuadDrawing.h"
#include "CDrawBuffer.hpp"

void CopyRows(void * dest, const void * source, UINT rows, int stride);
static inline void * AllocateZeroed(UINT size) {
	void * memory = VirtualAlloc(NULL, size, 0x3000, 4);
	if (memory != NULL) {
		memset(memory, 0, size);
	}
	return memory;
}

// Address: 0x00159E90
// Status: matching
// The count is read from the global at each use, not copied into a local: VC7 then keeps it in ecx
// (where the memcpy's `rep movsd` wants it) and the index in eax, as the original does.
HRESULT __stdcall AddToRegistry(void * node, void * self) {
	if (g_registryCapacity != 0) {
		void * * grown;
		do {
			for (UINT i = 0; i < g_registryCapacity; i++) {
				if (g_registry[i] == NULL) {
					g_registry[i] = self;
					return 0;
				}
			}
			grown = (void * *)GlobalAlloc(0x40, g_registryCapacity * 4 + 0x800);
			memcpy(grown, g_registry, g_registryCapacity * 4);
			GlobalFree(g_registry);
			g_registry = grown;
			g_registryCapacity += 0x200;
		} while (grown != NULL);
		return 0x8007000E;
	}
	return 1;
}

// Address: 0x00159F30
// Status: matching
HRESULT __stdcall RemoveFromRegistry(void * node, void * self) {
	UINT count = g_registryCapacity;
	if (count != 0) {
		for (UINT i = 0; i < count; i++) {
			if (g_registry[i] == self) {
				g_registry[i] = NULL;
				return 0;
			}
		}
		return 0x80004002;
	}
	return 1;
}

// Address: 0x00159F80
// Status: matching
// Quality: stand-in (the libraries' table and matrix pointers are read as word 1 of each export through a cast where their structs name them)
// Sets up the registry and the globals 0x00265110-0x0026511C from the graphics object (imports
// the two libraries it offers).
HRESULT __stdcall SetGraphicsObject(void * node, CMGameGL * graphics, CDrawFactory * com) {
	HRESULT res = MMath_ImportLibrary((SMMathExport *)graphics->ExportLibrary(1));
	if (res >= 0) {
		res = MMatrix_ImportLibrary((SMMatrixExport *)graphics->ExportLibrary(2));
		if (res >= 0) {
			void * * registry = (void * *)GlobalAlloc(0x40, 0x800);
			if (registry != NULL) {
				g_registry = registry;
				g_registryCapacity = 0x200;
				g_drawGraphics = graphics;
				g_setupDrawFactory = com;
				g_sinCosTable = ((void * *)graphics->ExportLibrary(1))[1];
				g_currentMatrixSlot = ((void * *)graphics->ExportLibrary(2))[1];
				return 0;
			}
			res = 0x8007000E;
			ReleaseRegistry(node);
		}
	}
	return res;
}

// The calls below are bodies the linker folded: `Setup` initializes eight things of this
// part in turn (the first is the registry, the second, fourth to eighth are a stub returning 0,
// the third InitShadowLight) and on failure undoes the one that failed and the ones before it, the
// reverse for Shutdown. The stubs are CMGameGL::return0 (0x0014D080, taking one argument)
// and the cleanups LTCG::Nop1Arg (0x00011C80) wherever the original did nothing.

// Address: 0x0015A020
// Status: matching
// Quality: stand-in (the factory is cast to CMGameGL and to a made-up LTCG class only to call folded stubs for the steps that do nothing)
HRESULT __stdcall CDrawFactory::Setup(CMGameGL * graphics) {
	HRESULT res;
	if (graphics != NULL) {
		res = SetGraphicsObject(&this->refCnt, graphics, this);
		if (res >= 0) {
			res = ((CMGameGL *)this)->CMGameGL::return0();
			if (res >= 0) {
				res = InitShadowLight(this);
				if (res >= 0) {
					res = ((CMGameGL *)this)->CMGameGL::return0();
					if (res >= 0) {
						res = ((CMGameGL *)this)->CMGameGL::return0();
						if (res >= 0) {
							res = ((CMGameGL *)this)->CMGameGL::return0();
							if (res >= 0) {
								res = ((CMGameGL *)this)->CMGameGL::return0();
								if (res >= 0) {
									res = ((CMGameGL *)this)->CMGameGL::return0();
									if (res >= 0) {
										return 0;
									}
									LTCG::Nop1Arg(this);
								}
								LTCG::Nop1Arg(this);
							}
							LTCG::Nop1Arg(this);
						}
						LTCG::Nop1Arg(this);
					}
					LTCG::Nop1Arg(this);
				}
				ReleaseShadowShader(this);
			}
			LTCG::Nop1Arg(this);
		}
		ReleaseRegistry(&this->refCnt);
		g_drawGraphics = NULL;
		g_setupDrawFactory = NULL;
		g_sinCosTable = NULL;
		g_currentMatrixSlot = NULL;
		return res;
	}
	return 0x80070057;
}

// Address: 0x0015A110
// Status: matching
// Quality: stand-in (the steps that do nothing are calls of a made-up LTCG class's folded stub)
void __stdcall CDrawFactory::Shutdown() {
	LTCG::Nop1Arg(this);
	LTCG::Nop1Arg(this);
	LTCG::Nop1Arg(this);
	LTCG::Nop1Arg(this);
	LTCG::Nop1Arg(this);
	ReleaseShadowShader(this);
	LTCG::Nop1Arg(this);
	ReleaseRegistry(&this->refCnt);
	g_drawGraphics = NULL;
	g_setupDrawFactory = NULL;
	g_sinCosTable = NULL;
	g_currentMatrixSlot = NULL;
}

// Address: 0x0015A170
// Status: matching
// Copies 24 triples of 16 byte vectors from `table` (16 byte aligned) to `dest` (`stride` bytes
// apart); the vectors are picked by the byte indices (three per triple). Hand written SSE (asm).
__declspec(naked) void __fastcall CopyGlyphColours(float * dest, const BYTE * indices, const float * table, int stride) {
__asm {
	push ebx
	push esi
	push edi
	mov edi, [esp + 0x10]
	mov esi, [esp + 0x14]
	mov ebx, 0x18
again:
	movzx eax, byte ptr [edx]
	shl eax, 4
	movaps xmm0, [eax + edi]
	movups [ecx], xmm0
	movzx eax, byte ptr [edx + 1]
	shl eax, 4
	movaps xmm0, [eax + edi]
	movups [ecx + 0x10], xmm0
	movzx eax, byte ptr [edx + 2]
	shl eax, 4
	movaps xmm0, [eax + edi]
	movups [ecx + 0x20], xmm0
	add edx, 3
	add ecx, esi
	dec ebx
	jne again
	pop edi
	pop esi
	pop ebx
	ret 8
	ALIGN 16
}
}

// Address: 0x0015A1C0
// Status: matching
// Quality: stand-in (the destination is a member typed and named as a width and cast to a pointer, and the colour is read at a raw offset of the table)
// Draws the glyphs of the zero terminated string `text` (24 by 24 pixel bitmaps of three bytes
// per row, the glyph table `data` has 0x48 bytes for each) at the pixel (x, y) of the surface in
// 16 bit colour. Without the flag in inverted each row of eight pixels is looked up in the
// table of colours (CopyGlyphColours); with it the set pixels get the colour at +0x1e of that table.
// The result of the original is not defined (the register keeps the last character).
void __stdcall CQuad::DrawString(int x, int y, const WORD * text) {
	BYTE * dest = (BYTE *)this->textureWidth + this->textureHeight * y + x * 2;
	if (this->inverted == 0) {
		while (*text != 0) {
			CopyGlyphColours((float *)dest, (const BYTE *)this->data + *text * 0x48, (const float *)this->bitRows, this->textureHeight);
			text++;
			dest += 0x30;
		}
		return;
	}
	UINT color = *(WORD *)(this->bitRows + 0x1e);
	while (*text != 0) {
		const BYTE * bits = (const BYTE *)this->data + *text * 0x48;
		BYTE * row = dest;
		for (int y = 0x18; y != 0; y--) {
			WORD * p = (WORD *)row;
			UINT b = bits[0];
			if (b != 0) {
				if (b & 0x80) p[0] = color;
				if (b & 0x40) p[1] = color;
				if (b & 0x20) p[2] = color;
				if (b & 0x10) p[3] = color;
				if (b & 0x08) p[4] = color;
				if (b & 0x04) p[5] = color;
				if (b & 0x02) p[6] = color;
				if (b & 0x01) p[7] = color;
			}
			b = bits[1];
			if (b != 0) {
				if (b & 0x80) p[8] = color;
				if (b & 0x40) p[9] = color;
				if (b & 0x20) p[10] = color;
				if (b & 0x10) p[11] = color;
				if (b & 0x08) p[12] = color;
				if (b & 0x04) p[13] = color;
				if (b & 0x02) p[14] = color;
				if (b & 0x01) p[15] = color;
			}
			b = bits[2];
			if (b != 0) {
				if (b & 0x80) p[16] = color;
				if (b & 0x40) p[17] = color;
				if (b & 0x20) p[18] = color;
				if (b & 0x10) p[19] = color;
				if (b & 0x08) p[20] = color;
				if (b & 0x04) p[21] = color;
				if (b & 0x02) p[22] = color;
				if (b & 0x01) p[23] = color;
			}
			row += this->textureHeight;
			bits += 3;
		}
		text++;
		dest += 0x30;
	}
}

// Address: 0x0015A3A0
// Status: matching
// Builds `count` quads of four vertices (8 floats each) from `source` (6 floats per vertex): the
// first two floats of a vertex, then the texture coordinates (u, v), then the other four. u advances
// by du per quad. Hand written SSE (asm).
__declspec(naked) void __fastcall BuildQuads(float * dest, const float * source, float u, float v, int count, float du) {
__asm {
	mov eax, dword ptr [esp + 0xc]
	movss xmm7, dword ptr [esp + 0x10]
	shufps xmm7, xmm7, 0x45
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
L15a3c1:
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	prefetchnta byte ptr [ecx + 0x60]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movlps xmm0, qword ptr [edx + 0x18]
	movlps xmm1, qword ptr [edx + 0x20]
	movhps xmm1, qword ptr [edx + 0x28]
	movaps [ecx + 0x20], xmm0
	movaps [ecx + 0x30], xmm1
	movlps xmm0, qword ptr [edx + 0x30]
	movlps xmm1, qword ptr [edx + 0x38]
	movhps xmm1, qword ptr [edx + 0x40]
	movaps [ecx + 0x40], xmm0
	movaps [ecx + 0x50], xmm1
	movlps xmm0, qword ptr [edx + 0x48]
	movlps xmm1, qword ptr [edx + 0x50]
	movhps xmm1, qword ptr [edx + 0x58]
	movaps [ecx + 0x60], xmm0
	movaps [ecx + 0x70], xmm1
	addps xmm0, xmm7
	add edx, 0x60
	add ecx, 0x80
	dec eax
	jne L15a3c1
	ret 0x10
}
}

// Address: 0x0015A430
// Status: matching
// Like BuildQuads for quads given by two corners (12 floats): the other two vertices are built
// from them. Hand written SSE (asm).
__declspec(naked) void __fastcall BuildCornerQuads(float * dest, const float * source, float u, float v, int count, float du) {
__asm {
	mov eax, dword ptr [esp + 0xc]
	movss xmm7, dword ptr [esp + 0x10]
	shufps xmm7, xmm7, 0x45
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
L15a451:
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movaps xmm2, xmm0
	movlps xmm2, qword ptr [edx + 0x18]
	movlps xmm3, qword ptr [edx + 0x20]
	movhps xmm3, qword ptr [edx + 0x28]
	movaps [ecx + 0x60], xmm2
	movaps [ecx + 0x70], xmm3
	movaps xmm4, xmm0
	movaps xmm5, xmm1
	movaps xmm6, xmm3
	shufps xmm4, xmm2, 0x44
	shufps xmm1, xmm3, 0xee
	shufps xmm4, xmm4, 0x6c
	shufps xmm1, xmm3, 0x6c
	movhps qword ptr [ecx + 0x20], xmm4
	movhps qword ptr [ecx + 0x28], xmm0
	movlps qword ptr [ecx + 0x30], xmm5
	movhps qword ptr [ecx + 0x38], xmm1
	movlps qword ptr [ecx + 0x40], xmm4
	movhps qword ptr [ecx + 0x48], xmm0
	movlps qword ptr [ecx + 0x50], xmm6
	movlps qword ptr [ecx + 0x58], xmm1
	addps xmm0, xmm7
	add edx, 0x30
	add ecx, 0x80
	dec eax
	jne L15a451
	ret 0x10
}
}

// Address: 0x0015A4D0
// Status: matching
// Like BuildQuads for triangles given by three vertices (18 floats): the fourth vertex repeats
// the third. Hand written SSE (asm).
__declspec(naked) void __fastcall BuildTriangleQuads(float * dest, const float * source, float u, float v, int count, float du) {
__asm {
	mov eax, dword ptr [esp + 0xc]
	movss xmm7, dword ptr [esp + 0x10]
	shufps xmm7, xmm7, 0x45
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
L15a4f1:
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	prefetchnta byte ptr [ecx + 0x60]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movlps xmm0, qword ptr [edx + 0x18]
	movlps xmm1, qword ptr [edx + 0x20]
	movhps xmm1, qword ptr [edx + 0x28]
	movaps [ecx + 0x20], xmm0
	movaps [ecx + 0x30], xmm1
	movlps xmm0, qword ptr [edx + 0x30]
	movlps xmm1, qword ptr [edx + 0x38]
	movhps xmm1, qword ptr [edx + 0x40]
	movaps [ecx + 0x40], xmm0
	movaps [ecx + 0x50], xmm1
	movaps [ecx + 0x60], xmm0
	movaps [ecx + 0x70], xmm1
	addps xmm0, xmm7
	add edx, 0x48
	add ecx, 0x80
	dec eax
	jne L15a4f1
	ret 0x10
	ALIGN 16
}
}

// Address: 0x0015A560
// Status: matching
// Each mode returns 0 itself and the invalid mode has an explicit `else`: VC7 then sends the failed locks of all
// three modes to the first `return 0` (after mode 0), as the original does, instead of the last.
// Appends `count` quads of the three source layouts to the vertex buffer by `mode` (0: four
// vertices each, 1: two corners, 2: three vertices; the texture coordinates come from the list's
// fields) and unlocks it again; any other mode is E_INVALIDARG.
HRESULT __stdcall CQuadBatch::AppendQuads(const void * source, UINT count, UINT mode) {
	BYTE * data;
	if (mode == 0) {
		data = NULL;
		if (this->buffer->LockVertices(&data, 0) >= 0) {
			BuildQuads((float *)data, (const float *)source, this->firstDepth, this->rhw, count, this->depthStep);
			this->buffer->UnlockVertices();
		}
		return 0;
	} else if (mode == 1) {
		data = NULL;
		if (this->buffer->LockVertices(&data, 0) >= 0) {
			BuildCornerQuads((float *)data, (const float *)source, this->firstDepth, this->rhw, count, this->depthStep);
			this->buffer->UnlockVertices();
		}
		return 0;
	} else if (mode == 2) {
		data = NULL;
		if (this->buffer->LockVertices(&data, 0) >= 0) {
			BuildTriangleQuads((float *)data, (const float *)source, this->firstDepth, this->rhw, count, this->depthStep);
			this->buffer->UnlockVertices();
		}
		return 0;
	} else {
		return 0x80070057;
	}
}

// Address: 0x0015A660
// Status: matching
// Draws `quads` quads (all of them for -1) of the list as indexed triangles.
void __stdcall CQuadBatch::DrawQuads(int quads) {
	if (quads == -1) {
		quads = this->quads;
	}
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	this->buffer->DrawIndexedTriangleList(quads * 2, 0);
}

// Address: 0x0015A6A0
// Status: matching
// One quad of BuildQuads. Hand written SSE (asm).
__declspec(naked) void __fastcall BuildQuad(float * dest, const float * source, float u, float v) {
__asm {
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	prefetchnta byte ptr [ecx + 0x60]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movlps xmm0, qword ptr [edx + 0x18]
	movlps xmm1, qword ptr [edx + 0x20]
	movhps xmm1, qword ptr [edx + 0x28]
	movaps [ecx + 0x20], xmm0
	movaps [ecx + 0x30], xmm1
	movlps xmm0, qword ptr [edx + 0x30]
	movlps xmm1, qword ptr [edx + 0x38]
	movhps xmm1, qword ptr [edx + 0x40]
	movaps [ecx + 0x40], xmm0
	movaps [ecx + 0x50], xmm1
	movlps xmm0, qword ptr [edx + 0x48]
	movlps xmm1, qword ptr [edx + 0x50]
	movhps xmm1, qword ptr [edx + 0x58]
	movaps [ecx + 0x60], xmm0
	movaps [ecx + 0x70], xmm1
	ret 8
	ALIGN 16
}
}

// Address: 0x0015A720
// Status: matching
// One quad of BuildCornerQuads. Hand written SSE (asm).
__declspec(naked) void __fastcall BuildCornerQuad(float * dest, const float * source, float u, float v) {
__asm {
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movaps xmm2, xmm0
	movlps xmm2, qword ptr [edx + 0x18]
	movlps xmm3, qword ptr [edx + 0x20]
	movhps xmm3, qword ptr [edx + 0x28]
	movaps [ecx + 0x60], xmm2
	movaps [ecx + 0x70], xmm3
	movaps xmm4, xmm0
	movaps xmm5, xmm1
	movaps xmm6, xmm3
	shufps xmm0, xmm2, 0x44
	shufps xmm1, xmm3, 0xee
	shufps xmm0, xmm0, 0x6c
	shufps xmm1, xmm3, 0x6c
	movhps qword ptr [ecx + 0x20], xmm0
	movhps qword ptr [ecx + 0x28], xmm4
	movlps qword ptr [ecx + 0x30], xmm5
	movhps qword ptr [ecx + 0x38], xmm1
	movlps qword ptr [ecx + 0x40], xmm0
	movhps qword ptr [ecx + 0x48], xmm4
	movlps qword ptr [ecx + 0x50], xmm6
	movlps qword ptr [ecx + 0x58], xmm1
	ret 8
	ALIGN 16
}
}

// Address: 0x0015A7B0
// Status: matching
// The first three vertices of BuildQuads for one quad (a triangle). Hand written SSE (asm).
__declspec(naked) void __fastcall BuildTriangle(float * dest, const float * source, float u, float v) {
__asm {
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movlps xmm0, qword ptr [edx + 0x18]
	movlps xmm1, qword ptr [edx + 0x20]
	movhps xmm1, qword ptr [edx + 0x28]
	movaps [ecx + 0x20], xmm0
	movaps [ecx + 0x30], xmm1
	movlps xmm0, qword ptr [edx + 0x30]
	movlps xmm1, qword ptr [edx + 0x38]
	movhps xmm1, qword ptr [edx + 0x40]
	movaps [ecx + 0x40], xmm0
	movaps [ecx + 0x50], xmm1
	ret 8
	ALIGN 16
}
}

// Address: 0x0015A810
// Status: matching
// One quad of BuildTriangleQuads (the third vertex given once, stored twice). Hand written SSE (asm).
__declspec(naked) void __fastcall BuildTriangleQuad(float * dest, const float * source, float u, float v) {
__asm {
	movss xmm0, dword ptr [esp + 4]
	movss xmm1, dword ptr [esp + 8]
	unpcklps xmm0, xmm1
	shufps xmm0, xmm0, 0x4e
	prefetchnta byte ptr [ecx]
	prefetchnta byte ptr [ecx + 0x20]
	prefetchnta byte ptr [ecx + 0x40]
	prefetchnta byte ptr [ecx + 0x60]
	movlps xmm0, qword ptr [edx]
	movlps xmm1, qword ptr [edx + 8]
	movhps xmm1, qword ptr [edx + 0x10]
	movaps [ecx], xmm0
	movaps [ecx + 0x10], xmm1
	movlps xmm0, qword ptr [edx + 0x18]
	movlps xmm1, qword ptr [edx + 0x20]
	movhps xmm1, qword ptr [edx + 0x28]
	movaps [ecx + 0x20], xmm0
	movaps [ecx + 0x30], xmm1
	movlps xmm0, qword ptr [edx + 0x30]
	movlps xmm1, qword ptr [edx + 0x38]
	movhps xmm1, qword ptr [edx + 0x40]
	movaps [ecx + 0x40], xmm0
	movaps [ecx + 0x50], xmm1
	movaps [ecx + 0x60], xmm0
	movaps [ecx + 0x70], xmm1
	ret 8
	ALIGN 16
}
}

// Moves the batch on to the next quad (0x80 bytes further, the texture coordinate one step on).
static inline HRESULT nextQuad(CQuadBatch * self) {
	self->depth += self->depthStep;
	self->cursor += 0x80;
	self->written++;
	self->rhw -= self->depthStep;
	return 0;
}

// Address: 0x0015A880
// Status: matching
// Each mode ends with its own copy of the advance (the inline nextQuad) and the invalid mode has an explicit `else`:
// VC7 then keeps the copy after mode 0 and jumps back to it from modes 1 and 2, as the original does. One shared
// ending after the if/else chain is laid out after mode 2.
// Writes one quad of the layout `mode` (see AppendQuads) into the locked buffer and moves on to
// the next (0x80 bytes further, the texture coordinates one step on); any other mode is E_INVALIDARG.
HRESULT __stdcall CQuadBatch::WriteQuad(const void * source, UINT mode) {
	if (mode == 0) {
		BuildQuad((float *)this->cursor, (const float *)source, this->depth, this->rhw);
		return nextQuad(this);
	} else if (mode == 1) {
		BuildCornerQuad((float *)this->cursor, (const float *)source, this->depth, this->rhw);
		return nextQuad(this);
	} else if (mode == 2) {
		BuildTriangleQuad((float *)this->cursor, (const float *)source, this->depth, this->rhw);
		return nextQuad(this);
	} else {
		return 0x80070057;
	}
}

// Address: 0x0015A910
// Status: matching
// Starts a new batch: the texture coordinate goes back to its start, no quads are written and the
// buffer is locked for WriteQuad; the lock's result is returned (negative: the batch cannot be written).
HRESULT __stdcall CQuadBatch::BeginBatch() {
	this->depth = this->firstDepth;
	this->written = 0;
	return this->buffer->LockVertices(&this->cursor, 0);
}

// Address: 0x0015A940
// Status: matching
// Ends the batch: unlocks the buffer and returns the number of quads written.
UINT __stdcall CQuadBatch::EndBatch() {
	this->buffer->UnlockVertices();
	return this->written;
}

// Address: 0x0015A960
// Status: matching
// Writes `quads` quads of the layout `mode` (see AppendQuads) to the buffer and draws them
// with the stage setting 2 (modes 0 and 1) or 1 (mode 2) of slot 0x34.
void __stdcall CQuadBatch::DrawQuad(const void * source, UINT mode) {
	BYTE * data = NULL;
	switch (mode) {
	case 0:
		if (this->buffer->LockVertices(&data, 0) >= 0) {
			BuildQuad((float *)data, (const float *)source, this->depth, this->rhw);
			this->buffer->UnlockVertices();
			this->buffer->SetStreamSource(0);
			this->buffer->SelectVertexShader();
			this->buffer->DrawTriangleStrip(2);
		}
		break;
	case 1:
		if (this->buffer->LockVertices(&data, 0) >= 0) {
			BuildCornerQuad((float *)data, (const float *)source, this->depth, this->rhw);
			this->buffer->UnlockVertices();
			this->buffer->SetStreamSource(0);
			this->buffer->SelectVertexShader();
			this->buffer->DrawTriangleStrip(2);
		}
		break;
	case 2:
		if (this->buffer->LockVertices(&data, 0) >= 0) {
			BuildTriangle((float *)data, (const float *)source, this->depth, this->rhw);
			this->buffer->UnlockVertices();
			this->buffer->SetStreamSource(0);
			this->buffer->SelectVertexShader();
			this->buffer->DrawTriangleStrip(1);
		}
		break;
	}
}

