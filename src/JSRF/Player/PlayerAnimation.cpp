/* The player's pose, animation layers, trail, cloth and hair */

#include "PlayerItems.hpp"
#include "../Event/PlayerCameraModes.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "PlayerTick.hpp"
#include "../Core/ClothGrid.hpp"

// A cloth's random wobble (each node's swing, and the turn of the side for a cloth of one row), drawn once per 60 Hz
// frame
struct ClothHeld {
	const CClothGrid * owner;
	float wobble[64];
	int angle[64];
};
static ClothHeld s_clothHeld[48];
static UINT s_clothNext;

static ClothHeld * ClothHeldOf(const CClothGrid * cloth) {
	for (UINT i = 0; i < sizeof s_clothHeld / sizeof *s_clothHeld; i++)
		if (s_clothHeld[i].owner == cloth) return &s_clothHeld[i];
	ClothHeld * held = &s_clothHeld[s_clothNext++ % (sizeof s_clothHeld / sizeof *s_clothHeld)];
	memset(held, 0, sizeof *held);
	held->owner = cloth;
	return held;
}

// CClothGrid::StepNodes for a tick shorter than a 60 Hz frame. Velocities stay in moves per frame, so the
// wobble and winds are as strong as at 60 Hz. velocityScale is what a frame keeps of the velocity, so a tick keeps
// the share that compounds to it.
//
// A push becomes velocity on the next tick and is damped again. To add up to a frame's push, a tick's is step * (1 -
// kept per tick) / (1 - kept per frame). With step alone the velocity at 240 Hz was three times too high and flung
// scarves about.
static void StepClothTick(CClothGrid * cloth) {
	D3DVECTOR4 winds[2];
	MGLROTATE rotation;
	D3DVECTOR4 delta;
	D3DVECTOR4 side;
	ClothGridNode * node;
	UINT row;
	UINT i;
	UINT k;
	float step = g_playerStep;
	ClothHeld * held = ClothHeldOf(cloth);
	StoreMatrix(&cloth->matrix);
	for (i = 0; i < cloth->model->matrixCount; i++) {
		PushMatrix();
		TranslateCoord(&cloth->model->meshes[i].placement.position);
		TransformVertex(&cloth->nodes[i].anchor, NULL);
		TransformNormal(&cloth->nodes[i].up, &cloth->nodes[i].alongDir);
		TransformNormal((D3DVECTOR *)&winds[0], (D3DVECTOR *)&cloth->winds[0]);
		TransformNormal((D3DVECTOR *)&winds[1], (D3DVECTOR *)&cloth->winds[1]);
		PopMatrix();
		if (cloth->flags & 1) {
			cloth->nodes[i].position = cloth->nodes[i].anchor;
			cloth->nodes[i].previous = cloth->nodes[i].anchor;
		}
	}
	if ((cloth->flags & 1) == 0) {
		float kept = cloth->velocityScale;
		float gravity = cloth->gravity * step;
		float push = step;
		if (kept > 0.0f && kept < 1.0f) {
			float keptTick = (float)pow((double)kept, (double)step);
			push = step * (1.0f - keptTick) / (1.0f - kept);
			gravity = cloth->gravity * (kept / (1.0f - kept)) * (1.0f - keptTick) / keptTick;
			kept = keptTick;
		}
		float pull = cloth->anchorPull * push;
		node = cloth->nodes;
		node->position = node->anchor;
		node++;
		if (g_playerFrame) {
			cloth->wobblePhase += 0x800;
		}
		int phase = cloth->wobblePhase;
		UINT free = 0;
		for (row = 0; row < cloth->rows; row++) {
			node->position = node->anchor;
			node++;
			for (UINT column = 1; column < cloth->columns; column++, free++) {
				float * wobble = &held->wobble[free & 63];
				int * angle = &held->angle[free & 63];
				node->velocity.y -= gravity;
				vAddProd(&node->position, &node->velocity, kept * step);
				float speed = vNorm(&node->velocity);
				if (g_playerFrame) {
					phase += rint(FRandom() * 16384.0f);
					*wobble = Sin(phase);
				}
				float swing = (float)column * *wobble;
				float amount = (float)(swing * cloth->wobbleStrength) * speed * speed * push;
				if (cloth->rows > 1) {
					TransformNormal((D3DVECTOR *)&side, &node->normal);
				} else {
					D3DVECTOR up = node->up;
					if (up.z != 0.0f) {
						side.x = 1.0f;
						side.y = 1.0f;
						side.z = -((up.x + up.y) / up.z);
					} else if (up.y != 0.0f) {
						side.x = 1.0f;
						side.z = 1.0f;
						side.y = -((up.z + up.x) / up.y);
					} else {
						side.y = 1.0f;
						side.z = 1.0f;
						side.x = -((up.z + up.y) / up.x);
					}
					vNormalized((D3DVECTOR *)&side, (D3DVECTOR *)&side);
					rotation.axis.x = up.x;
					rotation.axis.y = up.y;
					rotation.axis.z = up.z;
					if (g_playerFrame) {
						*angle = rint(FRandom() * 32768.0f);
					}
					rotation.angle = *angle;
					PushIdentityMatrix();
					Rotate(&rotation);
					TransformNormal((D3DVECTOR *)&side, (D3DVECTOR *)&side);
					PopMatrix();
				}
				vAddProd(&node->position, (D3DVECTOR *)&side, amount);
				vDiff((D3DVECTOR *)&delta, &node->anchor, &node->position);
				vAddProd(&node->position, (D3DVECTOR *)&delta, pull);
				if (row == 0) {
					vAddProd(&node->position, (D3DVECTOR *)&winds[0], speed * cloth->windStrength * push);
				} else if (row == cloth->rows - 1) {
					vAddProd(&node->position, (D3DVECTOR *)&winds[1], speed * cloth->windStrength * push);
				}
				node++;
			}
		}
		node = cloth->nodes + 1;
		for (row = 0; row < cloth->rows; row++) {
			for (UINT column = 0; column < cloth->columns - 1; column++) {
				vDiff((D3DVECTOR *)&delta, &node[1].position, &node->position);
				float length = node[1].alongLength;
				vMultNorm((D3DVECTOR *)&delta, (D3DVECTOR *)&delta, length);
				vSum(&node[1].position, &node->position, (D3DVECTOR *)&delta);
				node++;
			}
			node++;
		}
		node = cloth->nodes + 1;
		for (row = 0; row < cloth->rows - 1; row++) {
			node++;
			for (UINT column = 1; column < cloth->columns; column++) {
				vDiff((D3DVECTOR *)&delta, &node[cloth->columns].position, &node->position);
				float length = vNormalizedEx((D3DVECTOR *)&delta, (D3DVECTOR *)&delta);
				if (length != 0.0f) {
					length = (length - node->downLength) * 0.5f;
					vAddProd(&node->position, (D3DVECTOR *)&delta, length);
					vAddProd(&node[cloth->columns].position, (D3DVECTOR *)&delta, -length);
				}
				node++;
			}
		}
		for (k = 0; k < cloth->sphereCount; k++) {
			ModelMesh * mesh = cloth->model->meshes + 1;
			node = cloth->nodes + 1;
			for (row = 0; row < cloth->rows; row++) {
				node++;
				mesh++;
				for (UINT column = 1; column < cloth->columns; column++) {
					float radius = mesh->sphere.radius + cloth->spheres[k].radius;
					if (vDist(&node->position, (D3DVECTOR *)&cloth->spheres[k]) < radius) {
						vDiff((D3DVECTOR *)&delta, &node->position, (D3DVECTOR *)&cloth->spheres[k]);
						vMultNorm((D3DVECTOR *)&delta, (D3DVECTOR *)&delta, radius);
						vSum(&node->position, (D3DVECTOR *)&cloth->spheres[k], (D3DVECTOR *)&delta);
					}
					node++;
					mesh++;
				}
			}
		}
		node = cloth->nodes;
		for (i = 0; i < cloth->model->matrixCount; i++) {
			node->velocity.x = (node->position.x - node->previous.x) / step;
			node->velocity.y = (node->position.y - node->previous.y) / step;
			node->velocity.z = (node->position.z - node->previous.z) / step;
			node->previous = node->position;
			node++;
		}
	} else {
		cloth->flags &= ~1;
	}
	cloth->sphereCount = 0;
}

