#include <string.h>
#include "CTumblingStageObjects.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

inline void CTumblingStageObjects::Exec0Event() {
	this->Exec0Default();
}

inline void CTumblingStageObjects::Exec1Event() {
	this->Exec1Default();
}

inline void CTumblingStageObjects::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

inline void CTumblingStageObjects::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000AB2A0
CTumblingStageObjects::CTumblingStageObjects(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count)
	: CActBase(lpParent, ActID, Flags) {
	BOOL ok = TRUE;
	if (placements == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		ok = FALSE;
	}
	if (ok) {
		this->count = count;
		this->objects = NULL;
		this->objects = new TumblingObject[count];
		if (this->objects == NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			ok = FALSE;
		}
	}
	if (ok) {
		memset(this->objects, 0, count * sizeof(TumblingObject));
		for (UINT i = 0; i < count; i++) {
			this->objects[i].placement = placements[i];
			UINT file = placements[i].id >> 10;
			if (file < 5) {
				this->objects[i].fileIndex = file + 1;
			} else {
				this->objects[i].fileIndex = 0;
			}
			UINT entry = placements[i].id - (file << 10);
			TumblingObjectRecord * table = (TumblingObjectRecord *)FileGet(eFILETYPE_STAGEOBJ, this->objects[i].fileIndex, eSTAGEOBJDATA_RECORDS, eSTAGEOBJRECORDS_TUMBLING);
			this->objects[i].data = table[entry];
			this->objects[i].regionVisible = 0;
			this->objects[i].inView = 1;
			this->objects[i].drawn = 1;
			this->objects[i].model = NULL;
			this->objects[i].collider.parts = NULL;
			this->objects[i].regionHandle = -1;
			this->objects[i].lightValue = 0;
			this->objects[i].trailEffectHandle = -1;
			for (int j = 0; j < 3; j++) {
				this->objects[i].angles[j] = 0;
				this->objects[i].scale[j] = 1.0f;
			}
			this->objects[i].position.x = 0.0f;
			this->objects[i].position.y = 0.0f;
			this->objects[i].position.z = 0.0f;
			this->objects[i].spinAngle = 0;
			this->objects[i].velocity.x = 0.0f;
			this->objects[i].velocity.y = 0.0f;
			this->objects[i].velocity.z = 0.0f;
			this->objects[i].state = STATE_SET_UP;
			this->objects[i].fallFrames = 0;
			this->objects[i].flags = 0;
			this->objects[i].alpha = 0xFF;
			this->objects[i].radius = 0.0f;
			this->objects[i].soundHandle = -1;
			this->objects[i].childActID = (eACTID)0;
			this->objects[i].model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, this->objects[i].fileIndex, eSTAGEOBJDATA_MODEL, this->objects[i].data.modelKey);
			if (this->objects[i].model != NULL) {
				this->objects[i].radius = this->objects[i].model->meshes->sphere.radius;
			}
			this->objects[i].collider.parts = new ColliderSpherePart;
			this->objects[i].collider.parts->type = eCOLLIDERTYPE_OBJECT;
			this->objects[i].collider.parts->subtype = 0;
			if (this->objects[i].data.flags & RECORD_MODEL_RADIUS) {
				this->objects[i].collider.parts->sphere.radius = this->objects[i].radius * 1.5f;
			} else {
				this->objects[i].collider.parts->sphere.radius = this->objects[i].data.colliderRadius;
			}
			this->objects[i].collider.partCnt = 1;
			CActBase * mission = g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
			if (this->objects[i].data.modelKey == 0x43E || this->objects[i].data.modelKey == 0xC71) {
				StageObjectSpawn spawn;
				spawn.placement = this->objects[i].placement;
				spawn.placement.position.y = spawn.placement.position.y + 5.5656f;
				spawn.placement.id = this->objects[i].data.modelKey == 0x43E ? 0x12 : 0x822;
				spawn.kind = eSTAGEOBJECT_BOUNCING;
				if (mission != NULL) {
					this->objects[i].childActID = MakeStageObjects(this, eSTAGEOBJECT_BOUNCING, &spawn, 1);
				}
			}
		}
	}
}

