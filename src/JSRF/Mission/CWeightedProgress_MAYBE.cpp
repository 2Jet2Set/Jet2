/* JSRF Decompilation: JSRF/Mission/CWeightedProgress_MAYBE.cpp
Object 0x00040540-0x0004281F: the Progress classes
CWeightedProgress_MAYBE and CLayeredProgress_MAYBE, which draw a model through the vertex and pixel
shader contexts of CMusashi.
*/

#include "CWeightedProgress_MAYBE.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../CMusashi.hpp"
#include "../Core/CTextureSlots.hpp"

BOOL IsMeshVisible(DWORD flags, ProgressMesh * mesh);
void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);
extern const DWORD g_materialTextureOps[];
extern const DWORD g_materialBlendFactors[][2];
extern const DWORD g_materialAnimPeriods[];
extern BOOL g_fogEnable;
void * __stdcall AllocAligned16(UINT size);

// Constants of the vertex shaders (the first four values of each table; the
// next seven are the pixel shader of a blend, see DrawPartsWithMatrices)
// Address: 0x001F8BBC
D3DVECTOR4 g_weightedMatrixConstants = { 1024.0f, 1.0f, 0.0f, 0.5f };
// Address: 0x001F8BCC
D3DVECTOR4 g_weightedMaterialConstants = { 1024.0f, 1.0f, 0.0f, 0.5f };
// Address: 0x001F8BDC
DWORD g_weightedPixelByBlend[7] = { 0, 0, 0, 3, 2, 2, 3 };
// Address: 0x001F8BF8
D3DVECTOR4 g_layeredMatrixConstants = { 1024.0f, 1.0f, 0.0f, 0.5f };
// Address: 0x001F8C08
D3DVECTOR4 g_layeredMaterialConstants = { 1024.0f, 1.0f, 0.0f, 0.5f };
// Address: 0x001F8C18
DWORD g_layeredPixelByBlend[7] = { 0, 0, 0, 3, 2, 2, 3 };

// A vertex of a model file (0x38 bytes): a packed pass (bits 20-23) and a
// weight byte
struct SourceVertex {
	BYTE  pad_0x00[0x20];
	DWORD packedPass;    // 0x20, the pass in bits 20-23
	BYTE  pad_0x24[2];
	BYTE  weightByte;    // 0x26
	BYTE  pad_0x27[0x11];
};

// The device's vertices for the first two vertex formats (0x38 bytes) and the
// others (0x34 bytes): the pass and the weight as floats
struct PassWeightVertex {
	BYTE  pad_0x00[0x30];
	float pass;          // 0x30
	float weight;        // 0x34
};
struct PassWeightVertexSmall {
	BYTE  pad_0x00[0x2C];
	float pass;          // 0x2C
	float weight;        // 0x30
};

// Address: 0x00040540
// Status: matching
CWeightedProgress_MAYBE::CWeightedProgress_MAYBE() {
	this->flags |= 0x800;
	this->drawMode = 5;
	for (UINT i = 0; i < 5; i++) {
		this->passScale_MAYBE[i] = 0.0f;
		this->passBias_MAYBE[i] = 0.0f;
	}
	this->stage2Key = 0;
}

// Address: 0x00040590
// Status: matching
// Quality: stand-in (volatile, see note)
// The node is read from its parameter slot both times, which a volatile cast stands in for; ours otherwise keeps it in a
// register across the loop. The loops step i at different points, as the original's registers need.
// Creates the device buffer of a mesh from a node's model and fills the pass
// and weight of every vertex, then finishes the mesh like Progress does.
void CWeightedProgress_MAYBE::CreateMesh(CMGameGL * gl, ProgressNode * node, ProgressMesh * mesh) {
	MeshDescription * model = (*(ProgressNode * volatile *)&node)->model;
	UINT count;
	mesh->entry = this->entryList->MakeEntryFromMesh(g_weightedLayouts[this->shaderIndex], model, 0x100);
	mesh->colouredEntry = 0;
	SourceVertex * src = (SourceVertex *)model->vertices;
	if (this->shaderIndex < 2) {
		PassWeightVertex * vertices;
		this->entryList->LockVertices(mesh->entry, (BYTE * *)&vertices, &count, 0);
		for (UINT i = 0; i < count; vertices++, src++) {
			vertices->pass = (float)(((src->packedPass >> 20) & 0xF) + 0x5B);
			i++;
			vertices->weight = (float)src->weightByte * (1.0f / 255.0f);
		}
	} else {
		PassWeightVertexSmall * vertices;
		this->entryList->LockVertices(mesh->entry, (BYTE * *)&vertices, &count, 0);
		for (UINT i = 0; i < count; ) {
			vertices->pass = (float)(((src->packedPass >> 20) & 0xF) + 0x5B);
			i++;
			vertices->weight = (float)src->weightByte * (1.0f / 255.0f);
			vertices++;
			src++;
		}
	}
	this->CopyParts(*(ProgressNode * volatile *)&node, mesh);
}

