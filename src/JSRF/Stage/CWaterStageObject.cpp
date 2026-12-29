/* CWaterStageObject, a bobbing stage object with a mark under it, and CReflectionCamera, which renders the mark's texture */

#include "CWaterStageObject.hpp"
#include "../CMusashi.hpp"
#include "CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00257C84
static float g_bobOffset = 0;
// Address: 0x00257C88
static int g_bobAngle = 0;
// Address: 0x00257C8C
static float g_bumpEnvMatrix[4] = { 0 };
// Address: 0x00257C9C
static UINT g_bumpEnvFlags = 0;

// Address: 0x00257CA0
// The record the constructor last copied from the stage object file, and the indices that select it
static WaterRecord g_waterRecord = { 0 };
// Address: 0x00257CD4
static UINT g_waterRecordEntry = 0;
// Address: 0x00257CD8
static UINT g_waterFileIndex = 0;
// Address: 0x00257CDC
static UINT g_waterFile = 0;

// Vertex of the mark (0x18 bytes)
struct ReflectionVertex {
	float x, y, z;
	DWORD color;
	float u, v;
};

// Address: 0x000BEA80
// Copies the placement and its record, and makes the model and its collision object. Records of kind 1 also get up to
// six collider boxes. Records with a mark get a CReflectionCamera and a vertex buffer. Deletes itself if there is no model.
CWaterStageObject::CWaterStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->placement = *placement;
	this->placementPtr = &this->placement;
	this->position.x = this->placementPtr->position.x;
	this->position.y = this->placementPtr->position.y;
	this->position.z = this->placementPtr->position.z;
	this->angles[0] = this->placementPtr->angles[0];
	this->angles[1] = this->placementPtr->angles[1];
	this->angles[2] = this->placementPtr->angles[2];
	this->scale[0] = this->placementPtr->scale[0];
	this->scale[1] = this->placementPtr->scale[1];
	this->scale[2] = this->placementPtr->scale[2];
	this->textureTransform[0] = 1.0f;
	this->textureTransform[4] = 1.0f;
	this->textureTransform[1] = 0.0f;
	this->textureTransform[2] = 0.0f;
	this->textureTransform[3] = 0.0f;
	this->phase = 0.0f;
	for (int i = 0; i < 6; i++) {
		this->boxes[i].parts = NULL;
	}
	g_waterFile = this->placementPtr->id >> 10;
	if (g_waterFile < 5) {
		g_waterFileIndex = g_waterFile + 1;
	} else {
		g_waterFileIndex = 0;
	}
	g_waterRecordEntry = this->placementPtr->id - (g_waterFile << 10);
	this->recordTable = FileGet(eFILETYPE_STAGEOBJ, g_waterFileIndex, 5, 0xF);
	g_waterRecord = ((WaterRecord *)this->recordTable)[g_waterRecordEntry];
	this->bumpScaleX = g_waterRecord.tuning[0];
	this->bumpScaleY = g_waterRecord.tuning[1];
	this->phaseStep = g_waterRecord.tuning[2];
	this->bobAmplitude = g_waterRecord.tuning[3];
	this->reflectionHeight = g_waterRecord.tuning[4];
	this->hasReflection = g_waterRecord.kind;
	this->collisionTree = NULL;
	this->model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, g_waterFileIndex, 2, g_waterRecord.modelKey);
	if (this->model != NULL) {
		this->entryList = this->model->entryList;
		this->mesh = this->model->meshes;
		this->modelTextureKeys = this->model->partTextures;
		memcpy(this->textureKeys, this->modelTextureKeys, sizeof(this->textureKeys));
		this->stage1Key = this->textureKeys[1];
		this->stage0Key = this->textureKeys[2];
		this->collisionTree = NULL;
		if (g_waterRecord.collisionKey != -1) {
			this->collisionTree = (CollisionTreeNode *)FileGet(eFILETYPE_STAGEOBJ, g_waterFileIndex, 4, g_waterRecord.collisionKey);
			if (this->collisionTree != NULL) {
				this->collisionObject = g_collisionManager.MakeObject(this->collisionTree, -1);
				this->collisionEntry.collision = this->collisionObject;
			}
			if (g_waterRecord.collisionKey != -1 && this->collisionTree != NULL) {
				PushIdentityMatrix();
				TranslateCoord(&this->position.x);
				RotateCoord(this->angles, 0);
				g_collisionManager.PoseObject(this->collisionObject);
				g_collisionManager.PoseObject(this->collisionObject);
				PopMatrix();
				g_collisionManager.registerObjectCollisions(&this->collisionEntry);
			}
		}
		D3DVECTOR origin;
		origin.x = this->model->meshes->sphere.x;
		origin.y = this->model->meshes->sphere.y;
		origin.z = this->model->meshes->sphere.z;
		PushIdentityMatrix();
		TranslateCoord(&origin.x);
		TranslateCoord(&this->position.x);
		RotateCoord(this->angles, 0);
		TransformVertex(&origin.x, &origin.x);
		this->regionHandle = g_stageRegions.FindRegion(&origin, this->regionHandle);
		PopMatrix();
		if (this->hasReflection != 0) {
			this->reflectionTexture = g_textureSlots.CreateRenderTargetKey(0x100);
			new CReflectionCamera(this, (eACTID)-1, (eACTFLAG)0x400001);
			ReflectionVertex vertices[4] = {
				{ -25.0f, 0.0f, -25.0f, 0x80FFFFFF, 0.0f, 0.0f },
				{ -25.0f, 0.0f, 25.0f, 0x80FFFFFF, 0.0f, 256.0f },
				{ 25.0f, 0.0f, -25.0f, 0x80FFFFFF, 256.0f, 0.0f },
				{ 25.0f, 0.0f, 25.0f, 0x80FFFFFF, 256.0f, 256.0f }
			};
			WORD indices[6] = { 0, 1, 2, 1, 3, 2 };
			// the last two fields are left unset
			MeshDescription desc;
			desc.vertices = (BYTE *)vertices;
			desc.vertexCount = 4;
			desc.flags = 0x142;
			desc.stride = 0x18;
			desc.indices = indices;
			desc.indexCount = 6;
			g_drawFactory->CreateEntryList(1, 0, &this->reflectionEntries);
			this->reflectionEntry = this->reflectionEntries->MakeEntryFromMesh(0x142, &desc, 0);
		}
		if (g_waterRecord.kind == 1) {
			this->boxCount = g_waterRecord.boxCount;
			int index = 0;
			if (g_waterRecord.boxCount > 0) {
				D3DVECTOR velocity = { 0.0f, 0.0f, 0.0f };
				ColliderBox * box = &this->boxes[0];
				ColliderBoxQuery * query = &this->boxQueries[0];
				do {
					this->boxPart = (ColliderBoxPart *)FileGet(eFILETYPE_STAGEOBJ, g_waterFileIndex, 7, index + g_waterRecord.boxKey);
					box->parts = (ColliderBoxPart *)operator new(sizeof(ColliderBoxPart));
					box->parts->type = 3;
					box->parts->subtype = 0;
					box->partCnt = 1;
					PushIdentityMatrix();
					TranslateCoord(&this->position.x);
					RotateCoord(this->angles, 0);
					for (int i = 0; i < 8; i++) {
						TransformVertex(&box->parts->corners[i].x, &this->boxPart->corners[i].x);
					}
					PopMatrix();
					box->parts->velocity = velocity;
					query->collider = box;
					query->mask2 = 1;
					query->mask1 = 8;
					index++;
					box++;
					query++;
				} while (index < g_waterRecord.boxCount);
			}
		}
	} else {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000BE1B0
CWaterStageObject::~CWaterStageObject() {
	if (this->collisionTree != NULL) {
		g_collisionManager.RemoveObject(this->collisionObject);
	}
	for (int i = 0; i < 6; i++) {
		if (this->boxes[i].parts != NULL) {
			delete this->boxes[i].parts;
		}
	}
	g_textureSlots.ReleaseTexture(this->reflectionTexture);
	if (this->hasReflection != 0) {
		this->reflectionEntries->FreeEntry(this->reflectionEntry);
		this->reflectionEntries->Release();
	}
}

// Address: 0x000BE280
// Finds up to four players (actions 0x2C to 0x4B), bobs the object and registers its collision. With at most two
// players, the mark also follows the first player and the boxes are queued.
void CWaterStageObject::Exec0Default() {
	TICK_EVERY(this);
	this->playerCount = 0;
	this->playersFound = 0;
	eACTID id = eACTID_PLAYER_MIN;
	do {
		CActBase * player = g_lpActMan->GetAction(id);
		if (player != NULL) {
			this->playerPositions[this->playerCount] = ((CPlayer *)player)->position;
			this->playersFound++;
		}
		this->playerDistances[this->playerCount] = vDist(&this->position, &this->playerPositions[this->playerCount]);
		this->playerCount++;
	} while ((UINT)this->playerCount < 4 && (id = (eACTID)(id + 1)) <= 0x4B);
	this->position.y = this->placementPtr->position.y;
	g_bobAngle += TickWhole(TickRest(this, 0), 0xB6);
	g_bobOffset = Sin(g_bobAngle) * this->bobAmplitude;
	this->position.y = g_bobOffset + this->position.y;
	float phase = this->phaseStep * g_step + this->phase;
	this->phase = phase;
	if (phase > 1.0f) {
		this->phase = phase - 1.0f;
	}
	if (this->collisionTree != NULL) {
		g_collisionManager.registerObjectCollisions(&this->collisionEntry);
	}
	if (this->hasReflection != 0 && this->playersFound <= 2) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
		if (state != NULL) {
			CActBase * camera = g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL) {
				D3DVECTOR * at = (D3DVECTOR *)((CDrawBase *)camera)->cameraPosition;
				this->cameraAt.x = at->x;
				this->cameraAt.y = at->y;
				this->cameraAt.z = at->z;
			}
		}
		CActBase * player = g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL) {
			D3DVECTOR * at = &((CPlayer *)player)->position;
			this->reflectionPosition.x = at->x;
			this->reflectionPosition.y = (this->reflectionHeight + this->position.y) + 0.2f;
			this->reflectionPosition.z = at->z;
		}
		for (int i = 0; i < this->boxCount; i++) {
			g_collisionManager.BoxColliderBounds(&this->boxes[i]);
			g_collisionManager.addColliderBoxQuery(&this->boxQueries[i]);
		}
	}
}

