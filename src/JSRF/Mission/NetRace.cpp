/* Online events (host/netwire.h). Players who join are taken to the event's stage, and back to where they were when
it ends.

- Race: everyone is held on the line until the countdown ends. The game counts the laps itself on the track's path,
  which NetDoors.cpp keeps (CPlayer::racePathMember).
- Tagger's Tag (/tag): played in the stage its starter is in. Nobody is held, and the tags are on the others' backs
  (Player/NetGhost.cpp). */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "CMission.hpp"
#include "CMissionOverlay.hpp"
#include "RacePathManager.hpp"
#include "../Event/Action.hpp"
#include "../Event/CEventCamera.hpp"
#include "../Hud/CTextBox.hpp"
#include "../Player/CPlayer.hpp"
#include "../Input/PadHost.hpp"
#include "../Stage/CSysTagManager.hpp"

enum { NONE, GATHER, TRAVEL, COUNT, PLAY, RESULTS };   // netwire.h's EventPhase
extern "C" int  HostNetState(void);   // host/online.cpp, like the rest
extern "C" int  HostNetEvent(int * mission, float * left, int * racers, int * me);
extern "C" int  HostNetEventGrid(void);
extern "C" int  HostNetEventKind(void);        // 0 a race, 1 a Tagger's Tag
extern "C" int  HostNetTagMine(int * outs, int * left, int * out);
extern "C" int  HostNetTagRacer(int index, int * left, int * out);
extern "C" int  HostNetGraffitiId(void);
int  NetGhostNear(const D3DVECTOR * at, float within, BOOL bots);   // Player/NetGhost.cpp
void NetHudBar(float x, float y, float width, float height, float part, DWORD colour);   // Hud/GangWar.cpp
extern "C" int  HostNetEventBet(int * stake, int * bets, int * mine);
extern "C" int  HostNetEventLaps(void);
extern "C" int  HostNetTrack(int mission);
extern "C" void HostNetEventTitle(char * text, int size);
extern "C" int  HostNetEventRacer(int index, char * name, int size, int * lap, unsigned * time);
extern "C" void HostNetEventJoin(void);
extern "C" void HostNetEventLate(void);
extern "C" int  HostNetJoinable(void);
extern "C" int  HostNetEventId(void);
extern "C" int  HostNetClimbed(int index);
extern "C" int  HostNetSpectating(void);
extern "C" int  HostNetCup(float * left, int * heats, int * watching);   // the tournament: 0 none, 1 between rounds, 2 heats on, 3 over
extern "C" int  HostNetCupMine(void);
extern "C" void HostNetCupTurn(void);
extern "C" int  HostNetCupHeat(int heat, int * round, int * over, int * watched, const char ** track);
extern "C" int  HostNetCupRacer(int heat, int racer, char * name, int size, int * place, int * through);
extern "C" int  HostNetEventHandicap(int index, int * quarters);
extern "C" int  HostTouchShown(void);          // host/pads.cpp
extern "C" void HostNetEventRun(int lap, int section, unsigned time);
extern "C" int  HostNetEventClock(double * since);
extern "C" int  HostNetEventRank(int lap, int section, float gate);
extern "C" void HostNetEventLeave(void);
extern "C" int  HostInStory(void);             // host/start.cpp
double HostGameSeconds();                      // host/device.cpp
extern "C" int  HostPlayerPlace(const float * at, int angleY);   // Player/Pickups.cpp
float HudWindowDx(int side);   // Hud/HudEdge.hpp: from the 4:3 picture's edge to the window's on that side
float HudDx(int side);         // Hud/HudEdge.hpp: how far the HUD gauges on that side are moved out
float HudDy(int end);
extern void HostLog(const char * format, ...);
float TextStringWidth(float scaleFactor, char * text);

// where this player was, and where they went
static struct { BOOL away, placing, nearest; UINT mission; float at[3]; int angle; int to; BOOL there; } s_back;

// Tagger's Tag: how many this player put out and when, what their back had left, when it was last sprayed, when they
// last said so, and whether they're out
static struct { int outs, left, out; double outAt, hitAt, voiceAt; } s_tag;
static unsigned s_time;    // race time in ms, once finished

static BOOL s_quit;        // died in the current event, so out of it
static BOOL s_climbs;      // on the tower's start line or on the way up
static double s_climbAt = -10.0;   // when this player was last in the stage of a climb
static BOOL s_apart;       // no collisions between players (NetRaceApart)
static double s_apartAt;

// Resets a player who joins an event: full health, no item or power, an unsprayed back (gStamina). cans -1 keeps
// their cans.
static void Fresh(CPlayer * me, int cans) {
	if (me->dead) return;
	if ((cans >= 0 && me->cans != cans) || me->stamina != me->staminaMax || me->heldItem != ITEM_NONE) me->SetCansStaminaItem(cans, 100, 0);
	if (me->powerupTimer > 0) me->powerupTimer = 0, me->invincible = me->invisible = FALSE;
	CSysTagManagerChild * tag = me->hasBackTag ? g_lpTagManager.FindTag(me->backTagId) : NULL;
	if (tag != NULL && tag->stamina != tag->maxStamina) {
		if (tag->stamina <= 0.0f) tag->frontTagState = (DWORD)-1, tag->rivalOwners = (DWORD)-1;
		tag->stamina = tag->maxStamina;
		me->gStamina = tag->stamina;
		me->gStaminaFalling = 1;
	}
}

// Seconds since the event started, the same on every machine (HostNetEventClock). Negative before the start, -1000
// while unknown.
static double Since() {
	double since;
	return HostNetEventClock(&since) ? since : -1000.0;
}

// Whether this player is in a race that hasn't started. Asked as the pad is read, because the mission doesn't tick
// while the pause screen opens and closes.
BOOL NetRaceHeld() {
	int track, racers, mine;
	float left;
	if ((!s_back.away && !s_climbs) || s_quit || HostNetState() != 3 || HostNetEventKind() != 0) return FALSE;
	int phase = HostNetEvent(&track, &left, &racers, &mine);
	return mine >= 0 && (phase == TRAVEL || phase == COUNT || (phase == PLAY && Since() < 0.0));
}
// The start line has four places, so any more racers overlap. Players don't collide on the line or for the first five
// seconds (CPlayer::SetupSphereQuery, NetGhostMeet).
BOOL NetRaceApart() { return NetRaceHeld() || (s_apart && HostNetState() == 3 && HostGameSeconds() - s_apartAt < 0.5); }

