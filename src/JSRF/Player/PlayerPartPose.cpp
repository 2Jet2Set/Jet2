/* The player's pose, animation layers, trail, cloth and hair */

#include "PlayerPartSettings.hpp"
#include "../Event/PlayerCameraModes.hpp" // TurnAngle
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "PlayerTick.hpp"
#include "../Effect/ClothGrid_MAYBE.hpp"

// A cloth's random wobble (each node's swing, and the turn of the side for a cloth of one row), drawn once per 60 Hz
// frame
struct ClothHeld {
	const CClothGrid_MAYBE * owner;
	float wobble[64];
	int angle[64];
};
static ClothHeld s_clothHeld[48];
static UINT s_clothNext;

static ClothHeld * ClothHeldOf(const CClothGrid_MAYBE * cloth) {
	for (UINT i = 0; i < sizeof s_clothHeld / sizeof *s_clothHeld; i++)
		if (s_clothHeld[i].owner == cloth) return &s_clothHeld[i];
	ClothHeld * held = &s_clothHeld[s_clothNext++ % (sizeof s_clothHeld / sizeof *s_clothHeld)];
	memset(held, 0, sizeof *held);
	held->owner = cloth;
	return held;
}

// CClothGrid_MAYBE::StepNodes for a tick shorter than a 60 Hz frame. Velocities stay in moves per frame, so the
// wobble and winds are as strong as at 60 Hz. velocityScale is what a frame keeps of the velocity, so a tick keeps
// the share that compounds to it.
//
// A push becomes velocity on the next tick and is damped again. To add up to a frame's push, a tick's is step * (1 -
// kept per tick) / (1 - kept per frame). With step alone the velocity at 240 Hz was three times too high and flung
// scarves about.
static void StepClothTick(CClothGrid_MAYBE * cloth) {
	D3DVECTOR4 winds[2];
	MGLROTATE rotation;
	D3DVECTOR4 delta;
	D3DVECTOR4 side;
	ClothGridNode_MAYBE * node;
	UINT row;
	UINT i;
	UINT k;
	float step = g_playerStep;
	ClothHeld * held = ClothHeldOf(cloth);
	StoreMatrix(cloth->matrix);
	for (i = 0; i < cloth->model->matrixCount; i++) {
		PushMatrix();
		SetTranslateTransformedCoord(&cloth->model->meshes[i].nodeMatrix.m[0]);
		TransformVertex(&cloth->nodes[i].anchor.x, NULL);
		TransformNormal(&cloth->nodes[i].up.x, &cloth->nodes[i].alongDir.x);
		TransformNormal(&winds[0].x, &cloth->winds[0].x);
		TransformNormal(&winds[1].x, &cloth->winds[1].x);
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
					TransformNormal(&side.x, &node->normal.x);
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
					rotation.axis[0] = up.x;
					rotation.axis[1] = up.y;
					rotation.axis[2] = up.z;
					if (g_playerFrame) {
						*angle = rint(FRandom() * 32768.0f);
					}
					rotation.angle = *angle;
					PushIdentityMatrix();
					Rotate(&rotation);
					TransformNormal(&side.x, &side.x);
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
		for (k = 0; k < cloth->vectorCount; k++) {
			ProgressMesh * mesh = cloth->model->meshes + 1;
			node = cloth->nodes + 1;
			for (row = 0; row < cloth->rows; row++) {
				node++;
				mesh++;
				for (UINT column = 1; column < cloth->columns; column++) {
					float radius = mesh->sphere.w + cloth->vectors[k].w;
					if (vDist(&node->position, (D3DVECTOR *)&cloth->vectors[k]) < radius) {
						vDiff((D3DVECTOR *)&delta, &node->position, (D3DVECTOR *)&cloth->vectors[k]);
						vMultNorm((D3DVECTOR *)&delta, (D3DVECTOR *)&delta, radius);
						vSum(&node->position, (D3DVECTOR *)&cloth->vectors[k], (D3DVECTOR *)&delta);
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
	cloth->vectorCount = 0;
}

#define ABS(x) ((x) < 0 ? -(x) : (x))
void __stdcall DrawPointForAction(int point);

// Address: 0x0009CBE0
// Phase 7 takes the point's depth for the sort, phase 8 marks the point as drawn
void PointDrawAction::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 7: {
		PushMatrix();
		D3DVECTOR4 position;
		SetTranslateTransformedCoord(&g_pointRegistry.FindPoint(this->point)->position.x);
		TransformVertex(&position.x, NULL);
		this->m_fZ = position.z;
		PopMatrix();
		break;
	}
	case 8:
		DrawPointForAction(this->point);
		break;
	}
}

// Address: 0x0009CC40
// Files by type: 0 the 13 models, 1 the overlay model, 2 the shadow model, 3 the ten part models (cloth), 4 the 329
// animations, 8 four more. The poses are made from animation 0xD8, or 0xDA if the character has none.
void CPlayer::attachCurrentPlayerFiles_MAYBE(UINT charId) {
	UINT i = 0;
	PlayerModel * __ptr32 * file = this->currentPlayerFiles;   // 32-bit pointers on x64
	do {
		*file = (PlayerModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, 0, i);
		i++;
		file++;
	} while (i < 13);
	this->shadowModel = (PlayerModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, 2, 0);
	this->overlayModel_MAYBE = (PlayerModel *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, 1, 0);
	for (UINT part = 0; part < 10; part++) {
		Progress * model = (Progress *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, 3, part);
		if (model != NULL) {
			this->partObjects[part] = new CClothGrid_MAYBE(model);
			if (this->partObjects[part] != NULL) {
				this->partObjects[part]->MakeGrid();
				if (this->parts[part].shown != 0) {
					this->partObjects[part]->gravity = this->parts[part].gravity;
					this->partObjects[part]->velocityScale = this->parts[part].velocityScale;
					this->partObjects[part]->anchorPull = this->parts[part].anchorPull;
					this->partObjects[part]->windStrength = this->parts[part].windStrength;
					this->partObjects[part]->winds[0].x = this->parts[part].firstWindX;
					this->partObjects[part]->winds[0].y = this->parts[part].firstWindY;
					this->partObjects[part]->winds[0].z = this->parts[part].firstWindZ;
					this->partObjects[part]->winds[0].w = 0.0f;
					this->partObjects[part]->winds[1].x = this->parts[part].lastWindX;
					this->partObjects[part]->winds[1].y = this->parts[part].lastWindY;
					this->partObjects[part]->winds[1].z = this->parts[part].lastWindZ;
					this->partObjects[part]->winds[1].w = 0.0f;
					this->partObjects[part]->wobbleStrength = this->parts[part].wobbleStrength;
					model->height = this->parts[part].modelHeight;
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
		*many = (Motion *)FileGet(eFILETYPE_CURRENT_PLAYER, charId, 4, i);
		i++;
		many++;
	} while (i < 0x149);
	i = 0;
	void * __ptr32 * also = this->alsoCurrentPlayerFiles;   // 32-bit pointers on x64
	do {
		*also = FileGet(eFILETYPE_CURRENT_PLAYER, charId, 8, i);
		i++;
		also++;
	} while (i < 4);
	Motion * animation = EntryAnimation(0xD8, 1);
	if (animation == NULL) {
		animation = EntryAnimation(0xDA, 1);
	}
	this->pose = NewAnimation(animation, 1);
	this->currentPose = NewAnimation(animation, 1);
	this->previousPose = NewAnimation(animation, 1);
	this->scratchPoseA = NewAnimation(animation, 1);
	this->scratchPoseB = NewAnimation(animation, 1);
	this->slowSkatePose = NewAnimation(animation, 1);
	this->fastSkatePose = NewAnimation(animation, 1);
	this->scratchPoseC_MAYBE = NewAnimation(animation, 1);
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, animation, 0.0f);
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->previousPose, 0, animation, 0.0f);
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->pose, 0, animation, 0.0f);
	this->scratchPoseD_MAYBE = NewAnimation(animation, 1);
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseD_MAYBE, 0, animation, 0.0f);
}
#undef PART_AT

// Address: 0x0009CF70
void CPlayer::FreePoses() {
	operator_delete_wrapper(this->pose);
	operator_delete_wrapper(this->currentPose);
	operator_delete_wrapper(this->previousPose);
	operator_delete_wrapper(this->scratchPoseA);
	operator_delete_wrapper(this->scratchPoseB);
	operator_delete_wrapper(this->slowSkatePose);
	operator_delete_wrapper(this->fastSkatePose);
	operator_delete_wrapper(this->scratchPoseC_MAYBE);
	operator_delete_wrapper(this->scratchPoseD_MAYBE);
}

// Address: 0x0009CFF0
// Blinks twice every 60 frames: partModels[0] is 2 instead of 1 in frames 0 to 5 and 21 to 25
void CPlayer::Blink() {
	if (this->partModels[0] == 1) {
		UINT phase = this->frameCounter % 0x3C;
		if (phase <= 5) {
			this->partModels[0] = 2;
		}
		if (phase >= 0x15 && phase <= 0x19) {
			this->partModels[0] = 2;
		}
	}
}

// Address: 0x0009D030
void CPlayer::PoseTableAnimation() {
	int animation = GetStateEntry(this->currentAnimation)->firstAnimation;
	float * frame = &this->animationFrame;
	addModOrClamp(EntryAnimation(animation, 0), frame, GetStateEntry(this->currentAnimation)->firstStep * g_playerStep, FALSE);
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(animation, 0), *frame);
	this->poseAnimation = animation;
	this->animationFlags = GetAnimationFlags(animation);
}

// Address: 0x0009D0C0
void CPlayer::PoseSlopeBlend() {
	if (this->mirrored != 0) {
		addModOrClamp(EntryAnimation(0x4C, 0), &this->animationFrame, GetStateEntry(this->currentAnimation)->firstStep * g_playerStep, FALSE);
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x4C, 0), this->animationFrame);
		this->poseAnimation = 0x4C;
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
	addModOrClamp(EntryAnimation(0xE, 0), &this->animationFrame, GetStateEntry(this->currentAnimation)->firstStep * g_playerStep, FALSE);
	PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0xE, 0), this->animationFrame, EntryAnimation(0xF, 0), this->animationFrame, this->slopeBlend);
	this->poseAnimation = 0xE;
	this->animationFlags = 0;
}

