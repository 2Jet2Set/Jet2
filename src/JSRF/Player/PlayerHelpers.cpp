// CompileFlags: /Ogityb2 /GF /GX /Gy
/* CPlayer: construction, per-tick update, drawing, and path and contact geometry. Also CSprayTagTimer and
CPlayerStandIn. */

#include <string.h>
#include "PlayerHelpers.hpp"
#include "../Files/WidePeople.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "PlayerTick.hpp"
#include "../Stage/Flood.hpp"
#include "../Hud/CStaminaGauge.hpp"
#include "../Hud/CCanCounter.hpp"

extern void HostLog(const char * format, ...);
extern "C" int HostFreeLook(void);   // host/window.cpp
BOOL NetGhostIs(const CPlayer * player);   // NetGhost.cpp: whether this is the stand-in of another online player
void NetGhostPose(CPlayer * player);
void NetGhostMeet(CPlayer * player);
void NetGhostNameplate(CPlayer * player);
void NetGhostPlainModels(CPlayer * player);
int StatSource(UINT character);   // Menu/CCharacterSelectOverlay.cpp
PlayerStats * NormalStats(UINT character, PlayerStats * file, BOOL mapped);   // NormalStats.cpp
extern "C" int HostNetState(void);   // host/online.cpp, 3 in the online world
int NetGhostIndex(const CPlayer * player);
extern "C" void HostSkinOwner(int ghost);   // host/skins.cpp

// Takes v from the range (n, x) to the range (nv, xv), in place; all four are graphics settings.
#define GS_LERP(v, n, x, nv, xv) { v -= GS(n); v /= GS(x) - GS(n); v = v * (GS(xv) - GS(nv)) + GS(nv); }

// Scales a vector in place; s is worked out for each component.
#define VSCALE(v, s) { (v).x = (v).x * (s); (v).y = (v).y * (s); (v).z = (v).z * (s); }

typedef char CPlayerSizeCheck[sizeof(CPlayer) == 0x1178 ? 1 : -1];

// Address: 0x00084200
// Built by CPlayerInput from its mission manager slot
CPlayer::CPlayer(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, PlayerSetup * slot)
	: CPlayerBase(lpParent, ActID, Flags) {
	this->m_dwDrawChildMask = 4;
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_OPAQUE2 | eACTFLAG_SORTED3 | eACTFLAG_SHADOW1 | eACTFLAG_REFLECTED);
	this->controllerIndex = slot->controllerIndex;
	this->team = slot->team;
	this->charID = slot->charId & 0xFFFF;   // the files may be another player's own model (NetGhost.cpp)
	this->cameraActID = slot->cameraActID;
	this->params = &g_playerParams;

	PlayerStatsBlock * stats = (PlayerStatsBlock *)FileGet(eFILETYPE_CURRENT_PLAYER, slot->charId, ePLAYERDATA_STATS, 0);
	this->probePoints = stats->probePoints;
	this->colliderSphereTemplate = WideBuildPlayerSphere(stats);
	int net = HostNetState();
	int source = this->controllerIndex == 0 ? StatSource(this->charID) : -1;
	BOOL mapped = source >= 0;
	if (net == 3 && !mapped) source = this->charID;
	this->characterStats = this->stats = source >= 0 ? NormalStats(source, &stats->stats, mapped) : &stats->stats;
#ifdef JET2_TESTS
	if (mapped) {
		HostLog("mapped stats character=%d source=%d stamina=%d cans=%d cornering=%d", this->charID, source,
			(int)this->stats->maxStamina, (int)this->stats->maxCans, (int)this->stats->move[0].cornering);
	}
#endif
	this->animationParts = stats->animationParts;
	this->attachPoints = stats->attachPoints;
	this->parts = stats->parts;
	PlayerTables * tables = (PlayerTables *)FileGet(eFILETYPE_CURRENT_PLAYER, slot->charId, ePLAYERDATA_TABLES, 0);
	this->popupTable = tables->popupTable;
	this->comboStarts = tables->comboStarts;
	this->backTagCorners = tables->backTagCorners;
	this->grindPathRows = tables->grindPathRows;
	this->frameFlagLists = WideBuildFrameFlags(tables);
	this->LoadCharacterFiles(slot->charId);

	this->frameCounter = 0;
	this->randomSeed = 1;
	this->rank = 1;
	this->lap = 0;
	this->finished = 0;
	this->finishTime = 0;
	this->cameraRegionActive = 0;
	this->cameraRegionMode = eCAMERAREGION_FIXED;
	this->cameraRegionPosition.x = 0.0f;
	this->cameraRegionPosition.y = 0.0f;
	this->cameraRegionPosition.z = 0.0f;
	memset(&this->cameraRegionPlane, 0, sizeof(this->cameraRegionPlane));
	this->teleported = 0;
	this->lookingAround = 0;
	this->standingIdle = 0;
	this->cansMax = this->stats->maxCans;
	this->staminaMax = this->stats->maxStamina;
	this->dead = FALSE;
	this->cans = 0;
	this->heldItem = ITEM_NONE;
	this->stamina = this->staminaMax;
	if (this->controllerIndex == 0 && this->cameraActID != eACTID_NOTINDEXED) {
		this->cans = g_lpActMan->GetGlobal(eGLOBAL_SAVEDCANCOUNT);
		if (this->cans > this->cansMax) {
			this->cans = this->cansMax;
		}
		if ((int)g_lpActMan->GetGlobal((eGLOBAL)(this->charID + eGLOBAL_STAMINA_BASE)) != -1) {
			this->stamina = g_lpActMan->GetGlobal((eGLOBAL)(this->charID + eGLOBAL_STAMINA_BASE));
			if (mapped && this->stamina > this->staminaMax) this->stamina = this->staminaMax;
		}
		if (this->stamina == 0) {
			this->stamina = 1;
		}
	}
	this->score = 0;
	this->maxSkateSpeed = this->stats->move[0].maxSkateSpeed;
	this->CreateCurves();

	new CPlayerEffects(this, eACTID_NOTINDEXED, eACTFLAG_NONE);
	if (GetMissionEffects() & eMISSIONEFFECT_WIND) {
		new CWindEffect(this, eACTID_NOTINDEXED, eACTFLAG_NONE);
	}
	if (GetMissionEffects() & eMISSIONEFFECT_SKATERIBBON) {
		new CSkateRibbon(this, eACTID_NOTINDEXED, eACTFLAG_NONE);
	}
	if (GetMissionEffects() & eMISSIONEFFECT_WALLRIDERIBBON) {
		new CWallrideRibbon(this, eACTID_NOTINDEXED, eACTFLAG_NONE);
	}

	this->portalMember = g_PortalManager.AddMember();
	this->teleporterMember = g_TeleporterManager.AddMember();
	this->planeRegionMember = g_PlaneRegionManager.AddMember();
	this->planeRegionMember->controllerIndex = this->controllerIndex;
	this->boxRegionMember = g_BoxRegionManager.AddMember();
	this->boxRegionMember->kind = 0;
	this->boxRegionMember->id = 0;
	this->talkTrigger.index = 0;
	this->routeSectionMember = (void *)g_routeSectionManager.AddMember(this->controllerIndex, this->team);
	this->exitNameRegionMember = g_ExitNameRegionManager.AddMember();
	this->racePathMember = g_RacePathManager.addMember(1);
	this->racePlaneCrossed = 0;
	this->wrongWayShown = 0;
	this->wrongWayFrames = 0;
	this->cameraRegionMember = g_CameraRegionManager.AddMember();
	this->deathWarpMember = g_DeathWarpManager.AddMember();
	this->challengeRegionMember = g_ChallengeRegionManager.AddMember(this->controllerIndex);
	this->commonSfxFileID = (UINT)(size_t)FileGet(eFILETYPE_CURRENT_PLAYER, slot->charId, ePLAYERDATA_COMMONSFXFILE, 0);
	this->playerSfxFileID = (UINT)(size_t)FileGet(eFILETYPE_CURRENT_PLAYER, slot->charId, ePLAYERDATA_SFXFILE, 0);
	this->ownLockOnPoint = g_pointRegistry.AddPoint(ePOINTTYPE_PLAYER, FALSE, this->m_ActID, this->team);
	new CPointSprite(this, eACTID_NOTINDEXED, eACTFLAG_NONE, this->ownLockOnPoint);

	this->sphereQuery.collider = this->colliderSphere1 = g_collisionManager.createColliderSphere(this->colliderSphereTemplate);
	this->colliderCylinderTemplate = &g_PlayerColliderCylinderTemplate;
	ColliderCylinder * cylinder = g_collisionManager.createColliderCylinder(&g_PlayerColliderCylinderTemplate);
	this->contactController = -1;
	this->contactTeam = -1;
	this->colliderCylinder1 = cylinder;
	this->cylinderQuery.collider = cylinder;
	this->cylinderQuery.mask1 = 0x800;
	this->cylinderQuery.mask2 = (1 << eCOLLIDERTYPE_ENEMY) | (1 << eCOLLIDERTYPE_MANIKIN);
	memset(&this->tagQuery, 0, sizeof(this->tagQuery));
	memset(&this->talkTrigger, 0, sizeof(this->talkTrigger));
	this->tagSizeShown = 0;
	this->markTargetShown = 0;
	this->grindLoopKind = 0;
	this->grindLoopSound = -1;
	this->boostLoopSound = -1;
	this->tiredLoopSound = -1;
	this->fallVoice = -1;
	this->slideLoopSound = -1;
	this->ResetAtStart(slot->member, slot->willPlayVictoryDance);
	if (this->cameraActID >= 0) {
		new PlayerCamera(this, this->cameraActID, eACTFLAG_CAMERA, slot);
	}

	// The tag on the player's back: one part whose shape is two corners from the character file, each repeated three
	// times
	this->region = (UINT)-1;
	this->hasBackTag = slot->hasBackTag;
	if (this->hasBackTag != 0) {
		this->backTag = (TagData *)operator new(sizeof(TagData) + sizeof(TagMarkSource));
		this->backTag->marks = (TagMarkSource *)(this->backTag + 1);
		this->backTag->marks->volume.points[0].x = this->backTagCorners[0].x;
		this->backTag->marks->volume.points[0].y = this->backTagCorners[0].y;
		this->backTag->marks->volume.points[0].z = this->backTagCorners[0].z;
		this->backTag->marks->volume.points[1].x = this->backTagCorners[0].x;
		this->backTag->marks->volume.points[1].y = this->backTagCorners[0].y;
		this->backTag->marks->volume.points[1].z = this->backTagCorners[0].z;
		this->backTag->marks->volume.points[2].x = this->backTagCorners[0].x;
		this->backTag->marks->volume.points[2].y = this->backTagCorners[0].y;
		this->backTag->marks->volume.points[2].z = this->backTagCorners[0].z;
		this->backTag->marks->volume.points[3].x = this->backTagCorners[1].x;
		this->backTag->marks->volume.points[3].y = this->backTagCorners[1].y;
		this->backTag->marks->volume.points[3].z = this->backTagCorners[1].z;
		this->backTag->marks->volume.points[4].x = this->backTagCorners[1].x;
		this->backTag->marks->volume.points[4].y = this->backTagCorners[1].y;
		this->backTag->marks->volume.points[4].z = this->backTagCorners[1].z;
		this->backTag->marks->volume.points[5].x = this->backTagCorners[1].x;
		this->backTag->marks->volume.points[5].y = this->backTagCorners[1].y;
		this->backTag->marks->volume.points[5].z = this->backTagCorners[1].z;
		this->backTag->marks->volume.normals[0].x = -1.0f;
		this->backTag->marks->volume.normals[0].y = 0.0f;
		this->backTag->marks->volume.normals[0].z = 0.0f;
		this->backTag->marks->volume.normals[1].x = 0.0f;
		this->backTag->marks->volume.normals[1].y = -1.0f;
		this->backTag->marks->volume.normals[1].z = 0.0f;
		this->backTag->marks->volume.normals[2].x = 0.0f;
		this->backTag->marks->volume.normals[2].y = 0.0f;
		this->backTag->marks->volume.normals[2].z = -1.0f;
		this->backTag->marks->volume.normals[3].x = 1.0f;
		this->backTag->marks->volume.normals[3].y = 0.0f;
		this->backTag->marks->volume.normals[3].z = 0.0f;
		this->backTag->marks->volume.normals[4].x = 0.0f;
		this->backTag->marks->volume.normals[4].y = 1.0f;
		this->backTag->marks->volume.normals[4].z = 0.0f;
		this->backTag->marks->volume.normals[5].x = 0.0f;
		this->backTag->marks->volume.normals[5].y = 0.0f;
		this->backTag->marks->volume.normals[5].z = 1.0f;
		this->backTag->marks->position.x = 0.0f;
		this->backTag->marks->position.y = 14.0f;
		this->backTag->marks->position.z = 0.0f;
		this->backTag->marks->cameraPosition.x = 0.0f;
		this->backTag->marks->cameraPosition.y = 14.0f;
		this->backTag->marks->cameraPosition.z = 0.0f;
		this->backTag->volume = this->backTag->marks->volume;
		this->backTag->position.x = 0.0f;
		this->backTag->position.y = 14.0f;
		this->backTag->position.z = 0.0f;
		this->backTag->markCount = 1;
		this->backTag->type = eTAGTYPE_SS;
		this->backTag->idInMssnDat = (UINT)-1;
		this->backTag->pointsAndNormal = NULL;
		this->backTag->graffitiStopVolume = NULL;
		this->backTag->matrix = NULL;
		if (this->stats->gStamina > 0.0f) {
			this->backTagId = g_lpTagManager.AddTag(this->backTag, (UINT)-1, (UINT)-1, TRUE, this->stats->gStamina, eTAGTARGET_STAGE, this->m_ActID, this->team);
			this->gStamina = this->stats->gStamina;
		} else {
			this->backTagId = g_lpTagManager.AddTag(this->backTag, (UINT)-1, (UINT)-1, TRUE, 5.0f, eTAGTARGET_STAGE, this->m_ActID, this->team);
			this->gStamina = 5.0f;
		}
	} else {
		this->backTagId = (UINT)-1;
		this->backTag = NULL;
		this->gStamina = 0.0f;
	}
	this->gStaminaFalling = 1;

	// Three ribbons: at a point of the character file, and halfway between two pairs of its points, half as wide as
	// the pair's distance
	PlayerRibbonParam param;
	AttachPoint * points = this->attachPoints;
	memset(&param, 0, sizeof(param));
	param.position = points[19].position;
	param.width = 1.0f;
	param.maxPoints = 30;
	param.colour = -1;
	param.texFile = (UINT)(size_t)FileGet(eFILETYPE_MISC, 0, eMISCDATA_TEXTURE, 2);
	param.alongStart = 0.0f;
	param.acrossFirst = 0.0f;
	param.alongEnd = 0.98f;
	param.acrossSecond = 0.98f;
	this->ballRibbon = (eACTID)g_lpActMan->GetFreeActionID(eACTID_BALLRIBBON_MIN, eACTID_BALLRIBBON_MAX);
	MakeRibbon(this, this->ballRibbon, (TrailParam *)&param);

	memset(&param, 0, sizeof(param));
	points = this->attachPoints;
	param.position.x = (points[15].position.x + points[16].position.x) * 0.5f;
	param.position.y = (points[15].position.y + points[16].position.y) * 0.5f;
	param.position.z = (points[15].position.z + points[16].position.z) * 0.5f;
	param.width = vDist(&points[15].position, &points[16].position) * 0.5f;
	param.maxPoints = 30;
	param.colour = -1;
	param.texFile = (UINT)(size_t)FileGet(eFILETYPE_CURRENT_PLAYER, slot->charId, ePLAYERDATA_RIBBONTEXTURE, 0);
	param.alongStart = 0.0f;
	param.acrossFirst = 0.0f;
	param.alongEnd = 0.98f;
	param.acrossSecond = 0.98f;
	this->ribbonA = (eACTID)g_lpActMan->GetFreeActionID(eACTID_BALLRIBBON_MIN, eACTID_BALLRIBBON_MAX);
	MakeRibbon(this, this->ribbonA, (TrailParam *)&param);

	memset(&param, 0, sizeof(param));
	points = this->attachPoints;
	param.position.x = (points[17].position.x + points[18].position.x) * 0.5f;
	param.position.y = (points[17].position.y + points[18].position.y) * 0.5f;
	param.position.z = (points[17].position.z + points[18].position.z) * 0.5f;
	param.width = vDist(&points[17].position, &points[18].position) * 0.5f;
	param.maxPoints = 30;
	param.colour = -1;
	param.texFile = (UINT)(size_t)FileGet(eFILETYPE_CURRENT_PLAYER, slot->charId, ePLAYERDATA_RIBBONTEXTURE, 0);
	param.alongStart = 0.0f;
	param.acrossFirst = 0.0f;
	param.alongEnd = 0.98f;
	param.acrossSecond = 0.98f;
	this->ribbonB = (eACTID)g_lpActMan->GetFreeActionID(eACTID_BALLRIBBON_MIN, eACTID_BALLRIBBON_MAX);
	MakeRibbon(this, this->ribbonB, (TrailParam *)&param);

	CRibbonTrail * effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ballRibbon);
	if (effect != NULL) {
		effect->SetEnabled(FALSE);
	}
	this->ballRibbonOn = 0;
	effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonA);
	if (effect != NULL) {
		effect->SetEnabled(FALSE);
	}
	effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonB);
	if (effect != NULL) {
		effect->SetEnabled(FALSE);
	}
	this->ribbonsOn = 0;
	TickRateConvert(*(const void * const *)this);
}