// Address: 0x0009CBE0
// Phase 7 takes the point's depth for the sort, phase 8 marks the point as drawn
void CPointSprite::DrawListDefault(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_DEPTH2: {
		PushMatrix();
		D3DVECTOR4 position;
		TranslateCoord(&g_pointRegistry.FindPoint(this->point)->position);
		TransformVertex((D3DVECTOR *)&position, NULL);
		this->m_fZ = position.z;
		PopMatrix();
		break;
	}
	case eDRAWPHASE_SORTED2:
		UpdatePointSprite(this->point);
		break;
	}
}

// Address: 0x0009CC40
// Files by type: 0 the 13 models, 1 the overlay model, 2 the shadow model, 3 the ten part models (cloth), 4 the 329
// animations, 8 four more. The poses are made from animation 0xD8, or 0xDA if the character has none.
void CPlayer::LoadCharacterFiles(UINT charId) {
	UINT i = 0;
	CLayeredModel * __ptr32 * file = this->models;   // 32-bit pointers on x64
	do {
		*file = (CLayeredModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, ePLAYERDATA_MODEL, i);
		i++;
		file++;
	} while (i < 13);
	this->gizaModel = (CGizaModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, ePLAYERDATA_GIZAMODEL, 0);
	this->shadowModel = (CShadowModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, ePLAYERDATA_SHADOWMODEL, 0);
	for (UINT part = 0; part < 10; part++) {
		CModel * model = (CModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, ePLAYERDATA_CLOTHMODEL, part);
		if (model != NULL) {
			this->partObjects[part] = new CClothGrid(model);
			if (this->partObjects[part] != NULL) {
				this->partObjects[part]->MakeGrid();
				// with a pointer to the part it compiles differently
				if (this->parts[part].shown != 0) {
					this->partObjects[part]->gravity = this->parts[part].gravity;
					this->partObjects[part]->velocityScale = this->parts[part].velocityScale;
					this->partObjects[part]->anchorPull = this->parts[part].anchorPull;
					this->partObjects[part]->windStrength = this->parts[part].windStrength;
					this->partObjects[part]->winds[0][0] = this->parts[part].firstWind[0];
					this->partObjects[part]->winds[0][1] = this->parts[part].firstWind[1];
					this->partObjects[part]->winds[0][2] = this->parts[part].firstWind[2];
					this->partObjects[part]->winds[0][3] = 0.0f;
					this->partObjects[part]->winds[1][0] = this->parts[part].lastWind[0];
					this->partObjects[part]->winds[1][1] = this->parts[part].lastWind[1];
					this->partObjects[part]->winds[1][2] = this->parts[part].lastWind[2];
					this->partObjects[part]->winds[1][3] = 0.0f;
					this->partObjects[part]->wobbleStrength = this->parts[part].wobbleStrength;
					model->outlineDepth = this->parts[part].modelOutlineDepth;
					this->partObjects[part]->PlaceNodesOnMeshes();
				}
			}
		} else {
			this->partObjects[part] = NULL;
		}
	}
	i = 0;
	Motion * __ptr32 * many = this->animationFiles;   // 32-bit pointers on x64
	do {
		*many = (Motion *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, ePLAYERDATA_MOTION, i);
		i++;
		many++;
	} while (i < 0x149);
	i = 0;
	CameraAnim * __ptr32 * also = this->cameraAnimations;   // 32-bit pointers on x64
	do {
		*also = (CameraAnim *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, ePLAYERDATA_CAMERAMOTION, i);
		i++;
		also++;
	} while (i < 4);
	Motion * animation = EntryAnimation(ePLAYERMOTION_STAND, 1);
	if (animation == NULL) {
		animation = EntryAnimation(ePLAYERMOTION_LONGIDLE, 1);
	}
	this->pose = NewAnimation(animation, 1);
	this->currentPose = NewAnimation(animation, 1);
	this->previousPose = NewAnimation(animation, 1);
	this->scratchPoseA = NewAnimation(animation, 1);
	this->scratchPoseB = NewAnimation(animation, 1);
	this->slowSkatePose = NewAnimation(animation, 1);
	this->fastSkatePose = NewAnimation(animation, 1);
	this->scratchPoseC = NewAnimation(animation, 1);
	PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, animation, 0.0f);
	PoseTreeAtTime(this->models[0]->meshes, this->previousPose, 0, animation, 0.0f);
	PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, animation, 0.0f);
	this->scratchPoseD = NewAnimation(animation, 1);
	PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseD, 0, animation, 0.0f);
}

// Address: 0x0009CF70
void CPlayer::FreePoses() {
	FreeAnimation(this->pose);
	FreeAnimation(this->currentPose);
	FreeAnimation(this->previousPose);
	FreeAnimation(this->scratchPoseA);
	FreeAnimation(this->scratchPoseB);
	FreeAnimation(this->slowSkatePose);
	FreeAnimation(this->fastSkatePose);
	FreeAnimation(this->scratchPoseC);
	FreeAnimation(this->scratchPoseD);
}

// Address: 0x0009CFF0
// Blinks twice every 60 frames: partModels[0] is 2 instead of 1 in frames 0 to 5 and 21 to 25
void CPlayer::Blink() {
	if (this->partModels[0] == ePLAYERMODEL_FACE) {
		UINT phase = this->frameCounter % 0x3C;
		if (phase <= 5) {
			this->partModels[0] = ePLAYERMODEL_FACESHUTEYES;
		}
		if (phase >= 0x15 && phase <= 0x19) {
			this->partModels[0] = ePLAYERMODEL_FACESHUTEYES;
		}
	}
}

// Address: 0x0009D030
void CPlayer::PoseTableAnimation() {
	int animation = GetStateEntry(this->currentAnimation)->firstAnimation;
	float * frame = &this->animationFrame;
	AdvanceMotionFrame(EntryAnimation(animation, 0), frame, GetStateEntry(this->currentAnimation)->firstStep * g_playerStep, FALSE);
	PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(animation, 0), *frame);
	this->poseAnimation = animation;
	this->animationFlags = GetAnimationFlags(animation);
}

// Address: 0x0009D0C0
void CPlayer::PoseSlopeBlend() {
	if (this->facingBackwards != 0) {
		AdvanceMotionFrame(EntryAnimation(ePLAYERMOTION_ROLLBACKWARDS, 0), &this->animationFrame, GetStateEntry(this->currentAnimation)->firstStep * g_playerStep, FALSE);
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_ROLLBACKWARDS, 0), this->animationFrame);
		this->poseAnimation = ePLAYERMOTION_ROLLBACKWARDS;
		this->animationFlags = 0;
		return;
	}
	int speed = this->slopeAngle < 0 ? -this->slopeAngle : this->slopeAngle;
	float target;
	if (speed < 0x18E3) {
		target = (float)speed * 0.00015696124f;
	} else {
		target = 1.0f;
	}
	if (target > this->slopeBlend) {
		this->slopeBlend = this->slopeBlend + 0.06f * g_playerStep;
	}
	if (target < this->slopeBlend) {
		this->slopeBlend = this->slopeBlend - 0.06f * g_playerStep;
	}
	float difference = this->slopeBlend - target;
	if (difference < 0.0f) {
		difference = -difference;
	}
	if (difference <= 0.06 * g_playerStep) {
		this->slopeBlend = target;
	}
	AdvanceMotionFrame(EntryAnimation(ePLAYERMOTION_ROLL, 0), &this->animationFrame, GetStateEntry(this->currentAnimation)->firstStep * g_playerStep, FALSE);
	PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_ROLL, 0), this->animationFrame, EntryAnimation(ePLAYERMOTION_ROLLSLOPE, 0), this->animationFrame, this->slopeBlend);
	this->poseAnimation = ePLAYERMOTION_ROLL;
	this->animationFlags = 0;
}

