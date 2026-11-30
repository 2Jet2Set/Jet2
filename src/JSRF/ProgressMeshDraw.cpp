/* JSRF Decompilation: JSRF/ProgressMeshDraw.cpp
Object 0x0005BCE0-0x0005D3AF (provisional name; the object may extend past
this range, see below): the mesh drawing functions of Progress
(CLensFlare), the table g_meshDrawFuncs of them that Progress::DrawMeshes
and DrawMeshesAt call through (one per drawing kind), and IsMeshVisible, the
frustum test of a mesh that those and the Progress draw functions share.
Functions 0x0005BD80 and 0x0005BE50 draw a mesh plainly, 0x0005BF00 through
the device with texture stage passes, 0x0005C840 per part with part spheres,
0x0005C990 and 0x0005CB90 through vertex shader contexts of CMusashi (the
latter is Progress::DrawMode5 for one mesh).

Object edges: the start follows CMission's last function (0x0005BC20, ends
0x0005BCD6) with nothing between; IsMeshVisible is called from Progress code
at lower addresses (0x41560-0x49E99), so it is not in their object. The
range ends with DrawMesh6's jump table (0x0005D390-0x0005D3AF). From
0x0005D3B0 the code is a different system, short-vector keyframe
interpolation (BlendAngles, 0x0005d6f0, 0x0005d900 ...) and shared helpers
(0x0005E030 addModOrClamp, 0x0005E790, 0x0005E7B0, 0x0005EAF0, 0x0005EC20)
called from everywhere; no EH block or forward call separates the two, so the
unit may still be one object with them.

g_meshDrawFuncs is the only data of this range found. The render state flags that
follow it in .data (g_lighting at 0x001FA1CC, g_alphaBlendEnabled) are defined here;
their owner is not proven, nor that of the .bss (g_objectCount ... g_texIndex at
0x00251D40) or of the data before the table, 0x001FA068-0x001FA1AF. MUSASHI's light at 0x00264CA0 is also called g_lighting; the types tell the two apart.
*/

#include "EffectView.hpp"
#include "ProgressMeshDraw.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "../MUSASHI/CVertexBuffer.hpp"
#include "CMusashi.hpp"
#include "CTextureSlots.hpp"


float __fastcall vNorm(D3DVECTOR * v);

void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);
extern const DWORD g_materialTextureOps[]; // texture stage 1 operations by material blend
extern const DWORD g_materialBlendFactors[][2]; // blend factors by material blend
extern const DWORD g_materialAnimPeriods[]; // animation frame lengths by material blend
extern BOOL g_fogEnable;

extern UINT g_objectCount;
extern BOOL g_lighting;
extern int  g_texIndexPerStage[4];
extern DWORD g_textureOps[4];