// Address: 0x0007E830
CPlayer::~CPlayer() {
	this->StopLoopSounds();
	this->FreePoses();
	g_PortalManager.RemoveMember(this->portalMember);
	g_TeleporterManager.RemoveMember(this->teleporterMember);
	g_PlaneRegionManager.RemoveMember(this->planeRegionMember);
	g_BoxRegionManager.RemoveMember(this->boxRegionMember);
	g_ExitNameRegionManager.RemoveMember(this->exitNameRegionMember);
	g_RacePathManager.RemoveMember(this->racePathMember);
	g_CameraRegionManager.RemoveMember(this->cameraRegionMember);
	g_DeathWarpManager.RemoveMember(this->deathWarpMember);
	g_ChallengeRegionManager.RemoveMember(this->challengeRegionMember);
	g_routeSectionManager.RemoveMember(this->routeSectionMember);
	g_pointRegistry.RemovePoint(this->ownLockOnPoint);
	this->ReleaseCurves();
	if (this->colliderSphere1 != NULL) {
		g_collisionManager.freeCollider(this->colliderSphere1);
	}
	if (this->colliderCylinder1 != NULL) {
		g_collisionManager.freeCollider(this->colliderCylinder1);
	}
	for (int i = 0; i < 10; i++) {
		delete this->partObjects[i];
	}
	if (this->backTag != NULL) {
		delete this->backTag;
	}
	g_lpTagManager.RemoveTag(this->backTagId);
	if (this->controllerIndex == 0 && this->cameraActID != eACTID_NOTINDEXED) {
		g_lpActMan->SetGlobal(eGLOBAL_SAVEDCANCOUNT, this->cans);
		g_lpActMan->SetGlobal((eGLOBAL)(this->charID + eGLOBAL_STAMINA_BASE), this->stamina);
	}
}

inline void CPlayer::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CPlayer::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

extern "C" void HostApplyOnlineStats(UINT characters) {
	CPlayer * p = g_lpActMan ? (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN) : NULL;
	if (!p || p->controllerIndex != 0 || p->charID >= 24 || !(characters & (1u << p->charID))) return;
	int source = StatSource(p->charID);
	PlayerStats * stats = NormalStats(source < 0 ? p->charID : (UINT)source, p->characterStats, source >= 0);
	if (p->stats == p->characterStats) p->stats = stats;
	p->characterStats = stats;

	int stamina = p->staminaMax > 0 ? p->stamina * stats->maxStamina / p->staminaMax : p->stamina;
	p->stamina = p->stamina > 0 && stamina == 0 ? 1 : stamina;
	p->staminaMax = stats->maxStamina;
	p->cansMax = stats->maxCans;
	if (p->cans > p->cansMax) p->cans = p->cansMax;
	p->maxSkateSpeed = p->stats->move[0].maxSkateSpeed;
	CSysTagManagerChild * back = p->hasBackTag ? g_lpTagManager.FindTag(p->backTagId) : NULL;
	if (back && back->maxStamina > 0.0f) {
		float most = stats->gStamina * 60.0f;
		back->stamina *= most / back->maxStamina;
		back->maxStamina = most;
		p->gStamina = back->stamina;
	}
	PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(p->cameraActID);
	CMissionWindow * window = camera ? (CMissionWindow *)g_lpActMan->GetAction(camera->windowID) : NULL;
	if (window) {
		CStaminaGauge * gauge = (CStaminaGauge *)g_lpActMan->GetAction(window->parts[1]);
		if (gauge) {
			gauge->maximum = (float)p->staminaMax;
			gauge->character = window->GetPlayerWord(0x10);
			gauge->phase = 1;
		}
		CCanCounter * cans = (CCanCounter *)g_lpActMan->GetAction(window->parts[4]);
		if (cans) cans->limit = p->cansMax;
	}
#ifdef JET2_TESTS
	HostLog("equipped in play: character=%u source=%d stamina=%d/%d cans=%d/%d cornering=%d hud=%d",
		p->charID, source, p->stamina, p->staminaMax, p->cans, p->cansMax, stats->move[0].cornering, window != NULL);
#endif
}

// Address: 0x00080340
void CPlayer::Exec0Default() {
	CPlayerInput * state;
	PlayerCamera * cam;
	int i;
	UINT n;
	if (NetGhostIs(this)) {
		NetGhostMeet(this);
		return;
	}
	// The boost, portals, regions, stick history and timers count in 60 Hz frames. The state itself runs every tick.
	if (g_tick60) {
		PlayerTickFrame();
		if (this->IsInPlay()) {
			this->boostEnded = 0;
			if (this->boostTimer > 0) {
				if (--this->boostTimer == 0) {
					this->boostEnded = 1;
				}
				if (this->boostLoopSound < 0) {
					this->boostLoopSound = this->StartBoostLoop();
				} else if (IsSoundPlaying(this->boostLoopSound)) {
					SetSoundPosition3D(this->boostLoopSound, &this->position);
				} else {
					this->boostLoopSound = this->StartBoostLoop();
				}
			} else if (this->boostLoopSound >= 0) {
				StopSound(this->boostLoopSound);
				this->boostLoopSound = -1;
			}
		}

		if (this->GetButtons() & ePLAYERBUTTON_CAMERAPRESSED) {
			this->placeCameraBehind = 1;
		}

		if (this->portalMember->crossed) {
			if (vNorm(&this->portalMember->destination) > 0.0f) {
				vAdd(&this->lastPosition, &this->portalMember->destination);
				vAdd(&this->position, &this->portalMember->destination);
				for (i = 0; i < 5; i++) {
					vAdd(&this->bodyPoints[i], &this->portalMember->destination);
				}
				vAdd(&this->bodyPoint5, &this->portalMember->destination);
				vAdd(&this->bodyPoint6, &this->portalMember->destination);
				for (i = 0; i < 21; i++) {
					vAdd(&this->attachPointsWorld[i], &this->portalMember->destination);
				}
				vAdd(&this->groundPlane.point, &this->portalMember->destination);
				vAdd(&this->surfacePlane.point, &this->portalMember->destination);
				vAdd(&this->wallPlane.point, &this->portalMember->destination);
				this->groundY += this->portalMember->destination.y;
				this->airTop += this->portalMember->destination.y;
				this->airStartY += this->portalMember->destination.y;
				this->takeoffY += this->portalMember->destination.y;
				this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x80000);
				this->m_vPortalOffset.x = -this->portalMember->destination.x;
				this->m_vPortalOffset.y = -this->portalMember->destination.y;
				this->m_vPortalOffset.z = -this->portalMember->destination.z;
				cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
				if (cam != NULL) {
					vAdd(&cam->cameraPosition, &this->portalMember->destination);
					vAdd(&cam->lastCameraPosition, &this->portalMember->destination);
					vAdd(&cam->cameraTarget, &this->portalMember->destination);
					vAdd(&cam->lastCameraTarget, &this->portalMember->destination);
					vAdd(&cam->pos, &this->portalMember->destination);
					vAdd(&cam->target, &this->portalMember->destination);
					vAdd(&cam->finalEye, &this->portalMember->destination);
					vAdd(&cam->finalTarget, &this->portalMember->destination);
					cam->m_ActFlag = (eACTFLAG)(cam->m_ActFlag | 0x100000);
					cam->m_vPortalOffset.x = this->portalMember->destination.x;
					cam->m_vPortalOffset.y = this->portalMember->destination.y;
					cam->m_vPortalOffset.z = this->portalMember->destination.z;
				}
			} else {
				this->m_ActFlag = (eACTFLAG)(this->m_ActFlag & ~0x80000);
				cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
				if (cam != NULL) {
					cam->m_ActFlag = (eACTFLAG)(cam->m_ActFlag & ~0x100000);
				}
			}
		}

		g_PortalManager.SetMemberLine(this->portalMember, &this->lastPosition, &this->position);
		if (this->teleported == 0) {
			g_TeleporterManager.SetMemberLine(this->teleporterMember, &this->lastPosition, &this->position);
		}
		if (this->deathWarpMember->crossed) {
			this->deathWarpId = this->deathWarpMember->id;
			this->deathWarpHit = this->deathWarpMember->hit;
			this->deathWarpPosition = this->deathWarpMember->position;
			this->deathWarpAngles[0] = this->deathWarpMember->angles[0];
			this->deathWarpAngles[1] = this->deathWarpMember->angles[1];
			this->deathWarpAngles[2] = this->deathWarpMember->angles[2];
			this->deathWarpSection = this->deathWarpMember->section;
			if (this->deathWarpHit.y < FLOOD_SURFACE && Flooded()) {
				this->deathWarpId = eDEATHWARP_WATER;
				this->deathWarpHit.y = FLOOD_SURFACE;
			}
			switch (this->deathWarpId) {
			case 0:
				this->Drown();
				break;
			case 1:
				this->PitFallToStart();
				break;
			case 2:
				this->PitFall();
				break;
			}
		}
		D3DVECTOR from = this->lastPosition, to = this->position;
		if (FloodDrowns(to) && this->IsInPlay() && (this->movementState < MOVESTATE_DROWN || this->movementState > MOVESTATE_DROWN + 5)) {   // not while drowning or climbing out
			from.y = FLOOD_SURFACE;
			to.y = 50.0f;   // through the plane under the sea, which has the way back
		}
		g_DeathWarpManager.SetMemberLine(this->deathWarpMember, &from, &to);
		g_ChallengeRegionManager.SetMemberState(this->challengeRegionMember, &this->position, 0, 0);
		g_PlaneRegionManager.SetMemberSegment(this->planeRegionMember, &this->lastPosition, &this->position);
		g_BoxRegionManager.SetMemberPosition(this->boxRegionMember, &this->position);
		g_ExitNameRegionManager.SetMemberPosition(this->exitNameRegionMember, &this->position);
		g_RacePathManager.SetMemberSegment(this->racePathMember, &this->lastPosition, &this->position);
		g_CameraRegionManager.SetMemberPosition(this->cameraRegionMember, &this->position);
		g_routeSectionManager.MoveMember(this->routeSectionMember, &this->lastPosition, &this->position);
		g_pointRegistry.SetPointPosition(this->ownLockOnPoint, &this->attachPointsWorld[11]);
		if (this->IsInPlay()) {
			if (this->invisible) {
				g_pointRegistry.SetPointEnabled(this->ownLockOnPoint, FALSE);
			} else {
				g_pointRegistry.SetPointEnabled(this->ownLockOnPoint, TRUE);
			}
		} else {
			g_pointRegistry.SetPointEnabled(this->ownLockOnPoint, FALSE);
		}
		this->lastPosition = this->position;
		if (this->teleported != 0 && this->IsInPlay()) {
			this->cameraRegionMode = 0;
			this->cameraRegionPosition = this->teleportCameraPosition;
			this->cameraRegionActive = 1;
		}

		for (n = 17; n > 0; n--) {
			this->stickMagnitudeHistory[n] = this->stickMagnitudeHistory[n - 1];
			this->stickAngleHistory[n] = this->stickAngleHistory[n - 1];
		}
		this->stickMagnitudeHistory[0] = this->StickMagnitude();
		this->stickAngleHistory[0] = this->StickAngle();
		this->stickFlicked = 0;
		for (n = 0; n < 18; n++) {
			if (this->stickMagnitudeHistory[n] >= 0.8f) {
				break;
			}
		}
		for (; n < 18; n++) {
			if (this->stickMagnitudeHistory[n] < 0.5f) {
				this->stickFlicked = 1;
				break;
			}
		}

		if (this->autoBoostDelay > 0) {
			this->autoBoostDelay--;
		}
		if (this->onExcludedTag != 0 && ((CPlayerInput *)this->getParentAction())->state == 4
			&& (((CPlayerInput *)this->getParentAction())->nodeFlags & 4)) {
			this->sprayHoldFrames++;
			if (this->sprayHeldLong == 0 && this->sprayHoldFrames > 120) {
				this->sprayHeldLong = 1;
			}
		} else {
			this->sprayHoldFrames = 0;
			this->sprayHeldLong = 0;
		}
		if (this->tagSizeShown != 0 && ((CPlayerInput *)this->getParentAction())->state == 4
			&& (((CPlayerInput *)this->getParentAction())->nodeFlags & 0x10)) {
			this->autoskateSpraying = 1;
		} else {
			this->autoskateSpraying = 0;
		}
		if (this->itemDelay > 0) {
			this->itemDelay--;
		}
	} else {
		// the stick on this tick
		this->stickMagnitudeHistory[0] = this->StickMagnitude();
		this->stickAngleHistory[0] = this->StickAngle();
	}
	PlayerTickBegin();
	PlayerTickOf(this)->tickFrom = this->position;
	// only the heavy hit (10) leaves its fall correction for the next tick's move
	if (this->movementState != 10) {
		PlayerTickOf(this)->fallAdd = 0.0f;
	}

	this->drawOffset.x = 0.0f;
	this->drawOffset.y = 0.0f;
	this->drawOffset.z = 0.0f;
	this->standingIdle = 0;
	if (g_movementFrameMethods[this->movementState] != NULL) {
		(this->*g_movementFrameMethods[this->movementState])();
	}
	if (this->standingIdle != 0) {
		// with free look the right stick turns the camera instead of looking from the player's eyes
		if (this->lookingAround == 0 && !HostFreeLook()) {
			state = (CPlayerInput *)this->getParentAction();
			float x = ABS(state->rightStickY);
			float y = ABS(state->rightStickX);
			if (x > y) {
				y = x;
			}
			if (y >= 1.0f) {
				cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
				if (cam != NULL && cam->mode == CAMMODE_DEFAULT) {
					this->lookingAround = 1;
				}
			}
		}
	} else if (this->lookingAround != 0) {
		this->lookingAround = 0;
	}
	if (g_playerFrame) {
		this->QueueLockOn();
	}
}

