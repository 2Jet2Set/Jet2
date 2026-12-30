/* Online doors that aren't on the disc, and the versus arenas they lead to.

An arena is a mission of chapter 9 with a number the disc doesn't use, so travel, other players, chat and graffiti
work as in any stage. It loads a versus mission's file (NetDoorsPath) and replaces its commands with a few that
spawn the player and let them skate (NetDoorsMission).

A door works like a stage exit: the name shows on the blue band, the camera stays behind and the screen fades. The
Garage's is the road behind the barriers, whose invisible wall is removed (NetDoorsStage). Online only. */

#include <math.h>
#include <typeinfo>
#include <stdio.h>
#include <string.h>
#include "CMission.hpp"
#include "../Files/WideMission.hpp"
#include "../Event/PlayerCameraModes.hpp"
#include "RacePathManager.hpp"
#include "../Event/Action.hpp"
#include "../Event/CEventCamera.hpp"
#include "../Hud/CTextBox.hpp"
#include "../Player/CPlayer.hpp"
#include "../Stage/CTumblingStageObjects.hpp"
#include "../Stage/CSysColiManager.hpp"
#include "../Effect/CLensFlare.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/MMath.hpp"

extern "C" int HostNetState(void);   // host/online.cpp, 3 in the online world
extern void HostLog(const char * format, ...);
float TextStringWidth(float scaleFactor, char * text);
int   sprintf(char *, const char *, ...);

static const UINT CHAPTER = 9, GARAGE = 0, SHOWA_PARK = 81, EXPO_TRACK = 82, SEWAGE_TRACK = 83, RADEN_PARK = 84,
                  TSUZURA_PARK = 86, HIGHWAY_TRACK = 91;   // not 85, multiples of 5 are the stages the game can begin in
static const UINT EXPO_SITE = 65;      // the Rokkaku Expo Stadium site
static const UINT TOKYO_LINE = 4, SKYSCRAPER = 75;
static const int  EXPO_FENCE = 1;      // its object list with the fence across the yard's corner

// Chapter 9 number, versus mission and optional chapter 9 mission for story pickups.
// First the race tracks (host/netwire.h RACES): six City Rush tracks, Dogenzaka Hill and the Test Runs' Jet Dashes.
static const struct { UINT mission, chapter, versus, story; } s_arenas[] = {
	{ SHOWA_PARK, 24, 0 }, { RADEN_PARK, 24, 10 }, { TSUZURA_PARK, 24, 20 }, { EXPO_TRACK, 20, 10 }, { SEWAGE_TRACK, 20, 20 },
	{ 87, 20, 0 }, { 88, 20, 30 }, { 89, 20, 40 }, { HIGHWAY_TRACK, 20, 50, 70 }, { 92, 9, 21 }, { 98, 32, 22, 40 }, { 99, 32, 31, 60 },
	// Stages only the story has (Media\Stage\Custom), by a mission set in each: Shibuya Terminal with the tower
	// (three), the Site of Tokyo Line, the last fight, and eight that combine several stages for scenes between
	// chapters. Reached with /go (HIDDEN_STAGE in host/online.cpp). Only the Site of Tokyo Line has a door.
	{ 1, 8, 11 }, { 2, 8, 12 }, { 3, 8, 98 }, { TOKYO_LINE, 8, 80 }, { 6, 8, 90 },
	{ 7, 1, 96 }, { 8, 2, 96 }, { 9, 3, 96 }, { 11, 4, 96 }, { 12, 5, 96 }, { 13, 6, 96 }, { 14, 7, 96 }, { 16, 8, 96 },
	// Tagger's Tag stages (also in host/netwire.h WORLD_STAGE): each world stage with its cans and objects but no
	// people or traffic, which every game would have its own of. The three parks load their versus missions.
	{ 17, 9, 10 }, { 18, 9, 15 }, { 23, 9, 20 }, { 28, 9, 25 }, { 33, 9, 30 }, { 38, 9, 35 }, { 43, 9, 40 }, { 48, 9, 45 },
	{ 53, 9, 50 }, { 58, 9, 55 }, { 63, 9, 60 }, { 68, 9, 65 }, { 73, 9, 70 }, { 78, 9, 75 },
	{ 79, 24, 0 }, { 93, 24, 10 }, { 96, 24, 20 },
};
static const int TAGS = 25;     // first Tagger's Tag stage
static const int SCENES = 12;   // from here on arenas keep their mission's objects
// Start positions for arenas whose mission has none. In order: Shibuya Terminal after the tower, Shibuya Terminal
// with Dogenzaka Hill, Chuo Street with 99th Street, Rokkaku-dai Heights with the Sewage Facility, the skyscraper
// district, the Rokkaku Expo Stadium site, Shibuya Terminal with that site, Chuo Street with Dogenzaka Hill and Sky
// Dinosaurian Square, Chuo Street.
static const struct { UINT mission; D3DVECTOR at; int angle; } s_begin[] = {
	{ 3, { 458.0f, 2.0f, 442.5f }, 30947 }, { 7, { 2458.0f, 2.0f, -9557.5f }, 30947 }, { 8, { 1674.5f, 32.0f, -22.6f }, -16383 },
	{ 9, { 311.8f, 2.0f, 417.7f }, 0 }, { 11, { -608.2f, 550.0f, 195.2f }, -12925 }, { 12, { 365.5f, -39.0f, -1113.4f }, 8192 },
	{ 13, { 458.0f, 2.0f, 442.5f }, 30947 }, { 14, { 3674.5f, 32.0f, -10022.6f }, -16383 }, { 16, { 1674.5f, 32.0f, -22.6f }, -16383 },
};
extern "C" int HostNetTrack(int mission);   // host/online.cpp

// The doors. Distances are from origin, a point on the opening's floor, facing out (0 is +z, 0x4000 +x).
//
// - name: the name shows from here on, within half to either side
// - region: from here on the camera stays at camera
// - exit: the screen fades from here on, within wide
// - goes, place: the mission and the start position in it
static const UINT GARAGE_NAME = 22, SKYSCRAPER_NAME = 13;   // names on the disc, 0 to 22
static const UINT OWN_NAME = 0x100;        // plus the door's number, for names the disc doesn't have
static const int  ARENA_PLACE = 8;         // the parks have eight places, the next is their door's
static const struct NetDoor {
	UINT         mission;
	D3DVECTOR    origin;
	int          facing;
	float        half, low, high, name, region, camera, wide, exit, end;
	const char * own;      // NULL uses the disc's name
	UINT         goes;
	int          place;
} s_doors[] = {
	{ GARAGE, { 670.0f, 98.0f, -336.0f }, 0x8000, 105.0f, -30.0f, 150.0f, -125.0f, -101.0f, -201.0f, 110.0f, 55.0f, 560.0f, "Showa Park", SHOWA_PARK, ARENA_PLACE },
	{ GARAGE, { 300.0f, 0.0f, 697.0f }, 6955, 55.0f, -10.0f, 80.0f, -90.0f, -10.0f, -75.0f, 170.0f, 75.0f, 300.0f, "Raden Park", RADEN_PARK, ARENA_PLACE },
	{ GARAGE, { 438.16f, 0.0f, 207.0f }, 0x4000, 22.0f, -10.0f, 80.0f, -34.0f, -10.0f, -40.0f, 40.0f, 95.0f, 500.0f, "Tsuzura Park", TSUZURA_PARK, ARENA_PLACE },
	{ SHOWA_PARK, { 0.0f, 0.0f, 310.0f }, 0, 50.0f, -10.0f, 45.0f, -110.0f, -95.0f, -170.0f, 30.0f, 52.0f, 300.0f, NULL, GARAGE, 18 },
	{ RADEN_PARK, { 0.0f, 0.0f, 330.0f }, 0, 50.0f, -10.0f, 28.0f, -110.0f, -90.0f, -195.0f, 30.0f, 52.0f, 300.0f, NULL, GARAGE, 19 },
	{ TSUZURA_PARK, { 0.0f, 80.0f, 400.0f }, 0, 50.0f, -10.0f, 25.0f, -90.0f, -70.0f, -120.0f, 30.0f, 52.0f, 300.0f, NULL, GARAGE, 20 },
	{ TOKYO_LINE, { 2193.2f, -781.6f, 654.2f }, 37973, 90.0f, -10.0f, 100.0f, -125.0f, -110.0f, -185.0f, 90.0f, -25.0f, 200.0f, NULL, SKYSCRAPER, 9 },
};
static const int DOORS = sizeof s_doors / sizeof *s_doors;

static BOOL Online() { return HostNetState() == 3; }

// A mission's number in its chapter. An exit names it by three digits (981 for 9,81), the game's first mission by
// two.
extern "C" void * HostDiscFileWhole(const char * name, unsigned * size);   // host/files.cpp
static UINT NumberOf(UINT missionId) { return (missionId & 0xFFFF) % 100; }
static BOOL IsGarage(UINT missionId) { return missionId >> 16 == CHAPTER && NumberOf(missionId) == GARAGE; }

static int ArenaOf(UINT missionId) {
	if (missionId >> 16 != CHAPTER) return -1;
	for (int i = 0; i < (int)(sizeof s_arenas / sizeof *s_arenas); i++)
		if (s_arenas[i].mission == NumberOf(missionId)) return i;
	return -1;
}

// Puts the arena's versus mission into a mission file's path (FileManager::readMissionBin, readMissionDat)
void NetDoorsPath(char * path, UINT missionId) {
	int arena = ArenaOf(missionId);
	if (arena < 0 || g_lpActMan->GetGlobal(eGLOBAL_ISENDING)) return;   // the disc's own 9,96 follows the credits
	UINT number = s_arenas[arena].chapter * 100 + s_arenas[arena].versus;
	char * digits = path + strlen(path) - 8;   // "0981.bin"
	for (int i = 3; i >= 0; i--, number /= 10) digits[i] = (char)('0' + number % 10);
}

static DWORD s_dead[1] = { 0x80048 };   // flag for a player with no health left, as in the world's other stages
static char  s_none[1] = "";

static void Command(Cmd & cmd, int opcode) {
	memset(&cmd, 0, sizeof cmd);
	cmd.header.opcode = opcode;
}

template <class T> static void List(T *& list, UINT & listCount, T * items, UINT count) {
	list = items;
	listCount = count;
}

static const int ARENAS = sizeof s_arenas / sizeof *s_arenas;
static Coordinates s_places[32];

