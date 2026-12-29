/* CStageObjectSet: a set of placed stage objects, updated by a function per item kind */

#include <string.h>
#include "CStageObjectSet.hpp"
#include "../Mission/MissionObjectManager.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000B4FD0
// Makes the placements' objects. An id is file number * 0x400 + index into the stage object file. Skips the character
// the player has unlocked (0x1402) and, with action flag 8, models that IsSortedModel refuses. Models 0x83C,
// 0x868, 0xC43 and 0xC44 have several collision objects. Children are made by MakeStageObjects (kinds 4, 5) or as
// CStageHitObject (kind 6).
CStageObjectSet::CStageObjectSet(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count)
	: CActBase(lpParent, ActID, Flags) {
	if (placements == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else {
		this->items = NULL;
		this->count = count;
		this->items = (StageItem *)operator new(count * sizeof(StageItem));
		if (this->items == NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		} else {
			memset(this->items, 0, count * sizeof(StageItem));
			for (UINT i = 0; i < count; i++) {
				this->items[i].placement = placements[i];
				UINT file;
				int fileIndex;
				file = placements[i].id >> 10;
				if (file < 5) {
					fileIndex = file + 1;
				} else {
					fileIndex = 0;
				}
				StageItemRecord * table;
				UINT entry = placements[i].id - (file << 10);
				table = (StageItemRecord *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 5, 5);
				this->items[i].record = table[entry];
				if (placements[i].id == 0x1402 && g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)0x11)) {
					this->items[i].active = 0;
					continue;
				}
				if ((Flags & 8) && IsSortedModel(this->items[i].record.modelKey)) {
					this->items[i].active = 0;
					new CStageObjectSet(this, (eACTID)-1, (eACTFLAG)0x200010, &placements[i], 1);
					continue;
				}
				this->items[i].active = 1;
				PushIdentityMatrix();
				TranslateCoord(&this->items[i].placement.position.x);
				RotateCoord(this->items[i].placement.angles, 0);
				TranslateCoord(&this->items[i].record.offset.x);
				RotateX((int)(182.04445f * this->items[i].record.angles[0]));
				RotateY((int)(182.04445f * this->items[i].record.angles[1]));
				RotateZ((int)(182.04445f * this->items[i].record.angles[2]));
				StoreMatrix(this->items[i].matrix);
				D3DVECTOR4 here;
				GetTranslate(&here.x);
				GetRotationCoord(this->items[i].rotation, 0);
				PopMatrix();
				this->items[i].translation.x = here.x;
				this->items[i].translation.y = here.y;
				this->items[i].translation.z = here.z;
				this->items[i].kind = 0;
				this->items[i].effectRunning = 0;
				this->items[i].visible = 1;
				this->items[i].model = NULL;
				this->items[i].secondModel = NULL;
				this->items[i].motions[0] = NULL;
				this->items[i].motions[1] = NULL;
				this->items[i].frames[0] = 0.0f;
				this->items[i].frames[1] = 0.0f;
				this->items[i].regionHandle = -1;
				this->items[i].lightValue = 0;
				for (int k = 0; k < 16; k++) {
					this->items[i].effects[k] = -1;
				}
				this->items[i].state = 0;
				this->items[i].motion = NULL;
				this->items[i].frame = this->items[i].record.startFrame;
				this->items[i].speed = this->items[i].record.speed;
				this->items[i].visibility = 0;
				if (this->items[i].record.modelKey != -1) {
					this->items[i].model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 2, this->items[i].record.modelKey);
					switch ((UINT)this->items[i].record.modelKey) {
					case 4:
						this->items[i].model = (CModel *)FileGet(eFILETYPE_MISC, 0, 1, 0x11);
						break;
					case 0x493:
					case 0x494:
					case 0x4B1:
					case 0x4B2:
						this->items[i].model->flags &= ~1;
						break;
					case 0x868:
					case 0xC1A:
						this->items[i].model->flags &= ~8;
						break;
					case 0xC1C:
						this->items[i].model->flags &= ~1;
						this->items[i].model->flags &= ~8;
						break;
					}
				}
				switch ((UINT)this->items[i].record.modelKey) {
				default:
					if (this->items[i].record.motionKey != -1) {
						this->items[i].motion = (Motion *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 3, this->items[i].record.motionKey);
					}
					break;
				case 0x86E:
					this->items[i].kind = 1;
					this->items[i].motions[0] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 3, 0x827);
					this->items[i].motions[1] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 3, 0x828);
					this->items[i].frames[0] = 0.0f;
					this->items[i].frames[1] = 0.0f;
					this->items[i].speeds[0] = 1.0f;
					this->items[i].speeds[1] = 1.0f;
					this->items[i].motion = this->items[i].motions[1];
					this->items[i].secondModel = (CModel *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 2, 0x885);
					break;
				case 4:
					if (this->items[i].record.motionKey != -1) {
						this->items[i].motion = (Motion *)FileGet(eFILETYPE_MISC, 0, 4, 8);
					}
					break;
				}
				this->items[i].collisionFile = NULL;
				if (this->items[i].record.collisionKey != -1) {
					this->items[i].collisionFile = (CollisionTreeNode *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 4, this->items[i].record.collisionKey);
					if (this->items[i].collisionFile != NULL) {
						this->items[i].collisionObject = g_collisionManager.MakeObject(this->items[i].collisionFile, -1);
						this->items[i].collisionEntry.collision = this->items[i].collisionObject;
					}
				}
				this->items[i].railCount = 0;
				this->items[i].rails = NULL;
				PushMatrix();
				TranslateCoord(&this->items[i].translation.x);
				RotateCoord(this->items[i].rotation, 0);
				switch ((UINT)this->items[i].record.modelKey) {
				case 0x868:
					this->items[i].railCount = 1;
					this->items[i].rails = (UINT *)operator new(this->items[i].railCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].railCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0x804);
						this->items[i].rails[n] = g_collisionManager.MakeRail(file, -1);
					}
					break;
				case 0x83C:
					this->items[i].railCount = 4;
					this->items[i].rails = (UINT *)operator new(this->items[i].railCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].railCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0x800);
						UINT rail = g_collisionManager.MakeRail(file, -1);
						this->items[i].rails[n] = rail;
					}
					break;
				case 0xC43:
					this->items[i].railCount = 2;
					this->items[i].rails = (UINT *)operator new(this->items[i].railCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].railCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0xC0F);
						UINT rail = g_collisionManager.MakeRail(file, -1);
						this->items[i].rails[n] = rail;
					}
					break;
				case 0xC44:
					this->items[i].railCount = 2;
					this->items[i].rails = (UINT *)operator new(this->items[i].railCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].railCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0xC11);
						UINT rail = g_collisionManager.MakeRail(file, -1);
						this->items[i].rails[n] = rail;
					}
					break;
				}
				PopMatrix();
				if (this->items[i].record.modelKey != 0x852) {
					this->items[i].aheadPoint.x = 0.0f;
					this->items[i].aheadPoint.y = 0.0f;
					this->items[i].aheadPoint.z = 0.0f;
				} else {
					D3DVECTOR forward;
					forward.x = 0.0f;
					forward.y = 0.0f;
					forward.z = -1.0f;
					this->items[i].aheadPoint.x = 0.0f;
					this->items[i].aheadPoint.y = 0.0f;
					this->items[i].aheadPoint.z = -127.0f;
					PushIdentityMatrix();
					TranslateCoord(&this->items[i].translation.x);
					RotateCoord(this->items[i].rotation, 0);
					TransformVertex(&this->items[i].aheadPoint.x, &this->items[i].aheadPoint.x);
					PopMatrix();
					PushIdentityMatrix();
					RotateCoord(this->items[i].rotation, 0);
					TransformVertex(&this->items[i].facing.x, &forward.x);
					PopMatrix();
				}
				UINT childCount;
				int type;
				childCount = 0;
				for (UINT k = 0; k < 16; k++) {
					int child = this->items[i].record.children[k];
					if (child != -1) {
						if (this->items[i].placement.id != 0x40D) {
							UINT id = this->items[i].placement.id;
							if (0x81F < id && id <= 0x821) {
								type = 6;
								childCount++;
							} else {
								type = 5;
								childCount++;
							}
						} else {
							type = 4;
							this->items[i].model = NULL;
							childCount++;
						}
					}
				}
				if (childCount > 0) {
					StageObjectPlacement * spawns = (StageObjectPlacement *)operator new(childCount * sizeof(StageObjectPlacement));
					if (spawns != NULL) {
						UINT made = 0;
						int k;
						for (k = 0; k < 16; k++) {
							if (this->items[i].record.children[k] != -1) {
								spawns[made] = this->items[i].placement;
								spawns[made].id = this->items[i].record.children[k];
								made++;
							}
						}
						if (type != 6) {
							// k is still 16 from the fill loop, one past childActions, so the id lands in
							// collisionFile
							this->items[i].childActions[k] = MakeStageObjects(this, type, spawns, childCount);
						} else {
							for (UINT k = 0; k < made; k++) {
								this->items[i].childActions[k] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_STAGEOBJECT_MIN, eACTID_STAGEOBJECT_MAX);
								new CStageHitObject(this, this->items[i].childActions[k], (eACTFLAG)0x200010, &spawns[k]);
							}
						}
						operator delete(spawns);
					}
				}
			}
		}
	}
}

