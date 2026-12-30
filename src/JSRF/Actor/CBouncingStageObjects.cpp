/* CBouncingStageObjects: loose stage objects that can be knocked around (kind 7) */

#include "CBouncingStageObjects.hpp"
#include "../Core/TickRate.hpp"

// Whether the draw list set this flag in the last 60 Hz frame. Drawing sets bit 0 and the frame's last Exec1 moves it
// to bit 1, which the later ticks read.
static inline BOOL Seen(int flag) {
	return (flag & (g_frame ? 1 : 2)) != 0;
}

static inline void SeenFrameEnd(int * flag) {
	if (g_frame) *flag = (*flag & 1) ? 2 : 0;
}
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Stage/CMotionStageObjects.hpp"

// Address: 0x000BBD10
// Makes the table of objects. If bit 3 of the flags is set, an object whose model IsSortedModel accepts gets its
// own nested set, with this set as the parent.
CBouncingStageObjects::CBouncingStageObjects(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count)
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
		this->objects = new BouncingStageObject[count];
		if (this->objects == NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			ok = FALSE;
		}
	}
	if (ok) {
		memset(this->objects, 0, count * sizeof(BouncingStageObject));
		for (UINT i = 0; i < count; i++) {
			this->objects[i].placement = placements[i];
			UINT file = placements[i].id >> 10;
			if (file < 5) {
				this->objects[i].fileIndex = file + 1;
			} else {
				this->objects[i].fileIndex = 0;
			}
			UINT entry = placements[i].id - (file << 10);
			BouncingStageRecord * table = (BouncingStageRecord *)FileGet(eFILETYPE_STAGEOBJ, this->objects[i].fileIndex, eSTAGEOBJDATA_RECORDS, eSTAGEOBJRECORDS_BOUNCING);
			this->objects[i].data = table[entry];
			if ((Flags & eACTFLAG_BLENDED1) && IsSortedModel(this->objects[i].data.modelKey)) {
				this->objects[i].active = 0;
				new CBouncingStageObjects(this, eACTID_NOTINDEXED, (eACTFLAG)(eACTFLAG_SORTED2 | eACTFLAG_NOPORTALCOPY), &placements[i], 1);
			} else {
				this->objects[i].active = 1;
				this->objects[i].regionVisible = 0;
				this->objects[i].inView = 1;
				this->objects[i].visible = 1;
				this->objects[i].model = NULL;
				this->objects[i].collider.parts = NULL;
				this->objects[i].region = -1;
				this->objects[i].lightValue = 0;
				for (int j = 0; j < 3; j++) {
					this->objects[i].angles[j] = this->objects[i].placement.angles[j];
					this->objects[i].scale[j] = this->objects[i].placement.scale[j];
				}
				this->objects[i].position.x = this->objects[i].placement.position.x;
				this->objects[i].position.y = this->objects[i].placement.position.y;
				this->objects[i].position.z = this->objects[i].placement.position.z;
				this->objects[i].velocity.x = 0.0f;
				this->objects[i].velocity.y = 0.0f;
				this->objects[i].velocity.z = 0.0f;
				this->objects[i].lift = 0;
				this->objects[i].soundHandle = -1;
				this->objects[i].state = STATE_SET_UP;
				this->objects[i].counter = 0;
				this->objects[i].flags = 0;
				this->objects[i].alpha = 0xFF;
				this->objects[i].radius = 0.0f;
				this->objects[i].model = (CModel *)FileGet(eFILETYPE_STAGEOBJ, this->objects[i].fileIndex, eSTAGEOBJDATA_MODEL, this->objects[i].data.modelKey);
				if (this->objects[i].model != NULL) {
					this->objects[i].radius = this->objects[i].model->meshes->sphere.radius * this->objects[i].placement.scale[0];
				}
				this->objects[i].collider.parts = new ColliderSpherePart;
				this->objects[i].collider.parts->type = eCOLLIDERTYPE_OBJECT;
				this->objects[i].collider.parts->subtype = 0;
				this->objects[i].collider.parts->sphere.radius = this->objects[i].radius;
				this->objects[i].collider.partCnt = 1;
			}
		}
	}
}