// Adds a mission's doors to its copied lists: their regions and the commands that make them
static void AddDoors(UINT mission, ExitNameRegionSource * names, UINT & nameCount, CameraRegionSource * cameras, UINT & cameraCount, Cmd * start, UINT & count) {
	for (int i = 0; i < DOORS; i++) {
		const NetDoor & door = s_doors[i];
		if (door.mission != mission) continue;
		float turn = door.facing * 3.14159265f / 32768.0f, s = sinf(turn), c = cosf(turn);
		for (int kind = 0; kind < 2; kind++) {
			// Six planes: a point on each, then its outward normal. The first three share the low corner, the others
			// the high one.
			float low[3] = { -door.half, door.low, kind ? door.region : door.name }, high[3] = { door.half, door.high, door.end };
			D3DVECTOR volume[12];
			for (int p = 0; p < 6; p++) {
				const float * at = p < 3 ? low : high;
				float way = p < 3 ? -1.0f : 1.0f, x = p % 3 == 0 ? way : 0.0f, z = p % 3 == 2 ? way : 0.0f;
				volume[p].x = door.origin.x + at[0] * c + at[2] * s;
				volume[p].y = door.origin.y + at[1];
				volume[p].z = door.origin.z - at[0] * s + at[2] * c;
				volume[6 + p].x = x * c + z * s;
				volume[6 + p].y = p % 3 == 1 ? way : 0.0f;
				volume[6 + p].z = z * c - x * s;
			}
			if (kind == 0) {
				ExitNameRegionSource & name = names[nameCount];
				float at[3] = { door.origin.x + s * 60.0f, door.origin.y + 35.0f, door.origin.z + c * 60.0f };   // what the arrow points at
				memset(&name, 0, sizeof name);
				memcpy(&name.volume, volume, sizeof volume);
				memcpy(&name.namePosition, at, sizeof at);
				name.name = door.own ? OWN_NAME + i : door.goes == GARAGE ? GARAGE_NAME : SKYSCRAPER_NAME;
				Command(start[count], CMD_CREATEEXITNAMEREGION);
				start[count++].args[0].i = (int)nameCount++;
			} else {
				CameraRegionSource & camera = cameras[cameraCount];
				memset(&camera, 0, sizeof camera);
				memcpy(&camera.volume, volume, sizeof volume);
				camera.mode = 1;   // stays on a plane
				camera.plane.point.x = door.origin.x + door.camera * s;
				camera.plane.point.y = door.origin.y;
				camera.plane.point.z = door.origin.z + door.camera * c;
				camera.plane.normal.x = s;
				camera.plane.normal.z = c;
				camera.plane.distance = camera.plane.point.x * s + camera.plane.point.z * c;
				Command(start[count], CMD_CREATECAMERAREGION);
				start[count++].args[0].i = (int)cameraCount++;
			}
		}
	}
}

// A place to skate in from. from and to are distances ahead of the door.
static void ComeIn(Coordinates & place, int door, float from, float to) {
	float turn = s_doors[door].facing * 3.14159265f / 32768.0f, s = sinf(turn), c = cosf(turn);
	memset(&place, 0, sizeof place);
	*(UINT *)&place.type = 2;
	place.startPos.x = s_doors[door].origin.x + from * s;
	place.startPos.y = place.endPos.y = s_doors[door].origin.y + 0.5f;
	place.startPos.z = s_doors[door].origin.z + from * c;
	place.startAngles[1] = (s_doors[door].facing + 0x8000) & 0xFFFF;
	place.endPos.x = s_doors[door].origin.x + to * s;
	place.endPos.z = s_doors[door].origin.z + to * c;
}

static BOOL PickupNear(MissionBinPickupList & list, D3DVECTOR & at) {
	for (UINT i = 0; i < list.count; i++)
		if (vDistSquared(&list.pickups[i].position, &at) <= 5.0f * 5.0f) return TRUE;
	return FALSE;
}

void NetDoorsMission(MissionBin * bin, UINT missionId) {
	if (bin == NULL || !Online()) return;
	int arena = ArenaOf(missionId);
	if (arena < 0 && missionId >> 16 == CHAPTER) {
		// World stages have no item weights, which makes every item box Invincibility (CPlayer::rollVsItem). Allow
		// the items that only affect their owner: invincibility, invisibility, a can and twenty cans.
		static const BYTE items[8] = { 0, 30, 0, 0, 0, 30, 10, 30 };
		for (int place = 0; place < 4; place++) memcpy(bin->playerItemWeights + place * 8, items, sizeof items);
	}
	if (IsGarage(missionId)) {
		// The story's Garage is full of the player's other characters (CMD_SPAWNPLAYER's fifth argument). Online only
		// players are there.
		for (UINT i = 0; i < bin->immediateCmds.count; i++) {
			Cmd * cmd = bin->immediateCmds.cmds + i;
			if (cmd->header.opcode == CMD_SPAWNPLAYER) cmd->args[4].i = 0;
		}
	}
	if (missionId >> 16 == CHAPTER && NumberOf(missionId) == EXPO_SITE) {
		// Only 5,14 takes down the fence across the yard's corner in the story. Remove the command that makes it.
		StageObjectSpawnList * lists = bin->objectLists;
		Cmd * cmds = bin->immediateCmds.cmds;
		for (UINT i = 0; i < bin->immediateCmds.count; i++) {
			if (cmds[i].header.opcode != CMD_SPAWNOBJECTS || cmds[i].args[0].i != EXPO_FENCE) continue;
			if (bin->objectListCount <= (UINT)EXPO_FENCE || lists[EXPO_FENCE].count != 16) break;   // not the file we know
			memmove(&cmds[i], &cmds[i + 1], (bin->immediateCmds.count - i - 1) * sizeof(Cmd));
			bin->immediateCmds.count--;
			HostLog("doors: removed the Expo Stadium site fence");
			break;
		}
	}
	if (missionId >> 16 == CHAPTER && NumberOf(missionId) == SKYSCRAPER) {
		// After the story the way to the Site of Tokyo Line turns the player back. Open it, as in 8,75.
		for (UINT i = 0; i < bin->nonblockingCmds.count; i++) {
			Cmd & cmd = bin->nonblockingCmds.cmds[i];
			if (cmd.header.opcode == CMD_MOVEPLAYER && cmd.args[1].i == 13) cmd.args[1].i = 5, cmd.header.writes.count = 0;
		}
		for (UINT i = 0; i < bin->blockingCmds.count; i++) {
			Cmd & cmd = bin->blockingCmds.cmds[i];
			if (cmd.header.opcode == 230 && cmd.args[0].i == 2) cmd.header.conditions.count = 1;
		}
		if (bin->missionExitCount > 2) bin->missionExits[2].args[0].i = CHAPTER * 100 + TOKYO_LINE;
	}
	if (arena >= 0) {
		// one set per arena, because the old and the new mission exist together for a moment
		static Cmd starts[ARENAS][64], listens[ARENAS][1], blocks[ARENAS][1];
		Cmd * start = starts[arena], * listen = listens[arena], * block = blocks[arena];
		UINT count = 0;
		int music = -1;
		if (bin->immediateCmds.cmds == start) return;   // done already
		for (UINT i = 0; i < bin->immediateCmds.count; i++) {
			Cmd * cmd = bin->immediateCmds.cmds + i;
			if (cmd->header.opcode == CMD_PLAYMUSIC) music = cmd->args[0].i;
			if (cmd->header.opcode == 116 && count < 4) start[count++] = *cmd;   // a race's path, for counting laps
		}
		if (music >= 0) {
			Command(start[count], CMD_PLAYMUSIC);
			start[count++].args[0].i = music;
		}
		Command(start[count++], CMD_SPAWNPLAYER);
		Command(start[count], CMD_SETPAUSEOPTIONS);
		for (int i = 0; i < 7; i++) start[count].args[i].s = s_none;
		start[count++].args[8].i = 1;
		if (s_arenas[arena].story) {
			static struct { MissionBinPickupList * lists; UINT count; } pickups[ARENAS];
			static BOOL tried[ARENAS];
			auto & story = pickups[arena];
			if (!tried[arena]) {
				tried[arena] = TRUE;
				char path[64];
				sprintf(path, "D:\\Media\\Mission\\mssn09%02u.bin", s_arenas[arena].story);
				MissionBin * world = WideLoadMission(HostDiscFileWhole(path, NULL));
				if (world) List(story.lists, story.count, world->pickupLists, world->pickupListCount);
			}
			if (s_arenas[arena].chapter == 32 && story.count) {
				HostLog("doors: using the story's cans, %u lists instead of %u", story.count, bin->pickupListCount);
				List(bin->pickupLists, bin->pickupListCount, story.lists, story.count);
			} else if (s_arenas[arena].chapter == 20 && story.count == 1 && bin->pickupListCount == 2) {
				// Keep City Rush's cans and boxes at their original online indices.
				static MissionBinPickupList lists[ARENAS][3];
				MissionBinPickupList * race = bin->pickupLists;
				MissionBinPickupList * merged = lists[arena];
				MissionBinPickupList & extra = merged[2];
				if (!extra.pickups) {
					// Filter our private copy of the story cans once.
					MissionBinPickupList & source = *story.lists;
					MissionBinPickup * cans = source.pickups;
					UINT n = 0;
					for (UINT i = 0; i < source.count; i++) {
						MissionBinPickup & can = cans[i];
						if (can.type > 1 || PickupNear(race[0], can.position) || PickupNear(race[1], can.position)) continue;
						cans[n++] = can;
					}
					List(extra.pickups, extra.count, cans, n);
				}
				if (extra.count) {
					merged[0] = race[0];
					merged[1] = race[1];
					List(bin->pickupLists, bin->pickupListCount, merged, 3);
				}
			}
		}
		for (UINT i = 0; i < bin->pickupListCount && count < 12; i++) {
			Command(start[count], CMD_SPAWNPICKUPS);
			start[count++].args[0].i = (int)i;
		}
		BOOL keepScene = arena >= SCENES && s_arenas[arena].chapter != 24;
		if (keepScene || s_arenas[arena].mission == HIGHWAY_TRACK) {
			for (UINT i = 0; i < bin->immediateCmds.count && count < 24; i++) {
				Cmd * cmd = bin->immediateCmds.cmds + i;
				// Keep the story's "enemies" that are scenery: the tower (Media\Enemy\Tower) and all of the last
				// fight's place (LastStage). 160 is their paths. Not the Site of Tokyo Line's train, which every game
				// would have its own of.
				BOOL scene = arena < TAGS && s_arenas[arena].mission != TOKYO_LINE && (cmd->header.opcode == CMD_SPAWNENEMYGROUP || cmd->header.opcode == 160);
				if (cmd->header.opcode == CMD_SPAWNOBJECTS || (keepScene && (cmd->header.opcode == CMD_SPAWNSTATIONARYCARS || scene))) {
					start[count] = *cmd;
					start[count].header.conditions.count = start[count].header.writes.count = 0;
					count++;
				}
			}
		}
		if (keepScene) {
			static Coordinates begins[ARENAS];
			for (int i = 0; i < (int)(sizeof s_begin / sizeof *s_begin) && bin->coordinateCount == 0; i++) {
				if (s_begin[i].mission != NumberOf(missionId)) continue;
				memset(&begins[arena], 0, sizeof begins[arena]);
				begins[arena].startPos = begins[arena].endPos = s_begin[i].at;
				begins[arena].startAngles[1] = s_begin[i].angle;
				List(bin->coordinates, bin->coordinateCount, &begins[arena], 1);
			}
		}
		// Keep the planes between parts of a stage (Dogenzaka Hill's halves, the sewers' drops) and the places a
		// fallen player returns to, or the player falls forever
		for (UINT i = 0; i < bin->immediateCmds.count && count < 56; i++) {
			Cmd * cmd = bin->immediateCmds.cmds + i;
			if (cmd->header.opcode == CMD_CREATEPLANEREGION || cmd->header.opcode == CMD_CREATEDEATHWARP || cmd->header.opcode == 124) start[count++] = *cmd;   // 124: a teleporter
		}
		// Its door: one more place, and regions, which versus missions don't have
		static Coordinates places[ARENAS][ARENA_PLACE + 1];
		static ExitNameRegionSource names[ARENAS][1];
		static CameraRegionSource cameras[ARENAS][1];
		for (int i = 0; i < DOORS; i++) {
			if (s_doors[i].mission != NumberOf(missionId) || bin->coordinateCount > ARENA_PLACE) continue;
			UINT nameCount = 0, cameraCount = 0, place = bin->coordinateCount == ARENA_PLACE ? ARENA_PLACE : 0;
			memcpy(places[arena], bin->coordinates, bin->coordinateCount * sizeof(Coordinates));
			ComeIn(places[arena][place], i, s_doors[i].exit - 8.0f, s_doors[i].name - 12.0f);
			List(bin->coordinates, bin->coordinateCount, places[arena], place + 1);
			AddDoors(s_doors[i].mission, names[arena], nameCount, cameras[arena], cameraCount, start, count);
			List(bin->exitNameRegions, bin->exitNameRegionCount, names[arena], nameCount);
			List(bin->cameraRegions, bin->cameraRegionCount, cameras[arena], cameraCount);
		}
		// Keep only the start line's places on a track: four, or one in a Test Run. The rest are for the story.
		UINT line = s_arenas[arena].chapter == 32 ? 1 : s_arenas[arena].chapter == 20 || s_arenas[arena].versus == 21 ? 4 : bin->coordinateCount;
		if (bin->coordinateCount > line) bin->coordinateCount = line;
		List(bin->immediateCmds.cmds, bin->immediateCmds.count, start, count);
		Command(listen[0], 16);
		List(listen[0].header.writes.flags, listen[0].header.writes.count, s_dead, 1);
		List(bin->listenerCmds.cmds, bin->listenerCmds.count, listen, 1);
		bin->nonblockingCmds.count = 0;
		Command(block[0], CMD_GAMEOVERIFDEADORLOST);
		List(block[0].header.conditions.flags, block[0].header.conditions.count, s_dead, 1);
		block[0].args[1].i = 5;
		block[0].args[3].i = 11;
		List(bin->blockingCmds.cmds, bin->blockingCmds.count, block, 1);
		// Flags of the world's stages (mssn0965): one player, pause screen, no versus rules
		bin->missionFlags[0] = 0xBF703100;
		bin->missionFlags[1] = 0x20000000;
		bin->missionFlags[2] = 0x98000000;
		bin->missionFlags[3] = 0;
		// No lens flare. The race's file lacks the sun's textures, so it drew as a white box across Chuo Street.
		bin->missionFlags[4] = 0x400;
		bin->pickupRespawnSeconds = 0x80000000 | 12;   // cans on a track are back in a fifth of a second (CanHideFrames)
		bin->multipleControllers = FALSE;
		bin->professorKMode = 1;
		memset(bin->unused_0x24, 0, sizeof bin->unused_0x24);
		// City Rush items depend on the racer's place (CPlayer::rollVsItem): eight weights for each of four places.
		// The arena's two-player file has none for third and fourth, so use the four-player file's (mssn2002).
		if (s_arenas[arena].chapter == 20) {
			static const BYTE items[4][8] = {   // crosshair, invincibility, mine, bomb, three bombs, invisible, a can, twenty cans
				{ 0, 0, 15, 25, 0, 30, 30, 0 }, { 0, 25, 10, 25, 10, 15, 0, 15 }, { 0, 35, 10, 20, 10, 0, 0, 25 }, { 0, 40, 0, 10, 10, 0, 0, 40 },
			};
			memcpy(bin->playerItemWeights, items, sizeof items);
		}
		HostLog("doors: mission 9,%u uses the arena of %u,%u", NumberOf(missionId), s_arenas[arena].chapter, s_arenas[arena].versus);
	} else if (IsGarage(missionId) && bin->coordinates != s_places && bin->coordinateCount == 18) {
		// Coming back: skate in through the three openings
		static Cmd start[40];
		static ExitNameRegionSource names[8];
		static CameraRegionSource cameras[32];
		UINT count = bin->immediateCmds.count, nameCount = bin->exitNameRegionCount, cameraCount = bin->cameraRegionCount;
		if (count > 34 || nameCount > 5 || cameraCount > 29) return;
		memcpy(s_places, bin->coordinates, 18 * sizeof(Coordinates));
		ComeIn(s_places[18], 0, 40.0f, -136.0f);
		ComeIn(s_places[19], 1, 50.0f, -102.0f);
		ComeIn(s_places[20], 2, 60.0f, -40.0f);
		memcpy(start, bin->immediateCmds.cmds, count * sizeof(Cmd));
		memcpy(names, bin->exitNameRegions, nameCount * sizeof names[0]);
		memcpy(cameras, bin->cameraRegions, cameraCount * sizeof cameras[0]);
		AddDoors(GARAGE, names, nameCount, cameras, cameraCount, start, count);
		List(bin->immediateCmds.cmds, bin->immediateCmds.count, start, count);
		List(bin->exitNameRegions, bin->exitNameRegionCount, names, nameCount);
		List(bin->cameraRegions, bin->cameraRegionCount, cameras, cameraCount);
		List(bin->coordinates, bin->coordinateCount, s_places, 21);
	}
}