// Address: 0x000B5CC0
CStageObjectSet::~CStageObjectSet() {
	if (this->items != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			if (this->items[i].active != 0) {
				if (this->items[i].collisionFile != NULL) {
					g_collisionManager.RemoveObject(this->items[i].collisionObject);
				}
				for (int k = 0; k < 16; k++) {
					if (this->items[i].childActions[k] != 0) {
						CActBase * child = g_lpActMan->GetAction(this->items[i].childActions[k]);
						if (child != NULL) {
							child->SetDelete(child);
							child->SetDeleteChild(child->m_lpChild);
						}
					}
				}
				CEffectManager * effectManager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effectManager != NULL) {
					for (int k = 0; k < 16; k++) {
						if (this->items[i].effects[k] != -1) {
							effectManager->StopEmission(this->items[i].effects[k]);
						}
					}
				}
				if (this->items[i].rails != NULL) {
					for (UINT j = 0; j < this->items[i].railCount; j++) {
						g_collisionManager.RemoveRail(this->items[i].rails[j]);
					}
					operator delete(this->items[i].rails);
				}
			}
		}
		delete this->items;
	}
}

// Address: 0x000B5E70
// Calls the update function of every used item, by kind
void CStageObjectSet::Exec0Default() {
	TICK_EVERY(this);
	for (UINT i = 0; i < this->count; i++) {
		if (this->items[i].active != 0) {
			(this->*g_itemUpdateMethods[this->items[i].kind])(i);
		}
	}
}