// Address: 0x0009D260
void CPlayer::PoseSkating() {
	if (this->mirrored != 0) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->slowSkatePose, 0, EntryAnimation(0x49, 0), this->animationFrame);
		this->animationFlags = 0;
		this->poseAnimation = 0x49;
		return;
	}
	if (this->speedForwards < 0.46296296f) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimation(4, 0), this->animationFrame);
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimation(6, 0), this->animationFrame);
	} else if (this->speedForwards < 0.9259259f) {
		float blend = (this->speedForwards - 0.46296296f) * 2.16f;
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimation(4, 0), this->animationFrame, EntryAnimation(5, 0), this->animationFrame, blend);
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimation(6, 0), this->animationFrame, EntryAnimation(7, 0), this->animationFrame, blend);
	} else {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimation(5, 0), this->animationFrame);
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimation(7, 0), this->animationFrame);
	}
	this->poseAnimation = 3;
	int lower;
	int upper;
	float blend;
	if (this->speedForwards < 0.23148148f) {
		lower = 0;
		upper = 0;
		this->poseAnimation = 0;
		blend = 0.0f;
	} else if (this->speedForwards < 0.46296296f) {
		blend = (this->speedForwards - 0.23148148f) * 4.32f;
		lower = 0;
		upper = 1;
		this->poseAnimation = 0;
	} else if (this->speedForwards < 0.9259259f) {
		blend = (this->speedForwards - 0.46296296f) * 2.16f;
		lower = 1;
		upper = 2;
	} else if (this->speedForwards < 1.1574074f) {
		blend = (this->speedForwards - 0.9259259f) * 4.32f;
		lower = 2;
		upper = 3;
	} else {
		lower = 3;
		upper = 3;
		blend = 0.0f;
	}
	PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->slowSkatePose, 0, EntryAnimation(lower, 0), this->animationFrame, EntryAnimation(upper, 0), this->animationFrame, blend);
	if (this->boostPoseWeight > 0.0f) {
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->slowSkatePose, 0, this->slowSkatePose, 0.0f, EntryAnimation(8, 0), this->animationFrame, this->boostPoseWeight);
		this->poseAnimation = 8;
	}
	if (this->stickLean >= 0.0f) {
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->slowSkatePose, 0, this->slowSkatePose, 0.0f, this->scratchPoseA, 0.0f, this->stickLean);
	} else if (this->stickLean < 0.0f) {
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->slowSkatePose, 0, this->slowSkatePose, 0.0f, this->scratchPoseB, 0.0f, -this->stickLean);
	}
	this->animationFlags = 0;
}