// The Garage's fence panels to remove: the two ends (x, z) of the wall under each, then the panel's position. Three
// at the corner and one across the alley, whose wall spans that whole side.
struct Fence { float ax, az, bx, bz, x, z; };
static const Fence s_fences[] = {
	{ 286.5f, 702.3f, 312.6f, 679.7f, 300.1f, 691.6f },
	{ 270.1f, 734.3f, 286.5f, 702.3f, 279.0f, 718.8f },
	{ 312.6f, 679.7f, 341.4f, 663.1f, 327.5f, 672.0f },
	{ 438.2f, 441.7f, 438.2f, 199.8f, 438.9f, 214.8f },
};
static const int FENCES = sizeof s_fences / sizeof *s_fences;
static BOOL Near(float a, float b) { return a > b - 0.3f && a < b + 0.3f; }

// Whether a triangle is part of a fence's wall: every corner at one of its ends and none above the fence
static BOOL IsFence(const CollisionModel & model, const CollisionTriangle & triangle) {
	for (int i = 0; i < FENCES; i++) {
		const Fence & fence = s_fences[i];
		int a = 0, b = 0;
		for (int k = 0; k < 3; k++) {
			const D3DVECTOR & at = *(const D3DVECTOR *)((BYTE *)model.vertices + (triangle.vertexIndices >> (10 * k) & 1023) * 16);
			if (at.y > 52.0f) continue;
			if (Near(at.x, fence.ax) && Near(at.z, fence.az)) a++;
			else if (Near(at.x, fence.bx) && Near(at.z, fence.bz)) b++;
		}
		if (a + b == 3 && a > 0 && b > 0) return TRUE;
	}
	return FALSE;
}

// Replaces the road's invisible wall with what the alley needs: the rest of its fence's wall, a floor for the fade, a
// wall on each side and the front of the house on the left. Corners go upper left, upper right, lower right, lower
// left from the front. A collision vertex is 16 bytes.
static void Alley(CollisionModel & model) {
	static const float X = 438.16f, FAR_X = 1000.0f, HIGH = 51.38f, SIDE = 199.81f, POST = 229.8f, END = 441.74f;
	static const float STRIP = 372.0f;   // the strip on the left ends at the front of the green house
	static const float HOUSE_X = 452.9f, HOUSE = 215.9f, NARROW = 207.2f;   // the house on the left: its corner, and how close it gets
	// The strip between the fence's wall and the house needs a floor, a side and an end wall, or the player falls out
	// of the world
	static float vertices[28][4] = {
		{ X, HIGH, END }, { X, HIGH, POST }, { X, 0.0f, POST }, { X, 0.0f, END },
		{ X, 0.0f, POST }, { FAR_X, 0.0f, POST }, { FAR_X, 0.0f, SIDE }, { X, 0.0f, SIDE },
		{ HOUSE_X, HIGH, HOUSE }, { FAR_X, HIGH, NARROW }, { FAR_X, 0.0f, NARROW }, { HOUSE_X, 0.0f, HOUSE },
		{ FAR_X, HIGH, SIDE }, { X, HIGH, SIDE }, { X, 0.0f, SIDE }, { FAR_X, 0.0f, SIDE },
		{ HOUSE_X, HIGH, STRIP }, { HOUSE_X, HIGH, HOUSE }, { HOUSE_X, 0.0f, HOUSE }, { HOUSE_X, 0.0f, STRIP },
		{ X, 0.0f, STRIP }, { HOUSE_X, 0.0f, STRIP }, { HOUSE_X, 0.0f, POST }, { X, 0.0f, POST },
		{ X, HIGH, STRIP }, { HOUSE_X, HIGH, STRIP }, { HOUSE_X, 0.0f, STRIP }, { X, 0.0f, STRIP },
	};
	static CollisionTriangle triangles[14];
	for (UINT t = 0; t < 14; t++) {
		UINT v = t / 2 * 4, corner[3] = { v, v + 1 + (t & 1 ? 0 : 1), v + 2 + (t & 1 ? 0 : 1) };
		// 1 is a floor, 4 a wall. The upper bits say which corners have the least and greatest x, y and z
		// (QueryStage).
		UINT flags = t / 2 == 1 || t / 2 == 5 ? 1 : 4;
		for (int axis = 0; axis < 3; axis++) {
			UINT least = 0, most = 0;
			for (UINT k = 1; k < 3; k++) {
				if (vertices[corner[k]][axis] < vertices[corner[least]][axis]) least = k;
				if (vertices[corner[k]][axis] > vertices[corner[most]][axis]) most = k;
			}
			flags |= (least | most << 2) << (16 + axis * 4);
		}
		triangles[t].vertexIndices = corner[0] | corner[1] << 10 | corner[2] << 20;
		triangles[t].flags = flags;
	}
	memset(&model.transform, 0, sizeof model.transform);
	model.transform._11 = model.transform._22 = model.transform._33 = model.transform._44 = 1.0f;
	model.vertices = (D3DVECTOR4 *)vertices;
	model.vertexCnt = 28;
	model.triangles = triangles;
	model.triangleCnt = 14;
	model.bounds.min.x = X;
	model.bounds.min.y = 0.0f;
	model.bounds.min.z = SIDE;
	model.bounds.max.x = FAR_X;
	model.bounds.max.y = HIGH;
	model.bounds.max.z = END;
}

// The three parks have no way out. Cut an opening in the wall opposite the start and add a passage into the dark
// (drawn by NetDoorsHalls). Models and collision are cut as they load. The openings all face +z.
// visuals: offset in the stage's file, which identifies the stage. light: red, green, blue
struct Hall { UINT visuals, door; float half, high, light[3]; };
static const Hall s_halls[] = {
	{ 0x6EB0, 3, 22.0f, 44.0f, { 0.62f, 0.70f, 0.52f } }, { 0x6DF0, 4, 22.0f, 26.0f, { 0.72f, 0.44f, 0.32f } }, { 0x4950, 5, 22.0f, 25.0f, { 0.62f, 0.46f, 0.50f } },
};
static const int HALLS = sizeof s_halls / sizeof *s_halls;
static const float DARK = 80.0f, HALL_END = 88.0f, HALL_FLOOR = 400.0f;   // where it turns black, ends for drawing, ends for collision

// A hall's wall or floor texture. u and v are each a * x + b * (y or z) + c.
struct HallSkin { BOOL is; DWORD key; float u[3], v[3]; };
static struct HallOf { StageBin * stage; HallSkin wall, floor; void * kept[2]; } s_hallOf[HALLS];