// Address: 0x000B5EB0
// Draws the items whose CStageRegions handle is live, by phase:
//     0     poses the model at its motion
//     1     gets depth and visibility from GetModelVisibility, draws if visible or with record flag bit 24
//     2, 7  like 1, but stores the depth in m_fZ (1.5 with record flag bit 30)
//     3, 8  draws the model unless GetModelVisibility hid it (bit 24 always draws it)
void CStageObjectSet::DrawListDefault(unsigned phase) {
	for (UINT i = 0; i < this->count; i++) {
		if (this->items[i].active != 0 && this->items[i].regionHandle != -1 && g_stageRegions.IsVisible(this->items[i].regionHandle) != 0) {
			switch (phase) {
			case 0:
				if (this->items[i].model != NULL) {
					PushMatrix();
					TranslateCoord(&this->items[i].translation.x);
					RotateCoord(this->items[i].rotation, 0);
					ScaleCoord(this->items[i].placement.scale);
					this->items[i].model->Draw(this->items[i].motion, this->items[i].frame);
					PopMatrix();
				}
				break;
			case 1:
				if (this->items[i].model != NULL) {
					if (this->items[i].kind == 0) {
						PushMatrix();
						TranslateCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].model->Animate(this->items[i].motion, this->items[i].frame);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						this->items[i].visibility = GetModelVisibility((this->items[i].model), &this->items[i].depth);
						if (this->items[i].visibility != 2 && this->items[i].visibility != 3) {
							this->items[i].visible = 1;
						}
						PopMatrix();
					} else {
						PushMatrix();
						TranslateCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						this->items[i].model->Animate(this->items[i].motions[0], this->items[i].frameACopy);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].visibility = GetModelVisibility((this->items[i].model), &this->items[i].depth);
						if (this->items[i].visibility != 2 && this->items[i].visibility != 3) {
							this->items[i].visible = 1;
						}
						PopMatrix();
					}
					if ((this->items[i].record.flags & 0x1000000) || this->items[i].visible == 1) {
						if (this->items[i].model != NULL) {
							if (!(this->items[i].record.flags & 0x1000000) && this->items[i].visibility == 1) {
								this->items[i].model->alphaOverride = DepthFade(this->items[i].depth);
							}
							if (this->items[i].model->alphaOverride != 0.0f) {
								PushMatrix();
								LoadMatrix(this->items[i].poseMatrix);
								this->items[i].model->stage1VOffset = this->items[i].lightValue;
								if (this->items[i].record.flags & 0x40000000) {
									for (UINT k = 0; k < this->items[i].model->matrixCount; k++) {
										PushMatrix();
										TranslateCoord(this->items[i].model->meshes[k].nodeMatrix.m);
										IdentityRotate();
										TranslateNegativeCoord(this->items[i].model->meshes[k].nodeMatrix.m);
										StoreMatrix(this->items[i].model->matrices[k].m);
										PopMatrix();
									}
									if (this->items[i].record.flags & 0x10000000) {
										g_pMGameGLInterface->SetCullMode(0);
									}
									this->items[i].model->DrawAt(this->items[i].model);
									if (this->items[i].record.flags & 0x10000000) {
										g_pMGameGLInterface->SetCullMode(1);
									}
								} else {
									this->items[i].model->Draw(this->items[i].motion, this->items[i].frame);
									if (this->items[i].secondModel != NULL) {
										this->items[i].model->Animate(this->items[i].motion, this->items[i].frame);
										PushIdentityMatrix();
										LoadMatrix(this->items[i].model->matrices->m);
										this->items[i].secondModel->stage1VOffset = this->items[i].lightValue;
										this->items[i].secondModel->Draw(0, 0);
										PopMatrix();
									}
								}
								PopMatrix();
							}
							if (!(this->items[i].record.flags & 0x1000000) && this->items[i].visibility == 1) {
								this->items[i].model->alphaOverride = -1.0f;
							}
						}
					}
				}
				break;
			case 3:
			case 8:
				if ((this->items[i].record.flags & 0x1000000) || (this->items[i].visibility != 2 && this->items[i].visibility != 3)) {
					if (this->items[i].model != NULL) {
						if (!(this->items[i].record.flags & 0x1000000) && this->items[i].visibility == 1) {
							this->items[i].model->alphaOverride = DepthFade(this->items[i].depth);
						}
						if (this->items[i].model->alphaOverride != 0.0f) {
							PushMatrix();
							LoadMatrix(this->items[i].poseMatrix);
							this->items[i].model->stage1VOffset = this->items[i].lightValue;
							if (this->items[i].record.flags & 0x40000000) {
								for (UINT k = 0; k < this->items[i].model->matrixCount; k++) {
									PushMatrix();
									TranslateCoord(this->items[i].model->meshes[k].nodeMatrix.m);
									IdentityRotate();
									TranslateNegativeCoord(this->items[i].model->meshes[k].nodeMatrix.m);
									StoreMatrix(this->items[i].model->matrices[k].m);
									PopMatrix();
								}
								if (this->items[i].record.flags & 0x10000000) {
									g_pMGameGLInterface->SetCullMode(0);
								}
								this->items[i].model->DrawAt(this->items[i].model);
								if (this->items[i].record.flags & 0x10000000) {
									g_pMGameGLInterface->SetCullMode(1);
								}
							} else {
								this->items[i].model->Draw(this->items[i].motion, this->items[i].frame);
								if (this->items[i].secondModel != NULL) {
									this->items[i].model->Animate(this->items[i].motion, this->items[i].frame);
									PushIdentityMatrix();
									LoadMatrix(this->items[i].model->matrices->m);
									this->items[i].secondModel->stage1VOffset = this->items[i].lightValue;
									this->items[i].secondModel->Draw(0, 0);
									PopMatrix();
								}
							}
							PopMatrix();
						}
						if (!(this->items[i].record.flags & 0x1000000) && this->items[i].visibility == 1) {
							this->items[i].model->alphaOverride = -1.0f;
						}
					}
				}
				break;
			case 2:
			case 7:
				if (this->items[i].model != NULL) {
					if (this->items[i].kind == 0) {
						PushMatrix();
						TranslateCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].model->Animate(this->items[i].motion, this->items[i].frame);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						this->items[i].visibility = GetModelVisibility((this->items[i].model), &this->items[i].depth);
						if (this->items[i].visibility != 2 && this->items[i].visibility != 3) {
							this->items[i].visible = 1;
						}
						PopMatrix();
					} else {
						PushMatrix();
						TranslateCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						this->items[i].model->Animate(this->items[i].motions[0], this->items[i].frameACopy);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].visibility = GetModelVisibility((this->items[i].model), &this->items[i].depth);
						if (this->items[i].visibility != 2 && this->items[i].visibility != 3) {
							this->items[i].visible = 1;
						}
						PopMatrix();
					}
					this->m_fZ = this->items[i].depth;
					if (this->items[i].record.flags & 0x40000000) {
						this->m_fZ = 1.5f;
					}
				}
				break;
			}
		}
	}
}

