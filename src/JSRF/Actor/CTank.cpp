/* CTank: a CPointWalker with a two-part tag fight */

#include <string.h>
#include "CTank.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021A308
static TagMarkSource g_tankLeftMark = {
	{ {
		{ -0.003f, -40.0f, -74.86397f },
		{ 57.55899f, -40.0f, -74.86397f },
		{ 57.55899f, -40.0f, 82.97058f },
		{ -0.003f, -40.0f, 82.97058f },
		{ 57.55899f, -40.0f, -74.86397f },
		{ -0.003f, 55.003155f, -74.86397f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 9.624187f, 31.096062f, 0.0f },
	{ 9.624187f, 15.179533f, 0.0f }
};

// Address: 0x0021A3B0
static TagData g_tankLeftTag = {
	{ {
		{ -0.003f, -40.0f, -74.86397f },
		{ 57.55899f, -40.0f, -74.86397f },
		{ 57.55899f, -40.0f, 82.97058f },
		{ -0.003f, -40.0f, 82.97058f },
		{ 57.55899f, -40.0f, -74.86397f },
		{ -0.003f, 55.003155f, -74.86397f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 9.624187f, 31.096062f, 0.0f },
	&g_tankLeftMark, 1,
	(eTAGTYPE)0, 0, NULL, NULL, NULL
};

// Address: 0x0021A468
static TagMarkSource g_tankRightMark = {
	{ {
		{ 0.002989f, 55.003155f, -74.86397f },
		{ -57.559002f, 55.003155f, -74.86396f },
		{ -57.55898f, 55.003155f, 82.97059f },
		{ 0.003013f, 55.003155f, 82.97058f },
		{ 0.002989f, -40.0f, -74.86397f },
		{ -57.559002f, 55.003155f, -74.86396f }
	}, {
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ -9.624187f, 31.096062f, 0.0f },
	{ -9.624187f, 15.179533f, 0.0f }
};

// Address: 0x0021A510
static TagData g_tankRightTag = {
	{ {
		{ 0.002989f, 55.003155f, -74.86397f },
		{ -57.559002f, 55.003155f, -74.86396f },
		{ -57.55898f, 55.003155f, 82.97059f },
		{ 0.003013f, 55.003155f, 82.97058f },
		{ 0.002989f, -40.0f, -74.86397f },
		{ -57.559002f, 55.003155f, -74.86396f }
	}, {
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ -9.624187f, 31.096062f, 0.0f },
	&g_tankRightMark, 1,
	(eTAGTYPE)0, 0, NULL, NULL, NULL
};

// Address: 0x0021A5C8
static TagMarkSource g_tankBodyMark = {
	{ {
		{ -30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, 30.0f },
		{ -30.0f, -40.0f, 30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ -30.0f, 40.0f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.067516f, 0.0f },
	{ 0.0f, 14.110692f, 0.0f }
};

// Address: 0x0021A670
static TagData g_tankBodyTag = {
	{ {
		{ -30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, 30.0f },
		{ -30.0f, -40.0f, 30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ -30.0f, 40.0f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.067516f, 0.0f },
	&g_tankBodyMark, 1,
	(eTAGTYPE)0, 0, NULL, NULL, NULL
};

// Address: 0x0021A728
static PointWalkParams g_tankParams = {
	ACCEL(20), KMH(50), ACCEL(10), 100.0f, 300.0f, 700.0f, 10.0f, DEG(0.75), 1.3333334f, 5, 300.0f
};

// Address: 0x0021A754
static TankRecord g_tankCannonRecord = {
	107, 1, 250.0f, 6, 107, 1, 107, 90
};
// Address: 0x0021A774
static TankRecord g_tankShootRecord = {
	120, 1, 150.0f, 6, 6, 1, 30, 90
};

// Address: 0x0021A798
static ColliderSpherePart g_tankBodyParts[2] = {
	{ { { 0.0f, 10.0f, -10.0f }, 13.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_TANK },
	{ { { 0.0f, 10.0f, 16.0f }, 13.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_TANK }
};
// Address: 0x0021A7E0
static ColliderSphere g_tankBody = { g_tankBodyParts, 2, { { 0.0f, 10.0f, 3.0f }, 26.0f } };

// Address: 0x0021A7F8
static ColliderSpherePart g_tankProbeParts[1] = {
	{ { { 0.0f, 0.0f, 0.0f }, 3.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, eENEMY_TANK }
};
// Address: 0x0021A81C
static ColliderSphere g_tankProbe = { g_tankProbeParts, 1, { { 0.0f, 0.0f, 0.0f }, 3.0f } };

// Address: 0x0021A834
// Corners of the floor probe boxes in model space, upper four then lower four
static D3DVECTOR g_tankFloorTop[4] = {
	{ -10.0f, 8.0f, -15.0f },
	{ 10.0f, 8.0f, -15.0f },
	{ -10.0f, 8.0f, 25.0f },
	{ 10.0f, 8.0f, 25.0f }
};
// Address: 0x0021A864
static D3DVECTOR g_tankFloorBottom[4] = {
	{ -10.0f, 0.0f, -15.0f },
	{ 10.0f, 0.0f, -15.0f },
	{ -10.0f, 0.0f, 25.0f },
	{ 10.0f, 0.0f, 25.0f }
};

// Address: 0x0021A894
static D3DVECTOR g_tankBarrelPoints[2] = {
	{ 0.0f, 0.13f, -42.5f },
	{ 0.0f, 0.13f, -44.5f }
};

// Address: 0x0021A8AC
static D3DVECTOR g_tankPlaceOffset[1] = {
	{ -3.6407f, 16.3158f, 5.522f }
};

// Address: 0x0021A8B8
static D3DVECTOR g_tankMuzzlePoints[2] = {
	{ 0.055f, -5.0f, -1.18f },
	{ 0.055f, -6.0f, -1.18f }
};
// Address: 0x0021A8D0
static D3DVECTOR g_tankEffectPoints[4] = {
	{ -10.5f, 15.5f, -15.0f },
	{ 10.5f, 15.5f, -15.0f },
	{ -15.5f, 5.3f, 15.5f },
	{ 15.5f, 5.3f, 15.5f }
};

// Address: 0x0021A900
// Indexed by state. Stages start at entry 11.
static TankState g_tankStates[20] = {
	&CTank::PlaceAtStart, &CTank::WaitForPlayer, &CTank::Patrol, &CTank::WatchPlayer,
	&CTank::AimTurret, &CTank::ShowDriver, &CTank::RiseOut, &CTank::TurnDriverToPlayer,
	&CTank::FinishFall, &CTank::EmptyState, &CTank::EmptyState, &CTank::EmptyState,
	&CTank::StartCannon, &CTank::FireCannon, &CTank::Rearm, &CTank::StartBarrelSwing,
	&CTank::SwingBarrel, &CTank::StartShooting, &CTank::ShootAtPlayer, &CTank::EndShooting
};

// Address: 0x0021A950
static GrindPathNode g_tankRailStart = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };

// Address: 0x0021A968
static D3DVECTOR g_tankChainStart[1] = {
	{ 0.0f, 0.0f, -8.0f }
};

// Address: 0x0021A974
static D3DVECTOR g_tankRailPoints[2] = {
	{ 0.0f, 2.77701f, -43.35218f },
	{ 0.0f, 2.77701f, -0.7942f }
};

// Address: 0x0021A98C
static D3DVECTOR g_tankEffectPlaces[2] = {
	{ -6.3f, 12.65f, 42.2f },
	{ 6.3f, 12.65f, 42.2f }
};

// Address: 0x000EDB00
// Sound callback for the owner's events. Event 17 picks one of a few sounds at random.
int __cdecl PlayTankSound(int event, D3DVECTOR * position) {
	int group = g_missionGeometry->GetSoundGroup(eENEMY_TANK);
	int id;
	switch (event) {
	case eENEMYSOUND_WALK:
		id = 0;
		break;
	case eENEMYSOUND_FIRE:
		id = 1;
		break;
	case eENEMYSOUND_ARMMOVES:
		id = 2;
		break;
	case eENEMYSOUND_BEATEN:
		id = 6 + (int)(g_missionPlayer->random->get() * 3.0f);
		break;
	case eENEMYSOUND_BLOWUP:
		group = 0x22;
	case eENEMYSOUND_ARMHITS:
		id = 3;
		break;
	case eENEMYSOUND_GUN:
		group = 0x22;
	case eENEMYSOUND_TURRETTURNS:
		id = 4;
		break;
	case eENEMYSOUND_GUNHITS:
		group = 0x22;
	case eENEMYSOUND_TANKSTOPS:
		id = 5;
		break;
	default:
		return -1;
	}
	if (id == -1) {
		return -1;
	}
	return g_missionPlayer->RequestSound(group, id, position);
}

// Address: 0x000EDC30
CTank::CTank(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_TANK, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->state = STATE_PLACE_AT_START;
	this->stage = STAGE_NONE;
	this->walkFrame = 0.0f;
	this->viewSphere = this->models[0]->wholeMesh->sphere;
	this->states = (PointWalkerState *)g_tankStates;
	this->pose = NewAnimation(this->animations[0], 1);
	this->collider = g_collisionManager.createColliderSphere(&g_tankBody);
	this->shape = &g_tankBody;
	for (int i = 1; i < 5; i++) {
		this->sphereQueries[i].collider = g_collisionManager.createColliderSphere(&g_tankProbe);
		this->sphereQueries[i].mask1 = 1 << eCOLLIDERTYPE_SLAM;
		this->sphereQueries[i].mask2 = 1 << eCOLLIDERTYPE_PLAYER;
		this->sphereQueries[i].results = NULL;
	}
	for (int i = 0; i < 4; i++) {
		memset(&this->floors[i], 0, sizeof(this->floors[i]));
		this->floors[i].mask = eSURFACEMASK_ENEMYFLOORS | eSURFACE_WALL | eSURFACE_WALLRIDE;
	}
	this->sphereQueries[0].mask1 = 1 << eCOLLIDERTYPE_ENEMY;
	this->sphereQueries[0].mask2 = 1 << eCOLLIDERTYPE_ENEMY;
	this->sphereQueries[0].collider = this->collider;
	this->entry.collision = this->collision = g_collisionManager.MakeObject(file->collisions[0], owner->m_ActID);
	GrindPathNode * points = (GrindPathNode *)g_scratchPad;
	points[0] = g_tankRailStart;
	points[1] = g_tankRailStart;
	ObjectGrindPathFile rail = { points, 2, 0 };
	this->rail = g_collisionManager.MakeRail(&rail, -1);
	if (owner->flags & eOBJECTFLAG_TAGGABLE) {
		this->tags[0] = g_lpTagManager.AddTag(&g_tankLeftTag, -1, -1, TRUE, 0.3f, eTAGTARGET_ENEMY, owner->m_ActID, -1);
		this->tags[1] = g_lpTagManager.AddTag(&g_tankRightTag, -1, -1, TRUE, 0.3f, eTAGTARGET_ENEMY, owner->m_ActID, -1);
		this->tags[2] = g_lpTagManager.AddTag(&g_tankBodyTag, -1, -1, TRUE, 0.1f, eTAGTARGET_ENEMY, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tags[0], FALSE);
		g_lpTagManager.SetTagActive(this->tags[1], FALSE);
		g_lpTagManager.SetTagActive(this->tags[2], FALSE);
		this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, FALSE);
		}
	} else {
		this->tags[0] = -1;
		this->tags[1] = -1;
		this->tags[2] = -1;
		this->point = -1;
	}
	this->bodyTagFraction = 0.0f;
	this->tagFractions[1] = 0.0f;
	this->tagFractions[0] = 0.0f;
	this->bodyTagOffset = 0.0f;
	this->tagOffsets[1] = 0.0f;
	this->tagOffsets[0] = 0.0f;
	this->releasePoint = 0;
	this->handles[2] = -1;
	this->handles[1] = -1;
	this->handles[0] = -1;
}

// Address: 0x000EDF40
void CTank::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH1:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		return;
	case eDRAWPHASE_SORTED1: {
		RotateY(this->owner->angles.y + DEG(180));
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
			this->point = -1;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		CPaintModel * model = (CPaintModel *)this->models[0];
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		DWORD visible;
		if (this->visibility == eVISIBILITY_NEAR) {
			visible = model->flags | eMODELFLAG_OUTLINED;
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			visible = model->flags | eMODELFLAG_OUTLINED;
		} else if (this->visibility == eVISIBILITY_FADES) {
			visible = model->flags & ~eMODELFLAG_OUTLINED;
		} else {
			this->owner->flags |= FLAG_OUT_OF_VIEW;
			return;
		}
		model->flags = visible;
		this->owner->flags &= ~FLAG_OUT_OF_VIEW;
		if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
			g_missionGeometry->DrawTagMarker(this->tags[0]);
			g_missionGeometry->DrawTagMarker(this->tags[1]);
		}
		model->paintAmount[0] = this->tagFractions[0] + this->tagFractions[0];
		model->paintAmount[1] = this->tagFractions[1] + this->tagFractions[1];
		model->paintOffset[0] = this->tagOffsets[0];
		model->paintOffset[1] = this->tagOffsets[1];
		model->stage1VOffset = this->light;
		model->Draw(this->pose, 0.0f);
		if (this->owner->flags & FLAG_DRIVER_FIGHTS) {
			CLayeredModel * second = (CLayeredModel *)this->models[1];
			PopMatrix();
			PushMatrix();
			TranslateCoord(&this->place);
			RotateY(this->angles.y + DEG(180));
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
			if (!(this->owner->flags & FLAG_DRIVER_RISES)) {
				g_missionGeometry->DrawTagMarker(this->tags[2]);
			}
			second->layerAlpha[0] = this->bodyTagFraction;
			second->layerV[0] = this->bodyTagOffset;
			second->stage1VOffset = this->light;
			second->Draw(this->clip, this->frame);
			PopMatrix();
			PushMatrix();
		}
		break;
	}
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		if ((this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE) && (phase == eDRAWPHASE_SHADOWINCR2 || phase == eDRAWPHASE_SHADOWDECR2)) {
			RotateY(this->owner->angles.y + DEG(180));
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[3]->Draw(0, 0);
		}
		break;
	}
}

// Address: 0x000EE220
void CTank::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH1:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		return;
	case eDRAWPHASE_SORTED1: {
		RotateY(this->owner->angles.y + DEG(180));
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		CPaintModel * model = (CPaintModel *)this->models[0];
		PointWalkParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		DWORD visible;
		if (this->visibility == eVISIBILITY_NEAR) {
			visible = model->flags | eMODELFLAG_OUTLINED;
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			visible = model->flags | eMODELFLAG_OUTLINED;
		} else if (this->visibility == eVISIBILITY_FADES) {
			visible = model->flags & ~eMODELFLAG_OUTLINED;
		} else {
			this->owner->flags |= FLAG_OUT_OF_VIEW;
			return;
		}
		model->flags = visible;
		this->owner->flags &= ~FLAG_OUT_OF_VIEW;
		if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
			g_missionGeometry->DrawTagMarker(this->tags[0]);
			g_missionGeometry->DrawTagMarker(this->tags[1]);
		}
		model->paintAmount[0] = this->tagFractions[0] + this->tagFractions[0];
		model->paintAmount[1] = this->tagFractions[1] + this->tagFractions[1];
		model->paintOffset[0] = this->tagOffsets[0];
		model->paintOffset[1] = this->tagOffsets[1];
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		if (this->owner->flags & FLAG_DRIVER_FIGHTS) {
			CLayeredModel * second = (CLayeredModel *)this->models[1];
			PopMatrix();
			PushMatrix();
			TranslateCoord(&this->place);
			RotateY(this->angles.y + DEG(180));
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
			if (!(this->owner->flags & FLAG_DRIVER_RISES)) {
				g_missionGeometry->DrawTagMarker(this->tags[2]);
			}
			second->layerAlpha[0] = this->bodyTagFraction;
			second->layerV[0] = this->bodyTagOffset;
			second->stage1VOffset = this->light;
			second->Draw(0, 0);
			PopMatrix();
			PushMatrix();
		}
		break;
	}
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		if ((this->visibility == eVISIBILITY_NEAR || this->visibility == eVISIBILITY_MIDDLE) && (phase == eDRAWPHASE_SHADOWINCR2 || phase == eDRAWPHASE_SHADOWDECR2)) {
			RotateY(this->owner->angles.y + DEG(180));
			RotateX(this->owner->angles.x);
			RotateZ(this->owner->angles.z);
			this->models[3]->Draw(0, 0);
		}
		break;
	}
}

// Address: 0x000EE4C0
void CTank::PlaceAtStart() {
	CPointWalker::PlaceAtStart();
	this->owner->angles.z = 0;
	this->owner->angles.x = 0;
	this->turretYaw = this->owner->angles.y;
	this->turretPitch = 0;
	this->owner->verticalSpeed = -0.01f;
	this->frames[0] = -1.0f;
	this->frames[1] = -1.0f;
	this->frames[2] = -1.0f;
	this->footFall[3] = -0.01f;
	this->footFall[2] = -0.01f;
	this->footFall[1] = -0.01f;
	this->footFall[0] = -0.01f;
	this->timer = 0;
	this->clip = this->animations[7];
	this->frame = 0.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		this->effects[0] = effects->CreateEffect(eEFFECT_TANK, NULL, NULL);
	}
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		this->effects[1] = effects->CreateEffect(eEFFECT_TANK, NULL, NULL);
	}
	memset(this->effects2, 0, sizeof(this->effects2));
}

// Address: 0x000EE5A0
void CTank::WaitForPlayer() {
	if (!g_frame) return;
	if (!g_missionGeometry->IsSphereInView(&this->viewSphere, this->params->goneDistance)) {
		this->owner->flags &= ~(eOBJECTFLAG_HIDDEN | eOBJECTFLAG_WAITS);
		this->state = this->count > 2 ? STATE_PATROL : STATE_AIM_TURRET;
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, TRUE);
		}
	}
}

