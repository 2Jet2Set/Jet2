/* The other players of the online world (host/online.cpp), shown in this game.

Each game runs only its own player. Another player in the same place gets a stand-in (CPlayerStandIn, as in
cutscenes: a CPlayer that no pad controls), moved each tick to the position and pose their game sent.
host/online.cpp predicts the position to the present. Cans, rivals and police aren't shared.

Only this game's player is pushed, bumped or knocked down by a stand-in (CPlayer::TakePlayerContact). Stand-ins are
on the player's team, so a ram costs no health.

NetGhostsTick runs once a tick before the actions (CActMan::RunFrame). A stand-in's CPlayer skips its own code and
runs NetGhostMeet and NetGhostPose instead (PlayerHelpers.cpp). */
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "PlayerHelpers.hpp"
#include "PlayerTick.hpp"
#include "../Files/Files.hpp"
#include "Motion.hpp"
#include "../Mission/CMission.hpp"
#include "../Mission/RacePathManager.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "PlayerStateTables.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "../Stage/CSysBoxRegionManager.hpp"

Motion * NewAnimation(Motion * anim, UINT frames);
#include "../../MUSASHI/MMath.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../Hud/CTextRenderer.hpp"
#include "../Sound/TrtSoundXbox.hpp"

// Must match GhostState in host/netwire.h
struct NetGhostState {
	int   place;       // chapter * 1000 + mission, -1 when not in play
	int   character;
	float position[3];
	int   angles[3];
	float root[3];              // pose: position of the first bone, rotation of each (0x10000 a turn)
	int   bones;
	short rotation[48][3];
	float move[3];              // the body's move per 60 Hz frame
	int   contact;              // 0: no body, else 1 + its kind (1 down, 2 invincible, 3 boosting)
	float velocity[3];          // set by the host: units a second
	int   leap;                 // set by the host: counts teleports
	int   lap, section;         // in a race: laps done and the next gate of the track
	float gate;                 // distance to that gate
	unsigned stamp;             // set by the host: when it was made
	BYTE  loops, sounds, sound[4];   // loops playing, count of other sounds made, the last four
};
enum { GHOSTS = 28 };
extern "C" int HostInStory(void);   // host/start.cpp
extern "C" void HostNetGhostSend(const NetGhostState * mine);         // this game's player, each tick
extern "C" int  HostNetGhostGet(int index, NetGhostState * theirs);   // another player now, 0 if there is none

extern void HostLog(const char * format, ...);
extern "C" void HostSkinOwner(int ghost);   // host/skins.cpp
extern "C" UINT HostNetModelId(int ghost, int character);   // host/skins.cpp: character | k << 16 for a model of its own
extern "C" void HostNetModelHeld(UINT id);
extern "C" void HostScreen(const char * format, ...);   // host/script.cpp
extern "C" void HostNetModelFreed(UINT id);
struct Ghost {
	CPlayerStandIn * holder;
	CPlayer *       player;      // the stand-in, once the game has made it
	CActBase *      input;       // its player state, once made
	int             character;   // id its files are loaded by: their character, or a variant with their own model
	int             changing;    // ticks since they asked for another character
	int             waiting;     // ticks until the next try, when no slot was free
	Motion *        pose;        // the pose shown: one frame with the bones of the stand-in's character
	NetGhostState   state;
	BOOL            plain;       // no slot free: drawn as a plain model (NetGhostPlainModels)
	Motion *        plainPose;   // made once per character
	BOOL            tag;         // has a tag on its back (Tagger's Tag)
	BOOL            tagSet;      // the tag has been set up
	float           tagSeen, tagOwed;   // stamina left last tick, and spray not yet reported
	double          tagSent, tagQuiet;  // when it was last reported and last sprayed (game clock)
};
static Ghost s_ghosts[GHOSTS];
static CPlayer * PlayerOfState(eACTID stateID) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(stateID);
	return state ? (CPlayer *)g_lpActMan->GetAction(state->childActID) : NULL;
}

extern "C" int HostNetGhostIsBot(int index);
// The nearest other player in this place within a distance of a point, or -1. bots: only bots.
static int s_place = -1;
static const float HIDDEN = 100000.0f;   // spectators are reported this far below their position
BOOL NetRaceWatching();                                // Mission/NetRace.cpp: this player is spectating an event
BOOL NetRaceWatchView(D3DVECTOR * at, int * angleY);   // where the player they watch is
int NetGhostNear(const D3DVECTOR * at, float within, BOOL bots) {
	int found = -1;
	float least = within * within;
	for (int i = 0; i < 28 && s_place >= 0; i++) {
		NetGhostState other;
		if (!HostNetGhostGet(i, &other) || other.place != s_place || (bots && !HostNetGhostIsBot(i)) || other.position[1] < -HIDDEN / 2) continue;
		float dx = other.position[0] - at->x, dy = other.position[1] - at->y, dz = other.position[2] - at->z, d = dx * dx + dy * dy + dz * dz;
		if (d < least) least = d, found = i;
	}
	return found;
}

// Another player's position in this place, for the pause screen's map. FALSE if they aren't here.
BOOL NetGhostWhere(int index, D3DVECTOR * at) {
	NetGhostState other;
	if (!HostInStory() || s_place < 0 || index < 0 || index >= GHOSTS || !HostNetGhostGet(index, &other) || other.place != s_place) return FALSE;
	if (other.position[1] < -HIDDEN / 2) return FALSE;   // a spectator
	if (HostNetGhostIsBot(index)) return FALSE;           // the map shows players, not bots
	at->x = other.position[0], at->y = other.position[1], at->z = other.position[2];
	return TRUE;
}