// Address: 0x000B6760
// Updates an item of kind 0. State 0 starts the tags of models 0x852 and 0xC1B, state 3 runs the motion (back and
// forth with record flag bit 31). The collision object and the tags follow the pose. 0x852's tag is off from frame 2
// to 25.
void CStageObjectSet::UpdateLoopingItem(UINT index) {
	switch (this->items[index].state) {
	case 0:
		this->items[index].effectRunning = 0;
		this->items[index].state = 3;
		if (this->items[index].record.effectKey != -1) {
			CEffectManager * effectManager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effectManager != NULL) {
				switch (this->items[index].record.modelKey) {
				case 0xC1B:
					this->items[index].effects[0] = effectManager->CreateEffect(this->items[index].record.effectKey, &this->items[index].translation, NULL);
					this->items[index].effects[1] = effectManager->CreateEffect(this->items[index].record.effectKey, &this->items[index].translation, NULL);
					break;
				case 0x852:
					this->items[index].effects[0] = effectManager->CreateEffect(this->items[index].record.effectKey, &this->items[index].aheadPoint, &this->items[index].facing);
					effectManager->SetEmissionStopped(this->items[index].effects[0], 1);
					break;
				}
			}
		}
		if (this->items[index].record.collisionKey != -1 && this->items[index].collisionFile != NULL) {
			PushIdentityMatrix();
			TranslateCoord(&this->items[index].translation.x);
			RotateCoord(this->items[index].rotation, 0);
			ScaleCoord(this->items[index].placement.scale);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			PopMatrix();
		}
		this->items[index].frame = this->items[index].record.startFrame;
		this->items[index].regionHandle = g_stageRegions.FindRegion(&this->items[index].translation, this->items[index].regionHandle);
		this->items[index].lightValue = g_stageRegions.GetLightValue(&this->items[index].translation, this->items[index].regionHandle);
	case 3:
		if (this->items[index].regionHandle == -1) {
			this->items[index].regionHandle = g_stageRegions.FindRegion(&this->items[index].translation, -1);
			this->items[index].lightValue = g_stageRegions.GetLightValue(&this->items[index].translation, this->items[index].regionHandle);
		}
		if (this->items[index].motion != NULL) {
			// the collision is posed one tick ahead of the picture, so it moves things by one tick's motion
			this->items[index].frame += this->items[index].speed * g_step;
			if (!(this->items[index].record.flags & 0x80000000)) {
				if (this->items[index].frame >= (float)this->items[index].motion->frames - 1.0f) {
					this->items[index].frame = 0.0f;
				}
			} else if (this->items[index].speed > 0.0f) {
				if (this->items[index].frame >= (float)this->items[index].motion->frames) {
					this->items[index].frame = (float)this->items[index].motion->frames - 1.0f;
					this->items[index].speed = this->items[index].speed * -1.0f;
				}
			} else if (this->items[index].frame < 0.0f) {
				this->items[index].frame = 0.0f;
				this->items[index].speed = this->items[index].speed * -1.0f;
			}
			if (this->items[index].record.collisionKey != -1 && this->items[index].collisionFile != NULL && !(this->items[index].record.flags & 0x800000)) {
				float next = this->items[index].frame + this->items[index].speed * g_step;
				if (!(this->items[index].record.flags & 0x80000000)) {
					if (next >= (float)this->items[index].motion->frames) {
						next = 0.0f;
					}
				} else if (this->items[index].speed > 0.0f) {
					float limit = (float)this->items[index].motion->frames;
					if (next >= limit) {
						next = limit - 1.0f;
					}
				} else if (next <= 0.0f) {
					next = 0.0f;
				}
				PushIdentityMatrix();
				TranslateCoord(&this->items[index].translation.x);
				RotateCoord(this->items[index].rotation, 0);
				ScaleCoord(this->items[index].placement.scale);
				g_collisionManager.MoveObjectCollision(this->items[index].collisionObject, this->items[index].motion, next);
				PopMatrix();
			}
		}
		if (this->items[index].record.collisionKey != -1 && this->items[index].collisionFile != NULL) {
			g_collisionManager.registerObjectCollisions(&this->items[index].collisionEntry);
		}
		if (this->items[index].record.effectKey != -1) {
			CEffectManager * effectManager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (this->items[index].motion != NULL && effectManager != NULL) {
				D3DVECTOR v;
				v.x = 0.0f;
				v.y = 0.0f;
				v.z = 0.0f;
				this->items[index].model->Animate(this->items[index].motion, this->items[index].frame);
				PushMatrix();
				TranslateCoord(&this->items[index].translation.x);
				RotateCoord(this->items[index].rotation, 0);
				ScaleCoord(this->items[index].placement.scale);
				MultiMatrix(this->items[index].model->matrices->m);
				switch (this->items[index].record.modelKey) {
				case 0xC1B:
					PushMatrix();
					v.x = -3.0f;
					v.y = -14.0f;
					v.z = -7.0f;
					TranslateCoord(&v.x);
					v.x = 0.0f;
					v.y = 0.0f;
					v.z = 0.0f;
					TransformVertex(&v.x, &v.x);
					if (this->items[index].effects[0] != -1) {
						effectManager->SetPosition(this->items[index].effects[0], &v);
					}
					PopMatrix();
					PushMatrix();
					v.x = -3.0f;
					v.y = -14.0f;
					v.z = 7.0f;
					TranslateCoord(&v.x);
					v.x = 0.0f;
					v.y = 0.0f;
					v.z = 0.0f;
					TransformVertex(&v.x, &v.x);
					if (this->items[index].effects[1] != -1) {
						effectManager->SetPosition(this->items[index].effects[1], &v);
					}
					PopMatrix();
					break;
				case 0x852:
					if (2.0f <= this->items[index].frame && this->items[index].frame < 25.0f) {
						if (this->items[index].effectRunning == 0) {
							effectManager->SetEmissionStopped(this->items[index].effects[0], 0);
							this->items[index].effectRunning = 1;
						}
					} else if (this->items[index].effectRunning != 0) {
						effectManager->SetEmissionStopped(this->items[index].effects[0], 1);
						this->items[index].effectRunning = 0;
					}
					break;
				}
				PopMatrix();
			}
		}
		break;
	}
	if (this->items[index].rails != NULL) {
		if (this->items[index].motion != NULL) {
			this->items[index].model->Animate(this->items[index].motion, this->items[index].frame);
		}
		PushMatrix();
		TranslateCoord(&this->items[index].translation.x);
		RotateCoord(this->items[index].rotation, 0);
		ScaleCoord(this->items[index].placement.scale);
		if (this->items[index].motion != NULL) {
			switch (this->items[index].record.modelKey) {
			case 0xC43:
				MultiMatrix(this->items[index].model->matrices[0].m);
				break;
			case 0xC44:
				MultiMatrix(this->items[index].model->matrices[1].m);
				break;
			}
		}
		for (UINT k = 0; k < this->items[index].railCount; k++) {
			g_collisionManager.TransformRail(this->items[index].rails[k]);
		}
		PopMatrix();
	}
}