// Address: 0x0009D5E0
void CPlayer::PoseSkatingFast() {
	if (this->mirrored != 0) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->fastSkatePose, 0, EntryAnimation(0x49, 0), this->animationFrame);
	} else {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimation(5, 0), this->animationFrame);
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimation(7, 0), this->animationFrame);
		int lower;
		int upper;
		float blend;
		if (this->speedForwards < 0.46296296f) {
			lower = 2;
			upper = 2;
			blend = 0.0f;
		} else if (this->speedForwards < 1.1574074f) {
			blend = (this->speedForwards - 0.46296296f) * 1.44f;
			lower = 2;
			upper = 3;
		} else {
			lower = 3;
			upper = 3;
			blend = 0.0f;
		}
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->fastSkatePose, 0, EntryAnimation(lower, 0), this->animationFrame, EntryAnimation(upper, 0), this->animationFrame, blend);
		if (this->boostPoseWeight > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->fastSkatePose, 0, this->fastSkatePose, 0.0f, EntryAnimation(8, 0), this->animationFrame, this->boostPoseWeight);
		}
		if (this->stickLean >= 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->fastSkatePose, 0, this->fastSkatePose, 0.0f, this->scratchPoseA, 0.0f, this->stickLean);
		} else if (this->stickLean < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->fastSkatePose, 0, this->fastSkatePose, 0.0f, this->scratchPoseB, 0.0f, -this->stickLean);
		}
	}
	this->animationFlags = 0;
}

// Address: 0x0009D7E0
void CPlayer::PoseFirstFrame() {
	if (this->mirrored != 0) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x4D, 0), 0.0f);
		this->poseAnimation = 0x4D;
		this->animationFlags = 0;
		return;
	}
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x12, 0), 0.0f);
	this->poseAnimation = 0x12;
	this->animationFlags = 0;
}

// Address: 0x0009D870
void CPlayer::PoseBySlope() {
	if (this->mirrored != 0) {
		if (this->slopeAngle < 0) {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x70, 0), this->contactRatio);
			this->animationFlags = 0;
			this->poseAnimation = 0x70;
			return;
		}
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x6F, 0), this->contactRatio);
		this->animationFlags = 0;
		this->poseAnimation = 0x6F;
		return;
	}
	if (this->slopeAngle < 0) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x41, 0), this->contactRatio);
		this->animationFlags = 0;
		this->poseAnimation = 0x41;
		return;
	}
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x40, 0), this->contactRatio);
	this->animationFlags = 0;
	this->poseAnimation = 0x40;
}

// Address: 0x0009D990
void CPlayer::PoseTurnBlend() {
	int turn = ABS(AngleDiff(this->angleY, this->downHeading));
	float rate;
	if (this->speedForwards < 0.23148148f) {
		rate = 0.5f;
	} else {
		rate = this->speedForwards * 2.16f;
	}
	if (turn < 0x4000) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0, 0), this->animationFrame);
		this->poseAnimation = 0;
	} else if (turn < 0x6AAA) {
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0, 0), this->animationFrame, EntryAnimation(0x78, 0), this->animationFrame, (float)(turn - 0x4000) * 9.155832e-05f);
		this->poseAnimation = turn < 0x5555 ? 0 : 0x78;
	} else {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x78, 0), this->animationFrame);
		this->poseAnimation = 0x78;
	}
	addModOrClamp(EntryAnimation(0, 0), &this->animationFrame, rate * g_playerStep, FALSE);
	this->animationFlags = 0;
}

// Address: 0x0009DB30
void CPlayer::PoseHandplantHold() {
	float rate;
	if (this->speedForwards < 0.23148148f) {
		rate = 0.5f;
	} else {
		rate = this->speedForwards * 2.16f;
	}
	PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(0x79, 0), this->animationFrame);
	addModOrClamp(EntryAnimation(0x79, 0), &this->animationFrame, rate * g_playerStep, FALSE);
	this->poseAnimation = 0x79;
	this->animationFlags = 0;
}