// Position and heading another player is shown at, for a spectator's camera
BOOL NetGhostPlace(int index, D3DVECTOR * at, int * angleY) {
	NetGhostState other;
	if (index < 0 || index >= GHOSTS || s_place < 0 || !HostNetGhostGet(index, &other) || other.place != s_place) return FALSE;
	at->x = other.position[0], at->y = other.position[1], at->z = other.position[2];
	if (s_ghosts[index].player != NULL) *at = s_ghosts[index].player->position;   // as drawn
	*angleY = other.angles[1];
	return TRUE;
}

// Sounds this game's player made, to send to the others (Sound/PlayerSounds.cpp)
static BYTE s_sounds, s_sound[4];
void NetGhostSound(const CPlayer * player, UINT sound) {
	if (player != PlayerOfState(eACTID_PLAYERINPUT_MIN)) return;
	memmove(s_sound, s_sound + 1, sizeof s_sound - 1);
	s_sound[sizeof s_sound - 1] = (BYTE)sound;
	s_sounds++;
}

BOOL NetGhostIs(const CPlayer * player) {
	for (int i = 0; i < GHOSTS; i++)
		if (s_ghosts[i].player == player) return TRUE;
	return FALSE;
}

// The ghost index of a stand-in, or -1
int NetGhostIndex(const CPlayer * player) {
	for (int i = 0; i < GHOSTS; i++)
		if (player != NULL && s_ghosts[i].player == player) return i;
	return -1;
}

extern UINT g_sphereColliderPartIds[12];   // PlayerCollision.cpp

// This player's body in the collisions (CPlayer::SetupSphereQuery), to send to the others
static CPlayer * s_bodyPlayer;
static UINT      s_bodyFrame;
static int       s_bodyKind;
static D3DVECTOR s_bodyMove;

void NetGhostBody(CPlayer * player, int kind) {
	if (player->controllerIndex != 0 || player->colliderSphere1->partCnt == 0) return;
	s_bodyPlayer = player;
	s_bodyFrame = player->frameCounter;
	s_bodyKind = kind;
	s_bodyMove = player->colliderSphere1->parts[0].velocity;
}

// Whether another player's body doesn't lift this one. Each game pushes only its own player, so two on top of each
// other would lift in turn and climb into the sky.
BOOL NetGhostNoLift(const CPlayer * player) {
	if (player->controllerIndex != 0) return FALSE;
	for (int i = 0; i < GHOSTS; i++)
		if (s_ghosts[i].player != NULL) return TRUE;
	return FALSE;
}

// Tells another player they were rammed with a boost dash (CPlayer::TakePlayerContact)
extern "C" void HostNetItemAt(int kind, const float at[3], int ghost);
double HostGameSeconds();   // host/device.cpp
void NetGhostRammed(int controller) {
	for (int i = 0; i < GHOSTS; i++) {
		Ghost & g = s_ghosts[i];
		if (g.player == NULL || (int)(g.player->controllerIndex & 0xFF) != (controller & 0xFF)) continue;
		static double told[GHOSTS];
		if (HostGameSeconds() - told[i] < 1.0) return;
		told[i] = HostGameSeconds();
		HostNetItemAt(6, &g.player->position.x, i);
		HostLog("this player rammed ghost %d", i);
		return;
	}
}

BOOL NetRaceApart();   // Mission/NetRace.cpp: no collisions between players at a race's start and just after

// Replaces CPlayer::Exec0Default: adds the body to the collisions and, in an event, the lock-on point
extern "C" int HostNetInEvent(void);   // host/online.cpp
void NetGhostMeet(CPlayer * player) {
	for (int i = 0; i < GHOSTS; i++) {
		Ghost & g = s_ghosts[i];
		if (g.player != player) continue;
		CPlayer * me = PlayerOfState(eACTID_PLAYERINPUT_MIN);
		RegisteredPoint * point = g_pointRegistry.FindPoint(player->ownLockOnPoint);
		// bots have no body
		BOOL body = me != NULL && g.state.contact >= 1 && g.state.contact <= 4 && !NetRaceApart() && !HostNetGhostIsBot(i);
		if (point != NULL) {
			point->team = -1;   // no team, since a boost only locks on to points of other teams
			point->position = player->position;
			point->position.y += 12.0f;
			point->enabled = body && (HostNetInEvent() || (me->heldItem >= ITEM_BOMB1 && me->heldItem <= ITEM_BOMB3));
		}
		if (!body) return;
		UINT id = ((me->team << 8 | (player->controllerIndex & 0xFF)) << 16) | (UINT)(g.state.contact - 1) << 8;
		player->sphereQuery.mask1 = 1;
		player->sphereQuery.mask2 = 1;
		for (UINT part = 0; part < player->colliderSphere1->partCnt; part++) {
			player->colliderSphere1->parts[part].type = 0;
			player->colliderSphere1->parts[part].subtype = g_sphereColliderPartIds[part % 12] | id;
		}
		PushMatrix();
		TranslateCoord(&player->position.x);
		RotateX(player->drawAngles[0]);
		RotateZ(player->drawAngles[2]);
		RotateY(player->drawAngles[1]);
		g_collisionManager.TransformSphereCollider(player->colliderSphere1, player->colliderSphereTemplate);
		// the move their game sent, not the stand-in's move between ticks
		for (UINT part = 0; part < player->colliderSphere1->partCnt; part++) {
			player->colliderSphere1->parts[part].velocity.x = g.state.move[0];
			player->colliderSphere1->parts[part].velocity.y = g.state.move[1];
			player->colliderSphere1->parts[part].velocity.z = g.state.move[2];
		}
		g_collisionManager.addColliderSphereQuery(&player->sphereQuery);
		PopMatrix();
		return;
	}
}

