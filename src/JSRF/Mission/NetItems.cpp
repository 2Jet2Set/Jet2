/* Pickups, bombs and mines in online events. Each game simulates only its own and tells the server (host/netwire.h
Item):

- a pickup taken here disappears in the other games for the same time
- a mine laid here is laid in the other games too
- a bomb or mine that hits another player goes off at them in their own game, which decides the damage. Bots have
  no body, so bombs go off when close to one.

Also handles ITEM_ADMIN: pickups, bombs, mines, knock downs, powers and moves sent by an admin. */

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "CMission.hpp"
#include "../Actor/CProjectile.hpp"
#include "../Actor/ThrownPickup.hpp"
#include "../Player/PlayerEffects.hpp"
#include "../Event/Action.hpp"
#include "../Player/CPlayer.hpp"

enum { TAKEN = 1, BLAST, MINE, RAM = 6, ADMIN };   // netwire.h
enum { ADMIN_DROP = 0, ADMIN_BOMB = 8, ADMIN_MINE, ADMIN_SLAP, ADMIN_POWER, ADMIN_FILL, ADMIN_MOVE, DROP_MOST = 20, DROP_ROUND = 0x80 };
extern "C" int HostPlayerPlace(const float * at, int angleY);   // Player/CPlayer.cpp
void NetRaceMove(int stage, const float at[3]);   // NetRace.cpp
BOOL NetRaceWatching();
extern "C" void HostNetItemTaken(int list, int item);   // host/online.cpp, like the rest
extern "C" void HostNetItemAt(int kind, const float at[3], int ghost);
extern "C" int  HostNetItemNext(int * a, int * b, float at[3], int * mine);
extern void HostLog(const char * format, ...);
BOOL NetDoorsOnTrack();                                                // NetDoors.cpp
BOOL NetDoorsInWorld();
UINT CanHideFrames();                                                  // Player/CPlayer.cpp
int  NetGhostNear(const D3DVECTOR * at, float within, BOOL bots);      // Player/NetGhost.cpp

// How close another player must be to have taken a pickup: their reach plus how far they move while the packet
// travels
static const float TAKEN_WITHIN = 400.0f;

// Projectiles made here for another game. Their hits are not reported back.
static CProjectile * s_theirs[64];
static BOOL s_making;

static BOOL Theirs(const CProjectile * projectile) {
	for (CProjectile * one : s_theirs)
		if (one == projectile) return TRUE;
	return FALSE;
}

static BOOL Room() {
	for (CProjectile * one : s_theirs)
		if (one == NULL) return TRUE;
	return FALSE;
}

static void Keep(CProjectile * projectile) {
	for (CProjectile *& one : s_theirs)
		if (one == NULL) { one = projectile; return; }
}

// Our player took a pickup (PickupList::Exec1Default)
void NetItemTaken(PickupList * list, UINT item) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission == NULL || mission->pickupListsAllocated == NULL || !NetDoorsInWorld()) return;
	if (NetRaceWatching()) return;
	for (UINT i = 0; i < mission->layout->pickupLists.count; i++)
		if ((int)mission->pickupListsAllocated[i] > 0 && g_lpActMan->GetAction((eACTID)mission->pickupListsAllocated[i]) == list) {
			HostNetItemTaken((int)i, (int)item);
			HostLog("items: this player took pickup %u of list %u", item, i);
			return;
		}
}

// Our player laid a mine (ThrowProjectile)
void NetItemMine(const D3DVECTOR * at) {
	if (s_making || !NetDoorsOnTrack()) return;
	HostNetItemAt(MINE, &at->x, -1);
}

// Each tick of a projectile in flight. Ours go off near bots.
void NetItemFlies(CProjectile * projectile) {
	if (!NetDoorsOnTrack() || Theirs(projectile) || projectile->aliveFrames < 20) return;
	if (NetGhostNear(&projectile->position, 12.0f, TRUE) >= 0) projectile->state = 1;
}

