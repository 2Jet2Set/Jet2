/* JSRF Decompilation: MUSASHI/DeviceCaps.cpp
CMGameGL, CBufferBase, CColourPacker, 0x001554F0-0x001560C0.
*/

#include "fold_DeviceCaps.h"
#include "GraphicsInitialize.hpp"

// Address: 0x001554F0
// Status: matching
// Callback of EnumerateDisplayModes that counts the display modes.
HRESULT __stdcall CountDisplayMode(D3DDISPLAYMODE * mode, UINT index, void * context) {
	++*(UINT *)context;
	return 0;
}

// Address: 0x00155500
// Status: matching
// Quality: stand-in (the display format is the number 0x1E where the D3DFORMAT name is plainly meant)
// Callback of EnumerateDisplayModes that packs a display mode into one word: width, height, and 0x20 for
// the format 0x1E (otherwise 0x10). The original writes every mode to the same word, ignoring
// the index (a defect of the original; getCapabilities passes the first slot of the list).
HRESULT __stdcall PackDisplayMode(D3DDISPLAYMODE * mode, UINT index, void * context) {
	DWORD value = (mode->Height & 0xFFF) | (mode->Width << 12);
	value <<= 8;
	if (mode->Format == 0x1E) *(DWORD *)context = value | 0x20;
	else *(DWORD *)context = value | 0x10;
	return 0;
}

// Address: 0x00155540
// Status: matching
void __stdcall CMGameGL::releaseSomething(void * allocation) {
	if (allocation != NULL && allocation != (void *)-1) GlobalFree(allocation);
}