// Address: 0x00080BD0
void CPlayer::Exec1Default() {
	PlayerCamera * cam;
	CRibbonTrail * effect;
	if (NetGhostIs(this)) {
		NetGhostPose(this);
		return;
	}
	// The state, the pose and what follows the bones run every tick, the rest counts in 60 Hz frames
	PlayerTickBegin();
	this->grindBraking = 0;
	this->inWater = 0;
	if (g_movementStateMethods[this->movementState] != NULL) {
		(this->*g_movementStateMethods[this->movementState])();
	}
	float step = g_playerStep;
	if (PlayerTickOf(this)->skated != 0) {
		PlayerTickOf(this)->skated--;
	}
	{
		this->TakeLockOn();
		this->UpdatePose();
		this->Blink();
		for (UINT i = 0; i < 3; i++) {
			if (this->holdSlots[i] != 0) {
				D3DVECTOR zero;
				zero.x = 0.0f;
				zero.y = 0.0f;
				zero.z = 0.0f;
				PushMatrix();
				((CModel *)this->models[this->modelIndex])->LoadMeshMatrix(g_holdBoneIndices[i]);
				TransformVertex(&this->holdPositions[i], &zero);
				PopMatrix();
			}
		}
		if (this->lockedOn != 0) {
			this->distanceTravelledWhileLockedOn += vDist(&this->position, &PlayerTickOf(this)->tickFrom);
		}
	}
	if (!g_tick60) {
		goto opacity;
	}
	PlayerTickFrame();
	if (this->animationFlags & (eANIMFLAG_SLIDE1 | eANIMFLAG_SLIDE0)) {
		if (this->slideLoopSound < 0) {
			this->slideLoopSound = this->StartSlideLoop();
		} else if (IsSoundPlaying(this->slideLoopSound)) {
			SetSoundPosition3D(this->slideLoopSound, &this->position);
		} else {
			this->slideLoopSound = this->StartSlideLoop();
		}
	} else if (this->slideLoopSound >= 0) {
		StopSound(this->slideLoopSound);
		this->slideLoopSound = -1;
	}

	if (this->talkPrompt != 0) {
		if (this->IsInPlay()) {
			if (this->talkTrigger.canTalk == 0) {
				this->talkPrompt = 0;
				cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
				if (cam != NULL) {
					SetWindowParts(cam->windowID, eWINDOWPART_TALK, FALSE);
				}
			}
		} else {
			this->talkPrompt = 0;
			cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
			if (cam != NULL) {
				SetWindowParts(cam->windowID, eWINDOWPART_TALK, FALSE);
			}
		}
	} else if (this->IsInPlay() && this->talkTrigger.canTalk != 0) {
		this->talkPrompt = 1;
		cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			SetWindowParts(cam->windowID, eWINDOWPART_TALK, TRUE);
		}
	}

	if (this->exitNameRegionMember->active) {
		if (this->exitNameShown == 0) {
			this->exitNameShown = 1;
			cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
			if (cam != NULL) {
				SetWindowExitName(cam->windowID, this->exitNameRegionMember->name, &this->exitNameRegionMember->namePosition, TRUE);
			}
		}
	} else if (this->exitNameShown != 0) {
		this->exitNameShown = 0;
		cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			SetWindowExitName(cam->windowID, 0, NULL, FALSE);
		}
	}

	if (this->racePathMember->crossed) {
		if (this->racePlaneCrossed == 0) {
			this->racePlaneCrossed = 1;
		}
		this->racePlaneNormal = this->racePathMember->normal;
		vNormalized(&this->racePlaneNormal, &this->racePlaneNormal);
	}
	if (this->racePlaneCrossed != 0) {
		D3DVECTOR back;
		D3DVECTOR dir;
		back.x = 0.0f;
		back.y = 0.0f;
		back.z = 1.0f;
		PushIdentityMatrix();
		RotateX(this->angles[0]);
		RotateZ(this->angles[2]);
		RotateY(this->angles[1] + DEG(180));
		TransformNormal(&dir, &back);
		PopMatrix();
		if (vDot(&dir, &this->racePlaneNormal) < -0.707f) {
			this->wrongWayFrames++;
		} else {
			this->wrongWayFrames = 0;
		}
	} else {
		this->wrongWayFrames = 0;
	}
	cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (this->wrongWayFrames > 120) {
		if (this->wrongWayShown == 0) {
			this->wrongWayShown = 1;
			if (cam != NULL) {
				SetWindowParts(cam->windowID, eWINDOWPART_WRONGWAY, TRUE);
			}
		}
	} else if (this->wrongWayShown != 0) {
		this->wrongWayShown = 0;
		if (cam != NULL) {
			SetWindowParts(cam->windowID, eWINDOWPART_WRONGWAY, FALSE);
		}
	}

	if (this->teleported == 0) {
		CameraRegionMember * region = this->cameraRegionMember;
		if (region->active && this->IsInPlay()) {
			if (this->cameraRegionActive == 0) {
				this->cameraRegionMode = region->mode;
				this->cameraRegionPosition = region->cameraPosition;
				memcpy(&this->cameraRegionPlane, &region->plane, sizeof(this->cameraRegionPlane));
				this->cameraRegionDuration = region->duration;
				this->cameraRegionActive = 1;
			}
		} else if (this->cameraRegionActive != 0) {
			this->cameraRegionActive = 0;
		}
	}

	if (this->tagQuery.atGraffitiStop != 0 && this->controllerIndex == 0) {
		if (this->tagMenuShown == 0) {
			this->tagMenuShown = 1;
			SetPauseMenuFlag(ePAUSEMENU_CITYFULL, TRUE);
			cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
			if (cam != NULL) {
				SetWindowParts(cam->windowID, eWINDOWPART_STARTBUTTON, TRUE);
			}
			CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->tagQuery.tagID);
			if (tag != NULL) {
				g_lpActMan->SetGlobal(eGLOBAL_TAGSPAWNPOSINDEX, tag->tagIndex);
			}
		}
	} else if (this->tagMenuShown != 0) {
		this->tagMenuShown = 0;
		SetPauseMenuFlag(ePAUSEMENU_CITYFULL, FALSE);
		cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			SetWindowParts(cam->windowID, eWINDOWPART_STARTBUTTON, FALSE);
		}
		g_lpActMan->SetGlobal(eGLOBAL_TAGSPAWNPOSINDEX, (DWORD)-1);
	}

	if (this->talking != 0) {
		if (this->talkCharacter != this->talkTrigger.character) {
			this->talking = 0;
			CActBase * view = g_lpActMan->GetAction(eACTID_TALKEVENT);
			if (view != NULL) {
				DELETE_ACTION(view);
			}
		}
		if (g_lpActMan->GetAction(eACTID_TALKEVENT) == NULL) {
			CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
			if (mission != NULL) {
				TalkCharacterNode * talk = g_talkRegistry.FindTalkCharacter(this->talkCharacter);
				if (talk != NULL) {
					TalkCharLive * live = (TalkCharLive *)g_lpActMan->GetAction(mission->talkCharactersAllocated[talk->index]);
					if (live != NULL) {
						live->SetTalking(&this->position, FALSE);
					}
				}
			}
		}
	} else if (this->talkTrigger.noEvent != 0) {
		TalkCharacterNode * talk = g_talkRegistry.FindTalkCharacter(this->talkTrigger.character);
		if (talk != NULL) {
			this->talking = 1;
			this->talkCharacter = this->talkTrigger.character;
			CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
			if (mission != NULL) {
				new CTalkEvent(this, eACTID_TALKEVENT, eACTFLAG_SORTED1, talk->event, -1,
					&mission->bin->talkCharacters[talk->index].matrix, NULL);
				TalkCharLive * live = (TalkCharLive *)g_lpActMan->GetAction(mission->talkCharactersAllocated[talk->index]);
				if (live != NULL) {
					live->SetTalking(&this->position, TRUE);
				}
			}
			g_lpActMan->SetGlobal(eGLOBAL_TALKPARTMODEL0, (DWORD)-1);
			g_lpActMan->SetGlobal(eGLOBAL_TALKPARTMODEL1, (DWORD)-1);
			g_lpActMan->SetGlobal(eGLOBAL_TALKPARTMODEL2, (DWORD)-1);
			g_lpActMan->SetGlobal(eGLOBAL_TALKCUE, (DWORD)-1);
		}
	}

	if (this->invulnerableTimer > 0) {
		if (--this->invulnerableTimer == 0 && this->CountHolders() != 0) {
			this->holdDamageTimer = this->params->holdDamageTime;
		}
	} else if (this->CountHolders() != 0 && this->holdDamageTimer > 0 && --this->holdDamageTimer == 0) {
		this->DealDamage(this->stats->damageHold, eHITVOICE_HURT, eHITEFFECT_RAM, 1);
	}

	if (this->heldItem == ITEM_BALL) {
		this->ballHoldFrames++;
		g_CarriedBall.MoveToSection(this->racePathMember->section);
	} else {
		this->ballHoldFrames = 0;
	}
	if (this->jumpCountDelay > 0 && --this->jumpCountDelay == 0) {
		this->jumpCount++;
	}
	if (this->boostTimer > 0) {
		this->boosted = 1;
	}
	if (this->boostTimer == 0 && this->boosted != 0) {
		this->boostDashDone = 1;
	}
	if (this->boostTimer == 0 && this->lockDashed != 0) {
		this->lockDashDone = 1;
	}
	if (this->grindBraked != 0 && this->grindBraking == 0) {
		this->grindBrakeDone = 1;
	}
	if (this->sliding != 0) {
		this->wasSliding = 1;
	}
	if (this->wasSliding != 0 && this->sliding == 0) {
		this->shuffleDone = 1;
	}
	if (this->hitRecoverFrames > 0) {
		this->hitRecoverFrames--;
	}
	if (this->ramTimer > 0) {
		this->ramTimer--;
	}
	if (this->tiredTimer > 0) {
		this->tiredTimer--;
	}

	if (this->vsItemPicture != 0) {
		cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			if (this->GetButtons() & ePLAYERBUTTON_BOOSTPRESSED) {
				SetWindowItemRoulette(cam->windowID, TRUE);
				this->vsItemPicture = 0;
			}
			if (IsWindowItemRouletteDone(cam->windowID) || this->vsItemPicture == 0) {
				this->vsItemPicture = 0;
			}
		}
	}
	if (this->powerupTimer > 0 && --this->powerupTimer <= 0) {
		this->invincible = FALSE;
		this->invisible = FALSE;
	}
	if (this->throwCooldown > 0) {
		this->throwCooldown--;
	}

	// The thrown or passed ball is released when its timer runs out
	if (this->throwPending != 0) {
		// no higher than the disc's characters throw from, for tall modded ones
		D3DVECTOR hand = this->attachPointsWorld[12];
		if (hand.y > this->position.y + 25.0f) hand.y = this->position.y + 25.0f;
		if (this->throwTimer > 0) {
			this->throwTimer--;
		}
		if (this->throwWaitsForAnimation != 0) {
			if (this->throwTimer == 0 || this->currentAnimation != this->throwAnimation) {
				this->throwPending = 0;
				if (this->throwsBall == 0) {
					ThrowProjectile(&hand, &this->throwDirection, this->projectileTarget, this->projectileType);
				} else {
					g_CarriedBall.ThrowBall(this->controllerIndex, this->ballTarget, &this->attachPointsWorld[ePLAYERPOINT_THROW], &this->throwDirection, this->bodyPoints, this->ballMode);
				}
				this->PlayThrowVoice();
			}
		} else if (this->actionFramesLeft == 0 || this->throwTimer == 0) {
			this->throwPending = 0;
			if (this->throwsBall == 0) {
				ThrowProjectile(&hand, &this->throwDirection, this->projectileTarget, this->projectileType);
			} else {
				g_CarriedBall.ThrowBall(this->controllerIndex, this->ballTarget, &this->attachPointsWorld[ePLAYERPOINT_THROW], &this->throwDirection, this->bodyPoints, this->ballMode);
			}
			this->PlayThrowVoice();
		}
	}

	if (this->heldItem == ITEM_BALL) {
		if (this->carryAnimation == 0) {
			this->carryAnimation = ePLAYERMOTION_CARRYBALL;
			this->carryFrame = 0.0f;
		}
	} else if (this->carryAnimation > 0) {
		this->carryAnimation = 0;
	}
	if (this->flashTimer > 0) {
		int v = (int)(Cos(this->flashTimer % 30 * DEG(360) / 30) * 127.0f + 128.0f);
		this->modelColour = (v | 0xFFFFFF00) << 8 | v;
		this->flashTimer--;
	} else {
		this->modelColour = -1;
	}
opacity:
	{
		if (this->invisible) {
			this->opacity -= (1.0f / 30.0f) * step;
			if (this->opacity < 0.25f) {
				this->opacity = 0.25f;
			}
		} else {
			this->opacity += (1.0f / 30.0f) * step;
			if (this->opacity > 1.0f) {
				this->opacity = 1.0f;
			}
		}
	}
	if (!g_tick60) {
		return;
	}

	if (this->heldItem == ITEM_BALL) {
		if (this->ballRibbonOn == 0) {
			this->ballRibbonOn = 1;
			effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ballRibbon);
			if (effect != NULL) {
				effect->SetEnabled(TRUE);
			}
		}
	} else if (this->ballRibbonOn != 0) {
		this->ballRibbonOn = 0;
		effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ballRibbon);
		if (effect != NULL) {
			effect->SetEnabled(FALSE);
		}
	}
	if (this->animationFlags & eANIMFLAG_RIBBONS) {
		if (this->ribbonsOn == 0) {
			effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonA);
			if (effect != NULL) {
				effect->SetEnabled(TRUE);
			}
			effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonB);
			if (effect != NULL) {
				effect->SetEnabled(TRUE);
			}
			this->ribbonsOn = 1;
		}
	} else if (this->ribbonsOn != 0) {
		effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonA);
		if (effect != NULL) {
			effect->SetEnabled(FALSE);
		}
		effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonB);
		if (effect != NULL) {
			effect->SetEnabled(FALSE);
		}
		this->ribbonsOn = 0;
	}
	this->frameCounter++;
}

