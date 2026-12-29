#include <string.h>
#include "CTumblingStageObjects.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

void CShatteringStageObjects::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x000AA180
CShatteringStageObjects::CShatteringStageObjects(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count)
	: CActBase(lpParent, ActID, Flags) {
	CShatteringStageObjects * self = this;
	if (placements == NULL) {
		self->SetDelete(self);
		self->SetDeleteChild(self->m_lpChild);
	} else {
		self->count = count;
		self->objects = NULL;
		self->objects = (ShatteringObject *)operator new(count * sizeof(ShatteringObject));
		if (self->objects == NULL) {
			self->SetDelete(self);
			self->SetDeleteChild(self->m_lpChild);
		} else {
			memset(self->objects, 0, count * sizeof(ShatteringObject));
			for (UINT i = 0; i < count; i++) {
				self->objects[i].placement = placements[i];
				UINT file = placements[i].id >> 10;
				if (file < 5) {
					self->objects[i].fileIndex = file + 1;
				} else {
					self->objects[i].fileIndex = 0;
				}
				UINT entry = placements[i].id - (file << 10);
				ShatteringObjectRecord * table = (ShatteringObjectRecord *)FileGet(eFILETYPE_STAGEOBJ, self->objects[i].fileIndex, 5, 1);
				self->objects[i].data = table[entry];
				self->objects[i].regionVisible = 0;
				self->objects[i].inView = 1;
				self->objects[i].model = NULL;
				self->objects[i].collider.parts = NULL;
				self->objects[i].regionHandle = -1;
				self->objects[i].lightValue = 0.0f;
				for (int j = 0; j < 3; j++) {
					self->objects[i].angles[j] = 0;
					self->objects[i].scale[j] = 1.0f;
				}
				self->objects[i].position.x = 0.0f;
				self->objects[i].position.y = 0.0f;
				self->objects[i].position.z = 0.0f;
				self->objects[i].velocity.x = 0.0f;
				self->objects[i].velocity.y = 0.0f;
				self->objects[i].velocity.z = 0.0f;
				self->objects[i].state = 0;
				self->objects[i].fallFrames = 0;
				self->objects[i].flags = 0;
				self->objects[i].alpha = 0xFF;
				self->objects[i].radius = 0.0f;
				self->objects[i].soundHandle = -1;
				self->objects[i].impactEffectHandle = -1;
				self->objects[i].trailEffectHandle = -1;
				self->objects[i].model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, self->objects[i].fileIndex, 2, self->objects[i].data.modelKey);
				if (self->objects[i].model != NULL) {
					if (self->objects[i].data.radius <= 0.0f) {
						self->objects[i].radius = self->objects[i].model->meshes->sphere.w;
					} else {
						self->objects[i].radius = self->objects[i].data.radius;
					}
				}
				self->objects[i].collider.parts = (ColliderSpherePart *)operator new(sizeof(ColliderSpherePart));
				self->objects[i].collider.parts->type = 3;
				self->objects[i].collider.parts->subtype = 0;
				self->objects[i].collider.parts->sphere.w = self->objects[i].radius;
				self->objects[i].collider.partCnt = 1;
			}
		}
	}
}

// Address: 0x000AA4B0
CShatteringStageObjects::~CShatteringStageObjects() {
	if (this->objects != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			if (this->objects[i].collider.parts != NULL) {
				delete this->objects[i].collider.parts;
			}
		}
		delete this->objects;
	}
}