// Address: 0x0005BCE0
// Status: matching
// Frustum test of the bounding sphere of mesh: its centre transformed by the
// mesh matrix, its radius scaled by the same matrix when flags has 0x80. True
// when flags has no 0x08 (no test) or the sphere is visible.
BOOL IsMeshVisible(DWORD flags, ProgressMesh * mesh) {
	if (flags & 0x08) {
		D3DVECTOR4 sphere;
		sphere.w = mesh->sphere.w;
		PushMatrix();
		SetTranslateTransformedCoord(mesh->nodeMatrix.m);
		TransformVertex(&sphere.x, &mesh->sphere.x);
		if (flags & 0x80) {
			D3DVECTOR radius;
			radius.x = 0.0f;
			radius.y = 0.0f;
			radius.z = sphere.w;
			TransformNormal(&radius.x, &radius.x);
			sphere.w = vNorm(&radius);
		}
		PopMatrix();
		if (!g_pMGameGLInterface->SphereVisibility(&sphere)) {
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x0005BD80
// Status: matching
// Mesh function 1: each part with its texture and, when it has one, its material.
void DrawMesh1(Progress * progress, ProgressMesh * mesh) {
	if (IsMeshVisible(progress->flags, mesh)) {
		ProgressMeshPart * part = mesh->parts;
		for (UINT i = 0; i < mesh->partCount; i++) {
			g_objectCount++;
			if (g_texIndexPerStage[0] != progress->GetPartTexture(part->partTextureIndex)) {
				g_texIndexPerStage[0] = progress->GetPartTexture(part->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, progress->GetPartTexture(part->partTextureIndex));
			}
			if (part->texture != -1) {
				g_pMGameGLInterface->setMaterial(part->texture);
			}
			progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
			part++;
		}
	}
}

// Address: 0x0005BE50
// Status: matching
// Mesh function 0: as DrawMesh1 without the material.
void DrawMesh0(Progress * progress, ProgressMesh * mesh) {
	if (IsMeshVisible(progress->flags, mesh)) {
		ProgressMeshPart * part = mesh->parts;
		for (UINT i = 0; i < mesh->partCount; i++) {
			g_objectCount++;
			if (g_texIndexPerStage[0] != progress->GetPartTexture(part->partTextureIndex)) {
				g_texIndexPerStage[0] = progress->GetPartTexture(part->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, progress->GetPartTexture(part->partTextureIndex));
			}
			progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
			part++;
		}
	}
}

// The object at CMusashi + 0x598 (COM style): only the slot used here is named

// Address: 0x0005BF00
// Status: matching
// Mesh function 3: as DrawMesh6 through the device of the Progress (slots
// 0x30, 0x38, 0x34 and 0x58) instead of vertex shader contexts. A material
// of 0xFFFFFF or 0xFF0000 is drawn plainly (lit when Progress::flags has
// 1). Otherwise the low nibble of byte 6 selects the pass (0 blended, 1-3 and 5
// a texture stage combiner, 4 and 6 with stage 1 disabled around the pass, 7
// an animated texture matrix) and the high nibble the blend and texture
// operation tables; a mode of 8 or more combines in stage 0 and leaves
// stage 1 empty.
void DrawMesh3(Progress * progress, ProgressMesh * mesh) {
	BOOL fogEnable = g_fogEnable;
	BOOL texCoordsChanged = FALSE;
	if (IsMeshVisible(progress->flags, mesh)) {
		ProgressMeshPart * part = mesh->parts;
		for (UINT i = 0; i < mesh->partCount; i++, part++) {
			DWORD material[5];
			g_pMGameGLInterface->GetMaterialPart(part->texture, 0x20, material);
			UINT bits = ((BYTE *)material)[6];
			UINT mode = bits & 0xF;
			UINT blend = bits >> 4 & 0xF;
			float params[4];
			params[0] = (float)((material[1] >> 8) & 0xF) * (1.0f / 16.0f);
			params[1] = (float)((material[1] >> 12) & 0xF) * (1.0f / 16.0f);
			params[2] = (float)(material[1] & 0xF) * (1.0f / 16.0f);
			params[3] = (float)((material[1] >> 4) & 0xF) * (1.0f / 16.0f);
			if (g_texIndexPerStage[0] != progress->GetPartTexture(part->partTextureIndex)) {
				g_texIndexPerStage[0] = progress->GetPartTexture(part->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, progress->GetPartTexture(part->partTextureIndex));
			}
			material[1] &= 0xFFFFFF;
			if (material[1] == 0xFFFFFF || material[1] == 0xFF0000) {
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				if (progress->flags & 1) {
					if (g_lighting != TRUE) {
						g_lighting = TRUE;
						g_pMGameGLInterface->setLighting(TRUE);
					}
					g_pMGameGLInterface->setMaterial(part->texture);
				}
				progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
				if (g_lighting != FALSE) {
					g_lighting = FALSE;
					g_pMGameGLInterface->setLighting(FALSE);
				}
			} else {
				switch (mode & 7) {
				case 7: {
					UINT period = g_materialAnimPeriods[blend];
					UINT frame = g_lpActMan->m_dwAnimStep_MAYBE % (((material[1] & 0xFF) + 1) * period) / period;
					float step = (float)((material[1] >> 8) & 0xFF) * (1.0f / 256.0f);
					float matrix[6] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
					if (g_texIndexPerStage[1] != -1) {
						g_texIndexPerStage[1] = -1;
						g_pMGameGLInterface->setTextureByIndex(1, -1);
					}
					texCoordsChanged = TRUE;
					if (mode == 7) {
						matrix[2] = (float)frame * step;
					} else {
						matrix[5] = (float)frame * step;
					}
					progress->entryList->SetTextureTransformKind(0, 7);
					progress->entryList->SetTextureTransform(0, matrix);
					progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
					progress->entryList->ResetTextureTransform(0);
					break;
				}
				case 4: {
					UINT stage = 1;
					if (mode >= 8) {
						if (g_textureOps[0] != g_materialTextureOps[blend]) {
							g_textureOps[0] = g_materialTextureOps[blend];
							g_pMGameGLInterface->setTextureOps(0, g_materialTextureOps[blend]);
						}
						if (g_texIndexPerStage[1] != -1) {
							g_texIndexPerStage[1] = -1;
							g_pMGameGLInterface->setTextureByIndex(1, -1);
						}
						stage = 0;
					} else {
						if (g_textureOps[1] != g_materialTextureOps[blend]) {
							g_textureOps[1] = g_materialTextureOps[blend];
							g_pMGameGLInterface->setTextureOps(1, g_materialTextureOps[blend]);
						}
						if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(progress->stage1Key)) {
							g_texIndexPerStage[1] = g_textureSlots.getTexIndex(progress->stage1Key);
							g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(progress->stage1Key));
						}
					}
					params[3] += progress->stage1AlphaOffset;
					g_pMGameGLInterface->SetAddressMode(stage, FALSE);
					progress->entryList->SetTextureTransformKind(stage, 4);
					progress->entryList->SetTextureTransform(stage, params);
					progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
					progress->entryList->ResetTextureTransform(stage);
					g_pMGameGLInterface->SetAddressMode(stage, TRUE);
					if (g_textureOps[0] != 2) {
						g_textureOps[0] = 2;
						g_pMGameGLInterface->setTextureOps(0, 2);
					}
					break;
				}
				case 1:
				case 2:
				case 3:
				case 5: {
					UINT stage = 1;
					if (mode >= 8) {
						mode &= 7;
						if (g_textureOps[0] != g_materialTextureOps[blend]) {
							g_textureOps[0] = g_materialTextureOps[blend];
							g_pMGameGLInterface->setTextureOps(0, g_materialTextureOps[blend]);
						}
						if (g_texIndexPerStage[1] != -1) {
							g_texIndexPerStage[1] = -1;
							g_pMGameGLInterface->setTextureByIndex(1, -1);
						}
						stage = 0;
					} else {
						if (g_textureOps[1] != g_materialTextureOps[blend]) {
							g_textureOps[1] = g_materialTextureOps[blend];
							g_pMGameGLInterface->setTextureOps(1, g_materialTextureOps[blend]);
						}
						if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(progress->stage1Key)) {
							g_texIndexPerStage[1] = g_textureSlots.getTexIndex(progress->stage1Key);
							g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(progress->stage1Key));
						}
					}
					progress->entryList->SetTextureTransformKind(stage, g_materialTextureOps[7 + mode]);
					progress->entryList->SetTextureTransform(stage, params);
					progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
					progress->entryList->ResetTextureTransform(stage);
					if (g_textureOps[0] != 2) {
						g_textureOps[0] = 2;
						g_pMGameGLInterface->setTextureOps(0, 2);
					}
					break;
				}
				case 6: {
					UINT stage = 1;
					if (mode >= 8) {
						if (g_textureOps[0] != g_materialTextureOps[blend]) {
							g_textureOps[0] = g_materialTextureOps[blend];
							g_pMGameGLInterface->setTextureOps(0, g_materialTextureOps[blend]);
						}
						if (g_texIndexPerStage[1] != -1) {
							g_texIndexPerStage[1] = -1;
							g_pMGameGLInterface->setTextureByIndex(1, -1);
						}
						stage = 0;
					} else {
						if (g_textureOps[1] != g_materialTextureOps[blend]) {
							g_textureOps[1] = g_materialTextureOps[blend];
							g_pMGameGLInterface->setTextureOps(1, g_materialTextureOps[blend]);
						}
						if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(progress->stage1Key)) {
							g_texIndexPerStage[1] = g_textureSlots.getTexIndex(progress->stage1Key);
							g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(progress->stage1Key));
						}
					}
					D3DVECTOR4 axes[2];
					vProd((D3DVECTOR *)&axes[0], (D3DVECTOR *)&g_lpMusashi->billboardAxisA_MAYBE, params[0]);
					vProd((D3DVECTOR *)&axes[1], (D3DVECTOR *)&g_lpMusashi->billboardAxisB_MAYBE, params[2]);
					axes[0].w = params[1];
					axes[1].w = params[3];
					progress->entryList->SetTextureTransformKind(stage, 6);
					progress->entryList->SetTextureTransform(stage, (float *)axes);
					g_pMGameGLInterface->SetAddressMode(stage, FALSE);
					progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
					progress->entryList->ResetTextureTransform(stage);
					g_pMGameGLInterface->SetAddressMode(stage, TRUE);
					if (g_textureOps[0] != 2) {
						g_textureOps[0] = 2;
						g_pMGameGLInterface->setTextureOps(0, 2);
					}
					break;
				}
				case 0:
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
					progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
					if (blend > 0) {
						g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
						if ((blend == 2 || blend == 5) && g_fogEnable != fogEnable) {
							g_fogEnable = fogEnable;
							g_pMGameGLInterface->setFogEnable(fogEnable);
						}
					}
					break;
				}
			}
			g_objectCount++;
		}
		if (texCoordsChanged) {
			g_pMGameGLInterface->setTexCoordIndex(0, 0);
			CVertexBuffer * end = g_lpMusashi->buffer;
			end->DrawBufferPoints();
		}
	}
}