// Address: 0x000EE600
void CTank::Patrol() {
	if (this->owner->playerDistance > this->record->attackRange) {
		CPointWalker::Patrol();
	} else {
		this->state = STATE_WATCH_PLAYER;
		this->AdjustSpeed(0.0f);
		this->WalkTowardPointXZ();
	}
	int headStep = TickWhole(TickRest(this, 140), 0x3C);
	this->turretYaw = g_missionGeometry->MoveAngleTowards(this->turretYaw, 0, headStep);
	this->turretPitch = g_missionGeometry->MoveAngleTowards(this->turretPitch, 0, headStep);
}

// Address: 0x000EE680
// Turns the model toward the player
void CTank::ShowDriver() {
	D3DVECTOR direction;
	direction.x = 0.0f;
	direction.y = 0.0f;
	direction.z = -1.0f;
	PushMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + DEG(180));
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->models[0]->Animate(this->pose, 0.0f);
	this->models[0]->LoadMeshMatrix(1);
	TransformVertex(&this->place, &g_tankPlaceOffset[0]);
	TransformNormal(&direction, &direction);
	PopMatrix();
	g_missionGeometry->TurnTowards(&this->angles.x, &direction, DEG(180));
	this->clip = this->animations[7];
	this->frame = 0.0f;
	this->frames[2] = 0.0f;
	this->record = &g_tankShootRecord;
	this->state = STATE_RISE_OUT;
}

