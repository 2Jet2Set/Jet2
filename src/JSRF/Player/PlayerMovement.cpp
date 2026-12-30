/* The player's contacts, pickups and movement on the ground, in the air and on rails */

#include "PlayerMovement.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "PlayerTick.hpp"

// Address: 0x0008E130
int CPlayer::FindEnemyContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	float longest = 0.0f;
	ColliderResult * deepest = NULL;
	int result = ePLAYERCONTACT_ENEMY;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_ENEMY) {
			if (contact->depth > depth) {
				depth = contact->depth;
				deepest = contact;
			}
			float n = vNorm(&contact->otherVelocity);
			if (n > longest) {
				longest = n;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
		if (deepest->otherCondition == 1) {
			result = 2;
		}
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return this->invulnerableTimer > 0 ? ePLAYERCONTACT_NONE : result;
}

// Address: 0x0008E200
int CPlayer::FindSlamContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	float longest = 0.0f;
	ColliderResult * deepest = NULL;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_SLAM) {
			if (contact->depth > depth) {
				depth = contact->depth;
				deepest = contact;
			}
			float n = vNorm(&contact->otherVelocity);
			if (n > longest) {
				longest = n;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return ePLAYERCONTACT_SLAM;
}

// Address: 0x0008E2C0
int CPlayer::FindTrainOrFootContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	float longest = 0.0f;
	ColliderResult * deepest = NULL;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_TRAIN) {
			if (contact->depth > depth) {
				depth = contact->depth;
				deepest = contact;
			}
			float n = vNorm(&contact->otherVelocity);
			if (n > longest) {
				longest = n;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return ePLAYERCONTACT_TRAIN;
}

// Address: 0x0008E380
int CPlayer::FindBarricadeContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	ColliderResult * deepest = NULL;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_BARRICADE) {
			if (depth < contact->depth) {
				deepest = contact;
				depth = contact->depth;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return ePLAYERCONTACT_BARRICADE;
}

// Address: 0x0008E400
int CPlayer::FindExplosionContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	ColliderResult * deepest = NULL;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_EXPLOSION) {
			if (depth < contact->depth) {
				deepest = contact;
				depth = contact->depth;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return ePLAYERCONTACT_EXPLOSION;
}

// Address: 0x0008E480
int CPlayer::FindFireContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	ColliderResult * deepest = NULL;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_FIRE) {
			if (depth < contact->depth) {
				deepest = contact;
				depth = contact->depth;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return this->invulnerableTimer > 0 ? ePLAYERCONTACT_NONE : ePLAYERCONTACT_FIRE;
}

// Address: 0x0008E510
int CPlayer::FindGunContact(int * side, float * hitSpeed) {
	float depth = 0.0f;
	ColliderResult * deepest = NULL;
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		if (contact->otherType == eCOLLIDERTYPE_SHOT) {
			if (depth < contact->depth) {
				deepest = contact;
				depth = contact->depth;
			}
		}
	}
	if (deepest != NULL) {
		*side = ContactSide(deepest);
		*hitSpeed = vNorm(&deepest->otherVelocity);
	} else {
		*side = 0;
		*hitSpeed = 0.0f;
	}
	return this->invulnerableTimer > 0 ? ePLAYERCONTACT_NONE : ePLAYERCONTACT_SHOT;
}