// Address: 0x000B6ED0
// Updates an item of kind 1 (model 0x86E). Runs the model's two motions, poses the model with the first and the
// collision object at the second's frame from before this call, and registers it.
void CStageObjectSet::UpdateTwoMotionItem(UINT index) {
	this->items[index].frameACopy = this->items[index].frames[0];
	this->items[index].frame = this->items[index].frames[1];
	switch (this->items[index].state) {
	case 0:
		this->items[index].frame = 0;
		this->items[index].state = 3;
		if (this->items[index].record.collisionKey != -1 && this->items[index].collisionFile != NULL) {
			PushIdentityMatrix();
			TranslateCoord(&this->items[index].translation.x);
			RotateCoord(this->items[index].rotation, 0);
			ScaleCoord(this->items[index].placement.scale);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			PopMatrix();
		}
		this->items[index].regionHandle = g_stageRegions.FindRegion(&this->items[index].translation, this->items[index].regionHandle);
		this->items[index].lightValue = g_stageRegions.GetLightValue(&this->items[index].translation, this->items[index].regionHandle);
	case 3:
		for (int j = 0; j < 2; j++) {
			this->items[index].frames[j] += this->items[index].speeds[j] * g_step;
			if (this->items[index].frames[j] >= (float)this->items[index].motions[j]->frames - 1.0f) {
				this->items[index].frames[j] = 0;
			}
		}
		break;
	}
	PushIdentityMatrix();
	TranslateCoord(&this->items[index].translation.x);
	RotateCoord(this->items[index].rotation, 0);
	ScaleCoord(this->items[index].placement.scale);
	this->items[index].model->Animate(this->items[index].motions[0], this->items[index].frameACopy);
	LoadMatrix(this->items[index].model->matrices->m);
	g_collisionManager.MoveObjectCollision(this->items[index].collisionObject, this->items[index].motion, this->items[index].frame);
	PopMatrix();
	g_collisionManager.registerObjectCollisions(&this->items[index].collisionEntry);
}