static int HallIn(const StageBin * stage) {
	if (stage == NULL || stage->fileBuf == NULL || !Online()) return -1;
	for (int i = 0; i < HALLS; i++)
		if ((UINT)stage->fileBuf->visuals == s_halls[i].visuals) return i;
	return -1;
}

// The stage's collision may load before or after its first model
static HallOf & Of(StageBin * stage, int hall) {
	HallOf & of = s_hallOf[hall];
	if (of.stage != stage) {
		memset(&of, 0, sizeof of);
		of.stage = stage;
	}
	return of;
}

// A polygon of up to eight corners of up to ten words each: the position, then the rest of the mesh's vertex
struct Cut { int count; float at[8][10]; };

// The part of a polygon on one side of a line: above value if way is 1, below if it's -1
static void Side(const Cut & from, int axis, float value, float way, int words, int colour, Cut & to) {
	to.count = 0;
	for (int i = 0; i < from.count; i++) {
		const float * a = from.at[i], * b = from.at[(i + 1) % from.count];
		float da = (a[axis] - value) * way, db = (b[axis] - value) * way;
		if (da >= 0.0f && to.count < 8) memcpy(to.at[to.count++], a, words * 4);
		if ((da > 0.0f && db < 0.0f || da < 0.0f && db > 0.0f) && to.count < 8) {
			float t = da / (da - db), * out = to.at[to.count++];
			for (int k = 0; k < words; k++) out[k] = a[k] + (b[k] - a[k]) * t;
			if (colour >= 0) memcpy(&out[colour], &a[colour], 4);
		}
	}
}

static float Area(const Cut & cut, int a, int b) {
	float sum = 0.0f;
	for (int i = 0; i < cut.count; i++) {
		const float * p = cut.at[i], * q = cut.at[(i + 1) % cut.count];
		sum += p[a] * q[b] - q[a] * p[b];
	}
	return sum < 0.0f ? -sum * 0.5f : sum * 0.5f;
}

// Cuts a hall's opening out of a triangle. Returns the number of polygons left, or -1 if the triangle is clear of it.
// The opening is in the wall (x, y) and in the floor behind it (x, z).
static int LessHall(int hall, const Cut & whole, int words, int colour, Cut out[4], BOOL * isFloor) {
	const D3DVECTOR & origin = s_doors[s_halls[hall].door].origin;
	BOOL wall = TRUE, floor = TRUE;
	for (int i = 0; i < 3; i++) {
		if (whole.at[i][2] < origin.z - 1.0f || whole.at[i][2] > origin.z + 1.0f) wall = FALSE;
		if (whole.at[i][1] < origin.y - 0.5f || whole.at[i][1] > origin.y + 0.5f) floor = FALSE;
	}
	if (wall == floor) return -1;
	int up = wall ? 1 : 2;
	float least = wall ? origin.y : origin.z, most = wall ? origin.y + s_halls[hall].high : origin.z + HALL_END;
	float half = s_halls[hall].half;
	struct { int axis; float value, way; } sides[4] = { { 0, -half, 1 }, { 0, half, -1 }, { up, least, 1 }, { up, most, -1 } };
	Cut rest = whole;
	int count = 0;
	for (int i = 0; i < 4; i++) {
		Cut inside;
		Side(rest, sides[i].axis, sides[i].value + (sides[i].axis == 0 ? origin.x : 0.0f), -sides[i].way, words, colour, out[count]);
		Side(rest, sides[i].axis, sides[i].value + (sides[i].axis == 0 ? origin.x : 0.0f), sides[i].way, words, colour, inside);
		if (inside.count < 3 || Area(inside, 0, up) < 0.05f) return -1;
		if (out[count].count >= 3 && Area(out[count], 0, up) > 0.01f) count++;
		rest = inside;
	}
	*isFloor = floor;
	return count;
}

// Works out how a texture lies on a triangle (see HallSkin)
static void Skin(HallSkin & skin, const Cut & t, int up, DWORD key) {
	float ax = t.at[1][0] - t.at[0][0], ay = t.at[1][up] - t.at[0][up], bx = t.at[2][0] - t.at[0][0], by = t.at[2][up] - t.at[0][up];
	float d = ax * by - ay * bx;
	if (d == 0.0f) return;
	for (int k = 0; k < 2; k++) {
		float * out = k ? skin.v : skin.u, p = t.at[0][3 + k], a = t.at[1][3 + k] - p, b = t.at[2][3 + k] - p;
		out[0] = (a * by - b * ay) / d;
		out[1] = (b * ax - a * bx) / d;
		out[2] = p - out[0] * t.at[0][0] - out[1] * t.at[0][up];
	}
	skin.key = key;
	skin.is = TRUE;
}

// Cuts the openings out of a stage model before its buffers are made (StageBin::LoadModelSet). A mesh with a cut
// becomes a triangle list, which the buffers copy.
void NetDoorsModel(StageBin * stage, ModelNode * node, const void * textures) {
	int hall = HallIn(stage);
	if (hall < 0 || node == NULL || node->model == NULL) return;
	HallOf & of = Of(stage, hall);
	MeshDescription & mesh = *node->model;
	int words = mesh.stride / 4, colour = (mesh.flags & 0xFFF) == 0x42 ? 3 : -1;
	if (words > 10 || mesh.indexCount < 3 || mesh.primitiveKind > 1 || mesh.vertexCount > 60000) return;
	static BYTE * s_vertices;   // the last model's, its buffers are made by now
	static WORD * s_indices;
	operator delete(s_vertices);
	operator delete(s_indices);
	const UINT MORE = 400;
	UINT vertexCount = mesh.vertexCount, indexCount = 0, cuts = 0;
	s_vertices = (BYTE *)operator new((vertexCount + MORE) * mesh.stride);
	s_indices = (WORD *)operator new((mesh.indexCount * 3 + MORE * 3) * sizeof(WORD));
	memcpy(s_vertices, mesh.vertices, vertexCount * mesh.stride);
	ModelMeshPart whole = { 0 };
	whole.triangles = mesh.primitiveKind == 0 ? mesh.indexCount / 3 : mesh.indexCount - 2;
	UINT partCount = node->partCount > 0 ? node->partCount : 1;
	ModelMeshPart * parts = node->partCount > 0 ? node->parts : &whole;
	struct { DWORD triangles, first; } made[32];
	if (partCount > 32) return;
	for (UINT p = 0; p < partCount; p++) {
		made[p].first = indexCount;
		for (UINT t = 0; t < parts[p].triangles; t++) {
			const WORD * at = mesh.indices + parts[p].firstIndex + (mesh.primitiveKind == 0 ? t * 3 : t);
			WORD corner[3] = { at[0], at[1], at[2] };
			if (mesh.primitiveKind == 1 && t & 1) corner[1] = at[2], corner[2] = at[1];
			if (corner[0] == corner[1] || corner[1] == corner[2] || corner[0] == corner[2]) continue;
			Cut triangle, left[4];
			BOOL floor = FALSE;
			triangle.count = 3;
			for (int k = 0; k < 3; k++) memcpy(triangle.at[k], mesh.vertices + corner[k] * mesh.stride, mesh.stride);
			int count = vertexCount + 32 > mesh.vertexCount + MORE ? -1 : LessHall(hall, triangle, words, colour, left, &floor);
			if (count < 0) {
				for (int k = 0; k < 3; k++) s_indices[indexCount++] = corner[k];
			} else {
				cuts++;
				for (int i = 0; i < count; i++) {
					for (int k = 0; k < left[i].count; k++) memcpy(s_vertices + (vertexCount + k) * mesh.stride, left[i].at[k], mesh.stride);
					for (int k = 2; k < left[i].count; k++) {
						s_indices[indexCount++] = (WORD)vertexCount;
						s_indices[indexCount++] = (WORD)(vertexCount + k - 1);
						s_indices[indexCount++] = (WORD)(vertexCount + k);
					}
					vertexCount += left[i].count;
				}
			}
			// Take the texture from the wall or floor itself, not from what's in front of the wall (a window)
			HallSkin & skin = floor ? of.floor : of.wall;
			float off = triangle.at[0][2] - s_doors[s_halls[hall].door].origin.z;
			const UINT * keys = (const UINT *)textures;
			if (count >= 0 && colour < 0 && !skin.is && node->partCount > 0 && parts[p].partTextureIndex < keys[0] && (floor || off > -0.05f && off < 0.05f))
				Skin(skin, triangle, floor ? 2 : 1, keys[parts[p].partTextureIndex + 1]);
		}
		made[p].triangles = (indexCount - made[p].first) / 3;
	}
	if (cuts == 0) return;
	for (UINT p = 0; p < node->partCount; p++) node->parts[p].triangles = made[p].triangles, node->parts[p].firstIndex = made[p].first;
	mesh.vertices = s_vertices;
	mesh.vertexCount = vertexCount;
	mesh.indices = s_indices;
	mesh.indexCount = indexCount;
	mesh.primitiveKind = 0;
	HostLog("doors: cut %u triangles from a park wall or floor", cuts);
}

// The tower: the place of the story's last fight (Media\Stage\Custom\Stg40) stands in the Expo Stadium site's yard,
// as a second stage the game doesn't know about. Its models are drawn after the site's, and its collision and rails
// are moved into place and registered each tick. Its sky and lights are left out.
extern "C" void HostDiscFileFree(void * block);
extern "C" void * HostDiscFileWhole(const char * name, unsigned * size);   // host/files.cpp
char * getenv(const char * name);
int    sscanf(const char * text, const char * format, ...);
static struct Guest {
	StageBin *      host, * stage;
	void *          file;
	CollisionsEntry entry;
	float           matrix[16];   // from its own space to the site's
	GrindPathGroup * cells;       // its moved rails by grid cell (0x400), and their lists
	GrindPath * *   listed;
	GrindPathEntry  rails;
} s_guest;

// Reads one of its files into VirtualAlloc memory, because stage files are freed with VirtualFree
static void * GuestFile(const char * suffix) {
	char path[64];
	sprintf(path, "D:\\Media\\Stage\\Custom\\Stg40_%s", suffix);   // the game asks for A:, which is also the disc
	unsigned size = 0;
	void * whole = HostDiscFileWhole(path, &size);
	if (whole == NULL) return NULL;
	void * block = VirtualAlloc(NULL, size, 0x3000, 4);
	if (block != NULL) memcpy(block, whole, size);
	HostDiscFileFree(whole);
	return block;
}

static void GuestGone() {
	StageBin * stage = s_guest.stage;
	void * file = s_guest.file;
	if (s_guest.cells != NULL) VirtualFree(s_guest.cells, 0, 0x8000);
	if (s_guest.listed != NULL) VirtualFree(s_guest.listed, 0, 0x8000);
	memset(&s_guest, 0, sizeof s_guest);
	if (stage != NULL) delete stage;
	if (file != NULL) VirtualFree(file, 0, 0x8000);
}