// Address: 0x0008E5A0
// Takes what the sphere query met: pickups (each id once per frame, at most 20), souls, tapes, the ball and the
// objects of GiveActiveFlag
void CPlayer::TakePickups() {
	UINT count = 0;
	UINT ids[20];
	ColliderResult * contact;
	for (contact = this->sphereQuery.results; contact != NULL; contact = contact->next) {
		UINT type = contact->otherType;
		switch (type) {
		case eCOLLIDERTYPE_CAN:
		case eCOLLIDERTYPE_STAMINACAN:
		case eCOLLIDERTYPE_GRAFFITISOUL:
		case eCOLLIDERTYPE_VSITEM:
		case eCOLLIDERTYPE_MYSTERYTAPE: {
			UINT i;
			for (i = 0; i < count; i++) {
				if (ids[i] == contact->otherSubtype) {
					break;
				}
			}
			if (i < count) {
				break;
			}
			ids[count++] = contact->otherSubtype;
			switch (type) {
			case eCOLLIDERTYPE_GRAFFITISOUL: {
				GraffitiSoulNode * node = g_graffitiSoulList.FindNode(contact->otherSubtype);
				if (node != NULL) {
					PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
					if (cam != NULL) {
						ShowWindowPopup(cam->windowID, eWINDOWPOPUP_SOULNUMBER, node->soul.soulId, 0, 0);
					}
					createGraffitiSoulCollectView(this, node->soul.soulId);
					new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_PICKUP, ePLAYERPOINT_BODY);
					this->PlayProfKGotGraffitiSoul();
				}
				break;
			}
			case eCOLLIDERTYPE_MYSTERYTAPE:
				createMysteryTapeCollectView(contact->otherSubtype);
				new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_PICKUP, ePLAYERPOINT_BODY);
				break;
			default:
				switch (contact->otherSubtype & 0xFF) {
				case ePICKUP_YELLOWCAN:
					this->cans++;
					if (this->cans >= this->cansMax) {
						this->cans = this->cansMax;
					}
					this->PlayCanPickup();
					break;
				case ePICKUP_BLUECAN:
					this->cans += 5;
					if (this->cans >= this->cansMax) {
						this->cans = this->cansMax;
					}
					this->PlayCanPickup();
					break;
				case ePICKUP_REDCAN:
				case ePICKUP_REDCAN2:
					if (this->stamina < this->staminaMax) {
						this->stamina += this->params->canStamina;
						if (this->stamina > this->staminaMax) {
							this->stamina = this->staminaMax;
						}
						new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_STAMINACAN, ePLAYERPOINT_BODY);
						this->PlayStaminaPickup();
					}
					break;
				case ePICKUP_VSITEM:
					if (this->vsItemPicture == 0) {
						this->heldItem = ITEM_NONE;
						PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
						if (cam != NULL) {
							SetWindowItemRoulette(cam->windowID, FALSE);
							this->vsItemPicture = 1;
							MakeWindowThrowOrFall(cam->windowID, 0, 4, 30.0f);
						} else {
							this->vsItemPicture = 0;
						}
						this->heldItem = this->rollVsItem();
						this->itemDelay = 0x78;
						this->PlayVsItemPickup();
						new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_PICKUP, ePLAYERPOINT_BODY);
					}
					break;
				}
				break;
			}
			break;
		}
		case eCOLLIDERTYPE_FLAG:
			if (GiveActiveFlag(this->controllerIndex, this->team, contact->otherSubtype)) {
				this->PlayFlagGet();
				new CAttachedEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE, eEFFECT_PICKUP, ePLAYERPOINT_BODY);
			}
			break;
		case eCOLLIDERTYPE_BALL:
			if (g_CarriedBall.PickUp(this->controllerIndex, this->team)) {
				int * carry = &this->carryAnimation;   // without the pointer it compiles differently
				this->heldItem = ITEM_BALL;
				if (this->vsItemPicture != 0) {
					PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
					if (cam != NULL) {
						SetWindowItemRoulette(cam->windowID, TRUE);
					}
					this->vsItemPicture = 0;
				}
				if (contact->otherSubtype == CBall::CONTACT_LOOSE && this->movementState == MOVESTATE_SKATE) {
					this->requestedAnimation = ePLAYERANIMATION_TAKEBALL;
					this->animationLocked = 1;
					*carry = ePLAYERMOTION_CARRYBALL;
					this->carryFrame = 0.0f;
				} else {
					if (contact->otherSubtype == CBall::CONTACT_PASSED) {
						this->passedBall = TRUE;
					}
					switch (this->ContactSide((ColliderResult *)contact)) {
					case eHITSIDE_FRONTLEFT:
					case eHITSIDE_FRONTLEFTSAMEWAY:
					case eHITSIDE_REARLEFT:
					case eHITSIDE_REARLEFTSAMEWAY:
						*carry = ePLAYERMOTION_CATCHBALLLEFT;
						this->carryFrame = 0.0f;
						break;
					case eHITSIDE_FRONTRIGHT:
					case eHITSIDE_FRONTRIGHTSAMEWAY:
					case eHITSIDE_REARRIGHT:
					case eHITSIDE_REARRIGHTSAMEWAY:
						*carry = ePLAYERMOTION_CATCHBALLRIGHT;
						this->carryFrame = 0.0f;
						break;
					default: {
						UINT r = this->playerRNG(30);
						if (this->movementState == MOVESTATE_SKATE && !this->IsFacingBackwards() && r < 20) {
							this->animationLocked = 1;
							if (r < 10) {
								this->requestedAnimation = ePLAYERANIMATION_CATCHBALL1;
								*carry = ePLAYERMOTION_CARRYBALL;
							} else {
								this->requestedAnimation = ePLAYERANIMATION_CATCHBALL2;
								*carry = ePLAYERMOTION_CARRYBALL;
							}
						} else {
							*carry = ePLAYERMOTION_CATCHBALL;
						}
						this->carryFrame = 0.0f;
						break;
					}
					}
				}
			}
			break;
		}
		if (count >= 20) {
			break;
		}
	}
}