// Address: 0x0005C840
// Status: matching
// Mesh function 4: draws the parts of a mesh whose sphere is visible, and
// those of its parts that have a sphere of their own (part->partSphere, four
// floats), each tested after the mesh matrix is set. The sphere of the mesh
// is tested first, unconditionally, with the matrix current on entry.
void DrawMesh4(Progress * progress, ProgressMesh * mesh) {
	D3DVECTOR4 sphere;
	sphere.x = mesh->sphere.x;
	sphere.y = mesh->sphere.y;
	sphere.z = mesh->sphere.z;
	sphere.w = mesh->sphere.w;
	TransformVertex(&sphere.x, &sphere.x);
	if (!g_pMGameGLInterface->SphereVisibility(&sphere)) {
		return;
	}
	ProgressMeshPart * part = mesh->parts;
	PushMatrix();
	SetTranslateTransformedCoord(mesh->nodeMatrix.m);
	for (UINT i = 0; i < mesh->partCount; i++, part++) {
		BOOL visible = TRUE;
		if (part->partSphere != NULL) {
			float * source = (float *)part->partSphere;
			float centre[4];
			centre[0] = source[0];
			centre[1] = source[1];
			centre[2] = source[2];
			centre[3] = source[3];
			TransformVertex(centre, centre);
			visible = g_pMGameGLInterface->SphereVisibility((D3DVECTOR4 *)centre);
		}
		if (visible) {
			g_objectCount++;
			if (g_texIndexPerStage[0] != progress->GetPartTexture(part->partTextureIndex)) {
				g_texIndexPerStage[0] = progress->GetPartTexture(part->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, progress->GetPartTexture(part->partTextureIndex));
			}
			progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
		}
	}
	PopMatrix();
}