// Address: 0x000EE780
void CTank::RiseOut() {
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->state = STATE_TURN_DRIVER_TO_PLAYER;
		this->clip = this->animations[8];
		this->stage = STAGE_NONE;
		this->frame = 0.0f;
		this->owner->flags &= ~FLAG_DRIVER_RISES;
	}
}

// Address: 0x000EE7E0
void CTank::TurnDriverToPlayer() {
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		D3DVECTOR place;
		D3DVECTOR direction;
		place.x = 0.0f;
		place.y = 0.0f;
		place.z = 0.0f;
		PushMatrix();
		TranslateCoord(&this->place);
		RotateX(this->angles.x);
		RotateZ(this->angles.z);
		TransformVertex(&place, &place);
		vDiff(&direction, &g_missionPlayer->playerPosition, &place);
		TransposeMatrix();
		TransformNormal(&direction, &direction);
		PopMatrix();
		int angle = ATan(direction.x, direction.z);
		this->angles.y = g_missionGeometry->MoveAngleTowards(this->angles.y, angle, TickWhole(TickRest(this, 141), DEG(3)));
	} else {
		AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE);
	}
}

// Address: 0x000EE8D0
void CTank::FinishFall() {
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->walkFrame = 0.0f;
		this->counter = 0;
		this->state = STATE_OVER;
		this->owner->speed = 0.0f;
		this->owner->flags |= eOBJECTFLAG_OVER;
		g_missionGeometry->ShowDefeatedCount();
	}
}