// Moves a bounding box: the box around its eight moved corners
template <class Box> static void GuestBox(Box & box, const float * matrix) {
	float low[3] = { box.min.x, box.min.y, box.min.z }, high[3] = { box.max.x, box.max.y, box.max.z }, least[3], most[3];
	for (int corner = 0; corner < 8; corner++) {
		float from[3] = { corner & 1 ? high[0] : low[0], corner & 2 ? high[1] : low[1], corner & 4 ? high[2] : low[2] };
		for (int k = 0; k < 3; k++) {
			float to = from[0] * matrix[k] + from[1] * matrix[4 + k] + from[2] * matrix[8 + k] + matrix[12 + k];
			if (corner == 0 || to < least[k]) least[k] = to;
			if (corner == 0 || to > most[k]) most[k] = to;
		}
	}
	box.min.x = least[0], box.min.y = least[1], box.min.z = least[2];
	box.max.x = most[0], box.max.y = most[1], box.max.z = most[2];
}

// Moves the rails and lists them by grid cell again. The grid is 32 by 32 cells of 128 units and wraps around, and a
// rail is in every cell it crosses (CSysColiManager::QueryStage). Returns their number.
static UINT GuestRails(StageBin * stage, const float * matrix) {
	GrindPathGroup * * header = (GrindPathGroup * *)stage->GetRails();
	if (header == NULL || *header == NULL) return 0;
	GrindPathGroup * was = *header;
	UINT most = 0, count = 0;
	for (UINT cell = 0; cell < 0x400; cell++) if (was[cell].grindPaths != NULL) most += was[cell].cnt;
	if (most == 0) return 0;
	GrindPath * * paths = (GrindPath * *)VirtualAlloc(NULL, most * sizeof(GrindPath *), 0x3000, 4);
	if (paths == NULL) return 0;
	for (UINT cell = 0; cell < 0x400; cell++) {
		if (was[cell].grindPaths == NULL) continue;
		for (UINT k = 0; k < was[cell].cnt; k++) {
			GrindPath * path = was[cell].grindPaths[k];
			UINT seen = 0;
			while (seen < count && paths[seen] != path) seen++;
			if (seen == count) paths[count++] = path;
		}
	}
	// Move each rail once: its nodes and normals, and its box with the same margin
	UINT lists = 0;
	for (UINT p = 0; p < count; p++) {
		GrindPath & path = *paths[p];
		float least[3] = { 0, 0, 0 }, mostAt[3] = { 0, 0, 0 }, low[3] = { 0, 0, 0 }, high[3] = { 0, 0, 0 };
		for (UINT n = 0; n < path.nodeCnt; n++) {
			GrindPathNode & node = path.nodes[n];
			float from[3] = { node.pos.x, node.pos.y, node.pos.z }, up[3] = { node.normal.x, node.normal.y, node.normal.z }, to[3], turned[3];
			for (int k = 0; k < 3; k++) {
				to[k] = from[0] * matrix[k] + from[1] * matrix[4 + k] + from[2] * matrix[8 + k] + matrix[12 + k];
				turned[k] = up[0] * matrix[k] + up[1] * matrix[4 + k] + up[2] * matrix[8 + k];
				if (n == 0 || from[k] < low[k]) low[k] = from[k];
				if (n == 0 || from[k] > high[k]) high[k] = from[k];
				if (n == 0 || to[k] < least[k]) least[k] = to[k];
				if (n == 0 || to[k] > mostAt[k]) mostAt[k] = to[k];
			}
			node.pos.x = to[0], node.pos.y = to[1], node.pos.z = to[2];
			node.normal.x = turned[0], node.normal.y = turned[1], node.normal.z = turned[2];
		}
		if (path.nodeCnt == 0) { GuestBox(path.bounds, matrix); }
		else {
			float under[3] = { low[0] - path.bounds.min.x, low[1] - path.bounds.min.y, low[2] - path.bounds.min.z };
			float over[3] = { path.bounds.max.x - high[0], path.bounds.max.y - high[1], path.bounds.max.z - high[2] };
			path.bounds.min.x = least[0] - under[0], path.bounds.min.y = least[1] - under[1], path.bounds.min.z = least[2] - under[2];
			path.bounds.max.x = mostAt[0] + over[0], path.bounds.max.y = mostAt[1] + over[1], path.bounds.max.z = mostAt[2] + over[2];
		}
		int x0 = (int)floorf(path.bounds.min.x) >> 7, x1 = (int)ceilf(path.bounds.max.x) >> 7;
		int z0 = (int)floorf(path.bounds.min.z) >> 7, z1 = (int)ceilf(path.bounds.max.z) >> 7;
		lists += (UINT)((x1 - x0 + 1) * (z1 - z0 + 1));
	}
	GrindPathGroup * cells = (GrindPathGroup *)VirtualAlloc(NULL, 0x400 * sizeof(GrindPathGroup), 0x3000, 4);
	GrindPath * * listed = (GrindPath * *)VirtualAlloc(NULL, (lists + 1) * sizeof(GrindPath *), 0x3000, 4);
	if (cells == NULL || listed == NULL) {
		VirtualFree(paths, 0, 0x8000);
		return 0;
	}
	// Two passes: count each cell's rails, then fill its list
	for (int pass = 0; pass < 2; pass++) {
		if (pass == 1) {
			GrindPath * * next = listed;
			for (UINT cell = 0; cell < 0x400; cell++) {
				cells[cell].grindPaths = next;
				next += cells[cell].cnt;
				cells[cell].cnt = 0;
			}
		}
		for (UINT p = 0; p < count; p++) {
			GrindPath & path = *paths[p];
			int x0 = (int)floorf(path.bounds.min.x) >> 7, x1 = (int)ceilf(path.bounds.max.x) >> 7;
			int z0 = (int)floorf(path.bounds.min.z) >> 7, z1 = (int)ceilf(path.bounds.max.z) >> 7;
			if (x1 - x0 > 31) x1 = x0 + 31;
			if (z1 - z0 > 31) z1 = z0 + 31;
			for (int z = z0; z <= z1; z++)
				for (int x = x0; x <= x1; x++) {
					GrindPathGroup & cell = cells[(z & 0x1F) * 0x20 + (x & 0x1F)];
					if (pass == 1) cell.grindPaths[cell.cnt] = &path;
					cell.cnt++;
				}
		}
	}
	if (getenv("JSRF_TOWER_RAILS"))   // for tests: logs each rail
		for (UINT p = 0; p < count; p++) {
			GrindPath & path = *paths[p];
			if (path.nodeCnt > 1) HostLog("doors: rail %u, %u nodes, flags %x, from %.1f %.1f %.1f to %.1f %.1f %.1f", p, path.nodeCnt, path.flags,
				path.nodes[0].pos.x, path.nodes[0].pos.y, path.nodes[0].pos.z, path.nodes[path.nodeCnt - 1].pos.x, path.nodes[path.nodeCnt - 1].pos.y, path.nodes[path.nodeCnt - 1].pos.z);
		}
	VirtualFree(paths, 0, 0x8000);
	s_guest.cells = cells;
	s_guest.listed = listed;
	return count;
}

// The site's invisible walls reach far above the visible ones and block the tower's ways. Lower them to just above
// what's visible. CURTAIN_TOPS has x, z and the visible top, measured from the stage's models. Corners that aren't
// listed stay.
static const short CURTAIN_TOPS[][3] = {
	{ -1208, -590, 175 }, { -1186, -671, 175 }, { -1186, -508, 175 }, { -1129, -729, 175 }, { -1126, -449, 175 }, { -1052, -622, 120 },
	{ -1052, -542, 144 }, { -1046, -622, 120 }, { -1046, -548, 120 }, { -1046, -479, 147 }, { -1045, -427, 175 }, { -1040, -479, 147 },
	{ -1009, -689, 120 }, { -1002, -685, 120 }, { -973, -608, 40 }, { -972, -548, 120 }, { -966, -602, 40 }, { -966, -542, 120 },
	{ -960, -418, 135 }, { -960, -358, 135 }, { -498, 31, 175 }, { -476, -51, 175 }, { -476, 112, 175 }, { -417, -110, 175 },
	{ -417, 172, 175 }, { -344, -2, 120 }, { -344, 71, 120 }, { -338, 2, 120 }, { -338, 67, 120 }, { -336, -132, 175 },
	{ -336, 140, 135 }, { -336, 193, 175 }, { -330, 140, 135 }, { -256, -18, 120 }, { -255, -12, 120 }, { -255, 170, 135 },
	{ -253, 104, 120 }, { -253, 110, 120 }, { -225, -1250, 175 }, { -182, -602, 40 }, { -182, -542, 40 }, { -182, -418, 55 },
	{ -182, -358, 55 }, { -178, -1169, 120 }, { -176, -608, 58 }, { -176, -548, 58 }, { -176, -142, 175 }, { -175, -1164, 120 },
	{ -144, -1179, 120 }, { -144, -1172, 120 }, { -96, -142, 120 }, { 74, -1520, 40 }, { 86, -1588, 40 }, { 174, -418, 55 },
	{ 174, -142, 93 }, { 176, -1250, 135 }, { 176, -1179, 120 }, { 176, -1172, 120 }, { 192, -1499, 40 }, { 244, -1560, 40 },
	{ 253, -1110, 120 }, { 257, -1114, 120 }, { 287, -1239, 120 }, { 295, -18, 40 }, { 296, -542, 40 }, { 304, -549, 40 },
	{ 304, -12, 40 }, { 309, -1055, 40 }, { 314, -1059, 40 }, { 315, -1396, 40 }, { 366, -1457, 40 }, { 366, -1224, 40 },
	{ 394, -1382, 40 }, { 701, -881, 55 }, { 1344, 104, 120 }, { 1344, 110, 120 }, { 1344, 170, 135 }, { 1419, 54, 40 },
	{ 1424, 60, 40 }, { 1425, 196, 175 }, { 1428, 55, 40 }, { 1475, -108, 135 }, { 1506, 174, 175 }, { 1519, -25, 135 },
	{ 1564, -50, 175 }, { 1566, 114, 175 }, { 1587, 33, 175 }
};
static void CurtainsLow(StageBin * stage) {
	Collisions * all = (Collisions *)stage->GetCollisions();
	UINT lowered = 0, corners = 0, kept = 0;
	for (UINT g = 0; g < all->groupCnt; g++) {
		CollisionModelGroup & group = all->groups[g];
		for (UINT m = 0; m < group.modelCnt; m++) {
			CollisionModel & model = group.models[m];
			float * vertices = (float *)model.vertices;   // four floats a corner
			const float * t = &model.transform._11;
			if (model.triangleCnt == 0 || model.vertexCnt == 0) continue;
			bool curtain = true;
			for (UINT k = 0; k < model.triangleCnt && curtain; k++) {
				const CollisionTriangle & triangle = model.triangles[k];
				float top = -1.0e9f;
				for (int corner = 0; corner < 3; corner++) {
					const float * from = vertices + ((triangle.vertexIndices >> (10 * corner)) & 0x3FF) * 4;
					float y = from[0] * t[1] + from[1] * t[5] + from[2] * t[9] + t[13];
					if (y > top) top = y;
				}
				curtain = (triangle.flags & 4) != 0 && top > 250.0f;
			}
			if (!curtain) continue;
			int axis = fabsf(t[1]) > fabsf(t[5]) ? (fabsf(t[1]) > fabsf(t[9]) ? 0 : 2) : (fabsf(t[5]) > fabsf(t[9]) ? 1 : 2);
			float scale = t[1 + axis * 4];
			if (fabsf(scale) < 0.001f) continue;
			for (UINT v = 0; v < model.vertexCnt; v++) {
				float * from = vertices + v * 4;
				float x = from[0] * t[0] + from[1] * t[4] + from[2] * t[8] + t[12];
				float y = from[0] * t[1] + from[1] * t[5] + from[2] * t[9] + t[13];
				float z = from[0] * t[2] + from[1] * t[6] + from[2] * t[10] + t[14];
				if (y <= 250.0f) continue;
				int found = -1;
				for (int k = 0; k < (int)(sizeof CURTAIN_TOPS / sizeof *CURTAIN_TOPS); k++)
					if (fabsf(x - CURTAIN_TOPS[k][0]) < 3.0f && fabsf(z - CURTAIN_TOPS[k][1]) < 3.0f) found = k;
				if (found < 0) { kept++; continue; }
				from[axis] += ((float)CURTAIN_TOPS[found][2] + 4.0f - y) / scale;
				corners++;
			}
			lowered++;
		}
	}
	HostLog("doors: fitted %u invisible walls of the Expo Stadium site to the visible ones (%u corners, %u left)", lowered, corners, kept);
}