// Address: 0x0005C990
// Status: matching
// Mesh function 5: through the vertex shader context at CMusashi 0x520, with
// the matrix constants set once and each part's diffuse colour from its
// material (white when it has none), the alpha replaced by Progress::alphaOverride
// when that is not negative.
void DrawMesh5(Progress * progress, ProgressMesh * mesh) {
	if (IsMeshVisible(progress->flags, mesh)) {
		CVertexShader * context = g_lpMusashi->plainShaders_MAYBE[0];
		ProgressMeshPart * part = mesh->parts;
		context->SetShaderConstant(0xB, NULL, 2);
		for (UINT i = 0; i < mesh->partCount; i++) {
			g_objectCount++;
			if (g_texIndexPerStage[0] != progress->GetPartTexture(part->partTextureIndex)) {
				g_texIndexPerStage[0] = progress->GetPartTexture(part->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, progress->GetPartTexture(part->partTextureIndex));
			}
			if (part->texture != -1) {
				DWORD material;
				float diffuse[4];
				g_pMGameGLInterface->GetMaterialPart(part->texture, 1, &material);
				diffuse[0] = (float)((material >> 16) & 0xFF) * (1.0f / 255.0f);
				diffuse[1] = (float)((material >> 8) & 0xFF) * (1.0f / 255.0f);
				diffuse[2] = (float)(material & 0xFF) * (1.0f / 255.0f);
				diffuse[3] = (float)(material >> 24) * (1.0f / 255.0f);
				if (progress->alphaOverride >= 0.0f) {
					diffuse[3] = progress->alphaOverride;
				}
				context->SetShaderConstant(1, diffuse, 1);
			} else {
				float white[4];
				white[0] = 1.0f;
				white[1] = 1.0f;
				white[2] = 1.0f;
				white[3] = 1.0f;
				context->SetShaderConstant(1, white, 1);
			}
			progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
			part++;
		}
	}
}

