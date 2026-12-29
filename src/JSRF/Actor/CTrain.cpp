/* Body of a CMissionObject mission object: its models, four tags, collision probes, sound point and motion sounds.
CTrainMachine is its state machine. */

#include <string.h>
#include "CTrain.hpp"
#include "CTrainMachine.hpp" // CTrainMachine
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

void PoseTreeAdded(struct ModelMesh * root, struct Motion * dst, int frame, struct Motion * a, float timeA, struct Motion * b, float timeB);

// Address: 0x0021A9C8
static TagMarkSource g_leftTagMark = {
	{ {
		{ -24.669006f, -14.703517f, -121.084885f },
		{ 0.018405f, -14.703517f, -121.084885f },
		{ 0.018405f, -14.703517f, -21.865479f },
		{ -24.669006f, -14.703517f, -21.865479f },
		{ 0.018405f, -14.703517f, -121.084885f },
		{ -24.669006f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ -11.052032f, 33.810177f, -66.90617f },
	{ -11.052032f, 30.999596f, -59.361923f }
};

// Address: 0x0021AA70
static TagData g_leftTag = {
	{ {
		{ -24.669006f, -14.703517f, -121.084885f },
		{ 0.018405f, -14.703517f, -121.084885f },
		{ 0.018405f, -14.703517f, -21.865479f },
		{ -24.669006f, -14.703517f, -21.865479f },
		{ 0.018405f, -14.703517f, -121.084885f },
		{ -24.669006f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ -11.052032f, 33.810177f, -66.90617f },
	{ { &g_leftTagMark }, 1 },
	(eTAGTYPE)3, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x0021AB28
static TagMarkSource g_rightTagMark = {
	{ {
		{ -0.223405f, -14.703517f, -121.084885f },
		{ 60.033707f, -14.703517f, -121.084885f },
		{ 60.033707f, -14.703517f, -21.865479f },
		{ -0.223405f, -14.703517f, -21.865479f },
		{ 60.033707f, -14.703517f, -121.084885f },
		{ -0.223405f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 11.052f, 33.810177f, -66.90617f },
	{ 11.052f, 30.999596f, -59.361923f }
};

// Address: 0x0021ABD0
static TagData g_rightTag = {
	{ {
		{ -0.223405f, -14.703517f, -121.084885f },
		{ 60.033707f, -14.703517f, -121.084885f },
		{ 60.033707f, -14.703517f, -21.865479f },
		{ -0.223405f, -14.703517f, -21.865479f },
		{ 60.033707f, -14.703517f, -121.084885f },
		{ -0.223405f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 11.052f, 33.810177f, -66.90617f },
	{ { &g_rightTagMark }, 1 },
	(eTAGTYPE)3, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x0021AC88
static TagMarkSource g_leftTagMark2 = {
	{ {
		{ -59.808437f, -14.703517f, -121.084885f },
		{ 0.022929f, -14.703517f, -121.084885f },
		{ 0.022929f, -14.703517f, -21.865479f },
		{ -59.808437f, -14.703517f, -21.865479f },
		{ 0.022929f, -14.703517f, -121.084885f },
		{ -59.808437f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ -10.9918f, 33.81023f, -69.27284f },
	{ -10.9918f, 27.495293f, -63.50392f }
};

// Address: 0x0021AD30
static TagData g_leftTag2 = {
	{ {
		{ -59.808437f, -14.703517f, -121.084885f },
		{ 0.022929f, -14.703517f, -121.084885f },
		{ 0.022929f, -14.703517f, -21.865479f },
		{ -59.808437f, -14.703517f, -21.865479f },
		{ 0.022929f, -14.703517f, -121.084885f },
		{ -59.808437f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ -10.9918f, 33.81023f, -69.27284f },
	{ { &g_leftTagMark2 }, 1 },
	(eTAGTYPE)3, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x0021ADE8
static TagMarkSource g_rightTagMark2 = {
	{ {
		{ 0.075549f, -14.703517f, -121.084885f },
		{ 24.379906f, -14.703517f, -121.084885f },
		{ 24.379906f, -14.703517f, -21.865479f },
		{ 0.075549f, -14.703517f, -21.865479f },
		{ 24.379906f, -14.703517f, -121.084885f },
		{ 0.075549f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 10.9918f, 33.81023f, -69.27284f },
	{ 10.9918f, 27.495293f, -63.50392f }
};

// Address: 0x0021AE90
static TagData g_rightTag2 = {
	{ {
		{ 0.075549f, -14.703517f, -121.084885f },
		{ 24.379906f, -14.703517f, -121.084885f },
		{ 24.379906f, -14.703517f, -21.865479f },
		{ 0.075549f, -14.703517f, -21.865479f },
		{ 24.379906f, -14.703517f, -121.084885f },
		{ 0.075549f, 43.626434f, -121.084885f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 10.9918f, 33.81023f, -69.27284f },
	{ { &g_rightTagMark2 }, 1 },
	(eTAGTYPE)3, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x0021AF48
// Probe spheres, one behind the model and one in front
static ColliderSpherePart g_backProbePart[1] = {
	{ { 0.0f, 20.0f, -75.0f, 25.0f }, { 0.0f, 0.0f, 0.0f }, 5, 13 }
};
// Address: 0x0021AF6C
static ColliderSpherePart g_frontProbePart[1] = {
	{ { 0.0f, 20.0f, 36.0f, 25.0f }, { 0.0f, 0.0f, 0.0f }, 5, 13 }
};
// Address: 0x0021AF90
static ColliderSphere g_backProbe = { g_backProbePart, 1, { 0.0f, 20.0f, -75.0f, 25.0f } };
// Address: 0x0021AFA8
static ColliderSphere g_frontProbe = { g_frontProbePart, 1, { 0.0f, 20.0f, 36.0f, 25.0f } };

// Address: 0x0021AFC0
// Model parts (LoadMeshMatrix) that the effects and tags sit on, and their positions within those parts
static int g_tagPartsModel2[4] = { 1, 1, 2, 2 };
// Address: 0x0021AFD0
static int g_tagParts[4] = { 8, 8, 21, 21 };
// Address: 0x0021AFE0
static D3DVECTOR g_tagHitPlaces[4] = {
	{ -10.5907f, 7.9532f, -48.8944f },
	{ 10.5907f, 7.9532f, -48.8944f },
	{ -10.5907f, 7.9532f, -48.8944f },
	{ 10.5907f, 7.9532f, -48.8944f }
};
// Address: 0x0021B010
static int g_backProbeParts[2] = { 8, 21 };
// Address: 0x0021B018
static int g_frontProbeParts[2] = { 13, 26 };
// Address: 0x0021B020
static D3DVECTOR g_wreckEffectPlaces[4] = {
	{ -10.5907f, 7.9532f, -48.8944f },
	{ 10.5907f, 7.9532f, -48.8944f },
	{ -10.5907f, 7.9532f, -48.8944f },
	{ 10.5907f, 7.9532f, -48.8944f }
};
// Address: 0x0021B050
static D3DVECTOR g_freeTagEffectPlaces[4] = {
	{ -10.5907f, 7.9532f, -48.8944f },
	{ 10.5907f, 7.9532f, -48.8944f },
	{ -10.5907f, 7.9532f, -48.8944f },
	{ 10.5907f, 7.9532f, -48.8944f }
};
// Address: 0x0021B080
static int g_trailParts[4] = { 8, 10, 21, 23 };
// Address: 0x0021B090
static D3DVECTOR g_trailPlaces[4] = {
	{ 12.8338f, 0.0f, -75.5782f },
	{ 12.8338f, 0.0f, -20.5562f },
	{ -12.8338f, 0.0f, -75.5782f },
	{ -12.8338f, 0.0f, -20.5562f }
};
// Address: 0x0021B0C0
static D3DVECTOR g_sparkPlaces[3] = {
	{ -5.7226f, 261.7773f, 22.1887f },
	{ 17.1193f, 250.672f, 75.5132f },
	{ 0.0f, 266.8083f, 103.706f }
};
// Address: 0x0021B0E4
static D3DVECTOR g_lastSparkPlace[1] = {
	{ -2.6017f, 220.2679f, -35.5908f }
};

// Address: 0x000F0CF0
// Plays the sound for an owner event. Events 3 and 58 use the same sound from different banks.
int __cdecl PlayTrainSound(int event, D3DVECTOR * position) {
	int group = g_missionGeometry->GetSoundGroup(13);
	int id;
	switch (event) {
	case 55:
		id = 0;
		break;
	case 56:
		id = 1;
		break;
	case 57:
		id = 2;
		break;
	case 59:
		id = 4;
		break;
	case 60:
		id = 5;
		break;
	case 61:
		id = 6;
		break;
	case 62:
		id = 7;
		break;
	case 63:
		id = 8;
		break;
	case 3:
		group = 0x22;
	case 58:
		id = 3;
		break;
	default:
		return -1;
	}
	return g_missionPlayer->RequestSound(group, id, position);
}

// Address: 0x000F0DE0
// Updates the tags still in use. A hit makes an effect and stops the sounds. When all four are finished the owner is
// done (flag 0x2000).
void CTrain::LateUpdate() {
	if (!g_frame) {
		return;
	}
	CMissionObject * owner = this->owner;
	if (!(owner->flags & 0x2000)) {
		UINT count = 0;
		float sum = 0.0f;
		D3DVECTOR place;
		owner->flags &= ~0x1000000;
		D3DVECTOR * v = g_tagHitPlaces;
		for (UINT i = 0; i < 4; i++) {
			UINT * tag = &this->tags[i];
			if (*tag != -1) {
				if (g_missionGeometry->UpdateTag(tag, &this->tagOffsets[i], (float *)&tag[4])) {
					this->model->LoadMeshMatrix(g_tagParts[i]);
					TransformVertex(&place.x, &v[i].x);
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						effects->CreateEffect(0x22, &place, NULL);
					}
					this->owner->StopSoundHandle(&this->sounds[0]);
					this->owner->StopSoundHandle(&this->sounds[1]);
					this->owner->StopSoundHandle(&this->sounds[2]);
				}
			} else {
				count++;
			}
			if (this->lastTagFractions[i] != this->tagFractions[i]) {
				this->owner->flags |= 0x1000000;
			}
			sum = sum + this->tagFractions[i];
			this->lastTagFractions[i] = this->tagFractions[i];
		}
		if (sum >= 2.0f) {
			this->owner->flags |= 0x4000000;
		}
		if (count >= 4) {
			this->owner->flags |= 0x2000;
			this->owner->flags |= 0x20;
			this->owner->CountDefeated(1);
			this->releasePoint = 1;
			return;
		}
		AddMapObject(this->owner->kind, &this->owner->position);
	}
}

// Address: 0x000F0F70
// Draws the models with their tag paint. Once the owner is done, model3 replaces model2 and they use animations 20
// and 21.
void CTrain::Draw(unsigned phase) {
	if (phase == 0) {
		float scale = this->tagFractions[0] + this->tagFractions[0];
		if (!(this->owner->flags & 0x2000)) {
			this->model2->tagFraction = scale;
			this->model2->tagOffsets[0] = this->tagOffsets[0];
			this->model2->secondTagFraction = this->tagFractions[1] + this->tagFractions[1];
			this->model2->tagOffsets[1] = this->tagOffsets[1];
			this->model2->tagOffset = this->tagFractions[2] + this->tagFractions[2];
			this->model2->tagOffsets[2] = this->tagOffsets[2];
			this->model2->fourthTagFraction = this->tagFractions[3] + this->tagFractions[3];
			this->model2->tagOffsets[3] = this->tagOffsets[3];
			this->model->Draw(this->pose, 0.0f);
			this->model2->Draw(this->pose2, 0.0f);
			PushMatrix();
			TranslateCoord(&this->owner->position.x);
			if (this->releasePoint != 0) {
				g_missionGeometry->ReleasePoint(&this->point);
				this->releasePoint = 0;
				this->point = -1;
			}
			g_missionGeometry->UpdatePointSprite(this->point);
			for (UINT i = 0; i < 4; i++) {
				this->model2->LoadMeshMatrix(g_tagPartsModel2[i]);
				g_missionGeometry->DrawTagMarker(this->tags[i]);
			}
			PopMatrix();
			return;
		}
		this->wreckModel->tagFraction = scale;
		this->wreckModel->tagOffsets[0] = this->tagOffsets[0];
		this->wreckModel->secondTagFraction = this->tagFractions[1] + this->tagFractions[1];
		this->wreckModel->tagOffsets[1] = this->tagOffsets[1];
		this->wreckModel->tagOffset = this->tagFractions[2] + this->tagFractions[2];
		this->wreckModel->tagOffsets[2] = this->tagOffsets[2];
		this->wreckModel->fourthTagFraction = this->tagFractions[3] + this->tagFractions[3];
		this->wreckModel->tagOffsets[3] = this->tagOffsets[3];
		this->model->Draw(this->animations->entries[0x14], 0.0f);
		this->wreckModel->Draw(this->animations->entries[0x15], 0.0f);
	}
}

// Address: 0x000F1170
// As Draw, without the tag progress and sound point
void CTrain::DrawFreezeCam(unsigned phase) {
	if (phase == 0) {
		float scale = this->tagFractions[0] + this->tagFractions[0];
		if (!(this->owner->flags & 0x2000)) {
			this->model2->tagFraction = scale;
			this->model2->tagOffsets[0] = this->tagOffsets[0];
			this->model2->secondTagFraction = this->tagFractions[1] + this->tagFractions[1];
			this->model2->tagOffsets[1] = this->tagOffsets[1];
			this->model2->tagOffset = this->tagFractions[2] + this->tagFractions[2];
			this->model2->tagOffsets[2] = this->tagOffsets[2];
			this->model2->fourthTagFraction = this->tagFractions[3] + this->tagFractions[3];
			this->model2->tagOffsets[3] = this->tagOffsets[3];
			this->model->Draw(this->pose, 0.0f);
			this->model2->Draw(0, 0);
			return;
		}
		this->wreckModel->tagFraction = scale;
		this->wreckModel->tagOffsets[0] = this->tagOffsets[0];
		this->wreckModel->secondTagFraction = this->tagFractions[1] + this->tagFractions[1];
		this->wreckModel->tagOffsets[1] = this->tagOffsets[1];
		this->wreckModel->tagOffset = this->tagFractions[2] + this->tagFractions[2];
		this->wreckModel->tagOffsets[2] = this->tagOffsets[2];
		this->wreckModel->fourthTagFraction = this->tagFractions[3] + this->tagFractions[3];
		this->wreckModel->tagOffsets[3] = this->tagOffsets[3];
		this->model->Draw(this->animations->entries[0x14], 0.0f);
		this->wreckModel->Draw(this->animations->entries[0x15], 0.0f);
	}
}

// Address: 0x000F12E0
// Poses both models with their base animations, then adds every clip that's playing
void CTrain::PoseModels() {
	PoseTreeAtTime(this->model->meshes, this->pose, 0, this->animations->entries[0], this->baseFrame);
	PoseTreeAtTime(this->model2->meshes, this->pose2, 0, this->animations->entries[1], this->baseFrame);
	for (int i = 0; i < 4; i++) {
		if (this->clips[i] != NULL) {
			PoseTreeOverlaid(this->model->meshes, this->pose, 0, this->pose, 0, this->clips[i], this->frames[i]);
		}
	}
	for (int i = 0; i < 2; i++) {
		if (this->gunClips[i] != NULL) {
			PoseTreeOverlaid(this->model->meshes, this->pose, 0, this->pose, 0, this->gunClips[i], this->gunFrames[i]);
		}
		if (this->secondGunClips[i] != NULL) {
			PoseTreeAdded(this->model2->meshes, this->pose2, 0, this->pose2, 0.0f, this->secondGunClips[i], this->gunFrames[i]);
		}
	}
}

// Address: 0x000F13D0
// Places the probes on the model, queues them and moves the object's collision
void CTrain::PlaceProbes() {
	PushMatrix();
	ColliderSphereQuery * query = &this->queries[0];
	for (UINT i = 0; i < 2; i++) {
		this->model->LoadMeshMatrix(g_backProbeParts[i]);
		g_collisionManager.TransformSphereCollider(query[0].collider, &g_backProbe);
		g_collisionManager.addColliderSphereQuery(&query[0]);
		this->model->LoadMeshMatrix(g_frontProbeParts[i]);
		g_collisionManager.TransformSphereCollider(query[2].collider, &g_frontProbe);
		g_collisionManager.addColliderSphereQuery(&query[2]);
		query++;
	}
	PopMatrix();
	g_collisionManager.MoveObjectCollision(this->entry.collision, this->pose, 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
}

// Address: 0x000F1480
// Eases the owner's speed toward a target set by the player's distance, and runs the motion sounds: 0x37 moving, 0x38
// just started, 0x39 player far away
void CTrain::EaseSpeed() {
	float limit;
	float step;
	BOOL distant = FALSE;
	if (this->owner->flags & 0x1000000) {
		if (this->owner->playerDistance < 250.0f) {
			limit = 3.2407408f;
			step = 0.008333334f;
		} else {
			this->owner->flags &= ~0x1000000;
			limit = 2.2685184f;
			step = 0.013888889f;
		}
	} else if (this->owner->playerDistance > 300.0f) {
		limit = 0.0f;
		step = 0.013888889f;
		distant = TRUE;
	} else {
		if (this->owner->flags & 0x2000000) {
			limit = 1.8518518f;
		} else {
			limit = 2.2685184f;
		}
		step = 0.013888889f;
	}
	if (g_frame) {
		if (!distant) {
			this->owner->StopSoundHandle(&this->sounds[2]);
			if (this->owner->speed > 0.46296296f) {
				this->owner->StopSoundHandle(&this->sounds[1]);
				if (this->owner->IsSoundHandlePlaying(this->sounds[0])) {
					this->owner->MoveSoundHandle(this->sounds[0], &this->owner->position);
				} else {
					this->sounds[0] = this->owner->RunCallback(0x37, &this->owner->position);
				}
			} else if (this->owner->speed == 0.0f) {
				this->sounds[1] = this->owner->RunCallback(0x38, &this->owner->position);
			} else if (this->owner->IsSoundHandlePlaying(this->sounds[1])) {
				this->owner->MoveSoundHandle(this->sounds[1], &this->owner->position);
			} else if (this->owner->IsSoundHandlePlaying(this->sounds[0])) {
				this->owner->MoveSoundHandle(this->sounds[0], &this->owner->position);
			} else {
				this->sounds[0] = this->owner->RunCallback(0x37, &this->owner->position);
			}
		} else {
				this->owner->StopSoundHandle(&this->sounds[1]);
				if (this->owner->IsSoundHandlePlaying(this->sounds[2])) {
					this->owner->MoveSoundHandle(this->sounds[2], &this->owner->position);
				} else {
					this->sounds[2] = this->owner->RunCallback(0x39, &this->owner->position);
				}
		}
	}
	if (this->owner->speed < limit) {
		this->owner->speed = step * g_step + this->owner->speed;
		if (this->owner->speed > limit) {
			this->owner->speed = limit;
		}
	} else if (this->owner->speed > limit) {
		this->owner->speed = this->owner->speed - 0.027777778f * g_step;
		if (this->owner->speed < limit) {
			this->owner->speed = limit;
		}
	}
	AdvanceMotionFrame(this->animations->entries[0], &this->baseFrame, this->owner->speed * 0.36f * g_step, FALSE);
}

// Address: 0x000F16C0
// Draws the done owner: poses the first model with animation 20, ends the tag effects, puts effect 0x34 on four parts
// and poses the collision
void CTrain::UpdateWreck() {
	PushMatrix();
	this->model->Animate(this->animations->entries[0x14], 0.0f);
	this->model->LoadMeshMatrix(0);
	PushMatrix();
	TranslateZ(-250.0f);
	TransformVertex(&this->owner->position.x, NULL);
	PopMatrix();
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		if (this->sparkEffects[0] != 0) {
			for (int i = 0; i < 4; i++) {
				effects->DeleteEffect(this->sparkEffects[i]);
				this->sparkEffects[i] = 0;
			}
		}
		if (this->trailEffects[0] != 0) {
			for (int i = 0; i < 4; i++) {
				effects->DeleteEffect(this->trailEffects[i]);
				this->trailEffects[i] = 0;
			}
		}
		D3DVECTOR place;
		for (UINT i = 0; i < 4; i++) {
			this->model->LoadMeshMatrix(g_tagParts[i]);
			TransformVertex(&place.x, &g_wreckEffectPlaces[i].x);
			if (this->tagEffects[i] != 0) {
				effects->SetPosition(this->tagEffects[i], &place);
			} else {
				this->tagEffects[i] = effects->CreateEffect(0x34, &place, NULL);
			}
		}
	}
	PopMatrix();
	g_collisionManager.MoveObjectCollision(this->entry.collision, this->animations->entries[0x14], 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
}

// Address: 0x000F1820
CTrain::CTrain(CMissionObject * owner) {
	TrainFile * file = (TrainFile *)FileGet(eFILETYPE_ENEMY, eENEMY_TRAIN, 0, 0);
	memset(this->sparkEffects, 0, 3 * sizeof(int));
	this->sparkEffects[3] = -1;
	memset(this->trailEffects, 0, sizeof(this->trailEffects));
	memset(this->tagEffects, 0, sizeof(this->tagEffects));
	this->trailStopped = 0;
	this->model = file->models[0];
	this->model2 = file->models[1];
	this->wreckModel = file->models[4];
	this->animations = file->animations;
	memset(this->clips, 0, sizeof(this->clips));
	memset(this->gunClips, 0, sizeof(this->gunClips));
	memset(this->secondGunClips, 0, sizeof(this->secondGunClips));
	this->pose = NewAnimation(this->animations->entries[0], 1);
	this->pose2 = NewAnimation(this->animations->entries[0], 1);
	this->baseFrame = 200.0f;
	memset(this->frames, 0, sizeof(this->frames));
	memset(this->gunFrames, 0, sizeof(this->gunFrames));
	for (int i = 0; i < 2; i++) {
		this->queries[i].collider = g_collisionManager.createColliderSphere(&g_backProbe);
		this->queries[i].mask1 = 0x20;
		this->queries[i].mask2 = 0x400;
		this->queries[i].results = NULL;
		this->queries[i + 2].collider = g_collisionManager.createColliderSphere(&g_frontProbe);
		this->queries[i + 2].mask1 = 0x20;
		this->queries[i + 2].mask2 = 0x400;
		this->queries[i + 2].results = NULL;
	}
	this->entry.collision = g_collisionManager.MakeObject(*file->collisions, owner->m_ActID);
	this->tags[0] = g_lpTagManager.AddTag(&g_leftTag, -1, -1, TRUE, 2.5f, 2, owner->m_ActID, -1);
	this->tags[1] = g_lpTagManager.AddTag(&g_rightTag, -1, -1, TRUE, 2.5f, 2, owner->m_ActID, -1);
	this->tags[2] = g_lpTagManager.AddTag(&g_leftTag2, -1, -1, TRUE, 2.5f, 2, owner->m_ActID, -1);
	this->tags[3] = g_lpTagManager.AddTag(&g_rightTag2, -1, -1, TRUE, 2.5f, 2, owner->m_ActID, -1);
	memset(this->tagFractions, 0, sizeof(this->tagFractions));
	memset(this->tagOffsets, 0, sizeof(this->tagOffsets));
	memset(this->lastTagFractions, 0, sizeof(this->lastTagFractions));
	this->point = g_pointRegistry.AddPoint(1, FALSE, -1, -1);
	owner->speed = 0.0f;
	this->releasePoint = 0;
	this->sounds[2] = -1;
	this->sounds[1] = -1;
	this->sounds[0] = -1;
}

// Address: 0x000F1AE0
CTrain::~CTrain() {
	this->owner->StopSoundHandle(&this->sounds[0]);
	this->owner->StopSoundHandle(&this->sounds[1]);
	this->owner->StopSoundHandle(&this->sounds[2]);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			effects->DeleteEffect(this->sparkEffects[i]);
			effects->DeleteEffect(this->trailEffects[i]);
			effects->DeleteEffect(this->tagEffects[i]);
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	for (int i = 0; i < 4; i++) {
		if (this->tags[i] != -1) {
			g_lpTagManager.RemoveTag(this->tags[i]);
		}
	}
	if (this->entry.collision != NULL) {
		g_collisionManager.RemoveObject(this->entry.collision);
	}
	for (int i = 0; i < 4; i++) {
		if (this->queries[i].collider != NULL) {
			g_collisionManager.freeCollider(this->queries[i].collider);
		}
	}
	FreeAnimation(this->pose2);
	FreeAnimation(this->pose);
}

// Address: 0x000F1C30
// Poses the models, makes the trail, spark and tag effects and queues the probes. A done owner only runs
// UpdateWreck.
void CTrain::Update() {
	if (this->owner->flags & 0x2000) {
		this->UpdateWreck();
		return;
	}
	this->PoseModels();
	D3DVECTOR ends[2] = { { 0.0f, 0.0f, -50.0f }, { 0.0f, 0.0f, -50.0f } };
	D3DVECTOR place;
	PushMatrix();
	this->model->Animate(this->pose, 0.0f);
	this->model2->Animate(this->pose2, 0.0f);
	this->model->LoadMeshMatrix(8);
	TransformVertex(&ends[0].x, &ends[0].x);
	this->model->LoadMeshMatrix(0x15);
	TransformVertex(&ends[1].x, &ends[1].x);
	vLerp(&this->owner->position, &ends[0], &ends[1], 0.5f);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		this->model->LoadMeshMatrix(0);
		D3DVECTOR * v = g_sparkPlaces;
		int * effect = this->sparkEffects;
		for (int n = 3; n != 0; n--) {
			TransformVertex(&place.x, &v->x);
			if (*effect != 0) {
				effects->SetPosition(*effect, &place);
			} else {
				*effect = effects->CreateEffect(0x4C, &place, NULL);
			}
			effect++;
			v++;
		}
		if (effects->IsOver(this->sparkEffects[3])) {
			if (g_frame && g_missionPlayer->random->get() < 0.01f) {
				TransformVertex(&place.x, &g_lastSparkPlace[0].x);
				this->sparkEffects[3] = effects->CreateEffect(0x4D, &place, NULL);
			}
		} else {
			TransformVertex(&place.x, &g_lastSparkPlace[0].x);
			effects->SetPosition(this->sparkEffects[3], &place);
		}
		if (this->owner->speed > 0.0f) {
			for (UINT i = 0; i < 4; i++) {
				this->model->LoadMeshMatrix(g_trailParts[i]);
				TransformVertex(&place.x, &g_trailPlaces[i].x);
				if (this->trailStopped != 0) {
					effects->SetEmissionStopped(this->trailEffects[i], 0);
				}
				if (this->trailEffects[i] != 0) {
					effects->SetPosition(this->trailEffects[i], &place);
				} else {
					this->trailEffects[i] = effects->CreateEffect(0x4E, &place, NULL);
				}
			}
			this->trailStopped = 0;
		} else if (this->trailStopped == 0) {
			effects->SetEmissionStopped(this->trailEffects[0], 1);
			effects->SetEmissionStopped(this->trailEffects[1], 1);
			effects->SetEmissionStopped(this->trailEffects[2], 1);
			effects->SetEmissionStopped(this->trailEffects[3], 1);
			this->trailStopped = 1;
		}
		for (UINT i = 0; i < 4; i++) {
			if (this->tags[i] == -1) {
				this->model->LoadMeshMatrix(g_tagParts[i]);
				TransformVertex(&place.x, &g_freeTagEffectPlaces[i].x);
				if (this->tagEffects[i] != 0) {
					effects->SetPosition(this->tagEffects[i], &place);
				} else {
					this->tagEffects[i] = effects->CreateEffect(0x34, &place, NULL);
				}
			}
		}
	}
	// once a frame, like the registries
	for (UINT i = 0; i < 4 && g_frame; i++) {
		if (this->tags[i] != -1) {
			this->model2->LoadMeshMatrix(g_tagPartsModel2[i]);
			g_missionGeometry->RefreshTagPosition(this->tags[i]);
		}
	}
	PopMatrix();
	this->PlaceProbes();
	if (this->point != -1 && g_frame) {
		place = this->owner->position;
		place.y += 20.0f;
		g_pointRegistry.SetPointPosition(this->point, &place);
	}
	this->EaseSpeed();
}

// Address: 0x000F1FC0
// Makes the body and its state machine for a mission object and gives the owner its sound callback
void __cdecl MakeTrain(CMissionObject * owner) {
	CTrain * object = new CTrain(owner);
	CTrainMachine * machine = new CTrainMachine(owner);
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | 4);
	object->owner = owner;
	machine->owner = owner;
	machine->body = object;
	owner->walker = object;
	owner->attack = machine;
	owner->callback = PlayTrainSound;
}