static void FillPose(Motion * pose, const NetGhostState & state) {
	int bones = state.bones < (int)pose->bones ? state.bones : (int)pose->bones;
	if (bones > 48) bones = 48;
	for (int b = 0; b < bones; b++) {
		AngleTriple * rotation = pose->keys[b].arrays.rotation;
		rotation->x = state.rotation[b][0];
		rotation->y = state.rotation[b][1];
		rotation->z = state.rotation[b][2];
	}
	if (bones > 0) {
		D3DVECTOR * root = pose->keys[0].arrays.translation;
		root->x = state.root[0];
		root->y = state.root[1];
		root->z = state.root[2];
	}
}

// A standing bot sends no pose, so loop the character's idle dance (animation 0xDA) at 30 frames a second. FALSE if
// it has none.
static BOOL DancePose(ModelMesh * meshes, Motion * pose, Motion * dance, int i) {
	if (dance == NULL || dance->frames < 2) return FALSE;
	PoseTreeAtTime(meshes, pose, 0, dance, (float)fmod(GetTickCount() * 0.03 + i * 37.0, (double)(dance->frames - 1)));
	return TRUE;
}

// Replaces CPlayer::Exec1Default
void NetGhostPose(CPlayer * player) {
	for (int i = 0; i < GHOSTS; i++) {
		Ghost & g = s_ghosts[i];
		if (g.player != player) continue;
		PlayerTickBegin();
		PlayerTickOf(player)->tickFrom = player->position;
		player->position.x = g.state.position[0];
		player->position.y = g.state.position[1];
		player->position.z = g.state.position[2];
		for (int a = 0; a < 3; a++) {
			player->angles[a] = g.state.angles[a];
			player->drawAngles[a] = g.state.angles[a];
		}
		player->speedForwards = 0.0f;
		player->animationSpeed = 1.0f;
		if (g.pose == NULL && player->pose != NULL) {
			// start from the stand-in's own pose to keep its bone sizes
			g.pose = NewAnimation(player->pose, 1);
			if (g.pose != NULL) PoseTreeAtTime(player->models[0]->meshes, g.pose, 0, player->pose, 0.0f);
		}
		if (g.pose != NULL) {
			if (g.state.bones > 0 || !DancePose(player->models[0]->meshes, g.pose, player->animationFiles[g_playerAnimEntries[0xDA].fileIndex], i))
				FillPose(g.pose, g.state);
			player->SetEventPose(g.pose, 0.0f, 0.0f);
			player->requestedAnimation = player->eventAnimation;
			player->UpdatePose();
		}
		player->Blink();
		if (g_tick60) {
			player->lastPosition = player->position;
			player->frameCounter++;
		}
		return;
	}
}

// Draws a player's name above their head, with the camera's matrix set (CPlayer::DrawListDefault, pass 5). It's drawn
// with the HUD, so it shows through walls, and fades out with distance.
extern "C" int HostNetGhostName(int index, char * text, int size);   // host/online.cpp
extern "C" int HostNetGhostIsBot(int index);
extern "C" int HostNetGhostGang(int index);
extern "C" int HostNetReputation(int index);
extern "C" unsigned HostGangColour(int gang);
extern "C" unsigned HostNetGhostColour(int index);   // the colour of their name: their own, or their gang's
// Jumps move the position itself, so a height above it follows them into the air
static const float NAME_HEIGHT = 20.0f;                   // above the feet, just over the head
static const float NAME_NEAR = 350.0f, NAME_FAR = 700.0f;  // opaque up to NAME_NEAR away, gone at NAME_FAR
static const float NAME_SCALE = 0.5f;

extern "C" int HostNamesHidden(void);   // host/input.cpp, the H key
extern "C" int HostNetGhostCash(int index);       // host/online.cpp
BOOL NetRaceBracket();   // Mission/NetRace.cpp
static void Nameplate(int i, const D3DVECTOR & position) {
	if (NetRaceBracket()) return;
	if (HostNamesHidden()) return;
	char name[32];
	if (!HostNetGhostName(i, name, sizeof name)) return;
	D3DVECTOR head = position, view;
	head.y += NAME_HEIGHT;
	TransformVertex(&view.x, &head.x);
	if (view.z < 1.0f || view.z > NAME_FAR) return;
	float alpha = view.z <= NAME_NEAR ? 1.0f : (NAME_FAR - view.z) / (NAME_FAR - NAME_NEAR);
	float screen[2];
	g_pMGameGLInterface->ProjectToScreen(screen, &view);
	float x = screen[0] - TextStringWidth(NAME_SCALE, name) * 0.5f, y = screen[1] - 16.0f;
	DWORD a = (DWORD)(alpha * 255.0f);
	drawText(x + 1.0f, y + 1.0f, 1.1f, (a * 0xA0 / 255) << 24, NAME_SCALE, NAME_SCALE, name);   // shadow
	drawText(x, y, 1.1f, a << 24 | HostNetGhostColour(i), NAME_SCALE, NAME_SCALE, name);
	// outside events, their reputation and cash above the name (bots have neither)
	if (HostNetInEvent()) return;
	int reputation = HostNetReputation(i), cash = HostNetGhostCash(i);
	if (reputation < 0) return;
	char number[40];
	if (cash >= 0) sprintf(number, "%d   $$%d", reputation, cash);   // "$$" prints a dollar sign, a single '$' starts a text code
	else sprintf(number, "%d", reputation);
	x = screen[0] - TextStringWidth(NAME_SCALE, number) * 0.5f, y -= 13.0f;
	drawText(x + 1.0f, y + 1.0f, 1.1f, (a * 0xA0 / 255) << 24, NAME_SCALE, NAME_SCALE, number);
	drawText(x, y, 1.1f, a << 24 | 0xFFFFFF, NAME_SCALE, NAME_SCALE, number);
}