// Address: 0x00155560
// Status: matching
// Quality: stand-in (the capability bits are tested by shift counts and by bytes of the words through casts where the SDK's D3D*CAPS names are plainly meant)
// Asks whether the device capabilities (caps, from getCapabilities) support the Direct3D value
// `value` of the kind `query`; other queries return a capability itself.
UINT __stdcall CMGameGL::QueryCaps(D3DCAPS8 * caps, UINT query, UINT value) {
	if (caps != NULL && caps != (D3DCAPS8 *)-1) {
		UINT i;
		DWORD flags;
		switch (query) {
		case 0:
			{
				MGLCaps * list = (MGLCaps *)caps;
				for (i = 0; i < list->modeCount; i++) {
					if (list->modes[i] == value) return 1;
				}
			}
			break;
		case 1: return (caps->Caps2 >> 0x11) & 1;
		case 2: return ((BYTE *)&caps->DevCaps)[2] & 1;
		case 3: return ((BYTE *)&caps->DevCaps)[3] & 1;
		case 0xB:
			for (i = 0; i < 3; i++) {
				if (value == g_cullCapBits[i].value) return (g_cullCapBits[i].mask & caps->PrimitiveMiscCaps) != 0;
			}
			return 0;
		case 7: return (caps->PrimitiveMiscCaps >> 1) & 1;
		case 4: return caps->RasterCaps & 1;
		case 5: return (caps->RasterCaps >> 8) & 1;
		case 6: return (caps->RasterCaps >> 0x12) & 1;
		case 8:
			for (i = 0; i < 8; i++) {
				if (value == g_compareCapBits[i].value) return (g_compareCapBits[i].mask & caps->ZCmpCaps) != 0;
			}
			return 0;
		case 9:
		case 10:
			if (query == 9) flags = caps->SrcBlendCaps;
			else flags = caps->DestBlendCaps;
			for (i = 0; i < 10; i++) {
				if (value == g_blendCapBits[i].value) return (g_blendCapBits[i].mask & flags) != 0;
			}
			return 0;
		case 0xC: return (caps->TextureCaps >> 2) & 1;
		case 0xD: return (caps->TextureCaps >> 0xB) & 1;
		case 0xE: return (caps->TextureCaps >> 0xE) & 1;
		case 0xF: return (caps->TextureCaps >> 0xD) & 1;
		case 0x24: return (caps->TextureCaps >> 10) & 1;
		case 0x10: return (caps->TextureFilterCaps >> 0x19) & 1;
		case 0x11: return ((BYTE *)&caps->TextureFilterCaps)[2] & 1;
		case 0x2E:
			for (i = 0; i < 4; i++) {
				if (value == g_textureFilterCapBits[i].value) return (g_textureFilterCapBits[i].mask & caps->TextureFilterCaps) != 0;
			}
			return 0;
		case 0x12: return (caps->TextureFilterCaps >> 0x11) & 1;
		case 0x27: return (caps->VolumeTextureFilterCaps >> 0x19) & 1;
		case 0x28: return ((BYTE *)&caps->VolumeTextureFilterCaps)[2] & 1;
		case 0x29: return (caps->VolumeTextureFilterCaps >> 0x11) & 1;
		case 0x13:
		case 0x26:
			if (query == 0x13) {
				flags = caps->TextureAddressCaps;
				DWORD mode = value & 0x300;
				if ((mode == 0x100 || mode == 0x200) && (flags & 0x10) == 0) return 0;
			} else {
				flags = caps->VolumeTextureAddressCaps;
			}
			value &= 0xFFFFF8FF;
			for (i = 0; i < 3; i++) {
				if (value == g_addressCapBits[i].value) return (g_addressCapBits[i].mask & flags) != 0;
			}
			return 0;
		case 0x14: return caps->MaxTextureWidth;
		case 0x25: return caps->MaxVolumeExtent;
		case 0x15: return caps->MaxTextureRepeat;
		case 0x16:
			for (i = 0; i < 8; i++) {
				if (value == g_stencilOpCapBits[i].value) return (g_stencilOpCapBits[i].mask & caps->StencilCaps) != 0;
			}
			return 0;
		case 0x17:
			for (i = 0; i < 26; i++) {
				if (value == g_textureOpCapBits[i].value) return (g_textureOpCapBits[i].mask & caps->TextureOpCaps) != 0;
			}
			return 0;
		case 0x18: return caps->MaxSimultaneousTextures;
		case 0x1A: return caps->MaxVertexBlendMatrices;
		case 0x1B: return caps->MaxVertexBlendMatrixIndex;
		case 0x19: return caps->MaxActiveLights;
		case 0x1C: return caps->MaxPrimitiveCount;
		case 0x1D: return caps->MaxVertexIndex;
		case 0x1E: return (caps->VertexProcessingCaps >> 6) & 1;
		case 0x1F:
			if (caps->MaxPointSize > 1.0f) return 1;
			break;
		case 0x20: return caps->MaxStreams;
		case 0x21: return caps->MaxStreamStride;
		case 0x22: return caps->VertexShaderVersion & 0xFFFF;
		case 0x23: return caps->PixelShaderVersion & 0xFFFF;
		case 0x2A: return caps->VertexProcessingCaps & 8;
		case 0x2B: return caps->VertexProcessingCaps & 0x10;
		case 0x2C: return caps->VertexProcessingCaps & 2;
		case 0x2D: return caps->VertexProcessingCaps & 1;
		}
	}
	return 0;
}

// Address: 0x001559D0
// Status: matching
// Quality: stand-in (volatile, see note)
// The original loads the context into ebp in the prologue; VC7 otherwise sinks the load to the loop. The volatile read
// holds it at the top.
// Calls `callback` for each display mode of the adapter whose format is one of the three the
// game accepts (0x1E, 0x11, 0x1C); a failing callback fails the enumeration. The first argument
// is not used.
HRESULT __cdecl EnumerateDisplayModes(void * adapter, AdapterModeCallback callback, void * context) {
	void * userContext = *(void * volatile *)&context;
	UINT found = 0;
	UINT count = Direct3D_GetAdapterModeCount(0);
	for (UINT mode = 0; mode < count; mode++) {
		D3DDISPLAYMODE info;
		memset(&info, 0, sizeof(info));
		if (Direct3D_EnumAdapterModes(0, mode, &info) >= 0
			&& (info.Format == 0x1E || info.Format == 0x11 || info.Format == 0x1C)) {
			if (callback(&info, found, userContext) < 0) return 0x80004005;
			found++;
		}
	}
	return 0;
}