// Address: 0x000AB670
CTumblingStageObjects::~CTumblingStageObjects() {
	if (this->objects != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			if (this->objects[i].childActID != 0) {
				CActBase * child = g_lpActMan->GetAction(this->objects[i].childActID);
				if (child != NULL) {
					child->SetDelete(child);
					child->SetDeleteChild(child->m_lpChild);
				}
			}
			if (this->objects[i].collider.parts != NULL) {
				delete this->objects[i].collider.parts;
			}
		}
		delete[] this->objects;
	}
}

// Address: 0x000AB740
// States: 0 sets an object up, 1 waits to be hit, 3 falls and spins until it comes to rest, 8 slides to a stop
void CTumblingStageObjects::Exec0Default() {
	D3DVECTOR forward;
	forward.x = 1.0f;
	forward.y = 0.0f;
	forward.z = 0.0f;
	TICK_EVERY(this);
	// Resting objects (0 and 1) are handled once a frame, moving ones (3 and 8) every tick
	for (UINT i = 0; i < this->count; i++) {
		switch (this->objects[i].state) {
		case STATE_SET_UP:
			if (!g_frame) {
				break;
			}
			this->objects[i].state = (this->objects[i].data.flags & RECORD_PART) ? STATE_WAIT_HIDDEN : STATE_REST;
			for (int j = 0; j < 3; j++) {
				if (!(this->objects[i].data.flags & RECORD_NO_HEADING)) {
					this->objects[i].angles[j] = this->objects[i].placement.angles[j];
				} else {
					this->objects[i].angles[j] = 0;
				}
				this->objects[i].scale[j] = this->objects[i].placement.scale[j];
			}
			this->objects[i].position.x = this->objects[i].placement.position.x;
			this->objects[i].position.y = this->objects[i].placement.position.y;
			this->objects[i].position.z = this->objects[i].placement.position.z;
			this->objects[i].trailDirection.x = 0.0f;
			this->objects[i].trailDirection.y = 0.0f;
			this->objects[i].trailDirection.z = 0.0f;
			this->objects[i].spinAngle = 0;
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
			this->objects[i].visibility = eMODELVISIBILITY_FULL;
			this->objects[i].query.mask = eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_WALL | eSURFACE_STEP;
			this->objects[i].depth = 0.0f;
			if (this->objects[i].collider.parts != NULL) {
				this->objects[i].collider.parts->sphere.centre.x = this->objects[i].previous.x;
				this->objects[i].collider.parts->sphere.centre.y = this->objects[i].previous.y;
				this->objects[i].collider.parts->sphere.centre.z = this->objects[i].previous.z;
				this->objects[i].collider.parts->velocity = this->objects[i].velocity;
				this->objects[i].sphereQuery.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
				this->objects[i].sphereQuery.mask1 = 0x800;
				this->objects[i].sphereQuery.collider = &this->objects[i].collider;
			}
			this->objects[i].regionHandle = g_stageRegions.FindRegion(&this->objects[i].position, this->objects[i].regionHandle);
			this->objects[i].lightValue = g_stageRegions.GetLightValue(&this->objects[i].position, this->objects[i].regionHandle);
		case STATE_REST:
			if (!g_frame) {
				break;
			}
			if (this->objects[i].regionVisible != 0 && this->objects[i].inView != 0 && this->objects[i].collider.parts != NULL) {
				g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
				g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
			}
			break;
		case STATE_FALL:
			if (g_frame) {
				*TickRest(&this->objects[i], 2) = 0.0f;   // lets Exec1Default apply the ground friction once this frame
			}
			this->objects[i].velocity.y = this->objects[i].velocity.y - this->objects[i].data.gravity * g_step;
			if (this->objects[i].velocity.y < -1.5f) {
				this->objects[i].velocity.y = -1.5f;
			}
			this->objects[i].position.x = this->objects[i].velocity.x * g_step + this->objects[i].position.x;
			this->objects[i].position.y = this->objects[i].velocity.y * g_step + this->objects[i].position.y;
			this->objects[i].position.z = this->objects[i].velocity.z * g_step + this->objects[i].position.z;
			if (this->objects[i].trailEffectHandle != -1) {
				CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effects != NULL) {
					D3DVECTOR direction;
					PushMatrix();
					TranslateCoord(&this->objects[i].position);
					RotateCoord(this->objects[i].angles, 0);
					TransformVertex(&direction, &this->objects[i].data.trailOffset);
					effects->SetPosition(this->objects[i].trailEffectHandle, &direction);
					TransformVertex(&direction, &this->objects[i].trailDirection);
					effects->SetDirection(this->objects[i].trailEffectHandle, &direction);
					PopMatrix();
					this->objects[i].trailDirection.y = this->objects[i].trailDirection.y + 0.1f * g_step;
					if (this->objects[i].trailDirection.y > 2.0f) {
						this->objects[i].trailDirection.y = 2.0f;
					}
				}
			}
			// at rest, by how far it moved this tick
			if (FAbs(this->objects[i].previous.x - this->objects[i].position.x) <= 0.1f * g_step
				&& FAbs(this->objects[i].previous.y - this->objects[i].position.y) <= 0.005f * g_step
				&& FAbs(this->objects[i].previous.z - this->objects[i].position.z) <= 0.1f * g_step
				&& (this->objects[i].flags & FLAG_TILTED)) {
				this->objects[i].velocity.x = 0.0f;
				this->objects[i].velocity.y = 0.0f;
				this->objects[i].velocity.z = 0.0f;
				if (!(this->objects[i].data.flags & RECORD_NO_HEADING) && !(this->objects[i].data.flags & RECORD_NO_SLIDE)) {
					this->objects[i].state = STATE_SLIDE;
				} else {
					this->objects[i].state = STATE_REST;
				}
				this->objects[i].flags &= ~FLAG_TILTED;
				if (g_stageObjectRng.get() > 0.5f) {
					// a defect: stays for the next object that comes to rest in this frame,
					// and is turned in place below
					forward.x = -1.0f;
					this->objects[i].spinSpeed = -5.0f;
				} else {
					this->objects[i].spinSpeed = 5.0f;
				}
				PushMatrix();
				RotateCoord(this->objects[i].angles, 0);
				TransformVertex(&forward, &forward);
				PopMatrix();
				this->objects[i].velocity.x = forward.x * 0.1f;
				this->objects[i].velocity.z = forward.z * 0.1f;
				if (this->objects[i].trailEffectHandle != -1) {
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						effects->StopEmission(this->objects[i].trailEffectHandle);
						this->objects[i].trailEffectHandle = -1;
					}
				}
			}
			if (this->objects[i].tiltsLeft > 1) {
				this->objects[i].angles[0] = AddTurn(this->objects[i].angles[0], TickWhole(TickRest(&this->objects[i], 0), 0x1C71));
			} else {
				this->objects[i].angles[0] = AddTurn(this->objects[i].angles[0], TickWhole(TickRest(&this->objects[i], 0), 0xE38));
			}
			// tilts are counted in frames
			if (g_frame && this->objects[i].angles[0] >= (int)(this->objects[i].data.tiltAngle * 182.04445f)) {
				this->objects[i].tiltsLeft--;
				if (this->objects[i].tiltsLeft <= 0) {
					this->objects[i].flags |= FLAG_TILTED;
					this->objects[i].angles[0] = (int)(this->objects[i].data.tiltAngle * 182.04445f);
				}
			}
			this->objects[i].previous.x = this->objects[i].position.x;
			this->objects[i].previous.y = this->objects[i].position.y;
			this->objects[i].previous.z = this->objects[i].position.z;
			g_collisionManager.makeAABB(&this->objects[i].query.bounds, &this->objects[i].previous, 1, this->objects[i].collider.parts->sphere.radius);
			g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
			this->objects[i].collider.parts->sphere.centre.x = this->objects[i].previous.x;
			this->objects[i].collider.parts->sphere.centre.y = this->objects[i].previous.y;
			this->objects[i].collider.parts->sphere.centre.z = this->objects[i].previous.z;
			this->objects[i].collider.parts->velocity = this->objects[i].velocity;
			g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
			g_collisionManager.addQuery(&this->objects[i].query, -1);
			break;
		case STATE_SLIDE:
			this->objects[i].position.x = this->objects[i].velocity.x * g_step + this->objects[i].position.x;
			this->objects[i].position.z = this->objects[i].velocity.z * g_step + this->objects[i].position.z;
			this->objects[i].spinAngle += TickWhole(TickRest(&this->objects[i], 1), this->objects[i].spinSpeed * 182.04445f);
			this->objects[i].velocity.x = this->objects[i].velocity.x - this->objects[i].velocity.x * TickApproach(0.01f);
			this->objects[i].velocity.z = this->objects[i].velocity.z - this->objects[i].velocity.z * TickApproach(0.01f);
			this->objects[i].spinSpeed = this->objects[i].spinSpeed - this->objects[i].spinSpeed * TickApproach(0.01f);
			if (FAbs(this->objects[i].velocity.x) <= 0.02f && FAbs(this->objects[i].velocity.z) <= 0.02f) {
				this->objects[i].velocity.x = 0.0f;
				this->objects[i].velocity.y = 0.0f;
				this->objects[i].velocity.z = 0.0f;
				this->objects[i].state = STATE_REST;
			}
			this->objects[i].previous.x = this->objects[i].position.x;
			this->objects[i].previous.y = this->objects[i].position.y;
			this->objects[i].previous.z = this->objects[i].position.z;
			g_collisionManager.makeAABB(&this->objects[i].query.bounds, &this->objects[i].previous, 1, this->objects[i].collider.parts->sphere.radius);
			g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
			this->objects[i].collider.parts->sphere.centre.x = this->objects[i].previous.x;
			this->objects[i].collider.parts->sphere.centre.y = this->objects[i].previous.y;
			this->objects[i].collider.parts->sphere.centre.z = this->objects[i].previous.z;
			this->objects[i].collider.parts->velocity = this->objects[i].velocity;
			g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
			g_collisionManager.addQuery(&this->objects[i].query, -1);
			break;
		case STATE_WAIT_HIDDEN:
			if (this->objects[i].flags & FLAG_THROWN) {
				this->objects[i].regionHandle = g_stageRegions.FindRegion(&this->objects[i].position, this->objects[i].regionHandle);
				this->objects[i].lightValue = g_stageRegions.GetLightValue(&this->objects[i].position, this->objects[i].regionHandle);
				this->objects[i].state = STATE_FALL;
			}
			break;
		}
	}
}

