/* Port: gives host/snow.cpp the stage, the light, and everyone who walks or skates through the snow */
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <algorithm>
#include <vector>
#include "../Player/CPlayer.hpp"
#include "../Mission/CMission.hpp"
#include "../Mission/RacePathManager.hpp"
#include "CSysColiManager.hpp"
#include "../Core/TickRate.hpp"
#include "CStageRegions.hpp"
#include "../Actor/TrackCarGroup.hpp"
#include "Flood.hpp"

extern "C" int HostSnow(void);   // 0 off, 1 low (no trails), 2 high
extern "C" int HostSnowStage(uint64_t key, float water);   // returns 1 if it needs the triangles. No snow below water.
extern "C" void HostSnowTriangle(const float * corners);
extern "C" void HostSnowStageDone(void);
extern "C" void HostSnowTick(void);
extern "C" void HostSnowStep(int who, const float * at, float width, float hard);
extern "C" int HostSnowIn(int who);
extern "C" void HostSnowWalk(int who, const float * at);
extern "C" float HostSnowGround(float x, float z);
extern "C" void HostSnowLight(const float * direction, unsigned colour, unsigned ambient, float level);
extern "C" const float * HostSnowEye(void);
extern "C" unsigned HostSnowMap(void);   // changes when the ruts must be given again, 0 if there can be none
extern "C" void HostSnowRut(const float * a, const float * b, float width);

static DWORD StageId() {
	CMission * m = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	return m ? m->stageId : 0;
}

// The sewers, their track and the fortified residential zone have no sky
static bool Inside() {
	DWORD id = StageId();
	return id == 0x20001 || id == 0x20003 || id == 0x20004 || id == 0x50003;
}

static void Stage() {
	uint64_t key = 0;
	for (CollisionsEntry * e = g_collisionManager.collisionsEntries; e != NULL; e = e->next) {
		Collisions * all = e->header;
		if (all == NULL || all->groupCnt == 0) continue;
		UINT bounds[6];
		memcpy(bounds, &all->groups[0].bounds, sizeof bounds);
		key = key * 1099511628211ull + all->groupCnt;
		for (int i = 0; i < 6; i++) key = key * 1099511628211ull ^ bounds[i];
	}
	const bool flooded = Flooded();
	if (key == 0 || !HostSnowStage(key + flooded, flooded ? FLOOD_SURFACE : -1e9f) || Inside()) return;
	for (CollisionsEntry * e = g_collisionManager.collisionsEntries; e != NULL; e = e->next) {
		Collisions * all = e->header;
		if (all == NULL) continue;
		for (UINT g = 0; g < all->groupCnt; g++) for (UINT m = 0; m < all->groups[g].modelCnt; m++) {
			CollisionModel & model = all->groups[g].models[m];
			const float * vertices = (const float *)model.vertices, * t = &model.transform._11;   // four floats per vertex
			for (UINT k = 0; k < model.triangleCnt; k++) {
				float at[9];
				for (int c = 0; c < 3; c++) {
					const float * v = vertices + (model.triangles[k].vertexIndices >> 10 * c & 1023) * 4;
					for (int i = 0; i < 3; i++) at[c * 3 + i] = v[0] * t[i] + v[1] * t[4 + i] + v[2] * t[8 + i] + t[12 + i];
				}
				if (flooded && (std::max)({ at[1], at[4], at[7] }) < FLOOD_SURFACE) continue;
				HostSnowTriangle(at);
			}
		}
	}
	HostSnowStageDone();
}

static bool Near(const D3DVECTOR & at) {
	const float * eye = HostSnowEye();
	return fabsf(at.x - eye[0]) < 208 && fabsf(at.z - eye[2]) < 208;
}

// Someone in the crowd (CPeopleList::Exec1Default)
void SnowPerson(const void * who, const D3DVECTOR & at) {
	if (HostSnow() == 2 && Near(at)) HostSnowWalk((int)(intptr_t)who, &at.x);
}