// Address: 0x0009DBD0
void CPlayer::PlayOneShotAnimation() {
	if (this->eventPose != 0) {
		float * frame = &this->eventFrame;
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, this->eventPose, *frame);
		if (addModOrClamp(this->eventPose, frame, 0.5f * g_playerStep, TRUE) == 0) {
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
void CPlayer::AnimateMovement() {
	int anim = STATE_ENTRY(this)->firstAnimation;
	int next = STATE_ENTRY(this)->followAnimation;
	switch (this->blendPhase) {
	case 2: {
		float * frame = &this->animationFrame;
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(next, 0), *frame);
		if (IsAnimationOnce(next) == 0) {
			addModOrClamp(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, FALSE);
		} else {
			this->animationDone = addModOrClamp(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, TRUE);
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		return;
	}
	case 1: {
		__declspec(align(16)) D3DVECTOR4 point;
		float blend;
		switch (STATE_ENTRY(this)->followBlendKind) {
		case 0:
		case 1:
			blend = this->blendProgress;
			break;
		case 2:
			this->blendCurve->GetPoint(&point, this->blendProgress);
			blend = point.y;
			break;
		}
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(anim, 0), this->blendFromFrame, EntryAnimation(next, 0), 0.0f, blend);
		this->animationFlags = GetAnimationFlags(anim);
		this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep + this->blendProgress;
		if (this->blendProgress >= 1.0f) {
			this->blendPhase = 2;
			this->blendProgress = 1.0f;
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		return;
	}
	case 0: {
		float * frame = &this->animationFrame;
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(anim, 0), *frame);
		this->animationProgress = *frame / (float)EntryAnimation(anim, 0)->frames;
		if (IsAnimationOnce(anim) == 0) {
			addModOrClamp(EntryAnimation(anim, 0), frame, STATE_ENTRY(this)->firstStep * g_playerStep, FALSE);
		} else if (addModOrClamp(EntryAnimation(anim, 0), frame, STATE_ENTRY(this)->firstStep * g_playerStep, TRUE)) {
			if (next >= 0) {
				this->blendFromFrame = *frame;
				this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep;
				this->blendPhase = 1;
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
// AnimateMovement with the player's lean blended into each pose by EntryAnimationVariant (1 right, 2 left)
void CPlayer::AnimateMovementLean() {
	int anim = STATE_ENTRY(this)->firstAnimation;
	int next = STATE_ENTRY(this)->followAnimation;
	switch (this->blendPhase) {
	case 0:
		if (this->steerFactor > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(anim, 0), this->animationFrame, EntryAnimationVariant(anim, 1), this->animationFrame, this->steerFactor);
		} else if (this->steerFactor < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(anim, 0), this->animationFrame, EntryAnimationVariant(anim, 2), this->animationFrame, -this->steerFactor);
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(anim, 0), this->animationFrame);
		}
		this->animationProgress = this->animationFrame / (float)EntryAnimation(anim, 0)->frames;
		if (IsAnimationOnce(anim) == 0) {
			addModOrClamp(EntryAnimation(anim, 0), &this->animationFrame, STATE_ENTRY(this)->firstStep * g_playerStep, FALSE);
		} else if (addModOrClamp(EntryAnimation(anim, 0), &this->animationFrame, STATE_ENTRY(this)->firstStep * g_playerStep, TRUE)) {
			if (next >= 0) {
				this->blendFromFrame = this->animationFrame;
				this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep;
				this->blendPhase = 1;
				this->animationFrame = 0.0f;
			} else {
				this->animationDone = 1;
			}
		}
		this->poseAnimation = anim;
		this->animationFlags = GetAnimationFlags(anim);
		break;
	case 1: {
		__declspec(align(16)) D3DVECTOR4 point;
		float blend;
		switch (STATE_ENTRY(this)->followBlendKind) {
		case 0:
		case 1:
			blend = this->blendProgress;
			break;
		case 2:
			this->blendCurve->GetPoint(&point, this->blendProgress);
			blend = point.y;
			break;
		}
		if (this->steerFactor > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimationVariant(anim, 0), this->blendFromFrame, EntryAnimationVariant(anim, 1), this->blendFromFrame, this->steerFactor);
		} else if (this->steerFactor < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimationVariant(anim, 0), this->blendFromFrame, EntryAnimationVariant(anim, 2), this->blendFromFrame, -this->steerFactor);
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimationVariant(anim, 0), this->blendFromFrame);
		}
		if (this->steerFactor > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 1), 0.0f, this->steerFactor);
		} else if (this->steerFactor < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 2), 0.0f, -this->steerFactor);
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f);
		}
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, this->scratchPoseA, 0.0f, this->scratchPoseB, 0.0f, blend);
		this->animationFlags = GetAnimationFlags(anim);
		this->blendProgress = STATE_ENTRY(this)->followBlendStep * g_playerStep + this->blendProgress;
		if (this->blendProgress >= 1.0f) {
			this->blendPhase = 2;
			this->blendProgress = 1.0f;
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		break;
	}
	case 2:
		if (this->steerFactor > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), this->animationFrame, EntryAnimationVariant(next, 1), this->animationFrame, this->steerFactor);
		} else if (this->steerFactor < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), this->animationFrame, EntryAnimationVariant(next, 2), this->animationFrame, -this->steerFactor);
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimation(next, 0), this->animationFrame);
		}
		if (IsAnimationOnce(next) == 0) {
			addModOrClamp(EntryAnimation(next, 0), &this->animationFrame, STATE_ENTRY(this)->followStep * g_playerStep, FALSE);
		} else {
			this->animationDone = addModOrClamp(EntryAnimation(next, 0), &this->animationFrame, STATE_ENTRY(this)->followStep * g_playerStep, TRUE);
		}
		this->poseAnimation = next;
		this->animationFlags = GetAnimationFlags(next);
		break;
	}
	float target = this->SteerFactor();
	if (target > this->steerFactor) {
		this->steerFactor = this->steerFactor + 0.05f * g_playerStep;
		if (this->steerFactor > target) {
			this->steerFactor = target;
		}
	} else if (target < this->steerFactor) {
		this->steerFactor = this->steerFactor - 0.05f * g_playerStep;
		if (this->steerFactor < target) {
			this->steerFactor = target;
		}
	}
}

// Address: 0x0009E5A0
// AnimateMovement with skateLean and two phases: 0 blends from the first animation to the following one as it plays,
// 1 plays the following one
void CPlayer::AnimateMovementNoLoop() {
	int anim = STATE_ENTRY(this)->firstAnimation;
	int next = STATE_ENTRY(this)->followAnimation;
	switch (this->blendPhase) {
	case 0: {
		float * frame = &this->animationFrame;
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, EntryAnimation(anim, 0), *frame);
		if (this->skateLean > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 1), 0.0f, this->skateLean);
		} else if (this->skateLean < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f, EntryAnimationVariant(next, 2), 0.0f, -this->skateLean);
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseB, 0, EntryAnimationVariant(next, 0), 0.0f);
		}
		float ratio = *frame / (float)EntryAnimation(anim, 0)->frames;
		this->animationProgress = ratio;
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, this->scratchPoseA, 0.0f, this->scratchPoseB, 0.0f, ratio);
		if (addModOrClamp(EntryAnimation(anim, 0), frame, STATE_ENTRY(this)->firstStep * g_playerStep, TRUE)) {
			if (next >= 0) {
				this->blendPhase = 1;
				*frame = 0.0f;
			} else {
				this->animationDone = 1;
			}
		}
		this->poseAnimation = anim;
		this->animationFlags = GetAnimationFlags(anim);
		return;
	}
	case 1: {
		float * frame = &this->animationFrame;
		if (this->skateLean > 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), *frame, EntryAnimationVariant(next, 1), *frame, this->skateLean);
		} else if (this->skateLean < 0.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), *frame, EntryAnimationVariant(next, 2), *frame, -this->skateLean);
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, EntryAnimationVariant(next, 0), *frame);
		}
		if (IsAnimationOnce(next) == 0) {
			addModOrClamp(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, FALSE);
			this->poseAnimation = next;
			this->animationFlags = GetAnimationFlags(next);
			return;
		}
		this->animationDone = addModOrClamp(EntryAnimation(next, 0), frame, STATE_ENTRY(this)->followStep * g_playerStep, TRUE);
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

// Settings of the player's trail (GST_GIZA_*, eGRAPHICSSETTINGTYPE)
#define GIZA(x) g_graphicsSettings.getGraphicsSetting((eGRAPHICSSETTINGTYPE)(x))