// Address: 0x000EE930
void CTank::StartCannon() {
	this->timer = this->record->windupFrames;
	this->stage = STAGE_FIRE_CANNON;
	this->repeatsLeft = this->record->repeats;
}

// Address: 0x000EE960
void CTank::FireCannon() {
	if (this->frames[0] >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[6], &this->frames[0], 0.5f * g_step, TRUE)) {
			this->frames[0] = -1.0f;
		}
	}
	if (this->frames[1] >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[2], &this->frames[1], 0.5f * g_step, TRUE)) {
			this->frames[1] = -1.0f;
		}
	}
	if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
		D3DVECTOR direction;
		vDiff(&direction, &g_missionPlayer->playerPosition, &this->owner->position);
		float distance = vNormalizedEx(&direction, &direction);
		if (60.0f > distance) {
			this->stage = STAGE_START_BARREL_SWING;
			return;
		}
		if (distance < this->record->attackRange) {
			int angles[3];
			D3DVECTOR facing;
			angles[0] = 0;
			angles[1] = this->owner->angles.y + this->turretYaw;
			angles[2] = 0;
			g_missionGeometry->DirectionFromAngles(angles, &facing);
			// the wait between throws counts frames
			if (g_frame && vDot(&direction, &facing) > 0.7f) {
				this->timer--;
				if (this->timer <= 0) {
					this->timer = this->record->intervalFrames;
					this->frames[0] = 0.0f;
					this->frames[1] = 0.0f;
					D3DVECTOR from;
					D3DVECTOR to;
					PushMatrix();
					TranslateCoord(&this->position);
					RotateY(this->owner->angles.y + DEG(180));
					RotateX(this->owner->angles.x);
					RotateZ(this->owner->angles.z);
					this->models[0]->Animate(this->pose, 0.0f);
					this->models[0]->LoadMeshMatrix(2);
					TransformVertex(&from, &g_tankBarrelPoints[0]);
					TransformVertex(&to, &g_tankBarrelPoints[1]);
					vSub(&to, &from);
					SpawnShot(NULL, &from, &to, eSHOT_TANKSHELL);
					this->owner->PlayEventSound(eENEMYSOUND_FIRE, &from);
					PopMatrix();
					this->repeatsLeft--;
					if (this->repeatsLeft == 0) {
						this->stage = STAGE_REARM;
						this->timer = this->record->rearmFrames;
					}
				}
			}
		} else {
			this->stage = STAGE_REARM;
			this->timer = this->record->rearmFrames;
		}
	} else {
		this->stage = STAGE_REARM;
		this->timer = 0x7FFFFFFF;
	}
}

// Address: 0x000EEBE0
void CTank::Rearm() {
	float * first = &this->frames[0];
	if (*first >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[6], first, 0.5f * g_step, TRUE)) {
			*first = -1.0f;
		}
	}
	float * second = &this->frames[1];
	if (*second >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[2], second, 0.5f * g_step, TRUE)) {
			*second = -1.0f;
		}
	}
	if (!g_frame) return;
	this->timer--;
	if (this->timer <= 0) {
		this->stage = STAGE_NONE;
		*first = -1.0f;
		*second = -1.0f;
	}
}

// Address: 0x000EEC90
void CTank::StartBarrelSwing() {
	if (this->frames[0] >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[6], &this->frames[0], 0.5f * g_step, TRUE)) {
			this->frames[0] = -1.0f;
		}
	}
	if (this->frames[1] >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[2], &this->frames[1], 0.5f * g_step, TRUE)) {
			this->frames[1] = -1.0f;
		}
	}
	this->timer = 0;
	this->stage = STAGE_SWING_BARREL;
	this->swayAngle = 0;
	this->swayStep = DEG(1.5);
}

// Address: 0x000EED40
void CTank::SwingBarrel() {
	if (this->frames[0] >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[6], &this->frames[0], 0.5f * g_step, TRUE)) {
			this->frames[0] = -1.0f;
		}
	}
	if (this->frames[1] >= 0.0f) {
		if (AdvanceMotionFrame(this->animations[2], &this->frames[1], 0.5f * g_step, TRUE)) {
			this->frames[1] = -1.0f;
		}
	}
	if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
		D3DVECTOR direction;
		vDiff(&direction, &g_missionPlayer->playerPosition, &this->owner->position);
		float distance = vNormalizedEx(&direction, &direction);
		if (distance < 60.0f) {
			if (this->timer > 120) {
				int sway = TickWhole(TickRest(this, 142), 0x111);
				if (this->swayStep < 0) {
					sway = -sway;
				}
				this->swayAngle += sway;
				this->turretYaw += sway;
				if (this->swayAngle > DEG(60)) {
					this->swayStep = -DEG(1.5);
				} else if (this->swayAngle < -DEG(60)) {
					this->swayStep = DEG(1.5);
				}
			} else if (g_frame) {
				this->timer++;
			}
		} else {
			this->stage = STAGE_NONE;
		}
	} else {
		this->stage = STAGE_REARM;
		this->timer = 0x7FFFFFFF;
	}
}

