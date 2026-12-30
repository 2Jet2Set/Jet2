#include <string.h>
#include "WideMission.hpp"
#include "../Stage/CTumblingStageObjects.hpp"
#include "WideFiles.hpp"
#include "WideDemo.hpp"   // PlayerRecordDisc
#include "../Mission/CMission.hpp"
#include "../Mission/MissionObjectManager.hpp"
#include "../Mission/RacePathManager.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "../Stage/CSysChallengeRegionManager.hpp"
#include "../Stage/CSysDeathWarpManager.hpp"
#include "../Stage/CSysRouteSectionManager.hpp"
#include "../Stage/GraphSearch.hpp"
#include "../Actor/CFireKaijin.hpp"
#include "../Actor/CSearchLight.hpp"
#include "../Actor/CPeopleList.hpp"
#include "../Actor/CPeople.hpp"
#include "../Event/PlayerCameraModes.hpp"

// Check the members that the file's records are copied into
static_assert(sizeof(RoutePoint) >= 0x18 && offsetof(RoutePoint, length) == 0x0C && offsetof(RoutePoint, targetCount) == 0x10, "RoutePoint");
static_assert(sizeof(TalkCharacter) >= 0x170 && offsetof(TalkCharacter, entries) <= 0x168 + 4, "TalkCharacter");
static_assert(sizeof(Volume) == 0x90, "Volume");
static_assert(sizeof(D3DVECTOR) == 12 && sizeof(Angles) == 12, "vectors");

// Zeroed memory for everything one load builds, in chunks that are freed with the file's block (WideOwn)
struct MissionArena {
	const BYTE * block;
	BYTE *       cur;
	BYTE *       end;
};

static void * Take(MissionArena & a, size_t bytes) {
	bytes = (bytes + 15) & ~(size_t)15;
	if (a.cur == NULL || (size_t)(a.end - a.cur) < bytes) {
		size_t size = bytes > 0x10000 ? bytes : 0x10000;
		BYTE * chunk = (BYTE *)operator new(size);
		memset(chunk, 0, size);
		WideOwn(a.block, chunk);
		a.cur = chunk;
		a.end = chunk + size;
	}
	void * p = a.cur;
	a.cur += bytes;
	return p;
}

template <class T> static T * TakeArray(MissionArena & a, UINT count) {
	return (T *)Take(a, (size_t)(count ? count : 1) * sizeof(T));
}

// An offset of 0 is the start of the file
static inline void * At(const BYTE * base, UINT off) {
	return (void *)(base + off);
}
// An offset of 0 is NULL
static inline void * IfSet(const BYTE * base, UINT off) {
	return off > 0 ? (void *)(base + off) : NULL;
}

static inline D3DVECTOR Vec(const float * v) {
	D3DVECTOR r;
	r.x = v[0];
	r.y = v[1];
	r.z = v[2];
	return r;
}

template <class T> static inline void Header(T *& list, UINT & count, const MissionListDisc & d, void * items) {
	list = (T *)items;
	count = d.count;
}

// Every list of lists has this layout
struct PlainList {
	void * items;
	UINT   count;
};
static_assert(sizeof(EnemyGroup) == sizeof(PlainList) && sizeof(AreaSource) == sizeof(PlainList) && sizeof(MissionBinPickupList) == sizeof(PlainList)
	&& sizeof(StageObjectSpawnList) == sizeof(PlainList) && sizeof(RacePathSource) == sizeof(PlainList) && sizeof(MissionBinFlagList) == sizeof(PlainList)
	&& sizeof(CharPreviewList) == sizeof(PlainList), "PlainList");

// Opcodes whose first seven arguments are string offsets, 0 for none. All other arguments are plain words.
static bool OpcodeHasStrings(int opcode) {
	switch (opcode) {
	case 0xBE: case 0xBF: case 0xC0:
	case 0xE8: case 0xE9: case 0xEA:
	case 0xEF:
		return true;
	}
	return false;
}