// Address: 0x000406D0
// Status: matching
// Draws every part of the model with the vertex shader of its pass and the
// pixel shader of the lighting.
void CWeightedProgress_MAYBE::DrawPartsWithMatrices(ProgressMatrix * matrices) {
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_texIndexPerStage[2] != g_textureSlots.getTexIndex(this->stage2Key)) {
		g_texIndexPerStage[2] = g_textureSlots.getTexIndex(this->stage2Key);
		g_pMGameGLInterface->setTextureByIndex(2, g_textureSlots.getTexIndex(this->stage2Key));
	}
	CVertexShader ** row = g_lpMusashi->weightedShaders[this->shaderIndex];
	CVertexShader * vertex;
	CPixelShader * pixel;
	if (this->drawMode == 4) {
		vertex = row[4];
		if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
			g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
			g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
		}
		g_pMGameGLInterface->SetAddressMode(1, FALSE);
		pixel = g_lpMusashi->pixelShaders[4];
	} else {
		if (this->flags & 1) {
			vertex = row[8];
		} else {
			vertex = row[0];
		}
		pixel = g_lpMusashi->pixelShaders[5];
	}
	if (vertex->SelectShader() >= 0) {
		if (pixel->SelectPixelShader() >= 0) {
			D3DVECTOR4 colour = this->stage1Colour;
			colour.w += this->stage1AlphaOffset;
			vertex->SetShaderConstant(0, &g_weightedMatrixConstants, 1);
			vertex->SetShaderConstant(2, &colour, 1);
			vertex->SetShaderConstant(6, NULL, 0x30);
			vertex->SetShaderConstant(7, NULL, 3);
			PushMatrix();
			for (UINT i = 0; i < this->matrixCount; i++) {
				LoadMatrix(matrices[i].m);
				vertex->SetShaderConstant(i * 4 + 11, NULL, 2);
			}
			PopMatrix();
			for (UINT k = 0; k < 5; k++) {
				float values[4];
				values[0] = this->passScale_MAYBE[k];
				values[2] = this->passBias_MAYBE[k];
				values[1] = 0.0f;
				values[3] = 0.0f;
				vertex->SetShaderConstant(k + 0x5B, values, 1);
			}
			ProgressMeshPart * part = this->secondMesh->parts;
			for (UINT j = 0; j < this->secondMesh->partCount; j++) {
				DWORD material;
				g_pMGameGLInterface->GetMaterialPart(part->texture, 1, &material);
				float diffuse[4];
				diffuse[0] = (float)((material >> 16) & 0xFF) * (1.0f / 255.0f);
				diffuse[1] = (float)((material >> 8) & 0xFF) * (1.0f / 255.0f);
				diffuse[2] = (float)(material & 0xFF) * (1.0f / 255.0f);
				diffuse[3] = (float)(material >> 24) * (1.0f / 255.0f);
				if (this->alphaOverride >= 0.0f) {
					diffuse[3] = this->alphaOverride;
				}
				vertex->SetShaderConstant(1, diffuse, 1);
				if (g_texIndexPerStage[0] != this->GetPartTexture(part->partTextureIndex)) {
					g_texIndexPerStage[0] = this->GetPartTexture(part->partTextureIndex);
					g_pMGameGLInterface->setTextureByIndex(0, this->GetPartTexture(part->partTextureIndex));
				}
				this->entryList->DrawEntryRange(this->secondMesh->entry, part->triangles, part->firstIndex);
				g_objectCount++;
				part++;
			}
			pixel->DeselectPixelShader();
		}
		vertex->ClearShaderHandle();
	}
	if (this->drawMode == 4) {
		g_pMGameGLInterface->SetAddressMode(1, TRUE);
		if (g_texIndexPerStage[1] != -1) {
			g_texIndexPerStage[1] = -1;
			g_pMGameGLInterface->setTextureByIndex(1, -1);
		}
	}
	if (g_texIndexPerStage[2] != -1) {
		g_texIndexPerStage[2] = -1;
		g_pMGameGLInterface->setTextureByIndex(2, -1);
	}
	if (this->flags & 0x10) {
		this->DrawSecondBufferScaled(this, g_lpMusashi->weightedScaledShaders[this->shaderIndex]);
	}
}