// Moves the player to the start position nearest to from, after a death
static void NearestStart(const float from[3]) {
	CMission * running = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (running == NULL || running->bin == NULL) return;
	const Coordinates * places = (const Coordinates *)running->bin->coordinates.offset.p, * best = NULL;
	float least = 0.0f;
	for (UINT i = 0; i < running->bin->coordinates.count; i++) {
		if (places[i].type == COORDTYPE_DEST) continue;   // only a destination
		// A skate-in begins outside the stage, so use its end
		const D3DVECTOR & at = places[i].type == COORDTYPE_STARTDEST ? places[i].endPos : places[i].startPos;
		float dx = at.x - from[0], dy = at.y - from[1], dz = at.z - from[2], d = dx * dx + dy * dy + dz * dz;
		if (best == NULL || d < least) best = places + i, least = d;
	}
	if (best == NULL) return;
	const D3DVECTOR & at = best->type == COORDTYPE_STARTDEST ? best->endPos : best->startPos;
	float to[3] = { at.x, at.y + 0.5f, at.z };
	HostPlayerPlace(to, best->startAngles[1]);
	HostLog("respawning at the start nearest %.0f %.0f %.0f: %.0f %.0f %.0f", from[0], from[1], from[2], at.x, at.y, at.z);
}

// An admin's move of this player (NetItems.cpp), maybe to another stage
static struct { BOOL on; int stage; float at[3]; } s_moved;
void NetRaceMove(int stage, const float at[3]) {
	s_moved.on = TRUE;
	s_moved.stage = stage;
	memcpy(s_moved.at, at, sizeof s_moved.at);
}

// Which mission to go to after the player's own /go (host/online.cpp) or an admin's move, or -1
extern "C" int HostNetTeleport(void);
int NetRaceTeleport(UINT mission, int * place) {
	int to = HostNetTeleport();
	BOOL moved = s_moved.on;
	s_moved.on = FALSE;
	CPlayer * me = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	*place = 0;
	if (!moved || me == NULL) return to;
	UINT here = mission == 94 || mission == 95 || mission == 97 ? 0 : mission;   // all Garage missions are one place
	if ((UINT)s_moved.stage == here) {
		HostPlayerPlace(s_moved.at, me->angles[1]);
		return -1;
	}
	if (s_back.away) return -1;
	s_back.placing = TRUE;
	s_back.nearest = FALSE;
	s_back.mission = (UINT)s_moved.stage;
	memcpy(s_back.at, s_moved.at, sizeof s_back.at);
	s_back.angle = me->angles[1];
	return s_moved.stage;
}

// Spectating (/spectate, HostNetSpectating in host/online.cpp). The player is held where they came in, not drawn and
// not sent. The camera follows one of the event's players (WatchCamera in Event/PlayerCameraModes.cpp), and a click
// or A picks the next.
extern "C" int HostNetSpectating(void);
extern "C" int HostNetWatch(int next);
extern "C" int HostMouseClicked(void);   // host/input.cpp
extern "C" int HostFreeCam(void);
extern "C" int HostNetGhostName(int index, char * text, int size);
BOOL NetGhostPlace(int index, D3DVECTOR * at, int * angleY);   // Player/NetGhost.cpp
static BOOL s_watching;
static double s_watchAt;
BOOL NetRaceWatching() { return s_watching && HostNetState() == 3 && HostGameSeconds() - s_watchAt < 0.5; }
BOOL NetRaceWatchView(D3DVECTOR * at, int * angleY) { return NetRaceWatching() && NetGhostPlace(HostNetWatch(0), at, angleY); }

static CPlayerInput * Input() { return (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN); }

// Once the first racer is in, the others have a minute. Shown by the game's mission countdown (CMissionClock kind 2,
// made by the overlay), which counts frames and turns red for the last thirty seconds.
static void LastMinute(BOOL on, float left) {
	static BOOL shown;
	static double end;
	CMission * running = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	CMissionOverlay * overlay = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONOVERLAY);
	if (!on && !shown) return;
	if (running == NULL || overlay == NULL) { if (!on) shown = FALSE; return; }
	if (on) {
		// Keep the earliest end received, or late packets make the clock jump
		double now = HostGameSeconds();
		if (!shown || now + left < end) end = now + left;
		running->m_dwOnscreenTimerFrames = end > now ? (DWORD)((end - now) * 60.0) : 0;
		overlay->SetObjects(0x80000000, 0, 1);   // does nothing if it exists
	} else {
		running->m_dwOnscreenTimerFrames = 0;
		overlay->SetObjects(0x80000000, 0, 0);
	}
	shown = on;
}

enum { TOWER = 65 };
static const float FOOT = -42.0f, TOP = 470.0f;   // netwire.h's TOWER_FOOT, TOWER_TOP

#ifdef JET2_TESTS
#include "race.inc"
#else
static void TestRun(CPlayer *) {}
static void TestRacer(CMission *, CPlayerInput *, CPlayer *) {}
static BOOL TestLine(CPlayer *, int) { return FALSE; }
static void TestClimb(CPlayer *) {}
static void TestJoin(int, int) {}
#endif