// Address: 0x000AA550
// States: 0 sets a shard up, 1 waits to be hit, 3 falls, spins and fades out
void CShatteringStageObjects::Exec0Default() {
	TICK_EVERY(this);
	// Waiting shards (0 and 1) are handled once a frame, falling ones (3) move every tick
	for (UINT i = 0; i < this->count; i++) {
		switch (this->objects[i].state) {
		case 3:
			this->objects[i].velocity.y = this->objects[i].velocity.y - this->objects[i].data.gravity * g_step;
			this->objects[i].position.x = this->objects[i].velocity.x * g_step + this->objects[i].position.x;
			this->objects[i].position.y = this->objects[i].velocity.y * g_step + this->objects[i].position.y;
			this->objects[i].position.z = this->objects[i].velocity.z * g_step + this->objects[i].position.z;
			if (this->objects[i].model != NULL) {
				float vz = this->objects[i].velocity.z;
				float turnZ = vz / (this->objects[i].model->meshes->sphere.w * 6.28f) * 360.0f;
				this->objects[i].angles[0] += TickWhole(TickRest(&this->objects[i], 0), turnZ * 182.04445f);
				float turnX = this->objects[i].velocity.x * -1.0f / (this->objects[i].model->meshes->sphere.w * 6.28f) * 360.0f;
				this->objects[i].angles[2] += TickWhole(TickRest(&this->objects[i], 1), turnX * 182.04445f);
			}
			this->objects[i].previous.x = this->objects[i].position.x;
			this->objects[i].previous.y = this->objects[i].position.y;
			this->objects[i].previous.z = this->objects[i].position.z;
			g_collisionManager.makeAABB(&this->objects[i].query.bounds, &this->objects[i].previous, 1, this->objects[i].collider.parts->sphere.w);
			this->objects[i].query.mask = 0xFFFF;
			g_collisionManager.addQuery(&this->objects[i].query, -1);
			if (this->objects[i].data.trailEffect != -1) {
				CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effects != NULL) {
					D3DVECTOR direction;
					PushMatrix();
					TranslateCoord(&this->objects[i].position.x);
					RotateCoord(this->objects[i].angles, 0);
					TransformVertex(&direction.x, &this->objects[i].data.trailOffset.x);
					effects->SetPosition(this->objects[i].trailEffectHandle, &direction);
					TransformVertex(&direction.x, &this->objects[i].trailDirection.x);
					effects->SetDirection(this->objects[i].trailEffectHandle, &direction);
					PopMatrix();
					this->objects[i].trailDirection.y = this->objects[i].trailDirection.y + 0.1f * g_step;
					if (this->objects[i].trailDirection.y > 2.0f) {
						this->objects[i].trailDirection.y = 2.0f;
					}
				}
			}
			if (!g_frame) {
				break;
			}
			this->objects[i].fallFrames++;
			if (this->objects[i].position.y <= -50.0f) {
				this->objects[i].alpha -= 5;
				if (this->objects[i].alpha < 0) {
					this->objects[i].alpha = 0;
					this->objects[i].state = 4;
				}
			}
			break;
		case 0:
			if (!g_frame) {
				break;
			}
			this->objects[i].state = 1;
			for (int j = 0; j < 3; j++) {
				this->objects[i].angles[j] = this->objects[i].placement.angles[j];
				this->objects[i].scale[j] = this->objects[i].placement.scale[j];
			}
			this->objects[i].position.x = this->objects[i].placement.position.x;
			this->objects[i].position.y = this->objects[i].placement.position.y;
			this->objects[i].position.z = this->objects[i].placement.position.z;
			this->objects[i].previous.x = this->objects[i].placement.position.x;
			this->objects[i].previous.y = this->objects[i].placement.position.y;
			this->objects[i].previous.z = this->objects[i].placement.position.z;
			this->objects[i].lastPosition.x = this->objects[i].placement.position.x;
			this->objects[i].lastPosition.y = this->objects[i].placement.position.y;
			this->objects[i].lastPosition.z = this->objects[i].placement.position.z;
			this->objects[i].velocity.x = 0.0f;
			this->objects[i].velocity.y = 0.0f;
			this->objects[i].velocity.z = 0.0f;
			this->objects[i].alpha = 0xFF;
			this->objects[i].fallFrames = 0;
			this->objects[i].trailEffectHandle = -1;
			this->objects[i].impactEffectHandle = -1;
			this->objects[i].trailDirection.x = 0.0f;
			this->objects[i].trailDirection.y = 0.0f;
			this->objects[i].trailDirection.z = 0.0f;
			this->objects[i].visibility = 0;
			this->objects[i].flags &= 0x7FFFFFFF;
			this->objects[i].query.mask = 0xF;
			this->objects[i].depth = 0.0f;
			if (this->objects[i].collider.parts != NULL) {
				g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
				this->objects[i].collider.parts->sphere.x = this->objects[i].previous.x;
				this->objects[i].collider.parts->sphere.y = this->objects[i].previous.y;
				this->objects[i].collider.parts->sphere.z = this->objects[i].previous.z;
				this->objects[i].collider.parts->velocity = this->objects[i].velocity;
				this->objects[i].sphereQuery.mask2 = 1;
				this->objects[i].sphereQuery.mask1 = 0x800;
				this->objects[i].sphereQuery.collider = &this->objects[i].collider;
				g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
			}
			this->objects[i].regionHandle = g_stageRegions.FindRegion(&this->objects[i].position, this->objects[i].regionHandle);
			this->objects[i].lightValue = g_stageRegions.GetLightValue(&this->objects[i].position, this->objects[i].regionHandle);
		case 1:
			if (!g_frame) {
				break;
			}
			if (this->objects[i].regionVisible != 0 && this->objects[i].inView != 0 && this->objects[i].collider.parts != NULL) {
				g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
				this->objects[i].collider.parts->sphere.x = this->objects[i].previous.x;
				this->objects[i].collider.parts->sphere.y = this->objects[i].previous.y;
				this->objects[i].collider.parts->sphere.z = this->objects[i].previous.z;
				this->objects[i].collider.parts->velocity = this->objects[i].velocity;
				g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
			}
			break;
		}
	}
}

