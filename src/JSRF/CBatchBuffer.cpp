/* JSRF Decompilation: JSRF/CBatchBuffer.cpp
Object 0x00042CC0-0x000432DF (provisional name): a vertex/index batch buffer
with one global instance at 0x001F90C0. Meshes of 32-byte vertices and 16-bit
indices are appended to it (AppendMesh, AppendBatchMesh) and a draw record is
drawn from it (DrawBatch). Functions are in original address order; none
has exception handling.

Notes. The functions are members of CBatchBuffer and BatchDrawRecord (thiscall); AppendBatchMesh passes
ecx through unchanged and stays a __fastcall global. The scalar deleting
destructor 0x00042EC0 has the empty destructor inlined, which needs an
inline destructor plus a definition of the global in this unit (an
out-of-line destructor is called instead; without the global nothing is
emitted). Known deviation: the original keeps the vtable pointer of 0x001F90C0
in initialized .data with no initializer; VC7 emits a dynamic initializer and
atexit registration (.text$yc/.text$yd) here and places the scalar deleting
destructor outside the main .text section (units_disordered). The
inline helpers before DrawBatch are expanded in it, as in the
original; plain inline is not expanded, and the unused out-of-line copies are
COMDATs.
*/

#include <string.h>
#include "CBatchBuffer.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "CMusashi.hpp"
#include "CTextureSlots.hpp"

// Address: 0x00042CC0
// Status: matching
HRESULT CBatchBuffer::AllocBuffers() {
	if (this->com == NULL && this->handle == NULL) {
		this->mesh.vertices = (BYTE *)operator new(0x200000);
		if (this->mesh.vertices != NULL) {
			this->mesh.indices = (WORD *)operator new(0x80000);
			if (this->mesh.indices != NULL) {
				this->mesh.flags = 0x1206;
				this->mesh.stride = 0x20;
				this->mesh.primitiveKind = 0;
				return 0;
			}
		}
	}
	return E_FAIL;
}

// Address: 0x00042D20
// Status: matching
void CBatchBuffer::CreateMeshHandle() {
	g_drawFactory->CreateEntryList(1, 0, &this->com);
	this->handle = this->com->MakeEntryFromMesh(0x1206, &this->mesh, 0x100);
	if (this->mesh.indices != NULL) {
		operator delete(this->mesh.indices);
	}
	if (this->mesh.vertices != NULL) {
		operator delete(this->mesh.vertices);
	}
	memset(&this->mesh, 0, sizeof(this->mesh));
}

// Address: 0x00042D80
// Status: matching
HRESULT CBatchBuffer::AppendMesh(BatchDrawRecord * out, MeshDescription * in) {
	UINT vertexCount = this->mesh.vertexCount + in->vertexCount;
	UINT indexCount  = in->indexCount + this->mesh.indexCount;
	if (vertexCount >= 0x10000) {
		return E_FAIL;
	}
	if (indexCount >= 0x40000) {
		return E_FAIL;
	}
	memcpy(this->mesh.vertices + this->mesh.vertexCount * 32, in->vertices, in->vertexCount * 32);
	USHORT * dst = this->mesh.indices + this->mesh.indexCount;
	USHORT * src = in->indices;
	for (UINT i = 0; i < in->indexCount; i++) {
		*dst++ = *src++ + (USHORT)this->mesh.vertexCount;
	}
	out->primCount  = in->indexCount / 3;
	out->startIndex = this->mesh.indexCount;
	this->mesh.indexCount  = indexCount;
	this->mesh.vertexCount = vertexCount;
	return 0;
}

// Address: 0x00042E40
// Status: matching
void CBatchBuffer::ReleaseMesh() {
	if (this->com != NULL) {
		if (this->handle != NULL) {
			this->com->FreeEntry(this->handle);
			this->handle = NULL;
		}
		this->com->Release();
		this->com = NULL;
	}
}