// Address: 0x00155A60
// Status: matching
// Quality: stand-in (the allocation's flags and size are numbers where GPTR and the size of the capability block are plainly meant, and the Direct3D object is kept in a DWORD)
// The block has a single exit (`result != NULL ? result : -1`) and the library-in-use return is
// a separate `return -1` after it. Merged returns (an early `if (...) return -1`, or a shared
// final `return -1`) make VC7 push edi before the first branch instead of inside the block.
// Reads the capabilities of the Direct3D device before the device exists: a block that
// QueryCaps interprets (the caller frees it with releaseSomething), or -1 when the
// library is already in use.
MGLCaps * __stdcall CMGameGL::getCapabilities(DWORD unused) {
	if (g_direct3D == 0) {
		MGLCaps * result = NULL;
		g_direct3D = (DWORD)Direct3DCreate8(0);
		if (g_direct3D != 0) {
			UINT count = 0;
			EnumerateDisplayModes((void *)g_direct3D, CountDisplayMode, &count);
			if (count != 0) {
				MGLCaps * caps = (MGLCaps *)GlobalAlloc(0x40, count * 4 + 0xDC);
				if (caps != NULL) {
					EnumerateDisplayModes((void *)g_direct3D, PackDisplayMode, caps->modes);
					caps->modeCount = count;
					if (Direct3D_GetDeviceCaps(0, D3DDEVTYPE_HAL, caps) >= 0) result = caps;
					else GlobalFree(caps);
				}
			}
			g_direct3D = 0;
		}
		return result != NULL ? result : (MGLCaps *)-1;
	}
	return (MGLCaps *)-1;
}

// The vtable slots below are members of CBufferBase, the base of the three buffer classes
// (0x001E10E8, 0x001E1150, 0x001E11B8). g_perfCounters points at the performance counters
// of the graphics object (frameTriangleCnt, then the count of draw calls).
// Layout: stand-in (a cast macro over an untyped pointer that plainly has the counters' type)
#define MGL_COUNTERS ((SGraphicsPerformanceCounters *)g_perfCounters)

// Address: 0x00155B20
// Status: matching
HRESULT __stdcall CBufferBase::SetStreamSource(UINT stream) {
	D3DDevice_SetStreamSource(stream, (D3DVertexBuffer *)this->vertexBuffer, this->vertexSize);
	return 0;
}

// Address: 0x00155B40
// Status: matching
// Selects the vertex shader (or fixed function format) of the buffer, unless the shader calls
// have cleared it.
HRESULT __stdcall CBufferBase::SelectVertexShader() {
	if (g_selectedShader_MAYBE == 0) {
		if (g_currentShader_MAYBE != this->vertexFormat) {
			D3DDevice_SetVertexShader(this->vertexFormat);
			g_currentShader_MAYBE = this->vertexFormat;
		}
		return 0;
	}
	return 1;
}

// Address: 0x00155B80
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferStrip() {
	UINT triangles = this->vertexCount - 2;
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_TRIANGLESTRIP, 0, triangles + 2);
	return 0;
}

// Address: 0x00155BC0
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferTriangles() {
	UINT triangles = this->vertexCount / 3;
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_TRIANGLELIST, 0, triangles * 3);
	return 0;
}

// Address: 0x00155C00
// Status: matching
HRESULT __stdcall CBufferBase::DrawTriangleStrip(UINT triangles) {
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_TRIANGLESTRIP, 0, triangles + 2);
	return 0;
}

// Address: 0x00155C30
// Status: matching
HRESULT __stdcall CBufferBase::DrawTriangleList(UINT triangles) {
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_TRIANGLELIST, 0, triangles * 3);
	return 0;
}

// Address: 0x00155C70
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferQuads() {
	MGL_COUNTERS->frameTriangleCnt += this->vertexCount >> 2;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_QUADLIST, 0, this->vertexCount);
	return 0;
}

// Address: 0x00155CB0
// Status: matching
HRESULT __stdcall CBufferBase::DrawQuadList(UINT quads) {
	MGL_COUNTERS->frameTriangleCnt += quads;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_QUADLIST, 0, quads * 4);
	return 0;
}

// Address: 0x00155CE0
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferLineStrip() {
	UINT lines = this->vertexCount - 1;
	MGL_COUNTERS->frameTriangleCnt += lines;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_LINESTRIP, 0, lines + 1);
	return 0;
}