// Address: 0x0009E910
// In order:
//
// - On a new requestedAnimation, turns the player (the root bone's angle moves into angleY, the speeds flip), mirrors
//   the state and starts the blend.
// - Runs the state's update by its poseKind (3 and 4 are skating). Kinds 3, 4, 9, 10 and 13 start TrickSound when the
//   frame tables at 0x0020E740-0x0020E7CB rise from 0 to 1.
// - Blends the state's animation with the previous pose, then adds the layers with weights that rise and fall.
// - Applies the flags and the three model values (1, 5 and 9 mean none).
// - Moves the angles to their targets, then updates the sounds, attachPointsWorld, the trail and the cloth.
void CPlayer::UpdatePose() {
	float oldFrame = this->animationFrame;
	this->animationFlags = 0;
	if (this->requestedAnimation != this->currentAnimation) {
		PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->previousPose, 0, this->pose, 0.0f);
		BOOL keepFrame = (STATE_AT(this, this->currentAnimation)->flags & 1) && this->requestedAnimation == 0x11;
		if ((STATE_AT(this, this->currentAnimation)->flags & 2) && !keepFrame && STATE_AT(this, this->requestedAnimation)->poseKind != 8) {
			if (this->mirrored != 0) {
				short * bone = (short *)this->previousPose->keys->arrays.rotation;
				if (bone != 0) {
					UINT angle = bone[1] + 0x8000 + this->angleY;
					this->angleY = angle;
					this->someAngleXZ = angle;
					bone[1] = (short)0x8000;
				}
			} else {
				short * bone = (short *)this->previousPose->keys->arrays.rotation;
				if (bone != 0) {
					UINT angle = bone[1] + this->angleY;
					this->angleY = angle;
					this->someAngleXZ = angle;
					bone[1] = 0;
				}
			}
		}
		if (STATE_AT(this, this->requestedAnimation)->flags & 0x40) {
			short * bone = (short *)this->previousPose->keys->arrays.rotation;
			if (bone != 0) {
				UINT angle = bone[1] + this->angleY;
				this->angleY = angle;
				this->someAngleXZ = angle;
				bone[1] = 0;
			}
			this->speedForwards = this->speedForwards * -1.0f;
			this->deceleration = this->deceleration * -1.0f;
		}
		// the first blend step is this tick's share too
		this->blendWeight = STATE_AT(this, this->requestedAnimation)->blendStep * g_playerStep;
		int previous = this->currentAnimation;
		if ((this->currentAnimation == 6 && this->requestedAnimation == 7) || (this->currentAnimation == 7 && this->requestedAnimation == 6)) {
			this->blendWeight = 1.0f;
		} else {
			if (!keepFrame) {
				this->animationFrame = 0.0f;
			}
			if (this->requestedAnimation == 7) {
				this->fastSkateBlend = 1.0f;
			}
			if (this->requestedAnimation == 6) {
				this->fastSkateBlend = 0.0f;
			}
		}
		this->blendPhase = 0;
		if (this->requestedAnimation == 4) {
			int speed = ABS(this->slopeAngle);
			if (speed < 0x18E3) {
				this->slopeBlend = (float)speed * 0.00015696124f;
			} else {
				this->slopeBlend = 1.0f;
			}
		}
		if (this->requestedAnimation != 0x13) {
			if (STATE_AT(this, previous)->flags & 8) {
				this->mirrored = 1;
			} else if (STATE_AT(this, this->currentAnimation)->flags & 0x20) {
				this->mirrored = 0;
			}
			if (STATE_AT(this, this->requestedAnimation)->flags & 4) {
				this->mirrored = 1;
			} else if (STATE_AT(this, this->requestedAnimation)->flags & 0x10) {
				this->mirrored = 0;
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
	case 0:
		this->PoseTableAnimation();
		break;
	case 1:
		this->PoseSlopeBlend();
		break;
	case 3:
	case 4:
		if (((this->dashTimer > 0 || this->boostTimer > 0) && this->ramTimer == 0 && this->tiredTimer == 0)) {
			this->boostPoseWeight = this->boostPoseWeight + 0.083333336f * g_playerStep;
			if (this->boostPoseWeight > 1.0f) {
				this->boostPoseWeight = 1.0f;
			}
		} else {
			this->boostPoseWeight = this->boostPoseWeight - 0.083333336f * g_playerStep;
			if (this->boostPoseWeight < 0.0f) {
				this->boostPoseWeight = 0.0f;
			}
		}
		this->PoseSkating();
		this->PoseSkatingFast();
		PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->currentPose, 0, this->slowSkatePose, 0.0f, this->fastSkatePose, 0.0f, this->fastSkateBlend);
		if (this->boostPoseWeight > 0.0f && this->mirrored == 0) {
			this->animationFlags = this->animationFlags | 0x4000;
		}
		if (this->speedForwards < 0.9259259f) {
			this->fastSkateBlend = this->fastSkateBlend - 0.083333336f * g_playerStep;
			if (this->fastSkateBlend < 0.0f) {
				this->fastSkateBlend = 0.0f;
			}
			PlayerStateEntry * entry = STATE_AT(this, this->currentAnimation);
			blend = ((this->animationSpeed * 1.0f) * entry->firstStep);
		} else {
			this->fastSkateBlend = this->fastSkateBlend + 0.083333336f * g_playerStep;
			if (this->fastSkateBlend > 1.0f) {
				this->fastSkateBlend = 1.0f;
			}
			if (ABS(this->stickLean) < 0.1f) {
				PlayerStateEntry * entry = STATE_AT(this, this->currentAnimation);
				blend = ((this->animationSpeed * 1.0f) * entry->firstStep);
			} else {
				float lean = ABS(this->stickLean);
				blend = ((lean + 1.0f) * STATE_AT(this, this->currentAnimation)->firstStep);
			}
		}
		if (this->boostTimer > 0) {
			blend = 0.8f;
		} else if (this->dashTimer > 0) {
			blend = 0.65f;
		} else if (this->CountSetEntries() != 0 || blend > 1.0f) {
			blend = 1.0f;
		}
		keyA = g_skateSoundFramesA_MAYBE[(int)this->animationFrame];
		keyB = g_skateSoundFramesB_MAYBE[(int)this->animationFrame];
		addModOrClamp(EntryAnimation(0, 0), &this->animationFrame, blend * g_playerStep, FALSE);
		goto checkKeys;
	case 2:
		this->PoseFirstFrame();
		break;
	case 5:
		this->PoseBySlope();
		break;
	case 9:
		keyA = g_turnSoundFramesA_MAYBE[(int)this->animationFrame];
		keyB = g_turnSoundFramesB_MAYBE[(int)this->animationFrame];
		this->PoseTurnBlend();
		{
			int frame = (int)this->animationFrame;
			BYTE nextB = g_turnSoundFramesB_MAYBE[frame];
			if ((keyA == 0 && g_turnSoundFramesA_MAYBE[frame] == 1) || (keyB == 0 && nextB == 1)) {
				this->TrickSound(1);
			}
		}
		break;
	case 10:
		keyA = g_handplantSoundFrames_MAYBE[(int)this->animationFrame];
		this->PoseHandplantHold();
		if (keyA == 0 && g_handplantSoundFrames_MAYBE[(int)this->animationFrame] == 1) {
			this->TrickSound(1);
		}
		break;
	case 11:
		this->PlayOneShotAnimation();
		break;
	case 6:
		this->AnimateMovement();
		break;
	case 7:
		this->AnimateMovementLean();
		break;
	case 12:
		this->AnimateMovementNoLoop();
		break;
	case 13:
		keyA = g_skateSoundFramesA_MAYBE[(int)this->animationFrame];
		keyB = g_skateSoundFramesB_MAYBE[(int)this->animationFrame];
		this->AnimateMovement();
	checkKeys:
		{
			int frame = (int)this->animationFrame;
			BYTE nextB = g_skateSoundFramesB_MAYBE[frame];
			if ((keyA == 0 && g_skateSoundFramesA_MAYBE[frame] == 1) || (keyB == 0 && nextB == 1)) {
				this->TrickSound(0);
			}
		}
		break;
	}

	if (this->currentAnimation == 0xC3) {
		if (this->transitionWeight < 1.0f) {
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->previousPose, 0.0f, this->currentPose, 0.0f, this->transitionWeight);
			this->transitionWeight = g_playerStep / (this->transitionSeconds * 60.0f) + this->transitionWeight;
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->currentPose, 0.0f);
		}
	} else {
		if (this->blendWeight < 1.0f) {
			__declspec(align(16)) D3DVECTOR4 point;
			float weight;
			switch (STATE_AT(this, this->currentAnimation)->blendKind) {
			case 0:
			case 1:
				weight = this->blendWeight;
				break;
			case 2:
				this->blendCurve->GetPoint(&point, this->blendWeight);
				weight = point.y;
				break;
			}
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->previousPose, 0.0f, this->currentPose, 0.0f, weight);
			this->blendWeight = STATE_AT(this, this->currentAnimation)->blendStep * g_playerStep + this->blendWeight;
		} else {
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->currentPose, 0.0f);
		}
	}

	int animation = this->poseAnimation;
	if (animation >= 0) {
		AnimationPartRecord * frameFlags = &this->animationParts[animation];
		this->partModels[0] = frameFlags->models[0];
		this->partModels[1] = frameFlags->models[1];
		this->partModels[2] = frameFlags->models[2];
		this->animationFlags = this->animationFlags | frameFlags->flags;
	} else {
		this->partModels[0] = 1;
		this->partModels[1] = 5;
		this->partModels[2] = 9;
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
				this->animationFlags = this->animationFlags | list->flags[frame * 4 + 3];
			}
		}
	}
	if (this->movementState == 0x19) {
		DWORD value = g_lpActMan->GetGlobal((eGLOBAL)0x193);
		if (value != 0xFFFFFFFF) {
			this->partModels[0] = g_partModel0Variants_MAYBE[value];
		}
		value = g_lpActMan->GetGlobal((eGLOBAL)0x194);
		if (value != 0xFFFFFFFF) {
			this->partModels[1] = g_partModel1Variants_MAYBE[value];
		}
		value = g_lpActMan->GetGlobal((eGLOBAL)0x195);
		if (value != 0xFFFFFFFF) {
			this->partModels[2] = g_partModel2Variants_MAYBE[value];
		}
	}

	// Layers of other animations, each with a weight that rises while it plays and falls after
	if (this->layersDisabled == 0) {
		int modelA = 1;
		int modelB = 5;
		int modelC = 9;
		UINT flags = 0;
		if (this->actionFramesLeft > 0) {
			this->actionWeight = this->actionWeight + 1.0f * g_playerStep;
			if (this->actionWeight > 1.0f) {
				this->actionWeight = 1.0f;
			}
			if (g_playerFrame) {
				this->actionFramesLeft = this->actionFramesLeft - 1;
			}
		} else if (this->actionWeight > 0.0f) {
			this->actionWeight = this->actionWeight - 1.0f * g_playerStep;
			if (this->actionWeight < 0.0f) {
				this->actionWeight = 0.0f;
			}
		}
		if (this->actionWeight > 0.0f) {
			AnimationPartRecord * frameFlags = &this->animationParts[this->actionAnimation];
			if (frameFlags->models[0] != 1) {
				modelA = frameFlags->models[0];
			}
			if (frameFlags->models[1] != 5) {
				modelB = frameFlags->models[1];
			}
			if (frameFlags->models[2] != 9) {
				modelC = frameFlags->models[2];
			}
			flags = frameFlags->flags;
			if (IsAnimationOnce(this->actionAnimation) == 0) {
				addModOrClamp(EntryAnimation(this->actionAnimation, 0), &this->actionFrame, 0.5f * g_playerStep, FALSE);
			} else {
				addModOrClamp(EntryAnimation(this->actionAnimation, 0), &this->actionFrame, 0.5f * g_playerStep, TRUE);
			}
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTree(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(this->actionAnimation, 0), this->actionFrame);
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->actionWeight);
		}
		if (this->sprayPlaying != 0 || this->sprayWeight > 0.0f) {
			if (this->sprayPlaying != 0) {
				AnimationPartRecord * frameFlags = &this->animationParts[this->sprayAnimation];
				if (frameFlags->models[0] != 1) {
					modelA = frameFlags->models[0];
				}
				if (frameFlags->models[1] != 5) {
					modelB = frameFlags->models[1];
				}
				if (frameFlags->models[2] != 9) {
					modelC = frameFlags->models[2];
				}
				flags = flags | frameFlags->flags;
				if (this->sprayingBigTag_MAYBE != 0) {
					this->animationFlags = this->animationFlags | 0x40;
				} else {
					this->animationFlags = this->animationFlags | 0x20;
				}
				this->sprayWeight = this->sprayWeight + 0.083333336f * g_playerStep;
				if (this->sprayWeight > 1.0f) {
					this->sprayWeight = 1.0f;
				}
				if (addModOrClamp(EntryAnimation(this->sprayAnimation, 0), &this->sprayFrame, 0.5f * g_playerStep, TRUE)) {
					this->sprayingBigTag_MAYBE = 0;
					this->sprayPlaying = 0;
					this->tagOutline = 0;
				}
			} else {
				this->sprayWeight = this->sprayWeight - 0.083333336f * g_playerStep;
				if (this->sprayWeight < 0.0f) {
					this->sprayWeight = 0.0f;
				}
			}
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTree(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(this->sprayAnimation, 0), this->sprayFrame);
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->sprayWeight);
		}
		if (this->layerFramesLeft > 0) {
			this->layerWeight = this->layerWeight + 0.083333336f * g_playerStep;
			if (this->layerWeight > 1.0f) {
				this->layerWeight = 1.0f;
			}
			if (g_playerFrame) {
				this->layerFramesLeft = this->layerFramesLeft - 1;
			}
		} else if (this->layerWeight > 0.0f) {
			this->layerWeight = this->layerWeight - 0.083333336f * g_playerStep;
			if (this->layerWeight < 0.0f) {
				this->layerWeight = 0.0f;
			}
		}
		if (this->layerWeight > 0.0f) {
			AnimationPartRecord * frameFlags = &this->animationParts[this->layerAnimation];
			if (frameFlags->models[0] != 1) {
				modelA = frameFlags->models[0];
			}
			if (frameFlags->models[1] != 5) {
				modelB = frameFlags->models[1];
			}
			if (frameFlags->models[2] != 9) {
				modelC = frameFlags->models[2];
			}
			flags = flags | frameFlags->flags;
			if (IsAnimationOnce(this->layerAnimation) == 0) {
				addModOrClamp(EntryAnimation(this->layerAnimation, 0), &this->layerFrame, 0.5f * g_playerStep, FALSE);
			} else {
				addModOrClamp(EntryAnimation(this->layerAnimation, 0), &this->layerFrame, 0.5f * g_playerStep, TRUE);
			}
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTree(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(this->layerAnimation, 0), this->layerFrame);
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->layerWeight);
		}
		if (this->CountSetEntries() != 0) {
			this->holdLayerWeight = this->holdLayerWeight + 0.083333336f * g_playerStep;
			if (this->holdLayerWeight > 1.0f) {
				this->holdLayerWeight = 1.0f;
			}
		} else {
			this->holdLayerWeight = this->holdLayerWeight - 0.083333336f * g_playerStep;
			if (this->holdLayerWeight < 0.0f) {
				this->holdLayerWeight = 0.0f;
			}
		}
		if (this->holdLayerWeight > 0.0f) {
			if (this->animationParts[0xEF].models[0] != 1) {
				modelA = this->animationParts[0xEF].models[0];
			}
			if (this->animationParts[0xEF].models[1] != 5) {
				modelB = this->animationParts[0xEF].models[1];
			}
			if (this->animationParts[0xEF].models[2] != 9) {
				modelC = this->animationParts[0xEF].models[2];
			}
			flags = flags | this->animationParts[0xEF].flags;
			addModOrClamp(EntryAnimation(0xEF, 0), &this->holdLayerFrame, 0.5f * g_playerStep, FALSE);
			PoseTreeAtTime(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->pose, 0.0f);
			PoseTree(this->currentPlayerFiles[0]->meshes, this->scratchPoseA, 0, this->scratchPoseA, 0, EntryAnimation(0xEF, 0), this->holdLayerFrame);
			PoseTreeBlend(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->pose, 0.0f, this->scratchPoseA, 0.0f, this->holdLayerWeight);
		}
		if (this->carryAnimation > 0) {
			switch (this->currentAnimation) {
			case 0xB9:
			case 0xBA:
			case 0xC4:
			case 0xC5:
			case 0xC6:
				break;
			default: {
				AnimationPartRecord * frameFlags = &this->animationParts[this->carryAnimation];
				if (frameFlags->models[0] != 1) {
					modelA = frameFlags->models[0];
				}
				if (frameFlags->models[1] != 5) {
					modelB = frameFlags->models[1];
				}
				if (frameFlags->models[2] != 9) {
					modelC = frameFlags->models[2];
				}
				flags = flags | frameFlags->flags;
				if (IsAnimationOnce(this->carryAnimation) == 0) {
					addModOrClamp(EntryAnimation(this->carryAnimation, 0), (float *)&this->carryFrame, 0.5f * g_playerStep, FALSE);
				} else if (addModOrClamp(EntryAnimation(this->carryAnimation, 0), (float *)&this->carryFrame, 0.5f * g_playerStep, TRUE)) {
					this->carryAnimation = 0x10F;
					this->carryFrame = 0;
				}
				PoseTree(this->currentPlayerFiles[0]->meshes, this->pose, 0, this->pose, 0, EntryAnimation(this->carryAnimation, 0), *(float *)&this->carryFrame);
				break;
			}
			}
		}
		if (modelA != 1) {
			this->partModels[0] = modelA;
		}
		if (modelB != 5) {
			this->partModels[1] = modelB;
		}
		if (modelC != 9) {
			this->partModels[2] = modelC;
		}
		this->animationFlags = this->animationFlags | flags;
	}

	// The angles follow their targets
	this->someAngleYZ = TurnAngle(this->someAngleYZ, this->angleX, PlayerShare(&PlayerTickOf(this)->shareRestX, ABS(AngleDiff(this->someAngleYZ, this->angleX)), 5));
	this->someAngleXZ = TurnAngle(this->someAngleXZ, this->angleY, PlayerWhole(&PlayerTickOf(this)->leanRest, 0x71C));
	this->someAngleXY = TurnAngle(this->someAngleXY, this->angleZ, PlayerShare(&PlayerTickOf(this)->shareRestZ, ABS(AngleDiff(this->someAngleXY, this->angleZ)), 5));

	// The sounds of the movement flags
	if (this->animationFlags & 3) {
		UINT id = (UINT)this->railFlags >> 16;
		if (this->moveLoopSound < 0) {
			this->moveLoopSound = this->PlayMoveLoop(id);
			this->moveLoopKind = id;
		} else if (this->moveLoopKind != id) {
			StopSound(this->moveLoopSound);
			this->moveLoopSound = this->PlayMoveLoop(id);
			this->moveLoopKind = id;
		} else if (IsSoundPlaying(this->moveLoopSound) != 0) {
			SetSoundPosition3D(this->moveLoopSound, &this->position);
		} else {
			this->moveLoopSound = this->PlayMoveLoop(this->moveLoopKind);
		}
	} else if (this->moveLoopSound >= 0) {
		StopSound(this->moveLoopSound);
		this->moveLoopSound = -1;
	}
	this->FollowLoopSound();
	FollowPlayerSounds(this);   // the player's other sounds follow too
	if ((this->animationFlags & 0x80) && this->stamina < this->stats->tiredStamina) {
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
	if ((this->animationFlags & 0x100) && oldFrame < this->stats->voiceSeconds_MAYBE * 30.0f && this->stats->voiceSeconds_MAYBE * 30.0f <= this->animationFrame) {
		this->PlayAnimationVoice();
	}
	if (this->animationLocked != 0 && this->animationDone != 0) {
		this->animationLocked = 0;
	}

	// Draw the pose once to place the bones, then take the player's points from them
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateX(this->someAngleYZ);
	RotateZ(this->someAngleXY);
	RotateY(this->someAngleXZ + 0x8000);
	this->currentPlayerFiles[0]->Animate(this->pose, 0.0f);
	PopMatrix();
	UINT point = 0;
	do {
		PushIdentityMatrix();
		UINT offset = point * 16;
		this->currentPlayerFiles[0]->LoadMeshMatrix(*(UINT *)((BYTE *)this->attachPoints + offset + 0xC));
		TransformVertex((float *)&this->attachPointsWorld[point], (float *)((BYTE *)this->attachPoints + point * 16));
		if (point == 0xB) {
			float up[3];
			up[0] = 0.0f;
			up[1] = 1.0f;
			up[2] = 0.0f;
			TransformNormal(&this->upDirection.x, up);
		}
		PopMatrix();
		point++;
	} while (point < 0x15);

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
	case 0:
		giza = 0.0f;
		shrink = GIZA(0x28);
		break;
	case 1:
		if (this->speedForwards < this->stats->move[0].trickJumpThresh) {
			giza = 0.0f;
		} else {
			giza = GIZA(0x2A) * this->moveLength * this->moveLength;
		}
		shrink = GIZA(0x2C);
		growth = GIZA(0x2B);
		break;
	case 2:
		if (this->speedForwards < this->stats->move[0].trickJumpThresh) {
			giza = 0.0f;
		} else {
			giza = GIZA(0x2E) * this->moveLength * this->moveLength;
		}
		shrink = GIZA(0x30);
		growth = GIZA(0x2F);
		break;
	case 3:
		giza = GIZA(0x32) * this->moveLength * this->moveLength;
		shrink = GIZA(0x34);
		growth = GIZA(0x33);
		break;
	case 4:
		giza = GIZA(0x36) * this->moveLength * this->moveLength;
		shrink = GIZA(0x38);
		growth = GIZA(0x37);
		break;
	}
	if (this->streakIntensity_MAYBE > giza) {
		this->streakIntensity_MAYBE = this->streakIntensity_MAYBE - shrink * g_playerStep;
		if (this->streakIntensity_MAYBE < giza) {
			this->streakIntensity_MAYBE = giza;
		}
	}
	if (this->streakIntensity_MAYBE < giza) {
		this->streakIntensity_MAYBE = growth * g_playerStep + this->streakIntensity_MAYBE;
		if (this->streakIntensity_MAYBE > giza) {
			this->streakIntensity_MAYBE = giza;
		}
	}

	// Cloth parts: eight points and the part's node, then a step by the tick's share of a frame
	PushMatrix();
	for (UINT part = 0; part < 10; part++) {
		if (this->partObjects[part] != 0 && this->parts[part].shown != 0) {
			for (UINT bone = 0; bone < 8; bone++) {
				if (this->parts[part].bones[bone].enabled != 0) {
					float vertex[4];
					this->currentPlayerFiles[this->modelIndex]->LoadMeshMatrix(this->parts[part].bones[bone].node);
					TransformVertex(vertex, this->parts[part].bones[bone].position);
					vertex[3] = this->parts[part].bones[bone].radius_MAYBE;
					this->partObjects[part]->AddVector(vertex);
				}
			}
			this->currentPlayerFiles[this->modelIndex]->LoadMeshMatrix(this->parts[part].node);
			if (g_playerStep == 1.0f) {
				this->partObjects[part]->StepNodes();
			} else {
				StepClothTick(this->partObjects[part]);
			}
		}
	}
	PopMatrix();

	// The tag outline, light and wetness values for the model
	this->backTagTeam_MAYBE = 1.75f;
	this->modelShaderD_MAYBE = 1.75f;
	this->backTagFade_MAYBE = 0.0f;
	this->modelShaderB_MAYBE = 0.0f;
	if (this->hasBackTag != 0) {
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->backTagId);
		if (tag != 0) {
			this->backTagFade_MAYBE = 1.0f - tag->stamina / tag->maxStamina;
			this->backTagTeam_MAYBE = (float)(tag->frontTagState & 7) * 0.25f;
		}
	}
	this->region = g_stageRegions.FindRegion(&this->position, this->region);
	this->regionValue = g_stageRegions.GetRegionValue(&this->position, this->region);
}