// A triangle's flags say which corner is least and greatest on each axis (two bits each from bit 16), and queries take
// its box from them (CSysColiManager::QueryStage). A moved triangle isn't found without new ones.
static UINT Sides(const float at[3][3]) {
	UINT sides = 0;
	for (int k = 0; k < 3; k++) {
		UINT least = 0, most = 0;
		for (UINT corner = 1; corner < 3; corner++) {
			if (at[corner][k] < at[least][k]) least = corner;
			if (at[corner][k] > at[most][k]) most = corner;
		}
		sides |= (least | most << 2) << (4 * k);
	}
	return sides;
}

// Low fences that meet a tall one: their invisible walls share its corner and slant up to it. Each is made again as
// high as the fence, in level pieces: its ends (x, z), where the first piece stops (0 to 1) and the pieces' tops.
static const struct { float a[2], b[2], part, top[2]; } FENCE_TOPS[] = {
	{ { 174, -418 }, { 174, -142 }, 0, { 0, 37 } }, { { -182, -418 }, { 174, -418 }, 0, { 0, 37 } }, { { -182, -418 }, { -182, -358 }, 0, { 0, 37 } },
	{ { -960, -358 }, { -182, -358 }, 0, { 0, 37 } }, { { -256, -18 }, { 295, -18 }, 0.29f, { 120, 40 } }, { { -255, -12 }, { 304, -12 }, 0.284f, { 120, 40 } },
	{ { -176, -548 }, { 304, -549 }, 0, { 0, 40 } }, { { -973, -608 }, { -176, -608 }, 0, { 0, 40 } }, { { -176, -608 }, { -176, -548 }, 0, { 0, 40 } },
	// lane dividers at one corner, which the disc has solid only just above the road
	{ { 114, -461 }, { 215, -461 }, 0, { 0, -10 } }, { { 114, -459 }, { 213, -459 }, 0, { 0, -10 } }, { { 174, -501 }, { 255, -501 }, 0, { 0, -10 } },
	{ { 174, -499 }, { 253, -499 }, 0, { 0, -10 } }, { { 213, -459 }, { 213, -300 }, 0, { 0, -10 } }, { { 215, -461 }, { 215, -300 }, 0, { 0, -10 } },
	{ { 253, -499 }, { 253, -360 }, 0, { 0, -10 } }, { { 255, -501 }, { 255, -360 }, 0, { 0, -10 } },
};
static void FencesLevel(StageBin * stage) {
	enum { FENCES_LOW = sizeof FENCE_TOPS / sizeof *FENCE_TOPS, MODELS = 6, MOST = 1023 };
	static float vertices[MODELS][MOST][4];
	static CollisionTriangle triangles[MODELS][MOST];
	Collisions * all = (Collisions *)stage->GetCollisions();
	int models = 0, made = 0;
	for (UINT g = 0; g < all->groupCnt; g++)
		for (UINT m = 0; m < all->groups[g].modelCnt; m++) {
			CollisionModel & model = all->groups[g].models[m];
			if (models == MODELS || model.triangleCnt + 4 * FENCES_LOW > MOST || model.vertexCnt + 8 * FENCES_LOW > MOST) continue;
			float (*v)[4] = vertices[models];
			CollisionTriangle * out = triangles[models];
			UINT corners = model.vertexCnt, count = 0;
			bool done[FENCES_LOW] = { false }, any = false;
			for (UINT i = 0; i < corners; i++) {
				const float * from = (const float *)model.vertices + i * 4, * t = &model.transform._11;
				for (int k = 0; k < 3; k++) v[i][k] = from[0] * t[k] + from[1] * t[4 + k] + from[2] * t[8 + k] + t[12 + k];
				v[i][3] = from[3];
			}
			for (UINT i = 0; i < model.triangleCnt; i++) {
				const CollisionTriangle & triangle = model.triangles[i];
				const float * at[3];
				for (int c = 0; c < 3; c++) at[c] = v[(triangle.vertexIndices >> (10 * c)) & 0x3FF];
				int fence = -1;
				for (int f = 0; f < FENCES_LOW && fence < 0 && (triangle.flags & 4) != 0; f++) {
					int a = 0, b = 0;
					for (int c = 0; c < 3; c++) {
						a += fabsf(at[c][0] - FENCE_TOPS[f].a[0]) < 1.0f && fabsf(at[c][2] - FENCE_TOPS[f].a[1]) < 1.0f;
						b += fabsf(at[c][0] - FENCE_TOPS[f].b[0]) < 1.0f && fabsf(at[c][2] - FENCE_TOPS[f].b[1]) < 1.0f;
					}
					if (a > 0 && b > 0 && a + b == 3) fence = f;
				}
				if (fence < 0) { out[count++] = triangle; continue; }
				any = true;
				if (done[fence]) continue;
				done[fence] = true;
				made++;
				float ends[2][2], foot = at[0][1];
				for (int c = 1; c < 3; c++) if (at[c][1] < foot) foot = at[c][1];
				memcpy(ends[0], FENCE_TOPS[fence].a, sizeof ends[0]);
				memcpy(ends[1], FENCE_TOPS[fence].b, sizeof ends[1]);
				// which way it faces, across it
				float nx = (at[1][1] - at[0][1]) * (at[2][2] - at[0][2]) - (at[1][2] - at[0][2]) * (at[2][1] - at[0][1]);
				float nz = (at[1][0] - at[0][0]) * (at[2][1] - at[0][1]) - (at[1][1] - at[0][1]) * (at[2][0] - at[0][0]);
				float dx = ends[1][0] - ends[0][0], dz = ends[1][1] - ends[0][1];
				bool turned = -dz * nx + dx * nz < 0.0f;
				for (int piece = 0; piece < 2; piece++) {
					float from = piece ? FENCE_TOPS[fence].part : 0.0f, to = piece ? 1.0f : FENCE_TOPS[fence].part;
					if (from >= to) continue;
					UINT first = corners;
					for (int c = 0; c < 4; c++, corners++) {   // foot and top at from, then at to
						float u = c < 2 ? from : to;
						v[corners][0] = ends[0][0] + dx * u, v[corners][1] = c & 1 ? FENCE_TOPS[fence].top[piece] : foot, v[corners][2] = ends[0][1] + dz * u;
						v[corners][3] = v[0][3];
					}
					static const UINT ORDER[2][3] = { { 0, 2, 3 }, { 0, 3, 1 } };
					for (int half = 0; half < 2; half++) {
						UINT c0 = first + ORDER[half][0], c1 = first + ORDER[half][turned ? 2 : 1], c2 = first + ORDER[half][turned ? 1 : 2];
						float of[3][3];
						memcpy(of[0], v[c0], sizeof of[0]), memcpy(of[1], v[c1], sizeof of[1]), memcpy(of[2], v[c2], sizeof of[2]);
						out[count].vertexIndices = c0 | c1 << 10 | c2 << 20;
						out[count++].flags = (triangle.flags & 0xF000FFFF) | Sides(of) << 16;
					}
				}
			}
			if (!any) continue;
			models++;
			model.vertices = (D3DVECTOR4 *)v, model.vertexCnt = corners;
			model.triangles = out, model.triangleCnt = count;
			for (int k = 0; k < 16; k++) (&model.transform._11)[k] = k % 5 == 0 ? 1.0f : 0.0f;
		}
	HostLog("doors: levelled %d of %d walls to their fences (%d models)", made, (int)FENCES_LOW, models);
}

static void GuestLoad(StageBin * host) {
	if (s_guest.host == host) return;
	GuestGone();
	// Where the middle of the tower's floor goes, and its turn around MIDDLE in degrees, counterclockwise from above
	float at[3] = { 177.0f, 916.6f, -420.0f }, turn = 303.0f;   // its three poles up from the ground are in the middle field
	static const float MIDDLE[2] = { 121.0f, -10.0f };
	if (const char * told = getenv("JSRF_TOWER")) sscanf(told, "%f,%f,%f,%f", &at[0], &at[1], &at[2], &turn);   // for tests
	float c = cosf(turn * 3.14159265f / 180.0f), n = sinf(turn * 3.14159265f / 180.0f);
	float matrix[16] = { c, 0, n, 0, 0, 1, 0, 0, -n, 0, c, 0,
	                     at[0] + MIDDLE[0] - (MIDDLE[0] * c - MIDDLE[1] * n), at[1], at[2] + MIDDLE[1] - (MIDDLE[0] * n + MIDDLE[1] * c), 1 };
	void * file = GuestFile(".bin");
	if (file == NULL) return;
	StageBin * stage = new StageBin(file);
	UINT sets = 0;
	for (UINT set = stage->fileBuf->modelSetStarts[0]; set < stage->fileBuf->modelSetStarts[2]; set++) {
		char suffix[16];
		sprintf(suffix, "%02u.dat", set);
		void * models = GuestFile(suffix);
		if (models == NULL) continue;
		stage->LoadModelSet(set, (UINT *)models);
		VirtualFree(models, 0, 0x8000);
		sets++;
	}
	Collisions * all = (Collisions *)stage->GetCollisions();
	// The first model is the room: eight invisible walls and the floor, 24 triangles. Drop it, the yard is the floor.
	if (all->groupCnt > 0 && all->groups[0].modelCnt > 0 && all->groups[0].models[0].triangleCnt == 24) all->groups[0].models[0].triangleCnt = 0;
	for (UINT g = 0; g < all->groupCnt; g++) {
		CollisionModelGroup & group = all->groups[g];
		for (UINT m = 0; m < group.modelCnt; m++) {
			CollisionModel & model = group.models[m];
			float * to = &model.transform._11, was[16];
			memcpy(was, to, sizeof was);
			for (int row = 0; row < 4; row++)
				for (int col = 0; col < 4; col++) {
					float sum = 0.0f;
					for (int k = 0; k < 4; k++) sum += was[row * 4 + k] * matrix[k * 4 + col];
					to[row * 4 + col] = sum;
				}
			GuestBox(model.bounds, matrix);
			const float * corners = (const float *)model.vertices;   // four floats a corner
			for (UINT t = 0; t < model.triangleCnt; t++) {
				CollisionTriangle & triangle = model.triangles[t];
				float at[3][3];
				for (int corner = 0; corner < 3; corner++) {
					const float * from = corners + ((triangle.vertexIndices >> (10 * corner)) & 0x3FF) * 4;
					for (int k = 0; k < 3; k++)
						at[corner][k] = from[0] * to[k] + from[1] * to[4 + k] + from[2] * to[8 + k] + to[12 + k];
				}
				triangle.flags = (triangle.flags & 0xF000FFFF) | Sides(at) << 16;
			}
		}
		GuestBox(group.bounds, matrix);
	}
	UINT rails = GuestRails(stage, matrix);
	s_guest.host = host;
	s_guest.stage = stage;
	s_guest.file = file;
	memcpy(s_guest.matrix, matrix, sizeof matrix);
	HostLog("doors: placed the tower in the Expo Stadium site at %.1f %.1f %.1f, turned %.0f (%u sets of models, %u groups of collision, %u rails)", at[0], at[1], at[2], turn, sets, all->groupCnt, rails);
}