// The strings are the text in each language: the game's five, Japanese first, then Italian (European discs only),
// then one no disc uses. Italian is played as Spanish (HostLanguage, host/window.cpp), so its text goes there.
extern "C" int HostLanguageChosen(void);   // host/window.cpp
static void BuildArgs(CmdArg * out, int opcode, const UINT * args, const BYTE * base) {
	bool strings = OpcodeHasStrings(opcode);
	for (int j = 0; j < 16; j++) {
		if (strings && j < 7) {
			out[j].s = (char *)IfSet(base, args[j]);
		} else {
			out[j].i = (int)args[j];
		}
	}
	if (strings && HostLanguageChosen() == 5) {
		out[4].s = out[5].s;
	}
}

// Builds a list of lists of plain items. With `always`, an item offset of 0 is the start of the file instead of NULL.
static PlainList * BuildLists(MissionArena & a, const BYTE * base, const MissionListDisc & list, bool always) {
	PlainList * out = TakeArray<PlainList>(a, list.count);
	const ListDisc * d = (const ListDisc *)(base + list.offset);
	for (UINT i = 0; i < list.count; i++) {
		out[i].items = always ? At(base, d[i].items) : IfSet(base, d[i].items);
		out[i].count = d[i].count;
	}
	return out;
}

static void BuildCmds(MissionArena & a, const BYTE * base, CmdList & out, const MissionListDisc & list) {
	out.count = list.count;
	if (list.offset == 0) {
		out.cmds = NULL;
		return;
	}
	Cmd * cmds = TakeArray<Cmd>(a, list.count);
	const CmdDisc * d = (const CmdDisc *)(base + list.offset);
	for (UINT i = 0; i < list.count; i++) {
		cmds[i].header.conditions.flags = (DWORD *)IfSet(base, d[i].conditions.offset);
		cmds[i].header.conditions.count = d[i].conditions.count;
		cmds[i].header.writes.flags = (DWORD *)IfSet(base, d[i].writes.offset);
		cmds[i].header.writes.count = d[i].writes.count;
		cmds[i].header.opcode = d[i].opcode;
		BuildArgs(cmds[i].args, d[i].opcode, d[i].args, base);
	}
	out.cmds = cmds;
}

// Offsets are only set if their count isn't 0
static void BuildPathGraph(MissionArena & a, const BYTE * base, PathGraph * out, const PathGraphDisc * d) {
	out->condition = d->condition;
	out->conditionValue = d->conditionValue;
	memset(out->unused_0x08, 0, sizeof(out->unused_0x08));
	memcpy(out->unused_0x08, d->unused_0x08, sizeof(out->unused_0x08));
	out->nodes = NULL;
	out->nodeCount = d->nodes.count;
	out->sectionIndices = NULL;
	out->sectionCount = d->sections.count;
	if (d->nodes.count > 0) {
		PathNode * nodes = TakeArray<PathNode>(a, d->nodes.count);
		const PathNodeDisc * n = (const PathNodeDisc *)(base + d->nodes.offset);
		for (UINT k = 0; k < d->nodes.count; k++) {
			memcpy(&nodes[k].volume, n[k].volume, sizeof(nodes[k].volume));
			nodes[k].position = Vec(n[k].position);
			nodes[k].kind = n[k].kind;
			memcpy(nodes[k].unused_0xA0, n[k].unused_0xA0, sizeof(nodes[k].unused_0xA0));
			nodes[k].stickMagnitude = n[k].stickMagnitude;
			nodes[k].flags = n[k].flags;
			nodes[k].sectionIndices = n[k].sectionIndices.count > 0 ? (int *)At(base, n[k].sectionIndices.offset) : NULL;
			nodes[k].sectionCount = n[k].sectionIndices.count;
			nodes[k].neighbours = n[k].neighbours.count > 0 ? (UINT *)At(base, n[k].neighbours.offset) : NULL;
			nodes[k].neighbourCount = n[k].neighbours.count;
			memcpy(nodes[k].unused_0xC4, n[k].unused_0xC4, sizeof(nodes[k].unused_0xC4));
		}
		out->nodes = nodes;
	}
	if (d->sections.count > 0) {
		out->sectionIndices = (int *)At(base, d->sections.offset);
	}
}