// Each tick of a Tagger's Tag in its stage. Nobody is held, and everyone starts with no cans. Being sprayed plays the
// game's hit voice but does no damage.
static BOOL s_tagHere;   // in the stage of their Tagger's Tag
static void TagTick(CPlayer * me, int phase, float left, UINT mission, int at, int index, int racers) {
	int outs = 0, mine = 1000, out = 0;
	HostNetTagMine(&outs, &mine, &out);
	double now = HostGameSeconds();
	(void)left;
	// The parks' doorways lead nowhere in a Tag
	static double fell;
	if (me->position.y < -300.0f && now - fell > 1.0 && (mission == 79 || mission == 93 || mission == 96)) fell = now, NearestStart(&me->position.x);
	if (phase <= COUNT) {
		s_tag.outs = s_tag.out = 0;
		s_tag.left = 1000;
		s_tag.outAt = s_tag.hitAt = s_tag.voiceAt = 0.0;
		Fresh(me, 0);   // start with no cans
		// Bring back every can taken before the start. They would stay gone for two minutes.
		CMission * running = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		for (UINT i = 0; running != NULL && running->pickupListsAllocated != NULL && i < running->bin->pickupLists.count; i++) {
			CPickupList * list = (int)running->pickupListsAllocated[i] > 0 ? (CPickupList *)g_lpActMan->GetAction((eACTID)running->pickupListsAllocated[i]) : NULL;
			for (UINT n = 0; list != NULL && n < list->count; n++)
				if (!list->allocatedPickups[n].visible && list->allocatedPickups[n].hideFrames > 60) list->allocatedPickups[n].hideFrames = 60;
		}
		// Everyone comes in at the same door, so move each player onto a ring as they arrive, and anyone still inside
		// another when the countdown begins
		static BOOL spread;
		BOOL arrived = !s_tagHere && s_back.away;
		s_tagHere = TRUE;
		if (phase < COUNT) spread = FALSE;
		if (arrived || (phase == COUNT && !spread)) {
			if (phase == COUNT) spread = TRUE;
			if (arrived && TestLine(me, index)) {
			} else if (arrived || NetGhostNear(&me->position, 6.0f, FALSE) >= 0) {
				int turn = index * 65536 / (racers > 2 ? racers : 2);
				float radius = 5.0f + 1.5f * (float)racers, angle = (float)turn * 3.14159265f / 32768.0f;
				float to[3] = { me->position.x + sinf(angle) * radius, me->position.y + 2.0f, me->position.z + cosf(angle) * radius };
				HostPlayerPlace(to, turn);
				HostLog("tag: moved this player %0.f away from the others", radius);
			}
		}
		return;
	}
	if (phase != PLAY && phase != RESULTS) return;   // the last one out hears it with the results
	if (outs > s_tag.outs) s_tag.outAt = now;
	if (mine < s_tag.left) {   // play the voice as each spray begins
		if (now - s_tag.hitAt > 1.0 && !out) me->PlayReactionVoice1();
		s_tag.hitAt = now;
	}
	// Show on this player's own back what the others see on it
	CSysTagManagerChild * back = me->hasBackTag ? g_lpTagManager.FindTag(me->backTagId) : NULL;
	if (back != NULL && back->maxStamina > 0.0f) {
		float theirs = (float)mine * back->maxStamina / 1000.0f;
		if (back->stamina > theirs) back->stamina = theirs, me->gStamina = theirs;
	}
	if (out) {
		// Out, like in versus: down until the game is over, then back into the stage
		CPlayerInput * input = Input();
		if (!s_tag.out) HostLog("tag: this player is out");
		if (input != NULL && me->movementState != MOVESTATE_DEAD) input->state = 11;
		if (!s_back.away) {
			s_back.mission = mission;
			s_back.at[0] = me->position.x, s_back.at[1] = me->position.y, s_back.at[2] = me->position.z;
			s_back.angle = me->angles[1];
			s_back.away = TRUE;
			s_back.placing = s_back.nearest = FALSE;
			s_back.to = at;
			s_back.there = TRUE;
		}
	}
	s_tag.outs = outs, s_tag.left = mine, s_tag.out = out;
}

// A tournament's final, in the Rokkaku Expo Stadium site: the first on the tower's top deck wins. Whoever watches is
// taken there once and skates around as they like, and nobody goes back after it. Returns the mission to go to, or -1.
static int Climb(UINT mission, CPlayer * me, CPlayerInput * input, int phase, int mine, int * place) {
	static int of, step;   // step: 1 on the way there, 2 there
	if (HostNetEventId() != of) of = HostNetEventId(), step = 0;
	BOOL racing = mine >= 0 && !s_quit, here = mission == TOWER;
	s_climbs = racing && here;
	if (here) s_climbAt = s_apartAt = HostGameSeconds(), s_apart = TRUE;
	if (phase >= RESULTS || (!racing && !HostNetSpectating())) return -1;
	if (step < 2 && !here) {
		step = 1;
		s_back.away = s_back.placing = FALSE;
		*place = 0;
		HostLog("climb: to mission %d", TOWER);
		return TOWER;
	}
	if (step < 2) {
		int n = racing ? mine : HostNetGraffitiId() % 40;
		// between the three poles that go up, so everyone picks one
		float line[3] = { n & 1 ? 380.0f : 370.0f, FOOT + 2.0f, n & 2 ? -415.0f : -425.0f }, crowd[3] = { 700.0f + 14.0f * (float)(n % 8), FOOT + 2.0f, -340.0f + 14.0f * (float)(n / 8) };
		if (racing || step == 1) HostPlayerPlace(racing ? line : crowd, racing ? 16384 : 49152);
		step = 2;
	}
	if (!racing) return -1;
	double since = Since();
	if (phase <= COUNT || since < 0.0) {
		s_time = 0;
		HostNetEventRun(0, 0, 0);
		Fresh(me, 0);
		return -1;
	}
	TestClimb(me);
	float up = me->position.y - FOOT;
	if (s_time == 0 && me->position.y > TOP) {
		s_time = (unsigned)(since * 1000.0) + 1;
		HostLog("climb: at the top after %.3f s", since);
	}
	HostNetEventRun(s_time != 0, up > 0.0f ? (int)up : 0, s_time);
	return -1;
}