// Address: 0x000EEEA0
void CTank::StartShooting() {
	this->timer = this->record->windupFrames;
	this->stage = STAGE_SHOOT_AT_PLAYER;
	this->repeatsLeft = this->record->repeats;
	this->frame = 0.0f;
}

// Address: 0x000EEED0
// Poses the probes and the collision objects
void CTank::PoseCollision() {
	if (this->owner->speed == 0.0f && this->owner->verticalSpeed == 0.0f) {
		for (int i = 0; i < 4; i++) {
			this->floors[i].results.objectResultCnt = 0;
			this->floors[i].results.stageResultCnt = 0;
		}
		this->sphereQueries[0].results = NULL;
	} else {
		for (UINT i = 0; i < 4; i++) {
			TransformVertex(&this->corners[i], &g_tankFloorTop[i]);
			TransformVertex(&this->corners[i + 4], &g_tankFloorBottom[i]);
			g_collisionManager.makeAABB(&this->floors[i].bounds, &this->corners[i], 1, 8.0f);
			g_collisionManager.addQuery(&this->floors[i], this->owner->m_ActID);
		}
	}
	g_collisionManager.MoveObjectCollision(this->collision, this->pose, 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
	ObjectGrindPathNode * object = g_collisionManager.FindGrindPathNode(this->rail);
	if (object != NULL) {
		PushMatrix();
		this->models[0]->LoadMeshMatrix(2);
		TransformVertex(&object->nodes[0][0].pos, &g_tankRailPoints[0]);
		TransformVertex(&object->nodes[0][1].pos, &g_tankRailPoints[1]);
		object->nodes[1][0].pos = object->nodes[0][0].pos;
		object->nodes[1][1].pos = object->nodes[0][1].pos;
		g_collisionManager.PathBounds(&object->bounds, object->nodes[0], object->nodeCnt);
		PopMatrix();
	}
	if (this->stage != STAGE_SWING_BARREL && this->stage != STAGE_START_BARREL_SWING) {
		return;
	}
	PushMatrix();
	this->models[0]->LoadMeshMatrix(2);
	TranslateCoord(&g_tankChainStart[0]);
	ColliderSphereQuery * query = &this->sphereQueries[1];
	for (int i = 4; i != 0; i--) {
		TranslateZ(-6.0f);
		g_collisionManager.TransformSphereCollider(query->collider, &g_tankProbe);
		if (this->stage == STAGE_SWING_BARREL) {
			g_collisionManager.addColliderSphereQuery(query);
		}
		query++;
	}
	PopMatrix();
}

// Address: 0x000EF0E0
// Each of the four foot probes takes the height of the nearest contact below its corner (footFall), or lets the
// foot fall. A foot without a contact follows the one next to it. The middle of the two pairs, pushed by the contact
// normals, gives the new position, and the owner's angles follow the slope.
void CTank::FollowFloor() {
	SegmentHits lists;
	D3DVECTOR back;
	D3DVECTOR front;
	D3DVECTOR slope;
	int onFloor[4];
	D3DVECTOR sum;
	UINT count;
	D3DVECTOR feet[4];
	UINT i;
	if (this->owner->speed == 0.0f && this->owner->verticalSpeed == 0.0f) {
		return;
	}
	sum.x = 0.0f;
	memset(&sum.y, 0, 2 * sizeof(float));
	count = 0;
	for (i = 0; i < 4; i++) {
		onFloor[i] = 0;
		void * found;
		if ((this->floors[i].results.stageResultCnt > 0 || this->floors[i].results.objectResultCnt > 0) &&
			g_collisionManager.TraceSphere(&this->floors[i].results, &this->corners[i], 8.0f, &lists, eSURFACEMASK_ALL, -1)) {
			BOOL second = this->FindHitWithFlags(&lists, &found, eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_SLIDE | eSURFACE_ENEMYFLOOR);
			if (found != NULL) {
				float height;
				if (!second) {
					SegmentStageHit * stage = (SegmentStageHit *)found;
					vSum(&feet[i], &this->corners[i + 4], &stage->offset);
					height = stage->offset.y;
				} else {
					SegmentObjectHit * object = (SegmentObjectHit *)found;
					vSum(&feet[i], &this->corners[i + 4], &object->offset);
					height = object->offset.y;
				}
				this->footFall[i] = height;
				onFloor[i] = 1;
				if (height > this->params->fallStep) {
					this->footFall[i] = this->params->fallStep;
				}
			}
			second = this->FindHitWithFlags(&lists, &found, eSURFACE_WALL | eSURFACE_WALLRIDE);
			if (found != NULL) {
				if (!second) {
					vAdd(&sum, &((SegmentStageHit *)found)->offset);
				} else {
					vAdd(&sum, &((SegmentObjectHit *)found)->offset);
				}
				count++;
			}
		}
		if (onFloor[i] == 0) {
			feet[i] = this->corners[i + 4];
			feet[i].y += this->footFall[i] * g_step;
			this->footFall[i] = this->footFall[i] - this->params->fallStep * g_step;
			if (this->footFall[i] < -KMH(50)) {
				this->footFall[i] = -KMH(50);
			}
		}
	}
	if (onFloor[2] && onFloor[3]) {
		float diff = feet[2].y - feet[3].y;
		if (onFloor[0]) {
			if (onFloor[1] && diff >= 0.0f) {
				feet[0].y = feet[1].y + diff;
			} else {
				feet[1].y = feet[0].y - diff;
			}
		} else if (onFloor[1]) {
			feet[0].y = feet[1].y + diff;
		} else {
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			diff *= 0.5f;
			feet[0].y = middle + diff;
			feet[1].y = middle - diff;
		}
	} else if (onFloor[0] && onFloor[1]) {
		float diff = feet[0].y - feet[1].y;
		if (onFloor[2]) {
			feet[3].y = feet[2].y - diff;
		} else if (onFloor[3]) {
			feet[2].y = diff + feet[3].y;
		} else {
			float middle = (feet[3].y + feet[2].y) * 0.5f;
			diff *= 0.5f;
			feet[2].y = middle + diff;
			feet[3].y = middle - diff;
		}
	} else if (!onFloor[2] && !onFloor[3]) {
		if (!onFloor[0] && !onFloor[1]) {
			float half = (feet[2].y - feet[3].y);
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			half *= 0.5f;
			feet[0].y = middle + half;
			feet[1].y = middle - half;
		} else {
			float half = (feet[0].y - feet[1].y);
			float middle = (feet[3].y + feet[2].y) * 0.5f;
			half *= 0.5f;
			feet[2].y = middle + half;
			feet[3].y = middle - half;
		}
	} else {
		float diff = feet[2].y - feet[3].y;
		if (onFloor[0]) {
			feet[1].y = feet[0].y - diff;
		} else if (onFloor[1]) {
			feet[0].y = diff + feet[1].y;
		} else {
			float middle = (feet[0].y + feet[1].y) * 0.5f;
			diff *= 0.5f;
			feet[0].y = middle + diff;
			feet[1].y = middle - diff;
		}
	}
	vLerp(&back, &feet[2], &feet[3], 0.5f);
	vLerp(&front, &feet[0], &feet[1], 0.5f);
	vLerp(&this->position, &front, &back, 0.375f);
	vSub(&front, &back);
	if (count > 0) {
		vProd(&sum, &sum, 1.0f / (float)count);
		// the per-frame push limit, scaled per tick
		if (vNorm(&sum) > KMH(60) * g_step) {
			vMultNorm(&sum, &sum, KMH(60) * g_step);
		}
		vAdd(&this->position, &sum);
	}
	vDiff(&this->direction, &this->position, &this->owner->position);
	// fall per frame
	this->owner->verticalSpeed = (this->position.y - this->owner->position.y) / g_step;
	if (this->owner->verticalSpeed > 0.0f) {
		this->owner->verticalSpeed = 0.0f;
	}
	if (this->owner->verticalSpeed < -KMH(50)) {
		this->owner->verticalSpeed = -KMH(50);
	}
	this->owner->position = this->position;
	g_missionGeometry->TurnTowards(&this->owner->angles.x, &front, TickWhole(TickRest(this, 143), (float)this->params->maxTurn));
	vDiff(&slope, &feet[2], &feet[3]);
	PushIdentityMatrix();
	RotateX(-this->owner->angles.x);
	RotateY(-this->owner->angles.y);
	TransformNormal(&slope, &slope);
	PopMatrix();
	this->owner->angles.z = -ATan(slope.y, slope.x);
}

// Address: 0x000EF5F0
void CTank::TurnTurretToPlayer() {
	D3DVECTOR place;
	D3DVECTOR direction;
	place.x = 0.0f;
	place.y = 18.0f;
	place.z = 0.0f;
	PushIdentityMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->owner->angles.y + DEG(180));
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	TransformVertex(&place, &place);
	vDiff(&direction, &g_missionPlayer->playerPosition, &place);
	TransposeMatrix();
	TransformNormal(&direction, &direction);
	PopMatrix();
	int turn = (short)(ATan(direction.x, direction.z) - DEG(180));
	int headStep = TickWhole(TickRest(this, 144), 0x3C);
	if (turn != this->turretYaw) {
		this->turretYaw = (short)g_missionGeometry->MoveAngleTowards(this->turretYaw, turn, headStep);
		if (!g_frame) {
			// the turn sound updates once a frame
		} else if (this->owner->IsSoundHandlePlaying(this->handles[2])) {
			this->owner->MoveSoundHandle(this->handles[2], &this->owner->position);
		} else {
			this->handles[2] = this->owner->PlayEventSound(eENEMYSOUND_TURRETTURNS, &this->owner->position);
		}
	} else {
		this->owner->StopSoundHandle(&this->handles[2]);
	}
	int tilt;
	if (direction.y > 0.0f) {
		tilt = ATan(direction.y, FSqrt(direction.x * direction.x + direction.z * direction.z));
		if (tilt > DEG(15)) {
			tilt = DEG(15);
		}
	} else if (direction.y < 0.0f) {
		tilt = ATan(direction.y, FSqrt(direction.x * direction.x + direction.z * direction.z));
		if (tilt < -DEG(3.8)) {
			tilt = -DEG(3.8);
		}
	} else {
		tilt = 0;
	}
	this->turretPitch = g_missionGeometry->MoveAngleTowards(this->turretPitch, tilt, headStep);
}