// Address: 0x000BCF40
// States: 0 sets the object up at its placement, 1 rests and queries its collider, 3 falls and turns toward rest, 5
// is hidden (bit 22 of the record) until bit 27 of the flags says it was hit.
//
// Original bug, kept: atRest isn't reset per object, so one that still turns keeps all later ones from resting that
// frame.
void CBouncingStageObjects::Exec0Default() {
	TICK_EVERY(this);
	int atRest = 1;
	for (UINT i = 0; i < this->count; i++) {
		if (this->objects[i].active != 0) {
			switch (this->objects[i].state) {
			case STATE_SET_UP:
				for (int j = 0; j < 3; j++) {
					if (this->objects[i].data.flags & RECORD_TURNS_FROM_PLACE) {
						this->objects[i].angles[j] = this->objects[i].placement.angles[j];
					} else {
						this->objects[i].angles[j] = 0;
					}
					this->objects[i].scale[j] = this->objects[i].placement.scale[j];
					this->objects[i].extraAngles[j] = 0;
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
				this->objects[i].counter = 0;
				this->objects[i].visibility = eMODELVISIBILITY_FULL;
				this->objects[i].query.mask = eSURFACE_FLOOR | eSURFACE_FLOOR2;
				this->objects[i].depth = 0.0f;
				if (this->objects[i].collider.parts == NULL) {
					break;
				}
				this->objects[i].collider.parts->sphere.centre.x = this->objects[i].previous.x;
				this->objects[i].collider.parts->sphere.centre.y = this->objects[i].previous.y;
				this->objects[i].collider.parts->sphere.centre.z = this->objects[i].previous.z;
				this->objects[i].collider.parts->velocity = this->objects[i].velocity;
				this->objects[i].sphereQuery.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
				this->objects[i].sphereQuery.mask1 = 0x800;
				this->objects[i].sphereQuery.collider = &this->objects[i].collider;
				this->objects[i].state = (this->objects[i].data.flags & RECORD_PART | 0x100000) >> 0x14;
				this->objects[i].region = g_stageRegions.FindRegion(&this->objects[i].position, this->objects[i].region);
				this->objects[i].lightValue = g_stageRegions.GetLightValue(&this->objects[i].position, this->objects[i].region);
			case STATE_REST:
				if (Seen(this->objects[i].regionVisible) && Seen(this->objects[i].visible)) {
					g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
					g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
				}
				break;
			case STATE_FALL: {
				this->objects[i].velocity.y = this->objects[i].velocity.y - this->objects[i].data.gravity * g_step;
				float low = -this->objects[i].radius;
				if (this->objects[i].velocity.y < low) {
					this->objects[i].velocity.y = low;
				}
				float oldY = this->objects[i].position.y;
				this->objects[i].position.x = this->objects[i].velocity.x * g_step + this->objects[i].position.x;
				this->objects[i].position.y = this->objects[i].velocity.y * g_step + this->objects[i].position.y;
				this->objects[i].position.z = this->objects[i].velocity.z * g_step + this->objects[i].position.z;
				if (FAbs(this->objects[i].velocity.z) >= this->objects[i].data.spinSpeedZ) {
					int spin = rint(this->objects[i].velocity.z);
					float rate = (float)spin * 5.0f;
					this->objects[i].angles[0] = AddTurn(this->objects[i].angles[0], TickWhole(TickRest(&this->objects[i], 0), rate * 182.04445f));
				} else {
					int turn = this->objects[i].angles[0];
					int target = (int)(this->objects[i].data.rest[0] * -182.04445f);
					int diff = -turn - target;
					if (diff > 0x38E) {
						this->objects[i].angles[0] = AddTurn(turn, TickWhole(TickRest(&this->objects[i], 0), 0x38E));
						atRest = 0;
					} else if (diff < -0x38E) {
						this->objects[i].angles[0] = AddTurn(turn, -TickWhole(TickRest(&this->objects[i], 0), 0x38E));
						atRest = 0;
					} else {
						this->objects[i].angles[0] = (int)(this->objects[i].data.rest[0] * 182.04445f);
					}
				}
				if (FAbs(this->objects[i].velocity.x) >= this->objects[i].data.spinSpeedX) {
					int spin = rint(this->objects[i].velocity.x);
					float rate = (float)spin * -5.0f;
					this->objects[i].angles[2] = AddTurn(this->objects[i].angles[2], TickWhole(TickRest(&this->objects[i], 1), rate * 182.04445f));
				} else {
					int turn = this->objects[i].angles[2];
					int target = (int)(this->objects[i].data.rest[2] * -182.04445f);
					int diff = -turn - target;
					if (diff > 0x38E) {
						this->objects[i].angles[2] = AddTurn(turn, TickWhole(TickRest(&this->objects[i], 1), 0x38E));
						atRest = 0;
					} else if (diff < -0x38E) {
						this->objects[i].angles[2] = AddTurn(turn, -TickWhole(TickRest(&this->objects[i], 1), 0x38E));
						atRest = 0;
					} else {
						this->objects[i].angles[2] = (int)(this->objects[i].data.rest[2] * 182.04445f);
					}
				}
				{
					int turn = this->objects[i].angles[1];
					int target = (int)(this->objects[i].data.rest[1] * -182.04445f);
					int diff = -turn - target;
					if (diff > 0x38E) {
						this->objects[i].angles[1] = turn + TickWhole(TickRest(&this->objects[i], 2), 0x38E);
						atRest = 0;
					} else if (diff < -0x38E) {
						this->objects[i].angles[1] = turn - TickWhole(TickRest(&this->objects[i], 2), 0x38E);
						atRest = 0;
					} else {
						this->objects[i].angles[1] = (int)(this->objects[i].data.rest[1] * 182.04445f);
					}
				}
				if ((this->objects[i].flags & FLAG_ON_STAGE) && atRest == 1
					&& FAbs(this->objects[i].previous.x - this->objects[i].position.x) <= 0.01f * g_step
					&& FAbs(this->objects[i].previous.y - this->objects[i].position.y) <= 0.01f * g_step
					&& FAbs(this->objects[i].previous.z - this->objects[i].position.z) <= 0.01f * g_step) {
					this->objects[i].velocity.x = 0.0f;
					this->objects[i].velocity.y = 0.0f;
					this->objects[i].velocity.z = 0.0f;
					this->objects[i].position.y = oldY;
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
				this->SetRestLift(i);
				break;
			}
			case STATE_WAIT_HIDDEN:
				if (this->objects[i].flags & FLAG_THROWN) {
					this->objects[i].region = g_stageRegions.FindRegion(&this->objects[i].position, this->objects[i].region);
					this->objects[i].lightValue = g_stageRegions.GetLightValue(&this->objects[i].position, this->objects[i].region);
					g_collisionManager.makeAABB(&this->objects[i].query.bounds, &this->objects[i].previous, 1, this->objects[i].collider.parts->sphere.radius);
					g_collisionManager.SphereColliderBounds(&this->objects[i].collider);
					this->objects[i].collider.parts->sphere.centre.x = this->objects[i].previous.x;
					this->objects[i].collider.parts->sphere.centre.y = this->objects[i].previous.y;
					this->objects[i].collider.parts->sphere.centre.z = this->objects[i].previous.z;
					this->objects[i].collider.parts->velocity = this->objects[i].velocity;
					g_collisionManager.addColliderSphereQuery(&this->objects[i].sphereQuery);
					g_collisionManager.addQuery(&this->objects[i].query, -1);
					this->objects[i].state = STATE_FALL;
				}
				break;
			}
			float cap = this->objects[i].radius - 0.5f;
			if (cap <= this->objects[i].lift) {
				this->objects[i].lift = cap;
			}
			this->objects[i].flags &= ~FLAG_ON_STAGE;
		}
	}
}

// Address: 0x000BC0C0
CBouncingStageObjects::~CBouncingStageObjects() {
	if (this->objects != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			if (this->objects[i].active != 0 && this->objects[i].collider.parts != NULL) {
				delete this->objects[i].collider.parts;
			}
		}
		delete[] this->objects;
	}
}

inline void CBouncingStageObjects::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CBouncingStageObjects::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CBouncingStageObjects::Exec0Event() {
	this->Exec0Default();
}

inline void CBouncingStageObjects::Exec1Event() {
	this->Exec1Default();
}

inline void CBouncingStageObjects::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

// Address: 0x000BC160
// State 3: adds the push of a contact, reflects the speed off the triangle hit (damped by the record's bounce and
// friction) and caps it. Hangs on a contact whose type is neither 0 nor 1, as in the original.
void CBouncingStageObjects::Exec1Default() {
	for (UINT i = 0; i < this->count; i++) {
		if (this->objects[i].active != 0) {
			switch (this->objects[i].state) {
			case STATE_FALL: {
				ColliderResult * hit = this->objects[i].sphereQuery.results;
				// never goes on to hit->next, so it does not end when the first result is a flame: the mask1 of CFlameJet's
				// and CSpreadingFire's spheres is 7, and a search for the player finds them too
				if (hit != NULL) {
					do {
						if (hit->otherType == eCOLLIDERTYPE_PLAYER) {
							break;
						}
					} while (hit->otherType != eCOLLIDERTYPE_ENEMY);
					float n = vNorm(&hit->otherVelocity);
					if (n > 0.01f) {
						// the push is scaled per tick, its sound plays once a frame
						float dx = -(n * hit->normal.x);
						this->objects[i].velocity.x = dx * g_step + this->objects[i].velocity.x;
						this->objects[i].velocity.y = FAbs(-(n * hit->normal.y));
						if (this->objects[i].velocity.y > 2.0f) {
							this->objects[i].velocity.y = 2.0f;
						}
						float dz = -(n * hit->normal.z);
						this->objects[i].velocity.z = dz * g_step + this->objects[i].velocity.z;
						if (g_frame && this->objects[i].data.effect != -1) {
							this->objects[i].soundHandle = PlayObjectSound(this->objects[i].fileIndex, 0, this->objects[i].data.effect, &this->objects[i].position, this->objects[i].soundHandle);
						}
					}
				}
				if (this->objects[i].query.results.stageResultCnt > 0 || this->objects[i].query.results.objectResultCnt > 0) {
					if (g_collisionManager.TraceSphere(&this->objects[i].query.results, &this->objects[i].previous, this->objects[i].collider.parts->sphere.radius, &this->objects[i].contacts, eSURFACEMASK_ALL, -1)) {
						CollisionPlane plane;
						void * found;
						if (g_collisionManager.NearestContact(&this->objects[i].contacts, &found)) {
							SegmentObjectHit * contact = (SegmentObjectHit *)found;
							MakePlane(&plane, &contact->vertices[0], &contact->vertices[1], &contact->vertices[2]);
							if (vDot(&plane.normal, &this->objects[i].velocity) < 0.0f) {
								D3DVECTOR in;
								D3DVECTOR out;
								in.x = this->objects[i].velocity.x + contact->point.x;
								in.y = this->objects[i].velocity.y + contact->point.y;
								in.z = this->objects[i].velocity.z + contact->point.z;
								DistanceToPlane(&out, &in, &plane);
								this->objects[i].velocity.x = ((out.x - in.x) * 1.5f + in.x) - contact->point.x;
								this->objects[i].velocity.y = FAbs(((out.y - in.y) * (1.5f - this->objects[i].data.gravity) + in.y) - contact->point.y);
								this->objects[i].velocity.z = ((out.z - in.z) * 1.5f + in.z) - contact->point.z;
							}
						} else {
							SegmentStageHit * contact = (SegmentStageHit *)found;
							MakePlane(&plane, &contact->vertices[0], &contact->vertices[1], &contact->vertices[2]);
							if (vDot(&plane.normal, &this->objects[i].velocity) < 0.0f) {
								D3DVECTOR in;
								D3DVECTOR out;
								in.x = this->objects[i].velocity.x + contact->point.x;
								in.y = this->objects[i].velocity.y + contact->point.y;
								in.z = this->objects[i].velocity.z + contact->point.z;
								DistanceToPlane(&out, &in, &plane);
								this->objects[i].velocity.x = ((out.x - in.x) + (out.x - in.x) + in.x) - contact->point.x;
								this->objects[i].velocity.y = FAbs(((out.y - in.y) * (1.5f - this->objects[i].data.gravity) + in.y) - contact->point.y);
								this->objects[i].velocity.z = ((out.z - in.z) + (out.z - in.z) + in.z) - contact->point.z;
							}
							this->objects[i].position.x = contact->offset.x + this->objects[i].position.x;
							if (contact->offset.y > 0.0f) {
								this->objects[i].position.y = FAbs(contact->offset.y) + this->objects[i].position.y;
							}
							this->objects[i].position.z = contact->offset.z + this->objects[i].position.z;
						}
						this->objects[i].velocity.x = this->objects[i].velocity.x - TickApproach(this->objects[i].data.friction) * this->objects[i].velocity.x;
						this->objects[i].velocity.z = this->objects[i].velocity.z - TickApproach(this->objects[i].data.friction) * this->objects[i].velocity.z;
						this->objects[i].flags |= FLAG_ON_STAGE;
					}
				}
				if (this->objects[i].velocity.x >= 2.0f) {
					this->objects[i].velocity.x = 2.0f;
				}
				if (this->objects[i].velocity.y >= 2.0f) {
					this->objects[i].velocity.y = 2.0f;
				}
				if (this->objects[i].velocity.z >= 2.0f) {
					this->objects[i].velocity.z = 2.0f;
				}
				this->objects[i].lastPosition = this->objects[i].previous;
				break;
			}
			case STATE_REST:
				if (Seen(this->objects[i].regionVisible) && Seen(this->objects[i].visible)) {
					ColliderResult * hit = this->objects[i].sphereQuery.results;
					while (hit != NULL) {
						if (hit->otherType == eCOLLIDERTYPE_PLAYER || hit->otherType == eCOLLIDERTYPE_ENEMY) {
							float n = vNorm(&hit->otherVelocity);
							if (n > 0.01f) {
								this->objects[i].velocity.x = -(n * hit->normal.x);
								if (this->objects[i].velocity.x >= 2.0f) {
									this->objects[i].velocity.x = 2.0f;
								}
								this->objects[i].velocity.y = FAbs(n * hit->normal.y);
								if (this->objects[i].velocity.y >= 2.0f) {
									this->objects[i].velocity.y = 2.0f;
								}
								this->objects[i].velocity.z = -(n * hit->normal.z);
								if (this->objects[i].velocity.z >= 2.0f) {
									this->objects[i].velocity.z = 2.0f;
								}
								this->objects[i].flags |= FLAG_TOUCHED;
								this->objects[i].state = STATE_FALL;
								if (this->objects[i].data.effect != -1) {
									this->objects[i].soundHandle = PlayObjectSound(this->objects[i].fileIndex, 0, this->objects[i].data.effect, &this->objects[i].position, this->objects[i].soundHandle);
								}
							}
							break;
						}
						hit = hit->next;
					}
				}
				break;
			}
			if (this->objects[i].data.flags & RECORD_PART) {
				if (this->objects[i].state == STATE_REST || this->objects[i].state == STATE_FALL) {
					if (!Seen(this->objects[i].inView)) {
						this->objects[i].state = STATE_GONE;
					}
				}
			} else if (this->objects[i].state == STATE_FALL) {
				if (!Seen(this->objects[i].inView)) {
					this->objects[i].state = STATE_GONE;
				}
			}
			SeenFrameEnd(&this->objects[i].regionVisible);
			SeenFrameEnd(&this->objects[i].inView);
			SeenFrameEnd(&this->objects[i].visible);
		}
	}
}

// Address: 0x000BC7E0
// Phase 1 draws every visible object, phase 2 stores their matrices and takes the depth of the last, phase 3 draws
// the stored ones. State 5 only sets inView.
void CBouncingStageObjects::DrawListDefault(unsigned phase) {
	for (UINT i = 0; i < this->count; i++) {
		if (this->objects[i].active != 0 && this->objects[i].region != -1 && g_stageRegions.IsVisible(this->objects[i].region) != 0) {
			this->objects[i].regionVisible |= 1;
			switch (phase) {
			case eDRAWPHASE_BLENDED1:
				if (this->objects[i].state != STATE_WAIT_HIDDEN) {
					if (this->objects[i].state != STATE_GONE) {
						PushMatrix();
						TranslateCoord(&this->objects[i].position);
						TranslateY(this->objects[i].lift * -1.0f);
						if (!(this->objects[i].data.flags & RECORD_TURNS_FROM_PLACE)) {
							RotateCoord(this->objects[i].placement.angles, 0);
						}
						RotateCoord(this->objects[i].angles, 0);
						RotateCoord(this->objects[i].extraAngles, 0);
						ScaleCoord(this->objects[i].scale);
						this->objects[i].visibility = GetModelVisibility(this->objects[i].model, &this->objects[i].depth);
						if (this->objects[i].state != STATE_WAIT_HIDDEN && (this->objects[i].visibility == eMODELVISIBILITY_FULL || this->objects[i].visibility == eMODELVISIBILITY_FADES)) {
							this->objects[i].inView |= 1;
						}
						if (this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN) {
							this->objects[i].inView |= 1;
							this->objects[i].visible |= 1;
							if (this->objects[i].model != NULL) {
								if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
									this->objects[i].model->alphaOverride = DepthFade(this->objects[i].depth);
								}
								this->objects[i].model->stage1VOffset = this->objects[i].lightValue;
								this->objects[i].model->Draw(0, 0);
								if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
									this->objects[i].model->alphaOverride = 1.0f;
								}
							}
						}
						PopMatrix();
					}
				} else {
					this->objects[i].inView |= 1;
				}
				break;
			case eDRAWPHASE_SORTED1:
			case eDRAWPHASE_SORTED2:
				if (this->objects[i].state != STATE_WAIT_HIDDEN && this->objects[i].state != STATE_GONE
					&& this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN
					&& this->objects[i].model != NULL) {
					if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
						this->objects[i].model->alphaOverride = DepthFade(this->objects[i].depth);
					}
					PushMatrix();
					LoadMatrix(&this->objects[i].matrix);
					this->objects[i].model->stage1VOffset = this->objects[i].lightValue;
					this->objects[i].model->Draw(0, 0);
					PopMatrix();
					if (this->objects[i].visibility == eMODELVISIBILITY_FADES) {
						this->objects[i].model->alphaOverride = 1.0f;
					}
				}
				break;
			case eDRAWPHASE_DEPTH1:
			case eDRAWPHASE_DEPTH2:
				if (this->objects[i].state != STATE_WAIT_HIDDEN) {
					if (this->objects[i].state != STATE_GONE) {
						PushMatrix();
						TranslateCoord(&this->objects[i].position);
						TranslateY(this->objects[i].lift * -1.0f);
						if (!(this->objects[i].data.flags & RECORD_TURNS_FROM_PLACE)) {
							RotateCoord(this->objects[i].placement.angles, 0);
						}
						RotateCoord(this->objects[i].angles, 0);
						RotateCoord(this->objects[i].extraAngles, 0);
						ScaleCoord(this->objects[i].scale);
						StoreMatrix(&this->objects[i].matrix);
						this->objects[i].visibility = GetModelVisibility(this->objects[i].model, &this->objects[i].depth);
						if (this->objects[i].state != STATE_WAIT_HIDDEN && (this->objects[i].visibility == eMODELVISIBILITY_FULL || this->objects[i].visibility == eMODELVISIBILITY_FADES)) {
							this->objects[i].inView |= 1;
						}
						if (this->objects[i].visibility != eMODELVISIBILITY_FAR && this->objects[i].visibility != eMODELVISIBILITY_HIDDEN) {
							this->objects[i].visible |= 1;
							this->objects[i].inView |= 1;
						}
						PopMatrix();
						this->m_fZ = this->objects[i].depth;
					}
				} else {
					this->objects[i].inView |= 1;
				}
				break;
			}
		}
	}
}