// Address: 0x00040B10
// Status: matching
// Quality: stand-in (the material words read as bytes through a cast)
// Draws each part of the model with the vertex shader of its pass (the low
// nibble of byte 6 of its material, as Progress::DrawMode5 does) and the
// pixel shader of its blend.
void CWeightedProgress_MAYBE::DrawPartsByMaterial(ProgressMatrix * matrices) {
	UINT i;
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_texIndexPerStage[2] != g_textureSlots.getTexIndex(this->stage2Key)) {
		g_texIndexPerStage[2] = g_textureSlots.getTexIndex(this->stage2Key);
		g_pMGameGLInterface->setTextureByIndex(2, g_textureSlots.getTexIndex(this->stage2Key));
	}
	BOOL constantsSet = FALSE;
	ProgressMeshPart * part = this->secondMesh->parts;
	CVertexShader ** row = g_lpMusashi->weightedShaders[this->shaderIndex];
	for (i = 0; i < this->secondMesh->partCount; i++, part++) {
		DWORD material[5];
		g_pMGameGLInterface->GetMaterialPart(part->texture, 0x20, material);
		UINT bits = ((BYTE *)material)[6];
		UINT mode = bits & 0xF;
		UINT blend = bits >> 4 & 0xF;
		float uv[8] = {
			(float)((material[1] >> 8) & 0xF) * (1.0f / 16.0f),
			(float)((material[1] >> 12) & 0xF) * (1.0f / 16.0f),
			(float)(material[1] & 0xF) * (1.0f / 16.0f),
			(float)((material[1] >> 4) & 0xF) * (1.0f / 16.0f),
		};
		float diffuse[4];
		diffuse[0] = (float)((material[0] >> 16) & 0xFF) * (1.0f / 255.0f);
		diffuse[1] = (float)((material[0] >> 8) & 0xFF) * (1.0f / 255.0f);
		diffuse[2] = (float)(material[0] & 0xFF) * (1.0f / 255.0f);
		diffuse[3] = (float)(material[0] >> 24) * (1.0f / 255.0f);
		if (this->alphaOverride >= 0.0f) {
			diffuse[3] = this->alphaOverride;
		}
		if (g_texIndexPerStage[0] != this->GetPartTexture(part->partTextureIndex)) {
			g_texIndexPerStage[0] = this->GetPartTexture(part->partTextureIndex);
			g_pMGameGLInterface->setTextureByIndex(0, this->GetPartTexture(part->partTextureIndex));
		}
		CVertexShader * vertex;
		CPixelShader * pixel;
		material[1] &= 0xFFFFFF;
		if (material[1] == 0xFFFFFF || material[1] == 0xFF0000) {
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			vertex = row[8];
			pixel = g_lpMusashi->pixelShaders[5];
		} else {
			switch (mode & 7) {
			case 7: {
				UINT period = g_materialAnimPeriods[blend];
				UINT frame = g_lpActMan->m_dwAnimStep_MAYBE % (((material[1] & 0xFF) + 1) * period) / period;
				float step = (float)((material[1] >> 8) & 0xFF) * (1.0f / 256.0f);
				uv[3] = 1.0f;
				uv[0] = 1.0f;
				uv[2] = 0.0f;
				uv[1] = 0.0f;
				if (mode == 7) {
					uv[4] = (float)frame * step;
					uv[5] = 0.0f;
				} else {
					uv[4] = 0.0f;
					uv[5] = (float)frame * step;
				}
				vertex = row[7];
				pixel = g_lpMusashi->pixelShaders[5];
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				break;
			}
			case 4:
				uv[3] += this->stage1AlphaOffset;
				g_pMGameGLInterface->SetAddressMode(1, FALSE);
			case 1:
			case 2:
			case 3:
				mode &= 7;
				if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
					g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
					g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
				}
				vertex = row[mode];
				pixel = g_lpMusashi->pixelShaders[4 + g_weightedPixelByBlend[blend]];
				break;
			case 5:
				mode = 5;
				if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
					g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
					g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
				}
				vertex = row[5];
				vertex->SetShaderConstant(3, NULL, 0x40);
				pixel = g_lpMusashi->pixelShaders[4 + g_weightedPixelByBlend[blend]];
				break;
			case 6: {
				D3DVECTOR4 axes[2];
				vProd((D3DVECTOR *)&axes[0], (D3DVECTOR *)&g_lpMusashi->billboardAxisA_MAYBE, uv[0]);
				vProd((D3DVECTOR *)&axes[1], (D3DVECTOR *)&g_lpMusashi->billboardAxisB_MAYBE, uv[2]);
				axes[0].w = uv[1];
				axes[1].w = uv[3];
				uv[0] = axes[0].x;
				uv[1] = axes[1].x;
				uv[2] = axes[0].y;
				uv[3] = axes[1].y;
				uv[4] = axes[0].z;
				uv[5] = axes[1].z;
				uv[6] = axes[0].w;
				uv[7] = axes[1].w;
				vertex = row[6];
				pixel = g_lpMusashi->pixelShaders[4 + g_weightedPixelByBlend[blend]];
				g_pMGameGLInterface->SetAddressMode(1, FALSE);
				if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
					g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
					g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
				}
				mode = 6;
				break;
			}
			case 0:
				mode = 0;
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				if (blend > 0) {
					g_pMGameGLInterface->SetBlendFunc(g_materialBlendFactors[blend][0], g_materialBlendFactors[blend][1]);
					if ((blend == 2 || blend == 5) && g_fogEnable != FALSE) {
						g_fogEnable = FALSE;
						g_pMGameGLInterface->setFogEnable(FALSE);
					}
				}
				vertex = row[0];
				pixel = g_lpMusashi->pixelShaders[5];
				break;
			}
		}
		if (vertex->SelectShader() >= 0) {
			if (!constantsSet) {
				vertex->SetShaderConstant(0, &g_weightedMaterialConstants, 1);
				vertex->SetShaderConstant(6, NULL, 0x30);
				vertex->SetShaderConstant(7, NULL, 3);
				PushMatrix();
				for (UINT j = 0; j < this->matrixCount; j++) {
					LoadMatrix(matrices[j].m);
					vertex->SetShaderConstant(j * 4 + 11, NULL, 2);
				}
				PopMatrix();
				for (UINT k = 0; k < 5; k++) {
					float values[4];
					values[0] = this->passScale_MAYBE[k];
					values[2] = this->passBias_MAYBE[k];
					values[1] = 0.0f;
					values[3] = 0.0f;
					vertex->SetShaderConstant(k + 0x5B, values, 1);
				}
				constantsSet = TRUE;
			}
			vertex->SetShaderConstant(1, diffuse, 1);
			vertex->SetShaderConstant(2, uv, 2);
			if (pixel->SelectPixelShader() >= 0) {
				this->entryList->DrawEntryRange(this->secondMesh->entry, part->triangles, part->firstIndex);
				g_objectCount++;
				pixel->DeselectPixelShader();
			}
			if (mode == 0 && blend > 0) {
				g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			}
			vertex->ClearShaderHandle();
		}
		g_pMGameGLInterface->SetAddressMode(1, TRUE);
	}
	if (g_texIndexPerStage[1] != -1) {
		g_texIndexPerStage[1] = -1;
		g_pMGameGLInterface->setTextureByIndex(1, -1);
	}
	if (g_texIndexPerStage[2] != -1) {
		g_texIndexPerStage[2] = -1;
		g_pMGameGLInterface->setTextureByIndex(2, -1);
	}
	if (this->flags & 0x10) {
		this->DrawSecondBufferScaled(this, g_lpMusashi->secondTextureScaledShaders[this->shaderIndex]);
	}
}
// Address: 0x00041400
// Status: matching
// Slot 1: as Progress::Create for the kinds 1 and 2 (one buffer for the
// whole model), but the buffer's vertices get their pass and weight in
// CreateMesh and the other kinds are not handled.
void CWeightedProgress_MAYBE::Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes) {
	UINT nodeCount = 0;
	UINT modelCount = 0;
	this->CountNodes(nodes, &nodeCount, &modelCount);
	this->CollectTextures(nodes, nodeCount);
	source->CreateEntryList(modelCount, 0, &this->entryList);
	this->ReadDrawKind(nodes, nodeCount);
	if (this->drawKind == 1 || this->drawKind == 2) {
		this->secondMesh = new ProgressMesh;
		this->UnlinkLastSibling(nodes);
		nodeCount--;
		int index = 0;
		this->BuildTree(&nodes[nodeCount], &this->secondMesh, &index);
		if (this->drawKind == 1) {
			this->CreateMesh(gl, &nodes[nodeCount], this->secondMesh);
		}
	}
	this->matrixCount = nodeCount;
	if (nodeCount > 0 && !(this->flags & 4)) {
		this->meshes = new ProgressMesh[nodeCount];
		this->matrices = (ProgressMatrix *)AllocAligned16(nodeCount * sizeof(ProgressMatrix));
		ProgressMesh * cursor = this->meshes;
		int index = 0;
		this->BuildTree(nodes, &cursor, &index);
		cursor = this->meshes;
		for (UINT i = 0; i < nodeCount; i++) {
			cursor->entry = 0;
			cursor->colouredEntry = 0;
			cursor->partCount = 0;
			cursor->parts = NULL;
			cursor++;
		}
	}
}