// A player's name over their dot on the pause screen's map. The dot is at the origin of the current matrix.
void NetGhostMapName(int i) {
	char name[32];
	if (!HostNetGhostName(i, name, sizeof name)) return;
	float zero[3] = { 0.0f, 0.0f, 0.0f }, screen[2];
	D3DVECTOR view;
	TransformVertex(&view.x, zero);
	g_pMGameGLInterface->ProjectToScreen(screen, &view);
	float x = screen[0] - TextStringWidth(NAME_SCALE, name) * 0.5f, y = screen[1] - 22.0f;
	drawText(x + 1.0f, y + 1.0f, 1.1f, 0xA0000000, NAME_SCALE, NAME_SCALE, name);
	drawText(x, y, 1.1f, 0xFF000000 | HostNetGhostColour(i), NAME_SCALE, NAME_SCALE, name);
}

// The number of online players in each stage on the pause screen's city map (Menu/CCityMap.cpp). CITY_SPOTS has the
// disc centres in 640x480, at least 9.5 from borders, names and lines. Pieces are numbered as in netwire.h's
// CityPiece: the first 14, and the Garage as the 23rd.
extern "C" int HostNetCityPlayers(int piece);   // host/online.cpp
void FlatShapes();                              // Event/ActMan.cpp
void FlatArc(float x, float y, float inner, float outer, float from, float to, D3DCOLOR colour);
static const float CITY_DISC = 8.5f, CITY_SCALE = 0.5f;
static const float CITY_SPOTS[14][2] = {
	{ 239.0f, 163.5f }, { 333.0f, 140.5f }, { 418.0f, 153.0f }, { 151.5f, 135.0f }, { 190.0f, 181.0f },
	{ 120.0f, 277.0f }, { 122.5f, 310.5f }, { 117.5f, 381.5f }, { 118.0f, 210.0f }, { 442.0f, 258.0f },
	{ 423.0f, 371.5f }, { 469.5f, 207.0f }, { 296.5f, 361.5f }, { 468.0f, 280.0f } };
static const float CITY_GARAGE[2] = { 291.0f, 270.0f };

void NetGhostCityCounts() {
	for (int piece = 0; piece < 23; piece++) {
		const float * lastGraphPosition = piece < 14 ? CITY_SPOTS[piece] : piece == 22 ? CITY_GARAGE : NULL;
		int count = lastGraphPosition != NULL ? HostNetCityPlayers(piece) : 0;
		if (count == 0) continue;
		char number[16];
		sprintf(number, "%d", count);
		FlatShapes();
		DWORD depth = D3D__RenderState[D3DRS_ZWRITEENABLE];
		g_pMGameGLInterface->SetDepthWriteEnable(FALSE);   // the number is drawn over it afterwards
		FlatArc(lastGraphPosition[0], lastGraphPosition[1], 0.0f, CITY_DISC, 0.0f, 1.0f, 0xFF003038);
		g_pMGameGLInterface->SetDepthWriteEnable(depth);
		drawText(lastGraphPosition[0] - TextStringWidth(CITY_SCALE, number) * 0.5f, lastGraphPosition[1] - 6.0f, 1.1f, 0xFFFFFFFF, CITY_SCALE, CITY_SCALE, number);
	}
}

void NetGhostNameplate(CPlayer * player) {
	CPlayer * me = PlayerOfState(eACTID_PLAYERINPUT_MIN);
	if (me == NULL || g_lpActMan->m_CurrentDrawActID != me->cameraActID) return;
	for (int i = 0; i < GHOSTS; i++)
		if (s_ghosts[i].player == player) {
			Nameplate(i, player->position);
			return;
		}
}