// Address: 0x00081860
// Phase 5: the model with its parts, the owned models, the ball and gizaModel. Phase 13: three effects at bones.
// Phases 15 and 16: the overlay model. pts has the screen position, its view-space form and the camera points a
// (pts[2]) and b (pts[3]). b is transformed without being set, as in the original.
void CPlayer::DrawPlayer(unsigned phase) {
	if (this->invisible && (g_lpActMan->m_CurrentDrawActID != this->cameraActID
		|| ((CPlayerInput *)this->getParentAction())->state == ePLAYERINPUT_ROUTE)) {
		return;
	}
	float fade;
	D3DMATRIX t;
	D3DVECTOR pts[4];
	D3DMATRIX parent;
	TransformVertex(&pts[0], &this->position);
	PushMatrix();
	parent = g_lpActMan->m_mParentMatrix;
	LoadMatrix(&g_lpActMan->m_mParentMatrix);
	TransposeMatrix();
	StoreMatrix(&t);
	t._14 = 0.0f;
	t._24 = 0.0f;
	t._34 = 0.0f;
	t._44 = 1.0f;
	t._41 = -(parent._41 * t._11 + parent._42 * t._21 + parent._43 * t._31);
	t._42 = -(parent._41 * t._12 + parent._42 * t._22 + parent._43 * t._32);
	t._43 = -(parent._41 * t._13 + parent._42 * t._23 + parent._43 * t._33);
	LoadMatrix(&t);
	TransformVertex(&pts[1], &pts[0]);
	PopMatrix();
	if (!g_stageRegions.IsVisible(g_stageRegions.FindRegion(&pts[1], this->region))) {
		return;
	}
	if (this->movementState == MOVESTATE_TALK && g_lpActMan->GetGlobal(eGLOBAL_HIDETALKINGPLAYER)) {
		return;
	}
	PushMatrix();
	TranslateCoord(&this->position);
	TranslateCoord(&this->drawOffset);
	RotateX(this->drawAngles[0]);
	RotateZ(this->drawAngles[2]);
	RotateY(this->drawAngles[1] + DEG(180));
	this->model(this->modelIndex)->Animate(this->pose, 0.0f);
	{
		D3DVECTOR p;
		TransformVertex(&p, NULL);
		this->m_fZ = p.z;
	}
	this->modelVisible = this->model(this->modelIndex)->IsVisible();
	PopMatrix();
	fade = 1.0f;
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL && cam->m_ActID == g_lpActMan->m_CurrentDrawActID
		&& (this->movementState < MOVESTATE_VICTORY
			|| (this->movementState > MOVESTATE_LOSE && this->movementState != MOVESTATE_CUTSCENE))) {
		if (cam->eyeDistance < 3.0f) {
			fade = 0.0f;
		} else if (cam->eyeDistance < 15.0f) {
			fade = (cam->eyeDistance - 3.0f) / 12.0f;
		}
	}
	if (fade > this->opacity) {
		fade = this->opacity;
	}
	if (fade > 0.0f) {
		switch (phase) {
		case eDRAWPHASE_OPAQUE2: {
			D3DVECTOR d[2];
			PushMatrix();
			TranslateCoord(&this->position);
			TranslateCoord(&this->drawOffset);
			RotateX(this->drawAngles[0]);
			RotateZ(this->drawAngles[2]);
			RotateY(this->drawAngles[1] + DEG(180));
			if (this->modelVisible) {
				this->model(this->modelIndex)->alphaOverride = fade;
				this->SetModelColour(this->model(this->modelIndex)->wholeMesh, this->modelColour);
				this->model(this->modelIndex)->layerAlpha[0] = this->backTagFade;
				this->model(this->modelIndex)->layerAlpha[1] = this->modelShaderValue1;
				this->model(this->modelIndex)->layerV[0] = this->backTagOwner;
				this->model(this->modelIndex)->layerV[1] = this->modelShaderValue3;
				this->model(this->modelIndex)->stage1VOffset = this->lightValue;
				this->model(this->modelIndex)->Draw(this->pose, 0.0f);
				this->model(this->modelIndex)->alphaOverride = 1.0f;
				this->SetModelColour(this->model(this->modelIndex)->wholeMesh, (DWORD)-1);
				if (this->replacementModels[0] != NULL) {
					this->replacementModels[0]->alphaOverride = fade;
					this->replacementModels[0]->stage1VOffset = this->lightValue;
					this->SetModelColour(this->replacementModels[0]->wholeMesh, this->modelColour);
					this->replacementModels[0]->DrawAt(this->model(0));
					this->replacementModels[0]->alphaOverride = 1.0f;
					this->SetModelColour(this->replacementModels[0]->wholeMesh, (DWORD)-1);
				} else {
					this->model(this->partModels[0])->alphaOverride = fade;
					this->SetModelColour(this->model(this->partModels[0])->wholeMesh, this->modelColour);
					this->model(this->partModels[0])->layerAlpha[0] = 0.0f;
					this->model(this->partModels[0])->layerAlpha[1] = 0.0f;
					this->model(this->partModels[0])->layerV[0] = 1.75f;
					this->model(this->partModels[0])->layerV[1] = 1.75f;
					this->model(this->partModels[0])->stage1VOffset = this->lightValue;
					this->model(this->partModels[0])->DrawAt(this->model(0));
					this->model(this->partModels[0])->alphaOverride = 1.0f;
					this->SetModelColour(this->model(this->partModels[0])->wholeMesh, (DWORD)-1);
				}
				if (this->replacementModels[1] != NULL) {
					this->replacementModels[1]->alphaOverride = fade;
					this->replacementModels[1]->stage1VOffset = this->lightValue;
					this->SetModelColour(this->replacementModels[1]->wholeMesh, this->modelColour);
					this->replacementModels[1]->DrawAt(this->model(0));
					this->replacementModels[1]->alphaOverride = 1.0f;
					this->SetModelColour(this->replacementModels[1]->wholeMesh, (DWORD)-1);
				} else {
					this->model(this->partModels[1])->alphaOverride = fade;
					this->SetModelColour(this->model(this->partModels[1])->wholeMesh, this->modelColour);
					this->model(this->partModels[1])->layerAlpha[0] = 0.0f;
					this->model(this->partModels[1])->layerAlpha[1] = 0.0f;
					this->model(this->partModels[1])->layerV[0] = 1.75f;
					this->model(this->partModels[1])->layerV[1] = 1.75f;
					this->model(this->partModels[1])->stage1VOffset = this->lightValue;
					this->model(this->partModels[1])->DrawAt(this->model(0));
					this->model(this->partModels[1])->alphaOverride = 1.0f;
					this->SetModelColour(this->model(this->partModels[1])->wholeMesh, (DWORD)-1);
				}
				if (this->replacementModels[2] != NULL) {
					this->replacementModels[2]->alphaOverride = fade;
					this->replacementModels[2]->stage1VOffset = this->lightValue;
					this->SetModelColour(this->replacementModels[2]->wholeMesh, this->modelColour);
					this->replacementModels[2]->DrawAt(this->model(0));
					this->replacementModels[2]->alphaOverride = 1.0f;
					this->SetModelColour(this->replacementModels[2]->wholeMesh, (DWORD)-1);
				} else {
					this->model(this->partModels[2])->alphaOverride = fade;
					this->SetModelColour(this->model(this->partModels[2])->wholeMesh, this->modelColour);
					this->model(this->partModels[2])->layerAlpha[0] = 0.0f;
					this->model(this->partModels[2])->layerAlpha[1] = 0.0f;
					this->model(this->partModels[2])->layerV[0] = 1.75f;
					this->model(this->partModels[2])->layerV[1] = 1.75f;
					this->model(this->partModels[2])->stage1VOffset = this->lightValue;
					this->model(this->partModels[2])->DrawAt(this->model(0));
					this->model(this->partModels[2])->alphaOverride = 1.0f;
					this->SetModelColour(this->model(this->partModels[2])->wholeMesh, (DWORD)-1);
				}
				PopMatrix();
			} else {
				PopMatrix();
			}
			if (this->modelVisible) {
				BOOL blend = g_alphaBlendEnabled;
				SET_ALPHA_BLEND(TRUE);
				for (UINT i = 0; i < 10; i++) {
					if (this->partObjects[i] != NULL && this->parts[i].shown) {
						CLayeredModel * m = (CLayeredModel *)this->partObjects[i]->model;
						m->alphaOverride = fade;
						this->SetModelColour((ModelMesh *)m->wholeMesh, this->modelColour);
						if (this->parts[i].lit) {
							m->layerAlpha[0] = this->backTagFade;
							m->layerAlpha[1] = this->modelShaderValue1;
							m->layerV[0] = this->backTagOwner;
							m->layerV[1] = this->modelShaderValue3;
						} else {
							m->layerAlpha[0] = 0.0f;
							m->layerAlpha[1] = 0.0f;
							m->layerV[0] = 1.75f;
							m->layerV[1] = 1.75f;
						}
						m->stage1VOffset = this->lightValue;
						this->partObjects[i]->DrawModel();
						m->alphaOverride = 1.0f;
						this->SetModelColour(this->partObjects[i]->model->wholeMesh, (DWORD)-1);
					}
				}
				SET_ALPHA_BLEND(blend);
			}
			if (this->throwPending == 0 && this->heldItem == ITEM_BALL) {
				PushMatrix();
				this->model(0)->LoadMeshMatrix(this->attachPoints[ePLAYERPOINT_BALL].mesh);
				TranslateCoord(&this->attachPoints[ePLAYERPOINT_BALL].position);
				((CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 15))->Draw(NULL, 0.0f);
				PopMatrix();
			}
			BOOL blend = g_alphaBlendEnabled;
			SET_ALPHA_BLEND(TRUE);
			TransformVertex(&pts[2], &g_lpActMan->m_pCurrentDraw->lastCameraTarget);
			TransformVertex(&pts[3], &pts[3]);   // never set, and not read again
			float dist = vDist(&pts[2], &g_lpActMan->m_pCurrentDraw->cameraTarget);
			if (dist < GS(GIZA_CAMTRT_ND)) {
				dist = GS(GIZA_CAMTRT_NR);
			} else if (dist > GS(GIZA_CAMTRT_XD)) {
				dist = GS(GIZA_CAMTRT_XR);
			} else {
				GS_LERP(dist, GIZA_CAMTRT_ND, GIZA_CAMTRT_XD, GIZA_CAMTRT_NR, GIZA_CAMTRT_XR);
			}
			D3DVECTOR4 v;
			TransformVertex((D3DVECTOR *)&v, &this->position);
			if (v.z < GS(GIZA_CAMZ_ND)) {
				v.z = GS(GIZA_CAMZ_NR);
			} else if (v.z > GS(GIZA_CAMZ_XD)) {
				v.z = GS(GIZA_CAMZ_XR);
			} else {
				GS_LERP(v.z, GIZA_CAMZ_ND, GIZA_CAMZ_XD, GIZA_CAMZ_NR, GIZA_CAMZ_XR);
			}
			vDiff(&d[0], &g_lpActMan->m_pCurrentDraw->lastCameraTarget, &g_lpActMan->m_pCurrentDraw->lastCameraPosition);
			vDiff(&d[1], &g_lpActMan->m_pCurrentDraw->cameraTarget, &g_lpActMan->m_pCurrentDraw->cameraPosition);
			vNormalized(&d[0], &d[0]);
			vNormalized(&d[1], &d[1]);
			float scale = vDot(&d[0], &d[1]);
			if (scale < GS(GIZA_CAMANG_NA)) {
				scale = GS(GIZA_CAMANG_NR);
			} else if (scale > GS(GIZA_CAMANG_XA)) {
				scale = GS(GIZA_CAMANG_XR);
			} else {
				GS_LERP(scale, GIZA_CAMANG_NA, GIZA_CAMANG_XA, GIZA_CAMANG_NR, GIZA_CAMANG_XR);
			}
			scale = scale * this->streakIntensity * v.z * dist;
			if (this->modelVisible && scale > 0.0f && (GetMissionEffects() & eMISSIONEFFECT_STREAK)) {
				TransformNormal(&this->gizaModel->direction, &this->moveVector);
				this->gizaModel->scale = scale;
				this->gizaModel->alphaOverride = fade;
				this->gizaModel->stage1VOffset = this->lightValue;
				this->SetModelColour(this->gizaModel->wholeMesh, this->modelColour);
				this->gizaModel->DrawAt(this->model(0));
				this->gizaModel->alphaOverride = 1.0f;
				this->SetModelColour(this->gizaModel->wholeMesh, (DWORD)-1);
			}
			SET_ALPHA_BLEND(blend);
			break;
		}
		case eDRAWPHASE_SORTED3:
			if (this->modelVisible) {
				CRibbonTrail * effect;
				if (this->ballRibbonOn) {
					PushMatrix();
					this->model(0)->LoadMeshMatrix(this->attachPoints[ePLAYERPOINT_BALL].mesh);
					effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ballRibbon);
					if (effect != NULL) {
						effect->AddPoint();
					}
					PopMatrix();
				}
				if (this->ribbonsOn) {
					PushMatrix();
					this->model(0)->LoadMeshMatrix(this->attachPoints[ePLAYERPOINT_RIBBONA].mesh);
					effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonA);
					if (effect != NULL) {
						effect->AddPoint();
					}
					PopMatrix();
					PushMatrix();
					this->model(0)->LoadMeshMatrix(this->attachPoints[ePLAYERPOINT_RIBBONB].mesh);
					effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonB);
					if (effect != NULL) {
						effect->AddPoint();
					}
					PopMatrix();
				}
			} else {
				CRibbonTrail * effect;
				if (this->ballRibbonOn) {
					effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ballRibbon);
					if (effect != NULL) {
						effect->SetEnabled(FALSE);
					}
					this->ballRibbonOn = 0;
				}
				if (this->ribbonsOn) {
					effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonA);
					if (effect != NULL) {
						effect->SetEnabled(FALSE);
					}
					effect = (CRibbonTrail *)g_lpActMan->GetAction(this->ribbonB);
					if (effect != NULL) {
						effect->SetEnabled(FALSE);
					}
					this->ribbonsOn = 0;
				}
			}
			break;
		case eDRAWPHASE_SHADOWINCR1:
		case eDRAWPHASE_SHADOWDECR1:
			if (this->modelVisible && this->shadowModel != NULL) {
				this->shadowModel->DrawAt(this->model(0));
			}
			break;
		}
	}
}

// Address: 0x00082770
BOOL NetRaceWatching();   // Mission/NetRace.cpp
void CPlayer::DrawListDefault(unsigned phase) {
	if (this->movementState != MOVESTATE_EVENT || NetGhostIs(this)) {
		// An event's spectator isn't drawn, not even in their own game. Other players are drawn with their own skin.
		int ghost = NetGhostIndex(this);
		if (ghost >= 0) HostSkinOwner(ghost);
		if (ghost >= 0 || this->controllerIndex != 0 || !NetRaceWatching()) this->DrawPlayer(phase);
		if (ghost >= 0) HostSkinOwner(-1);
		if (phase == 5 && NetGhostIs(this)) NetGhostNameplate(this);   // the other player's name over them
	}
	if (phase == 5) NetGhostPlainModels(this);   // other players without a slot
}

// Address: 0x00082790
void CPlayer::DrawListEvent(unsigned phase) {
	if (this->movementState == MOVESTATE_EVENT && !NetGhostIs(this)) {
		this->DrawPlayer(phase);
	}
}