// Cars and other moving things, found by their colliders
static void Bodies() {
	for (ColliderBoxQuery * q = g_collisionManager.colliderBoxQueries; q != NULL; q = q->next) {
		const ColliderBox & c = *q->collider;
		if (c.partCnt == 0 || c.parts[0].type != 4 || !Near(c.bounds.centre)) continue;
		D3DVECTOR corners[8];
		memcpy(corners, c.parts[0].corners, sizeof corners);
		std::sort(corners, corners + 8, [](const D3DVECTOR & a, const D3DVECTOR & b) { return a.y < b.y; });
		for (int i = 0; i < 4; i++) {
			float at[3] = { c.bounds.centre.x + (corners[i].x - c.bounds.centre.x) * 0.75f, 0, c.bounds.centre.z + (corners[i].z - c.bounds.centre.z) * 0.75f };
			at[1] = HostSnowGround(at[0], at[2]);
			if (fabsf(at[1] - corners[i].y) < 8) HostSnowStep((int)(intptr_t)q + i, at, 1.5f, 0);
		}
	}
	for (ColliderSphereQuery * q = g_collisionManager.colliderSphereQueries; q != NULL; q = q->next) {
		const ColliderSphere & c = *q->collider;
		if (c.partCnt == 0 || c.parts[0].type == 0 || c.bounds.radius < 5 || c.bounds.radius > 20 || !Near(c.bounds.centre)) continue;
		float at[3] = { c.bounds.centre.x, HostSnowGround(c.bounds.centre.x, c.bounds.centre.z), c.bounds.centre.z };
		if (fabsf(c.bounds.centre.y - at[1]) < 14) HostSnowWalk((int)(intptr_t)q, at);
	}
}

// The traffic's routes, with ruts where its wheels go
static void Routes() {
	static unsigned map;
	static std::vector<UINT> known;
	if (map != HostSnowMap()) map = HostSnowMap(), known.clear();
	if (!map) return;
	for (int id = eACTID_CARGROUP_MIN; id <= eACTID_CARGROUP_MAX; id++) {
		const CTrackCar * car = (CTrackCar *)g_lpActMan->GetAction((eACTID)id);
		if (car == NULL || car->boxTemplate == NULL) continue;
		const CCarGroup & g = *(CCarGroup *)car->m_lpParent;
		if (std::find(known.begin(), known.end(), g.spec.id) != known.end()) continue;
		known.push_back(g.spec.id);
		float side = 0;
		for (const D3DVECTOR & c : car->boxTemplate->corners) side = (std::max)(side, fabsf(c.x) * 0.75f);
		for (int lane = 0; lane < 2; lane++) for (UINT i = 1; g.tracks[lane] != NULL && i < g.tracks[lane]->entryCount; i++) {
			const D3DVECTOR & p = g.points[lane][i - 1].position, & q = g.points[lane][i].position, & nodes = g.spec.position;
			float x = q.x - p.x, z = q.z - p.z, length = sqrtf(x * x + z * z);
			if (length < 0.1f) continue;
			for (float s : { -side / length, side / length }) {
				float a[3] = { nodes.x + p.x - z * s, nodes.y + p.y, nodes.z + p.z + x * s }, b[3] = { nodes.x + q.x - z * s, nodes.y + q.y, nodes.z + q.z + x * s };
				HostSnowRut(a, b, 1.5f);
			}
		}
	}
}

// Runs after a tick's actions (CActMan::RunFrame)
void SnowTick() {
	const bool high = HostSnow() == 2;
	if (!HostSnow() || !g_lpActMan) return;
	HostSnowTick();
	if (g_tick60) Stage();
	const float * eye = HostSnowEye();
	D3DVECTOR at = { eye[0], eye[1], eye[2] };
	int region = g_stageRegions.visuals != NULL && (high || g_tick60) ? g_stageRegions.FindRegion(&at, -1) : -1;
	if (region >= 0) {
		const StageVisual & v = g_stageRegions.visuals->regions[region];
		HostSnowLight(&v.direction2.x, v.lightColour, v.ambient, StageId() == 0x20000 ? 0.82f : 1);   // Rokkaku-dai Heights' ground is darker than its light
	}
	static unsigned turn;
	if (high && g_tick60 && turn++ % 60 == 0) Routes();
	if (high) Bodies();
	for (int id = eACTID_PLAYER_MIN; id <= eACTID_PLAYER_MAX; id++) {
		CPlayer * p = (CPlayer *)g_lpActMan->GetAction((eACTID)id);
		if (p == NULL) continue;
		for (int foot = 0; foot < 2; foot++)   // skids, where the game makes smoke (PlayerEffects.cpp)
			HostSnowStep(id * 2 + foot, &p->attachPointsWorld[foot].x, 1.15f, p->braking || p->animationFlags & (0x208 << foot) ? 1.0f : 0.0f);
	}
}

// True if a player's foot is in the snow, where a skid sprays snow instead of smoke
bool SnowFoot(CPlayer * p, int foot) { return HostSnow() && HostSnowIn(p->m_ActID * 2 + foot); }