// A projectile went off. If ours, report it with the player it hit.
void NetItemBlast(CProjectile * projectile) {
	if (!NetDoorsOnTrack() || Theirs(projectile)) return;
	int ghost = NetGhostNear(&projectile->prevPosition, 24.0f, FALSE);
	HostLog("items: this player's bomb went off at %s", ghost < 0 ? "nobody" : "another player");
	HostNetItemAt(BLAST, &projectile->prevPosition.x, ghost);
}

void NetItemGone(CProjectile * projectile) {
	for (CProjectile *& one : s_theirs)
		if (one == projectile) one = NULL;
}

#ifdef JET2_TESTS
#include "items.inc"
#else
static void Test(CPlayer *) {}
#endif

// Another game says its boost dash hit our player. CPlayer::FindPriorityContact returns that once, so the player
// reacts as to a boosting player in versus.
static BOOL s_rammed;
BOOL NetItemRammed(CPlayer * player) {
	if (!s_rammed || player != (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN)) return FALSE;
	s_rammed = FALSE;
	return TRUE;
}

// An admin command (netwire.h ADMIN_). mine: whether it targets our player.
static void Admin(CMission * mission, CPlayer * me, int what, int b, const float at[3], BOOL mine) {
	D3DVECTOR place = { at[0], at[1], at[2] }, none = { 0.0f, 0.0f, 0.0f };
	if (what < ADMIN_BOMB) {
		// thrown out in a circle like SpawnPickupPair's, and left until taken
		if (what != 0 && what != 1 && what != 2 && what != 5) return;
		int n = b & 0x7F;
		if (b & DROP_ROUND) place = me->position;
		static UINT turn;
		for (int i = 0; i < n && i < DROP_MOST; i++) {
			float angle = (float)(turn++ % 16) * 0.3926991f + (float)i * 6.2831853f / (float)n, out = 0.25f + 0.1f * (float)(i % 4);
			D3DVECTOR velocity = { sinf(angle) * out, 1.0f, cosf(angle) * out };
			D3DVECTOR from = { place.x + velocity.x * 10.0f, place.y + 10.0f, place.z + velocity.z * 10.0f };
			new CThrownPickup(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, &from, &velocity, (DWORD)what);
		}
		HostLog("items: an admin drops %d pickups of kind %d at %.0f %.0f %.0f", n, what, place.x, place.y, place.z);
		return;
	}
	switch (what) {
	case ADMIN_BOMB: {   // only the blast
		if (mine) place = me->position;
		s_making = TRUE;
		CProjectile * blast = new CFallingProjectile(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, &place, &none);
		s_making = FALSE;
		blast->state = 1;
		Keep(blast);
		HostLog("items: an admin's bomb goes off%s", mine ? " at this player" : "");
		break;
	}
	case ADMIN_MINE:
		s_making = TRUE;
		Keep(new CMine(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, &place, &none));
		s_making = FALSE;
		HostLog("items: an admin's mine is laid at %.0f %.0f %.0f", at[0], at[1], at[2]);
		break;
	case ADMIN_SLAP:
		if (!mine) break;
		s_rammed = TRUE;
		HostLog("items: an admin slapped this player");
		break;
	case ADMIN_POWER:   // like using the versus item (CPlayer::useItem)
		if (!mine) break;
		me->powerupTimer = 600;
		me->invincible = b == 0, me->invisible = b != 0;
		if (b == 0) {
			new CPickupEffect(me, eACTID_NOTINDEXED, eACTFLAG_NONE, 0x15, 0xB);
			me->PlayInvincibleEnable();
		} else me->PlayInvisibleEnable();
		HostLog("items: an admin made this player %s", b == 0 ? "invincible" : "invisible");
		break;
	case ADMIN_FILL:
		if (!mine) break;
		me->setQuantities(me->cansMax, -1, -1);
		me->stamina = me->staminaMax;
		me->PlayCanPickup();
		new CPickupEffect(me, eACTID_NOTINDEXED, eACTFLAG_NONE, 0x13, 0xB);
		HostLog("items: an admin filled this player's cans and health");
		break;
	case ADMIN_MOVE:
		if (!mine || me != (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN)) break;
		if (b != 0) NetRaceMove(b - 1, at);   // in another stage, so go there first
		else HostPlayerPlace(at, (int)me->angleY);
		HostLog("items: an admin moved this player to %.0f %.0f %.0f%s", at[0], at[1], at[2], b != 0 ? " of another stage" : "");
		break;
	}
}