// Address: 0x0008EAA0
// One step on the ground: speedForwards along the heading, plus the push out of the stage. On a contact *angle gets
// the heading to take. Returns 2 when FindRailOrGround keeps the player where they were.
int CPlayer::MoveStep(int * push, D3DVECTOR * from) {
	int result = ePLAYERMOVE_AIR;
	D3DVECTOR pos;
	int angles[3];
	D3DVECTOR next;
	D3DVECTOR offset;
	D3DVECTOR points[5];
	D3DVECTOR body;
	D3DVECTOR offset2;
	D3DVECTOR moved[5];
	CollisionContact contacts[20];
	// the ground's move is per 60 Hz frame, so take this tick's share
	D3DVECTOR carried = this->triangleMove;
	carried.x *= g_playerStep;
	carried.z *= g_playerStep;
	if (g_playerStep != 1.0f && !PlayerTickOf(this)->surfaceEveryTick) {
		// An object posed once per frame makes its whole move on the first tick. Follow its rise or drop on that
		// tick, or the ground probe below loses a platform that descends fast.
		carried.y = g_playerFrame ? carried.y : 0.0f;
	} else {
		carried.y *= g_playerStep;
	}
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	PushMatrix();
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TransformVertex(&body, &this->probePoints[0]);
	PopMatrix();
	TranslateCoord(&carried);
	TranslateCoord(&this->contactPush);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TranslateZ(this->speedForwards * g_playerStep);
	TransformVertex(&next, NULL);
	PopMatrix();
	this->triangleMove.x = 0.0f;
	this->triangleMove.y = 0.0f;
	this->triangleMove.z = 0.0f;
	this->triangleTurn = 0;
	this->contactPush.x = 0;
	this->contactPush.y = 0;
	this->contactPush.z = 0;
	pos = next;
	angles[0] = this->angles[0];
	angles[1] = this->angles[1];
	angles[2] = this->angles[2];
	if (this->stageQuery.results.stageResultCnt > 0 || this->stageQuery.results.objectResultCnt > 0 || this->stageQuery.results.stageGrindPathResultCnt > 0 || this->stageQuery.results.objectGrindPathResultCnt > 0) {
		CollisionPlane * plane;
		result = this->FindRailOrGround(&pos, angles, &body, &this->groundPlane);
		if (result != ePLAYERMOVE_AIR) {
			if (result == ePLAYERMOVE_RAIL) {
				this->position = pos;
				return ePLAYERMOVE_RAIL;
			}
			plane = &this->groundPlane;
		} else {
			plane = NULL;
			result = ePLAYERMOVE_AIR;
		}
		PushIdentityMatrix();
		TranslateCoord(&pos);
		RotateX(angles[0]);
		RotateZ(angles[2]);
		RotateY(angles[1]);
		TransformVertex(&points[0], &this->probePoints[3]);
		TransformVertex(&points[1], &this->probePoints[4]);
		TransformVertex(&points[2], &this->probePoints[5]);
		TransformVertex(&points[3], &this->probePoints[6]);
		TransformVertex(&points[4], &this->probePoints[7]);
		PopMatrix();
		UINT count = this->SweepSphere(&this->bodyPoints[0], &points[0], 0, contacts, 0, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[1], &points[1], 0, contacts, count, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[2], &points[2], 0, contacts, count, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[3], &points[3], 0, contacts, count, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		count = this->SweepSphere(&this->bodyPoints[4], &points[4], 0, contacts, count, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		if (count > 0) {
			this->PushOut(&offset, contacts, count, plane);
			vSum(&moved[0], &points[0], &offset);
			vSum(&moved[1], &points[1], &offset);
			vSum(&moved[2], &points[2], &offset);
			vSum(&moved[3], &points[3], &offset);
			vSum(&moved[4], &points[4], &offset);
			vAdd(&pos, &offset);
			UINT count2 = this->SweepBody(&moved[0], &points[0], contacts, count, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
			if (count2 > count) {
				pos.x = next.x;
				pos.y = next.y;
				pos.z = next.z;
				this->PushOut(&offset2, contacts, count2, plane);
				vAdd(&pos, &offset2);
			}
			if (from != NULL) {
				*push = this->PushDirection(from, &pos);
			} else {
				*push = this->PushDirection(&next, &pos);
			}
		}
	}
	if (this->surfaceFlags & eSURFACE_NOSTANDING) {
		this->FindFreePlace(&pos, angles);
		result = ePLAYERMOVE_AIR;
	} else if (result == ePLAYERMOVE_GROUND) {
		this->FindWater(&pos, angles);
	}
	this->angles[0] = angles[0];
	this->angles[1] = angles[1];
	this->angles[2] = angles[2];
	PushIdentityMatrix();
	TranslateCoord(&pos);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TransformVertex(&this->position, NULL);
	TransformVertex(&this->bodyPoints[0], &this->probePoints[3]);
	TransformVertex(&this->bodyPoints[1], &this->probePoints[4]);
	TransformVertex(&this->bodyPoints[2], &this->probePoints[5]);
	TransformVertex(&this->bodyPoints[3], &this->probePoints[6]);
	TransformVertex(&this->bodyPoints[4], &this->probePoints[7]);
	PopMatrix();
	this->groundY = this->position.y;
	if (result == 1 && g_playerFrame) {
		g_collisionManager.AddRider(this->groundObjectId, this->m_ActID, &this->position, (float)this->stats->weight);
	}
	return result;
}

// Address: 0x0008F070
// One step in the air: sweeps the five body points, resolves a ceiling contact, then tests for a wall ride.
// contacts[0].flags is read before contactCount is checked, as in the original.
int CPlayer::MoveAirborne(int * push, D3DVECTOR * from) {
	D3DVECTOR offset;
	D3DVECTOR pos;
	D3DVECTOR vertical;
	int result = ePLAYERMOVE_AIR;
	float savedSpeed;
	D3DVECTOR next;
	D3DVECTOR probeOffset;
	D3DVECTOR wallPos;
	D3DVECTOR points[5];
	D3DVECTOR projection;
	D3DVECTOR delta;
	D3DVECTOR shifted[5];
	D3DVECTOR dropped[5];
	SegmentHits probe;
	D3DVECTOR moved[5];
	CollisionContact ceiling[20];
	CollisionContact contacts[20];
	UINT contactCount = 0;
	// the speeds and the move of the ground left behind are per 60 Hz frame, so take this tick's share
	D3DVECTOR carried = this->triangleOffset;
	carried.x *= g_playerStep;
	carried.y *= g_playerStep;
	carried.z *= g_playerStep;
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	TranslateCoord(&carried);
	TranslateCoord(&this->contactPush);
	RotateY(this->angles[1]);
	RotateX(-this->pitch);
	// this move's fall correction from UpdateAir or ApplyFallStep (PlayerFallAdd)
	float fallAdd = PlayerTickOf(this)->fallAdd;
	PlayerTickOf(this)->fallAdd = 0.0f;
	Translate(0.0f, this->movementState == 2 && PlayerTickOf(this)->riseWaits ? 0.0f : (this->verticalSpeed + fallAdd) * g_playerStep, this->speedForwards * g_playerStep);
	TransformVertex(&next, &this->probePoints[8]);
	PopMatrix();
	this->triangleMove.x = 0.0f;
	this->triangleMove.y = 0.0f;
	this->triangleMove.z = 0.0f;
	this->triangleTurn = 0;
	this->contactPush.x = 0;
	this->contactPush.y = 0;
	this->contactPush.z = 0;
	pos = next;
	if (this->skipRailSearch == 0) {
		if (this->FindRailAhead(&pos, this->angles, &this->bodyPoint5) ||
		    this->FindRailAhead(&pos, this->angles, &this->bodyPoint6)) {
			return ePLAYERMOVE_RAIL;
		}
	}
	if (this->stageQuery.results.stageResultCnt > 0 || this->stageQuery.results.objectResultCnt > 0 || this->stageQuery.results.stageGrindPathResultCnt > 0 || this->stageQuery.results.objectGrindPathResultCnt > 0) {
		PushIdentityMatrix();
		TranslateCoord(&pos);
		RotateY(this->angles[1]);
		RotateX(-this->pitch);
		Translate(-this->probePoints[8].x, -this->probePoints[8].y, -this->probePoints[8].z);
		TransformVertex(&points[0], &this->probePoints[9]);
		TransformVertex(&points[1], &this->probePoints[10]);
		TransformVertex(&points[2], &this->probePoints[11]);
		TransformVertex(&points[3], &this->probePoints[12]);
		TransformVertex(&points[4], &this->probePoints[13]);
		PopMatrix();
		contactCount = this->SweepSphere(&this->bodyPoints[0], &points[0], 0, contacts, 0, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		contactCount = this->SweepSphere(&this->bodyPoints[1], &points[1], 0, contacts, contactCount, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		contactCount = this->SweepSphere(&this->bodyPoints[2], &points[2], 0, contacts, contactCount, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		contactCount = this->SweepSphere(&this->bodyPoints[3], &points[3], 0, contacts, contactCount, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		contactCount = this->SweepSphere(&this->bodyPoints[4], &points[4], 0, contacts, contactCount, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
		if (contactCount > 0) {
			this->PushOut(&offset, contacts, contactCount, NULL);
			vSum(&moved[0], &points[0], &offset);
			vSum(&moved[1], &points[1], &offset);
			vSum(&moved[2], &points[2], &offset);
			vSum(&moved[3], &points[3], &offset);
			vSum(&moved[4], &points[4], &offset);
			vAdd(&pos, &offset);
			UINT previousCount = contactCount;
			contactCount = this->SweepBody(&moved[0], &points[0], contacts, contactCount, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
			if (contactCount > previousCount) {
				pos = next;
				this->PushOut(&offset, contacts, contactCount, NULL);
				vAdd(&pos, &offset);
			}
			vertical.x = 0.0f;
			vertical.y = next.y - pos.y;
			vertical.z = 0.0f;
			if (vertical.y < 0.0f) {
				vSum(&shifted[0], &points[0], &offset);
				vSum(&shifted[1], &points[1], &offset);
				vSum(&shifted[2], &points[2], &offset);
				vSum(&shifted[3], &points[3], &offset);
				vSum(&shifted[4], &points[4], &offset);
				vSum(&dropped[0], &shifted[0], &vertical);
				vSum(&dropped[1], &shifted[1], &vertical);
				vSum(&dropped[2], &shifted[2], &vertical);
				vSum(&dropped[3], &shifted[3], &vertical);
				vSum(&dropped[4], &shifted[4], &vertical);
				UINT count0 = this->SweepSphere(&shifted[0], &dropped[0], 0, ceiling, 0, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
				UINT count1 = this->SweepSphere(&shifted[1], &dropped[1], 0, ceiling, count0, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
				UINT count2 = this->SweepSphere(&shifted[2], &dropped[2], 0, ceiling, count1, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
				UINT count3 = this->SweepSphere(&shifted[3], &dropped[3], 0, ceiling, count2, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
				UINT count4 = this->SweepSphere(&shifted[4], &dropped[4], 0, ceiling, count3, eSURFACEMASK_WALLS, this->stats->move[this->invincible].stepDistance);
				UINT count = this->DropSteepContacts(ceiling, count4);
				if (count > 0) {
					this->PushOut(&offset, ceiling, count, NULL);
					// a flat ceiling one step above the last point; behind the array when there are 20 contacts
					ceiling[count].plane.point.x = dropped[4].x;
					ceiling[count].madeBySphere = 0;
					ceiling[count].plane.point.y = dropped[4].y + this->stats->move[this->invincible].stepDistance;
					ceiling[count].plane.point.z = dropped[4].z;
					ceiling[count].plane.normal.x = 0.0f;
					ceiling[count].plane.normal.y = -1.0f;
					ceiling[count].plane.normal.z = 0.0f;
					ceiling[count].plane.distance = vDot(&ceiling[count].plane.point, &ceiling[count].plane.normal);
					ceiling[count].plane.unused_0x1C = 0;
					ceiling[count].depth = 0.0f;
					count++;
					this->PushOut(&offset, ceiling, count, NULL);
					vAdd(&pos, &offset);
					pos.y = next.y;
				} else {
					pos.y = next.y;
				}
			}
			if (from != NULL) {
				*push = this->PushDirectionAtPitch(from, &pos, -this->pitch);
			} else {
				*push = this->PushDirectionAtPitch(&next, &pos, -this->pitch);
			}
		}
		result = this->HitStage(&pos, this->angles, &this->bodyPoint5);
		if (result == ePLAYERMOVE_AIR) {
			result = this->HitStage(&pos, this->angles, &this->bodyPoint6);
		}
		if (result == ePLAYERMOVE_GROUND) {
			PushIdentityMatrix();
			TranslateCoord(&pos);
			TransformVertex(&this->position, NULL);
			TransformVertex(&this->bodyPoints[0], &this->probePoints[3]);
			TransformVertex(&this->bodyPoints[1], &this->probePoints[4]);
			TransformVertex(&this->bodyPoints[2], &this->probePoints[5]);
			TransformVertex(&this->bodyPoints[3], &this->probePoints[6]);
			TransformVertex(&this->bodyPoints[4], &this->probePoints[7]);
			PopMatrix();
			savedSpeed = this->speedForwards;
			this->speedForwards = 0.0f;
			int movedResult = this->MoveStep(push, NULL);
			this->speedForwards = savedSpeed;
			return movedResult;
		}
	}
	// contacts[0] is read before the test that there is one
	if ((contacts[0].flags & eSURFACE_WALLRIDE) && contactCount > 0 && this->skipRailSearch == 0) {
		int heading = this->HeadingOnPlane(&contacts[0].plane);
		int difference = AngleDiff(this->angles[1], heading);
		int limit = this->params->railHeadingLimit;
		if (difference < limit && difference > -limit) {
			// the original computes this angle and discards it
			ATan(contacts[0].plane.point.x, contacts[0].plane.point.z);
			PushIdentityMatrix();
			TranslateCoord(&pos);
			RotateY(heading);
			RotateX(-this->pitch);
			TranslateCoord(&this->probePoints[22]);
			TransformVertex(&points[0], NULL);
			probeOffset.x = this->stats->move[this->invincible].wallProbe[0];
			probeOffset.y = 0.0f;
			probeOffset.z = 0.0f;
			TransformVertex(&points[1], &probeOffset);
			probeOffset.x = -this->stats->move[this->invincible].wallProbe[0];
			probeOffset.y = 0.0f;
			probeOffset.z = 0.0f;
			TransformVertex(&points[2], &probeOffset);
			PopMatrix();
			BOOL wall = FALSE;
			if (g_collisionManager.TraceSegment(&this->stageQuery.results, &points[0], &points[1], &probe, eSURFACE_WALLRIDE, -1)) {
				this->wallOnLeft = 0;
				wall = TRUE;
			} else if (g_collisionManager.TraceSegment(&this->stageQuery.results, &points[0], &points[2], &probe, eSURFACE_WALLRIDE, -1)) {
				this->wallOnLeft = 1;
				wall = TRUE;
			}
			if (wall) {
				void * hit;
				if (g_collisionManager.NearestContact(&probe, &hit)) {
					SegmentObjectHit * object = (SegmentObjectHit *)hit;
					offset = object->point;
					vertical = object->normal;
					this->wallAttribute = object->attribute;
					MakePlane(&this->surfacePlane, &object->vertices[0], &object->vertices[4], &object->vertices[5]);
				} else {
					SegmentStageHit * tri = (SegmentStageHit *)hit;
					offset = tri->point;
					vertical = tri->normal;
					this->wallAttribute = tri->attribute;
					MakePlane(&this->surfacePlane, &tri->vertices[0], &tri->vertices[1], &tri->vertices[2]);
				}
				vertical.y = 0.0f;
				vNormalized(&vertical, &vertical);
				wallPos.x = vertical.x * this->stats->move[this->invincible].wallProbe[1] + offset.x;
				wallPos.y = vertical.y * this->stats->move[this->invincible].wallProbe[1] + offset.y;
				wallPos.z = vertical.z * this->stats->move[this->invincible].wallProbe[1] + offset.z;
				BOOL take = TRUE;
				if (this->lastWallPlane != 0 && vDot(&this->lastWallPlane->normal, &this->surfacePlane.normal) > 0.0f) {
					if (DistanceToPlane(&projection, &offset, this->lastWallPlane) < 1.0f) {
						take = FALSE;
					} else {
						delta.x = offset.x - projection.x;
						delta.y = offset.y - projection.y;
						delta.z = offset.z - projection.z;
						if (vDot(&delta, &this->lastWallPlane->normal) < 0.0f) {
							take = FALSE;
						}
					}
				}
				if (take) {
					this->angles[1] = heading;
					this->savedPitch = this->pitch;
					result = ePLAYERMOVE_WALL;
					pos = wallPos;
					this->wallPlane = this->surfacePlane;
					this->lastWallPlane = &this->wallPlane;
				}
			}
		}
	}
	this->bodyPoint5 = pos;
	PushIdentityMatrix();
	TranslateCoord(&pos);
	RotateY(this->angles[1]);
	RotateX(-this->pitch);
	TransformVertex(&this->bodyPoint6, &g_bodyPoint6Offset);
	Translate(-this->probePoints[8].x, -this->probePoints[8].y, -this->probePoints[8].z);
	TransformVertex(&this->position, NULL);
	TransformVertex(&this->bodyPoints[0], &this->probePoints[9]);
	TransformVertex(&this->bodyPoints[1], &this->probePoints[10]);
	TransformVertex(&this->bodyPoints[2], &this->probePoints[11]);
	TransformVertex(&this->bodyPoints[3], &this->probePoints[12]);
	TransformVertex(&this->bodyPoints[4], &this->probePoints[13]);
	PopMatrix();
	this->railFrontOnly = 0;
	this->ignoreHalfpipe = 0;
	return result;
}

// Looks for a rail beside the end of this one, from as far past the end as a 60 Hz frame goes. From a shorter step,
// two cables that end side by side (the Garage) keep the skater switching between them forever.
static BOOL FindSideRailAtEnd(CPlayer * player, D3DVECTOR * base, D3DVECTOR * next) {
	PlayerTickState * tick = PlayerTickOf(player);
	if (g_playerStep == 1.0f || tick->grindMoveStep <= 0.0f) {
		return player->FindSideRail(base, next, player->angles);
	}
	float share = (1.0f - g_playerStep) / tick->grindMoveStep;
	D3DVECTOR ahead;
	ahead.x = next->x + tick->grindMove.x * share;
	ahead.y = next->y + tick->grindMove.y * share;
	ahead.z = next->z + tick->grindMove.z * share;
	if (!player->FindSideRail(base, &ahead, player->angles)) {
		return FALSE;
	}
	*next = ahead;
	return TRUE;
}

// Address: 0x0008FE10
int CPlayer::AdvanceGrind(int * push) {
	float length;
	float pos;
	int prev;
	int result = ePLAYERMOVE_RAIL;
	float dot;
	struct {
		D3DVECTOR next;
		D3DVECTOR base;
		D3DVECTOR up;
		D3DVECTOR a;
		D3DVECTOR b;
		D3DVECTOR na;
		D3DVECTOR nb;
	} rail;
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	TranslateCoord(&this->contactPush);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TransformVertex(&rail.base, NULL);
	PopMatrix();
	this->triangleMove.x = 0.0f;
	this->triangleMove.y = 0.0f;
	this->triangleMove.z = 0.0f;
	this->triangleTurn = 0;
	this->contactPush.x = 0;
	this->contactPush.y = 0;
	this->contactPush.z = 0;
	GrindPathNode * points;
	int count;
	if (this->railOnStage != 0) {
		points = this->railPath->nodes;
		count = this->railPath->nodeCnt;
	} else {
		ObjectGrindPathNode * object = g_collisionManager.FindGrindPathNode(this->railObjectId);
		if (object != NULL && object->active != 0) {
			points = object->nodes[object->nodeSet];
			count = object->nodeCnt;
		} else {
			// count stays uninitialized, it isn't read when points is NULL
			points = NULL;
			result = ePLAYERMOVE_AIR;
		}
	}
	rail.next = rail.base;
	if (points != NULL) {
		int index;
		if (this->railBackwards != 0) {
			index = this->railSegment;
			if (index > 0) {
				this->PathPoint(&rail.a, points, index - 1, count);
				this->PathPoint(&rail.b, points, index, count);
				length = vDist(&rail.a, &rail.b);
				pos = (1.0f - this->railT) * length + this->speedForwards * g_playerStep;
				prev = index - 1;
				do {
					if (pos > length) {
						pos -= length;
						index--;
						prev--;
						this->PathPoint(&rail.a, points, prev, count);
						this->PathPoint(&rail.b, points, index, count);
						length = vDist(&rail.a, &rail.b);
					} else if (pos < 0.0f) {
						index++;
						prev++;
						this->PathPoint(&rail.a, points, prev, count);
						this->PathPoint(&rail.b, points, index, count);
						length = vDist(&rail.a, &rail.b);
						pos += length;
					}
					if (length > 0.0f) {
						this->railT = 1.0f - pos / length;
					} else {
						this->railT = 1.0f;
					}
					this->railSegment = index;
					this->PathPoint(&rail.a, points, prev, count);
					this->PathPoint(&rail.b, points, index, count);
					rail.next.x = (rail.b.x - rail.a.x) * this->railT + rail.a.x;
					rail.next.y = (rail.b.y - rail.a.y) * this->railT + rail.a.y;
					rail.next.z = (rail.b.z - rail.a.z) * this->railT + rail.a.z;
					this->railDirection.x = rail.a.x - rail.b.x;
					this->railDirection.y = rail.a.y - rail.b.y;
					this->railDirection.z = rail.a.z - rail.b.z;
					this->PathNormal(&rail.na, points, prev, count);
					this->PathNormal(&rail.nb, points, index, count);
					this->railNormal.x = (rail.nb.x - rail.na.x) * this->railT + rail.na.x;
					this->railNormal.y = (rail.nb.y - rail.na.y) * this->railT + rail.na.y;
					this->railNormal.z = (rail.nb.z - rail.na.z) * this->railT + rail.na.z;
					this->PlaceOnPath(&rail.next, &this->railDirection, points, count, index, this->railT, TRUE);
					this->slopeAngle = this->Elevation(&this->railDirection);
				} while (pos > length || pos < 0.0f);
				if (index <= 0 || index >= count) {
					result = ePLAYERMOVE_AIR;
				}
			}
		} else {
			index = this->railSegment;
			if (index < count) {
				this->PathPoint(&rail.a, points, index - 1, count);
				this->PathPoint(&rail.b, points, index, count);
				length = vDist(&rail.a, &rail.b);
				pos = length * this->railT + this->speedForwards * g_playerStep;
				prev = index - 1;
				do {
					if (pos > length) {
						pos -= length;
						index++;
						prev++;
						this->PathPoint(&rail.a, points, prev, count);
						this->PathPoint(&rail.b, points, index, count);
						length = vDist(&rail.a, &rail.b);
					} else if (pos < 0.0f) {
						index--;
						prev--;
						this->PathPoint(&rail.a, points, prev, count);
						this->PathPoint(&rail.b, points, index, count);
						length = vDist(&rail.a, &rail.b);
						pos += length;
					}
					if (length > 0.0f) {
						this->railT = pos / length;
					} else {
						this->railT = 0.0f;
					}
					this->railSegment = index;
					this->PathPoint(&rail.a, points, prev, count);
					this->PathPoint(&rail.b, points, index, count);
					rail.next.x = (rail.b.x - rail.a.x) * this->railT + rail.a.x;
					rail.next.y = (rail.b.y - rail.a.y) * this->railT + rail.a.y;
					rail.next.z = (rail.b.z - rail.a.z) * this->railT + rail.a.z;
					this->railDirection.x = rail.b.x - rail.a.x;
					this->railDirection.y = rail.b.y - rail.a.y;
					this->railDirection.z = rail.b.z - rail.a.z;
					this->PathNormal(&rail.na, points, prev, count);
					this->PathNormal(&rail.nb, points, index, count);
					this->railNormal.x = (rail.nb.x - rail.na.x) * this->railT + rail.na.x;
					this->railNormal.y = (rail.nb.y - rail.na.y) * this->railT + rail.na.y;
					this->railNormal.z = (rail.nb.z - rail.na.z) * this->railT + rail.na.z;
					this->PlaceOnPath(&rail.next, &this->railDirection, points, count, index, this->railT, FALSE);
					this->slopeAngle = this->Elevation(&this->railDirection);
				} while (pos > length || pos < 0.0f);
				if (index <= 0 || index >= count) {
					result = ePLAYERMOVE_AIR;
				}
			}
		}
	}
	rail.up.x = 0.0f;
	rail.up.y = 1.0f;
	rail.up.z = 0.0f;
	vNormalized(&this->railDirection, &this->railDirection);
	dot = vDot(&this->railDirection, &rail.up);
	if (result == ePLAYERMOVE_RAIL) {
		// this tick's move along the rail, for its end (FindSideRailAtEnd)
		PlayerTickState * tick = PlayerTickOf(this);
		vDiff(&tick->grindMove, &rail.next, &rail.base);
		tick->grindMoveStep = g_playerStep;
		if (this->railOnStage == 0 && g_playerFrame) {
			g_collisionManager.AddRailRider(this->railObjectId, this->m_ActID, this->railSegment, this->railT, (float)this->stats->weight, this->railBackwards);
		}
		if (FAbs(dot) > 0.9f || this->railNormal.y < 0.0f) {
			this->verticalGrind = 1;
			if (dot > 0.0f) this->verticalGrindUp = 1;
			else this->verticalGrindUp = 0;
			this->grindYaw = this->Yaw(&this->railNormal);
		} else {
			this->verticalGrind = 0;
		}
	} else if (FindSideRailAtEnd(this, &rail.base, &rail.next)) {
		result = ePLAYERMOVE_RAIL;
		PlayerTickOf(this)->grindMoveStep = 0.0f;   // onto another rail, so no move along it yet
	} else {
		// Off the end of the rail: step a whole 60 Hz frame's move. With a shorter step the push out of a wall at the
		// end leaves the skater behind the rail's end, which is taken again (a fence in Shibuya Terminal), and the
		// next search finds rails it should pass (a pole between the Garage's cables).
		float step = g_playerStep;
		PlayerTickOf(this)->grindMoveStep = 0.0f;
		g_playerStep = 1.0f;
		g_step = 1.0f;
		int moved = this->MoveStep(push, &rail.next);
		g_playerStep = step;
		g_step = step;
		return moved;
	}
	PushIdentityMatrix();
	TranslateCoord(&rail.next);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TransformVertex(&this->position, NULL);
	TransformVertex(&this->bodyPoints[0], &this->probePoints[17]);
	TransformVertex(&this->bodyPoints[1], &this->probePoints[18]);
	TransformVertex(&this->bodyPoints[2], &this->probePoints[19]);
	TransformVertex(&this->bodyPoints[3], &this->probePoints[20]);
	TransformVertex(&this->bodyPoints[4], &this->probePoints[21]);
	PopMatrix();
	this->groundY = this->position.y;
	return ePLAYERMOVE_RAIL;
}