// Address: 0x0005CB90
// Status: matching
// Mesh function 6: as Progress::DrawMode5 (draw table 5) for one mesh: each
// part through a vertex shader context picked by its material (CMGameGL slot
// 0x1BC) from the nine contexts at CMusashi 0x520, the low nibble of byte 6
// selecting the pass (0 blended, 1-4 and 5 with texture stage 1, 6 projected
// through the CMusashi vectors 0x578 and 0x588, 7 animated) and the high nibble
// the blend and texture operation tables. The matrix constants are set once,
// through the first context that begins.
void DrawMesh6(Progress * progress, ProgressMesh * mesh) {
	if (IsMeshVisible(progress->flags, mesh)) {
		BOOL fogEnable = g_fogEnable;
		CVertexShader ** contexts = g_lpMusashi->plainShaders_MAYBE;
		ProgressMeshPart * part = mesh->parts;
		BOOL constantsSet = FALSE;
		for (UINT i = 0; i < mesh->partCount; i++, part++) {
			DWORD material[5];
			g_pMGameGLInterface->GetMaterialPart(part->texture, 0x20, material);
			BOOL stage1 = FALSE;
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
			if (progress->alphaOverride >= 0.0f) {
				diffuse[3] = progress->alphaOverride;
			}
			if (g_texIndexPerStage[0] != progress->GetPartTexture(part->partTextureIndex)) {
				g_texIndexPerStage[0] = progress->GetPartTexture(part->partTextureIndex);
				g_pMGameGLInterface->setTextureByIndex(0, progress->GetPartTexture(part->partTextureIndex));
			}
			CVertexShader * context;
			material[1] &= 0xFFFFFF;
			if (material[1] == 0xFFFFFF || material[1] == 0xFF0000) {
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				context = contexts[8];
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
					context = contexts[7];
					if (g_texIndexPerStage[1] != -1) {
						g_texIndexPerStage[1] = -1;
						g_pMGameGLInterface->setTextureByIndex(1, -1);
					}
					break;
				}
				case 4:
					uv[3] += progress->stage1AlphaOffset;
					g_pMGameGLInterface->SetAddressMode(1, FALSE);
					stage1 = TRUE;
				case 1:
				case 2:
				case 3:
					mode &= 7;
					if (g_textureOps[1] != g_materialTextureOps[blend]) {
						g_textureOps[1] = g_materialTextureOps[blend];
						g_pMGameGLInterface->setTextureOps(1, g_materialTextureOps[blend]);
					}
					if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(progress->stage1Key)) {
						g_texIndexPerStage[1] = g_textureSlots.getTexIndex(progress->stage1Key);
						g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(progress->stage1Key));
					}
					context = contexts[mode];
					break;
				case 5:
					mode = 5;
					if (g_textureOps[1] != g_materialTextureOps[blend]) {
						g_textureOps[1] = g_materialTextureOps[blend];
						g_pMGameGLInterface->setTextureOps(1, g_materialTextureOps[blend]);
					}
					if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(progress->stage1Key)) {
						g_texIndexPerStage[1] = g_textureSlots.getTexIndex(progress->stage1Key);
						g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(progress->stage1Key));
					}
					context = contexts[5];
					context->SetShaderConstant(3, NULL, 0x40);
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
					context = contexts[6];
					g_pMGameGLInterface->SetAddressMode(1, FALSE);
					stage1 = TRUE;
					if (g_textureOps[1] != g_materialTextureOps[blend]) {
						g_textureOps[1] = g_materialTextureOps[blend];
						g_pMGameGLInterface->setTextureOps(1, g_materialTextureOps[blend]);
					}
					if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(progress->stage1Key)) {
						g_texIndexPerStage[1] = g_textureSlots.getTexIndex(progress->stage1Key);
						g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(progress->stage1Key));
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
					context = contexts[0];
					break;
				}
			}
			if (context->SelectShader() >= 0) {
				if (!constantsSet) {
					float constants[4];
					constants[0] = 1024.0f;
					constants[1] = 1.0f;
					constants[2] = 0.0f;
					constants[3] = 0.5f;
					context->SetShaderConstant(0, constants, 1);
					context->SetShaderConstant(6, NULL, 0x30);
					context->SetShaderConstant(7, NULL, 3);
					context->SetShaderConstant(0xB, NULL, 2);
					constantsSet = TRUE;
				}
				context->SetShaderConstant(1, diffuse, 1);
				context->SetShaderConstant(2, uv, 2);
				progress->entryList->DrawEntryRange(mesh->entry, part->triangles, part->firstIndex);
				g_objectCount++;
				if (mode == 0 && blend > 0) {
					g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
					if ((blend == 2 || blend == 5) && g_fogEnable != fogEnable) {
						g_fogEnable = fogEnable;
						g_pMGameGLInterface->setFogEnable(fogEnable);
					}
				}
				context->ClearShaderHandle();
			}
			if (stage1) {
				g_pMGameGLInterface->SetAddressMode(1, TRUE);
			}
		}
	}
}