// Draws the players that got no slot: just the character's body and three part models (the skates) in the pose their
// game sent. Runs in this player's draw list, with its camera (CPlayer::DrawListDefault, pass 5).
void NetGhostPlainModels(CPlayer * player) {
	if (player != PlayerOfState(eACTID_PLAYERINPUT_MIN) || g_lpActMan->m_CurrentDrawActID != player->cameraActID) return;
	for (int i = 0; i < GHOSTS; i++) {
		Ghost & g = s_ghosts[i];
		if (!g.plain || g.holder) continue;
		CLayeredModel * body = (CLayeredModel *)FileGet(eFILETYPE_PLAYER, g.character, 0, 0);
		if (body == NULL) continue;
		if (g.plainPose == NULL) {
			// a pose of the character's size, from the base skating animation
			Motion * base = (Motion *)FileGet(eFILETYPE_PLAYER, g.character, 4, g_playerAnimEntries[0xD8].fileIndex);
			if (base == NULL) base = (Motion *)FileGet(eFILETYPE_PLAYER, g.character, 4, g_playerAnimEntries[0xDA].fileIndex);
			if (base == NULL) continue;
			g.plainPose = NewAnimation(base, 1);
			if (g.plainPose == NULL) continue;
			PoseTreeAtTime(body->meshes, g.plainPose, 0, base, 0.0f);
		}
		if (g.state.bones > 0 || !DancePose(body->meshes, g.plainPose, (Motion *)FileGet(eFILETYPE_PLAYER, g.character, 4, g_playerAnimEntries[0xDA].fileIndex), i))
			FillPose(g.plainPose, g.state);
		HostSkinOwner(i);
		PushMatrix();
		TranslateCoord(g.state.position);
		RotateX(g.state.angles[0]);
		RotateZ(g.state.angles[2]);
		RotateY(g.state.angles[1] + 0x8000);
		body->Animate(g.plainPose, 0.0f);
		if (body->IsVisible()) {
			body->alphaOverride = 1.0f;
			body->layerAlpha[0] = 0.0f;
			body->layerAlpha[1] = 0.0f;
			body->layerV[0] = 1.75f;
			body->layerV[1] = 1.75f;
			body->stage1VOffset = player->lightValue;
			body->Draw(g.plainPose, 0.0f);
			static const UINT parts[3] = { 1, 5, 9 };   // as in CPlayer::partModels
			for (int k = 0; k < 3; k++) {
				CLayeredModel * part = (CLayeredModel *)FileGet(eFILETYPE_PLAYER, g.character, 0, parts[k]);
				if (part == NULL) continue;
				part->alphaOverride = 1.0f;
				part->layerAlpha[0] = 0.0f;
				part->layerAlpha[1] = 0.0f;
				part->layerV[0] = 1.75f;
				part->layerV[1] = 1.75f;
				part->stage1VOffset = player->lightValue;
				part->DrawAt(body);
			}
		}
		PopMatrix();
		HostSkinOwner(-1);
		D3DVECTOR at;
		at.x = g.state.position[0];
		at.y = g.state.position[1];
		at.z = g.state.position[2];
		Nameplate(i, at);
	}
}

// Tagger's Tag (host/netwire.h). The stand-in of a player in it has a versus game's back tag of another team, which
// this player sprays (CPlayer::UpdateSpray). A player sprayed full is safe for a while, then gets a new tag.
extern "C" int  HostNetTagTarget(int ghost);   // host/online.cpp
extern "C" void HostNetTagged(int ghost, float sprayed, float most);
extern "C" int  HostNetTagLeft(int ghost, int * backFrames);
extern "C" int  HostPlayerPlace(const float * at, int angleY);   // Player/Pickups.cpp

// Reports this player's spray 20 times a second. The stamina follows the server's count, which has everyone's spray.
// The tag is off before the start and once either player is out.
static void TagTick(int i, Ghost & g, int target) {
	if (!g.tag || g.player == NULL) return;
	UINT slot = (UINT)g.holder->stateID - eACTID_PLAYERINPUT_MIN;
	g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x80 + slot), 0);   // the slot's next player has no tag
	CSysTagManagerChild * tag = g.player->hasBackTag ? g_lpTagManager.FindTag(g.player->backTagId) : NULL;
	if (tag == NULL) return;
	int backFrames;
	int left = HostNetTagLeft(i, &backFrames);
	if (left < 0) return;
	bool resized = backFrames > 0 && tag->maxStamina != (float)backFrames;
	if (resized) tag->maxStamina = (float)backFrames;
	float theirs = left * tag->maxStamina / 1000.0f;
	if (!g.tagSet || resized) {
		g.tagSet = TRUE;
		tag->team = 7;   // not this player's team, which the stand-in is on
		tag->stamina = g.tagSeen = theirs;
		g.tagOwed = 0.0f;
		g.tagSent = g.tagQuiet = 0.0;
	}
	double now = HostGameSeconds();
	if (target != 1) {
		if (g_lpTagManager.IsTagActive(g.player->backTagId)) g_lpTagManager.SetTagActive(g.player->backTagId, FALSE);
		if (theirs > 0.0f && tag->stamina <= 0.0f) tag->frontTagState = (DWORD)-1, tag->rivalOwners = (DWORD)-1;
		tag->stamina = g.tagSeen = theirs;
		g.tagOwed = 0.0f;
		return;
	}
#ifdef JET2_TESTS
#include "backs.inc"
#endif
	g.player->PlaceBackTag();
	float sprayed = g.tagSeen - tag->stamina;
	if (sprayed > 0.0f) g.tagOwed += sprayed, g.tagQuiet = now;
	if (g.tagOwed > 0.0f && now - g.tagSent >= 0.05) {
		HostNetTagged(i, g.tagOwed, tag->maxStamina);
		static int said;
		if (said++ % 4 == 0) HostLog("tag: sprayed %.0f frames off a back of %.0f, %.0f left", g.tagOwed, tag->maxStamina, tag->stamina);
		g.tagOwed = 0.0f;
		g.tagSent = now;
	}
	// take the server's count once our own spray has reached it, or if it is lower
	if (tag->stamina > theirs || now - g.tagQuiet > 0.75) {
		if (theirs > 0.0f && tag->stamina <= 0.0f) tag->frontTagState = (DWORD)-1, tag->rivalOwners = (DWORD)-1;
		tag->stamina = theirs;
	}
	g.tagSeen = tag->stamina;
}