// Each tick, after the stage's own collision is registered (CStage::Exec0Default)
void NetDoorsGuestTick(StageBin * stage) {
	if (stage == NULL || s_guest.host != stage || s_guest.stage == NULL) return;
	s_guest.entry.header = (Collisions *)s_guest.stage->GetCollisions();
	g_collisionManager.registerStageCollisions(&s_guest.entry);
	if (s_guest.cells != NULL) {
		s_guest.rails.header = &s_guest.cells;
		g_collisionManager.registerStageGrindPath(&s_guest.rails);
	}
}

// After the stage's own models (StageBin::DrawStatic)
static void GuestDraw(StageBin * host) {
	if (host == NULL || s_guest.host != host || s_guest.stage == NULL) return;
	StageBin * stage = s_guest.stage;
	PushMatrix();
	MultiMatrix((D3DMATRIX *)s_guest.matrix);
	if (g_specularEnable != TRUE) {
		g_specularEnable = TRUE;
		g_pMGameGLInterface->setSpecularEnable(TRUE);
	}
	StageVisuals * visuals = stage->fileVisuals;
	for (int pass = 0; pass < 2; pass++) {   // transparent parts last
		BOOL blend = pass == 1;
		if (g_alphaBlendEnabled != blend) {
			g_alphaBlendEnabled = blend;
			g_pMGameGLInterface->setAlphaBlendEnabled(blend);
		}
		for (UINT g = 0; g < visuals->count; g++) {
			StageObjectGroup & group = visuals->groups[g];
			for (UINT k = 0; k < group.count; k++) {
				StageObject & object = group.objects[k];
				if (object.type < 0 || object.type > 3 || (object.type == 1 || object.type == 3) != (pass == 1)) continue;
				if (object.model < 0 || (UINT)object.model >= stage->modelCnt) continue;
				StageModel & model = stage->models[object.model];
				if (model.model == NULL) continue;
				if (g_lighting != model.lighting) {
					g_lighting = model.lighting;
					g_pMGameGLInterface->setLighting(model.lighting);
				}
				PushMatrix();
				if (object.type == 1 || object.type == 2) MultiMatrix(&object.matrix);
				if (object.type == 1) model.model->stage1VOffset = object.stage1VOffset;
				model.model->Draw(0, 0);
				PopMatrix();
			}
		}
	}
	if (g_alphaBlendEnabled != FALSE) {
		g_alphaBlendEnabled = FALSE;
		g_pMGameGLInterface->setAlphaBlendEnabled(FALSE);
	}
	PopMatrix();
}

// Called by StageBin's destructor
void NetDoorsStageGone(StageBin * stage) {
	if (stage == s_guest.host) GuestGone();
	for (int i = 0; i < HALLS; i++) {
		if (s_hallOf[i].stage != stage) continue;
		operator delete(s_hallOf[i].kept[0]);
		operator delete(s_hallOf[i].kept[1]);
		memset(&s_hallOf[i], 0, sizeof s_hallOf[i]);
	}
}

struct HallVertex { float x, y, z; D3DCOLOR colour; float u, v; };
// The stage's light, scaled by part
static D3DCOLOR Lit(const float light[3], float part) {
	return 0xFF000000 | (UINT)(light[0] * part * 255.0f) << 16 | (UINT)(light[1] * part * 255.0f) << 8 | (UINT)(light[2] * part * 255.0f);
}

static HallVertex HallPoint(const HallSkin & skin, const float light[3], float part, float x, float y, float z, float s, float t) {
	float dark = 1.0f - z / DARK;
	part *= dark < 0.0f ? 0.0f : dark * (0.5f + 0.5f * dark);
	HallVertex v = { x, y, z, Lit(light, part), skin.u[0] * s + skin.u[1] * t + skin.u[2], skin.v[0] * s + skin.v[1] * t + skin.v[2] };
	return v;
}

// JSRF_WALLS, for tests: logs the objects' rails and their owners whenever their number changes
static void WallsLog() {
	static const char * asked = getenv("JSRF_WALLS");
	static UINT last;
	if (asked == NULL || g_collisionManager.nextRailId == last) return;
	last = g_collisionManager.nextRailId;
	for (int bucket = 0; bucket < 256; bucket++)
		for (ObjectGrindPathNode * rail = g_collisionManager.objectGrindPathLists[bucket]; rail != NULL; rail = rail->bucketNext) {
			GrindPathNode * nodes = rail->nodes[rail->nodeSet];
			CActBase * owner = rail->objectId >= 0 ? g_lpActMan->GetAction((eACTID)rail->objectId) : NULL;
			HostLog("walls: rail %u of object %x (%s), %u nodes, flags %x, active %d, from %.1f %.1f %.1f to %.1f %.1f %.1f", rail->id, rail->objectId,
			        owner != NULL ? typeid(*owner).name() : "none", rail->nodeCnt, rail->flags, rail->active,
			        nodes[0].pos.x, nodes[0].pos.y, nodes[0].pos.z, nodes[rail->nodeCnt - 1].pos.x, nodes[rail->nodeCnt - 1].pos.y, nodes[rail->nodeCnt - 1].pos.z);
		}
}

void NetDoorsHalls(StageBin * stage) {
	WallsLog();
	GuestDraw(stage);
	int hall = HallIn(stage);
	if (hall < 0 || s_hallOf[hall].stage != stage || !s_hallOf[hall].wall.is || !s_hallOf[hall].floor.is) return;
	const HallOf & of = s_hallOf[hall];
	const D3DVECTOR & nodes = s_doors[s_halls[hall].door].origin;
	const float H = s_halls[hall].half, T = s_halls[hall].high, STEP = HALL_END / 10.0f, RIM = 2.5f;
	static HallVertex wall[10 * 18 + 6 + 6 * 6], floor[10 * 6];
	UINT walls = 0, floors = 0;
	// Corners from the front: upper left, upper right, lower right, lower left
	struct Quad {
		static void Add(HallVertex * list, UINT & count, const HallVertex & a, const HallVertex & b, const HallVertex & c, const HallVertex & d) {
			list[count++] = a; list[count++] = b; list[count++] = c;
			list[count++] = a; list[count++] = c; list[count++] = d;
		}
	};
	const float * light = s_halls[hall].light;
	// The sides repeat the cut-out piece of wall back and forth, because what's beside it may be a window. z is
	// measured from the wall until the end.
	#define WALL(x_, y_, z_, along) HallPoint(of.wall, light, 1.0f, nodes.x + (x_), nodes.y + (y_), z_, nodes.x + (along), nodes.y + (y_))
	#define ROOF(x_, z_) HallPoint(of.wall, light, 0.6f, nodes.x + (x_), nodes.y + T, z_, nodes.x + (x_), nodes.y + T + (z_))
	#define FLOOR(x_, z_) HallPoint(of.floor, light, 1.0f, nodes.x + (x_), nodes.y, z_, nodes.x + (x_), nodes.z + (z_))
	for (int i = 0; i < 10; i++) {
		float a = i * STEP, b = a + STEP;
		float W = H * 0.8f, s = i < 5 ? W - i * W * 0.4f : -W + (i - 5) * W * 0.4f, t = i < 5 ? s - W * 0.4f : s + W * 0.4f;
		Quad::Add(wall, walls, WALL(-H, T, a, -s), WALL(-H, T, b, -t), WALL(-H, 0, b, -t), WALL(-H, 0, a, -s));
		Quad::Add(wall, walls, WALL(H, T, b, t), WALL(H, T, a, s), WALL(H, 0, a, s), WALL(H, 0, b, t));
		Quad::Add(wall, walls, ROOF(-H, a), ROOF(H, a), ROOF(H, b), ROOF(-H, b));
		Quad::Add(floor, floors, FLOOR(-H, b), FLOOR(H, b), FLOOR(H, a), FLOOR(-H, a));
	}
	const float E = HALL_END;
	Quad::Add(wall, walls, WALL(-H, T, E, 0), WALL(H, T, E, 0), WALL(H, 0, E, 0), WALL(-H, 0, E, 0));
	for (UINT i = 0; i < walls; i++) wall[i].z += nodes.z;
	for (UINT i = 0; i < floors; i++) floor[i].z += nodes.z;
	// The opening's rim, slightly in front of the wall and untextured
	static HallVertex rim[5 * 6];
	UINT rims = 0;
	const float F = nodes.z - 1.0f, B = nodes.z;
	D3DCOLOR front = Lit(light, 0.36f), edge = Lit(light, 0.2f);
	#define RIM(x_, y_, z_, colour) HallVertex{ nodes.x + (x_), nodes.y + (y_), z_, colour, 0.0f, 0.0f }
	Quad::Add(rim, rims, RIM(-H - RIM, T + RIM, F, front), RIM(-H, T + RIM, F, front), RIM(-H, 0, F, front), RIM(-H - RIM, 0, F, front));
	Quad::Add(rim, rims, RIM(H, T + RIM, F, front), RIM(H + RIM, T + RIM, F, front), RIM(H + RIM, 0, F, front), RIM(H, 0, F, front));
	Quad::Add(rim, rims, RIM(-H, T + RIM, F, front), RIM(H, T + RIM, F, front), RIM(H, T, F, front), RIM(-H, T, F, front));
	Quad::Add(rim, rims, RIM(-H, T, F, edge), RIM(-H, T, B, edge), RIM(-H, 0, B, edge), RIM(-H, 0, F, edge));
	Quad::Add(rim, rims, RIM(H, T, B, edge), RIM(H, T, F, edge), RIM(H, 0, F, edge), RIM(H, 0, B, edge));
	#undef WALL
	#undef ROOF
	#undef FLOOR
	#undef RIM

	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_texIndexPerStage[1] != -1) {
		g_texIndexPerStage[1] = -1;
		g_pMGameGLInterface->setTextureByIndex(1, -1);
	}
	g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
	g_pMGameGLInterface->SetVertexShader(0x142, sizeof(HallVertex));
	struct { int texture; HallVertex * list; UINT count; } draws[3] = {
		{ (int)g_textureSlots.getTexIndex(of.wall.key), wall, walls }, { (int)g_textureSlots.getTexIndex(of.floor.key), floor, floors }, { -1, rim, rims },
	};
	for (int i = 0; i < 3; i++) {
		if (g_texIndexPerStage[0] != draws[i].texture) {
			g_texIndexPerStage[0] = draws[i].texture;
			g_pMGameGLInterface->setTextureByIndex(0, draws[i].texture);
		}
		g_pMGameGLInterface->DrawTriangleList(draws[i].list, draws[i].count);
	}
}