// Address: 0x000EF7C0
void CTank::SetGunSoundsPlaying(int enabled) {
	if (enabled != 0) {
		if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
			this->owner->MoveSoundHandle(this->gunSound, &this->place);
		} else {
			this->gunSound = this->owner->PlayEventSound(eENEMYSOUND_GUN, &this->place);
		}
		if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
			this->owner->MoveSoundHandle(this->secondGunSound, &this->place);
			return;
		}
		this->secondGunSound = this->owner->PlayEventSound(eENEMYSOUND_GUNHITS, &this->place);
	} else {
		if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
			this->owner->StopSoundHandle(&this->gunSound);
		}
		if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
			this->owner->StopSoundHandle(&this->secondGunSound);
		}
	}
}

// Address: 0x000EF890
void __cdecl MakeTank(CMissionObject * owner, MissionRecord * record) {
	owner->flags |= eOBJECTFLAG_TAGGABLE;
	CTank * machine = new CTank(owner);
	machine->owner = owner;
	machine->params = &g_tankParams;
	machine->record = &g_tankCannonRecord;
	machine->count = record->count;
	machine->points = (WalkPoint *)record->data;
	owner->walker = machine;
	owner->firstMember = NULL;
	owner->m_ActFlag = (eACTFLAG)(eACTFLAG_SORTED1 | eACTFLAG_SHADOW2);
	owner->playEventSound = PlayTankSound;
}