// Address: 0x0009D260
void CPlayer::PoseSkating() {
	if (this->facingBackwards != 0) {
		PoseTreeAtTime(this->models[0]->meshes, this->slowSkatePose, 0, EntryAnimation(ePLAYERMOTION_SKATEBACKWARDS, 0), this->animationFrame);
		this->animationFlags = 0;
		this->poseAnimation = ePLAYERMOTION_SKATEBACKWARDS;
		return;
	}
	if (this->speedForwards < 0.46296296f) {
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimation(ePLAYERMOTION_LEANRIGHTSLOW, 0), this->animationFrame);
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimation(ePLAYERMOTION_LEANLEFTSLOW, 0), this->animationFrame);
	} else if (this->speedForwards < 0.9259259f) {
		float blend = (this->speedForwards - 0.46296296f) * 2.16f;
		PoseTreeBlend(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimation(ePLAYERMOTION_LEANRIGHTSLOW, 0), this->animationFrame, EntryAnimation(ePLAYERMOTION_LEANRIGHT, 0), this->animationFrame, blend);
		PoseTreeBlend(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimation(ePLAYERMOTION_LEANLEFTSLOW, 0), this->animationFrame, EntryAnimation(ePLAYERMOTION_LEANLEFT, 0), this->animationFrame, blend);
	} else {
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimation(ePLAYERMOTION_LEANRIGHT, 0), this->animationFrame);
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimation(ePLAYERMOTION_LEANLEFT, 0), this->animationFrame);
	}
	this->poseAnimation = ePLAYERMOTION_SKATE4;
	int lower;
	int upper;
	float blend;
	if (this->speedForwards < 0.23148148f) {
		lower = ePLAYERMOTION_SKATE1;
		upper = ePLAYERMOTION_SKATE1;
		this->poseAnimation = ePLAYERMOTION_SKATE1;
		blend = 0.0f;
	} else if (this->speedForwards < 0.46296296f) {
		blend = (this->speedForwards - 0.23148148f) * 4.32f;
		lower = ePLAYERMOTION_SKATE1;
		upper = ePLAYERMOTION_SKATE2;
		this->poseAnimation = ePLAYERMOTION_SKATE1;
	} else if (this->speedForwards < 0.9259259f) {
		blend = (this->speedForwards - 0.46296296f) * 2.16f;
		lower = ePLAYERMOTION_SKATE2;
		upper = ePLAYERMOTION_SKATE3;
	} else if (this->speedForwards < 1.1574074f) {
		blend = (this->speedForwards - 0.9259259f) * 4.32f;
		lower = ePLAYERMOTION_SKATE3;
		upper = ePLAYERMOTION_SKATE4;
	} else {
		lower = ePLAYERMOTION_SKATE4;
		upper = ePLAYERMOTION_SKATE4;
		blend = 0.0f;
	}
	PoseTreeBlend(this->models[0]->meshes, this->slowSkatePose, 0, EntryAnimation(lower, 0), this->animationFrame, EntryAnimation(upper, 0), this->animationFrame, blend);
	if (this->boostPoseWeight > 0.0f) {
		PoseTreeBlend(this->models[0]->meshes, this->slowSkatePose, 0, this->slowSkatePose, 0.0f, EntryAnimation(ePLAYERMOTION_BOOST, 0), this->animationFrame, this->boostPoseWeight);
		this->poseAnimation = ePLAYERMOTION_BOOST;
	}
	if (this->stickLean >= 0.0f) {
		PoseTreeBlend(this->models[0]->meshes, this->slowSkatePose, 0, this->slowSkatePose, 0.0f, this->scratchPoseA, 0.0f, this->stickLean);
	} else if (this->stickLean < 0.0f) {
		PoseTreeBlend(this->models[0]->meshes, this->slowSkatePose, 0, this->slowSkatePose, 0.0f, this->scratchPoseB, 0.0f, -this->stickLean);
	}
	this->animationFlags = 0;
}

// Address: 0x0009D5E0
void CPlayer::PoseSkatingFast() {
	if (this->facingBackwards != 0) {
		PoseTreeAtTime(this->models[0]->meshes, this->fastSkatePose, 0, EntryAnimation(ePLAYERMOTION_SKATEBACKWARDS, 0), this->animationFrame);
	} else {
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimation(ePLAYERMOTION_LEANRIGHT, 0), this->animationFrame);
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimation(ePLAYERMOTION_LEANLEFT, 0), this->animationFrame);
		int lower;
		int upper;
		float blend;
		if (this->speedForwards < 0.46296296f) {
			lower = ePLAYERMOTION_SKATE3;
			upper = ePLAYERMOTION_SKATE3;
			blend = 0.0f;
		} else if (this->speedForwards < 1.1574074f) {
			blend = (this->speedForwards - 0.46296296f) * 1.44f;
			lower = ePLAYERMOTION_SKATE3;
			upper = ePLAYERMOTION_SKATE4;
		} else {
			lower = ePLAYERMOTION_SKATE4;
			upper = ePLAYERMOTION_SKATE4;
			blend = 0.0f;
		}
		PoseTreeBlend(this->models[0]->meshes, this->fastSkatePose, 0, EntryAnimation(lower, 0), this->animationFrame, EntryAnimation(upper, 0), this->animationFrame, blend);
		if (this->boostPoseWeight > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->fastSkatePose, 0, this->fastSkatePose, 0.0f, EntryAnimation(ePLAYERMOTION_BOOST, 0), this->animationFrame, this->boostPoseWeight);
		}
		if (this->stickLean >= 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->fastSkatePose, 0, this->fastSkatePose, 0.0f, this->scratchPoseA, 0.0f, this->stickLean);
		} else if (this->stickLean < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->fastSkatePose, 0, this->fastSkatePose, 0.0f, this->scratchPoseB, 0.0f, -this->stickLean);
		}
	}
	this->animationFlags = 0;
}

// Address: 0x0009D7E0
void CPlayer::PoseFirstFrame() {
	if (this->facingBackwards != 0) {
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(0x4D, 0), 0.0f);
		this->poseAnimation = 0x4D;
		this->animationFlags = 0;
		return;
	}
	PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(0x12, 0), 0.0f);
	this->poseAnimation = 0x12;
	this->animationFlags = 0;
}

// Address: 0x0009D870
void CPlayer::PoseBySlope() {
	if (this->facingBackwards != 0) {
		if (this->slopeAngle < 0) {
			PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_HALFPIPEDOWNBACKWARDS, 0), this->slopeRatio);
			this->animationFlags = 0;
			this->poseAnimation = ePLAYERMOTION_HALFPIPEDOWNBACKWARDS;
			return;
		}
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_HALFPIPEUPBACKWARDS, 0), this->slopeRatio);
		this->animationFlags = 0;
		this->poseAnimation = ePLAYERMOTION_HALFPIPEUPBACKWARDS;
		return;
	}
	if (this->slopeAngle < 0) {
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_HALFPIPEDOWN, 0), this->slopeRatio);
		this->animationFlags = 0;
		this->poseAnimation = ePLAYERMOTION_HALFPIPEDOWN;
		return;
	}
	PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_HALFPIPEUP, 0), this->slopeRatio);
	this->animationFlags = 0;
	this->poseAnimation = ePLAYERMOTION_HALFPIPEUP;
}

// Address: 0x0009D990
void CPlayer::PoseSlideSlopeUp() {
	int turn = ABS(AngleDiff(this->angles[1], this->downHeading));
	float rate;
	if (this->speedForwards < 0.23148148f) {
		rate = 0.5f;
	} else {
		rate = this->speedForwards * 2.16f;
	}
	if (turn < 0x4000) {
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_SKATE1, 0), this->animationFrame);
		this->poseAnimation = ePLAYERMOTION_SKATE1;
	} else if (turn < 0x6AAA) {
		PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_SKATE1, 0), this->animationFrame, EntryAnimation(ePLAYERMOTION_SLIPUP, 0), this->animationFrame, (float)(turn - 0x4000) * 9.155832e-05f);
		this->poseAnimation = turn < 0x5555 ? ePLAYERMOTION_SKATE1 : ePLAYERMOTION_SLIPUP;
	} else {
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_SLIPUP, 0), this->animationFrame);
		this->poseAnimation = ePLAYERMOTION_SLIPUP;
	}
	AdvanceMotionFrame(EntryAnimation(ePLAYERMOTION_SKATE1, 0), &this->animationFrame, rate * g_playerStep, FALSE);
	this->animationFlags = 0;
}

// Address: 0x0009DB30
void CPlayer::PoseSlideSlopeDown() {
	float rate;
	if (this->speedForwards < 0.23148148f) {
		rate = 0.5f;
	} else {
		rate = this->speedForwards * 2.16f;
	}
	PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(ePLAYERMOTION_SLIPDOWN, 0), this->animationFrame);
	AdvanceMotionFrame(EntryAnimation(ePLAYERMOTION_SLIPDOWN, 0), &this->animationFrame, rate * g_playerStep, FALSE);
	this->poseAnimation = ePLAYERMOTION_SLIPDOWN;
	this->animationFlags = 0;
}