// Each tick in a stage of the online world (NetDoorsExit). Returns the mission to go to, or -1.
void NetItemsTick(CPlayer * me);   // NetItems.cpp
int NetRaceGoes(UINT mission, CPlayer * me, int * place) {
	NetItemsTick(me);
	int track, racers, mine;
	float left;
	int phase = HostNetEvent(&track, &left, &racers, &mine);
	CPlayerInput * input = Input();
	{
		char first[40];
		int lap = 0;
		unsigned time = 0;
		BOOL in = phase == PLAY && mine >= 0 && (int)mission == track && HostNetEventKind() == 0 && HostNetEventRacer(0, first, sizeof first, &lap, &time) && time != 0;
		LastMinute(in, left);
	}
	static BOOL held;
	BOOL down = input != NULL && (g_inputs[0].heldButtonMask & 0x2000) != 0;
	if (down && !held && HostNetJoinable()) HostNetEventJoin();
	static BOOL heldLate;
	BOOL late = input != NULL && (g_inputs[0].heldButtonMask & 0x8000) != 0;
	if (late && !heldLate) phase == GATHER ? HostNetEventLate() : HostNetCupTurn();
	heldLate = late;
	TestJoin(phase, mine);
	held = down;

	if (s_back.placing && mission == s_back.mission) {
		s_back.placing = FALSE;
		if (s_back.nearest) NearestStart(s_back.at);
		else HostPlayerPlace(s_back.at, s_back.angle);
		s_back.nearest = FALSE;
	}
	// Joining an event restores health, items and the back
	{
		static BOOL was;
		BOOL in = phase != NONE && mine >= 0;
		if (in && !was) Fresh(me, -1);
		was = in;
	}
	if (mine < 0 || phase == NONE) s_quit = FALSE;
	// There is no game over online (CMission::startBlockingCall). A player with no health lies there for a moment and
	// comes back at the nearest start. In an event they are out of it, and from a race's track they go back to where
	// they came from.
	{
		static double since, went;
		double now = HostGameSeconds();
		if (!me->dead) since = 0.0;
		else if (since == 0.0) since = now;
		if (since != 0.0 && now - went > 5.0 && ((me->movementState == MOVESTATE_DEAD && now - since > 2.5) || now - since > 6.0)) {
			UINT to = mission;
			float at[3] = { me->position.x, me->position.y, me->position.z };
			if (mine >= 0 && phase >= TRAVEL && !s_quit) {
				s_quit = TRUE;
				HostNetEventLeave();
				HostLog("this player died and is out of the event");
			}
			if (s_back.away && HostNetTrack((int)mission)) to = s_back.mission, memcpy(at, s_back.at, sizeof at);
			s_back.away = FALSE;
			s_back.placing = s_back.nearest = TRUE;
			s_back.mission = to;
			memcpy(s_back.at, at, sizeof at);
			s_back.angle = me->angles[1];
			me->SetCansStaminaItem(-1, 100, -1);   // also the health the next stage's player starts with
			since = 0.0, went = now;
			s_apart = FALSE;
			*place = 0;
			HostLog("this player has no health left: reloading mission %u", to);
			return (int)to;
		}
	}
	// Don't enter a stage inside another player. In the first seconds, before skating off, move to the nearest free
	// place on a ring. Each player searches from a different side, so two who arrive together part. Tracks have a
	// start line instead.
	{
		static UINT in = (UINT)-1;
		static double since;
		static D3DVECTOR from;
		static int moves;
		if (mission != in) in = mission, since = HostGameSeconds(), from = me->position, moves = 0;
		float dx = me->position.x - from.x, dz = me->position.z - from.z;
		if (!HostNetTrack((int)mission) && moves < 3 && HostGameSeconds() - since < 3.0 && dx * dx + dz * dz < 36.0f &&
		    NetGhostNear(&me->position, 6.0f, FALSE) >= 0) {
			for (int n = 0; n < 24; n++) {
				int turn = ((HostNetGraffitiId() * 3 + n) % 8) * 8192;
				float radius = 9.0f + 7.0f * (float)(n / 8), angle = (float)turn * 3.14159265f / 32768.0f;
				D3DVECTOR to = { from.x + sinf(angle) * radius, from.y + 2.0f, from.z + cosf(angle) * radius };
				if (NetGhostNear(&to, 6.0f, FALSE) >= 0) continue;
				HostPlayerPlace(&to.x, me->angles[1]);
				from = to;
				moves++;
				HostLog("spawned inside another player, moved %.0f aside", radius);
				break;
			}
		}
	}
	s_climbs = FALSE;
	if (phase >= TRAVEL && HostNetEventKind() == 0 && track == TOWER) return Climb(mission, me, input, phase, mine, place);
	{
		BOOL watch = HostNetSpectating() && mine < 0;
		int here = mission == 94 || mission == 95 || mission == 97 ? 0 : (int)mission;   // all Garage missions are one place
		double now = HostGameSeconds();
		if (watch && here != track) {
			if (!s_back.away) {
				s_back.mission = mission;
				s_back.at[0] = me->position.x, s_back.at[1] = me->position.y, s_back.at[2] = me->position.z;
				s_back.angle = me->angles[1];
			}
			s_back.away = TRUE;
			s_back.placing = s_back.nearest = FALSE;
			s_back.to = track;
			s_back.there = FALSE;
			*place = 0;
			HostLog("spectate: to mission %d", track);
			return track;
		}
		if (watch) {
			if (!s_watching) HostLog("spectating the event");
			s_watching = TRUE;
			s_watchAt = now;
			s_apart = TRUE, s_apartAt = now;   // no collisions
			if (input != NULL) input->SkipInput();   // held, ignores the pad
			static double clicked;
			BOOL click = HostMouseClicked() || (g_inputs[0].pressedButtonMask & 4) != 0;
			if (click && !HostFreeCam() && now - clicked > 0.2) clicked = now, HostNetWatch(1);
			return -1;
		}
		if (s_watching) {   // over, or the player left: go back
			s_watching = FALSE;
			HostLog("spectate: over");
			if (s_back.away) {
				s_back.away = FALSE;
				s_back.placing = TRUE;
				s_back.nearest = FALSE;
				*place = 0;
				return (int)s_back.mission;
			}
		}
	}
	BOOL racing = mine >= 0 && phase >= TRAVEL && !s_quit;
	if (!racing) s_tagHere = FALSE;
	s_apart = racing && HostNetEventKind() == 0 && (int)mission == track && (phase <= COUNT || (phase == PLAY && Since() < 5.0));
	s_apartAt = HostGameSeconds();
	// The mission's first flag word picks the HUD and the markers (CMission::SetGameFlags). An event uses the versus
	// missions' word for its kind (City Rush 20xx, Tagger's Tag 28xx) plus the speed meter (0x2000000). A world stage
	// uses its own plus the lock-on markers (0x40000), for boosting at other players.
	{
		CMission * running = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		static UINT of = (UINT)-1, own;
		if (running != NULL && running->bin != NULL) {
			if (running->missionId != of) of = running->missionId, own = running->bin->missionFlags[0];
			BOOL here = (int)mission == track || (track == 0 && (mission == 94 || mission == 95 || mission == 97));
			BOOL playing = racing && phase >= COUNT && here;
			UINT want = !playing ? own | 0x40000 : (HostNetEventKind() == 1 ? 0x8D640200 : 0x8DE70600) | 0x2000000;
			// Cans normally take two minutes to come back. In a Tagger's Tag any number of players take the same
			// ones, so use fifteen seconds (CPickupList::Exec1Default).
			DWORD back = playing && HostNetEventKind() == 1 ? 15 : running->bin->pickupRespawnSeconds;
			if (g_lpActMan->GetGlobal((eGLOBAL)0x19F) != back) g_lpActMan->SetGlobal((eGLOBAL)0x19F, back);
			if (running->bin->missionFlags[0] != want) {
				running->bin->missionFlags[0] = want;
				if (g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1) != 0) running->SetGameFlags();
				HostLog("mode: the mission's flags are %08x", want);
			}
		}
	}
	BOOL tag = phase != NONE && HostNetEventKind() == 1;
	// all Garage missions are one place (Player/NetGhost.cpp)
	int at = (tag || (s_back.away && s_back.to == 0)) && (mission == 94 || mission == 95 || mission == 97) ? 0 : (int)mission;
	if (tag) {
		if (racing && phase <= COUNT && at != track) {
			if (!s_back.away) {
				s_back.mission = mission;
				s_back.at[0] = me->position.x, s_back.at[1] = me->position.y, s_back.at[2] = me->position.z;
				s_back.angle = me->angles[1];
			}
			s_back.away = TRUE;
			s_back.placing = s_back.nearest = FALSE;
			s_back.to = track;
			s_back.there = FALSE;
			*place = 0;
			HostLog("tag: to mission %d", track);
			return track;
		}
		if (racing && at == track) {
			TagTick(me, phase, left, mission, at, mine, racers);
			return -1;
		}
	}
	if (s_back.away && at == s_back.to) s_back.there = TRUE;
	// left the Tagger's Tag stage on their own
	if (s_back.away && s_back.there && !racing && !HostNetTrack((int)mission) && at != s_back.to) s_back.away = FALSE;
	if (tag && !(s_back.away && !racing)) return -1;
	if (!tag && ((int)mission != track || !s_back.away)) {
		if (racing && phase <= COUNT && (int)mission != track) {
			s_back.away = TRUE;
			s_back.placing = s_back.nearest = FALSE;
			s_back.mission = mission;
			s_back.to = track;
			s_back.there = FALSE;
			s_back.at[0] = me->position.x, s_back.at[1] = me->position.y, s_back.at[2] = me->position.z;
			s_back.angle = me->angles[1];
			*place = HostNetEventGrid();
			HostLog("race: to the track, place %d", *place);
			return track;
		}
		if (s_back.away && !racing && (HostNetTrack((int)mission) || at == s_back.to)) {
			// another event has already begun
		} else {
			return -1;
		}
	}
	if (!racing) {   // over, or out of it
		s_back.away = FALSE;
		s_back.placing = TRUE;
		s_back.nearest = FALSE;
		*place = 0;
		HostLog("race: back to mission %u", s_back.mission);
		return (int)s_back.mission;
	}
	// On the track: held on the line until the race starts (Since), then each tick reports the progress and the time
	// once finished, and gets the rank (HostNetEventRank)
	CSysRacePathManagerMember * path = me->racePathMember;
	double since = Since();
	if (phase <= COUNT || since < 0.0) {
		s_time = 0;
		HostNetEventRun(0, 0, 0);
		Fresh(me, 0);   // start with no cans
	} else if (phase == PLAY && s_time == 0 && path != NULL) {
		static int lap = -1;
		TestRacer((CMission *)g_lpActMan->GetAction(eACTID_MISSION), input, me);
		TestRun(me);
		if (path->lap != lap) HostLog("race: lap %d, section %d, %.3f s in", lap = path->lap, path->section, since);
		if (path->lap >= HostNetEventLaps()) s_time = (unsigned)(since * 1000.0) + 1;
		HostNetEventRun(path->lap, path->section, s_time);
	} else if (s_time != 0 && !me->dead && me->stamina < me->staminaMax) {
		me->SetCansStaminaItem(-1, 100, -1);   // nobody is knocked out of a race they have finished
	}
	if (phase >= COUNT && path != NULL) {   // for the versus HUD: place, lap and number of laps
		CMission * running = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (running != NULL) running->pauseOptions.lapCount = HostNetEventLaps();
		float gate = 0.0f;
		if (running != NULL && running->bin->racePathLists.count > 0) {
			RacePathSource * source = (RacePathSource *)running->bin->racePathLists.offset.p;
			if (source->count > 0) {
				const RaceSectionSource & g = source->sections[(UINT)path->section % source->count];
				float dx = (g.p0.x + g.p1.x + g.p2.x + g.p3.x) * 0.25f - me->position.x, dy = (g.p0.y + g.p1.y + g.p2.y + g.p3.y) * 0.25f - me->position.y;
				float dz = (g.p0.z + g.p1.z + g.p2.z + g.p3.z) * 0.25f - me->position.z;
				gate = sqrtf(dx * dx + dy * dy + dz * dz);
			}
		}
		me->rank = HostNetEventRank(path->lap, path->section, gate);
		me->lap = path->lap < HostNetEventLaps() ? (path->lap < 0 ? 0 : path->lap) : HostNetEventLaps() - 1;
	}
	return -1;
}