// Address: 0x00155D20
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferLines() {
	UINT lines = this->vertexCount >> 1;
	MGL_COUNTERS->frameTriangleCnt += lines;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_LINELIST, 0, lines * 2);
	return 0;
}

// Address: 0x00155D60
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferPoints() {
	UINT points = this->vertexCount;
	MGL_COUNTERS->frameTriangleCnt += points;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_POINTLIST, 0, points);
	return 0;
}

// Address: 0x00155DA0
// Status: matching
HRESULT __stdcall CBufferBase::DrawLineStrip(UINT lines) {
	MGL_COUNTERS->frameTriangleCnt += lines;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_LINESTRIP, 0, lines + 1);
	return 0;
}

// Address: 0x00155DD0
// Status: matching
HRESULT __stdcall CBufferBase::DrawLineList(UINT lines) {
	MGL_COUNTERS->frameTriangleCnt += lines;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_LINELIST, 0, lines * 2);
	return 0;
}

// Address: 0x00155E00
// Status: matching
HRESULT __stdcall CBufferBase::DrawPointList(UINT points) {
	MGL_COUNTERS->frameTriangleCnt += points;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_DrawVertices(D3DPT_POINTLIST, 0, points);
	return 0;
}

// Address: 0x00155E30
// Status: matching
// Locks the whole vertex buffer.
HRESULT __stdcall CBufferBase::LockVertices(BYTE * * data, DWORD flags) {
	D3DVertexBuffer_Lock((D3DVertexBuffer *)this->vertexBuffer, 0, 0, data, flags);
	return 0;
}

// Address: 0x00155E50
// Status: matching
// Properties of the buffer object: 1 vertex format, 2 vertex size, 3 vertex count, 4 index count,
// 5 and 6 the vertex and index buffer (with a reference added). 0 when the buffer is missing.
DWORD __stdcall CBufferBase::GetBufferProperty(UINT query) {
	switch (query) {
	case 1: return this->vertexFormat;
	case 2: return this->vertexSize;
	case 3: if (this->vertexBuffer != NULL) return this->vertexCount; break;
	case 4: if (this->indexBuffer != NULL) return this->indexCount; break;
	case 5:
		if (this->vertexBuffer != NULL) {
			D3DResource_AddRef((D3DResource *)this->vertexBuffer);
			return (DWORD)this->vertexBuffer;
		}
		break;
	case 6:
		if (this->indexBuffer != NULL) {
			D3DResource_AddRef((D3DResource *)this->indexBuffer);
			return (DWORD)this->indexBuffer;
		}
		break;
	}
	return 0;
}

// The pending index data pointer of the device.
#define MGL_INDEX_DATA (D3D__IndexData)

// Address: 0x00155EF0
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferIndexedTriangles() {
	UINT triangles = this->triangleCount;
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_SetIndices((D3DIndexBuffer *)this->indexBuffer, 0);
	D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLELIST, triangles * 3, MGL_INDEX_DATA);
	return 0;
}

// Address: 0x00155F40
// Status: matching
HRESULT __stdcall CBufferBase::DrawIndexedTriangleList(UINT triangles, UINT firstIndex) {
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_SetIndices((D3DIndexBuffer *)this->indexBuffer, 0);
	D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLELIST, triangles * 3, MGL_INDEX_DATA + firstIndex);
	return 0;
}

// Address: 0x00155F90
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferIndexedStrip() {
	UINT triangles = this->indexCount - 2;
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_SetIndices((D3DIndexBuffer *)this->indexBuffer, 0);
	D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLESTRIP, triangles + 2, MGL_INDEX_DATA);
	return 0;
}

// Address: 0x00155FE0
// Status: matching
HRESULT __stdcall CBufferBase::DrawIndexedTriangleStrip(UINT triangles, UINT firstIndex) {
	MGL_COUNTERS->frameTriangleCnt += triangles;
	MGL_COUNTERS->drawCallCount++;
	D3DDevice_SetIndices((D3DIndexBuffer *)this->indexBuffer, 0);
	D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLESTRIP, triangles + 2, MGL_INDEX_DATA + firstIndex);
	return 0;
}