// Address: 0x00084E80
// Moves (index, t) by pathStep, sets the angles towards the point pathLookahead further on, and keeps the point's
// offset from base in drawOffset
void CPlayer::PlaceOnPath(D3DVECTOR * base, D3DVECTOR * dir, GrindPathNode * points, int count, int index, float t, BOOL backwards) {
	D3DVECTOR a;
	D3DVECTOR w;
	D3DVECTOR b;
	D3DVECTOR up;
	D3DVECTOR v;
	D3DVECTOR d;
	D3DVECTOR q;
	this->LoadGrindPathStep();
	PushIdentityMatrix();
	BOOL flipped = this->FaceAlong(dir, &this->railNormal, FALSE, TRUE);
	TransposeMatrix();
	TransformNormal(&v, &this->railNormal);
	int roll = ATan(-v.x, v.y);
	PopMatrix();
	this->MoveOnPath(&a, points, count, &index, &t, backwards, this->pathStep);
	this->PathPointAt(&b, &a, points, count, index, t, backwards, this->pathLookahead);
	up.x = 0.0f;
	up.y = 1.0f;
	up.z = 0.0f;
	vDiff(&d, &a, &b);
	PushIdentityMatrix();
	this->FaceAlong(&d, &this->railNormal, flipped, FALSE);
	RotateZ(roll);
	TransformNormal(&w, &up);
	this->angles[0] = this->Pitch(&w);
	this->angles[2] = this->Roll(&w);
	PopMatrix();
	PushIdentityMatrix();
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	TransposeMatrix();
	TransformNormal(&q, &d);
	this->angles[1] = ATan(q.x, q.z);
	PopMatrix();
	float f = this->pathStep / this->pathLookahead;
	this->drawAngles[0] = this->angles[0];
	this->drawAngles[1] = this->angles[1];
	this->drawAngles[2] = this->angles[2];
	this->drawOffset.x = (b.x - a.x) * f + a.x - base->x;
	this->drawOffset.y = (b.y - a.y) * f + a.y - base->y;
	this->drawOffset.z = (b.z - a.z) * f + a.z - base->z;
}

// Address: 0x000827B0
// Turns the current matrix to face along dir. Uses the yaw of alt reversed if flipped, or if dir is nearly vertical
// and altWhenVertical is set. Returns whether alt was used.
BOOL CPlayer::FaceAlong(D3DVECTOR * dir, D3DVECTOR * alt, BOOL flipped, BOOL altWhenVertical) {
	D3DVECTOR n;
	D3DVECTOR up;
	int pitch;
	int yaw;
	BOOL result;
	n = *dir;
	vNormalized(&n, &n);
	up.x = 0.0f;
	up.y = 1.0f;
	up.z = 0.0f;
	if ((ABS(vDot(&n, &up)) > 0.985 && altWhenVertical) || flipped) {
		pitch = -this->Elevation(dir);
		yaw = ATan(-alt->x, -alt->z);
		result = TRUE;
	} else {
		pitch = -this->Elevation(dir);
		yaw = this->Yaw(dir);
		result = FALSE;
	}
	RotateY(yaw);
	RotateX(pitch);
	return result;
}

// Address: 0x000828F0
// Moves the position (*indexPtr, *tPtr) along a path of count points by distance, forward or backwards, and writes
// the new point to out
void CPlayer::MoveOnPath(D3DVECTOR * out, GrindPathNode * points, int count, int * indexPtr, float * tPtr, BOOL backwards, float distance) {
	float t;
	D3DVECTOR a;
	D3DVECTOR b;
	int index = *indexPtr;
	t = *tPtr;
	float length;
	float pos;
	int prev;
	if (backwards) {
		this->PathPoint(&a, points, index - 1, count);
		this->PathPoint(&b, points, index, count);
		length = vDist(&a, &b);
		pos = (1.0f - t) * length + distance;
		prev = index - 1;
		do {
			if (pos > length) {
				pos -= length;
				index--;
				prev--;
				this->PathPoint(&a, points, prev, count);
				this->PathPoint(&b, points, index, count);
				length = vDist(&a, &b);
			} else if (pos < 0.0f) {
				index++;
				prev++;
				if (index < count) {
					this->PathPoint(&a, points, prev, count);
					this->PathPoint(&b, points, index, count);
					length = vDist(&a, &b);
					pos += length;
				} else {
					pos = -pos;
				}
			}
			if (length > 0.0f) {
				t = 1.0f - pos / length;
			} else {
				t = 1.0f;
			}
			this->PathPoint(&a, points, prev, count);
			this->PathPoint(&b, points, index, count);
			out->x = (b.x - a.x) * t + a.x;
			out->y = (b.y - a.y) * t + a.y;
			out->z = (b.z - a.z) * t + a.z;
		} while (pos > length || pos < 0.0f);
	} else {
		this->PathPoint(&a, points, index - 1, count);
		this->PathPoint(&b, points, index, count);
		length = vDist(&a, &b);
		pos = length * t + distance;
		prev = index - 1;
		do {
			if (pos > length) {
				pos -= length;
				index++;
				prev++;
				this->PathPoint(&a, points, prev, count);
				this->PathPoint(&b, points, index, count);
				length = vDist(&a, &b);
			} else if (pos < 0.0f) {
				index--;
				prev--;
				if (index > 0) {
					this->PathPoint(&a, points, prev, count);
					this->PathPoint(&b, points, index, count);
					length = vDist(&a, &b);
					pos += length;
				} else {
					pos = -pos;
				}
			}
			if (length > 0.0f) {
				t = pos / length;
			} else {
				t = 0.0f;
			}
			this->PathPoint(&a, points, prev, count);
			this->PathPoint(&b, points, index, count);
			out->x = (b.x - a.x) * t + a.x;
			out->y = (b.y - a.y) * t + a.y;
			out->z = (b.z - a.z) * t + a.z;
		} while (pos > length || pos < 0.0f);
	}
	*indexPtr = index;
	*tPtr = t;
}

// Address: 0x00082CA0
// The point at a distance from from along the path, searched from index forward or backwards. If the search stays in
// the first segment, out is extended along it.
void CPlayer::PathPointAt(D3DVECTOR * out, D3DVECTOR * from, GrindPathNode * points, int count, int index, float t, BOOL backwards, float distance) {
	D3DVECTOR dir;
	D3DVECTOR a;
	D3DVECTOR b;
	int i;
	if (backwards) {
		i = index;
		this->PathPoint(&a, points, i, count);
		while (!(vDist(&a, from) > distance)) {
			i++;
			this->PathPoint(&a, points, i, count);
		}
		if (i == index) {
			do {
				i--;
				this->PathPoint(&b, points, i, count);
			} while (vDist(&b, &a) < 0.1f);
			vDiff(&dir, &a, &b);
			vNormalized(&dir, &dir);
			VSCALE(dir, distance);
			vSum(out, from, &dir);
		} else {
			do {
				i--;
				this->PathPoint(&b, points, i, count);
			} while (vDist(&b, &a) < 0.1f);
			vDiff(&dir, &a, &b);
			vNormalized(&dir, &dir);
			float da = vDist(&b, from);
			float db = vDist(&a, from);
			float length = vDist(&b, &a);
			float scale = (distance - da) * length / (db - da);
			VSCALE(dir, scale);
			vSum(out, &b, &dir);
		}
	} else {
		i = --index;
		this->PathPoint(&a, points, i, count);
		while (!(vDist(&a, from) > distance)) {
			i--;
			this->PathPoint(&a, points, i, count);
		}
		if (i == index) {
			do {
				i++;
				this->PathPoint(&b, points, i, count);
			} while (vDist(&b, &a) < 0.1f);
			vDiff(&dir, &a, &b);
			vNormalized(&dir, &dir);
			VSCALE(dir, distance);
			vSum(out, from, &dir);
		} else {
			do {
				i++;
				this->PathPoint(&b, points, i, count);
			} while (vDist(&b, &a) < 0.1f);
			vDiff(&dir, &a, &b);
			vNormalized(&dir, &dir);
			float da = vDist(&b, from);
			float db = vDist(&a, from);
			float length = vDist(&b, &a);
			float scale = (distance - da) * length / (db - da);
			VSCALE(dir, scale);
			vSum(out, &b, &dir);
		}
	}
}

// Address: 0x00082FB0
// Push-out vector of three contacts. Two normals within 10 degrees leave two contacts for PushOut2, and two parallel
// planes are merged into contacts[1]. If the planes nearly share a line (within 10 degrees) the pushes are summed,
// else it uses the corner of the planes moved by their depths.
void CPlayer::PushOut3(D3DVECTOR * out, CollisionContact * contacts) {
	CollisionPlane plane;
	float depth;
	float d;
	if (vDot(&contacts[0].plane.normal, &contacts[1].plane.normal) > 0.9848) {
		contacts[1] = contacts[2];
		this->PushOut2(out, contacts);
		return;
	}
	if (vDot(&contacts[0].plane.normal, &contacts[2].plane.normal) > 0.9848) {
		this->PushOut2(out, contacts);
		return;
	}
	if (vDot(&contacts[1].plane.normal, &contacts[2].plane.normal) > 0.9848) {
		this->PushOut2(out, contacts);
		return;
	}
	CollisionLine line01;
	CollisionLine line;
	// a defect in this and the next: the third contact is lost, and contacts[0] counts twice
	if (IntersectPlanes(&line01, &contacts[0].plane, &contacts[1].plane) > 0.0f) {
		if (contacts[0].depth > contacts[1].depth) {
			d = contacts[0].depth - contacts[1].depth;
			plane.normal.x = d * contacts[0].plane.normal.x;
			plane.normal.y = d * contacts[0].plane.normal.y;
			plane.normal.z = d * contacts[0].plane.normal.z;
			plane.point.x = plane.normal.x + contacts[0].plane.point.x;
			plane.point.y = plane.normal.y + contacts[0].plane.point.y;
			plane.point.z = plane.normal.z + contacts[0].plane.point.z;
			depth = vNorm(&plane.normal);
			vNormalized(&plane.normal, &plane.normal);
			plane.distance = vDot(&plane.point, &plane.normal);
		} else {
			d = contacts[1].depth - contacts[0].depth;
			plane.normal.x = d * contacts[1].plane.normal.x;
			plane.normal.y = d * contacts[1].plane.normal.y;
			plane.normal.z = d * contacts[1].plane.normal.z;
			plane.point.x = plane.normal.x + contacts[1].plane.point.x;
			plane.point.y = plane.normal.y + contacts[1].plane.point.y;
			plane.point.z = plane.normal.z + contacts[1].plane.point.z;
			depth = vNorm(&plane.normal);
			vNormalized(&plane.normal, &plane.normal);
			plane.distance = vDot(&plane.point, &plane.normal);
		}
		contacts[1].plane = plane;
		contacts[1].depth = depth;
		this->PushOut2(out, contacts);
		return;
	}
	if (IntersectPlanes(&line, &contacts[0].plane, &contacts[2].plane) > 0.0f) {
		if (contacts[0].depth > contacts[2].depth) {
			d = contacts[0].depth - contacts[2].depth;
			plane.normal.x = d * contacts[0].plane.normal.x;
			plane.normal.y = d * contacts[0].plane.normal.y;
			plane.normal.z = d * contacts[0].plane.normal.z;
			plane.point.x = plane.normal.x + contacts[0].plane.point.x;
			plane.point.y = plane.normal.y + contacts[0].plane.point.y;
			plane.point.z = plane.normal.z + contacts[0].plane.point.z;
			depth = vNorm(&plane.normal);
			vNormalized(&plane.normal, &plane.normal);
			plane.distance = vDot(&plane.point, &plane.normal);
		} else {
			d = contacts[2].depth - contacts[0].depth;
			plane.normal.x = d * contacts[2].plane.normal.x;
			plane.normal.y = d * contacts[2].plane.normal.y;
			plane.normal.z = d * contacts[2].plane.normal.z;
			plane.point.x = plane.normal.x + contacts[2].plane.point.x;
			plane.point.y = plane.normal.y + contacts[2].plane.point.y;
			plane.point.z = plane.normal.z + contacts[2].plane.point.z;
			depth = vNorm(&plane.normal);
			vNormalized(&plane.normal, &plane.normal);
			plane.distance = vDot(&plane.point, &plane.normal);
		}
		contacts[1].plane = plane;
		contacts[1].depth = depth;
		this->PushOut2(out, contacts);
		return;
	}
	if (IntersectPlanes(&line, &contacts[1].plane, &contacts[2].plane) > 0.0f) {
		if (contacts[1].depth > contacts[2].depth) {
			d = contacts[1].depth - contacts[2].depth;
			plane.normal.x = d * contacts[1].plane.normal.x;
			plane.normal.y = d * contacts[1].plane.normal.y;
			plane.normal.z = d * contacts[1].plane.normal.z;
			plane.point.x = plane.normal.x + contacts[1].plane.point.x;
			plane.point.y = plane.normal.y + contacts[1].plane.point.y;
			plane.point.z = plane.normal.z + contacts[1].plane.point.z;
			depth = vNorm(&plane.normal);
			vNormalized(&plane.normal, &plane.normal);
			plane.distance = vDot(&plane.point, &plane.normal);
		} else {
			d = contacts[2].depth - contacts[1].depth;
			plane.normal.x = d * contacts[2].plane.normal.x;
			plane.normal.y = d * contacts[2].plane.normal.y;
			plane.normal.z = d * contacts[2].plane.normal.z;
			plane.point.x = plane.normal.x + contacts[2].plane.point.x;
			plane.point.y = plane.normal.y + contacts[2].plane.point.y;
			plane.point.z = plane.normal.z + contacts[2].plane.point.z;
			depth = vNorm(&plane.normal);
			vNormalized(&plane.normal, &plane.normal);
			plane.distance = vDot(&plane.point, &plane.normal);
		}
		contacts[1].plane = plane;
		contacts[1].depth = depth;
		this->PushOut2(out, contacts);
		return;
	}
	D3DVECTOR cross;
	CollisionPlane moved0;
	CollisionPlane moved1;
	CollisionPlane moved2;
	CollisionLine movedLine;
	D3DVECTOR p1;
	D3DVECTOR p2;
	vVecProd(&cross, &contacts[0].plane.normal, &contacts[1].plane.normal);
	if (FAbs(vDot(&cross, &contacts[2].plane.normal)) < 0.17365f) {
		this->SumPushes(out, contacts, 3);
		return;
	}
	vVecProd(&cross, &contacts[0].plane.normal, &contacts[2].plane.normal);
	if (FAbs(vDot(&cross, &contacts[1].plane.normal)) < 0.17365f) {
		this->SumPushes(out, contacts, 3);
		return;
	}
	vVecProd(&cross, &contacts[1].plane.normal, &contacts[2].plane.normal);
	if (FAbs(vDot(&cross, &contacts[0].plane.normal)) < 0.17365f) {
		this->SumPushes(out, contacts, 3);
		return;
	}
	moved0 = contacts[0].plane;
	// without the brackets here and in PushOut2 it compiles differently
	moved0.point.x -= (moved0.normal.x * contacts[0].depth);
	moved0.point.y -= (moved0.normal.y * contacts[0].depth);
	moved0.point.z -= (moved0.normal.z * contacts[0].depth);
	moved0.distance = vDot(&moved0.point, &moved0.normal);
	moved1 = contacts[1].plane;
	moved1.point.x -= (moved1.normal.x * contacts[1].depth);
	moved1.point.y -= (moved1.normal.y * contacts[1].depth);
	moved1.point.z -= (moved1.normal.z * contacts[1].depth);
	moved1.distance = vDot(&moved1.point, &moved1.normal);
	IntersectPlanes(&movedLine, &moved0, &moved1);
	moved2 = contacts[2].plane;
	moved2.point.x -= (moved2.normal.x * contacts[2].depth);
	moved2.point.y -= (moved2.normal.y * contacts[2].depth);
	moved2.point.z -= (moved2.normal.z * contacts[2].depth);
	moved2.distance = vDot(&moved2.point, &moved2.normal);
	if (!IntersectLinePlane(&p1, &line01, &contacts[2].plane)
		|| !IntersectLinePlane(&p2, &movedLine, &moved2)) {
		DistanceBetweenLines(&p1, &p2, &line01, &movedLine);
	}
	out->x = p1.x - p2.x;
	out->y = p1.y - p2.y;
	out->z = p1.z - p2.z;
}