static_assert(sizeof(((PathNode *)0)->volume) == 0x90 && sizeof(((PathNode *)0)->unused_0xA0) == 0x0C && sizeof(((PathNode *)0)->unused_0xC4) == 0x0C, "PathNode pads");
static_assert(sizeof(((PathGraph *)0)->unused_0x08) == 8, "PathGraph pad");

MissionBin * WideLoadMission(void * block) {
	const BYTE * base = (const BYTE *)block;
	if (base == NULL) {
		return NULL;
	}
	const MissionBinDisc * d = (const MissionBinDisc *)base;
	MissionArena arena = { base, NULL, NULL };
	MissionArena & a = arena;
	MissionBin * out = (MissionBin *)Take(a, sizeof(MissionBin));

	out->stageId = d->stageId;
	for (int i = 0; i < 5; i++) out->missionFlags[i] = d->missionFlags[i];
	out->pickupRespawnSeconds = d->global19FValue;
	out->multipleControllers = d->multipleControllers;
	out->professorKMode = d->professorKMode;
	memcpy(out->unused_0x24, d->unused_0x24, sizeof(out->unused_0x24));
	memcpy(out->unused_0x124, d->pad_0x124, sizeof(out->unused_0x124));
	memcpy(out->playerItemWeights, d->playerItemWeights, sizeof(out->playerItemWeights));
	out->totalTags = d->totalTags;

	{
		void * items = NULL;
		if (d->resources.offset > 0) {
			Resource * res = TakeArray<Resource>(a, d->resources.count);
			const ResourceDisc * r = (const ResourceDisc *)(base + d->resources.offset);
			for (UINT i = 0; i < d->resources.count; i++) {
				res[i].resType = (eFILETYPE)r[i].resType;
				res[i].dwResId = r[i].resId;
				res[i].conditions.flags = (DWORD *)IfSet(base, r[i].conditions.offset);
				res[i].conditions.count = r[i].conditions.count;
				res[i].writes.flags = (DWORD *)IfSet(base, r[i].writes.offset);
				res[i].writes.count = r[i].writes.count;
				res[i].unused_0x18[0] = r[i].unused_0x18[0];
				res[i].unused_0x18[1] = r[i].unused_0x18[1];
			}
			items = res;
		}
		Header(out->resources, out->resourceCount, d->resources, items);
	}
	Header(out->coordinates, out->coordinateCount, d->coordinates, IfSet(base, d->coordinates.offset));

	// tags: only entries of kind 0 have a record with offsets
	{
		void * items = NULL;
		if (d->tagLists.offset > 0) {
			MssnBinTagList * lists = TakeArray<MssnBinTagList>(a, d->tagLists.count);
			const ListDisc * l = (const ListDisc *)(base + d->tagLists.offset);
			for (UINT i = 0; i < d->tagLists.count; i++) {
				lists[i].tags = NULL;
				lists[i].count = l[i].count;
				if (l[i].items > 0) {
					MssnBinTag * entries = TakeArray<MssnBinTag>(a, l[i].count);
					const TagEntryDisc * e = (const TagEntryDisc *)(base + l[i].items);
					for (UINT j = 0; j < l[i].count; j++) {
						entries[j].kind = e[j].kind;
						entries[j].tagIndex = e[j].tagId;
						entries[j].data = NULL;
						if (e[j].data > 0) {
							if (e[j].kind == 0) {
								const TagDisc * t = (const TagDisc *)(base + e[j].data);
								TagData * tag = (TagData *)Take(a, sizeof(TagData));
								memcpy(&tag->volume, t->volume, sizeof(tag->volume));
								tag->position = Vec(t->position);
								tag->marks = (TagMarkSource *)IfSet(base, t->marks);
								tag->markCount = t->markCount;
								tag->type = (eTAGTYPE)t->type;
								tag->idInMssnDat = t->idInMssnDat;
								tag->pointsAndNormal = (TagPointBlock *)IfSet(base, t->points);
								tag->graffitiStopVolume = (Volume *)IfSet(base, t->volume2);
								tag->matrix = (D3DMATRIX *)IfSet(base, t->matrix);
								entries[j].data = (TagData *)tag;
							} else {
								entries[j].data = (TagData *)At(base, e[j].data);
							}
						}
					}
					lists[i].tags = entries;
				}
			}
			items = lists;
		}
		Header(out->tagLists, out->tagListCount, d->tagLists, items);
	}

	// enemies: only the data of kinds 10 and 0x10 has offsets
	{
		void * items = NULL;
		if (d->enemies.offset > 0) {
			MissionRecord * recs = TakeArray<MissionRecord>(a, d->enemies.count);
			const EnemyDisc * e = (const EnemyDisc *)(base + d->enemies.offset);
			for (UINT i = 0; i < d->enemies.count; i++) {
				recs[i].kind = (UINT)e[i].kind;
				recs[i].regionKind = e[i].regionKind;
				recs[i].region = (MissionRegion *)IfSet(base, e[i].region);
				recs[i].count = (int)e[i].count;
				recs[i].data = (MissionRecordData *)IfSet(base, e[i].data);
				if (e[i].data > 0 && e[i].kind == 10) {
					RoutePoint * pts = TakeArray<RoutePoint>(a, e[i].count);
					const EnemyData10Disc * p = (const EnemyData10Disc *)(base + e[i].data);
					for (UINT j = 0; j < e[i].count; j++) {
						pts[j].position = Vec(p[j].position);
						pts[j].length = p[j].length;
						pts[j].targetCount = p[j].targetCount;
						pts[j].targets = (D3DVECTOR *)IfSet(base, p[j].targets);
					}
					recs[i].data = (MissionRecordData *)pts;
				} else if (e[i].data > 0 && e[i].kind == 0x10) {
					PathRecord * pts = TakeArray<PathRecord>(a, e[i].count);
					const EnemyData16Disc * p = (const EnemyData16Disc *)(base + e[i].data);
					for (UINT j = 0; j < e[i].count; j++) {
						pts[j].position = Vec(p[j].position);
						pts[j].angles.x = p[j].angles[0];
						pts[j].angles.y = p[j].angles[1];
						pts[j].angles.z = p[j].angles[2];
						pts[j].count = p[j].count;
						pts[j].points = (D3DVECTOR *)IfSet(base, p[j].points);
					}
					recs[i].data = (MissionRecordData *)pts;
				}
			}
			items = recs;
		}
		Header(out->enemies, out->enemyCount, d->enemies, items);
	}

	{
		void * items = NULL;
		if (d->enemyPaths.offset > 0) {
			BoxGraph * graphs = TakeArray<BoxGraph>(a, d->enemyPaths.count);
			const EnemyPathDisc * g = (const EnemyPathDisc *)(base + d->enemyPaths.offset);
			for (UINT i = 0; i < d->enemyPaths.count; i++) {
				graphs[i].nodeCount = g[i].count;
				graphs[i].nodes = NULL;
				graphs[i].matrix = (D3DMATRIX *)IfSet(base, g[i].matrix);
				if (g[i].nodes > 0) {
					GraphNode * nodes = TakeArray<GraphNode>(a, g[i].count);
					const GraphNodeDisc * n = (const GraphNodeDisc *)(base + g[i].nodes);
					for (UINT j = 0; j < g[i].count; j++) {
						nodes[j].min = Vec(n[j].min);
						nodes[j].max = Vec(n[j].max);
						nodes[j].center = Vec(n[j].center);
						nodes[j].linkCount = n[j].linkCount;
						nodes[j].links = (GraphLink *)IfSet(base, n[j].links);
					}
					graphs[i].nodes = nodes;
				}
			}
			items = graphs;
		}
		Header(out->enemyGraphs, out->enemyGraphCount, d->enemyPaths, items);
	}

	// lists of plain items
	Header(out->enemyGroupLists, out->enemyGroupListCount, d->enemyGroupLists, d->enemyGroupLists.offset > 0 ? BuildLists(a, base, d->enemyGroupLists, false) : NULL);
	Header(out->planeRegions, out->planeRegionCount, d->planeRegions, IfSet(base, d->planeRegions.offset));
	Header(out->portals, out->portalCount, d->portals, IfSet(base, d->portals.offset));
	Header(out->teleporters, out->teleporterCount, d->teleporters, IfSet(base, d->teleporters.offset));
	Header(out->boxRegionLists, out->boxRegionListCount, d->boxRegionLists, d->boxRegionLists.offset > 0 ? BuildLists(a, base, d->boxRegionLists, false) : NULL);
	Header(out->pickupLists, out->pickupListCount, d->pickupLists, d->pickupLists.offset > 0 ? BuildLists(a, base, d->pickupLists, false) : NULL);
	Header(out->objectLists, out->objectListCount, d->objectLists, d->objectLists.offset > 0 ? BuildLists(a, base, d->objectLists, false) : NULL);
	Header(out->stationaryCarsLists, out->stationaryCarsListCount, d->stationaryCarsLists, d->stationaryCarsLists.offset > 0 ? BuildLists(a, base, d->stationaryCarsLists, false) : NULL);

	// pedestrians: tables of effect records that end at kind 0xFF, so add an end record. End records have no path.
	{
		void * items = NULL;
		if (d->pedestrianLists.offset > 0) {
			PeoplePathList * lists = TakeArray<PeoplePathList>(a, d->pedestrianLists.count);
			const ListDisc * l = (const ListDisc *)(base + d->pedestrianLists.offset);
			for (UINT i = 0; i < d->pedestrianLists.count; i++) {
				lists[i].records = NULL;
				lists[i].count = l[i].count;
				if (l[i].items > 0) {
					PeoplePathRecord * recs = TakeArray<PeoplePathRecord>(a, l[i].count + 1);
					const EffectDisc * e = (const EffectDisc *)(base + l[i].items);
					for (UINT j = 0; j < l[i].count; j++) {
						recs[j].kind = e[j].kind;
						recs[j].variant = e[j].variant;
						recs[j].playLandingFirst = e[j].reserved;
						recs[j].count = e[j].pointCount;
						recs[j].path = (D3DVECTOR *)(e[j].path > 0 && (signed char)e[j].kind != -1 ? At(base, e[j].path) : NULL);
						memcpy(&recs[j].angles, e[j].rest, sizeof(recs[j].angles));
					}
					recs[l[i].count].kind = 0xFF;
					lists[i].records = recs;
				}
			}
			items = lists;
		}
		Header(out->pedestrianLists, out->pedestrianListCount, d->pedestrianLists, items);
	}

	{
		void * items = NULL;
		if (d->talkCharacters.offset > 0) {
			TalkCharacter * talks = TakeArray<TalkCharacter>(a, d->talkCharacters.count);
			const TalkDisc * t = (const TalkDisc *)(base + d->talkCharacters.offset);
			for (UINT i = 0; i < d->talkCharacters.count; i++) {
				memcpy(&talks[i], &t[i], offsetof(TalkCharacter, bounds2) + sizeof(talks[i].bounds2));
				talks[i].entries = (TalkEntry *)IfSet(base, t[i].entries);
				talks[i].entryCount = t[i].entryCount;
			}
			items = talks;
		}
		Header(out->talkCharacters, out->talkCharacterCount, d->talkCharacters, items);
	}
	Header(out->graffitiSouls, out->graffitiSoulCount, d->graffitiSouls, IfSet(base, d->graffitiSouls.offset));

	// challenge regions: offsets are set whenever the count isn't 0
	{
		void * items = NULL;
		if (d->challengeRegionLists.count > 0) {
			ChallengeSteps * lists = TakeArray<ChallengeSteps>(a, d->challengeRegionLists.count);
			const ListDisc * l = (const ListDisc *)(base + d->challengeRegionLists.offset);
			for (UINT i = 0; i < d->challengeRegionLists.count; i++) {
				lists[i].steps = NULL;
				lists[i].count = l[i].count;
				if (l[i].count > 0) {
					ChallengeStep * steps = TakeArray<ChallengeStep>(a, l[i].count);
					const ChallengeDisc * c = (const ChallengeDisc *)(base + l[i].items);
					for (UINT j = 0; j < l[i].count; j++) {
						memcpy(&steps[j], &c[j], offsetof(ChallengeStep, unused_0x0C) + sizeof(steps[j].unused_0x0C));
						steps[j].volumes = c[j].volumes.count > 0 ? (Volume *)At(base, c[j].volumes.offset) : NULL;
						steps[j].volumeCount = c[j].volumes.count;
						steps[j].failVolumes = c[j].failVolumes.count > 0 ? (Volume *)At(base, c[j].failVolumes.offset) : NULL;
						steps[j].failCount = c[j].failVolumes.count;
					}
					lists[i].steps = steps;
				}
			}
			items = lists;
		}
		Header(out->challengeRegionLists, out->challengeRegionListCount, d->challengeRegionLists, items);
	}
	Header(out->unused_0xBC, out->unused_0xC0, d->unused_0xBC, IfSet(base, d->unused_0xBC.offset));
	Header(out->exitNameRegions, out->exitNameRegionCount, d->exitNameRegions, IfSet(base, d->exitNameRegions.offset));
	Header(out->racePathLists, out->racePathListCount, d->racePathLists, d->racePathLists.offset > 0 ? BuildLists(a, base, d->racePathLists, false) : NULL);
	Header(out->cameraRegions, out->cameraRegionCount, d->cameraRegions, IfSet(base, d->cameraRegions.offset));

	// player paths: routes of graphs and targets, and the sections they block
	{
		void * items = NULL;
		if (d->playerPaths.count > 0) {
			Route * routes = TakeArray<Route>(a, d->playerPaths.count);
			const PlayerPathDisc * p = (const PlayerPathDisc *)(base + d->playerPaths.offset);
			for (UINT i = 0; i < d->playerPaths.count; i++) {
				routes[i].entries = NULL;
				routes[i].entryCount = p[i].parts.count;
				routes[i].sections = NULL;
				routes[i].sectionCount = p[i].sections.count;
				if (p[i].parts.count != 0) {
					RouteEntry * parts = TakeArray<RouteEntry>(a, p[i].parts.count);
					const PathPartDisc * q = (const PathPartDisc *)(base + p[i].parts.offset);
					for (UINT j = 0; j < p[i].parts.count; j++) {
						parts[j].type = (UINT)q[j].kind;
						parts[j].content = (void *)(size_t)q[j].data;   // other kinds keep the file's value
						switch (q[j].kind) {
						case 1: {
							const PathTargetDisc * t = (const PathTargetDisc *)At(base, q[j].data);
							RouteTarget * target = (RouteTarget *)Take(a, sizeof(RouteTarget));
							target->goalKind = t->goalKind;
							target->graphs = NULL;
							target->graphCount = t->graphs.count;
							if (t->graphs.count > 0) {
								PathGraph * graphs = TakeArray<PathGraph>(a, t->graphs.count);
								const PathGraphDisc * g = (const PathGraphDisc *)(base + t->graphs.offset);
								for (UINT k = 0; k < t->graphs.count; k++) {
									BuildPathGraph(a, base, &graphs[k], &g[k]);
								}
								target->graphs = graphs;
							}
							parts[j].content = target;
							break;
						}
						case 0: {
							PathGraph * graph = (PathGraph *)Take(a, sizeof(PathGraph));
							BuildPathGraph(a, base, graph, (const PathGraphDisc *)At(base, q[j].data));
							parts[j].content = graph;
							break;
						}
						}
					}
					routes[i].entries = parts;
				}
				if (p[i].sections.count > 0) {
					SectionSource * sections = TakeArray<SectionSource>(a, p[i].sections.count);
					const PathSectionDisc * s = (const PathSectionDisc *)(base + p[i].sections.offset);
					for (UINT j = 0; j < p[i].sections.count; j++) {
						sections[j].kind = s[j].kind;
						sections[j].data = At(base, s[j].data);
					}
					routes[i].sections = sections;
				}
			}
			items = routes;
		}
		Header(out->playerPaths, out->playerPathCount, d->playerPaths, items);
	}

	// recordings: offsets of player records, each followed by its input data
	{
		void * items = NULL;
		if (d->recordings.offset > 0) {
			PlayerStart ** table = TakeArray<PlayerStart *>(a, d->recordings.count);
			const UINT * offsets = (const UINT *)(base + d->recordings.offset);
			for (UINT i = 0; i < d->recordings.count; i++) {
				const PlayerRecordDisc * r = (const PlayerRecordDisc *)(base + offsets[i]);
				PlayerStart * m = (PlayerStart *)Take(a, sizeof(PlayerStart));
				m->state = r->state;
				m->startFlags = r->startFlags;
				m->startSpeed = r->startSpeed;
				m->startPosition = Vec(r->startPos);
				memcpy(m->startAngles, r->startAngles, sizeof(m->startAngles));
				m->movementState = r->movementState;
				m->recordOffset = r->recordOffset;
				m->inputRecord = (DWORD *)(base + offsets[i] + sizeof(PlayerRecordDisc));
				m->path = (Route *)(size_t)r->path;
				table[i] = m;
			}
			items = table;
		}
		Header(out->recordings, out->recordingCount, d->recordings, items);
	}
	Header(out->mapObjects, out->mapObjectCount, d->mapObjects, IfSet(base, d->mapObjects.offset));

	// death warps: the sections' offset is always set
	{
		void * items = NULL;
		if (d->deathWarps.offset > 0) {
			DeathWarpSource * warps = TakeArray<DeathWarpSource>(a, d->deathWarps.count);
			const DeathWarpDisc * w = (const DeathWarpDisc *)(base + d->deathWarps.offset);
			for (UINT i = 0; i < d->deathWarps.count; i++) {
				warps[i].id = w[i].id;
				warps[i].sections = (DeathWarpSection *)At(base, w[i].sections);
				warps[i].count = w[i].count;
				warps[i].unused_0x0C = w[i].unused_0x0C;
				warps[i].position = Vec(w[i].position);
				warps[i].section = w[i].section;
				warps[i].angles[0] = w[i].angles[0];
				warps[i].angles[1] = w[i].angles[1];
				warps[i].angles[2] = w[i].angles[2];
				warps[i].unused_0x2C = w[i].unused_0x2C;
			}
			items = warps;
		}
		Header(out->deathWarps, out->deathWarpCount, d->deathWarps, items);
	}
	Header(out->copSpawnCameras, out->copSpawnCameraCount, d->copSpawnCameras, IfSet(base, d->copSpawnCameras.offset));
	Header(out->flagLists, out->flagListCount, d->flagLists, d->flagLists.offset > 0 ? BuildLists(a, base, d->flagLists, true) : NULL);
	Header(out->mysteryTapes, out->mysteryTapeCount, d->mysteryTapes, IfSet(base, d->mysteryTapes.offset));
	Header(out->deathBalls, out->deathBallCount, d->deathBalls, IfSet(base, d->deathBalls.offset));
	// character previews: set only if the count isn't 0
	Header(out->characterPreviewLists, out->characterPreviewListCount, d->characterPreviewLists, d->characterPreviewLists.count > 0 ? BuildLists(a, base, d->characterPreviewLists, true) : NULL);
	if (d->characterPreviewLists.count > 0 && d->characterPreviewLists.offset == 0) {
		// an offset of 0 is the start of the file, and BuildLists read the lists from there
	}

	BuildCmds(a, base, out->immediateCmds, d->immediateCmds);
	BuildCmds(a, base, out->listenerCmds, d->listenerCmds);
	BuildCmds(a, base, out->nonblockingCmds, d->nonblockingCmds);
	BuildCmds(a, base, out->blockingCmds, d->blockingCmds);
	{
		void * items = NULL;
		if (d->missionExits.offset > 0) {
			MissionExit * exits = TakeArray<MissionExit>(a, d->missionExits.count);
			const ExitDisc * x = (const ExitDisc *)(base + d->missionExits.offset);
			for (UINT i = 0; i < d->missionExits.count; i++) {
				exits[i].opcode = x[i].opcode;
				BuildArgs(exits[i].args, x[i].opcode, x[i].args, base);
			}
			items = exits;
		}
		Header(out->missionExits, out->missionExitCount, d->missionExits, items);
	}
	return out;
}