// Address: 0x000EF940
CTank::~CTank() {
	this->owner->StopSoundHandle(&this->handles[0]);
	this->owner->StopSoundHandle(&this->handles[1]);
	this->owner->StopSoundHandle(&this->handles[2]);
	if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
		this->owner->StopSoundHandle(&this->gunSound);
	}
	if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
		this->owner->StopSoundHandle(&this->secondGunSound);
	}
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->DeleteEffect(this->effects[0]);
		effects->DeleteEffect(this->effects[1]);
		for (int i = 0; i < 4; i++) {
			if (this->effects2[i] != 0) {
				effects->DeleteEffect(this->effects2[i]);
			}
		}
	}
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tags[0] != -1) {
		g_lpTagManager.RemoveTag(this->tags[0]);
	}
	if (this->tags[1] != -1) {
		g_lpTagManager.RemoveTag(this->tags[1]);
	}
	if (this->tags[2] != -1) {
		g_lpTagManager.RemoveTag(this->tags[2]);
	}
	if (this->rail != -1) {
		g_collisionManager.RemoveRail(this->rail);
	}
	if (this->collision != NULL) {
		g_collisionManager.RemoveObject(this->collision);
	}
	for (int i = 1; i < 5; i++) {
		if (this->sphereQueries[i].collider != NULL) {
			g_collisionManager.freeCollider(this->sphereQueries[i].collider);
		}
	}
	if (this->collider != NULL) {
		g_collisionManager.freeCollider(this->collider);
	}
	FreeAnimation(this->pose);
}

// Address: 0x000EFB20
void CTank::UpdatePose() {
	if (this->stage == STAGE_NONE) {
		D3DVECTOR direction;
		vDiff(&direction, &g_missionPlayer->playerPosition, &this->owner->position);
		float distance = vNormalizedEx(&direction, &direction);
		if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
			if (60.0f > distance) {
				this->stage = STAGE_START_BARREL_SWING;
			} else if (distance < this->record->attackRange) {
				int angles[3];
				D3DVECTOR facing;
				angles[0] = 0;
				angles[1] = this->owner->angles.y + this->turretYaw;
				angles[2] = 0;
				g_missionGeometry->DirectionFromAngles(angles, &facing);
				if (vDot(&direction, &facing) > 0.7f) {
					this->stage = STAGE_START_CANNON;
				}
			}
		} else if (distance < this->record->attackRange) {
			int angles[3];
			D3DVECTOR facing;
			angles[0] = 0;
			angles[1] = this->angles.y;
			angles[2] = 0;
			g_missionGeometry->DirectionFromAngles(angles, &facing);
			if (vDot(&direction, &facing) > 0.7f) {
				this->stage = STAGE_START_SHOOTING;
			}
		}
	} else {
		(this->*g_tankStates[11 + this->stage])();
	}
	this->PoseTank();
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateY(this->owner->angles.y + DEG(180));
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->models[0]->Animate(this->pose, 0.0f);
	this->PoseCollision();
	UINT flags = this->owner->flags;
	if (g_frame && !(flags & eOBJECTFLAG_WAITS) && (flags & eOBJECTFLAG_TAGGABLE)) {
		if (this->tags[0] != -1) {
			if (this->owner->playerDistance < 200.0f) {
				g_lpTagManager.SetTagActive(this->tags[0], TRUE);
				g_missionGeometry->RefreshTagPosition(this->tags[0]);
			} else {
				g_lpTagManager.SetTagActive(this->tags[0], FALSE);
			}
		}
		if (this->tags[1] != -1) {
			if (this->owner->playerDistance < 200.0f) {
				g_lpTagManager.SetTagActive(this->tags[1], TRUE);
				g_missionGeometry->RefreshTagPosition(this->tags[1]);
			} else {
				g_lpTagManager.SetTagActive(this->tags[1], FALSE);
			}
		}
		flags = this->owner->flags;
		if ((flags & FLAG_DRIVER_FIGHTS) && !(flags & FLAG_DRIVER_RISES) && this->tags[2] != -1) {
			PushIdentityMatrix();
			TranslateCoord(&this->place);
			RotateY(this->angles.y + DEG(180));
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
			if (this->owner->playerDistance < 200.0f) {
				g_lpTagManager.SetTagActive(this->tags[2], TRUE);
				g_missionGeometry->RefreshTagPosition(this->tags[2]);
			} else {
				g_lpTagManager.SetTagActive(this->tags[2], FALSE);
			}
			PopMatrix();
		}
	}
	if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
		D3DVECTOR4 vertex;
		TransformVertex((D3DVECTOR *)&vertex, &g_tankEffectPlaces[0]);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->SetPosition(this->effects[0], (D3DVECTOR *)&vertex);
		}
		TransformVertex((D3DVECTOR *)&vertex, &g_tankEffectPlaces[1]);
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->SetPosition(this->effects[1], (D3DVECTOR *)&vertex);
		}
		if (!g_frame) {
			// sounds update once a frame
		} else if (this->owner->playerDistance < 300.0f) {
			if (this->state != STATE_PATROL) {
				this->owner->StopSoundHandle(&this->handles[0]);
				if (this->owner->IsSoundHandlePlaying(this->handles[1])) {
					this->owner->MoveSoundHandle(this->handles[1], &this->owner->position);
				} else {
					this->handles[1] = this->owner->PlayEventSound(eENEMYSOUND_WALK, &this->owner->position);
				}
			} else {
				this->owner->StopSoundHandle(&this->handles[1]);
				if (this->owner->IsSoundHandlePlaying(this->handles[0])) {
					this->owner->MoveSoundHandle(this->handles[0], &this->owner->position);
				} else {
					this->handles[0] = this->owner->PlayEventSound(eENEMYSOUND_WALK, &this->owner->position);
				}
			}
		} else {
			this->owner->StopSoundHandle(&this->handles[0]);
			this->owner->StopSoundHandle(&this->handles[1]);
		}
		PopMatrix();
	} else {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->DeleteEffect(this->effects[0]);
		}
		effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->DeleteEffect(this->effects[1]);
		}
		this->owner->StopSoundHandle(&this->handles[0]);
		this->owner->StopSoundHandle(&this->handles[1]);
		this->owner->StopSoundHandle(&this->handles[2]);
		PopMatrix();
	}
}