// Address: 0x000836A0
BOOL CPlayer::IsOnHalfpipe() {
	if (this->surfaceFlags & eSURFACE_HALFPIPE) {
		if (this->angleFromUp < DEG(30) && this->IsTurnOverLimit()) {
			return FALSE;
		}
		if (this->speedForwards > KMH(25) || this->angleFromUp > DEG(30)) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x000836F0
void CPlayer::ResetAtStart(PlayerStart * member, BOOL victoryDance) {
	int i;
	this->HideTagSizeAndTarget();
	this->willPlayVictoryDance = victoryDance;
	for (i = 0; i < 18; i++) {
		this->stickMagnitudeHistory[i] = 0;
		this->stickAngleHistory[i] = 0;
	}
	this->animationLocked = 0;
	this->requestedAnimation = ePLAYERANIMATION_STAND;
	this->currentAnimation = ePLAYERANIMATION_STAND;
	this->eventAnimation = 0;
	this->invulnerableTimer = 0;
	this->flashTimer = 0;
	this->braking = 0;
	this->brakeAnimationActive = 0;
	this->turningAround = 0;
	this->deceleration = 0.0f;
	this->sliding = 0;
	this->skateLean = 0;
	this->stickReleased = 0;
	this->victoryAnimationStarted = 0;
	this->speedForwards = member->startSpeed;
	this->verticalSpeed = 0.0f;
	this->startFlags = member->startFlags;
	this->position.x = member->startPosition.x;
	this->position.y = member->startPosition.y;
	this->position.z = member->startPosition.z;
	for (i = 0; i < 3; i++) {
		this->angles[i] = member->startAngles[i];
		this->drawAngles[i] = member->startAngles[i];
	}
	this->movementState = member->movementState;
	this->triangleMove.x = 0.0f;
	this->triangleMove.y = 0.0f;
	this->triangleMove.z = 0.0f;
	this->triangleTurn = 0;
	this->triangleOffset.x = 0;
	this->triangleOffset.y = 0;
	this->triangleOffset.z = 0;
	this->contactPush.x = 0;
	this->contactPush.y = 0;
	this->contactPush.z = 0;
	this->lastPosition = this->position;
	this->moveVector.x = 0.0f;
	this->moveVector.y = 0.0f;
	this->moveVector.z = 0.0f;
	this->moveLength = 0.0f;
	this->groundY = this->position.y;
	this->wallOnLeft = 0;
	this->verticalGrind = 0;
	this->grindYaw = 0;
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TransformVertex(&this->bodyPoints[0], &this->probePoints[3]);
	TransformVertex(&this->bodyPoints[1], &this->probePoints[4]);
	TransformVertex(&this->bodyPoints[2], &this->probePoints[5]);
	TransformVertex(&this->bodyPoints[3], &this->probePoints[6]);
	TransformVertex(&this->bodyPoints[4], &this->probePoints[7]);
	PopMatrix();
	this->hasSprayCan = 0;
	this->sprayCanFrames = 0;
	this->sprayTarget.x = 0;
	this->sprayTarget.y = 0;
	this->sprayTarget.z = 0;
	this->sprayDelay = 0;
	this->tagMenuShown = 0;
	this->graffitiCamPos.x = 0.0f;
	this->graffitiCamPos.y = 0.0f;
	this->graffitiCamPos.z = 0.0f;
	this->onExcludedTag = 0;
	this->comboScore = 0;
	this->comboCount = 0;
	this->bumped = 0;
	this->bumpAnimation = 0;
	this->holdDamageTimer = 0;
	this->blendWeight = 1.0f;
	this->blendPhase = BLENDPHASE_FIRST;
	this->blendFromFrame = 0;
	this->blendProgress = 0;
	this->fastSkateBlend = 0.0f;
	this->slopeBlend = 0.0f;
	this->animationDone = 0;
	this->boostPoseWeight = 0.0f;
	this->animationSpeed = 0.0f;
	this->poseAnimation = 0;
	this->animationProgress = 0;
	this->pathStep = 2.0f;
	this->pathLookahead = 4.0f;
	this->drawOffset.x = 0.0f;
	this->drawOffset.y = 0.0f;
	this->drawOffset.z = 0.0f;
	this->sprayPlaying = 0;
	this->sprayingTag = 0;
	this->sprayWeight = 0.0f;
	this->sprayFrame = 0.0f;
	this->sprayAnimation = 0;
	this->tagOutline = 0;
	this->layersDisabled = 0;
	this->layerAnimation = 0;
	this->layerFramesLeft = 0;
	this->layerFrame = 0.0f;
	this->layerWeight = 0.0f;
	this->holdLayerWeight = 0.0f;
	this->holdLayerFrame = 0.0f;
	this->actionAnimation = 0;
	this->actionFramesLeft = 0;
	this->sprayTagId = -1;
	this->markTargetId = -1;
	this->outlineTagId = -1;
	this->actionFrame = 0.0f;
	this->actionWeight = 0.0f;
	this->carryAnimation = 0;
	this->carryFrame = 0.0f;
	this->autoBoostDelay = 0;
	this->lockOnFrames = 0;
	this->sprayHoldFrames = 0;
	this->sprayHeldLong = 0;
	this->autoskateSpraying = 0;
	this->autoskateNoTag = 0;
	this->itemDelay = 0;
	this->autoGrindTricks = 0;
	this->comboList = 0;
	this->comboIndex = 0;
	this->modelColour = 0xFFFFFFFF;
	this->streakIntensity = 0.0f;
	this->cameraMode = CAMMODE_DEFAULT;
	this->placeCameraBehind = 1;
	this->boostTimer = 0;
	this->boostTargetPoint = -1;
	this->boostEnded = 0;
	this->facingBackwards = 0;
	this->modelVisible = 0;
	this->animationFrame = 0.0f;
	memset(&this->groundPlane, 0, sizeof(this->groundPlane));
	memset(&this->surfacePlane, 0, sizeof(this->surfacePlane));
	this->airTrickPlaying = 0;
	this->modelIndex = 0;
	this->partModels[0] = ePLAYERMODEL_FACE;
	this->partModels[1] = ePLAYERMODEL_LEFTHAND;
	this->partModels[2] = ePLAYERMODEL_RIGHTHAND;
	this->stickLean = 0.0f;
	this->slopeAngle = NULL;
	this->dashTimer = 0;
	this->dashCooldown = 0;
	this->surfaceFlags = 0;
	this->slideSlopeAngle = 0;
	this->idleTimer = 0;
	this->angleFromUp = 0;
	this->stickFlicked = 0;
	this->groundObjectId = 0;
	this->groundObjectHeld = 0;
	this->hitRecoverFrames = 0;
	this->downHeading = 0;
	this->stageAttribute = 0;
	this->inWater = 0;
	this->waterAttribute = 0;
	this->waterPoint.x = 0.0f;
	this->waterPoint.y = 0.0f;
	this->waterPoint.z = 0.0f;
	this->airTop = 0.0f;
	this->jumpHeld = 0;
	this->airPhase = AIRPHASE_RISES;
	this->airState = AIRSTATE_JUMP;
	this->airStartY = 0.0f;
	this->airFrames = 0;
	this->airAnim = ePLAYERANIMATION_STAND;
	this->takeoffY = 0.0f;
	this->riseStep = 0.0f;
	this->fallStep = 0.0f;
	this->pitch = 0;
	this->steepTakeoff = 0;
	this->trickIndex = 0;
	this->unused_0xACC = 0;
	this->flipPlaying = 0;
	this->jumpCurveFrames = 0;
	this->phaseFrame = 0;
	this->airComboOpen = 0;
	this->airComboTimer = 0;
	this->minAirComboTime = 0;
	this->maxAirComboTime = 0;
	this->railOnStage = 0;
	this->railObjectId = 0;
	this->railSegment = 0;
	this->railT = 0.0f;
	this->railBackwards = 0;
	this->grindStopFrames = 0;
	this->skipRailSearch = 0;
	this->unused_0xB08 = 0;
	this->slopeFactor = 0.0f;
	this->grindComboStep = 1;
	this->grindComboSide = 0;
	this->verticalGrindUp = 0;
	this->railNormal.x = 0.0f;
	this->railNormal.y = 0.0f;
	this->railNormal.z = 0.0f;
	this->railFrontOnly = 0;
	this->ignoreHalfpipe = 0;
	this->trickLockout = 0;
	this->grindBraking = 0;
	this->grindComboTimer = 0;
	this->trickWindowStart = 0;
	this->trickWindowEnd = 0;
	this->trickWindowTimeout = 0;
	this->trickBoostFrames = 0;
	this->trickBoostStep = 0.0f;
	this->railPath = 0;
	this->railObjectPath = 0;
	this->railSide = 0;
	this->railFlags = 0;
	this->wallrideTimer = 0;
	this->savedPitch = 0;
	this->lastWallPlane = 0;
	memset(&this->wallPlane, 0, sizeof(this->wallPlane));
	this->wallAttribute = 0;
	this->slopeRatio = 0;
	this->handplantHeld = 0;
	this->leavingHandplant = 0;
	this->handplantPhase = HANDPLANT_STARTS;
	this->handplantFrames = 0;
	this->handplantAngleY = 0;
	this->halfpipeSpeed = 0;
	this->halfpipeBaseSpeed = 0;
	this->halfpipePushFrame = 0;
	this->halfpipeMinRiseSpeed = 0.0f;
	this->halfpipeAirVelocity.x = 0.0f;
	this->halfpipeAirVelocity.y = 0.0f;
	this->halfpipeAirVelocity.z = 0.0f;
	this->lipHeading = 0;
	this->airTurnBlend = 0.0f;
	this->lipQueryOn = 0;
	this->lipOnStage = 0;
	this->lipObjectId = 0;
	this->lipSegment = 0;
	this->lipT = 0.0f;
	this->lipBackwards = 0;
	this->lipPoint.x = 0.0f;
	this->lipPoint.y = 0.0f;
	this->lipPoint.z = 0.0f;
	this->lipPath = 0;
	this->lipObjectPath = 0;
	this->vsItemPicture = 0;
	this->powerupTimer = 0;
	this->throwCooldown = 0;
	this->throwPending = 0;
	this->projectileType = ePROJECTILE_MINE;
	this->ballMode = CCarriedBall::THROW_PASS;
	this->projectileTarget = -1;
	this->throwsBall = 0;
	this->throwDirection.x = 0.0f;
	this->throwDirection.y = 0.0f;
	this->throwDirection.z = 0.0f;
	this->throwWaitsForAnimation = 0;
	this->throwAnimation = 0;
	this->throwTimer = 0;
	this->opacity = 1.0f;
	this->ballHoldFrames = 0;
	this->invincible = FALSE;
	this->invisible = FALSE;
	this->contactAngle = 0;
	this->hitAnimationOver = 0;
	this->burnTimer = 0;
	this->ramTimer = 0;
	this->tiredTimer = 0;
	this->ramSpeed = 0.0f;
	this->dropFrames = 0.0f;
	this->dropFade = 0.0f;
	this->windowCounter = 0;
	this->windowNumber = 0;
	this->unused_0xFB8 = 0;
	this->lastTagType = 0;
	this->lockedOn = 0;
	this->lockOnPointId = -1;
	this->lockonCamPos.x = 0.0f;
	this->lockonCamPos.y = 0.0f;
	this->lockonCamPos.z = 0.0f;
	this->targeted = 0;
	for (i = 0; i < 3; i++) {
		this->holdSlots[i] = 0;
		this->holdPositions[i].x = 0.0f;
		this->holdPositions[i].y = 0.0f;
		this->holdPositions[i].z = 0.0f;
	}
	this->animationFlags = 0;
	this->animationLocked = 0;
	this->stageQueryRadius = 20.0f;
	memset(&this->stageQuery, 0, sizeof(this->stageQuery));
	this->exitNameShown = 0;
	this->unused_0x39C = 0;
	this->wrongWayFrames = 0;
	this->racePlaneNormal.x = 0.0f;
	this->racePlaneNormal.y = 0.0f;
	this->racePlaneNormal.z = 0.0f;
	this->victoryAnimationRequested = 0;
	this->victoryAnimationStarted = 0;
	this->talking = 0;
	this->talkCharacter = 0;
	this->talkPrompt = 0;
	this->talkAngle = 0;
	this->resetActionCounters();
	this->eventAnimation = 0;
	this->eventPose = 0;
	this->eventFrame = 0;
	this->transitionSeconds = 0.0f;
	this->transitionWeight = 0.0f;
	this->replacementModels[0] = NULL;
	this->replacementModels[1] = NULL;
	this->replacementModels[2] = NULL;
	this->eventModel0 = -1;
	this->eventModel1 = -1;
	this->eventModel2 = -1;
	this->StopLoopSounds();
}

// Address: 0x00083F50
void CPlayer::PlaceAt(D3DVECTOR * position, int * angles, float speed, float stickLean) {
	this->speedForwards = speed;
	this->verticalSpeed = 0.0f;
	this->stickLean = stickLean;
	PushIdentityMatrix();
	TranslateCoord(position);
	RotateX(angles[0]);
	RotateY(angles[1]);
	RotateZ(angles[2]);
	TransformVertex(&this->position, NULL);
	MatrixAngles(&this->angles[0]);
	PopMatrix();
	for (int i = 0; i < 3; i++) {
		this->drawAngles[i] = this->angles[i];
	}
	this->animationSpeed = 1.0f;
}

// Address: 0x0007EA00
void CPlayer::Exec1Event() {
	// A cutscene's character is posed every tick, but its frame count is in 60 Hz frames
	PlayerTickBegin();
	if (this->movementState == MOVESTATE_EVENT && !NetGhostIs(this)) {
		this->requestedAnimation = this->eventAnimation;
		// UpdatePose needs the move since the tick started. The scene may place the character every tick or once a
		// frame, so take the move over the whole frame and give each tick its share.
		PlayerTickState * tick = PlayerTickOf(this);
		if (g_playerStep == 1.0f) {
			tick->tickFrom = this->lastPosition;
		} else {
			if (g_playerFrame) {
				vDiff(&tick->eventMove, &this->position, &this->lastPosition);
			}
			tick->tickFrom.x = this->position.x - tick->eventMove.x * g_playerStep;
			tick->tickFrom.y = this->position.y - tick->eventMove.y * g_playerStep;
			tick->tickFrom.z = this->position.z - tick->eventMove.z * g_playerStep;
		}
		this->UpdatePose();
		if (g_playerFrame) {
			this->lastPosition = this->position;
		}
		if (this->eventModel0 != -1) {
			this->partModels[0] = this->eventModel0;
		}
		if (this->eventModel1 != -1) {
			this->partModels[1] = this->eventModel1;
		}
		if (this->eventModel2 != -1) {
			this->partModels[2] = this->eventModel2;
		}
		this->Blink();
		if (g_playerFrame) {
			this->frameCounter++;
		}
	}
}

// Address: 0x0007EA80
// Sets the colour of every material of a model tree (the low 24 bits), keeping each material's top byte
void CPlayer::SetModelColour(ModelMesh * mesh, DWORD colour) {
	for (; mesh != NULL; mesh = mesh->sibling) {
		ModelMeshPart * part = mesh->parts;
		for (UINT i = 0; i < mesh->partCount; i++, part++) {
			DWORD current;
			g_pMGameGLInterface->GetMaterialPart(part->texture, eMATERIALPART_DIFFUSE, &current);
			colour = ((current ^ colour) & 0xFFFFFF) ^ current;
			g_pMGameGLInterface->SetMaterialPart(part->texture, eMATERIALPART_DIFFUSE, colour);
		}
		this->SetModelColour(mesh->child, colour);
	}
}

// Address: 0x0007EB10
// Passes the player's up direction and position to the mission manager child 0xE8
void CPlayer::CreateLandingEffect() {
	D3DVECTOR up;
	D3DVECTOR dir;
	up.x = 0.0f;
	up.y = 1.0f;
	up.z = 0.0f;
	PushIdentityMatrix();
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	TransformNormal(&dir, &up);
	PopMatrix();
	CEffectManager * child = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (child != NULL) {
		child->CreateEffect(eEFFECT_LANDING, &this->position, &dir);
	}
}

// Address: 0x0007EB90
void CPlayer::SetCameraFade(UINT colour, float step) {
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL) {
		cam->SetFade(colour, step);
	}
}

// Address: 0x0007EBB0
UINT CPlayer::ParentNodeFlags() {
	return ((CPlayerInput *)this->getParentAction())->nodeFlags;
}

// Address: 0x0007EBC0
inline int CPlayer::Pitch(D3DVECTOR * v) {
	return -ATan(-v->z, v->y);
}

// Address: 0x0007EBE0
inline int CPlayer::Roll(D3DVECTOR * v) {
	return ATan(-v->x, FSqrt(v->z * v->z + v->y * v->y));
}

// Address: 0x0007EC20
// Slope of the plane with this normal at angle: intersects the vertical line at (Sin(angle), 0, Cos(angle)) with the
// plane through the origin
int CPlayer::SlopeAngle(int angle, D3DVECTOR * normal) {
	D3DVECTOR hit;
	CollisionPlane plane;
	CollisionLine line;
	line.point.x = Sin(angle);
	line.point.y = 0.0f;
	line.point.z = Cos(angle);
	line.direction.x = 0.0f;
	line.direction.y = 1.0f;
	line.direction.z = 0.0f;
	plane.point.x = 0.0f;
	plane.point.y = 0.0f;
	plane.point.z = 0.0f;
	plane.normal = *normal;
	plane.distance = 0.0f;
	if (IntersectLinePlane(&hit, &line, &plane)) {
		float horizontal = FSqrt(hit.x * hit.x + hit.z * hit.z);
		return ATan(hit.y, horizontal);
	}
	return DEG(90);
}

// Address: 0x0007ECF0
int CPlayer::AngleFromUp(D3DVECTOR * v) {
	return ATan(FSqrt(v->z * v->z + v->x * v->x), v->y);
}

// Address: 0x0007ED30
// Heading of the down direction of a rotation (X then Z), or the Y angle if that direction is vertical
int CPlayer::DownHeading(int * angles) {
	D3DVECTOR down;
	D3DVECTOR dir;
	down.x = 0.0f;
	down.y = -1.0f;
	down.z = 0.0f;
	PushIdentityMatrix();
	RotateX(angles[0]);
	RotateZ(angles[2]);
	TransposeMatrix();
	TransformNormal(&dir, &down);
	PopMatrix();
	if (dir.x == 0.0f && dir.z == 0.0f) {
		return angles[1];
	}
	return ATan(dir.x, dir.z);
}

// Address: 0x0007EDC0
// Point index of a path of count points. Past either end the path is extended by 100 per step along its first or last
// segment of at least 0.1.
void CPlayer::PathPoint(D3DVECTOR * out, GrindPathNode * points, int index, int count) {
	D3DVECTOR d;
	if (index < 0) {
		GrindPathNode * next = points + 1;
		do {
			vDiff(&d, &points->pos, &next->pos);
			next++;
		} while (vNorm(&d) < 0.1f);
		vNormalized(&d, &d);
		VSCALE(d, (float)-index * 100.0f);
		vSum(out, &points->pos, &d);
		return;
	}
	if (index >= count) {
		GrindPathNode * last = &points[count - 1];
		GrindPathNode * prev = &points[count - 2];
		do {
			vDiff(&d, &last->pos, &prev->pos);
			prev--;
		} while (vNorm(&d) < 0.1f);
		vNormalized(&d, &d);
		VSCALE(d, (float)(index - count + 1) * 100.0f);
		vSum(out, &last->pos, &d);
		return;
	}
	*out = points[index].pos;
}

// Address: 0x0007EF10
void CPlayer::PathNormal(D3DVECTOR * out, GrindPathNode * points, int index, int count) {
	if (index < 0) {
		*out = points[0].normal;
	} else if (index >= count) {
		*out = points[count - 1].normal;
	} else {
		*out = points[index].normal;
	}
}

// Address: 0x0007EF60
inline int CPlayer::Yaw(D3DVECTOR * v) {
	return ATan(v->x, v->z);
}

// Address: 0x0007EF80
inline int CPlayer::Elevation(D3DVECTOR * v) {
	return ATan(v->y, FSqrt(v->z * v->z + v->x * v->x));
}

// Address: 0x0007EFC0
// Heading on the plane: from its point to the projection of the point one unit ahead of the origin along the player's
// heading
int CPlayer::HeadingOnPlane(CollisionPlane * plane) {
	D3DVECTOR p;
	D3DVECTOR out;
	p.x = plane->point.x - Sin(this->angles[1]);
	p.y = plane->point.y;
	p.z = plane->point.z - Cos(this->angles[1]);
	DistanceToPlane(&out, &p, plane);
	return ATan(plane->point.x - out.x, plane->point.z - out.z);
}

// Address: 0x0007F030
// Whether two planes are nearly parallel and one of three points is within 0.1 of the first
BOOL CPlayer::IsSamePlane(CollisionPlane * a, CollisionPlane * b, D3DVECTOR * points) {
	if (vDot(&a->normal, &b->normal) < 0.985f) {
		return FALSE;
	}
	for (UINT i = 0; i < 3; i++) {
		if (DistanceToPlane(NULL, &points[i], a) < 0.1f) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0007F0A0
// Whether no point is more than 0.01 in front of the plane
BOOL CPlayer::AllBehindPlane(CollisionPlane * plane, D3DVECTOR * points, UINT count) {
	for (UINT i = 0; i < count; i++) {
		D3DVECTOR d;
		vDiff(&d, &points[i], &plane->point);
		if (vDot(&plane->normal, &d) > 0.01f) {
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x0007F110
void CPlayer::ContactPush(D3DVECTOR * out, CollisionContact * contact) {
	out->x = contact->plane.normal.x * contact->depth;
	out->y = contact->plane.normal.y * contact->depth;
	out->z = contact->plane.normal.z * contact->depth;
}

// Address: 0x0007F140
// Push-out vector of two contacts: half the sum of their pushes if the normals are within 30 degrees, else from the
// intersection of the two planes moved by their depths
void CPlayer::PushOut2(D3DVECTOR * out, CollisionContact * contacts) {
	if (FAbs(vDot(&contacts[0].plane.normal, &contacts[1].plane.normal)) > 0.866f
		&& contacts[0].depth != 0.0f && contacts[1].depth != 0.0f) {
		out->x = (contacts[1].depth * contacts[1].plane.normal.x + contacts[0].depth * contacts[0].plane.normal.x) * 0.5f;
		out->y = (contacts[1].plane.normal.y * contacts[1].depth + contacts[0].plane.normal.y * contacts[0].depth) * 0.5f;
		out->z = (contacts[1].plane.normal.z * contacts[1].depth + contacts[0].plane.normal.z * contacts[0].depth) * 0.5f;
		return;
	}
	CollisionPlane moved1;
	CollisionPlane moved2;
	CollisionLine line1;
	CollisionLine line2;
	D3DVECTOR p1;
	D3DVECTOR p2;
	moved1 = contacts[0].plane;
	moved1.point.x -= (moved1.normal.x * contacts[0].depth);
	moved1.point.y -= (moved1.normal.y * contacts[0].depth);
	moved1.point.z -= (moved1.normal.z * contacts[0].depth);
	moved1.distance = vDot(&moved1.point, &moved1.normal);
	moved2 = contacts[1].plane;
	moved2.point.x -= (moved2.normal.x * contacts[1].depth);
	moved2.point.y -= (moved2.normal.y * contacts[1].depth);
	moved2.point.z -= (moved2.normal.z * contacts[1].depth);
	moved2.distance = vDot(&moved2.point, &moved2.normal);
	IntersectPlanes(&line1, &contacts[0].plane, &contacts[1].plane);
	IntersectPlanes(&line2, &moved1, &moved2);
	DistanceBetweenLines(&p1, &p2, &line1, &line2);
	out->x = p1.x - p2.x;
	out->y = p1.y - p2.y;
	out->z = p1.z - p2.z;
}

// Address: 0x0007F340
// Sum of the pushes (normal times depth) of count contacts
void CPlayer::SumPushes(D3DVECTOR * out, CollisionContact * contacts, UINT count) {
	if (count > 0) {
		D3DVECTOR sum;
		vZero(&sum);
		for (UINT i = 0; i < count; i++) {
			sum.x += contacts[i].plane.normal.x * contacts[i].depth;
			sum.y += (contacts[i].plane.normal.y * contacts[i].depth);   // the brackets decide the order of the loads
			sum.z += contacts[i].plane.normal.z * contacts[i].depth;
		}
		out->x = sum.x;
		out->y = sum.y;
		out->z = sum.z;
	} else {
		out->x = 0.0f;
		out->y = 0.0f;
		out->z = 0.0f;
	}
}

// Address: 0x0007F4E0
BOOL CPlayer::IsTalkWaitOrTurn() {
	if (this->movementState >= MOVESTATE_TALKWAIT && this->movementState <= MOVESTATE_TALKTURN) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0007F500
inline BOOL CPlayer::IsInPlay() {
	if (this->movementState >= MOVESTATE_VICTORY && this->movementState <= MOVESTATE_CUTSCENE) {
		return FALSE;
	}
	return TRUE;
}

// Address: 0x0007F520
BOOL CPlayer::IsAutoskating() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction();
	if (state->state >= ePLAYERINPUT_AUTOSKATE && state->state <= ePLAYERINPUT_TELEPORTED) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0007F540
BOOL CPlayer::IsPadPlayerAutoskating() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction();
	if (state->state >= ePLAYERINPUT_AUTOSKATE && state->state <= ePLAYERINPUT_TELEPORTED && state->controller != -1) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0007F570
BOOL CPlayer::IsComputerPlayer() {
	return ((CPlayerInput *)this->getParentAction())->state == ePLAYERINPUT_ROUTE;
}

// Address: 0x0007F590
BOOL CPlayer::IsSkatingToTarget() {
	return ((CPlayerInput *)this->getParentAction())->state == ePLAYERINPUT_AUTOSKATE;
}

// Address: 0x0007F5B0
// Direction class of target seen from the player at from. Above speed 1.3888888: 3 behind, 7 ahead. Else by the
// larger component in the player's frame: 4 or 5 to the side, 6 in front, 2 behind.
int CPlayer::PushDirection(D3DVECTOR * from, D3DVECTOR * to) {
	D3DVECTOR local;
	D3DVECTOR forward;
	D3DVECTOR d;
	D3DVECTOR dir;
	vDiff(&d, to, from);
	forward.x = 0.0f;
	forward.y = 0.0f;
	forward.z = 1.0f;
	PushIdentityMatrix();
	RotateX(this->angles[0]);
	RotateZ(this->angles[2]);
	RotateY(this->angles[1]);
	TransformNormal(&dir, &forward);
	InverseMatrix();
	TransformVertex(&local, &d);
	PopMatrix();
	if (FAbs(this->speedForwards) > KMH(30)) {
		if (vDot(&dir, &d) < 0.0f) {
			return ePLAYERPUSH_BACK_FAST;
		}
		return ePLAYERPUSH_FORWARD_FAST;
	}
	if (FAbs(local.x) > FAbs(local.z)) {
		if (local.x > 0.0f) {
			return ePLAYERPUSH_RIGHT;
		}
		return ePLAYERPUSH_LEFT;
	}
	if (local.z > 0.0f) {
		return ePLAYERPUSH_FORWARD;
	}
	return ePLAYERPUSH_BACK;
}

// Address: 0x0007F6F0
// PushDirection with the player's heading and the pitch angleX.
int CPlayer::PushDirectionAtPitch(D3DVECTOR * from, D3DVECTOR * to, int angleX) {
	D3DVECTOR local;
	D3DVECTOR forward;
	D3DVECTOR d;
	D3DVECTOR dir;
	vDiff(&d, to, from);
	forward.x = 0.0f;
	forward.y = 0.0f;
	forward.z = 1.0f;
	PushIdentityMatrix();
	RotateY(this->angles[1]);
	RotateX(angleX);
	TransformNormal(&dir, &forward);
	InverseMatrix();
	TransformVertex(&local, &d);
	PopMatrix();
	if (FAbs(this->speedForwards) > KMH(30)) {
		if (vDot(&dir, &d) < 0.0f) {
			return ePLAYERPUSH_BACK_FAST;
		}
		return ePLAYERPUSH_FORWARD_FAST;
	}
	if (FAbs(local.x) > FAbs(local.z)) {
		if (local.x > 0.0f) {
			return ePLAYERPUSH_RIGHT;
		}
		return ePLAYERPUSH_LEFT;
	}
	if (local.z > 0.0f) {
		return ePLAYERPUSH_FORWARD;
	}
	return ePLAYERPUSH_BACK;
}

// Address: 0x0007F820
inline float CPlayer::StickMagnitude() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction();
	if (this->ramTimer <= 0 && this->tiredTimer <= 0) {
		return state->stickMagnitude;
	}
	return 1.0f;
}

// Address: 0x0007F850
inline UINT CPlayer::StickAngle() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction();
	if (this->ramTimer <= 0 && this->tiredTimer <= 0) {
		return state->stickAngle;
	}
	return this->angles[1];
}

// Address: 0x0007F880
inline UINT CPlayer::GetButtons() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction();
	if (this->ramTimer <= 0 && this->tiredTimer <= 0) {
		return PlayerTickMask(this, state->buttonMask);
	}
	return 0;
}

// Address: 0x0007F8B0
// Moves stickLean by 0.10040161 per call toward the stick direction (up to limit, at most 1), or back toward 0 when
// the stick is within 455 of the centre
void CPlayer::SmoothStick(int stick, float limit) {
	if (limit > 1.0f) {
		limit = 1.0f;
	}
	if (stick > 455) {
		this->stickLean += 0.10040161f * g_playerStep;
		if (this->stickLean >= limit) {
			this->stickLean = limit;
		}
	} else if (stick < -455) {
		this->stickLean -= 0.10040161f * g_playerStep;
		limit = -limit;
		if (this->stickLean <= limit) {
			this->stickLean = limit;
		}
	} else if (this->stickLean > 0.0f) {
		this->stickLean -= 0.10040161f * g_playerStep;
		if (this->stickLean < 0.0f) {
			this->stickLean = 0.0f;
		}
	} else if (this->stickLean < 0.0f) {
		this->stickLean += 0.10040161f * g_playerStep;
		if (this->stickLean > 0.0f) {
			this->stickLean = 0.0f;
		}
	} else {
		this->stickLean = 0.0f;
	}
}

// Address: 0x0007F9B0
UINT CPlayer::playerRNG(UINT maxNonInclusive) {
	UINT value = *(UINT *)&this->speedForwards + this->frameCounter + this->randomSeed;
	this->randomSeed *= 0x103;
	return value % maxNonInclusive;
}

// Address: 0x0007F9E0
BOOL CPlayer::IsTurnOverLimit() {
	if (this->hitRecoverFrames == 0 && this->stickMagnitudeHistory[0] > 0.0f) {
		int d = ABS(AngleDiff(this->angles[1], this->stickAngleHistory[0]));
		if (d > this->stats->move[this->invincible].angleLimit) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0007FA70
void CPlayer::FillStickHistory() {
	for (int i = 1; i < 18; i++) {
		this->stickMagnitudeHistory[i] = this->stickMagnitudeHistory[0];
		this->stickAngleHistory[i] = this->stickAngleHistory[0];
	}
}

// Address: 0x0007FAA0
BOOL CPlayer::IsSlideButtonPressed() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction();
	UINT mask;
	if (this->ramTimer <= 0 && this->tiredTimer <= 0) {
		mask = PlayerTickMask(this, state->buttonMask);
	} else {
		mask = 0;
	}
	if (mask & ePLAYERBUTTON_SLIDEPRESSED) {
		state = (CPlayerInput *)this->getParentAction();
		if (state->state < ePLAYERINPUT_AUTOSKATE || state->state > ePLAYERINPUT_TELEPORTED) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0007FAF0
void CPlayer::UpdateStickReleased() {
	if (this->stickMagnitudeHistory[0] == 0.0f) {
		this->stickReleased = 1;
	}
}

// Address: 0x0007FB10
BOOL CPlayer::IsStickRealigned() {
	if (ABS(AngleDiff(this->angles[1], this->stickAngleHistory[0])) < DEG(60) && this->stickReleased != 0) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0007FB80
BOOL CPlayer::LeanToStick() {
	BOOL result = FALSE;
	int d = AngleDiff(this->angles[1], this->stickAngleHistory[0]);
	if (d <= -DEG(60) && ABS(d) >= -this->stats->move[this->invincible].angleLimit) {
		this->skateLean += 0.1f * g_playerStep;
		if (this->skateLean > 1.0f) {
			this->skateLean = 1.0f;
		}
		result = TRUE;
	}
	if (d >= DEG(60) && ABS(d) <= this->stats->move[this->invincible].angleLimit) {
		this->skateLean -= 0.1f * g_playerStep;
		if (this->skateLean < -1.0f) {
			this->skateLean = -1.0f;
		}
		return TRUE;
	}
	return result;
}

// Address: 0x0007FC60
void CPlayer::subtractCans(UINT count) {
	this->cans -= count;
	if (this->cans < 0) {
		this->cans = 0;
	}
}

// Address: 0x0007FC90
BOOL CPlayer::cansGreaterOrEqual(int n) {
	if (((CPlayerInput *)this->getParentAction())->state == ePLAYERINPUT_ROUTE) {
		return TRUE;
	}
	return this->cans >= n;
}

// Address: 0x0007FCC0
// Number of set entries of holdSlots[3].
inline int CPlayer::CountHolders() {
	int n = 0;
	if (this->holdSlots[0] != 0) {
		n = 1;
	}
	if (this->holdSlots[1] != 0) {
		n++;
	}
	if (this->holdSlots[2] != 0) {
		n++;
	}
	return n;
}

// Address: 0x0007FCF0
void CPlayer::UseDefaultStats(BOOL defaultStats) {
	if (defaultStats) {
		this->stats = &g_defaultStats;
		return;
	}
	this->stats = this->characterStats;
}

// Address: 0x0007FD20
void CPlayer::HideTagSizeAndTarget() {
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (this->tagSizeShown != 0) {
		if (cam != NULL) {
			SetWindowParts(cam->windowID, eWINDOWPART_TAGSIZE, FALSE);
		}
		this->tagSizeShown = 0;
	}
	if (this->markTargetShown != 0) {
		this->markTargetShown = 0;
		if (cam != NULL) {
			UpdateWindowSprite(cam->windowID, this->markTargetId, NULL, eWINDOWSPRITE_REMOVE);
		}
	}
}

// Address: 0x0007FDA0
void CPlayer::resetActionCounters() {
	this->jumpCountDelay = 0;
	this->jumpCount = 0;
	this->grindRun = 0;
	this->grindLongest = 0;
	this->framesGrinded = 0;
	this->boosted = 0;
	this->boostDashDone = 0;
	this->turnCount = 0;
	this->wallrideCount = 0;
	this->verticalGrindRun = 0;
	this->verticalGrindLongest = 0;
	this->framesVerticalGrinded = 0;
	this->distanceTravelledWhileLockedOn = 0;
	this->lockDashed = 0;
	this->lockDashDone = 0;
	this->wasSliding = 0;
	this->shuffleDone = 0;
	this->grindBraked = 0;
	this->grindBrakeDone = 0;
	this->consecutiveGrindXTricks = 0;
	this->consecutiveGrindYTricks = 0;
	this->halfpipeAirCount = 0;
	this->maxAirSpeed = 0.0f;
	this->handplantCount = 0;
	this->backflipCount = 0;
	this->airXTricks = 0;
	this->airComboXTrickCount = 0;
	this->airYTricks = 0;
	this->airComboYTrickCount = 0;
	this->passedBall = 0;
	this->grindComboCount = 0;
	this->airTricks = 0;
	this->airComboCount = 0;
}

// Address: 0x0007FE70
// Sets the cans, the stamina in percent of the maximum and the held item (0 clears it). Negative values leave a
// quantity unchanged. Full stamina also clears the saved stamina of all 32 players.
void CPlayer::SetCansStaminaItem(int cans, int staminaPercent, int item) {
	if (cans >= 0) {
		this->cans = cans;
		if (cans > this->cansMax) {
			this->cans = this->cansMax;
		}
		PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			PlayerCamera::SetWindowSprayCans(cam->windowID, this->cans);
		}
	}
	if (staminaPercent >= 0) {
		this->stamina = this->staminaMax * staminaPercent / 100;
	}
	if (item >= 0) {
		if (item == 0) {
			this->heldItem = ITEM_NONE;
		} else {
			this->heldItem = item;
		}
	}
	if (staminaPercent == 100) {
		for (UINT i = 0; i < 32; i++) {
			g_lpActMan->SetGlobal((eGLOBAL)(i + eGLOBAL_STAMINA_BASE), (DWORD)-1);
		}
	}
}

// Address: 0x0007FF30
void CPlayer::SaveStart() {
	this->startPosition = this->position;
	this->startAngles[0] = this->angles[0];
	this->startAngles[1] = this->angles[1];
	this->startAngles[2] = this->angles[2];
	this->startSection = this->racePathMember->section;
}

// Address: 0x0007FF90
void CPlayer::EnterEvent() {
	this->movementState = MOVESTATE_EVENT;
	this->currentAnimation = ePLAYERANIMATION_STAND;
}

// Address: 0x0007FFB0
void CPlayer::SetEventPose(Motion * pose, float blendSeconds, float frame) {
	this->eventFrame = frame;
	this->eventAnimation = ePLAYERANIMATION_EVENT;
	this->transitionSeconds = blendSeconds;
	if (blendSeconds > 0.0f) {
		this->transitionWeight = 0.0f;
	} else {
		this->transitionWeight = 1.0f;
	}
	this->eventPose = pose;
}

// Address: 0x00080010
int CPlayer::HasAnimationFinished() {
	return this->animationDone;
}

// Address: 0x00080020
CSprayTagTimer::CSprayTagTimer(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT tag, DWORD * values)
	: CActBase(lpParent, ActID, ActFlag) {
	this->tagId = tag;
	this->framesLeft = 60;
	this->delayedFrontTagState = values[0];
	this->delayedBackTagState = values[1];
}

// Address: 0x00080070
CSprayTagTimer::~CSprayTagTimer() {
}

// Address: 0x00080080
void CSprayTagTimer::Exec0Default() {
	if (--this->framesLeft == 0) {
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->tagId);
		if (tag != NULL) {
			tag->delayedFrontTagState = this->delayedFrontTagState;
			tag->delayedBackTagState = this->delayedBackTagState;
		}
		DELETE_ACTION(this);
	}
}

// Address: 0x00084010
CPlayerStandIn::CPlayerStandIn(UINT charId, D3DVECTOR * position, int * angles, int unused) {
	this->stateID = eACTID_NOTINDEXED;
	this->record = new TalkCharRecord;
	this->record->state = ePLAYERINPUT_EVENT;
	this->record->startFlags = 0;
	this->record->speedAtStart = 0;
	PushIdentityMatrix();
	TranslateCoord(position);
	RotateX(angles[0]);
	RotateY(angles[1]);
	RotateZ(angles[2]);
	TransformVertex(&this->record->position, NULL);
	MatrixAngles(this->record->startAngles);
	PopMatrix();
	this->record->movementState = MOVESTATE_EVENT;
	this->record->recordOffset = 0;
	this->record->inputRecord = 0;
	this->record->path = 0;
	for (UINT i = 4; i < 32; i++) {
		if (g_lpActMan->ActionIDAvail((eACTID)(i + eACTID_PLAYERINPUT_MIN))
			&& g_lpActMan->GetGlobal((eGLOBAL)(i + eGLOBAL_PLAYERSTART_BASE)) == 0) {
			this->stateID = (eACTID)(i + eACTID_PLAYERINPUT_MIN);
			g_lpActMan->SetGlobal((eGLOBAL)(i + eGLOBAL_CHARID_BASE), charId);
			g_lpActMan->SetGlobalPointer((eGLOBAL)(i + eGLOBAL_PLAYERSTART_BASE), this->record);
			g_lpActMan->SetGlobal((eGLOBAL)(i + eGLOBAL_CONTROLLER_BASE), (DWORD)-1);
			g_lpActMan->SetGlobal((eGLOBAL)(i + eGLOBAL_ENDPOS), 0);
			g_lpActMan->SetGlobal((eGLOBAL)(i + eGLOBAL_VICTORYDANCE_BASE), 1);
			return;
		}
	}
}

CPlayerStandIn::~CPlayerStandIn() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		DELETE_ACTION(state);
	}
	delete this->record;
}

// Address: 0x000841C0
void CPlayerStandIn::PlacePlayerAt(D3DVECTOR * position, int * angles, float speed, float stickLean) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->PlaceAt(position, angles, speed, stickLean);
		}
	}
}

// Address: 0x000800D0
void CPlayerStandIn::PlayAnimation(int animation) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->animationDone = 0;
			player->eventAnimation = animation;
		}
	}
}