// Address: 0x00156030
// Status: matching
// The data pointer of the index buffer; the third argument is not used.
HRESULT __stdcall CBufferBase::GetIndexData(WORD * * data, DWORD unused) {
	*data = (WORD *)((D3DIndexBuffer *)this->indexBuffer)->Data;
	return 0;
}

// Address: 0x00156050
// Status: matching
// Packs a colour (x, y, z, w in 0..1) into the four bytes w, x, y, z of a D3DCOLOR.
DWORD CColourPacker::PackColour(D3DVECTOR4 * v) {
	int x = rint(v->x * 255.0f);
	int y = rint(v->y * 255.0f);
	int z = rint(v->z * 255.0f);
	int w = rint(v->w * 255.0f);
	return (((w << 8 | x) << 8 | y) << 8) | z;
}

// Address: 0x001560C0
// Status: matching
// Packs a colour (x, y, z in 0..1) into the bytes x, y, z of a D3DCOLOR.
DWORD CColourPacker::scalePack(D3DVECTOR * v) {
	int x = rint(v->x * 255.0f);
	int y = rint(v->y * 255.0f);
	int z = rint(v->z * 255.0f);
	return z | (x << 8 | y) << 8;
}

// Address: 0x0022E7C0
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_textureOpCapBits[26] = {
	{ 0x40, 7 },
	{ 0x80, 8 },
	{ 0x100, 9 },
	{ 0x400, 0xb },
	{ 0x8000, 0xd },
	{ 0x800, 0xc },
	{ 0x2000, 0xf },
	{ 0x1000, 0xe },
	{ 0x4000, 0x10 },
	{ 0x200000, 0x19 },
	{ 0x400000, 0x1a },
	{ 1, 1 },
	{ 0x800000, 0x16 },
	{ 0x2000000, 0x18 },
	{ 8, 4 },
	{ 0x10, 5 },
	{ 0x20, 6 },
	{ 0x20000, 0x12 },
	{ 0x40000, 0x13 },
	{ 0x80000, 0x14 },
	{ 0x100000, 0x15 },
	{ 0x1000000, 0x17 },
	{ 0x10000, 0x11 },
	{ 2, 2 },
	{ 4, 3 },
	{ 0x200, 0xa }
};

// Address: 0x0022E890
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_stencilOpCapBits[8] = {
	{ 1, 0x1e00 },
	{ 2, 0 },
	{ 4, 0x1e01 },
	{ 8, 0x1e02 },
	{ 0x10, 0x1e03 },
	{ 0x20, 0x150a },
	{ 0x40, 0x8507 },
	{ 0x80, 0x8508 }
};

// Address: 0x0022E8D0
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_addressCapBits[3] = {
	{ 4, 0 },
	{ 1, 1 },
	{ 2, 2 }
};

// Address: 0x0022E8E8
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_textureFilterCapBits[4] = {
	{ 0x1000000, 0 },
	{ 0x2000000, 1 },
	{ 0x8000000, 3 },
	{ 0x10000000, 4 }
};

// Address: 0x0022E908
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_blendCapBits[10] = {
	{ 1, 0 },
	{ 2, 1 },
	{ 4, 0x300 },
	{ 8, 0x301 },
	{ 0x10, 0x302 },
	{ 0x20, 0x303 },
	{ 0x100, 0x306 },
	{ 0x200, 0x307 },
	{ 0x40, 0x304 },
	{ 0x80, 0x305 }
};

// Address: 0x0022E958
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_compareCapBits[8] = {
	{ 0x80, 0x207 },
	{ 4, 0x202 },
	{ 0x10, 0x204 },
	{ 0x40, 0x206 },
	{ 2, 0x201 },
	{ 8, 0x203 },
	{ 1, 0x200 },
	{ 0x20, 0x205 }
};

// Address: 0x0022E998
// Layout: stand-in (the capability bits and Direct3D values are numbers where the SDK's names are plainly what was typed)
CapBit g_cullCapBits[3] = {
	{ 0x40, 1 },
	{ 0x20, 2 },
	{ 0x10, 0 }
};

// The performance counters the buffer classes count into (MGL_COUNTERS); their constructors set it to
// (argument + 4).
// Address: 0x002650EC
void * g_perfCounters;