// Address: 0x000BE480
// Notes whether the stage touched any box
void CWaterStageObject::Exec1Default() {
	if (this->hasReflection != 0 && this->playersFound <= 2) {
		this->boxTouched = 0;
		for (int i = 0; i < this->boxCount; i++) {
			if (this->boxQueries[i].results != NULL && this->boxQueries[i].results->otherType == 0) {
				this->boxTouched = 1;
			}
		}
	}
}

// Address: 0x000BE4E0
// Phase 7 stores the matrix and sets the sort depth. Phase 8 draws the model, and the mark if a box was touched.
void CWaterStageObject::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 7:
		PushMatrix();
		TranslateCoord(&this->position.x);
		RotateCoord(this->angles, 0);
		ScaleCoord(this->scale);
		StoreMatrix(this->matrix);
		PopMatrix();
		this->m_fZ = 10.0f;
		break;
	case 8:
		if (this->model != NULL) {
			BOOL blend = g_alphaBlendEnabled;
			BOOL lighting = g_lighting;
			if (g_alphaBlendEnabled != TRUE) {
				g_alphaBlendEnabled = TRUE;
				g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
			}
			if (g_lighting != FALSE) {
				g_lighting = FALSE;
				g_pMGameGLInterface->setLighting(FALSE);
			}
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->stage0Key)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->stage0Key);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->stage0Key));
			}
			if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->stage1Key)) {
				g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->stage1Key);
				g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->stage1Key));
			}
			PushMatrix();
			LoadMatrix(this->matrix);
			CPixelShader * begin = g_lpMusashi->pixelShaders[10];
			if (begin->SelectPixelShader() >= 0) {
				if (this->entryList->SetTextureTransformKind(0, 7) >= 0) {
					this->entryList->SetTextureTransform(0, this->textureTransform);
					if (!(g_bumpEnvFlags & 1)) {
						g_bumpEnvFlags |= 1;
						g_bumpEnvMatrix[0] = this->bumpScaleX;
						g_bumpEnvMatrix[1] = 0.0f;
						g_bumpEnvMatrix[2] = 0.0f;
						g_bumpEnvMatrix[3] = this->bumpScaleY;
					}
					g_pMGameGLInterface->SetBumpEnvMatrix(1, (DWORD *)&g_bumpEnvMatrix[0]);
					this->entryList->DrawBufferEntry(this->mesh->entry);
					this->entryList->ResetTextureTransform(0);
					g_pMGameGLInterface->setTexCoordIndex(0, 0);
					CVertexBuffer * end = g_lpMusashi->buffer;
					end->DrawBufferPoints();
				}
			}
			begin = g_lpMusashi->pixelShaders[10];
			begin->DeselectPixelShader();
			PopMatrix();
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
			if (g_lighting != lighting) {
				g_lighting = lighting;
				g_pMGameGLInterface->setLighting(lighting);
			}
		}
		if (this->hasReflection != 0 && this->boxTouched == 1) {
			g_pMGameGLInterface->SetAddressMode(0, FALSE);
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->reflectionTexture)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->reflectionTexture);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->reflectionTexture));
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			if (g_lighting != FALSE) {
				g_lighting = FALSE;
				g_pMGameGLInterface->setLighting(FALSE);
			}
			g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			PushMatrix();
			TranslateCoord(&this->reflectionPosition.x);
			this->reflectionEntries->DrawBufferEntry(this->reflectionEntry);
			PopMatrix();
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			g_pMGameGLInterface->SetAddressMode(0, TRUE);
		}
		break;
	}
}