// Address: 0x00080110
void CPlayerStandIn::SetPose(Motion * pose, float blendSeconds, float frame) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->SetEventPose(pose, blendSeconds, frame);
		}
	}
}

// Address: 0x00080150
void CPlayerStandIn::SetPartModels(int model0, int model1, int model2) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->eventModel0 = model0;
			player->eventModel1 = model1;
			player->eventModel2 = model2;
		}
	}
}

// Address: 0x000801A0
void CPlayerStandIn::SetReplacementModels(CModel * model0, CModel * model1, CModel * model2) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->replacementModels[0] = model0;
			player->replacementModels[1] = model1;
			player->replacementModels[2] = model2;
		}
	}
}

// Address: 0x000801F0
int CPlayerStandIn::IsAnimationDone() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->stateID);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			return player->animationDone;
		}
	}
	return 0;
}

// Address: 0x00080230
// Rotation angles (X, Y, Z) of the current matrix.
void MatrixAngles(int * angles) {
	D3DVECTOR up;
	D3DVECTOR ahead;
	D3DVECTOR y;
	D3DVECTOR z;
	D3DVECTOR t;
	up.x = 0.0f;
	up.y = 1.0f;
	up.z = 0.0f;
	TransformNormal(&y, &up);
	ahead.x = 0.0f;
	ahead.y = 0.0f;
	ahead.z = 1.0f;
	TransformNormal(&z, &ahead);
	angles[0] = -ATan(-y.z, y.y);
	angles[2] = ATan(-y.x, FSqrt(y.y * y.y + y.z * y.z));
	PushIdentityMatrix();
	RotateX(angles[0]);
	RotateZ(angles[2]);
	InverseMatrix();
	TransformNormal(&t, &z);
	PopMatrix();
	angles[1] = ATan(t.x, t.z);
}