// Which corners have the least and greatest x, y and z: the upper half of a collision triangle's flags (QueryStage)
static UINT Extremes(const float * const corner[3]) {
	UINT flags = 0;
	for (int axis = 0; axis < 3; axis++) {
		UINT least = 0, most = 0;
		for (UINT k = 1; k < 3; k++) {
			if (corner[k][axis] < corner[least][axis]) least = k;
			if (corner[k][axis] > corner[most][axis]) most = k;
		}
		flags |= (least | most << 2) << (16 + axis * 4);
	}
	return flags;
}

// Cuts the opening into the wall's collision and adds the passage's floor, sides and roof, which go on past the dark
static void HallWalls(StageBin * stage, int hall) {
	HallOf & of = Of(stage, hall);
	const D3DVECTOR & nodes = s_doors[s_halls[hall].door].origin;
	Collisions * all = stage->GetCollisions();
	for (UINT g = 0; g < all->groupCnt; g++) {
		CollisionModelGroup & group = all->groups[g];
		for (UINT m = 0; m < group.modelCnt; m++) {
			CollisionModel & model = group.models[m];
			const float * x = &model.transform._11;
			if (model.vertices == NULL || x[0] < 0.9999f || x[5] < 0.9999f || x[10] < 0.9999f) continue;   // skip turned models
			UINT cuts = 0, vertexCount = model.vertexCnt, count = 0;
			static float vertices[1024][4];
			static CollisionTriangle triangles[2048];
			if (vertexCount > 900 || model.triangleCnt > 1900) continue;
			memcpy(vertices, model.vertices, vertexCount * 16);
			for (UINT v = 0; v < vertexCount; v++)
				for (int k = 0; k < 3; k++) vertices[v][k] += x[12 + k];
			for (UINT t = 0; t < model.triangleCnt; t++) {
				const CollisionTriangle & from = model.triangles[t];
				Cut triangle, left[4];
				BOOL floor = FALSE;
				triangle.count = 3;
				for (int k = 0; k < 3; k++) memcpy(triangle.at[k], vertices[from.vertexIndices >> (10 * k) & 1023], 12);
				int pieces = from.flags & 4 && vertexCount < 960 ? LessHall(hall, triangle, 3, -1, left, &floor) : -1;
				if (pieces < 0) {
					triangles[count++] = from;
					continue;
				}
				cuts++;
				for (int i = 0; i < pieces; i++) {
					for (int k = 0; k < left[i].count; k++) memcpy(vertices[vertexCount + k], left[i].at[k], 12), vertices[vertexCount + k][3] = 0.0f;
					for (int k = 2; k < left[i].count; k++) {
						UINT a = vertexCount, b = a + k - 1, c = a + k;
						const float * corner[3] = { vertices[a], vertices[b], vertices[c] };
						triangles[count].vertexIndices = a | b << 10 | c << 20;
						triangles[count++].flags = from.flags & 0xF000FFFF | Extremes(corner);
					}
					vertexCount += left[i].count;
				}
			}
			if (cuts == 0) continue;
			const float H = s_halls[hall].half, T = nodes.y + s_halls[hall].high, F = nodes.y, A = nodes.z, B = nodes.z + HALL_FLOOR, L = nodes.x - H, R = nodes.x + H;
			const struct { UINT kind; float at[4][3]; } quads[4] = {
				{ 1, { { L, F, B }, { R, F, B }, { R, F, A }, { L, F, A } } },
				{ 4, { { L, T, A }, { L, T, B }, { L, F, B }, { L, F, A } } },
				{ 4, { { R, T, B }, { R, T, A }, { R, F, A }, { R, F, B } } },
				{ 0x100, { { L, T, A }, { R, T, A }, { R, T, B }, { L, T, B } } },
			};
			for (int q = 0; q < 4; q++) {
				for (int k = 0; k < 4; k++) memcpy(vertices[vertexCount + k], quads[q].at[k], 12), vertices[vertexCount + k][3] = 0.0f;
				for (int k = 0; k < 2; k++) {
					UINT a = vertexCount, b = a + 1 + (k == 0), c = b + 1;
					const float * corner[3] = { vertices[a], vertices[b], vertices[c] };
					triangles[count].vertexIndices = a | b << 10 | c << 20;
					triangles[count++].flags = quads[q].kind | Extremes(corner);
				}
				vertexCount += 4;
			}
			operator delete(of.kept[0]);
			operator delete(of.kept[1]);
			of.kept[0] = operator new(vertexCount * 16);
			of.kept[1] = operator new(count * sizeof(CollisionTriangle));
			memcpy(of.kept[0], vertices, vertexCount * 16);
			memcpy(of.kept[1], triangles, count * sizeof(CollisionTriangle));
			model.transform._41 = model.transform._42 = model.transform._43 = 0.0f;   // the vertices are in world space now
			model.vertices = (D3DVECTOR4 *)of.kept[0];
			model.vertexCnt = vertexCount;
			model.triangles = (CollisionTriangle *)of.kept[1];
			model.triangleCnt = count;
			if (model.bounds.max.z < B) model.bounds.max.z = B;
			if (group.bounds.max.z < B) group.bounds.max.z = B;
			HostLog("doors: opened the exit of 9,%u (%u triangles)", s_doors[s_halls[hall].door].mission, cuts);
			return;
		}
	}
}

void NetDoorsStage(StageBin * stage, UINT missionId) {
	if (stage == NULL || !Online()) return;
	int hall = HallIn(stage);
	if (hall >= 0) HallWalls(stage, hall);
	if (missionId >> 16 == CHAPTER && NumberOf(missionId) == EXPO_SITE) {
		CurtainsLow(stage);
		FencesLevel(stage);
		GuestLoad(stage);
	}
	if (!IsGarage(missionId)) return;
	static const float END = -340.19f, LONGER = -900.0f;
	Collisions * all = stage->GetCollisions();
	int fences = 0, stagePieces = 0;
	for (UINT g = 0; g < all->groupCnt; g++) {
		CollisionModelGroup & group = all->groups[g];
		for (UINT m = 0; m < group.modelCnt; m++) {
			CollisionModel & model = group.models[m];
			// The invisible wall is a model of two triangles
			if (model.triangleCnt == 2 && model.bounds.min.x > 579.0f && model.bounds.min.x < 580.0f && model.bounds.min.z > -296.0f && model.bounds.max.z < -295.0f) {
				Alley(model);
				HostLog("doors: opened the Garage's road");
				continue;
			}
			for (UINT t = 0; t < model.triangleCnt;) {
				if (model.triangles[t].flags & 4 && model.vertices != NULL && IsFence(model, model.triangles[t])) model.triangles[t] = model.triangles[--model.triangleCnt], fences++;
				else t++;
			}
			for (UINT v = 0; v < model.vertexCnt; v++) {
				D3DVECTOR * at = (D3DVECTOR *)((BYTE *)model.vertices + v * 16);
				if (at->z > END - 0.1f && at->z < END + 0.1f && at->x > 583.0f && at->x < 755.0f && at->y > 98.0f) {
					at->z = LONGER;
					if (model.bounds.min.z > LONGER) model.bounds.min.z = LONGER;
					if (group.bounds.min.z > LONGER) group.bounds.min.z = LONGER;
				}
			}
		}
	}
	// The visible panels. None of the stage's lists draws type -1.
	StageVisuals * visuals = stage->fileVisuals;
	for (UINT g = 0; visuals != NULL && g < visuals->count; g++) {
		StageObjectGroup & group = visuals->groups[g];
		for (UINT k = 0; k < group.count; k++) {
			StageObject & object = group.objects[k];
			for (int i = 0; i < FENCES && object.type == 1; i++)
				if (Near(object.matrix._41, s_fences[i].x) && Near(object.matrix._43, s_fences[i].z)) object.type = -1, stagePieces++;
		}
	}
	if (fences + stagePieces > 0) HostLog("doors: removed %d panels of the Garage fence and %d wall triangles", stagePieces, fences);
}

static CPlayer * Me() {
	CPlayerInput * input = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
	return input != NULL ? (CPlayer *)g_lpActMan->GetAction(input->childActID) : NULL;
}

// Where the player goes this tick: the mission's three digits and the place in it, or -1
// (CMission::startBlockingCall)
int NetRaceGoes(UINT mission, CPlayer * me, int * place);   // NetRace.cpp
extern "C" int HostNetTagHolds(void);   // host/online.cpp
int NetRaceTeleport(UINT mission, int * place);   // NetRace.cpp
int NetDoorsExit(UINT missionId, int * place) {
	if (missionId >> 16 != CHAPTER || !Online()) return -1;
	CPlayer * me = Me();
	if (me == NULL) return -1;
	UINT mission = NumberOf(missionId);
	int goes = NetRaceGoes(mission, me, place);
	for (int i = 0; i < DOORS && goes < 0 && !HostNetTagHolds(); i++) {   // nobody can leave a Tagger's Tag
		const NetDoor & door = s_doors[i];
		if (door.mission != mission) continue;
		float turn = door.facing * 3.14159265f / 32768.0f, s = sinf(turn), c = cosf(turn);
		float x = me->position.x - door.origin.x, up = me->position.y - door.origin.y, z = me->position.z - door.origin.z;
		float side = x * c - z * s, ahead = x * s + z * c;
		if (side <= -door.wide || side >= door.wide || up <= door.low || up >= door.high || ahead <= door.exit || ahead >= door.end) continue;
		*place = door.place;
		HostLog("doors: through to 9,%u", door.goes);
		goes = (int)door.goes;
	}
	// /go or an admin's goto: leave as through a door. Dropped on a track or during an event.
	int at, asked = NetRaceTeleport(mission, &at);
	if (asked >= 0 && goes < 0 && !HostNetTagHolds() && !HostNetTrack((int)mission)) {
		HostLog("doors: sent to 9,%d", asked);
		goes = asked;
		*place = at;
	}
	return goes < 0 ? -1 : (int)(CHAPTER * 100) + goes;
}

// Draws a door's own name on the band (CCaption::DrawSingle), right-aligned and fading like the disc's names
void NetDoorsName(int kind, float alpha) {
	int door = kind - 15 - (int)OWN_NAME;   // CMissionWindow::SetMarkerPart adds the 15
	if (door < 0 || door >= DOORS || s_doors[door].own == NULL || alpha <= 0.0f) return;
	const float SCALE = 0.72f, RIGHT = 339.0f, TOP = 172.0f;
	char text[48];
	strcpy(text, s_doors[door].own);
	drawText(RIGHT - TextStringWidth(SCALE, text), TOP, 1.1f, (DWORD)((alpha > 1.0f ? 1.0f : alpha) * 255.0f) << 24 | 0x0C4470, SCALE, SCALE, text);
}

// Whether the online world respawns a player with no health left (NetRace.cpp) instead of the mission's game over
// (CMission::startBlockingCall)
BOOL NetDoorsRespawns(UINT missionId) { return Online() && missionId >> 16 == CHAPTER; }

// Whether the game is in a stage of the online world, tracks included
BOOL NetDoorsInWorld() {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	return mission != NULL && mission->missionId >> 16 == CHAPTER;
}

BOOL NetDoorsOnTrack() {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission == NULL || mission->missionId >> 16 != CHAPTER) return FALSE;
	return HostNetTrack((int)NumberOf(mission->missionId));
}

// Whether this is a race: an online track, or versus City Rush and Test Runs
BOOL NetDoorsRacing() {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	return NetDoorsOnTrack() || (mission != NULL && (mission->missionId >> 16 == 20 || mission->missionId >> 16 == 32));
}