// Address: 0x000BCC00
// Sets the lift that makes the model rest on its radius: the larger of two projections of the record's extents onto
// the turned axes, then the radius less that
void CBouncingStageObjects::SetRestLift(UINT index) {
	float projection[2];
	UINT flags = this->objects[index].data.flags;
	if ((flags & RECORD_TURNS_FROM_PLACE) && !(flags & (RECORD_LIFT_BY_DEPTH | RECORD_FALLS_SIDEWAYS))) {
		projection[0] = FAbs(Cos(this->objects[index].angles[0]) * this->objects[index].data.extentY * 1.4f);
		projection[1] = FAbs(Sin(this->objects[index].angles[2]) * this->objects[index].data.extentX * 1.4f);
		if (projection[0] > projection[1]) {
			this->objects[index].lift = projection[0];
		} else {
			this->objects[index].lift = projection[1];
		}
	} else if ((flags & RECORD_TURNS_FROM_PLACE) && (flags & RECORD_LIFT_BY_DEPTH)) {
		projection[0] = FAbs(Cos(this->objects[index].angles[0]) * this->objects[index].data.extentY * 1.4f);
		projection[1] = FAbs(Cos(this->objects[index].angles[2]) * this->objects[index].data.extentZ * 1.4f);
		if (projection[0] > projection[1]) {
			this->objects[index].lift = projection[0];
		} else {
			this->objects[index].lift = projection[1];
		}
	} else if ((flags & RECORD_TURNS_FROM_PLACE) && (flags & RECORD_FALLS_SIDEWAYS)) {
		projection[0] = FAbs(Sin(this->objects[index].angles[0]) * this->objects[index].data.extentY * 1.4f);
		projection[1] = FAbs(Cos(this->objects[index].angles[2]) * this->objects[index].data.extentX * 1.4f);
		if (projection[0] > projection[1]) {
			this->objects[index].lift = projection[0];
		} else {
			this->objects[index].lift = projection[1];
		}
	} else if (flags & RECORD_LIFT_BY_RADIUS) {
		this->objects[index].lift = FAbs(Cos(this->objects[index].angles[2]) * this->objects[index].radius);
	} else if (flags & RECORD_LIFT_BY_EXTENTS) {
		projection[0] = FAbs(Cos(this->objects[index].angles[2]) * this->objects[index].data.extentY);
		projection[1] = FAbs(Sin(this->objects[index].angles[2]) * this->objects[index].data.extentX);
		if (projection[0] > projection[1]) {
			this->objects[index].lift = projection[0];
		} else {
			this->objects[index].lift = projection[1];
		}
	}
	this->objects[index].lift = this->objects[index].radius - FAbs(this->objects[index].lift);
}

// Address: 0x000BCE60
// Sets or clears mask in the flags of the record (which 0) or the object (which 1). Called by CStageParentObject.
void CBouncingStageObjects::SetObjectFlags(UINT index, UINT which, UINT mask, BOOL set) {
	if (set) {
		switch (which) {
		default:
			this->objects[index].data.flags |= mask;
			break;
		case 1:
			this->objects[index].flags |= mask;
			break;
		}
	} else {
		switch (which) {
		default:
			this->objects[index].data.flags &= ~mask;
			break;
		case 1:
			this->objects[index].flags &= ~mask;
			break;
		}
	}
}

// Address: 0x000BCED0
void CBouncingStageObjects::ThrowObject(UINT index, UINT unused, D3DVECTOR * direction) {
	this->objects[index].velocity.x = direction->x * 0.8f;
	this->objects[index].velocity.y = direction->y * 0.6f;
	this->objects[index].velocity.z = direction->z * 0.8f;
}