// Address: 0x0020E740
BYTE g_skateSoundFramesA_MAYBE[0x1C] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// Address: 0x0020E75C
BYTE g_skateSoundFramesB_MAYBE[0x1C] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// Address: 0x0020E778
BYTE g_turnSoundFramesA_MAYBE[0x1C] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// Address: 0x0020E794
BYTE g_turnSoundFramesB_MAYBE[0x1C] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// Address: 0x0020E7B0
BYTE g_handplantSoundFrames_MAYBE[0x1C] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// Address: 0x0020E7D0
float g_easeCurvePoints_MAYBE[67] = {
	0.0f, 0.0f, 0.0f, 0.184f, 0.0f, 0.0f, 0.35f, 0.0f,
	0.0f, 0.5f, 0.0f, 0.0f, 0.629f, 0.0f, 0.0f, 0.741f,
	0.0f, 0.0f, 0.833f, 0.0f, 0.0f, 0.905f, 0.0f, 0.0f,
	0.958f, 0.0f, 0.0f, 0.99f, 0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.01f, 0.0f, 0.0f,
	0.027f, 0.0f, 0.0f, 0.064f, 0.0f, 0.0f, 0.121f, 0.0f,
	0.0f, 0.199f, 0.0f, 0.0f, 0.301f, 0.0f, 0.0f, 0.43f,
	0.0f, 0.0f, 0.588f, 0.0f, 0.0f, 0.777f, 0.0f, 0.0f,
	1.0f, 0.0f, 0.0f
};

// Address: 0x0020E8DC
UINT g_partModel0Variants_MAYBE[4] = {
	1, 2, 3, 4
};

// Address: 0x0020E8EC
UINT g_partModel1Variants_MAYBE[4] = {
	5, 6, 7, 8
};

// Address: 0x0020E8FC
UINT g_partModel2Variants_MAYBE[4] = {
	9, 0xa, 0xb, 0xc
};

