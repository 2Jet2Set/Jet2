/* Port: gives host/snow.cpp the stage, the light, and everyone who walks or skates through the snow */
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <algorithm>
#include "../Player/CPlayer.hpp"
#include "../Mission/CMission.hpp"
#include "../Mission/RacePathManager.hpp"
#include "CSysColiManager.hpp"
#include "../Core/TickRate.hpp"
#include "CStageRegions.hpp"

extern "C" int HostSnow(void);   // 0 off, 1 low (no trails), 2 high
extern "C" int HostSnowStage(uint64_t key);   // returns 1 if it needs the triangles
extern "C" void HostSnowTriangle(const float * corners);
extern "C" void HostSnowStageDone(void);
extern "C" void HostSnowTick(void);
extern "C" void HostSnowStep(int who, const float * at, float width, float hard);
extern "C" int HostSnowIn(int who);
extern "C" void HostSnowWalk(int who, const float * at);
extern "C" float HostSnowGround(float x, float z);
extern "C" void HostSnowLight(const float * direction, unsigned colour, unsigned ambient);
extern "C" const float * HostSnowEye(void);

// The sewers, their track and the fortified residential zone have no sky
static bool Inside() {
	CMission * m = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	DWORD id = m ? m->stageId : 0;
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
	if (key == 0 || !HostSnowStage(key) || Inside()) return;
	for (CollisionsEntry * e = g_collisionManager.collisionsEntries; e != NULL; e = e->next) {
		Collisions * all = e->header;
		if (all == NULL) continue;
		for (UINT g = 0; g < all->groupCnt; g++) for (UINT m = 0; m < all->groups[g].modelCnt; m++) {
			CollisionModel & model = all->groups[g].models[m];
			const float * vertices = (const float *)model.vertices, * t = model.transform;   // four floats per vertex
			for (UINT k = 0; k < model.triangleCnt; k++) {
				float at[9];
				for (int c = 0; c < 3; c++) {
					const float * v = vertices + (model.triangles[k].vertexIndices >> 10 * c & 1023) * 4;
					for (int i = 0; i < 3; i++) at[c * 3 + i] = v[0] * t[i] + v[1] * t[4 + i] + v[2] * t[8 + i] + t[12 + i];
				}
				HostSnowTriangle(at);
			}
		}
	}
	HostSnowStageDone();
}

static bool Near(const D3DVECTOR & at) {
	const float * eye = HostSnowEye();
	return fabsf(at.x - eye[0]) < 160 && fabsf(at.z - eye[2]) < 160;
}

// Someone in the crowd (CEffectList::Exec1Default)
void SnowPerson(const void * who, const D3DVECTOR & at) {
	if (HostSnow() == 2 && Near(at)) HostSnowWalk((int)(intptr_t)who, &at.x);
}

// Cars and other moving things, found by their colliders
static void Bodies() {
	for (ColliderBoxQuery * q = g_collisionManager.colliderBoxQueries; q != NULL; q = q->next) {
		const ColliderBox & c = *q->collider;
		if (c.partCnt == 0 || c.parts[0].type != 4 || !Near(c.centre)) continue;
		D3DVECTOR corners[8];
		memcpy(corners, c.parts[0].corners, sizeof corners);
		std::sort(corners, corners + 8, [](const D3DVECTOR & a, const D3DVECTOR & b) { return a.y < b.y; });
		for (int i = 0; i < 4; i++) {
			float at[3] = { c.centre.x + (corners[i].x - c.centre.x) * 0.75f, 0, c.centre.z + (corners[i].z - c.centre.z) * 0.75f };
			at[1] = HostSnowGround(at[0], at[2]);
			if (fabsf(at[1] - corners[i].y) < 8) HostSnowStep((int)(intptr_t)q + i, at, 1.5f, 0);
		}
	}
	for (ColliderSphereQuery * q = g_collisionManager.colliderSphereQueries; q != NULL; q = q->next) {
		const ColliderSphere & c = *q->collider;
		if (c.partCnt == 0 || c.parts[0].type == 0 || c.radius < 5 || c.radius > 20 || !Near(c.centre)) continue;
		float at[3] = { c.centre.x, HostSnowGround(c.centre.x, c.centre.z), c.centre.z };
		if (fabsf(c.centre.y - at[1]) < 14) HostSnowWalk((int)(intptr_t)q, at);
	}
}

// Runs after a tick's actions (CActMan::IdleSub)
void SnowTick() {
	const bool high = HostSnow() == 2;
	if (!HostSnow() || !g_lpActMan) return;
	HostSnowTick();
	if (g_tick60) Stage();
	const float * eye = HostSnowEye();
	D3DVECTOR at = { eye[0], eye[1], eye[2] };
	int region = g_stageRegions.visuals != NULL && (high || g_tick60) ? g_stageRegions.FindRegion(&at, -1) : -1;
	if (region >= 0) {
		const StageVisual & v = ((StageVisual *)g_stageRegions.visuals->regions.p)[region];
		HostSnowLight(&v.direction2.x, v.lightColour, v.ambient);
	}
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