// Applies what the others did, each tick
void NetItemsTick(CPlayer * me) {
	Test(me);
	int a, b, mine, kind;
	float at[3];
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	while ((kind = HostNetItemNext(&a, &b, at, &mine)) != 0) {
		if (kind == RAM) {
			if (mine == 1) {
				s_rammed = TRUE;
				HostLog("items: this player was rammed");
			}
			continue;
		}
		if (kind == ADMIN) {
			if (mission != NULL && NetDoorsInWorld()) Admin(mission, me, a, b, at, mine == 1);
			continue;
		}
		if (mission == NULL || !NetDoorsInWorld() || (kind != TAKEN && !NetDoorsOnTrack())) continue;
		D3DVECTOR place = { at[0], at[1], at[2] }, none = { 0.0f, 0.0f, 0.0f };
		switch (kind) {
		case TAKEN: {
			if (mission->pickupListsAllocated == NULL || (UINT)a >= mission->layout->pickupLists.count || (int)mission->pickupListsAllocated[a] <= 0) break;
			PickupList * list = (PickupList *)g_lpActMan->GetAction((eACTID)mission->pickupListsAllocated[a]);
			if (list == NULL || (UINT)b >= list->count || !list->allocatedPickups[b].visible) break;
			Pickup & pickup = list->allocatedPickups[b];
			float dx = pickup.position.x - at[0], dy = pickup.position.y - at[1], dz = pickup.position.z - at[2];
			if (dx * dx + dy * dy + dz * dz > TAKEN_WITHIN * TAKEN_WITHIN) {
				HostLog("items: ignored a pickup at %.0f %.0f %.0f taken from too far away", pickup.position.x, pickup.position.y, pickup.position.z);
				break;
			}
			pickup.visible = FALSE;
			// same times as PickupList::Exec1Default
			pickup.hideFrames = pickup.type == 5 ? 120 : pickup.type <= 1 ? CanHideFrames() : 7200;
			HostLog("items: another player took pickup %d of list %d", b, a);
			break;
		}
		case MINE:
			if (!Room()) break;
			s_making = TRUE;
			Keep(new CMine(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, &place, &none));
			HostLog("items: another player's mine was laid at %.0f %.0f %.0f", at[0], at[1], at[2]);
			s_making = FALSE;
			break;
		case BLAST: {
			if (mine == 1) place = me->position;
			// set off their mine if it is here, else just the blast
			CProjectile * close = NULL;
			for (CProjectile * one : s_theirs) {
				if (one == NULL) continue;
				float dx = one->position.x - at[0], dy = one->position.y - at[1], dz = one->position.z - at[2];
				if (dx * dx + dy * dy + dz * dz < 30.0f * 30.0f) close = one;
			}
			if (close != NULL && close->state != 0 && !mine) break;
			if (close != NULL && close->state == 0) {
				if (mine) close->position = close->prevPosition = place;
				close->state = 1;
				break;
			}
			if (!Room()) break;
			s_making = TRUE;
			CProjectile * blast = new CFallingProjectile(mission, eACTID_NOTINDEXED, eACTFLAG_NONE, &place, &none);
			s_making = FALSE;
			blast->state = 1;
			Keep(blast);
			HostLog("items: another player's bomb went off%s", mine ? " at this player" : "");
			break;
		}
		}
	}
}