// Address: 0x0009DBD0
void CPlayer::PoseEventMotion() {
	if (this->eventPose != 0) {
		float * frame = &this->eventFrame;
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, this->eventPose, *frame);
		if (AdvanceMotionFrame(this->eventPose, frame, 0.5f * g_playerStep, TRUE) == 0) {
			this->poseAnimation = -1;
			this->animationFlags = 0;
		} else {
			this->poseAnimation = -1;
			this->animationFlags = 0;
			this->animationDone = 1;
		}
	} else {
		this->poseAnimation = -1;
		this->animationFlags = 0;
		this->animationDone = 1;
	}
}

// Movement table entry of the current animation
#define STATE_ENTRY(player) ((player)->GetStateEntry((player)->currentAnimation))

// Address: 0x0009DC60
// blendPhase 0 plays the first animation of the entry, 1 blends into the following one and 2 plays that. A
// followBlendKind other than 0, 1 or 2 leaves blend uninitialized (original bug).
void CPlayer::PoseFirstThenFollow() {
	int anim = STATE_ENTRY(this)->firstAnimation;
	int next = STATE_ENTRY(this)->followAnimation;
	switch (this->blendPhase) {
	case BLENDPHASE_FOLLOWS: {
		float * frame = &this->animationFrame;
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(next, 0), *frame);
		if (IsAnimationOnce(next) == 0) {
			AdvanceMotionFrame(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, FALSE);
		} else {
			this->animationDone = AdvanceMotionFrame(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, TRUE);
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		return;
	}
	case BLENDPHASE_BLENDS: {
		__declspec(align(16)) D3DVECTOR4 point;
		float blend;
		switch (STATE_ENTRY(this)->followBlendKind) {
		case PlayerStateEntry::BLEND_LINEAR:
		case 1:
			blend = this->blendProgress;
			break;
		case PlayerStateEntry::BLEND_CURVE:
			this->blendCurve->GetPoint(&point, this->blendProgress);
			blend = point.y;
			break;
		}
		PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(anim, 0), this->blendFromFrame, EntryAnimation(next, 0), 0.0f, blend);
		this->animationFlags = GetAnimationFlags(anim);
		this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep + this->blendProgress;
		if (this->blendProgress >= 1.0f) {
			this->blendPhase = BLENDPHASE_FOLLOWS;
			this->blendProgress = 1.0f;
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		return;
	}
	case BLENDPHASE_FIRST: {
		float * frame = &this->animationFrame;
		PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(anim, 0), *frame);
		this->animationProgress = *frame / (float)EntryAnimation(anim, 0)->frames;
		if (IsAnimationOnce(anim) == 0) {
			AdvanceMotionFrame(EntryAnimation(anim, 0), frame, STATE_ENTRY(this)->firstStep * g_playerStep, FALSE);
		} else if (AdvanceMotionFrame(EntryAnimation(anim, 0), frame, STATE_ENTRY(this)->firstStep * g_playerStep, TRUE)) {
			if (next >= 0) {
				this->blendFromFrame = *frame;
				this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep;
				this->blendPhase = BLENDPHASE_BLENDS;
				*frame = 0.0f;
			} else {
				this->animationDone = 1;
			}
		}
		this->poseAnimation = anim;
		this->animationFlags = GetAnimationFlags(anim);
		return;
	}
	}
}

// Address: 0x0009DF80
// PoseFirstThenFollow with the player's lean blended into each pose by EntryAnimationVariant (1 right, 2 left)
void CPlayer::PoseFirstThenFollowSlope() {
	int anim = STATE_ENTRY(this)->firstAnimation;
	int next = STATE_ENTRY(this)->followAnimation;
	switch (this->blendPhase) {
	case BLENDPHASE_FIRST:
		if (this->slopeFactor > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(anim, 0), this->animationFrame, EntryAnimationVariant(anim, 1), this->animationFrame, this->slopeFactor);
		} else if (this->slopeFactor < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(anim, 0), this->animationFrame, EntryAnimationVariant(anim, 2), this->animationFrame, -this->slopeFactor);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(anim, 0), this->animationFrame);
		}
		this->animationProgress = this->animationFrame / (float)EntryAnimation(anim, 0)->frames;
		if (IsAnimationOnce(anim) == 0) {
			AdvanceMotionFrame(EntryAnimation(anim, 0), &this->animationFrame, STATE_ENTRY(this)->firstStep * g_playerStep, FALSE);
		} else if (AdvanceMotionFrame(EntryAnimation(anim, 0), &this->animationFrame, STATE_ENTRY(this)->firstStep * g_playerStep, TRUE)) {
			if (next >= 0) {
				this->blendFromFrame = this->animationFrame;
				this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep;
				this->blendPhase = BLENDPHASE_BLENDS;
				this->animationFrame = 0.0f;
			} else {
				this->animationDone = 1;
			}
		}
		this->poseAnimation = anim;
		this->animationFlags = GetAnimationFlags(anim);
		break;
	case BLENDPHASE_BLENDS: {
		__declspec(align(16)) D3DVECTOR4 point;
		float blend;
		switch (STATE_ENTRY(this)->followBlendKind) {
		case PlayerStateEntry::BLEND_LINEAR:
		case 1:
			blend = this->blendProgress;
			break;
		case PlayerStateEntry::BLEND_CURVE:
			this->blendCurve->GetPoint(&point, this->blendProgress);
			blend = point.y;
			break;
		}
		if (this->slopeFactor > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimationVariant(anim, 0), this->blendFromFrame, EntryAnimationVariant(anim, 1), this->blendFromFrame, this->slopeFactor);
		} else if (this->slopeFactor < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimationVariant(anim, 0), this->blendFromFrame, EntryAnimationVariant(anim, 2), this->blendFromFrame, -this->slopeFactor);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimationVariant(anim, 0), this->blendFromFrame);
		}
		if (this->slopeFactor > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 1), 0.0f, this->slopeFactor);
		} else if (this->slopeFactor < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 2), 0.0f, -this->slopeFactor);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f);
		}
		PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, this->scratchPoseA, 0.0f, this->scratchPoseB, 0.0f, blend);
		this->animationFlags = GetAnimationFlags(anim);
		this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep + this->blendProgress;
		if (this->blendProgress >= 1.0f) {
			this->blendPhase = BLENDPHASE_FOLLOWS;
			this->blendProgress = 1.0f;
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		break;
	}
	case BLENDPHASE_FOLLOWS:
		if (this->slopeFactor > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), this->animationFrame, EntryAnimationVariant(next, 1), this->animationFrame, this->slopeFactor);
		} else if (this->slopeFactor < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), this->animationFrame, EntryAnimationVariant(next, 2), this->animationFrame, -this->slopeFactor);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimation(next, 0), this->animationFrame);
		}
		if (IsAnimationOnce(next) == 0) {
			AdvanceMotionFrame(EntryAnimation(next, 0), &this->animationFrame, STATE_ENTRY(this)->followStep * g_playerStep, FALSE);
		} else {
			this->animationDone = AdvanceMotionFrame(EntryAnimation(next, 0), &this->animationFrame, STATE_ENTRY(this)->followStep * g_playerStep, TRUE);
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		break;
	}
	float target = this->SlopeFactor();
	if (target > this->slopeFactor) {
		this->slopeFactor = this->slopeFactor + 0.05f * g_playerStep;
		if (this->slopeFactor > target) {
			this->slopeFactor = target;
		}
	} else if (target < this->slopeFactor) {
		this->slopeFactor = this->slopeFactor - 0.05f * g_playerStep;
		if (this->slopeFactor < target) {
			this->slopeFactor = target;
		}
	}
}

