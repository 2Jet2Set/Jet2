/* CAnimatedStageObject: a stage object with a series of models and motions that advances when touched */

#include "CAnimatedStageObject.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Flags from the draw list (drawn, visible), as of the last 60 Hz frame. Draws set bit 0, the frame's last Exec1
// moves it to bit 1 for the ticks between frames.
static inline BOOL Seen(int flag) {
	return (flag & (g_frame ? 1 : 2)) != 0;
}

static inline void SeenFrameEnd(int * flag) {
	if (g_frame) *flag = (*flag & 1) ? 2 : 0;
}

void CAnimatedStageObject::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x000AFEE0
// Copies the placement and its record, and makes the animations' models and motions. The first model gives the
// collision sphere's radius. Deletes itself without a placement or model.
CAnimatedStageObject::CAnimatedStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement)
	: CActBase(lpParent, ActID, Flags) {
	this->regionVisible = 0;
	this->visible = 1;
	this->model = NULL;
	this->motion = NULL;
	this->collider.parts = NULL;
	this->regionHandle = -1;
	this->lightValue = 0.0f;
	for (int i = 0; i < 10; i++) {
		this->models[i] = NULL;
		this->motions[i] = NULL;
	}
	this->unused_0x198 = -1;
	this->anim = 0;
	if (placement == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else {
		this->placement = *placement;
		UINT file = placement->id >> 10;
		if (file < 5) {
			this->fileIndex = file + 1;
		} else {
			this->fileIndex = 0;
		}
		UINT entry = placement->id - (file << 10);
		AnimationSequence * table = (AnimationSequence *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_RECORDS, eSTAGEOBJRECORDS_ANIMATED);
		this->data = table[entry];
		for (int i = 0; i < 3; i++) {
			this->angles[i] = 0;
			this->scale[i] = 1.0f;
		}
		this->position.x = 0.0f;
		this->position.y = 0.0f;
		this->position.z = 0.0f;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->state = STATE_SET_UP;
		this->counter = 0;
		this->unused_0x44 = 0;
		this->alpha = 0xFF;
		this->frame = 0.0f;
		for (int i = 0; i < 10; i++) {
			if (this->data.anims[i].model != -1) {
				this->models[i] = (CModel *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_MODEL, this->data.anims[i].model);
			}
			if (this->data.anims[i].motion != -1) {
				this->motions[i] = (Motion *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_MOTION, this->data.anims[i].motion);
			}
		}
		this->model = this->models[0];
		this->motion = this->motions[0];
		if (this->model != NULL) {
			this->radius = this->model->meshes->sphere.radius;
			if ((this->data.flags & RECORD_NO_FADE) && this->model->drawMode == eMODELDRAW_BYMATERIAL) {
				SET_MODEL_FLAG(this->model, eMODELFLAG_CULLED, FALSE);
			}
			this->collider.parts = new ColliderSpherePart;
			this->collider.parts->type = eCOLLIDERTYPE_OBJECT;
			this->collider.parts->subtype = 0;
			this->collider.parts->sphere.radius = this->radius;
			this->collider.partCnt = 1;
			if (this->data.collisionKey != -1) {
				this->collisionFile = (CollisionTreeNode *)FileGet(eFILETYPE_STAGEOBJ, this->fileIndex, eSTAGEOBJDATA_COLLISIONTREE, this->data.collisionKey);
				this->collisionObject = g_collisionManager.MakeObject(this->collisionFile, -1);
				this->collisionEntry.collision = this->collisionObject;
			}
		} else {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x000B0190
CAnimatedStageObject::~CAnimatedStageObject() {
	if (this->collider.parts != NULL) {
		delete this->collider.parts;
	}
	if (this->data.collisionKey != -1) {
		g_collisionManager.RemoveObject(this->collisionObject);
	}
}

// Address: 0x000B0210
// States: 0 sets up (then 1, or 3 with flag bit 27), 1 queues the sphere (unless bit 29) and loops the motion, 3
// plays each animation in turn, 8 holds the last frame (bit 28) or loops, 4 fades out, 10 deletes
void CAnimatedStageObject::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case STATE_SET_UP:
		this->position.x = this->placement.position.x;
		this->position.y = this->placement.position.y;
		this->position.z = this->placement.position.z;
		this->angles[0] = this->placement.angles[0];
		this->angles[1] = this->placement.angles[1];
		this->angles[2] = this->placement.angles[2];
		this->scale[0] = this->placement.scale[0];
		this->scale[1] = this->placement.scale[1];
		this->scale[2] = this->placement.scale[2];
		this->sphereCenter.x = this->placement.position.x;
		this->sphereCenter.y = this->placement.position.y;
		this->sphereCenter.z = this->placement.position.z;
		this->homePosition.x = this->placement.position.x;
		this->homePosition.y = this->placement.position.y;
		this->homePosition.z = this->placement.position.z;
		this->velocity.x = 0.0f;
		this->velocity.y = 0.0f;
		this->velocity.z = 0.0f;
		this->state = STATE_WAIT;
		this->alpha = 0xFF;
		this->counter = 0;
		this->visibility = eMODELVISIBILITY_FULL;
		this->depth = 0.0f;
		this->frame = 0.0f;
		this->collider.parts->sphere.centre.x = this->sphereCenter.x;
		this->collider.parts->sphere.centre.y = this->sphereCenter.y;
		this->collider.parts->sphere.centre.z = this->sphereCenter.z;
		this->collider.parts->velocity = this->velocity;
		this->sphereQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_ENEMY);
		this->sphereQuery.mask1 = 0x800;
		this->sphereQuery.collider = &this->collider;
		PushMatrix();
		IdentityMatrix();
		TranslateCoord(&this->placement.position);
		RotateCoord(this->placement.angles, 0);
		ScaleCoord(this->placement.scale);
		g_collisionManager.PoseObject(this->collisionObject);
		g_collisionManager.PoseObject(this->collisionObject);
		PopMatrix();
		this->regionHandle = g_stageRegions.FindRegion(&this->position, this->regionHandle);
		this->lightValue = g_stageRegions.GetLightValue(&this->position, this->regionHandle);
		if (this->data.anims[0].model == 0x86B) {
			g_lpActMan->m_dwAnimFrame = 0x3B3760;
		}
		if (this->data.flags & RECORD_STARTS) {
			this->state = STATE_PLAY_IN_TURN;
			break;
		}
	case STATE_WAIT:
		if (Seen(this->regionVisible)) {
			if (!(this->data.flags & RECORD_UNTOUCHED)) {
				g_collisionManager.SphereColliderBounds(&this->collider);
				g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
			}
			if (this->motions[this->anim] != NULL) {
				this->frame += g_step;
				if (this->frame >= (float)this->motions[this->anim]->frames - 1.0f) {
					this->frame = 0.0f;
				}
			}
		}
		break;
	case STATE_PLAY_IN_TURN:
		if (g_frame) {
			this->counter++;
			if (this->counter >= this->data.anims[this->anim].frames) {
				this->anim++;
				this->frame = 0.0f;
				if (this->anim >= this->data.animCount - 1) {
					this->state = STATE_PLAY_LAST;
				}
				this->counter = 0;
			}
		}
		if (this->motions[this->anim] != NULL) {
			this->frame += g_step;
			if (this->frame >= (float)this->motions[this->anim]->frames - 1.0f) {
				this->frame = 0.0f;
			}
		}
		break;
	case STATE_FADE_OUT:
		if (g_frame) {
			this->alpha -= 4;
			if (this->alpha < 0) {
				this->alpha = 0;
				this->state = STATE_SET_UP;
			}
		}
		break;
	case STATE_PLAY_LAST:
		if (this->motions[this->anim] != NULL) {
			this->frame += g_step;
			float last = (float)this->motions[this->anim]->frames - 1.0f;
			if (this->frame >= last) {
				if (this->data.flags & RECORD_HOLDS_LAST) {
					this->frame = last;
				} else {
					this->frame = 0.0f;
				}
			}
		}
		break;
	case STATE_DELETE:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
	g_collisionManager.registerObjectCollisions(&this->collisionEntry);
}

// Address: 0x000B0600
// A strong enough touch in state 1 starts the next animation (state 3, or 8 for the last) and the record's effect,
// unless flag bit 29 is set. The loop never ends if the first contact has another type, a bug of the original.
void CAnimatedStageObject::Exec1Default() {
	if (!(this->data.flags & RECORD_UNTOUCHED)) {
		switch (this->state) {
		case STATE_WAIT:
			if (Seen(this->regionVisible) && this->sphereQuery.results != NULL) {
				ColliderResult * result = this->sphereQuery.results;
				while (result->otherType != eCOLLIDERTYPE_PLAYER && result->otherType != eCOLLIDERTYPE_ENEMY) {
					// does not end when the first result is a flame (CBouncingStageObjects::Exec1Default)
				}
				if (vNorm(&result->otherVelocity) > 0.01f) {
					this->state = STATE_PLAY_IN_TURN;
					this->anim++;
					if (this->anim >= this->data.animCount - 1) {
						this->state = STATE_PLAY_LAST;
					}
					this->frame = 0.0f;
					if (this->data.soundCue != -1) {
						this->soundHandle = PlayObjectSound(this->fileIndex, 0, this->data.soundCue, &this->position, this->soundHandle);
					}
				}
			}
			break;
		}
		SeenFrameEnd(&this->regionVisible);
		SeenFrameEnd(&this->visible);
	} else if (g_frame) {
		// with this flag the object stays drawn once it was drawn, also for the ticks between frames
		this->regionVisible |= (this->regionVisible & 1) << 1;
	}
}

inline void CAnimatedStageObject::Exec1Event() {
	this->Exec1Default();
}

inline void CAnimatedStageObject::DrawListEvent(unsigned phase) {
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action == NULL || action->drawInEvents != 0) {
		this->DrawListDefault(phase);
	}
}

inline void CAnimatedStageObject::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CAnimatedStageObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000B06E0
// Passes 0 and 5 draw the animation's model. Passes 2 and 7 place the object and record whether it is visible. Passes
// 3 and 8 draw it with that matrix (flag bit 31 blends alpha, bit 30 keeps the model's own frame).
void CAnimatedStageObject::DrawListDefault(unsigned phase) {
	if (this->regionHandle == -1 || !g_stageRegions.IsVisible(this->regionHandle)) {
		return;
	}
	this->regionVisible |= 1;
	BOOL blend = g_alphaBlendEnabled;
	switch (phase) {
	case eDRAWPHASE_OPAQUE1:
	case eDRAWPHASE_OPAQUE2:
		if (this->models[this->anim] != NULL) {
			this->models[this->anim]->stage1VOffset = this->lightValue;
			if (this->data.flags & RECORD_BLENDED) {
				SET_ALPHA_BLEND(TRUE);
			}
			PushMatrix();
			TranslateCoord(&this->position);
			RotateCoord(this->angles, 0);
			ScaleCoord(this->scale);
			this->models[this->anim]->Draw(this->motions[this->anim], this->frame);
			PopMatrix();
			if (this->data.flags & RECORD_BLENDED) {
				SET_ALPHA_BLEND(blend);
			}
		}
		break;
	case eDRAWPHASE_SORTED1:
	case eDRAWPHASE_SORTED2:
		if (!(this->data.flags & RECORD_NO_FADE)) {
			if (this->visibility != eMODELVISIBILITY_FAR && this->visibility != eMODELVISIBILITY_HIDDEN && this->models[this->anim] != NULL) {
				if (this->data.flags & RECORD_BLENDED) {
					SET_ALPHA_BLEND(TRUE);
				}
				if (this->visibility == eMODELVISIBILITY_FADES) {
					SET_ALPHA_BLEND(TRUE);
					if (!(this->data.flags & RECORD_NO_FADE)) {
						this->models[this->anim]->alphaOverride = DepthFade(this->depth);
					}
				}
				if (this->models[this->anim]->alphaOverride != 0.0f) {
					PushMatrix();
					LoadMatrix(&this->matrix);
					this->models[this->anim]->Draw(this->motions[this->anim], this->frame);
					PopMatrix();
				}
				if (this->visibility == eMODELVISIBILITY_FADES) {
					this->models[this->anim]->alphaOverride = -1.0f;
				}
				SET_ALPHA_BLEND(blend);
			}
		} else {
			if (this->visibility != eMODELVISIBILITY_HIDDEN && this->models[this->anim] != NULL) {
				if (this->data.flags & RECORD_BLENDED) {
					SET_ALPHA_BLEND(TRUE);
				}
				PushMatrix();
				LoadMatrix(&this->matrix);
				this->models[this->anim]->Draw(this->motions[this->anim], this->frame);
				PopMatrix();
				if (this->data.flags & RECORD_BLENDED) {
					SET_ALPHA_BLEND(blend);
				}
			}
		}
		break;
	case eDRAWPHASE_DEPTH1:
	case eDRAWPHASE_DEPTH2:
		PushMatrix();
		TranslateCoord(&this->position);
		RotateCoord(this->angles, 0);
		ScaleCoord(this->scale);
		StoreMatrix(&this->matrix);
		this->visibility = GetModelVisibility(this->model, &this->depth);
		if (this->visibility != eMODELVISIBILITY_FAR && this->visibility != eMODELVISIBILITY_HIDDEN) {
			this->visible |= 1;
		}
		PopMatrix();
		this->m_fZ = this->depth;
		break;
	}
}