// Address: 0x00041560
// Status: matching
// Slot 5: draws with specular lighting on, through DrawPartsByMaterial for kind 5.
void CWeightedProgress_MAYBE::Draw(Motion * anim, float frame) {
	if (this->entryList != NULL) {
		PushMatrix();
		this->Animate(anim, frame);
		LoadMatrix(this->matrices[0].m);
		if (IsMeshVisible(this->flags, this->secondMesh)) {
			DWORD specular = g_specularEnable;
			if (g_specularEnable != 1) {
				g_specularEnable = 1;
				g_pMGameGLInterface->setSpecularEnable(1);
			}
			if (this->drawMode == 5) {
				this->DrawPartsByMaterial(this->matrices);
			} else {
				this->DrawPartsWithMatrices(this->matrices);
			}
			if (g_specularEnable != specular) {
				g_specularEnable = specular;
				g_pMGameGLInterface->setSpecularEnable(specular);
			}
		}
		PopMatrix();
	}
}

// Address: 0x00041610
// Status: matching
// Slot 6: as slot 5 at the matrices of another Progress.
void CWeightedProgress_MAYBE::DrawAt(Progress * other) {
	if (this->entryList != NULL) {
		PushMatrix();
		LoadMatrix(other->matrices[0].m);
		if (IsMeshVisible(this->flags, this->secondMesh)) {
			DWORD specular = g_specularEnable;
			if (g_specularEnable != 1) {
				g_specularEnable = 1;
				g_pMGameGLInterface->setSpecularEnable(1);
			}
			if (this->drawMode == 5) {
				this->DrawPartsByMaterial(other->matrices);
			} else {
				this->DrawPartsWithMatrices(other->matrices);
			}
			if (g_specularEnable != specular) {
				g_specularEnable = specular;
				g_pMGameGLInterface->setSpecularEnable(specular);
			}
		}
		PopMatrix();
	}
}