// Address: 0x000AC0B0
// Reacts to contacts: a player's touch throws the object, and stage hits push it out and bounce it
void CTumblingStageObjects::Exec1Default() {
	ColliderResult * hit;
	void * found;
	for (UINT i = 0; i < this->count; i++) {
		if (this->objects[i].data.flags & RECORD_PART) {
			// once a frame, as a tick's draw may be skipped
			if (g_frame) {
				if (this->objects[i].state == STATE_FALL && this->objects[i].drawn == 0) {
					this->objects[i].state = STATE_GONE;
				}
				this->objects[i].drawn = 0;
				this->objects[i].regionVisible = 0;
			}
		} else {
			switch (this->objects[i].state) {
			case STATE_FALL:
			case STATE_SLIDE: {
				// a player throws it at most once a frame, the stage is checked every tick
				ColliderResult * hit = g_frame ? (ColliderResult *)this->objects[i].sphereQuery.results : NULL;
				while (hit != NULL) {
					if (hit->otherType == eCOLLIDERTYPE_PLAYER || hit->otherType == eCOLLIDERTYPE_ENEMY) {
						float n = vNorm(&hit->otherVelocity);
						if (n > 0.01f) {
							if (*(int *)&hit->normal.x != FLOAT_INDEFINITE) {
								this->objects[i].velocity.x = n * hit->normal.x * -2.0f;
								if (this->objects[i].velocity.x >= 1.7f) {
									this->objects[i].velocity.x = 1.7f;
								}
							}
							if (*(int *)&hit->normal.y != FLOAT_INDEFINITE) {
								if (!(this->objects[i].data.flags & (RECORD_NO_SLIDE | RECORD_MODEL_RADIUS))) {
									this->objects[i].velocity.y = n * 0.5f;
									this->objects[i].tiltsLeft = 2;
								} else {
									this->objects[i].velocity.y = n * 0.7f;
									this->objects[i].tiltsLeft = rint(this->objects[i].velocity.y / this->objects[i].data.gravity * 0.25f);
								}
								if (this->objects[i].velocity.y >= 1.5f) {
									this->objects[i].velocity.y = 1.5f;
								}
							}
							if (*(int *)&hit->normal.z != FLOAT_INDEFINITE) {
								this->objects[i].velocity.z = n * hit->normal.z * -2.0f;
								if (this->objects[i].velocity.z >= 1.7f) {
									this->objects[i].velocity.z = 1.7f;
								}
							}
							this->objects[i].flags &= ~FLAG_TILTED;
							this->objects[i].hitSpeed = n * 0.7f;
							if (!(this->objects[i].data.flags & RECORD_NO_HEADING)) {
								this->objects[i].angles[1] = ATan(-hit->normal.x, -hit->normal.z);
							}
							this->objects[i].spinAngle = 0;
							this->objects[i].state = STATE_FALL;
							this->objects[i].flags |= FLAG_TOUCHED;
							if (this->objects[i].data.soundCue != -1) {
								this->objects[i].soundHandle = PlayObjectSound(this->objects[i].fileIndex, 0, this->objects[i].data.soundCue, &this->objects[i].position, this->objects[i].soundHandle);
							}
						}
						break;
					}
					hit = hit->next;
				}
				this->objects[i].flags &= ~FLAG_TOUCHED;
				if (this->objects[i].query.results.stageResultCnt > 0 || this->objects[i].query.results.objectResultCnt > 0) {
					if (g_collisionManager.TraceSphere(&this->objects[i].query.results, &this->objects[i].previous, this->objects[i].collider.parts->sphere.radius, &this->objects[i].traceHits, eSURFACEMASK_ALL, -1)) {
						CollisionPlane plane;
						if (PickContact(&this->objects[i].traceHits, &found)) {
							SegmentObjectHit * contact = (SegmentObjectHit *)found;
							D3DVECTOR in;
							D3DVECTOR out;
							MakePlane(&plane, &contact->vertices[0], &contact->vertices[1], &contact->vertices[2]);
							if (vDot(&plane.normal, &this->objects[i].velocity) < 0.0f) {
								in.x = this->objects[i].velocity.x + contact->point.x;
								in.y = this->objects[i].velocity.y + contact->point.y;
								in.z = this->objects[i].velocity.z + contact->point.z;
								DistanceToPlane(&out, &in, &plane);
								this->objects[i].velocity.x = ((out.x - in.x) + (out.x - in.x) + in.x) - contact->point.x;
								if (this->objects[i].state == STATE_FALL) {
									this->objects[i].velocity.y = ((out.y - in.y) * (2.0f - this->objects[i].data.gravity * 5.0f) + in.y) - contact->point.y;
								}
								this->objects[i].velocity.z = ((out.z - in.z) + (out.z - in.z) + in.z) - contact->point.z;
							}
							this->objects[i].position.x = contact->offset.x + this->objects[i].position.x;
							if (this->objects[i].state == STATE_FALL) {
								this->objects[i].position.y = contact->offset.y + this->objects[i].position.y;
							}
							this->objects[i].position.z = contact->offset.z + this->objects[i].position.z;
						} else {
							SegmentStageHit * contact = (SegmentStageHit *)found;
							D3DVECTOR in;
							D3DVECTOR out;
							MakePlane(&plane, &contact->vertices[0], &contact->vertices[1], &contact->vertices[2]);
							if (vDot(&plane.normal, &this->objects[i].velocity) < 0.0f) {
								in.x = this->objects[i].velocity.x + contact->point.x;
								in.y = this->objects[i].velocity.y + contact->point.y;
								in.z = this->objects[i].velocity.z + contact->point.z;
								DistanceToPlane(&out, &in, &plane);
								this->objects[i].velocity.x = ((out.x - in.x) + (out.x - in.x) + in.x) - contact->point.x;
								if (this->objects[i].state == STATE_FALL) {
									this->objects[i].velocity.y = ((out.y - in.y) * (2.0f - this->objects[i].data.gravity * 5.0f) + in.y) - contact->point.y;
								}
								this->objects[i].velocity.z = ((out.z - in.z) + (out.z - in.z) + in.z) - contact->point.z;
							}
							this->objects[i].position.x = contact->offset.x + this->objects[i].position.x;
							if (this->objects[i].state == STATE_FALL) {
								this->objects[i].position.y = contact->offset.y + this->objects[i].position.y;
							}
							this->objects[i].position.z = contact->offset.z + this->objects[i].position.z;
						}
						// ground friction, on the first tick of the frame that touches
						if (this->objects[i].state == 3 && (g_step == 1.0f || *TickRest(&this->objects[i], 2) == 0.0f)) {
							*TickRest(&this->objects[i], 2) = 1.0f;
							this->objects[i].velocity.x = this->objects[i].velocity.x - this->objects[i].data.friction * this->objects[i].velocity.x;
							this->objects[i].velocity.z = this->objects[i].velocity.z - this->objects[i].data.friction * this->objects[i].velocity.z;
						}
					}
				}
				this->objects[i].lastPosition = this->objects[i].previous;
				break;
			}
			case STATE_REST: {
				if (g_frame && this->objects[i].regionVisible != 0 && this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN) {
					hit = this->objects[i].sphereQuery.results;
					while (hit != NULL) {
						if (hit->otherType == eCOLLIDERTYPE_PLAYER || hit->otherType == eCOLLIDERTYPE_ENEMY) {
							float n = vNorm(&hit->otherVelocity);
							if (n > 0.01f) {
								if (*(int *)&hit->normal.x != FLOAT_INDEFINITE) {
									this->objects[i].velocity.x = n * hit->normal.x * -2.0f;
									if (this->objects[i].velocity.x >= 1.7f) {
										this->objects[i].velocity.x = 1.7f;
									}
								}
								if (*(int *)&hit->normal.y != FLOAT_INDEFINITE) {
									if (!(this->objects[i].data.flags & (RECORD_NO_SLIDE | RECORD_MODEL_RADIUS))) {
										this->objects[i].velocity.y = n * 0.5f;
										this->objects[i].tiltsLeft = 1;
									} else {
										this->objects[i].velocity.y = n;
										this->objects[i].tiltsLeft = rint(this->objects[i].velocity.y / this->objects[i].data.gravity * 0.25f);
									}
									if (this->objects[i].velocity.y >= 1.5f) {
										this->objects[i].velocity.y = 1.5f;
									}
								}
								if (*(int *)&hit->normal.z != FLOAT_INDEFINITE) {
									this->objects[i].velocity.z = n * hit->normal.z * -2.0f;
									if (this->objects[i].velocity.z >= 1.7f) {
										this->objects[i].velocity.z = 1.7f;
									}
								}
								this->objects[i].hitSpeed = n * 0.7f;
								if (!(this->objects[i].data.flags & RECORD_NO_HEADING)) {
									this->objects[i].angles[1] = ATan(-hit->normal.x, -hit->normal.z);
								}
								this->objects[i].spinAngle = 0;
								this->objects[i].flags &= ~FLAG_TILTED;
								this->objects[i].flags |= FLAG_TOUCHED;
								this->objects[i].state = STATE_FALL;
								if (!(this->objects[i].flags & FLAG_TRAIL) && this->objects[i].data.trailEffect != -1) {
									D3DVECTOR place;
									PushMatrix();
									TranslateCoord(&this->objects[i].position);
									RotateCoord(this->objects[i].angles, 0);
									TransformVertex(&place, &this->objects[i].data.trailOffset);
									PopMatrix();
									CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
									if (effects != NULL) {
										this->objects[i].trailEffectHandle = effects->CreateEffect(this->objects[i].data.trailEffect, &place, NULL);
									}
									this->objects[i].flags |= FLAG_TRAIL;
								}
								if (this->objects[i].data.soundCue != -1) {
									this->objects[i].soundHandle = PlayObjectSound(this->objects[i].fileIndex, 0, this->objects[i].data.soundCue, &this->objects[i].position, this->objects[i].soundHandle);
								}
							}
							break;
						}
						hit = hit->next;
					}
				}
				break;
			}
			}
			if (g_frame) {
				this->objects[i].regionVisible = 0;
				this->objects[i].drawn = 0;
				this->objects[i].inView = 0;
			}
		}
	}
}