static void Centred(float y, float scale, DWORD colour, char * text) {
	float x = 320.0f - TextStringWidth(scale, text) * 0.5f;
	drawText(x + 1.5f, y + 1.5f, 1.1f, 0xC0000000, scale, scale, text);
	drawText(x, y, 1.1f, colour, scale, scale, text);
}

// Text at x from the window's left edge, with a shadow
static void At(float x, float y, float scale, DWORD colour, char * text) {
	x += HudWindowDx(-1);
	y += HudDy(-1);
	drawText(x + 1.0f, y + 1.0f, 1.1f, 0xC0000000, scale, scale, text);
	drawText(x, y, 1.1f, colour, scale, scale, text);
}

// A list row: before, the racer's name in their own colour (the row's if they have none), after
extern "C" unsigned HostNetEventRacerColour(int index);
static void Row(float x, float y, float scale, DWORD colour, int racer, char * before, char * name, char * after) {
	unsigned own = HostNetEventRacerColour(racer);
	At(x, y, scale, colour, before);
	x += TextStringWidth(scale, before);
	At(x, y, scale, own ? (colour & 0xFF000000) | own : colour, name);
	x += TextStringWidth(scale, name);
	At(x, y, scale, colour, after);
}

static void Clock(char * text, unsigned ms) { sprintf(text, "%u:%02u.%02u", ms / 60000, ms / 1000 % 60, ms / 10 % 100); }