// Address: 0x000416C0
// Status: matching
CLayeredProgress_MAYBE::CLayeredProgress_MAYBE() {
	this->flags |= 0x400;
	this->stage3Mode_MAYBE = 0;
	this->constantW1_MAYBE = 0;
	this->constantW0_MAYBE = 0;
	this->extraW_MAYBE = 0;
	this->extraY_MAYBE = 0;
	this->stage23Key = 0;
	this->drawMode = 5;
}

// Address: 0x00041700
// Status: matching
// Quality: stand-in (float constants written as DWORD bit patterns through casts)
// Draws every part of the model with the vertex shader of its pass and the
// pixel shader of the lighting (as CWeightedProgress_MAYBE::DrawPartsWithMatrices), with a third
// texture stage.
void CLayeredProgress_MAYBE::DrawPartsWithMatrices(ProgressMatrix * matrices, Progress * other) {
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_texIndexPerStage[2] != g_textureSlots.getTexIndex(this->stage23Key)) {
		g_texIndexPerStage[2] = g_textureSlots.getTexIndex(this->stage23Key);
		g_pMGameGLInterface->setTextureByIndex(2, g_textureSlots.getTexIndex(this->stage23Key));
	}
	if (this->stage3Mode_MAYBE == 1 && g_texIndexPerStage[3] != g_textureSlots.getTexIndex(this->stage23Key)) {
		g_texIndexPerStage[3] = g_textureSlots.getTexIndex(this->stage23Key);
		g_pMGameGLInterface->setTextureByIndex(3, g_textureSlots.getTexIndex(this->stage23Key));
	}
	CVertexShader ** row = g_lpMusashi->secondTextureShaders[this->shaderIndex];
	CVertexShader * vertex;
	CPixelShader * pixel;
	if (this->drawMode == 4) {
		vertex = row[4];
		if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
			g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
			g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
		}
		g_pMGameGLInterface->SetAddressMode(1, FALSE);
		pixel = g_lpMusashi->pixelShaders[0];
	} else {
		if (this->flags & 1) {
			vertex = row[8];
		} else {
			vertex = row[0];
		}
		pixel = g_lpMusashi->pixelShaders[1];
	}
	if (vertex->SelectShader() >= 0) {
		if (pixel->SelectPixelShader() >= 0) {
			D3DVECTOR4 extra;
			*(DWORD *)&extra.y = this->extraY_MAYBE;
			*(DWORD *)&extra.w = this->extraW_MAYBE;
			extra.x = 0.0f;
			extra.z = 0.0f;
			D3DVECTOR4 colour = this->stage1Colour;
			colour.w += this->stage1AlphaOffset;
			vertex->SetShaderConstant(0, &g_layeredMatrixConstants, 1);
			vertex->SetShaderConstant(2, &colour, 1);
			vertex->SetShaderConstant(4, &extra, 1);
			vertex->SetShaderConstant(6, NULL, 0x30);
			vertex->SetShaderConstant(7, NULL, 3);
			float values[8];
			*(DWORD *)&values[3] = this->constantW0_MAYBE;
			values[0] = 0.0f;
			values[1] = 0.0f;
			values[2] = 0.0f;
			values[4] = 0.0f;
			values[5] = 0.0f;
			values[6] = 0.0f;
			*(DWORD *)&values[7] = this->constantW1_MAYBE;
			pixel->SetPixelShaderConstant(0, values, 2);
			PushMatrix();
			for (UINT i = 0; i < this->matrixCount; i++) {
				LoadMatrix(matrices[i].m);
				vertex->SetShaderConstant(i * 4 + 11, NULL, 2);
			}
			PopMatrix();
			ProgressMeshPart * part = this->secondMesh->parts;
			for (UINT j = 0; j < this->secondMesh->partCount; j++) {
				DWORD material;
				g_pMGameGLInterface->GetMaterialPart(part->texture, 1, &material);
				float diffuse[4];
				diffuse[0] = (float)((material >> 16) & 0xFF) * (1.0f / 255.0f);
				diffuse[1] = (float)((material >> 8) & 0xFF) * (1.0f / 255.0f);
				diffuse[2] = (float)(material & 0xFF) * (1.0f / 255.0f);
				diffuse[3] = (float)(material >> 24) * (1.0f / 255.0f);
				if (this->alphaOverride >= 0.0f) {
					diffuse[3] = this->alphaOverride;
				}
				vertex->SetShaderConstant(1, diffuse, 1);
				if (g_texIndexPerStage[0] != this->GetPartTexture(part->partTextureIndex)) {
					g_texIndexPerStage[0] = this->GetPartTexture(part->partTextureIndex);
					g_pMGameGLInterface->setTextureByIndex(0, this->GetPartTexture(part->partTextureIndex));
				}
				this->entryList->DrawEntryRange(this->secondMesh->entry, part->triangles, part->firstIndex);
				g_objectCount++;
				part++;
			}
			pixel->DeselectPixelShader();
		}
		vertex->ClearShaderHandle();
	}
	if (this->drawMode == 4) {
		g_pMGameGLInterface->SetAddressMode(1, TRUE);
		if (g_texIndexPerStage[1] != -1) {
			g_texIndexPerStage[1] = -1;
			g_pMGameGLInterface->setTextureByIndex(1, -1);
		}
	}
	if (g_texIndexPerStage[2] != -1) {
		g_texIndexPerStage[2] = -1;
		g_pMGameGLInterface->setTextureByIndex(2, -1);
	}
	if (g_texIndexPerStage[3] != -1) {
		g_texIndexPerStage[3] = -1;
		g_pMGameGLInterface->setTextureByIndex(3, -1);
	}
	if (this->flags & 0x10) {
		this->DrawSecondBufferScaled(other, g_lpMusashi->secondTextureScaledShaders[this->shaderIndex]);
	}
}