// Address: 0x00042E80
// Status: matching
BatchDrawRecord::BatchDrawRecord() {
	memset(&this->pos, 0, 10 * 2 * sizeof(float));
	memset(&this->pos2, 0, 10 * 2 * sizeof(float));
}

// Address: 0x00042EA0
// Status: matching
void __fastcall AppendBatchMesh(BatchDrawRecord * out, int unused, CMGameGL * gl, CDrawFactory * source, MeshDescription ** meshSlot) {
	if (meshSlot != NULL) {
		g_batchBuffer.AppendMesh(out, *meshSlot);
	}
}

// Address: 0x00042EC0
// Status: matching
inline CBatchBuffer::~CBatchBuffer() {
}

// The graphics interface's vtable is read again at every call.

inline int TextureIndex(BatchTexture * tex) {
	if (tex != NULL && tex->count > 0) {
		return g_textureSlots.getTexIndex(tex->key);
	}
	return -1;
}

inline void SetTextureOps(UINT stage) {
	if (g_textureOps[stage] != 2) {
		g_textureOps[stage] = 2;
		g_pMGameGLInterface->setTextureOps(stage, 2);
	}
}

// Quality: stand-in (forced inline; plain inline does not give the bytes)
__forceinline void SetTexture(UINT stage, BatchDrawRecord * draw) {
	if (g_texIndexPerStage[stage] != TextureIndex(draw->texture)) {
		g_texIndexPerStage[stage] = TextureIndex(draw->texture);
		g_pMGameGLInterface->setTextureByIndex(stage, TextureIndex(draw->texture));
	}
}

inline void ClearTexture(UINT stage) {
	if (g_texIndexPerStage[stage] != -1) {
		g_texIndexPerStage[stage] = -1;
		g_pMGameGLInterface->setTextureByIndex(stage, -1);
	}
}

// Address: 0x00042EE0
// Status: matching
// CMusashi has a vtable, so its unknown[] starts at +4.
void BatchDrawRecord::DrawBatch() {
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	SetTextureOps(1);
	SetTextureOps(2);
	SetTextureOps(3);
	SetTexture(0, this);
	SetTexture(1, this);
	SetTexture(2, this);
	SetTexture(3, this);

	CVertexShader * a = g_lpMusashi->batchShader;
	CPixelShader * b = g_lpMusashi->pixelShaders[8];
	if (a->SelectShader() >= 0) {
		float c[4] = { 256.0f, 1.0f, 0.0f, 0.5f };
		a->SetShaderConstant(0, c, 1);
		a->SetShaderConstant(3, NULL, 0x30);
		a->SetShaderConstant(4, NULL, 2);
		a->SetShaderConstant(8, NULL, 3);
		for (UINT i = 0; i < 10; i++) {
			UINT p = (i & 1) + i;
			UINT q = ((i + 11) & 1) + i;
			float v[8];
			v[0] = this->pos[p][0];
			v[1] = this->pos[q][0];
			v[2] = this->pos[p][1];
			v[3] = this->pos[q][1];
			v[4] = this->pos2[p][0];
			v[5] = this->pos2[q][0];
			v[6] = this->pos2[p][1];
			v[7] = this->pos2[q][1];
			a->SetShaderConstant(i + 12, v, 1);
			a->SetShaderConstant(i + 22, &v[4], 1);
		}
		if (b->SelectPixelShader() >= 0) {
			g_batchBuffer.com->DrawEntryRange(g_batchBuffer.handle, this->primCount, this->startIndex);
			g_objectCount++;
			b->DeselectPixelShader();
		}
		a->ClearShaderHandle();
	}
	ClearTexture(1);
	ClearTexture(2);
	ClearTexture(3);
}

// Address: 0x0018ADA0
// Status: matching
// Symbol: _$E1
// Address: 0x0018C9C0
// Status: matching
// Symbol: _$E2
// Address: 0x001F90C0
CBatchBuffer g_batchBuffer;