// The tournament's bracket: a column for each round from one on, those not drawn yet with empty places. Who goes on is
// green, who doesn't grey, this player yellow. x, y: its top left, or centred on the picture for x below 0.
static void Bracket(float x, float y, float height, int from) {
	enum { ROUNDS = 8 };
	const float WIDTH = 148.0f;
	int over, watched, round = 0, count = 0, last = from, through = 0, sizes[ROUNDS][8] = { { 0 } }, heats[ROUNDS] = { 0 };
	const char * track;
	for (int n; (n = HostNetCupHeat(count, &round, &over, &watched, &track)) > 0; count++) {
		if (round >= ROUNDS || heats[round] >= 8) return;
		if (round > last) last = round;
		sizes[round][heats[round]++] = n;
	}
	int drawn = last;
	while (heats[last] > 1 && last + 1 < ROUNDS) {   // the rounds to come
		through = 0;
		for (int i = 0; i < heats[last]; i++) through += sizes[last][i] > 2 ? 2 : 1;
		last++;
		heats[last] = (through + 3) / 4;
		for (int i = 0; i < through; i++) sizes[last][i % heats[last]]++;
	}
	float most = 1.0f;
	for (int r = from; r <= last; r++) {
		float rows = 1.5f;
		for (int i = 0; i < heats[r]; i++) rows += (float)sizes[r][i] + 1.6f;
		if (rows > most) most = rows;
	}
	float step = height / most < 14.0f ? height / most : 14.0f, scale = step * 0.034f, width = WIDTH * (float)(last - from + 1);
	float edge = x < 0.0f ? 320.0f - width * 0.5f : x + HudWindowDx(-1), top = y + HudDy(-1);
	NetHudBar(edge - 8.0f, top - 6.0f, width + 8.0f, most * step + 6.0f, 0.0f, 0);
	x = edge - HudWindowDx(-1);   // At adds it
	char text[64], name[40];
	for (int r = from, first = 0; r <= last; r++) {
		float left = x + WIDTH * (float)(r - from), at = y;
		if (heats[r] == 1 && r == last) strcpy(text, "FINAL");
		else sprintf(text, "ROUND %d", r);
		At(left, at, scale, 0xFFFFE040, text);
		at += step * 1.5f;
		if (r == from) while (HostNetCupHeat(first, &round, &over, &watched, &track) > 0 && round < from) first++;
		for (int i = 0; i < heats[r]; i++, first += r <= drawn) {
			if (r <= drawn) {
				HostNetCupHeat(first, &round, &over, &watched, &track);
				sprintf(text, "%.24s", strncmp(track, "the ", 4) == 0 ? track + 4 : track);
			} else strcpy(text, "-");
			At(left, at, scale, watched ? 0xFFFFFFFF : 0xFF80C0FF, text);
			at += step;
			for (int n = 0; n < sizes[r][i]; n++, at += step) {
				if (r > drawn) { strcpy(text, "?"); At(left + 6.0f, at, scale, 0xFF909090, text); continue; }
				int place, on;
				BOOL me = HostNetCupRacer(first, n, name, sizeof name, &place, &on);
				if (place) sprintf(text, "%d  %s", place, name);
				else strcpy(text, name);
				At(left + 6.0f, at, scale, over && !on ? 0xFF909090 : me ? 0xFFFFE040 : on ? 0xFF60E070 : 0xFFFFFFFF, text);
			}
			at += step * 0.6f;
		}
	}
}

static double s_bracketAt = -10.0;
BOOL NetRaceBracket() { return HostGameSeconds() - s_bracketAt < 0.1; }   // no names over it

// Returns whether it has the screen
static BOOL CupHud() {
	float left = 0.0f;
	int heats = 0, watching = 0, round = 0, over, watched;
	const char * track;
	char text[160];
	static int was;
	static double since;
	int cup = HostNetCup(&left, &heats, &watching);
	if (cup != was) was = cup, since = HostGameSeconds();
	if (cup == 0) return FALSE;
	for (int i = 0; i < heats; i++) HostNetCupHeat(i, &round, &over, &watched, &track);
	if (cup == 2) {
		if (NetRaceWatching()) Bracket(24.0f, 70.0f, 290.0f, round);
		else if (!watching && HostGameSeconds() - since < 10.0) {
			strcpy(text, HostTouchShown() ? "The tournament is on: tap WATCH to watch" : "The tournament is on: press J or D-pad down to watch");
			if (HostNetJoinable() == 4) Centred(132.0f, 0.55f, 0xFFFFE040, text);
		}
		return FALSE;
	}
	if (!HostNetCupMine() && !watching) return FALSE;
	if (cup == 1) {
		int seconds = (int)left + 1;
		int now = 0;
		for (int i = 0, r; i < heats; i++) HostNetCupHeat(i, &r, &over, &watched, &track), now += r == round;
		if (now == 1) sprintf(text, "THE FINAL   0:%02d", seconds);
		else sprintf(text, "TOURNAMENT ROUND %d   0:%02d", round, seconds);
	} else {
		if (HostGameSeconds() - since > 25.0) return FALSE;
		strcpy(text, "TOURNAMENT RESULTS");
	}
	s_bracketAt = HostGameSeconds();
	Centred(50.0f, 0.75f, 0xFFFFE040, text);
	Bracket(-1.0f, 86.0f, 300.0f, 1);
	return TRUE;
}

