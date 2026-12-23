/* CStageObjectSet: a set of placed stage objects, updated by a function per item kind */

#include <string.h>
#include "CStageObjectSet.hpp"
#include "../Mission/MissionObjectManager.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000B4FD0
// Makes the placements' objects. An id is file number * 0x400 + index into the stage object file. Skips the character
// the player has unlocked (0x1402) and, with action flag 8, models that IsNestedSetModel refuses. Models 0x83C,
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
				if ((Flags & 8) && IsNestedSetModel(this->items[i].record.modelKey)) {
					this->items[i].active = 0;
					new CStageObjectSet(this, (eACTID)-1, (eACTFLAG)0x200010, &placements[i], 1);
					continue;
				}
				this->items[i].active = 1;
				PushIdentityMatrix();
				SetTranslateTransformedCoord(&this->items[i].placement.position.x);
				RotateCoord(this->items[i].placement.angles, 0);
				SetTranslateTransformedCoord(&this->items[i].record.offset.x);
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
				this->items[i].touching_MAYBE = 0;
				this->items[i].visible = 1;
				this->items[i].model = NULL;
				this->items[i].secondModel = NULL;
				this->items[i].motions[0] = NULL;
				this->items[i].motions[1] = NULL;
				this->items[i].frames[0] = 0.0f;
				this->items[i].frames[1] = 0.0f;
				this->items[i].regionHandle = -1;
				this->items[i].regionValue = 0;
				for (int k = 0; k < 16; k++) {
					this->items[i].handles[k] = -1;
				}
				this->items[i].state = 0;
				this->items[i].motion = NULL;
				this->items[i].frame = this->items[i].record.startFrame;
				this->items[i].speed = this->items[i].record.speed;
				this->items[i].visibility = 0;
				if (this->items[i].record.modelKey != -1) {
					this->items[i].model = (Progress *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 2, this->items[i].record.modelKey);
					switch ((UINT)this->items[i].record.modelKey) {
					case 4:
						this->items[i].model = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0x11);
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
					this->items[i].secondModel = (Progress *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 2, 0x885);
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
				this->items[i].colliderCount = 0;
				this->items[i].colliders = NULL;
				PushMatrix();
				SetTranslateTransformedCoord(&this->items[i].translation.x);
				RotateCoord(this->items[i].rotation, 0);
				switch ((UINT)this->items[i].record.modelKey) {
				case 0x868:
					this->items[i].colliderCount = 1;
					this->items[i].colliders = (UINT *)operator new(this->items[i].colliderCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].colliderCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0x804);
						this->items[i].colliders[n] = g_collisionManager.MakeRail(file, -1);
					}
					break;
				case 0x83C:
					this->items[i].colliderCount = 4;
					this->items[i].colliders = (UINT *)operator new(this->items[i].colliderCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].colliderCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0x800);
						UINT collider = g_collisionManager.MakeRail(file, -1);
						this->items[i].colliders[n] = collider;
					}
					break;
				case 0xC43:
					this->items[i].colliderCount = 2;
					this->items[i].colliders = (UINT *)operator new(this->items[i].colliderCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].colliderCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0xC0F);
						UINT collider = g_collisionManager.MakeRail(file, -1);
						this->items[i].colliders[n] = collider;
					}
					break;
				case 0xC44:
					this->items[i].colliderCount = 2;
					this->items[i].colliders = (UINT *)operator new(this->items[i].colliderCount * sizeof(UINT));
					for (UINT n = 0; n < this->items[i].colliderCount; n++) {
						ObjectGrindPathFile * file = (ObjectGrindPathFile *)FileGet(eFILETYPE_STAGEOBJ, fileIndex, 6, n + 0xC11);
						UINT collider = g_collisionManager.MakeRail(file, -1);
						this->items[i].colliders[n] = collider;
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
					SetTranslateTransformedCoord(&this->items[i].translation.x);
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
					g_collisionManager.RemoveNode(this->items[i].collisionObject);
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
				CEffectManager * tags = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (tags != NULL) {
					for (int k = 0; k < 16; k++) {
						if (this->items[i].handles[k] != -1) {
							tags->StopEmission(this->items[i].handles[k]);
						}
					}
				}
				if (this->items[i].colliders != NULL) {
					for (UINT j = 0; j < this->items[i].colliderCount; j++) {
						g_collisionManager.RemoveRail(this->items[i].colliders[j]);
					}
					operator delete(this->items[i].colliders);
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
//     1     gets depth and visibility from TestModelVisible, draws if visible or with record flag bit 24
//     2, 7  like 1, but stores the depth in m_fZ (1.5 with record flag bit 30)
//     3, 8  draws the model unless TestModelVisible hid it (bit 24 always draws it)
void CStageObjectSet::DrawListDefault(unsigned phase) {
	for (UINT i = 0; i < this->count; i++) {
		if (this->items[i].active != 0 && this->items[i].regionHandle != -1 && g_stageRegions.IsRegionMarked(this->items[i].regionHandle) != 0) {
			switch (phase) {
			case 0:
				if (this->items[i].model != NULL) {
					PushMatrix();
					SetTranslateTransformedCoord(&this->items[i].translation.x);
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
						SetTranslateTransformedCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].model->Animate(this->items[i].motion, this->items[i].frame);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						this->items[i].visibility = TestModelVisible((this->items[i].model), &this->items[i].depth);
						if (this->items[i].visibility != 2 && this->items[i].visibility != 3) {
							this->items[i].visible = 1;
						}
						PopMatrix();
					} else {
						PushMatrix();
						SetTranslateTransformedCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						this->items[i].model->Animate(this->items[i].motions[0], this->items[i].frameACopy);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].visibility = TestModelVisible((this->items[i].model), &this->items[i].depth);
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
								this->items[i].model->stage1AlphaOffset = this->items[i].regionValue;
								if (this->items[i].record.flags & 0x40000000) {
									for (UINT k = 0; k < this->items[i].model->matrixCount; k++) {
										PushMatrix();
										SetTranslateTransformedCoord(this->items[i].model->meshes[k].nodeMatrix.m);
										IdentityRotate();
										TranslateTransformed(this->items[i].model->meshes[k].nodeMatrix.m);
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
										this->items[i].secondModel->stage1AlphaOffset = this->items[i].regionValue;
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
							this->items[i].model->stage1AlphaOffset = this->items[i].regionValue;
							if (this->items[i].record.flags & 0x40000000) {
								for (UINT k = 0; k < this->items[i].model->matrixCount; k++) {
									PushMatrix();
									SetTranslateTransformedCoord(this->items[i].model->meshes[k].nodeMatrix.m);
									IdentityRotate();
									TranslateTransformed(this->items[i].model->meshes[k].nodeMatrix.m);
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
									this->items[i].secondModel->stage1AlphaOffset = this->items[i].regionValue;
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
						SetTranslateTransformedCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].model->Animate(this->items[i].motion, this->items[i].frame);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						this->items[i].visibility = TestModelVisible((this->items[i].model), &this->items[i].depth);
						if (this->items[i].visibility != 2 && this->items[i].visibility != 3) {
							this->items[i].visible = 1;
						}
						PopMatrix();
					} else {
						PushMatrix();
						SetTranslateTransformedCoord(&this->items[i].translation.x);
						RotateCoord(this->items[i].rotation, 0);
						ScaleCoord(this->items[i].placement.scale);
						this->items[i].model->Animate(this->items[i].motions[0], this->items[i].frameACopy);
						PopMatrix();
						PushMatrix();
						LoadMatrix(this->items[i].model->matrices->m);
						StoreMatrix(this->items[i].poseMatrix);
						this->items[i].visibility = TestModelVisible((this->items[i].model), &this->items[i].depth);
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
void CStageObjectSet::UpdateKind0Item(UINT index) {
	switch (this->items[index].state) {
	case 0:
		this->items[index].touching_MAYBE = 0;
		this->items[index].state = 3;
		if (this->items[index].record.effectKey != -1) {
			CEffectManager * tags = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (tags != NULL) {
				switch (this->items[index].record.modelKey) {
				case 0xC1B:
					this->items[index].handles[0] = tags->CreateEffect(this->items[index].record.effectKey, &this->items[index].translation, NULL);
					this->items[index].handles[1] = tags->CreateEffect(this->items[index].record.effectKey, &this->items[index].translation, NULL);
					break;
				case 0x852:
					this->items[index].handles[0] = tags->CreateEffect(this->items[index].record.effectKey, &this->items[index].aheadPoint, &this->items[index].facing);
					tags->RestartEffect(this->items[index].handles[0], 1);
					break;
				}
			}
		}
		if (this->items[index].record.collisionKey != -1 && this->items[index].collisionFile != NULL) {
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&this->items[index].translation.x);
			RotateCoord(this->items[index].rotation, 0);
			ScaleCoord(this->items[index].placement.scale);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			PopMatrix();
		}
		this->items[index].frame = this->items[index].record.startFrame;
		this->items[index].regionHandle = g_stageRegions.FindRegion(&this->items[index].translation, this->items[index].regionHandle);
		this->items[index].regionValue = g_stageRegions.GetRegionValue(&this->items[index].translation, this->items[index].regionHandle);
	case 3:
		if (this->items[index].regionHandle == -1) {
			this->items[index].regionHandle = g_stageRegions.FindRegion(&this->items[index].translation, -1);
			this->items[index].regionValue = g_stageRegions.GetRegionValue(&this->items[index].translation, this->items[index].regionHandle);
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
				SetTranslateTransformedCoord(&this->items[index].translation.x);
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
			CEffectManager * tags = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (this->items[index].motion != NULL && tags != NULL) {
				D3DVECTOR v;
				v.x = 0.0f;
				v.y = 0.0f;
				v.z = 0.0f;
				this->items[index].model->Animate(this->items[index].motion, this->items[index].frame);
				PushMatrix();
				SetTranslateTransformedCoord(&this->items[index].translation.x);
				RotateCoord(this->items[index].rotation, 0);
				ScaleCoord(this->items[index].placement.scale);
				MultiMatrix(this->items[index].model->matrices->m);
				switch (this->items[index].record.modelKey) {
				case 0xC1B:
					PushMatrix();
					v.x = -3.0f;
					v.y = -14.0f;
					v.z = -7.0f;
					SetTranslateTransformedCoord(&v.x);
					v.x = 0.0f;
					v.y = 0.0f;
					v.z = 0.0f;
					TransformVertex(&v.x, &v.x);
					if (this->items[index].handles[0] != -1) {
						tags->SetDirection(this->items[index].handles[0], &v);
					}
					PopMatrix();
					PushMatrix();
					v.x = -3.0f;
					v.y = -14.0f;
					v.z = 7.0f;
					SetTranslateTransformedCoord(&v.x);
					v.x = 0.0f;
					v.y = 0.0f;
					v.z = 0.0f;
					TransformVertex(&v.x, &v.x);
					if (this->items[index].handles[1] != -1) {
						tags->SetDirection(this->items[index].handles[1], &v);
					}
					PopMatrix();
					break;
				case 0x852:
					if (2.0f <= this->items[index].frame && this->items[index].frame < 25.0f) {
						if (this->items[index].touching_MAYBE == 0) {
							tags->RestartEffect(this->items[index].handles[0], 0);
							this->items[index].touching_MAYBE = 1;
						}
					} else if (this->items[index].touching_MAYBE != 0) {
						tags->RestartEffect(this->items[index].handles[0], 1);
						this->items[index].touching_MAYBE = 0;
					}
					break;
				}
				PopMatrix();
			}
		}
		break;
	}
	if (this->items[index].colliders != NULL) {
		if (this->items[index].motion != NULL) {
			this->items[index].model->Animate(this->items[index].motion, this->items[index].frame);
		}
		PushMatrix();
		SetTranslateTransformedCoord(&this->items[index].translation.x);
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
		for (UINT k = 0; k < this->items[index].colliderCount; k++) {
			g_collisionManager.TransformRail(this->items[index].colliders[k]);
		}
		PopMatrix();
	}
}

// Address: 0x000B6ED0
// Updates an item of kind 1 (model 0x86E). Runs the model's two motions, poses the model with the first and the
// collision object at the second's frame from before this call, and registers it.
void CStageObjectSet::UpdateKind1Item(UINT index) {
	this->items[index].frameACopy = this->items[index].frames[0];
	this->items[index].frame = this->items[index].frames[1];
	switch (this->items[index].state) {
	case 0:
		this->items[index].frame = 0;
		this->items[index].state = 3;
		if (this->items[index].record.collisionKey != -1 && this->items[index].collisionFile != NULL) {
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&this->items[index].translation.x);
			RotateCoord(this->items[index].rotation, 0);
			ScaleCoord(this->items[index].placement.scale);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			g_collisionManager.PoseObject(this->items[index].collisionObject);
			PopMatrix();
		}
		this->items[index].regionHandle = g_stageRegions.FindRegion(&this->items[index].translation, this->items[index].regionHandle);
		this->items[index].regionValue = g_stageRegions.GetRegionValue(&this->items[index].translation, this->items[index].regionHandle);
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
	SetTranslateTransformedCoord(&this->items[index].translation.x);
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
	if (action == NULL || action->ready_MAYBE != 0) {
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
	&CStageObjectSet::UpdateKind0Item,
	&CStageObjectSet::UpdateKind1Item
};

struct PlacementList;
struct ObjectiveGroupRecord;
struct SprayMemberRecords;
struct TagTargetRecords;
struct HoverRecords;
struct PathRecords;
void MakeFlockBirds_MAYBE(CFlock * owner);
void __cdecl MakePlacements(CActBase * parent, PlacementList * param);
void __cdecl MakePlacedEffects(CActBase * parent, PlacementList * param);
void __cdecl MakeGlowProps_MAYBE(CActBase * lpParent, PlacementList * record);
void __cdecl MakePlaceList(CActBase * parent, MissionRecord * record);
void MakeAnimationSet(CActBase * lpParent);
void __cdecl MakeObjectiveGroup(CFlock * owner, ObjectiveGroupRecord * record);
void __cdecl MakeSprayMembers(CFlock * owner, SprayMemberRecords * record);
void __cdecl MakeTagTargets(CFlock * owner, TagTargetRecords * record);
void __cdecl MakeObjectChain(CFlock * owner, HoverRecords * record);
void __cdecl MakeHoverMembers(CFlock * owner, HoverRecords * record);
void __cdecl MakeStateMachine(CFlock * object, MissionRecord * record);
void __cdecl MakeComponent(CFlock * object, MissionRecord * record);
void __cdecl MakeWalker(CFlock * object, MissionRecord * record);
void __cdecl MakeAnimMachine(CFlock * owner, MissionRecord * record);
void __cdecl MakeThrowingWalker(CFlock * owner, MissionRecord * record);
void __cdecl MakeBounceMachine(CFlock * owner, MissionRecord * record);
void __cdecl MakeAimingWalker(CFlock * owner, MissionRecord * record);
void __cdecl MakeManikin(CFlock * object, MissionRecord * record);
void __cdecl MakePaintWalker_MAYBE(CFlock * object, MissionRecord * record);
void __cdecl MakeSprayer(CFlock * object, MissionRecord * record);
void __cdecl MakeTagWalker_MAYBE(CFlock * owner, MissionRecord * record);
void __cdecl MakePathGroup(CFlock * owner, PathRecords * record);
void MakeFlock(CFlock * owner);
void MakeBirdRoute(CFlock * owner);
void MakeHiddenBirds_MAYBE(CFlock * owner);
void CreateFlock(CFlock * owner);
void __cdecl MakeEffectSequence(CFlock * owner);

// Address: 0x00215D68
// Makers of the mission objects by kind. Those that take other records are cast.
MissionSpawnFunc g_missionSpawnFuncs[29] = {
	(MissionSpawnFunc)MakeBirdRoute,
	MakeBounceMachine,
	MakePaintWalker_MAYBE,
	(MissionSpawnFunc)CreateFlock,
	(MissionSpawnFunc)MakeFlock,
	(MissionSpawnFunc)MakeHiddenBirds_MAYBE,
	MakeAimingWalker,
	MakeThrowingWalker,
	MakeTagWalker_MAYBE,
	MakeWalker,
	MakeAnimMachine,
	MakeComponent,
	MakeSprayer,
	(MissionSpawnFunc)MakeEffectSequence,
	0,
	(MissionSpawnFunc)MakeObjectiveGroup,
	(MissionSpawnFunc)MakePathGroup,
	(MissionSpawnFunc)MakePlacements,
	(MissionSpawnFunc)MakePlaceList,
	MakeStateMachine,
	(MissionSpawnFunc)MakeAnimationSet,
	(MissionSpawnFunc)MakeGlowProps_MAYBE,
	(MissionSpawnFunc)MakeTagTargets,
	MakeManikin,
	(MissionSpawnFunc)MakeHoverMembers,
	(MissionSpawnFunc)MakeObjectChain,
	(MissionSpawnFunc)MakePlacedEffects,
	(MissionSpawnFunc)MakeSprayMembers,
	(MissionSpawnFunc)MakeFlockBirds_MAYBE   // kind 28, on the Xbox read from the next global, g_eventCallbacks_MAYBE
};

// Address: 0x00215DD8
void (__cdecl * g_eventCallbacks_MAYBE[1])(CFlock * owner) = {
	MakeFlockBirds_MAYBE
};

extern float g_unitZ[4];
// Address: 0x00215DDC
float g_unitZ[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