// Address: 0x00041BF0
// Status: matching
// Quality: stand-in (the material words read as bytes through a cast, and float constants written as DWORD bit patterns)
// As CWeightedProgress_MAYBE::DrawPartsByMaterial with a third texture stage; the pixel shader
// constants are set for every part.
void CLayeredProgress_MAYBE::DrawPartsByMaterial(ProgressMatrix * matrices, Progress * other) {
	UINT i;
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_texIndexPerStage[2] != g_textureSlots.getTexIndex(this->stage23Key)) {
		g_texIndexPerStage[2] = g_textureSlots.getTexIndex(this->stage23Key);
		g_pMGameGLInterface->setTextureByIndex(2, g_textureSlots.getTexIndex(this->stage23Key));
	}
	if (this->stage3Mode_MAYBE == 1 && g_texIndexPerStage[3] != g_textureSlots.getTexIndex(this->stage23Key)) {
		g_texIndexPerStage[3] = g_textureSlots.getTexIndex(this->stage23Key);
		g_pMGameGLInterface->setTextureByIndex(3, g_textureSlots.getTexIndex(this->stage23Key));
	}
	BOOL constantsSet = FALSE;
	ProgressMeshPart * part = this->secondMesh->parts;
	CVertexShader ** row = g_lpMusashi->secondTextureShaders[this->shaderIndex];
	for (i = 0; i < this->secondMesh->partCount; i++, part++) {
		DWORD material[5];
		g_pMGameGLInterface->GetMaterialPart(part->texture, 0x20, material);
		UINT bits = ((BYTE *)material)[6];
		UINT mode = bits & 0xF;
		UINT blend = bits >> 4 & 0xF;
		float uv[8] = {
			(float)((material[1] >> 8) & 0xF) * (1.0f / 16.0f),
			(float)((material[1] >> 12) & 0xF) * (1.0f / 16.0f),
			(float)(material[1] & 0xF) * (1.0f / 16.0f),
			(float)((material[1] >> 4) & 0xF) * (1.0f / 16.0f),
		};
		float diffuse[4];
		diffuse[0] = (float)((material[0] >> 16) & 0xFF) * (1.0f / 255.0f);
		diffuse[1] = (float)((material[0] >> 8) & 0xFF) * (1.0f / 255.0f);
		diffuse[2] = (float)(material[0] & 0xFF) * (1.0f / 255.0f);
		diffuse[3] = (float)(material[0] >> 24) * (1.0f / 255.0f);
		if (this->alphaOverride >= 0.0f) {
			diffuse[3] = this->alphaOverride;
		}
		if (g_texIndexPerStage[0] != this->GetPartTexture(part->partTextureIndex)) {
			g_texIndexPerStage[0] = this->GetPartTexture(part->partTextureIndex);
			g_pMGameGLInterface->setTextureByIndex(0, this->GetPartTexture(part->partTextureIndex));
		}
		CVertexShader * vertex;
		CPixelShader * pixel;
		material[1] &= 0xFFFFFF;
		if (material[1] == 0xFFFFFF || material[1] == 0xFF0000) {
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			vertex = row[8];
			pixel = g_lpMusashi->pixelShaders[5];
		} else {
			switch (mode & 7) {
			case 7: {
				UINT period = g_materialAnimPeriods[blend];
				UINT frame = g_lpActMan->m_dwAnimStep_MAYBE % (((material[1] & 0xFF) + 1) * period) / period;
				float step = (float)((material[1] >> 8) & 0xFF) * (1.0f / 256.0f);
				uv[3] = 1.0f;
				uv[0] = 1.0f;
				uv[2] = 0.0f;
				uv[1] = 0.0f;
				if (mode == 7) {
					uv[4] = (float)frame * step;
					uv[5] = 0.0f;
				} else {
					uv[4] = 0.0f;
					uv[5] = (float)frame * step;
				}
				vertex = row[7];
				pixel = g_lpMusashi->pixelShaders[1];
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				break;
			}
			case 4:
				uv[3] += this->stage1AlphaOffset;
				g_pMGameGLInterface->SetAddressMode(1, FALSE);
			case 1:
			case 2:
			case 3:
				mode &= 7;
				if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
					g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
					g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
				}
				vertex = row[mode];
				pixel = g_lpMusashi->pixelShaders[g_layeredPixelByBlend[blend]];
				break;
			case 5:
				mode = 5;
				if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
					g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
					g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
				}
				vertex = row[5];
				vertex->SetShaderConstant(3, NULL, 0x40);
				pixel = g_lpMusashi->pixelShaders[g_layeredPixelByBlend[blend]];
				break;
			case 6: {
				D3DVECTOR4 axes[2];
				vProd((D3DVECTOR *)&axes[0], (D3DVECTOR *)&g_lpMusashi->billboardAxisA_MAYBE, uv[0]);
				vProd((D3DVECTOR *)&axes[1], (D3DVECTOR *)&g_lpMusashi->billboardAxisB_MAYBE, uv[2]);
				axes[0].w = uv[1];
				axes[1].w = uv[3];
				uv[0] = axes[0].x;
				uv[1] = axes[1].x;
				uv[2] = axes[0].y;
				uv[3] = axes[1].y;
				uv[4] = axes[0].z;
				uv[5] = axes[1].z;
				uv[6] = axes[0].w;
				uv[7] = axes[1].w;
				vertex = row[6];
				pixel = g_lpMusashi->pixelShaders[g_layeredPixelByBlend[blend]];
				g_pMGameGLInterface->SetAddressMode(1, FALSE);
				if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
					g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
					g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
				}
				mode = 6;
				break;
			}
			case 0:
				mode = 0;
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				if (blend > 0) {
					g_pMGameGLInterface->SetBlendFunc(g_materialBlendFactors[blend][0], g_materialBlendFactors[blend][1]);
					if ((blend == 2 || blend == 5) && g_fogEnable != FALSE) {
						g_fogEnable = FALSE;
						g_pMGameGLInterface->setFogEnable(FALSE);
					}
				}
				vertex = row[0];
				pixel = g_lpMusashi->pixelShaders[1];
				break;
			}
		}
		if (vertex->SelectShader() >= 0) {
			if (!constantsSet) {
				D3DVECTOR4 extra;
				extra.x = 0.0f;
				*(DWORD *)&extra.y = this->extraY_MAYBE;
				extra.z = 0.0f;
				*(DWORD *)&extra.w = this->extraW_MAYBE;
				vertex->SetShaderConstant(0, &g_layeredMaterialConstants, 1);
				vertex->SetShaderConstant(4, &extra, 1);
				vertex->SetShaderConstant(6, NULL, 0x30);
				vertex->SetShaderConstant(7, NULL, 3);
				PushMatrix();
				for (UINT j = 0; j < this->matrixCount; j++) {
					LoadMatrix(matrices[j].m);
					vertex->SetShaderConstant(j * 4 + 11, NULL, 2);
				}
				PopMatrix();
				constantsSet = TRUE;
			}
			vertex->SetShaderConstant(1, diffuse, 1);
			vertex->SetShaderConstant(2, uv, 2);
			if (pixel->SelectPixelShader() >= 0) {
				float values[8];
				*(DWORD *)&values[3] = this->constantW0_MAYBE;
				values[0] = 0.0f;
				values[1] = 0.0f;
				values[2] = 0.0f;
				values[4] = 0.0f;
				values[5] = 0.0f;
				values[6] = 0.0f;
				*(DWORD *)&values[7] = this->constantW1_MAYBE;
				pixel->SetPixelShaderConstant(0, values, 2);
				this->entryList->DrawEntryRange(this->secondMesh->entry, part->triangles, part->firstIndex);
				g_objectCount++;
				pixel->DeselectPixelShader();
			}
			if (mode == 0 && blend > 0) {
				g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			}
			vertex->ClearShaderHandle();
		}
		g_pMGameGLInterface->SetAddressMode(1, TRUE);
	}
	if (g_texIndexPerStage[1] != -1) {
		g_texIndexPerStage[1] = -1;
		g_pMGameGLInterface->setTextureByIndex(1, -1);
	}
	if (g_texIndexPerStage[2] != -1) {
		g_texIndexPerStage[2] = -1;
		g_pMGameGLInterface->setTextureByIndex(2, -1);
	}
	if (g_texIndexPerStage[3] != -1) {
		g_texIndexPerStage[3] = -1;
		g_pMGameGLInterface->setTextureByIndex(3, -1);
	}
	if (this->flags & 0x10) {
		this->DrawSecondBufferScaled(other, g_lpMusashi->secondTextureScaledShaders[this->shaderIndex]);
	}
}

// Address: 0x000425C0
// Status: matching
// Symbol: ??1CWeightedProgress_MAYBE@@UAE@XZ
// Implicit destructor of the Progress subclasses (a jump to ~Progress), shared by them.

extern DWORD g_weightedLayouts[4];