inline CReflectionCamera::CReflectionCamera(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
}

// Address: 0x000BE8F0
CReflectionCamera::~CReflectionCamera() {
}

// Address: 0x000BE900
void CReflectionCamera::Exec1Default() {
	TICK_EVERY(this);
	CWaterStageObject * owner = (CWaterStageObject *)this->getParentAction();
	this->cameraPosition[0] = owner->reflectionPosition.x;
	this->cameraPosition[1] = owner->reflectionPosition.y;
	this->cameraPosition[2] = owner->reflectionPosition.z;
	this->cameraFov = 0x71C;
}

// Address: 0x000BE930
// Phase 0x13 renders the scene from 200 units above the mark into the mark's texture
void CReflectionCamera::DrawListDefault(unsigned phase) {
	CWaterStageObject * owner = (CWaterStageObject *)this->getParentAction();
	if (phase == 0x13) {
		if (g_texIndex != g_textureSlots.getTexIndex(owner->reflectionTexture)) {
			g_texIndex = g_textureSlots.getTexIndex(owner->reflectionTexture);
			g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(owner->reflectionTexture));
		}
		g_lpActMan->ClearScreen();
		g_pMGameGLInterface->SetProjection(this->cameraFov, 200.0f, 5000.0f);
		IdentityMatrix();
		RotateX(0x4000);
		Translate(-this->cameraPosition[0], -this->cameraPosition[1], -this->cameraPosition[2]);
		TranslateY(200.0f);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)this->cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

inline void CWaterStageObject::Exec0Event() {
	this->Exec0Default();
}

inline void CWaterStageObject::Exec1Event() {
	this->Exec1Default();
}

inline void CWaterStageObject::DrawListEvent(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CWaterStageObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}