// Address: 0x000AC950
// Phase 1 draws the visible objects, phase 2 stores their matrix and depth, phase 3 draws the stored ones with a
// fixed matrix
void CTumblingStageObjects::DrawListDefault(unsigned phase) {
	for (UINT i = 0; i < this->count; i++) {
		if (this->objects[i].regionHandle != -1 && g_stageRegions.IsVisible(this->objects[i].regionHandle) != 0) {
			this->objects[i].regionVisible = 1;
			switch (phase) {
			case eDRAWPHASE_SORTED1:
				if (this->objects[i].state != STATE_WAIT_HIDDEN && this->objects[i].state != STATE_GONE && this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN && this->objects[i].model != NULL) {
					this->objects[i].model->stage1VOffset = this->objects[i].lightValue;
					if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
						this->objects[i].model->alphaOverride = DepthFade(this->objects[i].depth);
					}
					if (this->objects[i].model->alphaOverride != 0.0f) {
						PushMatrix();
						LoadMatrix(&this->objects[i].matrix);
						this->objects[i].model->Draw(0, 0);
						PopMatrix();
					}
					if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
						this->objects[i].model->alphaOverride = -1.0f;
					}
				}
				break;
			case eDRAWPHASE_DEPTH1:
				switch (this->objects[i].state) {
				case STATE_WAIT_HIDDEN:
					this->objects[i].drawn = 1;
					break;
				case STATE_GONE:
					break;
				default:
					PushMatrix();
					TranslateCoord(&this->objects[i].position);
					if (!(this->objects[i].data.flags & RECORD_NO_HEADING)) {
						RotateCoord(this->objects[i].placement.angles, 0);
					}
					RotateCoord(this->objects[i].angles, 0);
					ScaleCoord(this->objects[i].scale);
					StoreMatrix(&this->objects[i].matrix);
					this->objects[i].visibility = GetModelVisibility(this->objects[i].model, &this->objects[i].depth);
					if (this->objects[i].data.flags & RECORD_PART) {
						if (this->objects[i].state != STATE_FALL || this->objects[i].visibility == eMODELVISIBILITY_FULL || this->objects[i].visibility == eMODELVISIBILITY_FADES) {
							this->objects[i].drawn = 1;
						}
					} else if (this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN) {
						this->objects[i].inView = 1;
					}
					PopMatrix();
					this->m_fZ = this->objects[i].depth;
					break;
				}
				break;
			case eDRAWPHASE_BLENDED1:
				switch (this->objects[i].state) {
				case STATE_WAIT_HIDDEN:
					this->objects[i].drawn = 1;
					break;
				case STATE_GONE:
					break;
				default:
					PushMatrix();
					TranslateCoord(&this->objects[i].position);
					if (!(this->objects[i].data.flags & RECORD_NO_HEADING)) {
						RotateCoord(this->objects[i].placement.angles, 0);
					}
					RotateCoord(this->objects[i].angles, 0);
					ScaleCoord(this->objects[i].scale);
					this->objects[i].visibility = GetModelVisibility(this->objects[i].model, &this->objects[i].depth);
					if (this->objects[i].data.flags & RECORD_PART) {
						if (this->objects[i].state != STATE_FALL || this->objects[i].visibility == eMODELVISIBILITY_FULL || this->objects[i].visibility == eMODELVISIBILITY_FADES) {
							this->objects[i].drawn = 1;
						}
					} else if (this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN) {
						this->objects[i].inView = 1;
					}
					if ((this->objects[i].drawn != 0 || this->objects[i].inView != 0) && this->objects[i].model != NULL) {
						this->objects[i].model->stage1VOffset = this->objects[i].lightValue;
						if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
							this->objects[i].model->alphaOverride = DepthFade(this->objects[i].depth);
						}
						if (this->objects[i].model->alphaOverride != 0.0f) {
							this->objects[i].model->Draw(0, 0);
						}
						if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
							this->objects[i].model->alphaOverride = -1.0f;
						}
					}
					PopMatrix();
					break;
				}
				break;
			}
		}
	}
}

// Address: 0x000ACCE0
// which is 1 for the object's own flags, anything else for its data record's
void CTumblingStageObjects::SetObjectFlags(UINT index, UINT which, UINT mask, BOOL set) {
	if (set) {
		switch (which) {
		case 1:
			this->objects[index].flags |= mask;
			break;
		default:
			this->objects[index].data.flags |= mask;
			break;
		}
	} else {
		switch (which) {
		case 1:
			this->objects[index].flags &= ~mask;
			break;
		default:
			this->objects[index].data.flags &= ~mask;
			break;
		}
	}
}

// Address: 0x000ACD40
void CTumblingStageObjects::ThrowObject(UINT index, UINT unused, D3DVECTOR * direction) {
	this->objects[index].velocity.x = direction->x * 0.8f;
	this->objects[index].velocity.y = direction->y * 0.6f;
	this->objects[index].velocity.z = direction->z * 0.8f;
}

inline void CTumblingStageObjects::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x0018AFA0
// Address: 0x00257C80
FRNG g_stageObjectRng;