// Address: 0x0020D838
MovementStateFunc g_movementFrameMethods[28] = {
	&CPlayer::UpdateSkateFrame,
	&CPlayer::UpdateSkateFrame,
	&CPlayer::UpdateAirFrame,
	&CPlayer::UpdateGrindFrame,
	&CPlayer::UpdateWallrideFrame,
	&CPlayer::UpdateHalfpipeSkateFrame,
	&CPlayer::UpdateHalfpipeAirFrame,
	&CPlayer::UpdateHandplantFrame,
	&CPlayer::UpdateIdleFrame,
	&CPlayer::UpdateGroundHitFrame,
	&CPlayer::UpdateAirHitFrame,
	&CPlayer::UpdateStageFallFrame,
	&CPlayer::UpdateStageFallFrame,
	&CPlayer::UpdateStageFallFrame,
	&CPlayer::UpdateStageFallFrame,
	&CPlayer::UpdateStageFallFrame,
	&CPlayer::UpdateStageFallFrame,
	&CPlayer::UpdateGroundHitFrame,
	&CPlayer::UpdateGroundHitFrame,
	&CPlayer::UpdateGroundHitFrame,
	&CPlayer::Nop0Arg,
	&CPlayer::Nop0Arg,
	&CPlayer::Nop0Arg,
	&CPlayer::UpdateTalkFrame,
	&CPlayer::UpdateTalkWaitFrame,
	&CPlayer::UpdateTalkTurnFrame,
	&CPlayer::Nop0Arg,
	NULL
};

// Address: 0x0020D8A8
MovementStateFunc g_movementStateMethods[28] = {
	&CPlayer::UpdateSkateState,
	&CPlayer::UpdateSkateState,
	&CPlayer::UpdateAirborneState,
	&CPlayer::UpdateGrindState,
	&CPlayer::UpdateWallrideState,
	&CPlayer::UpdateHalfpipeSkateState,
	&CPlayer::UpdateHalfpipeAirState,
	&CPlayer::UpdateHandplant,
	&CPlayer::UpdateHideTagSizeAndTarget,
	&CPlayer::UpdateLightHit,
	&CPlayer::UpdateHeavyHit,
	&CPlayer::UpdateDrown,
	&CPlayer::SkateWhenAnimationDone,
	&CPlayer::UpdatePitToStart,
	&CPlayer::SkateWhenAnimationDone,
	&CPlayer::UpdatePit,
	&CPlayer::SkateWhenAnimationDone,
	&CPlayer::UpdateDrop,
	&CPlayer::UpdateCrawl,
	&CPlayer::UpdateRise,
	&CPlayer::Nop0Arg,
	&CPlayer::SkateIfVictoryDance,
	&CPlayer::Nop0Arg,
	&CPlayer::UpdateHideTagSizeAndTarget,
	&CPlayer::UpdateTalkWaitState,
	&CPlayer::UpdateTalkTurnState,
	&CPlayer::UpdateHideTagSizeAndTarget,
	0
};

// Address: 0x0020D918
UINT g_holdBoneIndices[3] = { 12, 7, 16 };