// Whether the stand-in still exists. The game makes its state from the slot's record on the next frame. A mission
// that ends deletes its players, and the next may reuse the ids.
static BOOL Alive(Ghost & g) {
	UINT slot = (UINT)g.holder->stateID - eACTID_PLAYERINPUT_MIN;
	CActBase * state = g_lpActMan->GetAction(g.holder->stateID);
	if (g.input == NULL) {
		if (state != NULL) {
			g.input = state;
			return TRUE;
		}
		return g_lpActMan->GetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE)) == g.holder->record;
	}
	return state == g.input;
}

static void ClearPlain(Ghost & g) {
	g.plain = FALSE;
	if (g.plainPose != NULL) operator delete(g.plainPose);
	g.plainPose = NULL;
}

// Other players' own models (variant ids). Freed a few ticks after the last stand-in using one goes, and never
// during a read, since freeing cancels it.
static UINT s_variants[32];
static int s_variantIdle[32];
static void KeepVariant(UINT id) {
	int free = -1;
	for (int v = 0; v < 32; v++) {
		if (s_variants[v] == id) return;
		if (!s_variants[v] && free < 0) free = v;
	}
	if (free >= 0) s_variants[free] = id, s_variantIdle[free] = 0, HostNetModelHeld(id);
}
static void FreeVariants() {
	for (int v = 0; v < 32; v++) {
		if (!s_variants[v]) continue;
		BOOL used = FALSE;
		for (int i = 0; i < GHOSTS; i++) used |= (s_ghosts[i].holder || s_ghosts[i].plain) && (UINT)s_ghosts[i].character == s_variants[v];
		if (used) { s_variantIdle[v] = 0; continue; }
		if (++s_variantIdle[v] < 3 || IsReadPending()) continue;
		if (FileCheck(eFILETYPE_PLAYER, s_variants[v])) FileFree(eFILETYPE_PLAYER, s_variants[v]);
		HostNetModelFreed(s_variants[v]);
		s_variants[v] = 0;
	}
}

static void Remove(Ghost & g) {
	if (!Alive(g)) g.holder->stateID = eACTID_NOTINDEXED;   // nothing for the game to delete
	else if (g.input == NULL) {
		// The slot still holds the record, which is freed below. Clear it, or the slot stays taken and the game later
		// uses the freed record.
		UINT slot = (UINT)g.holder->stateID - eACTID_PLAYERINPUT_MIN;
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), 0);
		g.holder->stateID = eACTID_NOTINDEXED;
	}
	delete g.holder;
	g.holder = NULL;
	g.player = NULL;
	g.input = NULL;
	if (g.pose != NULL) operator delete(g.pose);
	g.pose = NULL;
	g.tag = g.tagSet = FALSE;
	g.tagSent = g.tagQuiet = 0.0;
}

// Puts a player moved by a test (a flow's "place", a racer that went nowhere) on the floor below, or on the nearest
// rail. The stage query is answered two ticks later.
#include "../Event/PlayerCamera.hpp"
static struct Settle { CPlayer * who; D3DVECTOR at; int age; BOOL camera; CollisionQuery query; } s_settle[12];
void NetSettle(CPlayer * player, const D3DVECTOR & at, BOOL camera) {
	Settle * to = NULL;
	for (Settle & one : s_settle)
		if (one.who == player || (to == NULL && one.who == NULL)) to = &one;
	if (to == NULL) return;
	memset(to, 0, sizeof *to);
	to->who = player, to->at = at, to->camera = camera;
}
// Queues the stage queries as a tick begins. NetSettleTick reads them at its end.
void NetSettleAsk() {
	for (Settle & one : s_settle) {
		if (one.who == NULL) continue;
		one.query.bounds.min.x = one.at.x - 250.0f, one.query.bounds.min.y = one.at.y - 1500.0f, one.query.bounds.min.z = one.at.z - 250.0f;
		one.query.bounds.max.x = one.at.x + 250.0f, one.query.bounds.max.y = one.at.y + 10.0f, one.query.bounds.max.z = one.at.z + 250.0f;
		one.query.mask = 0x73F7;
		g_collisionManager.addQuery(&one.query, -1);
		one.age = 1;
	}
}
static void NetSettleTick() {
	for (Settle & one : s_settle) {
		if (one.who == NULL || one.age == 0) continue;
		BOOL there = FALSE;
		for (int i = 0; i < 16; i++) there |= g_lpActMan->GetAction((eACTID)(eACTID_PLAYER_MIN + i)) == one.who;
		if (!there) { one.who = NULL; continue; }
		D3DVECTOR from = { one.at.x, one.at.y + 3.0f, one.at.z }, down = { one.at.x, one.at.y - 1500.0f, one.at.z }, to = one.at;
		SegmentHits hits;
		const char * on = "nothing under it";
		if (g_collisionManager.TraceSegment(&one.query.results, &from, &down, &hits, 0x73F7, -1)) {
			void * hit;
			if (g_collisionManager.NearestContact(&hits, &hit)) to = ((SegmentObjectHit *)hit)->tri.point;
			else to = ((SegmentStageHit *)hit)->point;
			on = "the floor";
		} else {
			float best = 1e30f;
			for (UINT r = 0; r < one.query.results.stageGrindPathResultCnt; r++) {
				GrindPath * rail = one.query.results.stageGrindPathResults[r];
				for (UINT k = 0; rail != NULL && !(rail->flags & 2) && k < rail->nodeCnt; k++) {
					const D3DVECTOR & p = rail->nodes[k].pos;
					float dx = p.x - one.at.x, dy = p.y - one.at.y, dz = p.z - one.at.z, d = dx * dx + dy * dy + dz * dz;
					if (d < best) best = d, to = p, on = "a rail";
				}
			}
		}
		CPlayer * p = one.who;
		HostLog("settle: %.0f %.0f %.0f is %.0f %.0f %.0f, on %s (%u triangles, %u rails there)", one.at.x, one.at.y, one.at.z, to.x, to.y, to.z, on, one.query.results.stageResultCnt, one.query.results.stageGrindPathResultCnt);
		for (int n = 0; n < 5; n++) {
			p->bodyPoints[n].x += to.x - p->position.x;
			p->bodyPoints[n].y += to.y - p->position.y;
			p->bodyPoints[n].z += to.z - p->position.z;
		}
		p->position = p->lastPosition = to;
		p->speedForwards = 0.0f;
		if (one.camera)
			if (PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(p->cameraActID)) {
				camera->PlaceBehindPlayer(&camera->pos, &camera->target);
				camera->hasKeptYaw = 0;
			}
		one.who = NULL;
	}
}
extern "C" void HostPlayerSettle(void * player, const float * at) {
	D3DVECTOR to = { at[0], at[1], at[2] };
	NetSettle((CPlayer *)player, to, TRUE);
}