// Address: 0x000AAB90
// Reacts to contacts: a hit sends a waiting shard flying, a stage hit stops a falling one and retires it
void CShatteringStageObjects::Exec1Default() {
	void * found;
	for (UINT i = 0; i < this->count; i++) {
		switch (this->objects[i].state) {
		case 3:
			if (this->objects[i].query.results.stageResultCnt > 0 || this->objects[i].query.results.objectResultCnt > 0) {
				if (g_collisionManager.TraceSphere(&this->objects[i].query.results, &this->objects[i].previous, this->objects[i].collider.parts->sphere.w, &this->objects[i].traceHits, 0xFFFF, -1)) {
					if (g_collisionManager.NearestContact(&this->objects[i].traceHits, &found)) {
						SegmentObjectHit * contact = (SegmentObjectHit *)found;
						this->objects[i].position.x = contact->tri.offset.x + this->objects[i].position.x;
						this->objects[i].position.y = contact->tri.offset.y + this->objects[i].position.y;
						this->objects[i].position.z = contact->tri.offset.z + this->objects[i].position.z;
					} else {
						SegmentStageHit * contact = (SegmentStageHit *)found;
						this->objects[i].position.x = contact->offset.x + this->objects[i].position.x;
						this->objects[i].position.y = contact->offset.y + this->objects[i].position.y;
						this->objects[i].position.z = contact->offset.z + this->objects[i].position.z;
					}
					this->objects[i].velocity.x = 0.0f;
					this->objects[i].velocity.y = 0.0f;
					this->objects[i].velocity.z = 0.0f;
					this->objects[i].flags |= 0x80000000;
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL && this->objects[i].trailEffectHandle != -1) {
						effects->StopEmission(this->objects[i].trailEffectHandle);
					}
					effects->CreateEffect(this->objects[i].data.impactEffect, &this->objects[i].position, NULL);
					if (this->objects[i].data.soundCue != -1) {
						this->objects[i].soundHandle = PlayObjectSound(this->objects[i].fileIndex, 0, 0, &this->objects[i].position, this->objects[i].soundHandle);
					}
					this->objects[i].state = 4;
				}
			}
			this->objects[i].lastPosition = this->objects[i].previous;
			break;
		case 1:
			if (g_frame && this->objects[i].regionVisible != 0 && this->objects[i].inView != 0) {
				ColliderResult * hit = this->objects[i].sphereQuery.results;
				while (hit != NULL) {
					if (hit->otherType == 0 || hit->otherType == 1) {
						float n = vNorm(&hit->otherVelocity);
						if (n > 0.1f) {
							if (*(int *)&hit->normal.x != 0xFFC00000) {
								this->objects[i].velocity.x = n * hit->normal.x * -2.0f;
								if (this->objects[i].velocity.x >= 2.0f) {
									this->objects[i].velocity.x = 2.0f;
								}
							}
							if (*(int *)&hit->normal.y != 0xFFC00000) {
								this->objects[i].velocity.y = n;
								if (this->objects[i].velocity.y >= 2.0f) {
									this->objects[i].velocity.y = 2.0f;
								}
								float scatter = g_stageObjectRng.get();
								this->objects[i].velocity.y = scatter * this->objects[i].velocity.y;
							}
							if (*(int *)&hit->normal.z != 0xFFC00000) {
								this->objects[i].velocity.z = n * hit->normal.z * -2.0f;
								if (this->objects[i].velocity.z >= 2.0f) {
									this->objects[i].velocity.z = 2.0f;
								}
							}
							if (this->objects[i].data.flags & 0x80000000) {
								this->objects[i].flags |= 0x80000000;
								CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
								this->objects[i].impactEffectHandle = effects->CreateEffect(this->objects[i].data.impactEffect, &this->objects[i].position, NULL);
								this->objects[i].state = 4;
							} else {
								if (this->objects[i].data.trailEffect != -1) {
									D3DVECTOR place;
									PushMatrix();
									TranslateCoord(&this->objects[i].position.x);
									RotateCoord(this->objects[i].angles, 0);
									TransformVertex(&place.x, &this->objects[i].data.trailOffset.x);
									PopMatrix();
									CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
									if (effects != NULL) {
										this->objects[i].trailEffectHandle = effects->CreateEffect(this->objects[i].data.trailEffect, &place, NULL);
									}
								}
								this->objects[i].state = 3;
							}
							break;
						}
					}
					hit = hit->next;
				}
			}
			break;
		}
		// once a frame, as a tick's draw may be skipped
		if (g_frame) {
			this->objects[i].regionVisible = 0;
			this->objects[i].inView = 0;
		}
	}
}