// Address: 0x0009E5A0
// PoseFirstThenFollow with skateLean and two phases: 0 blends from the first animation to the following one as it plays,
// 1 plays the following one
void CPlayer::PoseFirstThenFollowLean() {
	int anim = STATE_ENTRY(this)->firstAnimation;
	int next = STATE_ENTRY(this)->followAnimation;
	switch (this->blendPhase) {
	case BLENDPHASE_FIRST: {
		float * frame = &this->animationFrame;
		PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, EntryAnimation(anim, 0), *frame);
		if (this->skateLean > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 1), 0.0f, this->skateLean);
		} else if (this->skateLean < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 2), 0.0f, -this->skateLean);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f);
		}
		float ratio = *frame / (float)EntryAnimation(anim, 0)->frames;
		this->animationProgress = ratio;
		PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, this->scratchPoseA, 0.0f, this->scratchPoseB, 0.0f, ratio);
		if (AdvanceMotionFrame(EntryAnimation(anim, 0), frame, STATE_ENTRY(this)->firstStep * g_playerStep, TRUE)) {
			if (next >= 0) {
				this->blendPhase = BLENDPHASE_BLENDS;
				*frame = 0.0f;
			} else {
				this->animationDone = 1;
			}
		}
		this->poseAnimation = anim;
		this->animationFlags = GetAnimationFlags(anim);
		return;
	}
	case BLENDPHASE_BLENDS: {
		float * frame = &this->animationFrame;
		if (this->skateLean > 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), *frame, EntryAnimationVariant(next, 1), *frame, this->skateLean);
		} else if (this->skateLean < 0.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), *frame, EntryAnimationVariant(next, 2), *frame, -this->skateLean);
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), *frame);
		}
		if (IsAnimationOnce(next) == 0) {
			AdvanceMotionFrame(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, FALSE);
			this->poseAnimation = next;
			this->animationFlags = GetAnimationFlags(next);
			return;
		}
		this->animationDone = AdvanceMotionFrame(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, TRUE);
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		return;
	}
	}
}

// Address: 0x0009E8E0
void CPlayer::SetLayerAnimation(int clip, int frameCount) {
	this->layerAnimation = clip;
	this->layerFramesLeft = frameCount;
	this->layerFrame = 0.0f;
	this->layerWeight = 0;
}

// Movement table entry of an animation
#define STATE_AT(player, id) ((player)->GetStateEntry(id))