// Distance to the race's next gate, 0 outside a race. Uses the middle of its corners, since the section's own
// position may be far under the floor.
static float GateDistance(CPlayer * me, CMission * running) {
	if (me->racePathMember == NULL || running->bin == NULL || running->bin->racePathLists.count == 0) return 0.0f;
	RacePathSource * source = (RacePathSource *)running->bin->racePathLists.offset.p;
	if (source->count == 0) return 0.0f;
	const RaceSectionSource & gate = source->sections[(UINT)me->racePathMember->section % source->count];
	float dx = (gate.p0.x + gate.p1.x + gate.p2.x + gate.p3.x) * 0.25f - me->position.x;
	float dy = (gate.p0.y + gate.p1.y + gate.p2.y + gate.p3.y) * 0.25f - me->position.y;
	float dz = (gate.p0.z + gate.p1.z + gate.p2.z + gate.p3.z) * 0.25f - me->position.z;
	return sqrtf(dx * dx + dy * dy + dz * dz);
}

void NetSoundsTick(int ghost, D3DVECTOR * position, UINT bank, UINT voiceBank, BYTE loops, BYTE count, const BYTE * newest);   // Sound/NetSounds.cpp
void NetSoundsEnd(int ghost);
void NetGhostsTick() {
	NetSettleTick();
	NetGhostState mine;
	memset(&mine, 0, sizeof mine);
	mine.place = -1;
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	// only in a story, since the title plays a demo behind its menu
	CMission * running = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	CPlayer * me = mission && running && HostInStory() ? PlayerOfState(eACTID_PLAYERINPUT_MIN) : NULL;
	if (me) {
		// Use the running mission, not the globals: they keep 97 for a game that began by choosing a character. The
		// last two digits are the mission (920 is mission 20, entered from another stage in chapter 9). A chapter's
		// Garage is mission 0, or 94, 95 or 97 for a game that began or came back there.
		DWORD number = running->idDigits34 % 100;
		if (number == 94 || number == 95 || number == 97) number = 0;
		mine.place = (int)(running->chapter * 1000 + number);
		mine.character = (int)g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
		mine.position[0] = me->position.x;
		mine.position[1] = me->position.y;
		mine.position[2] = me->position.z;
		for (int a = 0; a < 3; a++) mine.angles[a] = me->angles[a];
		if (me->racePathMember != NULL) {   // progress in the race, for the others' ranking
			mine.lap = me->racePathMember->lap < 0 ? 0 : me->racePathMember->lap;
			mine.section = me->racePathMember->section < 0 ? 0 : me->racePathMember->section;
			mine.gate = GateDistance(me, running);
		}
		// a body that was just placed seems to have moved from nowhere, so don't send that
		BOOL moved = fabsf(s_bodyMove.x) < 100.0f && fabsf(s_bodyMove.y) < 100.0f && fabsf(s_bodyMove.z) < 100.0f;
		if (me == s_bodyPlayer && me->frameCounter - s_bodyFrame <= 1 && moved) {
			mine.contact = 1 + s_bodyKind;
			mine.move[0] = s_bodyMove.x;
			mine.move[1] = s_bodyMove.y;
			mine.move[2] = s_bodyMove.z;
		}
		mine.loops = (BYTE)((me->grindLoopSound >= 0 ? (me->grindLoopKind < 2 ? me->grindLoopKind : 2) + 1 : 0) | (me->boostLoopSound >= 0) << 2 |
			(me->slideLoopSound >= 0) << 3 | (me->tiredLoopSound >= 0) << 4 | (me->fallVoice >= 0) << 5);
		mine.sounds = s_sounds;
		memcpy(mine.sound, s_sound, sizeof mine.sound);
		Motion * pose = me->pose;
		if (pose != NULL && pose->frames > 0) {
			mine.bones = pose->bones < 48 ? pose->bones : 48;
			for (int b = 0; b < mine.bones; b++) {
				AngleTriple * rotation = pose->keys[b].arrays.rotation;
				mine.rotation[b][0] = rotation->x;
				mine.rotation[b][1] = rotation->y;
				mine.rotation[b][2] = rotation->z;
			}
			if (mine.bones > 0) {
				D3DVECTOR * root = pose->keys[0].arrays.translation;
				mine.root[0] = root->x;
				mine.root[1] = root->y;
				mine.root[2] = root->z;
			}
		}
	}
	// Spectators are sent far below the stage. The ghosts nearest the player they watch are the ones shown whole.
	if (NetRaceWatching()) {
		NetGhostState hidden = mine;
		hidden.position[1] -= HIDDEN;
		hidden.contact = 0;
		HostNetGhostSend(&hidden);
		D3DVECTOR at;
		int angle;
		if (NetRaceWatchView(&at, &angle)) mine.position[0] = at.x, mine.position[1] = at.y, mine.position[2] = at.z;
	} else HostNetGhostSend(&mine);
	static const char * heights = getenv("JSRF_TEST_HEIGHT");   // for tests: logs this player's height
	if (heights && me && me->frameCounter % 17 == 0 && g_tick60) HostLog("test: height %.1f", me->position.y);

	// Nearest first, so the far players are the ones drawn as plain models when slots are short
	s_place = me ? mine.place : -1;
	int order[GHOSTS];
	float distance[GHOSTS];
	for (int i = 0; i < GHOSTS; i++) {
		NetGhostState other;
		distance[i] = 1e30f;
		if (me && HostNetGhostGet(i, &other)) {
			float dx = other.position[0] - mine.position[0], dy = other.position[1] - mine.position[1], dz = other.position[2] - mine.position[2];
			distance[i] = dx * dx + dy * dy + dz * dz;
		}
		int at = i;
		for (; at > 0 && distance[order[at - 1]] > distance[i]; at--) order[at] = order[at - 1];
		order[at] = i;
	}
	for (int n = 0; n < GHOSTS; n++) {
		int i = order[n];
		Ghost & g = s_ghosts[i];
		NetGhostState theirs;
		if (g.holder && !Alive(g)) Remove(g);
		BOOL here = me && HostNetGhostGet(i, &theirs) && theirs.place == mine.place && theirs.position[1] > -HIDDEN / 2;   // not a spectator
		BOOL bot = here && HostNetGhostIsBot(i);
		int want = here ? (int)HostNetModelId(i, theirs.character) : theirs.character;
		// at most every few seconds, since each change reads files and makes a player
		if (g.holder && here && !bot && g.character != want && (g.character & 0xFF) != (want & 0xFF) && ++g.changing < 600) want = g.character;
		// entering or leaving a Tagger's Tag remakes the stand-in with or without a tag
		int target = here && !bot ? HostNetTagTarget(i) : 0;
		if (g.holder && (!here || g.character != want || g.tag != (target != 0))) Remove(g);
		if (g.plain && (!here || g.character != want)) ClearPlain(g);
		if (!here) NetSoundsEnd(i);
		else {
			D3DVECTOR at = { theirs.position[0], theirs.position[1], theirs.position[2] };
			UINT animation = g.player != NULL ? (UINT)g.player->playerSfxFileID : (UINT)(size_t)FileGet(eFILETYPE_PLAYER, want, 10, 0);
			NetSoundsTick(i, &at, eSFXFILE_P_CMN, animation, theirs.loops, theirs.sounds, theirs.sound);
		}
		if (!here) continue;
		g.state = theirs;
		if (!g.holder) {
			if (!FileCheck(eFILETYPE_PLAYER, want)) {
				if (!IsReadPending()) {
					FileQueue(eFILETYPE_PLAYER, want);
					if (want >> 16) KeepVariant(want);
				}
				continue;
			}
			// wait for the roster, which says whether they are a bot
			char name[32];
			if (!HostNetGhostName(i, name, sizeof name)) continue;
			if (g.waiting > 0) {   // no slot was free: draw a plain model and try again later
				g.waiting--;
				if (!g.plain) {
					g.plain = TRUE;
					g.character = want;
				}
				continue;
			}
			D3DVECTOR position;
			position.x = theirs.position[0];
			position.y = theirs.position[1];
			position.z = theirs.position[2];
			g.holder = new CPlayerStandIn(want, &position, theirs.angles, 0);
			g.character = want;
			g.changing = 0;
			if (g.holder->stateID == eACTID_NOTINDEXED) {   // no slot free
				delete g.holder;
				g.holder = NULL;
				g.waiting = 240;
				g.plain = TRUE;
				continue;
			}
			ClearPlain(g);
			g.tag = target != 0;
			g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x80 + ((UINT)g.holder->stateID - eACTID_PLAYERINPUT_MIN)), g.tag);
			HostLog("showing a player as character %d%s%s", want & 0xFF, want >> 16 ? " in a model of its own" : "", g.tag ? ", with a tag on their back" : "");
			if (want >> 16) HostScreen("model theirs character=%d", want & 0xFF);   // for flows
		}
		g.player = g.input ? PlayerOfState(g.holder->stateID) : NULL;
		TagTick(i, g, target);
	}
	FreeVariants();
}