// Mesh function 2: does nothing (the linker folds it into 0x00011C90, the
// shared empty function, so the table entry points there).
static void NoMeshFunction(Progress * progress, ProgressMesh * mesh) {
}

// The texture stage operations, blend factors and frame lengths of each material blend, read by the
// drawing code of several objects.
// Address: 0x001CAEC0
const DWORD g_materialTextureOps[14] = { 1, 1, 3, 5, 2, 4, 6, 0, 1, 2, 3, 4, 5, 6 };

// Address: 0x001CAEF8
const DWORD g_materialBlendFactors[7][2] = { { 0x302, 0x303 }, { 0x300, 0 }, { 0x300, 1 }, { 0x300, 0x306 }, { 0x302, 0x303 }, { 0x302, 1 }, { 0x302, 0x304 } };

// Address: 0x001CAF30
const DWORD g_materialAnimPeriods[16] = { 1, 2, 4, 8, 0xf, 0x1e, 0x3c, 0x5a, 0x78, 0xb4, 0xd2, 0xf0, 0x258, 0xe10, 0x8ca0, 0x34bc0 };

// Address: 0x001FA1B0
// Mesh functions of Progress by drawing kind, called by Progress::DrawMeshes
// and DrawMeshesAt (0 plain textures, 1 with materials, 2 none, 3 through the
// device with texture stage passes, 4 with part spheres, 5 and 6 through
// vertex shader contexts).
void (* g_meshDrawFuncs[7])(Progress * progress, ProgressMesh * mesh) = {
	DrawMesh0,
	DrawMesh1,
	NoMeshFunction,
	DrawMesh3,
	DrawMesh4,
	DrawMesh5,
	DrawMesh6,
};


// Address: 0x001FA1CC
BOOL g_lighting = 1;

// Address: 0x001FA1D0
BOOL g_alphaBlendEnabled = 1;