void NetRaceHud() {
	static const DWORD WHITE = 0xFFFFFFFF, YELLOW = 0xFFFFE040;
	int track, racers, mine;
	float left;
	if (HostNetState() != 3 || !HostInStory()) return;
	int phase = HostNetEvent(&track, &left, &racers, &mine);
	if (Input() == NULL || g_lpActMan->GetAction((eACTID)0x1167) != NULL) return;   // not in play; the pause screen
	if (!(phase >= COUNT && mine >= 0) && CupHud()) return;
	if (phase >= COUNT && HostGameSeconds() - s_climbAt < 0.5) {   // the final: how far up everyone is
		char text[80], name[40], after[24];
		double run = Since();
		if (run < 0.0 && run > -100.0) {
			int seconds = (int)-run + 1;
			sprintf(text, seconds > 3 ? "GET READY" : "%d", seconds);
			Centred(150.0f, seconds > 3 ? 1.6f : 3.0f, YELLOW, text);
			strcpy(text, "First to the top of the tower wins");
			Centred(222.0f, 0.65f, WHITE, text);
		} else if (run >= 0.0 && run < 1.2) {
			strcpy(text, "GO!");
			Centred(150.0f, 3.0f, YELLOW, text);
		}
		strcpy(text, "THE FINAL");
		At(24.0f, 70.0f, 0.7f, YELLOW, text);
		for (int i = 0, lap; i < racers && i < 16; i++) {
			unsigned time = 0;
			if (!HostNetEventRacer(i, name, sizeof name, &lap, &time)) break;
			strcpy(after, "  ");
			if (time) Clock(after + 2, time);
			else sprintf(after, "  %d%%", HostNetClimbed(i));
			sprintf(text, "%d  ", i + 1);
			Row(24.0f, 94.0f + 17.0f * (float)i, 0.55f, i == mine ? YELLOW : WHITE, i, text, name, after);
		}
		return;
	}
	if (phase == NONE || (mine < 0 && phase != GATHER && !NetRaceWatching())) return;
	char text[160], clock[32], name[40];
	if (NetRaceWatching()) {   // spectating
		if (HostNetGhostName(HostNetWatch(0), name, sizeof name)) sprintf(text, "SPECTATING %s", name);
		else strcpy(text, "SPECTATING");
		Centred(392.0f, 0.7f, 0xFFFFE040, text);
		float rest;
		int heats, cup = 0;
		HostNetCup(&rest, &heats, &cup);
		if (cup) strcpy(text, HostTouchShown() ? "A: next player" : "Click or A: next player    K or D-pad right: next race    J or D-pad down: leave");
		else strcpy(text, "Click or A: next player    /spectate: leave");
		Centred(414.0f, 0.45f, 0xFFFFFFFF, text);
		if (phase == RESULTS && !cup) {
			strcpy(text, HostNetEventKind() == 1 ? "TAGGER'S TAG RESULTS" : "CITY RUSH RESULTS");
			At(24.0f, 70.0f, 0.7f, 0xFFFFE040, text);
			for (int i = 0; i < racers && i < 16; i++) {
				int lap = 0;
				unsigned time = 0;
				if (!HostNetEventRacer(i, name, sizeof name, &lap, &time)) break;
				if (time) Clock(clock, time);
				else clock[0] = 0;
				char after[40];
				sprintf(text, "%d  ", i + 1);
				sprintf(after, "  %s", clock);
				Row(24.0f, 94.0f + 17.0f * (float)i, 0.55f, 0xFFFFFFFF, i, text, name, after);
			}
		}
		return;
	}
	BOOL tag = HostNetEventKind() == 1, cup = HostNetEventKind() == 2;
	if (phase == GATHER) {
		int seconds = (int)left + 1;
		HostNetEventTitle(text, sizeof text);
		Centred(132.0f, 0.55f, WHITE, text);
		if (mine < 0) sprintf(text, HostTouchShown() ? "Tap JOIN to join   %d:%02d" : "Press J or D-pad down to join   %d:%02d", seconds / 60, seconds % 60);
		else sprintf(text, tag ? "You're in! %d player%s   %d:%02d" : "You're in! %d racer%s   %d:%02d", racers, racers == 1 ? "" : "s", seconds / 60, seconds % 60);
		Centred(150.0f, 0.65f, YELLOW, text);
		int stake = 0, bets = 0, in = 0;
		BOOL bet = HostNetEventBet(&stake, &bets, &in);
		int quarters = 4, late = mine < 0 || tag || cup ? -1 : HostNetEventHandicap(mine, &quarters);
		if (late == 0) strcpy(text, HostTouchShown() ? "Tap HCAP for a handicap: start late for a bigger prize" : "K or D-pad right for a handicap: start late for a bigger prize");
		else if (late > 0) sprintf(text, "You start %d seconds late. A top three prize is x%g", late, quarters * 0.25);
		if (late >= 0) Centred(bet ? 214.0f : 190.0f, 0.5f, late ? YELLOW : WHITE, text);
		// The bet, typed in the chat. The stake goes from green at $10 through yellow at $100 to red at $1000, and
		// swells and flashes for a second when raised.
		static int seen;
		static double raisedAt = -10.0;
		if (cup) return;
		if (!bet) {
			seen = 0;
			strcpy(text, "Type /bet AMOUNT to bet on yourself");
			Centred(172.0f, 0.5f, WHITE, text);
			return;
		}
		if (stake > seen) raisedAt = HostGameSeconds();
		seen = stake;
		float u = (log10f((float)(stake > 1 ? stake : 1)) - 1.0f) / 2.0f;
		u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
		static const float green[3] = { 64, 224, 96 }, yellow[3] = { 255, 224, 64 }, red[3] = { 255, 64, 64 };
		const float * from = u < 0.5f ? green : yellow, * to = u < 0.5f ? yellow : red;
		float f = u < 0.5f ? u * 2.0f : (u - 0.5f) * 2.0f;
		DWORD colour = 0xFF000000;
		for (int c = 0; c < 3; c++) colour |= (DWORD)(from[c] + (to[c] - from[c]) * f) << (16 - 8 * c);
		float since = (float)(HostGameSeconds() - raisedAt), scale = 0.9f;
		if (since >= 0.0f && since < 1.0f) {
			float k = 1.0f - since;
			scale *= 1.0f + 0.5f * k * k;
			if ((int)(since * 12.0f) % 2 == 0) colour = WHITE;
		}
		sprintf(text, "$$%d", stake);
		Centred(176.0f - 9.0f * scale, scale, colour, text);
		if (in) sprintf(text, "You're in the bet. The pot is $$%d. /bet MORE raises it", stake * bets);
		else sprintf(text, "The pot is $$%d. Type /bet to match it, /bet MORE to raise it", stake * bets);
		Centred(196.0f, 0.5f, WHITE, text);
		return;
	}
	if (phase == TRAVEL) {
		strcpy(text, "Waiting for the others...");
		Centred(110.0f, 0.65f, YELLOW, text);
		return;
	}
	// Count down to the start itself (Since), not to the packet that announces it, which arrives later
	double run = Since();
	if (phase == COUNT && run > -100.0) left = run < 0.0 ? (float)-run : 0.0f;
	if (phase == COUNT) {
		int seconds = (int)left + 1;
		BOOL wait = seconds > 3 && seconds > HostNetEventHandicap(mine, NULL);   // the others are off: count it all down
		sprintf(text, wait ? "GET READY" : "%d", seconds);
		Centred(150.0f, wait ? 1.6f : 3.0f, YELLOW, text);
		return;
	}
	unsigned done = s_time;
	if (phase == PLAY && run >= 0.0 && run < 1.2) {
		strcpy(text, "GO!");
		Centred(150.0f, 3.0f, YELLOW, text);
	}
	if (tag) {
		// How much of this player's back is left and whether they're out. The results list everyone, best first.
		int outs = 0, back = 1000, out = 0;
		HostNetTagMine(&outs, &back, &out);
		if (out) {
			strcpy(text, "TAGGED OUT!");
			Centred(190.0f, 1.6f, 0xFFFF5040, text);
		}
		float y = 70.0f;
		if (phase < RESULTS && !out) {
			// Above the health bar (the game's gauge 0 at 395, 42, 190.5 wide), which moves with the window's right
			// edge
			float part = (float)back / 1000.0f;
			float x = 395.0f + HudDx(1), up = HudDy(-1);
			strcpy(text, "YOUR TAG");
			drawText(x + 1.0f, up + 17.0f, 1.1f, 0xC0000000, 0.45f, 0.45f, text);
			drawText(x, up + 16.0f, 1.1f, WHITE, 0.45f, 0.45f, text);
			NetHudBar(x, up + 31.0f, 190.5f, 7.0f, part, part > 0.34f ? 0xFF40E060 : 0xFFFF5040);
		}
		int seconds = (int)left + 1;
		(void)seconds;   // not shown, like in versus
		if (phase == RESULTS) {
			strcpy(text, "TAGGER'S TAG RESULTS");
			At(24.0f, y, 0.7f, YELLOW, text);
		}
		y += 24.0f;
		for (int i = 0; i < racers && phase == RESULTS; i++) {
			int tags = 0;
			unsigned time = 0;
			if (i >= 16 && i != mine) continue;   // the first sixteen, plus this player
			if (!HostNetEventRacer(i, name, sizeof name, &tags, &time)) break;
			int part = 1000, out = 0;
			HostNetTagRacer(i, &part, &out);
			char after[8];
			sprintf(text, "%d  ", i + 1);
			strcpy(after, out ? "  OUT" : "");
			Row(24.0f, y, 0.55f, i == mine ? YELLOW : out ? 0xFF909090 : WHITE, i, text, name, after);
			y += 17.0f;
		}
		return;
	}
	float y = 70.0f;
	if (phase == PLAY) {
		int lap = 0;
		unsigned time = 0;
		HostNetEventRacer(mine, name, sizeof name, &lap, &time);
		Clock(clock, (done ? done : run > 0.0 ? (unsigned)(run * 1000.0) : 0) + HostNetEventHandicap(mine, NULL) * 1000);   // from the others' start, as in the results
		if (done) sprintf(text, "FINISHED  %s", clock);
		else strcpy(text, clock);
		At(24.0f, y, 0.7f, YELLOW, text);
		y += 24.0f;
	} else {
		strcpy(text, "CITY RUSH RESULTS");
		At(24.0f, y, 0.7f, YELLOW, text);
		y += 24.0f;
	}
	for (int i = 0; i < racers && i < 16 && phase == RESULTS; i++) {
		int lap = 0;
		unsigned time = 0;
		if (!HostNetEventRacer(i, name, sizeof name, &lap, &time)) break;
		if (time) Clock(clock, time);
		else if (phase == RESULTS) strcpy(clock, "did not finish");
		else clock[0] = 0;
		char after[40];
		sprintf(text, "%d  ", i + 1);
		sprintf(after, "  %s", clock);
		Row(24.0f, y, 0.55f, i == mine ? YELLOW : WHITE, i, text, name, after);
		y += 17.0f;
	}
	if (mine >= 16 && phase == RESULTS) {   // this player's row if they aren't in the first sixteen
		int lap = 0;
		unsigned time = 0;
		if (HostNetEventRacer(mine, name, sizeof name, &lap, &time)) {
			if (time) Clock(clock, time);
			else clock[0] = 0;
			char after[40];
			sprintf(text, "%d  ", mine + 1);
			sprintf(after, "  %s", clock);
			Row(24.0f, y, 0.55f, YELLOW, mine, text, name, after);
		}
	}
}