// Makes the player's pose for this frame: takes over a newly requested animation, poses it by its poseKind
// and blends it with the old pose, then lays the action, spray, layer, hold and carry animations over it
// with weights that rise and fall. The drawn angles, the looping sounds and the points of the body, the
// trail and the parts follow.
// Address: 0x0009E910
// In order:
//
// - On a new requestedAnimation, turns the player (the root bone's angle moves into angleY, the speeds flip), mirrors
//   the state and starts the blend.
// - Runs the state's update by its poseKind (3 and 4 are skating). Kinds 3, 4, 9, 10 and 13 start PlaySkateSound when the
//   frame tables at 0x0020E740-0x0020E7CB rise from 0 to 1.
// - Blends the state's animation with the previous pose, then adds the layers with weights that rise and fall.
// - Applies the flags and the three model values (1, 5 and 9 mean none).
// - Moves the angles to their targets, then updates the sounds, attachPointsWorld, the trail and the cloth.
void CPlayer::UpdatePose() {
	float oldFrame = this->animationFrame;
	this->animationFlags = 0;
	if (this->requestedAnimation != this->currentAnimation) {
		PoseTreeAtTime(this->models[0]->meshes, this->previousPose, 0, this->pose, 0.0f);
		BOOL keepFrame = (STATE_AT(this, this->currentAnimation)->flags & PlayerStateEntry::KEEPS_FRAME) && this->requestedAnimation == ePLAYERANIMATION_TURNROUND;
		if ((STATE_AT(this, this->currentAnimation)->flags & PlayerStateEntry::TURNS_AFTER) && !keepFrame && STATE_AT(this, this->requestedAnimation)->poseKind != 8) {
			if (this->facingBackwards != 0) {
				short * bone = (short *)this->previousPose->keys->arrays.rotation;
				if (bone != 0) {
					UINT angle = bone[1] + 0x8000 + this->angles[1];
					this->angles[1] = angle;
					this->drawAngles[1] = angle;
					bone[1] = (short)0x8000;
				}
			} else {
				short * bone = (short *)this->previousPose->keys->arrays.rotation;
				if (bone != 0) {
					UINT angle = bone[1] + this->angles[1];
					this->angles[1] = angle;
					this->drawAngles[1] = angle;
					bone[1] = 0;
				}
			}
		}
		if (STATE_AT(this, this->requestedAnimation)->flags & PlayerStateEntry::TURNS_ROUND) {
			short * bone = (short *)this->previousPose->keys->arrays.rotation;
			if (bone != 0) {
				UINT angle = bone[1] + this->angles[1];
				this->angles[1] = angle;
				this->drawAngles[1] = angle;
				bone[1] = 0;
			}
			this->speedForwards *= -1.0f;
			this->deceleration *= -1.0f;
		}
		// the first blend step is this tick's share too
		this->blendWeight = STATE_AT(this, this->requestedAnimation)->blendStep * g_playerStep;
		int previous = this->currentAnimation;
		if ((this->currentAnimation == ePLAYERANIMATION_SKATE && this->requestedAnimation == ePLAYERANIMATION_SKATEFAST) || (this->currentAnimation == ePLAYERANIMATION_SKATEFAST && this->requestedAnimation == ePLAYERANIMATION_SKATE)) {
			this->blendWeight = 1.0f;
		} else {
			if (!keepFrame) {
				this->animationFrame = 0.0f;
			}
			if (this->requestedAnimation == ePLAYERANIMATION_SKATEFAST) {
				this->fastSkateBlend = 1.0f;
			}
			if (this->requestedAnimation == ePLAYERANIMATION_SKATE) {
				this->fastSkateBlend = 0.0f;
			}
		}
		this->blendPhase = BLENDPHASE_FIRST;
		if (this->requestedAnimation == ePLAYERANIMATION_ROLL) {
			int speed = ABS(this->slopeAngle);
			if (speed < 0x18E3) {
				this->slopeBlend = (float)speed * 0.00015696124f;
			} else {
				this->slopeBlend = 1.0f;
			}
		}
		if (this->requestedAnimation != ePLAYERANIMATION_JUMPTURN) {
			if (STATE_AT(this, previous)->flags & PlayerStateEntry::BACKWARDS_AFTER) {
				this->facingBackwards = 1;
			} else if (STATE_AT(this, this->currentAnimation)->flags & PlayerStateEntry::FORWARDS_AFTER) {
				this->facingBackwards = 0;
			}
			if (STATE_AT(this, this->requestedAnimation)->flags & PlayerStateEntry::BACKWARDS) {
				this->facingBackwards = 1;
			} else if (STATE_AT(this, this->requestedAnimation)->flags & PlayerStateEntry::FORWARDS) {
				this->facingBackwards = 0;
			}
		}
	}
	this->animationDone = 0;
	this->currentAnimation = this->requestedAnimation;
	this->poseAnimation = -1;
	BYTE keyA;
	BYTE keyB;
	float blend;
	switch (STATE_AT(this, this->requestedAnimation)->poseKind) {
	case PlayerStateEntry::POSE_TABLE:
		this->PoseTableAnimation();
		break;
	case PlayerStateEntry::POSE_SLOPE_BLEND:
		this->PoseSlopeBlend();
		break;
	case PlayerStateEntry::POSE_SKATE:
	case PlayerStateEntry::POSE_SKATE_FAST:
		if (((this->dashTimer > 0 || this->boostTimer > 0) && this->ramTimer == 0 && this->tiredTimer == 0)) {
			this->boostPoseWeight += 0.083333336f * g_playerStep;
			if (this->boostPoseWeight > 1.0f) {
				this->boostPoseWeight = 1.0f;
			}
		} else {
			this->boostPoseWeight -= 0.083333336f * g_playerStep;
			if (this->boostPoseWeight < 0.0f) {
				this->boostPoseWeight = 0.0f;
			}
		}
		this->PoseSkating();
		this->PoseSkatingFast();
		PoseTreeBlend(this->models[0]->meshes, this->currentPose, 0, this->slowSkatePose, 0.0f, this->fastSkatePose, 0.0f, this->fastSkateBlend);
		if (this->boostPoseWeight > 0.0f && this->facingBackwards == 0) {
			this->animationFlags |= eANIMFLAG_HEADWIND;
		}
		if (this->speedForwards < 0.9259259f) {
			this->fastSkateBlend -= 0.083333336f * g_playerStep;
			if (this->fastSkateBlend < 0.0f) {
				this->fastSkateBlend = 0.0f;
			}
			PlayerStateEntry * entry = STATE_AT(this, this->currentAnimation);
			float speed = this->animationSpeed;
			blend = (speed * entry->firstStep);
		} else {
			this->fastSkateBlend += 0.083333336f * g_playerStep;
			if (this->fastSkateBlend > 1.0f) {
				this->fastSkateBlend = 1.0f;
			}
			if (ABS(this->stickLean) < 0.1f) {
				PlayerStateEntry * entry = STATE_AT(this, this->currentAnimation);
				float speed = this->animationSpeed;
				blend = (speed * entry->firstStep);
			} else {
				float speed = ABS(this->stickLean) + 1.0f;
				PlayerStateEntry * entry = STATE_AT(this, this->currentAnimation);
				blend = (speed * entry->firstStep);
			}
		}
		if (this->boostTimer > 0) {
			blend = 0.8f;
		} else if (this->dashTimer > 0) {
			blend = 0.65f;
		} else if (this->CountHolders() != 0 || blend > 1.0f) {
			blend = 1.0f;
		}
		keyA = g_skateSoundFramesA[(int)this->animationFrame];
		keyB = g_skateSoundFramesB[(int)this->animationFrame];
		AdvanceMotionFrame(EntryAnimation(ePLAYERMOTION_SKATE1, 0), &this->animationFrame, blend * g_playerStep, FALSE);
		{
			int frame = (int)this->animationFrame;
			BYTE nextB = g_skateSoundFramesB[frame];
			if ((keyA == 0 && g_skateSoundFramesA[frame] == 1) || (keyB == 0 && nextB == 1)) {
				this->PlaySkateSound(0);
			}
		}
		break;
	case PlayerStateEntry::POSE_FIRST_FRAME:
		this->PoseFirstFrame();
		break;
	case PlayerStateEntry::POSE_BY_SLOPE:
		this->PoseBySlope();
		break;
	case PlayerStateEntry::POSE_SLIDE_SLOPE_UP:
		keyA = g_slideSlopeUpSoundFramesA[(int)this->animationFrame];
		keyB = g_slideSlopeUpSoundFramesB[(int)this->animationFrame];
		this->PoseSlideSlopeUp();
		{
			int frame = (int)this->animationFrame;
			BYTE nextB = g_slideSlopeUpSoundFramesB[frame];
			if ((keyA == 0 && g_slideSlopeUpSoundFramesA[frame] == 1) || (keyB == 0 && nextB == 1)) {
				this->PlaySkateSound(1);
			}
		}
		break;
	case PlayerStateEntry::POSE_SLIDE_SLOPE_DOWN:
		keyA = g_slideSlopeDownSoundFrames[(int)this->animationFrame];
		this->PoseSlideSlopeDown();
		if (keyA == 0 && g_slideSlopeDownSoundFrames[(int)this->animationFrame] == 1) {
			this->PlaySkateSound(1);
		}
		break;
	case PlayerStateEntry::POSE_EVENT:
		this->PoseEventMotion();
		break;
	case PlayerStateEntry::POSE_FIRST_THEN_FOLLOW:
		this->PoseFirstThenFollow();
		break;
	case PlayerStateEntry::POSE_FIRST_THEN_FOLLOW_SLOPE:
		this->PoseFirstThenFollowSlope();
		break;
	case PlayerStateEntry::POSE_FIRST_THEN_FOLLOW_LEAN:
		this->PoseFirstThenFollowLean();
		break;
	case PlayerStateEntry::POSE_SKATE_THEN_FOLLOW:
		keyA = g_skateSoundFramesA[(int)this->animationFrame];
		keyB = g_skateSoundFramesB[(int)this->animationFrame];
		this->PoseFirstThenFollow();
		{
			int frame = (int)this->animationFrame;
			BYTE nextB = g_skateSoundFramesB[frame];
			if ((keyA == 0 && g_skateSoundFramesA[frame] == 1) || (keyB == 0 && nextB == 1)) {
				this->PlaySkateSound(0);
			}
		}
		break;
	}

	if (this->currentAnimation == ePLAYERANIMATION_EVENT) {
		if (this->transitionWeight < 1.0f) {
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->previousPose, 0.0f, this->currentPose, 0.0f, this->transitionWeight);
			this->transitionWeight = g_playerStep / (this->transitionSeconds * 60.0f) + this->transitionWeight;
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->currentPose, 0.0f);
		}
	} else {
		if (this->blendWeight < 1.0f) {
			__declspec(align(16)) D3DVECTOR4 point;
			float weight;
			switch (STATE_AT(this, this->currentAnimation)->blendKind) {
			case PlayerStateEntry::BLEND_LINEAR:
			case 1:
				weight = this->blendWeight;
				break;
			case PlayerStateEntry::BLEND_CURVE:
				this->blendCurve->GetPoint(&point, this->blendWeight);
				weight = point.y;
				break;
			}
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->previousPose, 0.0f, this->currentPose, 0.0f, weight);
			this->blendWeight = STATE_AT(this, this->currentAnimation)->blendStep * g_playerStep + this->blendWeight;
		} else {
			PoseTreeAtTime(this->models[0]->meshes, this->pose, 0, this->currentPose, 0.0f);
		}
	}

	int animation = this->poseAnimation;
	if (animation >= 0) {
		AnimationPartRecord * frameFlags = &this->animationParts[animation];
		this->partModels[0] = frameFlags->models[0];
		this->partModels[1] = frameFlags->models[1];
		this->partModels[2] = frameFlags->models[2];
		this->animationFlags |= frameFlags->flags;
	} else {
		this->partModels[0] = ePLAYERMODEL_FACE;
		this->partModels[1] = ePLAYERMODEL_LEFTHAND;
		this->partModels[2] = ePLAYERMODEL_RIGHTHAND;
	}
	int sequence = this->EntryAnimationIndex(animation);
	for (UINT i = 0; i < this->frameFlagLists->count; i++) {
		PlayerFlagList * list = &this->frameFlagLists->lists[i];
		if (list->animation == sequence) {
			UINT frame = (UINT)this->animationFrame;
			if (frame < list->count) {
				this->partModels[0] = list->flags[frame * 4];
				this->partModels[1] = list->flags[frame * 4 + 1];
				this->partModels[2] = list->flags[frame * 4 + 2];
				this->animationFlags |= list->flags[frame * 4 + 3];
			}
		}
	}
	if (this->movementState == MOVESTATE_TALKTURN) {
		DWORD value = g_lpActMan->GetGlobal(eGLOBAL_TALKPARTMODEL0);
		if (value != 0xFFFFFFFF) {
			this->partModels[0] = g_partModel0Variants[value];
		}
		value = g_lpActMan->GetGlobal(eGLOBAL_TALKPARTMODEL1);
		if (value != 0xFFFFFFFF) {
			this->partModels[1] = g_partModel1Variants[value];
		}
		value = g_lpActMan->GetGlobal(eGLOBAL_TALKPARTMODEL2);
		if (value != 0xFFFFFFFF) {
			this->partModels[2] = g_partModel2Variants[value];
		}
	}

	// Layers of other animations, each with a weight that rises while it plays and falls after
	if (this->layersDisabled == 0) {
		int modelA = ePLAYERMODEL_FACE;
		int modelB = ePLAYERMODEL_LEFTHAND;
		int modelC = ePLAYERMODEL_RIGHTHAND;
		UINT flags = 0;
		if (this->actionFramesLeft > 0) {
			this->actionWeight += 1.0f * g_playerStep;
			if (this->actionWeight > 1.0f) {
				this->actionWeight = 1.0f;
			}
			if (g_playerFrame) {
				this->actionFramesLeft -= 1;
			}
		} else if (this->actionWeight > 0.0f) {
			this->actionWeight -= 1.0f * g_playerStep;
			if (this->actionWeight < 0.0f) {
				this->actionWeight = 0.0f;
			}
		}
		if (this->actionWeight > 0.0f) {
			AnimationPartRecord * frameFlags = &this->animationParts[this->actionAnimation];
			if (frameFlags->models[0] != ePLAYERMODEL_FACE) {
				modelA = frameFlags->models[0];
			}
			if (frameFlags->models[1] != ePLAYERMODEL_LEFTHAND) {
				modelB = frameFlags->models[1];
			}
			if (frameFlags->models[2] != ePLAYERMODEL_RIGHTHAND) {
				modelC = frameFlags->models[2];
			}
			flags = frameFlags->flags;
			if (IsAnimationOnce(this->actionAnimation) == 0) {
				AdvanceMotionFrame(EntryAnimation(this->actionAnimation, 0), &this->actionFrame, 0.5f * g_playerStep, FALSE);
			} else {
				AdvanceMotionFrame(EntryAnimation(this->actionAnimation, 0), &this->actionFrame, 0.5f * g_playerStep, TRUE);
			}
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTreeOverlaid(this->models[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(this->actionAnimation, 0), this->actionFrame);
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->actionWeight);
		}
		if (this->sprayPlaying != 0 || this->sprayWeight > 0.0f) {
			if (this->sprayPlaying != 0) {
				AnimationPartRecord * frameFlags = &this->animationParts[this->sprayAnimation];
				if (frameFlags->models[0] != ePLAYERMODEL_FACE) {
					modelA = frameFlags->models[0];
				}
				if (frameFlags->models[1] != ePLAYERMODEL_LEFTHAND) {
					modelB = frameFlags->models[1];
				}
				if (frameFlags->models[2] != ePLAYERMODEL_RIGHTHAND) {
					modelC = frameFlags->models[2];
				}
				flags |= frameFlags->flags;
				if (this->sprayingTag != 0) {
					this->animationFlags |= eANIMFLAG_SPRAYTAG;
				} else {
					this->animationFlags |= eANIMFLAG_SPRAYAIR;
				}
				this->sprayWeight += 0.083333336f * g_playerStep;
				if (this->sprayWeight > 1.0f) {
					this->sprayWeight = 1.0f;
				}
				if (AdvanceMotionFrame(EntryAnimation(this->sprayAnimation, 0), &this->sprayFrame, 0.5f * g_playerStep, TRUE)) {
					this->sprayingTag = 0;
					this->sprayPlaying = 0;
					this->tagOutline = 0;
				}
			} else {
				this->sprayWeight -= 0.083333336f * g_playerStep;
				if (this->sprayWeight < 0.0f) {
					this->sprayWeight = 0.0f;
				}
			}
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTreeOverlaid(this->models[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(this->sprayAnimation, 0), this->sprayFrame);
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->sprayWeight);
		}
		if (this->layerFramesLeft > 0) {
			this->layerWeight += 0.083333336f * g_playerStep;
			if (this->layerWeight > 1.0f) {
				this->layerWeight = 1.0f;
			}
			if (g_playerFrame) {
				this->layerFramesLeft -= 1;
			}
		} else if (this->layerWeight > 0.0f) {
			this->layerWeight -= 0.083333336f * g_playerStep;
			if (this->layerWeight < 0.0f) {
				this->layerWeight = 0.0f;
			}
		}
		if (this->layerWeight > 0.0f) {
			AnimationPartRecord * frameFlags = &this->animationParts[this->layerAnimation];
			if (frameFlags->models[0] != ePLAYERMODEL_FACE) {
				modelA = frameFlags->models[0];
			}
			if (frameFlags->models[1] != ePLAYERMODEL_LEFTHAND) {
				modelB = frameFlags->models[1];
			}
			if (frameFlags->models[2] != ePLAYERMODEL_RIGHTHAND) {
				modelC = frameFlags->models[2];
			}
			flags |= frameFlags->flags;
			if (IsAnimationOnce(this->layerAnimation) == 0) {
				AdvanceMotionFrame(EntryAnimation(this->layerAnimation, 0), &this->layerFrame, 0.5f * g_playerStep, FALSE);
			} else {
				AdvanceMotionFrame(EntryAnimation(this->layerAnimation, 0), &this->layerFrame, 0.5f * g_playerStep, TRUE);
			}
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTreeOverlaid(this->models[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(this->layerAnimation, 0), this->layerFrame);
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->layerWeight);
		}
		if (this->CountHolders() != 0) {
			this->holdLayerWeight += 0.083333336f * g_playerStep;
			if (this->holdLayerWeight > 1.0f) {
				this->holdLayerWeight = 1.0f;
			}
		} else {
			this->holdLayerWeight -= 0.083333336f * g_playerStep;
			if (this->holdLayerWeight < 0.0f) {
				this->holdLayerWeight = 0.0f;
			}
		}
		if (this->holdLayerWeight > 0.0f) {
			if (this->animationParts[ePLAYERMOTION_HOLD].models[0] != ePLAYERMODEL_FACE) {
				modelA = this->animationParts[ePLAYERMOTION_HOLD].models[0];
			}
			if (this->animationParts[ePLAYERMOTION_HOLD].models[1] != ePLAYERMODEL_LEFTHAND) {
				modelB = this->animationParts[ePLAYERMOTION_HOLD].models[1];
			}
			if (this->animationParts[ePLAYERMOTION_HOLD].models[2] != ePLAYERMODEL_RIGHTHAND) {
				modelC = this->animationParts[ePLAYERMOTION_HOLD].models[2];
			}
			flags |= this->animationParts[ePLAYERMOTION_HOLD].flags;
			AdvanceMotionFrame(EntryAnimation(ePLAYERMOTION_HOLD, 0), &this->holdLayerFrame, 0.5f * g_playerStep, FALSE);
			PoseTreeAtTime(this->models[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTreeOverlaid(this->models[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(ePLAYERMOTION_HOLD, 0), this->holdLayerFrame);
			PoseTreeBlend(this->models[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->holdLayerWeight);
		}
		if (this->carryAnimation > 0) {
			switch (this->currentAnimation) {
			case ePLAYERANIMATION_STANDWITHBALL:
			case ePLAYERANIMATION_IDLEWITHBALL:
			case ePLAYERANIMATION_CATCHBALL1:
			case ePLAYERANIMATION_CATCHBALL2:
			case ePLAYERANIMATION_TAKEBALL:
				break;
			default: {
				AnimationPartRecord * frameFlags = &this->animationParts[this->carryAnimation];
				if (frameFlags->models[0] != ePLAYERMODEL_FACE) {
					modelA = frameFlags->models[0];
				}
				if (frameFlags->models[1] != ePLAYERMODEL_LEFTHAND) {
					modelB = frameFlags->models[1];
				}
				if (frameFlags->models[2] != ePLAYERMODEL_RIGHTHAND) {
					modelC = frameFlags->models[2];
				}
				flags |= frameFlags->flags;
				if (IsAnimationOnce(this->carryAnimation) == 0) {
					AdvanceMotionFrame(EntryAnimation(this->carryAnimation, 0), &this->carryFrame, 0.5f * g_playerStep, FALSE);
				} else if (AdvanceMotionFrame(EntryAnimation(this->carryAnimation, 0), &this->carryFrame, 0.5f * g_playerStep, TRUE)) {
					this->carryAnimation = ePLAYERMOTION_CARRYBALL;
					this->carryFrame = 0.0f;
				}
				PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, EntryAnimation(this->carryAnimation, 0), this->carryFrame);
				break;
			}
			}
		}
		if (modelA != ePLAYERMODEL_FACE) {
			this->partModels[0] = modelA;
		}
		if (modelB != ePLAYERMODEL_LEFTHAND) {
			this->partModels[1] = modelB;
		}
		if (modelC != ePLAYERMODEL_RIGHTHAND) {
			this->partModels[2] = modelC;
		}
		this->animationFlags |= flags;
	}

	// The angles follow their targets
	this->drawAngles[0] = TurnAngle(this->drawAngles[0], this->angles[0], PlayerShare(&PlayerTickOf(this)->shareRestX, ABS(AngleDiff(this->drawAngles[0], this->angles[0])), 5));
	this->drawAngles[1] = TurnAngle(this->drawAngles[1], this->angles[1], PlayerWhole(&PlayerTickOf(this)->leanRest, 0x71C));
	this->drawAngles[2] = TurnAngle(this->drawAngles[2], this->angles[2], PlayerShare(&PlayerTickOf(this)->shareRestZ, ABS(AngleDiff(this->drawAngles[2], this->angles[2])), 5));

	// The sounds of the movement flags
	if (this->animationFlags & (eANIMFLAG_GRIND1 | eANIMFLAG_GRIND0)) {
		UINT id = (UINT)this->railFlags >> 16;
		if (this->grindLoopSound < 0) {
			this->grindLoopSound = this->StartGrindLoop(id);
			this->grindLoopKind = id;
		} else if (this->grindLoopKind != id) {
			StopSound(this->grindLoopSound);
			this->grindLoopSound = this->StartGrindLoop(id);
			this->grindLoopKind = id;
		} else if (IsSoundPlaying(this->grindLoopSound) != 0) {
			SetSoundPosition3D(this->grindLoopSound, &this->position);
		} else {
			this->grindLoopSound = this->StartGrindLoop(this->grindLoopKind);
		}
	} else if (this->grindLoopSound >= 0) {
		StopSound(this->grindLoopSound);
		this->grindLoopSound = -1;
	}
	this->FollowFallVoice();
	FollowPlayerSounds(this);   // the player's other sounds follow too
	if ((this->animationFlags & eANIMFLAG_TIRED) && this->stamina < this->stats->tiredStamina) {
		if (this->tiredLoopSound < 0) {
			this->tiredLoopSound = this->StartTiredLoop();
		} else if (IsSoundPlaying(this->tiredLoopSound) != 0) {
			SetSoundPosition3D(this->tiredLoopSound, &this->position);
		} else {
			this->tiredLoopSound = this->StartTiredLoop();
		}
	} else if (this->tiredLoopSound >= 0) {
		StopSound(this->tiredLoopSound);
		this->tiredLoopSound = -1;
	}
	if ((this->animationFlags & eANIMFLAG_VOICE) && oldFrame < this->stats->voiceSeconds * 30.0f && this->stats->voiceSeconds * 30.0f <= this->animationFrame) {
		this->PlayAnimationVoice();
	}
	if (this->animationLocked != 0 && this->animationDone != 0) {
		this->animationLocked = 0;
	}

	// Draw the pose once to place the bones, then take the player's points from them
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateX(this->drawAngles[0]);
	RotateZ(this->drawAngles[2]);
	RotateY(this->drawAngles[1] + 0x8000);
	this->models[0]->Animate(this->pose, 0.0f);
	PopMatrix();
	for (UINT i = 0; i < 0x15; i++) {
		PushIdentityMatrix();
		UINT mesh = this->attachPoints[i].mesh;
		this->models[0]->LoadMeshMatrix(mesh);
		TransformVertex(&this->attachPointsWorld[i], &this->attachPoints[i].position);
		if (i == 0xB) {
			D3DVECTOR up;
			up.x = 0.0f;
			up.y = 1.0f;
			up.z = 0.0f;
			TransformNormal(&this->upDirection, &up);
		}
		PopMatrix();
	}

	// The trail: direction and length from the last position, intensity by the speed
	float giza = 0.0f;
	float shrink = 1.0f;
	float growth = 1.0f;
	// this tick's move, with its length scaled to a frame's
	vDiff(&this->moveVector, &this->position, &PlayerTickOf(this)->tickFrom);
	this->moveLength = vNorm(&this->moveVector) / g_playerStep;
	if (this->moveLength > 0.0f) {
		vNormalized(&this->moveVector, &this->moveVector);
	} else {
		this->moveVector.x = 0.0f;
		this->moveVector.y = 0.0f;
		this->moveVector.z = 0.0f;
	}
	switch (STATE_AT(this, this->currentAnimation)->trailKind) {
	case PlayerStateEntry::TRAIL_NO:
		giza = 0.0f;
		shrink = GS(GIZA_NO_T);
		break;
	case PlayerStateEntry::TRAIL_SPEED:
		if (this->speedForwards < this->stats->move[0].trickJumpThresh) {
			giza = 0.0f;
		} else {
			giza = GS(GIZA_SPEED_R) * this->moveLength * this->moveLength;
		}
		shrink = GS(GIZA_SPEED_S);
		growth = GS(GIZA_SPEED_T);
		break;
	case PlayerStateEntry::TRAIL_GRIND:
		if (this->speedForwards < this->stats->move[0].trickJumpThresh) {
			giza = 0.0f;
		} else {
			giza = GS(GIZA_GRIND_R) * this->moveLength * this->moveLength;
		}
		shrink = GS(GIZA_GRIND_S);
		growth = GS(GIZA_GRIND_T);
		break;
	case PlayerStateEntry::TRAIL_NORMAL:
		giza = GS(GIZA_NORMAL_R) * this->moveLength * this->moveLength;
		shrink = GS(GIZA_NORMAL_S);
		growth = GS(GIZA_NORMAL_T);
		break;
	case PlayerStateEntry::TRAIL_SDASH:
		giza = GS(GIZA_SDASH_R) * this->moveLength * this->moveLength;
		shrink = GS(GIZA_SDASH_S);
		growth = GS(GIZA_SDASH_T);
		break;
	}
	if (this->streakIntensity > giza) {
		this->streakIntensity -= shrink * g_playerStep;
		if (this->streakIntensity < giza) {
			this->streakIntensity = giza;
		}
	}
	if (this->streakIntensity < giza) {
		this->streakIntensity = growth * g_playerStep + this->streakIntensity;
		if (this->streakIntensity > giza) {
			this->streakIntensity = giza;
		}
	}

	// Cloth parts: eight points and the part's node, then a step by the tick's share of a frame
	PushMatrix();
	for (UINT part = 0; part < 10; part++) {
		if (this->partObjects[part] != 0 && this->parts[part].shown != 0) {
			for (UINT bone = 0; bone < 8; bone++) {
				if (this->parts[part].bones[bone].enabled != 0) {
					Sphere sphere;
					this->models[this->modelIndex]->LoadMeshMatrix(this->parts[part].bones[bone].node);
					TransformVertex(&sphere.centre, &this->parts[part].bones[bone].position);
					sphere.radius = this->parts[part].bones[bone].radius;
					this->partObjects[part]->AddSphere(&sphere);
				}
			}
			this->models[this->modelIndex]->LoadMeshMatrix(this->parts[part].node);
			if (g_playerStep == 1.0f) {
				this->partObjects[part]->StepNodes();
			} else {
				StepClothTick(this->partObjects[part]);
			}
		}
	}
	PopMatrix();

	// The tag outline, light and wetness values for the model
	this->backTagOwner = 1.75f;
	this->modelShaderValue3 = 1.75f;
	this->backTagFade = 0.0f;
	this->modelShaderValue1 = 0.0f;
	if (this->hasBackTag != 0) {
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->backTagId);
		if (tag != 0) {
			this->backTagFade = 1.0f - tag->stamina / tag->maxStamina;
			this->backTagOwner = (float)(tag->frontTagState & 7) * 0.25f;
		}
	}
	this->region = g_stageRegions.FindRegion(&this->position, this->region);
	this->lightValue = g_stageRegions.GetLightValue(&this->position, this->region);
}

// Address: 0x0020E740
BYTE g_skateSoundFramesA[0x1C] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// Address: 0x0020E75C
BYTE g_skateSoundFramesB[0x1C] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// Address: 0x0020E778
BYTE g_slideSlopeUpSoundFramesA[0x1C] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// Address: 0x0020E794
BYTE g_slideSlopeUpSoundFramesB[0x1C] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// Address: 0x0020E7B0
BYTE g_slideSlopeDownSoundFrames[0x1C] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// The points of two curves from 0 to 1, one that slows down and one that speeds up; nothing reads them
// Address: 0x0020E7D0
float g_unusedEaseOutPoints[11][3] = {
	{ 0.0f, 0.0f, 0.0f }, { 0.184f, 0.0f, 0.0f }, { 0.35f, 0.0f, 0.0f }, { 0.5f, 0.0f, 0.0f },
	{ 0.629f, 0.0f, 0.0f }, { 0.741f, 0.0f, 0.0f }, { 0.833f, 0.0f, 0.0f }, { 0.905f, 0.0f, 0.0f },
	{ 0.958f, 0.0f, 0.0f }, { 0.99f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }
};

// Address: 0x0020E858
float g_unusedEaseInPoints[11][3] = {
	{ 0.0f, 0.0f, 0.0f }, { 0.01f, 0.0f, 0.0f }, { 0.027f, 0.0f, 0.0f }, { 0.064f, 0.0f, 0.0f },
	{ 0.121f, 0.0f, 0.0f }, { 0.199f, 0.0f, 0.0f }, { 0.301f, 0.0f, 0.0f }, { 0.43f, 0.0f, 0.0f },
	{ 0.588f, 0.0f, 0.0f }, { 0.777f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }
};

// Address: 0x0020E8DC
UINT g_partModel0Variants[4] = {
	ePLAYERMODEL_FACE, ePLAYERMODEL_FACESHUTEYES, ePLAYERMODEL_FACESMILE, ePLAYERMODEL_FACEGRIMACE
};

// Address: 0x0020E8EC
UINT g_partModel1Variants[4] = {
	ePLAYERMODEL_LEFTHAND, ePLAYERMODEL_LEFTHANDOPEN, ePLAYERMODEL_LEFTHANDFIST, 8
};

// Address: 0x0020E8FC
UINT g_partModel2Variants[4] = {
	ePLAYERMODEL_RIGHTHAND, ePLAYERMODEL_RIGHTHANDOPEN, ePLAYERMODEL_RIGHTHANDFIST, ePLAYERMODEL_RIGHTHANDCAN
};