// Address: 0x000EFFF0
// Slot 9. In the first part of the fight (flag 0x2000000 clear) tags 0 and 1 must both be hit to start the second
// part, where tag 2 ends the fight.
void CTank::UpdateContacts() {
	this->FollowFloor();
	// the tags and points update once a frame
	if (!g_frame) return;
	UINT flags = this->owner->flags;
	if (!(flags & eOBJECTFLAG_BEATEN)) {
		if (flags & eOBJECTFLAG_TAGGABLE) {
			if (!(flags & FLAG_DRIVER_FIGHTS)) {
				UINT touched = 0;
				if (g_missionGeometry->CheckTagPainted(&this->tags[0], &this->tagOffsets[0], &this->tagFractions[0])) {
					touched = 1;
				}
				if (g_missionGeometry->CheckTagPainted(&this->tags[1], &this->tagOffsets[1], &this->tagFractions[1])) {
					touched++;
				}
				if (touched >= 2) {
					this->owner->flags |= FLAG_DRIVER_FIGHTS | FLAG_DRIVER_RISES;
					this->state = STATE_WATCH_PLAYER;
					this->stage = STAGE_REARM;
					this->timer = 0x7FFFFFFF;
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						D3DVECTOR4 vertex;
						PushMatrix();
						TranslateCoord(&this->owner->position);
						RotateY(this->owner->angles.y + DEG(180));
						RotateX(this->owner->angles.x);
						RotateZ(this->owner->angles.z);
						D3DVECTOR * corner = g_tankEffectPoints;
						int * handle = this->effects2;
						int n = 4;
						do {
							TransformVertex((D3DVECTOR *)&vertex, corner);
							*handle = effects->CreateEffect(eEFFECT_TANKSTOP, (D3DVECTOR *)&vertex, NULL);
							handle++;
							corner++;
							n--;
						} while (n != 0);
						PopMatrix();
					}
					this->owner->PlayEventSound(eENEMYSOUND_TANKSTOPS, &this->owner->position);
				}
			} else if (g_missionGeometry->CheckTagPainted(&this->tags[2], &this->bodyTagOffset, &this->bodyTagFraction)) {
				this->clip = this->animations[10];
				this->frame = 0.0f;
				this->owner->flags |= eOBJECTFLAG_BEATEN;
				this->owner->CountDefeated(1);
				this->state = STATE_FINISH_FALL;
				this->stage = STAGE_REARM;
				this->timer = 0x7FFFFFFF;
				this->releasePoint = 1;
				this->owner->PlayEventSound(eENEMYSOUND_BEATEN, &this->place);
			}
		}
		AddMapObject(this->owner->kind, &this->owner->position);
		if (this->point != -1) {
			D3DVECTOR position;
			if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
				position = this->owner->position;
			} else {
				position = this->place;
			}
			position.y = position.y + 10.0f;
			g_pointRegistry.SetPointPosition(this->point, &position);
		}
	}
}

// Address: 0x000F0260
// Stops. In the first part of the fight it then waits for the player to leave its range, in the second goes to state
// 5.
void CTank::WatchPlayer() {
	if (this->owner->speed > 0.0f) {
		this->AdjustSpeed(0);
		this->WalkTowardPointXZ();
	}
	if (!(this->owner->flags & FLAG_DRIVER_FIGHTS)) {
		this->TurnTurretToPlayer();
		if (this->owner->playerDistance > this->record->attackRange) {
			this->ChooseWalkDirection();
			this->state = STATE_PATROL;
			this->counter = 0;
		}
	} else if (this->owner->speed <= 0.0f) {
		this->state = STATE_SHOW_DRIVER;
	}
}

// Address: 0x000F02F0
void CTank::AimTurret() {
	if (this->owner->playerDistance < this->record->attackRange) {
		this->TurnTurretToPlayer();
	}
}

// Address: 0x000F0310
// Stage 7 (state table entry 18): attack of the second part. While the player is in range and in front, shoots each
// time the timer runs out (flag 0x1000000, a sound and an effect) until the record's repeats are used up. Out of
// range or with flag 0x2000 it goes to stage 8.
void CTank::ShootAtPlayer() {
	if (this->owner->flags & FLAG_DRIVER_SHOOTS) {
		AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE);
		if (g_frame) this->SetGunSoundsPlaying(1);
	} else {
		if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
			this->owner->StopSoundHandle(&this->gunSound);
		}
		if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
			this->owner->StopSoundHandle(&this->secondGunSound);
		}
	}
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		D3DVECTOR direction;
		vDiff(&direction, &g_missionPlayer->playerPosition, &this->owner->position);
		float distance = vNormalizedEx(&direction, &direction);
		if (distance < this->record->attackRange) {
			int angles[3];
			D3DVECTOR facing;
			angles[0] = 0;
			angles[1] = this->angles.y;
			angles[2] = 0;
			g_missionGeometry->DirectionFromAngles(angles, &facing);
			// the wait between shots counts frames
			if (g_frame && vDot(&direction, &facing) > 0.7f) {
				if (--this->timer <= 0) {
					this->timer = this->record->intervalFrames;
					this->owner->flags |= FLAG_DRIVER_SHOOTS;
					D3DVECTOR target;
					target = g_missionPlayer->olderPositionCopy;
					D3DVECTOR muzzle;
					PushMatrix();
					TranslateCoord(&this->place);
					RotateY(this->angles.y + DEG(180));
					RotateX(this->angles.x);
					RotateZ(this->angles.z);
					this->models[1]->Animate(this->clip, this->frame);
					this->models[1]->LoadMeshMatrix(eBONE_RIGHTHAND);
					TransformVertex(&muzzle, &g_tankMuzzlePoints[0]);
					PopMatrix();
					target.y = target.y + 5.0f;
					vSub(&target, &muzzle);
					SpawnShot(NULL, &muzzle, &target, eSHOT_RIFLE);
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						// a defect: the gun's matrix is popped by now, so the flash
						// doesn't point along the barrel
						TransformVertex(&target, &g_tankMuzzlePoints[1]);
						vSub(&target, &muzzle);
						effects->CreateEffect(eEFFECT_MUZZLEFLASH, &muzzle, &target);
					}
					if (--this->repeatsLeft == 0) {
						this->stage = STAGE_END_SHOOTING;
						this->timer = this->record->rearmFrames;
					}
				}
			}
		} else {
			this->stage = STAGE_END_SHOOTING;
			this->timer = this->record->rearmFrames;
		}
	} else {
		this->stage = STAGE_END_SHOOTING;
		this->timer = 0x7FFFFFFF;
	}
}

// Address: 0x000F05C0
// Stage 8 (state table entry 19): stops the attack and its sounds, waits for the timer and goes back to stage 0
void CTank::EndShooting() {
	this->owner->flags &= ~FLAG_DRIVER_SHOOTS;
	AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE);
	if (this->owner->IsSoundHandlePlaying(this->gunSound)) {
		this->owner->StopSoundHandle(&this->gunSound);
	}
	if (this->owner->IsSoundHandlePlaying(this->secondGunSound)) {
		this->owner->StopSoundHandle(&this->secondGunSound);
	}
	if (g_frame && --this->timer <= 0) {
		this->stage = STAGE_NONE;
		this->frames[0] = -1.0f;
		this->frames[1] = -1.0f;
	}
}