inline void CStageObjectSet::Exec0Event() {
	this->Exec0Default();
}

inline void CStageObjectSet::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

inline void CStageObjectSet::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStageObjectSet::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x00215D60
StageItemUpdate g_itemUpdateMethods[2] = {
	&CStageObjectSet::UpdateLoopingItem,
	&CStageObjectSet::UpdateTwoMotionItem
};

struct PlacementList;
struct NoiseTankRecords;
struct PlacedRoboRecords;
struct SwitchRecords;
struct PlacedEnemyRecords;
struct PathRecords;
void MakeKeikan2(CMissionObject * owner);
void __cdecl MakeBarricade(CActBase * parent, PlacementList * param);
void __cdecl MakePlacedBarricade(CActBase * parent, PlacementList * param);
void __cdecl MakeTower(CActBase * lpParent, PlacementList * record);
void __cdecl MakeBlastPointList(CActBase * parent, MissionRecord * record);
void MakeLastStage(CActBase * lpParent);
void __cdecl MakeNoiseTank(CMissionObject * owner, NoiseTankRecords * record);
void __cdecl MakePlacedRobo(CMissionObject * owner, PlacedRoboRecords * record);
void __cdecl MakeSwitch(CMissionObject * owner, SwitchRecords * record);
void __cdecl MakePlacedKigurumi(CMissionObject * owner, PlacedEnemyRecords * record);
void __cdecl MakePlacedEnemy(CMissionObject * owner, PlacedEnemyRecords * record);
void __cdecl MakeAkumu(CMissionObject * object, MissionRecord * record);
void __cdecl MakeArmKaijin(CMissionObject * object, MissionRecord * record);
void __cdecl MakeBenz(CMissionObject * object, MissionRecord * record);
void __cdecl MakeFireKaijin(CMissionObject * owner, MissionRecord * record);
void __cdecl MakeHarrier(CMissionObject * owner, MissionRecord * record);
void __cdecl MakeHayashi(CMissionObject * owner, MissionRecord * record);
void __cdecl MakeHeli(CMissionObject * owner, MissionRecord * record);
void __cdecl MakeManikin(CMissionObject * object, MissionRecord * record);
void __cdecl MakePatcar(CMissionObject * object, MissionRecord * record);
void __cdecl MakeRobo(CMissionObject * object, MissionRecord * record);
void __cdecl MakeTank(CMissionObject * owner, MissionRecord * record);
void __cdecl MakeSearchLight(CMissionObject * owner, PathRecords * record);
void MakeArmed(CMissionObject * owner);
void MakeKeikan(CMissionObject * owner);
void MakeKigurumi(CMissionObject * owner);
void MakeZako(CMissionObject * owner);
void __cdecl MakeTrain(CMissionObject * owner);