// Address: 0x000AAFB0
// Phase 1 draws the visible shards, phase 2 stores their matrix and depth, phase 3 draws the stored ones
void CShatteringStageObjects::DrawListDefault(unsigned phase) {
	for (UINT i = 0; i < this->count; i++) {
		if (this->objects[i].state != 4 && this->objects[i].regionHandle != -1 && g_stageRegions.IsVisible(this->objects[i].regionHandle) != 0) {
			this->objects[i].regionVisible = 1;
			switch (phase) {
			case 3:
				if (this->objects[i].visibility != 2 && this->objects[i].visibility != 3 && this->objects[i].model != NULL) {
					this->objects[i].model->stage1VOffset = this->objects[i].lightValue;
					if (this->objects[i].visibility == 1) {
						this->objects[i].model->alphaOverride = DepthFade(this->objects[i].depth);
					}
					if (this->objects[i].model->alphaOverride != 0.0f) {
						PushMatrix();
						LoadMatrix(this->objects[i].matrix);
						this->objects[i].model->Draw(0, 0);
						PopMatrix();
					}
					if (this->objects[i].visibility == 1) {
						this->objects[i].model->alphaOverride = -1.0f;
					}
				}
				break;
			case 2:
				PushMatrix();
				TranslateCoord(&this->objects[i].position.x);
				RotateCoord(this->objects[i].angles, 0);
				ScaleCoord(this->objects[i].scale);
				StoreMatrix(this->objects[i].matrix);
				this->objects[i].visibility = GetModelVisibility(this->objects[i].model, &this->objects[i].depth);
				if (this->objects[i].visibility != 2 && this->objects[i].visibility != 3) {
					this->objects[i].inView = 1;
				}
				PopMatrix();
				this->m_fZ = this->objects[i].depth;
				break;
			case 1:
				PushMatrix();
				TranslateCoord(&this->objects[i].position.x);
				RotateCoord(this->objects[i].angles, 0);
				ScaleCoord(this->objects[i].scale);
				this->objects[i].visibility = GetModelVisibility(this->objects[i].model, &this->objects[i].depth);
				if (this->objects[i].visibility != 2 && this->objects[i].visibility != 3) {
					this->objects[i].inView = 1;
					if (this->objects[i].model != NULL) {
						this->objects[i].model->stage1VOffset = this->objects[i].lightValue;
						if (this->objects[i].visibility == 1) {
							this->objects[i].model->alphaOverride = DepthFade(this->objects[i].depth);
						}
						if (this->objects[i].model->alphaOverride != 0.0f) {
							this->objects[i].model->Draw(0, 0);
						}
						if (this->objects[i].visibility == 1) {
							this->objects[i].model->alphaOverride = -1.0f;
						}
					}
				}
				PopMatrix();
				break;
			}
		}
	}
}

inline void CShatteringStageObjects::Exec1Event() {
	this->Exec1Default();
}

inline void CShatteringStageObjects::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

inline void CShatteringStageObjects::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CShatteringStageObjects::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