// Address: 0x00215D68
// Makers of the mission objects by kind. Those that take other records are cast.
MissionSpawnFunc g_missionSpawnFuncs[eMISSIONKIND_NUM] = {
	(MissionSpawnFunc)MakeKeikan,
	MakeHayashi,
	MakePatcar,
	(MissionSpawnFunc)MakeZako,
	(MissionSpawnFunc)MakeArmed,
	(MissionSpawnFunc)MakeKigurumi,
	MakeHeli,
	MakeHarrier,
	MakeTank,
	MakeBenz,
	MakeFireKaijin,
	MakeArmKaijin,
	MakeRobo,
	(MissionSpawnFunc)MakeTrain,
	0,
	(MissionSpawnFunc)MakeNoiseTank,
	(MissionSpawnFunc)MakeSearchLight,
	(MissionSpawnFunc)MakeBarricade,
	(MissionSpawnFunc)MakeBlastPointList,
	MakeAkumu,
	(MissionSpawnFunc)MakeLastStage,
	(MissionSpawnFunc)MakeTower,
	(MissionSpawnFunc)MakeSwitch,
	MakeManikin,
	(MissionSpawnFunc)MakePlacedEnemy,
	(MissionSpawnFunc)MakePlacedKigurumi,
	(MissionSpawnFunc)MakePlacedBarricade,
	(MissionSpawnFunc)MakePlacedRobo,
	(MissionSpawnFunc)MakeKeikan2
};

extern float g_unitZ[4];
// Address: 0x00215DDC
float g_unitZ[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
