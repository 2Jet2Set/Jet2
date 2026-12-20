// netbots: players without a game, to load the online world's server (server/server.cpp) the way a crowd would. Each
// bot is a whole client of host/netwire.h: its own port, its own sealed session, its STATE 30 times a second and its
// STATUS 5 times, and it takes what the server sends as a game does (it answers the graffiti, the chat and the list of
// players, so that nothing is sent to it again and again). A bot is a few kilobytes; a game is a whole PC.
//
//     netbots --server HOST[:PORT] [--key HEX] [--bots 20] [--name Bot] ...
//
// What the bots do:
//   (default)          skate as the players have: the bots keep, as they hear it, everything each player who is not a
//                      bot does (their place, their turn and their pose, 30 times a second), and each bot plays a
//                      stretch of that, somebody's skating from some time ago, to its end, then another. So
//                      they go where the players went, on the ground and the rails, jumping and grinding as the
//                      players did, at their speed; each is a random character. Where a stretch ends a bot goes on
//                      along another that passes there the same way; where none does, it is out of play a moment and
//                      comes back where no player is near enough to see it come (60 units). What the bots have
//                      heard is kept in --trails FILE, if given, so that they can skate at once the next time. Until
//                      there is something to play they are not in play. A few more connections (--eyes, default 3)
//                      watch the players from out of sight far below them, so that each is heard 30 times a second.
//   --races FILE       and they race: players who would be fewer than four in a race of the online world (/race) get
//                      bots to make them four (--racers at the most, default 3), one of whom leaves to each other player who joins. FILE has runs of the
//                      game's own racer, the one of its versus races, from each place on the line (tools/races.py
//                      makes it); each bot skates one at its own pace.
//   --record FILE      one bot watches a player (--follow NAME, else the first who is not a bot) and keeps everything
//                      the server says of them, pose and all, in FILE until Ctrl-C (or --for). It stays out of sight
//                      far below them.
//   --replay FILE      every bot plays FILE, over and over, each a little behind the one before it (--stagger
//                      SECONDS; 0 is all at once), so a crowd follows the recorded line with its jumps and grinds.
//
// Other options: --solid (the bots have bodies that players run into; by default players pass through), --same (the
// character that was recorded, not a random one), --chat SECONDS (each bot says a line about that often), --ramp
// SECONDS (between one bot's joining and the next's, default 0.2; the server answers no more than 8 at once from one
// address), --for SECONDS (then they leave), --seed TEXT (bots of another seed are other painters to the server),
// --place N (the stage, chapter * 1000 + mission, the bots and eyes begin in, instead of the server's choice),
// --crowd DISTANCE (a group photo: the bots stand in rows DISTANCE in front of a player, --follow NAME or the first
// heard, once that player has stood four seconds, facing them, each in its own character's dance), --room N (the bots leave N places of the server free: as players come one bot after
// another leaves, the last of each stage first, and comes back when there is room again), --train N (the first N bots skate in a line: each does what the first did, 0.7 seconds
// behind the one before it), --around PLACE,X,Z,RADIUS (in that
// stage the bots come into play only within RADIUS of X, Z), --names LIST (the bots' names, as RailRat,sk8rgrl88,...: a bot past the list's end is --name and its number),
// --each N (N bots in each stage of the world, each skating only what was skated there and out of play until somebody
// has; --bots is then N times the stages), --places LIST (the stages, as 9000,9010,...: by default the Garage and
// chapter 9's 10 to 75 by fives, the world's of the disc). An eye with nobody to watch looks from stage to stage.
//
// The bots are the same painters each time for the same --seed and --name, so the server's world does not fill with
// painters who came once. Ctrl-C makes them leave as a game does (BYE), so the server lets them go at once; a bot
// that is killed is let go 15 seconds later. They never spray: the world's graffiti stays its players'.
//
// Build:  c++ -O2 -std=c++17 -o netbots tools/netbots.cpp host/monocypher.cpp            (macOS, Linux)
//         cl /O2 /EHsc /std:c++20 tools\netbots.cpp host\monocypher.cpp                   (Windows)
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "bcrypt.lib")
#undef IN    // (windows.h's, empty: a Bot's step is named so)
typedef int socklen_t;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/random.h>
#endif
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif
#include <math.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <deque>
#include <vector>
#undef NAME_MAX   // (a POSIX one on macOS: netwire.h has its own)
#include "../host/netwire.h"

using namespace wire;

namespace {

double Now() {
	static const auto start = std::chrono::steady_clock::now();
	return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

void Log(const char * format, ...) {
	char text[512];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof text, format, args);
	va_end(args);
	printf("[%7.1f] %s\n", Now(), text);
	fflush(stdout);
}

bool RandomBytes(void * out, size_t n) {
#ifdef _WIN32
	return BCryptGenRandom(nullptr, (PUCHAR)out, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#elif defined(__linux__)
	return getrandom(out, n, 0) == (ssize_t)n;
#else
	arc4random_buf(out, n);
	return true;
#endif
}

double Random01() {
	uint32_t v;
	RandomBytes(&v, 4);
	return v / 4294967296.0;
}

std::string Lower(std::string s) {
	for (char & c : s) c = (char)tolower((unsigned char)c);
	return s;
}

// ---- options ----
std::string o_server, o_key, o_name = "Bot", o_seed = "netbots", o_follow, o_record, o_replay, o_trails, o_races;
std::vector<std::string> o_names;   // --names: the bots' names, one each, in place of --name and a number
int o_racers = 3;   // --racers: how many of them at the most race with players who are fewer than RACE_FILL
int o_bots = 20, o_eyes = 3, o_place = -1, o_each = 0;
std::vector<int> s_places;   // the online world's stages: the Garage and chapter 9's of the disc (--places)
double o_least = 8;   // --least: the shortest trail a bot comes back into play on, in seconds
int o_room = 0;    // --room: the places of the server the bots leave free for players
int o_train = 0;   // --train: the first so many bots skate in a line, each what the one before did 0.7 seconds ago
int o_aroundPlace = -1;
float o_around[3];   // --around: X, Z and the radius
double o_chat = 0, o_ramp = 0.2, o_for = 0, o_stagger = -1, o_grid = 0, o_crowd = 0;
bool s_gridSet;
GhostState s_gridAt;   // --grid: the player the bots stand around, where they were first heard
bool o_solid, o_same;
sockaddr_in s_server;
std::atomic<bool> s_stop;

const char * const LINES[] = {
	"yo", "nice line", "who's got the rails?", "testing testing", "boost!", "anyone seen the cops?", "this server rules",
	"hello Tokyo-to", "grind time", "where's everyone at?", "sick tag", "beep boop", "I'm not a bot, trust me",
};

// ---- a recording: a player's states as the server sent them, with when ----
struct Recorded { double at; GhostState state; };
std::vector<Recorded> s_recording;
struct Stood { float x, z; int turn; };
std::vector<Stood> s_crowdAt;   // --crowd: where each stands from the player, facing which way

bool LoadRecording(const std::string & path) {
	FILE * f = fopen(path.c_str(), "rb");
	if (!f) return false;
	char magic[4];
	uint32_t version = 0;
	if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "J2RC", 4) || fread(&version, 4, 1, f) != 1 || version != 1) { fclose(f); return false; }
	for (;;) {
		double at;
		uint16_t size;
		uint8_t bytes[STATE_MOST];
		if (fread(&at, 8, 1, f) != 1 || fread(&size, 2, 1, f) != 1 || size > STATE_MOST || fread(bytes, 1, size, f) != size) break;
		Reader r{ bytes, size };
		Recorded one = { at, {} };
		if (GetState(r, one.state, false) && one.state.place >= 0) s_recording.push_back(one);
	}
	fclose(f);
	if (s_recording.empty()) return false;
	double first = s_recording.front().at;
	for (Recorded & one : s_recording) one.at -= first;
	return true;
}

FILE * s_recordFile;
double s_recordStart = -1;
size_t s_recorded;

void Record(const GhostState & state, double now) {
	if (!s_recordFile) return;
	if (s_recordStart < 0) s_recordStart = now;
	Writer w;
	PutState(w, state, false);
	double at = now - s_recordStart;
	uint16_t size = (uint16_t)w.size;
	fwrite(&at, 8, 1, s_recordFile);
	fwrite(&size, 2, 1, s_recordFile);
	fwrite(w.data, 1, w.size, s_recordFile);
	if (++s_recorded % 30 == 0) fflush(s_recordFile);
}

float Distance(const float * a, const float * b) {
	float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
	return sqrtf(dx * dx + dy * dy + dz * dz);
}

// ---- trails: the players' skating as the bots heard it, each a stretch of one player's without a break ----
struct Trail { uint64_t id; int place; std::vector<Recorded> states; };
std::deque<Trail> s_trails;                         // the oldest first
uint64_t s_trailIds = 1;
std::map<int, uint64_t> s_trailOf;                  // a player's slot: the trail being made of them
const double KEEP = 30 * 60, LONGEST = 5 * 60;      // seconds of skating kept of each stage, and in one trail
double s_kept;                                      // in all
std::map<int, double> s_keptAt;                     // of each stage

void Kept(int place, double seconds) { s_kept += seconds, s_keptAt[place] += seconds; }

double Length(const Trail & t) { return t.states.back().at - t.states.front().at; }

Trail * FindTrail(uint64_t id) {
	auto at = std::lower_bound(s_trails.begin(), s_trails.end(), id, [](const Trail & t, uint64_t v) { return t.id < v; });
	return at != s_trails.end() && at->id == id ? &*at : nullptr;
}

// A player who stands still (not three quarters of a unit from where they were) for a second and a half is not
// skating: what they do then is no trail's, and a trail ends where they stopped
const double IDLE = 1.5;
const float STILL = 0.75;
struct Still { int place = -1; float at[3]; double since; };
std::map<int, Still> s_still;   // a player's slot: where and since when they have been about the same place

// Whether a player is standing still, by a state of theirs at a time: told one state after another
bool Idle(Still & still, const GhostState & state, double now) {
	if (still.place != state.place || Distance(state.position, still.at) > STILL) {
		still.place = state.place;
		memcpy(still.at, state.position, sizeof still.at);
		still.since = now;
	}
	return now - still.since > IDLE;
}

// The trails a trail is without its standing still (the trails file of an older netbots has it)
void Split(Trail & whole, std::vector<Trail> & out) {
	Still still;
	Trail part = { 0, whole.place, {} };
	auto end = [&]() {
		while (part.states.size() > 1 && part.states.back().at > still.since) part.states.pop_back();
		if (part.states.size() > 1) out.push_back(std::move(part));
		part = { 0, whole.place, {} };
	};
	for (Recorded & one : whole.states) {
		if (Idle(still, one.state, one.at)) {
			if (!part.states.empty()) end();
			continue;
		}
		part.states.push_back(one);
	}
	end();
}

void Hear(int slot, const GhostState & state, double heard) {
	if (state.place < 0) return;
	// when the player's game made it, not when it came (the same one comes more than once, and to more than one bot)
	static std::map<int, StampClock> clocks;
	double now = StampTime(clocks[slot], state.stamp, heard);
	if (now == 0) return;
	auto made = s_trailOf.find(slot);
	Still & still = s_still[slot];
	if (Idle(still, state, now)) {
		// standing still: the trail being made of them ends where they stopped
		if (Trail * t = made != s_trailOf.end() ? FindTrail(made->second) : nullptr) {
			double was = Length(*t);
			while (t->states.size() > 1 && t->states.back().at > still.since) t->states.pop_back();
			Kept(t->place, Length(*t) - was);
			s_trailOf.erase(made);
		}
		return;
	}
	if (Trail * t = made != s_trailOf.end() ? FindTrail(made->second) : nullptr) {
		const Recorded & last = t->states.back();
		if (now - last.at < 1.0 / 45) return;   // (the same state, heard by another bot)
		if (now - last.at < 1.0 && state.place == t->place && Distance(state.position, last.state.position) < 10 + 400 * (now - last.at) && Length(*t) < LONGEST) {
			Kept(t->place, now - last.at);
			t->states.push_back({ now, state });
			return;
		}
	}
	s_trails.push_back({ s_trailIds++, state.place, { { now, state } } });
	s_trailOf[slot] = s_trails.back().id;
	// a stage's oldest skating goes when it has more than KEEP: the Garage, where everybody begins, does not push
	// the other stages' out
	while (s_keptAt[state.place] > KEEP) {
		auto oldest = std::find_if(s_trails.begin(), s_trails.end(), [&](const Trail & t) { return t.place == state.place; });
		if (oldest == s_trails.end() || oldest->id == s_trails.back().id) break;
		Kept(oldest->place, -Length(*oldest));
		s_trails.erase(oldest);
	}
}

// The trails file: "J2TR", 1, the number of trails, and each: its place, its number of states, and each state
bool LoadTrails(const std::string & path) {
	FILE * f = fopen(path.c_str(), "rb");
	if (!f) return false;
	char magic[4];
	uint32_t version = 0, count = 0;
	bool ok = fread(magic, 1, 4, f) == 4 && !memcmp(magic, "J2TR", 4) && fread(&version, 4, 1, f) == 1 && version == 1 &&
	          fread(&count, 4, 1, f) == 1;
	for (uint32_t i = 0; ok && i < count; i++) {
		int32_t place;
		uint32_t n;
		if (fread(&place, 4, 1, f) != 1 || fread(&n, 4, 1, f) != 1 || n > 100000) break;
		Trail t = { s_trailIds++, place, {} };
		for (uint32_t k = 0; k < n; k++) {
			double at;
			uint16_t size;
			uint8_t bytes[STATE_MOST];
			if (fread(&at, 8, 1, f) != 1 || fread(&size, 2, 1, f) != 1 || size > STATE_MOST || fread(bytes, 1, size, f) != size) { ok = false; break; }
			Reader r{ bytes, size };
			Recorded one = { at - 1e6, {} };   // (long before this run's clock began)
			// (not the same state twice: a trail made before the states were stamped has those the server sent again)
			if (GetState(r, one.state, false) && (t.states.empty() || memcmp(t.states.back().state.position, one.state.position, sizeof one.state.position)
			                                      || memcmp(t.states.back().state.rotation, one.state.rotation, sizeof one.state.rotation)))
				t.states.push_back(one);
		}
		std::vector<Trail> parts;
		Split(t, parts);
		for (Trail & part : parts) {
			part.id = s_trailIds++;
			Kept(part.place, Length(part));
			s_trails.push_back(std::move(part));
		}
	}
	fclose(f);
	return !s_trails.empty();
}

void SaveTrails(const std::string & path) {
	std::string temporary = path + ".new";
	FILE * f = fopen(temporary.c_str(), "wb");
	if (!f) return;
	uint32_t version = 1, count = 0;
	for (const Trail & t : s_trails) count += t.states.size() > 1;
	fwrite("J2TR", 1, 4, f);
	fwrite(&version, 4, 1, f);
	fwrite(&count, 4, 1, f);
	for (const Trail & t : s_trails) {
		if (t.states.size() < 2) continue;
		int32_t place = t.place;
		uint32_t n = (uint32_t)t.states.size();
		fwrite(&place, 4, 1, f);
		fwrite(&n, 4, 1, f);
		for (const Recorded & one : t.states) {
			Writer w;
			PutState(w, one.state, false);
			double at = one.at - t.states.front().at;
			uint16_t size = (uint16_t)w.size;
			fwrite(&at, 8, 1, f);
			fwrite(&size, 2, 1, f);
			fwrite(w.data, 1, w.size, f);
		}
	}
	if (fclose(f) == 0) rename(temporary.c_str(), path.c_str());
}

// ---- the races: the game's own racer's runs, which tools/races.py makes (host/online.cpp, RaceRecord) ----
struct Step { float at; uint8_t lap; uint16_t section; GhostState state; };
struct Run { int race, grid; double finish, lapped; std::vector<Step> steps;
	// when so many laps of it are done: those it has, and its last lap again for each past them
	double After(int laps) const {
		int own = RACES[race].laps;
		if (laps >= own) return finish + (laps - own) * (finish - lapped);
		for (const Step & step : steps)
			if (step.lap >= laps) return step.at;
		return finish;
	}
};   // seconds from the start: the last lap's end, and the lap's before it
std::vector<Run> s_runs;

bool LoadRaces(const std::string & path) {
	FILE * f = fopen(path.c_str(), "rb");
	if (!f) return false;
	char magic[4];
	uint32_t words[5];   // 1, the race, the place on the line, the time, the steps
	bool ok = true;
	while (ok && fread(magic, 1, 4, f) == 4) {
		ok = !memcmp(magic, "J2RR", 4) && fread(words, 4, 5, f) == 5 && words[0] == 1 && words[1] < sizeof RACES / sizeof *RACES && words[4] < 100000;
		if (!ok) break;
		Run run = { (int)words[1], (int)words[2] % 4, words[3] / 1000.0, 0, {} };
		for (uint32_t i = 0; ok && i < words[4]; i++) {
			Step step;
			uint16_t size;
			uint8_t bytes[STATE_MOST];
			ok = fread(&step.at, 4, 1, f) == 1 && fread(&step.lap, 1, 1, f) == 1 && fread(&step.section, 2, 1, f) == 1 &&
			     fread(&size, 2, 1, f) == 1 && size <= STATE_MOST && fread(bytes, 1, size, f) == size;
			if (!ok) break;
			Reader r{ bytes, size };
			if (!GetState(r, step.state, false) || step.state.place < 0) continue;
			if (step.lap == RACES[run.race].laps - 1 && !run.lapped) run.lapped = step.at > 0 ? step.at : 0.001f;   // (a race of one lap: from the start)
			run.steps.push_back(step);
		}
		if (ok && run.steps.size() > 1 && run.lapped > 0 && run.finish > run.lapped) s_runs.push_back(std::move(run));
	}
	fclose(f);
	return ok && !s_runs.empty();
}

// ---- the bots ----
std::set<int> s_ours;   // the slots the bots have: not players to circle or to record
size_t s_sentBytes, s_gotBytes, s_gotStates;

struct Bot {
	uint32_t itemsHave = 0;      // the last of the players' doings with a race's things it was sent
	double down = 0, raced = 0;   // hit by a player's bomb until then; when Race last saw to it
	int index;
	std::string name;
	uint8_t painterSecret[32];   // the same each run: the same painter to the server
	SOCKET socket = INVALID_SOCKET;
	enum { WAITING, HELLO, JOINING, IN, GONE } step = WAITING;
	double startAt = 0, sentAt = 0, heard = 0, began = 0, stateAt = 0, statusAt = 0, chatAt = 0;
	uint8_t gameSecret[32], gamePublic[32];
	Link link;
	int slot = 0, painter = 0, place = -1, character = 0;
	uint32_t serverTime = 0, paintHave = 0, linesHave = 0, rosterHave = 0;
	uint16_t said = 0, saidTaken = 0;
	std::vector<std::pair<uint16_t, std::string>> unsaid;
	uint32_t rosterNext = 0;
	int rosterParts = 0, rosterGot = 0;
	std::map<int, std::string> roster, rosterBuilding;   // slot: name
	std::map<int, std::pair<double, GhostState>> others;   // slot: the last state heard
	double danceUntil = 0;       // standing where the skating it copied stopped, in its character's dance, until then
	GhostState danceAt;
	bool gaveWay = false;        // --room: it left to leave players room, and comes back when there is
	int leader = -1;             // --train: the bot whose skating this one does, lag seconds after it
	double lag = 0;
	struct Began { double at; uint64_t trail; double offset; };
	std::vector<Began> lines;    // what this bot began and when (trail 0: out of play), for those who follow it
	bool eye = false;               // one that watches a player from out of sight
	int home = -1;                  // --each: the stage it skates in
	size_t hop = 0;                 // an eye: the stage of s_places it looks in next
	double hopAt = 0;               // and when, if it has found nobody to watch
	uint64_t trail = 0;             // the trail it plays,
	size_t at = 0;                  // where in it,
	double offset = 0, until = 0;   // the trail's time is now less offset; out of play until then
	GhostState mine = {};
	// the event, as the server says it stands
	int phase = 0, eventId = 0, race = 0, laps = 1;
	double phaseEnds = 0;
	std::vector<Racer> racers;
	int wish = 0;                   // 1 in, 2 out
	const Run * run = nullptr;      // the run it races,
	double pace = 1;                // how fast,
	double go = 0;                  // and from when
	uint8_t lap = 0;
	uint16_t section = 0;
	uint32_t finished = 0;          // its time, once it is done
};
std::vector<Bot> s_bots;

void SendRaw(Bot & b, const uint8_t * packet, size_t size) {
	sendto(b.socket, (const char *)packet, (int)size, 0, (const sockaddr *)&s_server, sizeof s_server);
	s_sentBytes += size + 28;
}

void Send(Bot & b, Type type, const Writer & w) {
	if (w.full) return;
	uint8_t packet[MAX_PACKET];
	SendRaw(b, packet, Seal(b.link, packet, type, w.data, w.size));
}

bool OpenSocket(Bot & b) {
	b.socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (b.socket == INVALID_SOCKET) return false;
	sockaddr_in local = {};
	local.sin_family = AF_INET;
	if (bind(b.socket, (sockaddr *)&local, sizeof local)) return false;
#ifdef _WIN32
	u_long on = 1;
	ioctlsocket(b.socket, FIONBIO, &on);
	BOOL off = FALSE;
	DWORD bytes = 0;
	WSAIoctl(b.socket, _WSAIOW(IOC_VENDOR, 12), &off, sizeof off, nullptr, 0, &bytes, nullptr, nullptr);
#else
	fcntl(b.socket, F_SETFL, fcntl(b.socket, F_GETFL, 0) | O_NONBLOCK);
#endif
	int size = 1 << 18;
	setsockopt(b.socket, SOL_SOCKET, SO_RCVBUF, (const char *)&size, sizeof size);
	return true;
}

// A new session: a new key, and HELLO until the server answers
void Begin(Bot & b, double now) {
	RandomBytes(b.gameSecret, 32);
	crypto_x25519_public_key(b.gamePublic, b.gameSecret);
	b.link = Link();
	b.step = Bot::HELLO;
	b.began = now;
	b.sentAt = 0;
	b.slot = 0;
	b.others.clear();
	b.roster.clear();
	b.rosterHave = b.rosterNext = 0;
}

void Welcome(Bot & b, const uint8_t * packet, size_t size) {
	if (b.step != Bot::HELLO || size < HEADER + 80) return;
	const uint8_t * lasting = packet + HEADER, * fresh = packet + HEADER + 32, * proof = packet + HEADER + 64;
	if (!o_key.empty()) {
		uint8_t pinned[32];
		if (!FromHex(o_key, pinned, 32) || crypto_verify32(pinned, lasting)) {
			Log("%s: the server's key is not the one given (--key): stopping", b.name.c_str());
			s_stop = true;
			return;
		}
	}
	uint8_t a[32], c[32], expected[16];
	crypto_x25519(a, b.gameSecret, lasting);
	crypto_x25519(c, b.gameSecret, fresh);
	b.link.session = SessionOf(packet);
	SessionKey(lasting, fresh, b.gamePublic, a, c, b.link.key);
	WelcomeProof(b.link.key, b.link.session, expected);
	if (crypto_verify16(expected, proof)) return;
	b.link.server = false;
	b.step = Bot::JOINING;
	b.sentAt = 0;
}

void SendJoin(Bot & b) {
	Writer w;
	w.str("netbots");
	w.bytes(b.painterSecret, 32);
	w.str(b.name);
	w.u8(0);   // (the first of its players of the world: netwire.h's PERSONAS)
	Send(b, JOIN, w);
}

// The player an eye watches, or the recorder: by name, else one of those here who are not bots, the eyes shared out
// among them (the recorder: the first)
int Target(Bot & b, double now) {
	std::vector<int> players;
	for (auto & o : b.others) {
		if (s_ours.count(o.first) || now - o.second.first > 1.5) continue;
		auto name = b.roster.find(o.first);
		if (!o_follow.empty()) {
			if (name != b.roster.end() && Lower(name->second) == Lower(o_follow)) return o.first;
			continue;
		}
		players.push_back(o.first);
	}
	return players.empty() ? 0 : players[(size_t)std::max(0, b.index - o_bots) % players.size()];
}

void Receive(Bot & b, double now) {
	for (;;) {
		uint8_t packet[MAX_PACKET + 64];
		sockaddr_in from = {};
		socklen_t fromSize = sizeof from;
		int got = (int)recvfrom(b.socket, (char *)packet, (int)sizeof packet, 0, (sockaddr *)&from, &fromSize);
		if (got < 0) {
#ifdef _WIN32
			int error = WSAGetLastError();
			if (error == WSAECONNRESET || error == WSAEMSGSIZE) continue;
#endif
			return;
		}
		s_gotBytes += got + 28;
		if (from.sin_addr.s_addr != s_server.sin_addr.s_addr || from.sin_port != s_server.sin_port) continue;
		int type = Kind(packet, (size_t)got);
		if (type == WELCOME) { Welcome(b, packet, (size_t)got); continue; }
		if (!Sealed(type) || b.step < Bot::JOINING || SessionOf(packet) != b.link.session) continue;
		size_t bodySize = 0;
		if (!Open(b.link, packet, (size_t)got, bodySize)) continue;
		b.heard = now;
		Reader r{ packet + HEADER, bodySize };
		switch (type) {
		case ACCEPT: {
			if (b.step == Bot::IN) break;
			int slot = r.u8(), painter = r.u16();
			r.u8();
			int start = (int)r.u32();
			std::string world = r.str(), motd = r.str(), name = r.str();
			if (!r.ok || !slot) break;
			b.slot = slot, b.painter = painter;
			if (PlainText(name, NAME_MAX)) b.name = name;
			b.place = o_place >= 0 ? o_place : start;
			if (b.home >= 0) b.place = b.home;
			b.hopAt = now + 1.5;
			if (!s_recording.empty()) b.place = s_recording.front().state.place;
			b.step = Bot::IN;
			b.character = (int)(Random01() * 24);
			b.trail = 0;
			s_ours.insert(slot);
			Log("%s joined %s (slot %d, painter %d, place %d)", b.name.c_str(), world.c_str(), slot, painter, b.place);
			break;
		}
		case REFUSE: {
			std::string why = r.str();
			Log("%s was refused: %s", b.name.c_str(), why.c_str());
			b.step = Bot::GONE;
			if (o_room > 0) b.gaveWay = true;   // (the server full, perhaps: it comes when there is room)
			return;
		}
		case BYE: {
			std::string why = r.str();
			Log("%s was let go by the server: %s", b.name.c_str(), why.empty() ? "(no reason)" : why.c_str());
			s_ours.erase(b.slot);
			b.step = Bot::GONE;
			return;
		}
		case STATES:
			for (int n = r.u8(); n > 0 && r.ok; n--) {
				int slot = r.u8();
				GhostState state;
				if (!GetState(r, state)) break;
				s_gotStates++;
				if (slot == b.slot) continue;
				b.others[slot] = { now, state };
				if (!s_ours.count(slot)) Hear(slot, state, now);
				if (s_recordFile && b.index == 0 && slot == Target(b, now)) Record(state, now);
			}
			break;
		case UPDATE: {
			uint32_t time = r.u32();
			r.u32();
			uint16_t said = r.u16();
			if (!r.ok) break;
			b.serverTime = time;
			b.saidTaken = said;
			while (!b.unsaid.empty() && (int16_t)(b.unsaid.front().first - said) <= 0) b.unsaid.erase(b.unsaid.begin());
			break;
		}
		case ITEMS:
			// a bomb or a mine of a player's that went off at it: it is down for a while
			for (int n = r.u8(); n > 0; n--) {
				uint32_t number = r.u32();
				r.u8();
				Item item;
				if (!GetItem(r, item)) break;
				if (number <= b.itemsHave) continue;
				b.itemsHave = number;
				if ((item.kind == ITEM_BLAST || item.kind == ITEM_RAM) && item.victim == b.slot && now > b.down) b.down = now + 2.5;
				// (an admin's bomb or slap, for this one or for everyone)
				if (item.kind == ITEM_ADMIN && (item.a == ADMIN_BOMB || item.a == ADMIN_SLAP) && (item.victim == b.slot || item.victim == 0) && now > b.down) b.down = now + 2.5;
			}
			break;
		case PAINT: {
			uint32_t from = r.u32();
			int n = r.u8();
			if (!r.ok || from > b.paintHave) break;
			uint32_t last = 0;
			for (; n > 0; n--) {
				uint32_t revision = r.u32();
				r.u16();
				uint16_t owner[PAINT_MARKS];
				uint8_t gang[PAINT_MARKS];
				r.bytes(owner, sizeof owner);
				r.bytes(gang, sizeof gang);
				if (!r.ok || revision < last) break;
				last = revision;
			}
			if (last > b.paintHave) b.paintHave = last;
			break;
		}
		case CHATS:
			for (int n = r.u8(); n > 0; n--) {
				uint32_t number = r.u32();
				r.u8();
				std::string name = r.str(), text = r.str();
				if (!r.ok) break;
				if (number > b.linesHave) b.linesHave = number;
			}
			break;
		case NOTICE: {
			std::string text = r.str();
			if (b.index == 0 && r.ok) Log("notice: %s", text.c_str());
			break;
		}
		case ROSTER: {
			uint32_t revision = r.u32();
			int part = r.u8(), parts = r.u8(), n = r.u8();
			if (!r.ok || parts < 1 || parts > 8 || part >= parts || revision == b.rosterHave) break;
			if (b.rosterNext != revision) b.rosterNext = revision, b.rosterParts = parts, b.rosterGot = 0, b.rosterBuilding.clear();
			if (b.rosterGot >> part & 1) break;
			for (; n > 0; n--) {
				int slot = r.u8();
				r.u16();
				r.u8();   // the gang
				r.u16();  // the races won
				std::string name = r.str();
				if (!r.ok) break;
				b.rosterBuilding[slot] = name;
			}
			b.rosterGot |= 1 << part;
			if (b.rosterGot == (1 << b.rosterParts) - 1) {
				b.roster = b.rosterBuilding;
				b.rosterHave = revision;
			}
			break;
		}
		case EVENT: {
			int phase = r.u8(), id = r.u16(), race = r.u8(), kind = r.u8();
			r.u8();   // the mission it is played in
			r.u32(), r.u8();   // the bet on it
			double until = now + r.u32() / 1000.0;
			r.str();
			std::vector<Racer> racers;
			for (int n = r.u8(); n > 0 && r.ok; n--) {
				Racer one;
				one.slot = r.u8(), one.flags = r.u8(), one.lap = r.u8(), one.section = r.u16(), one.time = r.u32();
				racers.push_back(one);
			}
			r.u8();   // (the host of the game's own racers, and those)
			for (int n = r.u8(); n > 0 && r.ok; n--) r.u8();
			int laps = r.left ? r.u8() : race < RACE_COUNT ? RACES[race].laps : 1;
			if (!r.ok || phase > EVENT_RESULTS || race >= (int)(sizeof RACES / sizeof *RACES)) break;
			if (kind != EVENT_RACE) phase = EVENT_NONE;   // (a Tagger's Tag is none of the bots')
			// (the least late of the packets says best when the phase ends)
			if (phase == b.phase && id == b.eventId && phase != EVENT_PLAY) until = std::min(until, b.phaseEnds);
			if (id != b.eventId) b.wish = 0, b.run = nullptr;
			b.phase = phase, b.eventId = id, b.race = race, b.laps = std::max(1, laps), b.phaseEnds = until, b.racers = racers;
			break;
		}
		default: break;   // (they ask for no painters' choices and no pictures, and have none to give)
		}
	}
}

// ---- racing ----
// Players who would race fewer than RACE_FILL together have the bots to make them so many (--racers of them at the
// most): they join once nobody else has for a moment, and one leaves to each player who does; where RACE_FILL players
// are in, none races. Those who skate where players are to see them go last
void Enter(double now) {
	static int id, were;
	static double alone;
	const Bot * ear = nullptr;   // (what the server tells one it tells all)
	for (const Bot & b : s_bots)
		if (b.step == Bot::IN && b.phase == EVENT_GATHER && !ear) ear = &b;
	if (!ear || s_runs.empty()) return;
	bool runs = false;   // (a track the game's own racer has no route for has no runs: nobody of the bots races there)
	for (const Run & run : s_runs) runs |= run.race == ear->race;
	if (!runs) return;
	int players = 0;
	for (const Racer & racer : ear->racers) players += !s_ours.count(racer.slot);
	if (ear->eventId != id || players != were) id = ear->eventId, were = players, alone = now;
	int want = players >= 1 && players < RACE_FILL ? std::min(o_racers, RACE_FILL - players) : 0;
	bool wanted = want > 0 && (now - alone > 3 || ear->phaseEnds - now < 2);
	int in = 0;
	for (Bot & b : s_bots) {
		if (b.phase != EVENT_GATHER || b.eventId != id) continue;
		if (b.step != Bot::IN) b.wish = 0;
		if (b.wish == 1 && in >= want) b.wish = 2;
		in += b.wish == 1;
	}
	for (int seen = 0; wanted && seen < 2; seen++)
		for (size_t i = s_bots.size(); i-- > 0 && in < want;) {
			Bot & b = s_bots[i];
			if (b.eye || b.step != Bot::IN || b.phase != EVENT_GATHER || b.eventId != id || b.wish == 1) continue;
			bool watched = false;
			for (auto & o : b.others) watched |= !s_ours.count(o.first) && now - o.second.first < 1.5;
			if (watched && !seen) continue;
			b.wish = 1;
			in++;
		}
}

// A bot in the race: its state from a run of the game's own racer, the same for all who see it. False: it is in none
bool Race(Bot & b, double now) {
	bool in = false, player = false;
	int grid = 0;
	for (const Racer & racer : b.racers) {
		in |= racer.slot == b.slot;
		player |= !s_ours.count(racer.slot);
		grid += racer.slot < b.slot;   // the place on the line, as the games count it (HostNetEventGrid)
	}
	if (b.phase < EVENT_TRAVEL || !in || !player) {   // (the players have all left: so does it)
		if (b.run) {
			b.run = nullptr;
			b.trail = 0;
			b.until = now + 1;
		}
		return false;
	}
	if (!b.run) {
		std::vector<const Run *> fit;
		for (const Run & run : s_runs)
			if (run.race == b.race && run.grid == grid % RACES[b.race].grid) fit.push_back(&run);
		if (fit.empty()) return false;
		b.run = fit[(size_t)(Random01() * fit.size()) % fit.size()];
		b.pace = 0.93 + Random01() * 0.07;
		b.lap = 0, b.section = 0, b.finished = 0;
		b.go = 1e300;
		Log("%s races %s from place %d, for %.1f s", b.name.c_str(), RACES[b.race].name, grid % RACES[b.race].grid, b.run->After(b.laps) / b.pace);
	}
	if (b.phase == EVENT_COUNT) b.go = b.phaseEnds;
	else if (now < b.down && b.raced > 0) b.go += now - b.raced;   // down: where it is, for as long
	b.raced = now;
	const std::vector<Step> & steps = b.run->steps;
	double at = std::max(0.0, (now - b.go) * b.pace);
	// after the line it skates on: the run's last lap again
	double lap = b.run->finish - b.run->lapped, kept = at;
	int again = 0;   // the laps it has skated beyond the run's own
	while (kept > steps.back().at) kept -= lap, again++;
	auto next = std::upper_bound(steps.begin(), steps.end(), (float)kept, [](float t, const Step & s) { return t < s.at; });
	const Step & step = next == steps.begin() ? *next : *(next - 1);
	b.mine = step.state;
	b.mine.place = 9000 + RACES[b.race].mission;
	b.mine.character = b.character;
	b.mine.contact = 1;   // (a body, as a player has: bots are met as players are)
	if (b.phase == EVENT_PLAY && !b.finished) {
		double end = b.run->After(b.laps);
		b.lap = (uint8_t)std::min(step.lap + again, b.laps - 1), b.section = step.section;
		if (at >= end) b.lap = (uint8_t)b.laps, b.finished = (uint32_t)(end / b.pace * 1000);
	}
	return true;
}

// What the bot does this moment: its state
void Move(Bot & b, double now) {
	if (Race(b, now)) return;
	GhostState & s = b.mine;
	s.place = b.place;
	if (!s_recording.empty()) {
		// the recording, this bot's way behind the first
		double length = s_recording.back().at + 1.0 / 30;
		double stagger = o_stagger >= 0 ? o_stagger : length / std::max<size_t>(s_bots.size(), 1);
		double t = fmod(now + length * 1000 - b.index * stagger, length);
		auto at = std::upper_bound(s_recording.begin(), s_recording.end(), t, [](double v, const Recorded & r) { return v < r.at; });
		s = (at == s_recording.begin() ? at : at - 1)->state;
		if (!o_same) s.character = b.character;
		return;
	}
	s.character = b.character;
	if (o_grid > 0) {
		// --grid SPACING: standing still in rows in front of the first player heard, SPACING apart, where that player
		// was then (to count how many a game shows)
		if (!s_gridSet) {
			int target = Target(b, now);
			if (!target) {   // (in the stage the server began it in, out of sight below, to hear who is there)
				s.position[1] = -1000;
				s.bones = 0;
				s.contact = 1;   // (a body, as a player has: bots are met as players are)
				return;
			}
			s_gridAt = b.others[target].second;
			s_gridSet = true;
			Log("standing around the player at %.0f %.0f %.0f (place %d)", s_gridAt.position[0], s_gridAt.position[1],
			    s_gridAt.position[2], s_gridAt.place);
		}
		int columns = (int)ceil(sqrt((double)o_bots));
		int column = b.index % columns, row = b.index / columns;
		s.place = s_gridAt.place;
		s.position[0] = s_gridAt.position[0] + (float)((column - (columns - 1) / 2.0) * o_grid);
		s.position[1] = s_gridAt.position[1];
		s.position[2] = s_gridAt.position[2] + (float)((row + 1) * o_grid);
		memcpy(s.angles, s_gridAt.angles, sizeof s.angles);
		s.bones = 0;
		s.contact = 1;   // (a body, as a player has: bots are met as players are)
		memset(s.move, 0, sizeof s.move);
		return;
	}
	if (o_crowd > 0) {
		// --crowd DISTANCE: a group photo. The bots stand in rows DISTANCE in front of the player (--follow NAME, else
		// the first heard) once that player has stood four seconds, each facing where the player stood, and send no
		// pose: a game shows such a bot in its own character's dance (NetGhostPlainModels, src/JSRF/Player/NetGhost.cpp)
		if (!s_gridSet) {
			int target = Target(b, now);
			s.position[1] = -1000;   // (out of sight below, to hear who is there)
			s.bones = 0;
			s.contact = 1;
			static double stoodAt;
			static GhostState stood;
			if (!target) { stoodAt = 0; return; }
			const GhostState & heard = b.others[target].second;
			if (!stoodAt || Distance(heard.position, stood.position) > 2) stoodAt = now, stood = heard;   // (not standing yet)
			if (now - stoodAt < 4) return;
			s_gridAt = heard;
			double way = s_gridAt.angles[1] * 6.2831853 / 0x10000, ahead[2] = { sin(way), cos(way) }, right[2] = { cos(way), -sin(way) };
			int rows = o_bots > 10 ? 3 : o_bots > 4 ? 2 : 1, each = (o_bots + rows - 1) / rows;
			for (int i = 0; i < o_bots; i++) {
				int row = i / each, inRow = std::min(each, o_bots - row * each);
				double side = (i % each - (inRow - 1) / 2.0 + (row & 1 ? 0.5 : 0)) * 18 + (Random01() - 0.5) * 6;
				double far = o_crowd + row * 18 + (Random01() - 0.5) * 6;
				Stood one = {};
				one.x = (float)(ahead[0] * far + right[0] * side);
				one.z = (float)(ahead[1] * far + right[1] * side);
				one.turn = (int)(atan2(-one.x, -one.z) * 0x10000 / 6.2831853) & 0xFFFF;   // (facing the player)
				s_crowdAt.push_back(one);
			}
			s_gridSet = true;
			Log("standing before the player at %.0f %.0f %.0f (place %d)", s_gridAt.position[0], s_gridAt.position[1],
			    s_gridAt.position[2], s_gridAt.place);
		}
		const Stood & at = s_crowdAt[(size_t)b.index % s_crowdAt.size()];
		s.place = s_gridAt.place;
		s.position[0] = s_gridAt.position[0] + at.x;
		s.position[1] = s_gridAt.position[1];
		s.position[2] = s_gridAt.position[2] + at.z;
		s.angles[0] = s.angles[2] = 0;
		s.angles[1] = at.turn;
		s.bones = 0;
		s.contact = 1;
		memset(s.move, 0, sizeof s.move);
		return;
	}
	if (s_recordFile || b.eye) {
		// the recorder, an eye: under the one it watches, out of sight and nearer them than anybody
		int target = Target(b, now);
		if (b.eye) {
			// the server sends a player only the others of their stage: an eye with nobody to watch, or watching
			// one another eye watches, looks in the next stage every second and a half
			for (Bot & o : s_bots)
				if (&o == &b) break;
				else if (target && o.eye && o.place == b.place && Target(o, now) == target) target = 0;
			if (target) b.hopAt = now + 1.5;
			else if (now >= b.hopAt && !s_places.empty()) {
				b.place = s.place = s_places[b.hop++ % s_places.size()];
				b.others.clear();
				b.hopAt = now + 1.5;
			}
		}
		if (target) {
			const GhostState & them = b.others[target].second;
			for (int a = 0; a < 3; a++) s.position[a] = them.position[a];
			s.place = them.place;
		}
		s.position[1] = target ? b.others[target].second.position[1] - 1000 : -20000;
		s.bones = 0;
		s.contact = 1;   // (a body, as a player has: bots are met as players are)
		memset(s.move, 0, sizeof s.move);
		return;
	}
	// a trail: a player's skating from some time ago, played to its end, and on along another that passes where it
	// ends going the same way; where none does, out of play a moment and back where no player is to see it
	std::vector<std::pair<int, const float *>> players;   // (place, position)
	for (auto & o : b.others)
		if (!s_ours.count(o.first) && now - o.second.first < 1.5) players.push_back({ o.second.second.place, o.second.second.position });
	auto clear = [&](int place, const float * p, float most) {
		for (auto & q : players)
			if (q.first == place && Distance(p, q.second) < most) return false;
		return true;
	};
	auto begin = [&](Trail * c, size_t i) {
		b.trail = c->id;
		b.at = i;
		b.offset = now - c->states[i].at;
		b.lines.push_back({ now, c->id, b.offset });
		if (b.lines.size() > 64) b.lines.erase(b.lines.begin());
	};
	Trail * t = nullptr;
	if (b.leader >= 0) {
		// --train: what the leader was skating lag seconds ago, where it was then
		const Bot & first = s_bots[b.leader];
		const Bot::Began * was = nullptr;
		for (const Bot::Began & e : first.lines)
			if (e.at <= now - b.lag) was = &e;
		if (was && was->trail && (t = FindTrail(was->trail))) {
			b.trail = t->id;
			b.offset = was->offset + b.lag;
			auto next = std::upper_bound(t->states.begin(), t->states.end(), now - b.offset, [](double v, const Recorded & r) { return v < r.at; });
			b.at = next == t->states.begin() ? 0 : (size_t)(next - t->states.begin()) - 1;
		}
	} else {
	t = b.trail ? FindTrail(b.trail) : nullptr;
	if (t) {
		double when = now - b.offset;
		if (b.at >= t->states.size()) b.at = t->states.size() - 1;   // (its standing still was taken off its end)
		while (b.at + 1 < t->states.size() && t->states[b.at + 1].at <= when) b.at++;
		if (b.at + 1 >= t->states.size()) {
			// the trail's end: on along another that passes here going the same way, not soon to end itself
			const GhostState & here = t->states[b.at].state;
			std::vector<std::pair<Trail *, size_t>> ways;
			for (Trail & c : s_trails) {
				if (c.place != t->place) continue;
				double last = c.states.back().at - 3;
				for (size_t i = 0; i + 1 < c.states.size() && c.states[i].at < last; i += 2) {
					const GhostState & there = c.states[i].state;
					if (Distance(here.position, there.position) > 3) continue;
					int turn = (int16_t)(uint16_t)(there.angles[1] - here.angles[1]);
					if (abs(turn) > 0x10000 / 8) continue;   // (within 45 degrees of the way it was going)
					if (&c == t && fabs(c.states[i].at - t->states[b.at].at) < 3) continue;
					ways.push_back({ &c, i });
				}
			}
			if (!ways.empty()) {
				auto & way = ways[(size_t)(Random01() * ways.size()) % ways.size()];
				begin(way.first, way.second);
				t = way.first;
			} else {
				// nothing more to copy from here. Where the player it copied had stopped (slow, at the end), it
				// stands there a while in its own character's dance: no pose sent, which a game shows so
				// (NetGhostPose, src/JSRF/Player/NetGhost.cpp). Then a moment out of play
				size_t n = t->states.size();
				bool stopped = n > 6 && t->states[n - 1].at > t->states[n - 6].at &&
				               Distance(t->states[n - 1].state.position, t->states[n - 6].state.position) / (t->states[n - 1].at - t->states[n - 6].at) < 15;
				b.danceUntil = 0;
				if (stopped) {
					b.danceAt = here;
					b.danceAt.place = t->place;
					b.danceAt.angles[0] = b.danceAt.angles[2] = 0;
					b.danceUntil = now + 8 + Random01() * 20;
				}
				t = nullptr;
				b.trail = 0;
				b.lines.push_back({ now, 0, 0 });
				b.until = (stopped ? b.danceUntil : now) + 1 + Random01() * 2;   // (a moment out of play)
			}
		}
	}
	if (!t && now >= b.until) {
		// back in play: on a trail in a stage where players are (any, if none is heard), at least six seconds of it
		// left, where no player is near enough to see it come
		std::set<int> places;
		for (auto & q : players) places.insert(q.first);
		std::vector<Trail *> fit;
		double total = 0;
		for (Trail & c : s_trails)
			if (Length(c) >= o_least && (b.home >= 0 ? c.place == b.home : places.empty() || places.count(c.place)))
				fit.push_back(&c), total += Length(c);
		if (fit.empty() && b.home < 0)
			for (Trail & c : s_trails)
				if (Length(c) >= o_least) fit.push_back(&c), total += Length(c);
		for (int tries = 0; tries < 400 && !fit.empty(); tries++) {
			double pick = Random01() * total;   // (a longer trail is chosen more often)
			Trail * c = fit.back();
			for (Trail * f : fit) {
				if (pick < Length(*f)) { c = f; break; }
				pick -= Length(*f);
			}
			double from = c->states.front().at + Random01() * std::max(0.0, Length(*c) - o_least * 0.75);
			size_t i = 0;
			while (i + 1 < c->states.size() && c->states[i + 1].at <= from) i++;
			if (!clear(c->place, c->states[i].state.position, 60)) continue;
			const float * p = c->states[i].state.position;
			if (c->place == o_aroundPlace && hypot(p[0] - o_around[0], p[2] - o_around[1]) > o_around[2]) continue;
			begin(c, i);
			t = c;
			break;
		}
		if (!t) b.until = now + 1;   // (nowhere out of sight yet: again in a second)
	}
	}
	if (!t && now < b.danceUntil) {
		s = b.danceAt;
		s.character = b.character;
		s.bones = 0;
		s.contact = 1;
		memset(s.move, 0, sizeof s.move);
		return;
	}
	if (!t) {   // out of play
		s.place = -1;
		s.bones = 0;
		s.contact = 1;   // (a body, as a player has: bots are met as players are)
		return;
	}
	s = t->states[b.at].state;
	// between this state of the trail and the next, as the time is: the trail has a player's states as they came, not
	// one for each of the bot's own
	if (b.at + 1 < t->states.size()) {
		const Recorded & a = t->states[b.at], & next = t->states[b.at + 1];
		double span = next.at - a.at, part = span > 0 ? (now - b.offset - a.at) / span : 0;
		if (span < 0.5 && part > 0 && Distance(a.state.position, next.state.position) < 100) {
			float f = (float)std::min(part, 1.0);
			for (int i = 0; i < 3; i++) {
				s.position[i] = a.state.position[i] + (next.state.position[i] - a.state.position[i]) * f;
				s.angles[i] = a.state.angles[i] + (int)((int16_t)(next.state.angles[i] - a.state.angles[i]) * f);
				s.root[i] = a.state.root[i] + (next.state.root[i] - a.state.root[i]) * f;
			}
			for (int bone = 0; bone < a.state.bones && bone < next.state.bones; bone++)
				for (int i = 0; i < 3; i++)
					s.rotation[bone][i] = (short)(a.state.rotation[bone][i] + (int)((int16_t)(next.state.rotation[bone][i] - a.state.rotation[bone][i]) * f));
		}
	}
	s.place = t->place;
	if (!o_same) s.character = b.character;
}

void Tick(Bot & b, double now) {
	if (b.step == Bot::WAITING) {
		if (now < b.startAt) return;
		// --grid: the first bot alone finds the player (with the others in, the server would send it only bots,
		// the nearest), then the others come
		if ((o_grid > 0 || o_crowd > 0) && b.index > 0 && !s_gridSet) { b.startAt = now + o_ramp * b.index; return; }
		if (!OpenSocket(b)) { Log("%s: could not open a port", b.name.c_str()); b.step = Bot::GONE; return; }
		Begin(b, now);
	}
	if (b.step == Bot::GONE) return;
	Receive(b, now);
	if (b.step == Bot::GONE) return;
	if (b.step == Bot::HELLO || b.step == Bot::JOINING) {
		if (now - b.sentAt > 0.5) {
			b.sentAt = now;
			if (b.step == Bot::HELLO) {
				uint8_t packet[HELLO_SIZE] = {};
				Header(packet, wire::HELLO, 0);
				memcpy(packet + HEADER, b.gamePublic, 32);
				SendRaw(b, packet, sizeof packet);
			} else {
				SendJoin(b);
			}
		}
		if (now - b.began > 10) { Log("%s: no answer from the server: trying again", b.name.c_str()); Begin(b, now); }
		return;
	}
	if (now - b.heard > 6) {
		Log("%s: the server has not been heard for six seconds: connecting again", b.name.c_str());
		s_ours.erase(b.slot);
		Begin(b, now);
		return;
	}
	if (now - b.stateAt >= 1.0 / 30) {
		b.stateAt = std::max(b.stateAt + 1.0 / 30, now - 0.1);
		Move(b, now);
		Writer w;
		b.mine.stamp = (uint32_t)(now * 1000);
		PutState(w, b.mine);
		Send(b, STATE, w);
	}
	if (o_chat > 0 && now >= b.chatAt) {
		if (b.chatAt > 0) b.unsaid.push_back({ ++b.said, LINES[(size_t)(Random01() * (sizeof LINES / sizeof LINES[0]))] });
		b.chatAt = now + o_chat * (0.5 + Random01());
	}
	if (now - b.statusAt >= 0.2) {
		b.statusAt = now;
		Writer w;
		w.u32(b.serverTime);
		w.u32(b.paintHave);
		w.u32(b.linesHave);
		w.u32(b.rosterHave);
		w.u8(0);   // no graffiti chosen
		PutChoice(w, Choice{});
		w.u8(0);   // in no gang
		w.u16((uint16_t)b.eventId), w.u8((uint8_t)b.wish), w.u8(b.lap), w.u16(b.section), w.u32(b.finished);
		w.u8(0);   // no sprays
		size_t n = std::min<size_t>(b.unsaid.size(), 2);
		w.u8((uint8_t)n);
		for (size_t i = 0; i < n; i++) {
			w.u16(b.unsaid[i].first);
			w.str(b.unsaid[i].second);
		}
		w.u32(b.itemsHave);
		w.u8(0);   // it takes no pickups and throws nothing
		Send(b, STATUS, w);
	}
}

void Leave(Bot & b) {
	if (b.step == Bot::IN || b.step == Bot::JOINING) {
		Writer w;
		w.str("");
		for (int i = 0; i < 2; i++) Send(b, BYE, w);
	}
	if (b.socket != INVALID_SOCKET) closesocket(b.socket);
	b.socket = INVALID_SOCKET;
	b.step = Bot::GONE;
}

void Stop(int) { s_stop = true; }

bool Lookup(const std::string & text) {
	std::string host = text;
	int port = DEFAULT_PORT;
	size_t colon = text.rfind(':');
	if (colon != std::string::npos) host = text.substr(0, colon), port = atoi(text.c_str() + colon + 1);
	addrinfo hints = {}, * found = nullptr;
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_DGRAM;
	if (getaddrinfo(host.c_str(), nullptr, &hints, &found) || !found) return false;
	s_server = *(sockaddr_in *)found->ai_addr;
	s_server.sin_port = htons((uint16_t)port);
	freeaddrinfo(found);
	return true;
}

int Usage() {
	fprintf(stderr,
	        "usage: netbots --server HOST[:PORT] [--key HEX] [--bots N | --each N [--places LIST]] [--name Bot | --names LIST] [--place N] [--follow NAME]\n"
	        "               [--record FILE | --replay FILE [--stagger SECONDS]] [--trails FILE] [--races FILE [--racers N]] [--eyes N] [--solid] [--same]\n"
	        "               [--chat SECONDS] [--ramp SECONDS] [--for SECONDS] [--seed TEXT]\n"
	        "(the comment at the top of tools/netbots.cpp says what each does)\n");
	return 2;
}

}  // namespace

int main(int argc, char ** argv) {
	for (int i = 1; i < argc; i++) {
		std::string option = argv[i];
		if (option == "--solid") { o_solid = true; continue; }
		if (option == "--same") { o_same = true; continue; }
		if (option == "--mix") continue;   // (random characters are the default now)
		if (i + 1 >= argc) return Usage();
		std::string value = argv[++i];
		if (option == "--server") o_server = value;
		else if (option == "--key") o_key = value;
		else if (option == "--bots") o_bots = std::max(1, std::min(MOST_PLAYERS, atoi(value.c_str())));
		else if (option == "--name") o_name = value;
		else if (option == "--seed") o_seed = value;
		else if (option == "--names") {
			for (size_t at = 0; at <= value.size();) {
				size_t end = std::min(value.find(',', at), value.size());
				if (end > at) o_names.push_back(value.substr(at, std::min(end - at, NAME_MAX)));
				at = end + 1;
			}
		}
		else if (option == "--place") o_place = atoi(value.c_str());
		else if (option == "--each") o_each = std::max(1, atoi(value.c_str()));
		else if (option == "--places") {
			s_places.clear();
			for (const char * at = value.c_str(); *at;) {
				char * end;
				long place = strtol(at, &end, 10);
				if (end == at) return Usage();
				s_places.push_back((int)place);
				at = *end == ',' ? end + 1 : end;
			}
		}
		else if (option == "--follow") o_follow = value;
		else if (option == "--record") o_record = value;
		else if (option == "--replay") o_replay = value;
		else if (option == "--stagger") o_stagger = atof(value.c_str());
		else if (option == "--speed") {}   // (the bots go at the players' speed now)
		else if (option == "--trails") o_trails = value;
		else if (option == "--races") o_races = value;
		else if (option == "--racers") o_racers = std::max(0, atoi(value.c_str()));
		else if (option == "--least") o_least = std::max(0.5, atof(value.c_str()));
		else if (option == "--eyes") o_eyes = std::max(0, std::min(8, atoi(value.c_str())));
		else if (option == "--chat") o_chat = atof(value.c_str());
		else if (option == "--ramp") o_ramp = std::max(0.0, atof(value.c_str()));
		else if (option == "--for") o_for = atof(value.c_str());
		else if (option == "--grid") o_grid = atof(value.c_str());
		else if (option == "--around") {
			if (sscanf(value.c_str(), "%d,%f,%f,%f", &o_aroundPlace, &o_around[0], &o_around[1], &o_around[2]) != 4) return Usage();
		}
		else if (option == "--train") o_train = atoi(value.c_str());
		else if (option == "--room") o_room = atoi(value.c_str());
		else if (option == "--crowd") o_crowd = std::max(20.0, atof(value.c_str()));
		else return Usage();
	}
	if (o_server.empty() || (!o_record.empty() && !o_replay.empty())) return Usage();
#ifdef _WIN32
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);
#endif
	if (!Lookup(o_server)) { fprintf(stderr, "netbots: the server's address could not be found: %s\n", o_server.c_str()); return 1; }
	if (!o_replay.empty() && !LoadRecording(o_replay)) { fprintf(stderr, "netbots: %s is not a recording\n", o_replay.c_str()); return 1; }
	if (!o_record.empty()) {
		s_recordFile = fopen(o_record.c_str(), "wb");
		if (!s_recordFile) { fprintf(stderr, "netbots: could not write %s\n", o_record.c_str()); return 1; }
		fwrite("J2RC", 1, 4, s_recordFile);
		uint32_t version = 1;
		fwrite(&version, 4, 1, s_recordFile);
		o_bots = 1;
		o_eyes = 0;
		if (o_name == "Bot") o_name = "Recorder";
	}
	signal(SIGINT, Stop);
	signal(SIGTERM, Stop);
	if (!o_replay.empty() || o_grid > 0 || o_crowd > 0) o_eyes = 0;
	if (s_places.empty()) {
		s_places.push_back(9000);
		for (int mission = 10; mission <= 75; mission += 5) s_places.push_back(9000 + mission);
	}
	if (o_each > 0) o_bots = std::min<int>(MOST_PLAYERS - o_eyes, o_each * (int)s_places.size());
	if (!o_trails.empty() && LoadTrails(o_trails)) Log("%zu trails, %.0f seconds of skating, from %s", s_trails.size(), s_kept, o_trails.c_str());

	if (!o_races.empty()) {
		if (!LoadRaces(o_races)) { fprintf(stderr, "netbots: %s has no races\n", o_races.c_str()); return 1; }
		Log("%zu runs to race, from %s", s_runs.size(), o_races.c_str());
	}

	s_bots.resize(o_bots + o_eyes);
	for (int i = 0; i < o_bots + o_eyes; i++) {
		Bot & b = s_bots[i];
		b.index = i;
		b.eye = i >= o_bots;
		if (o_each > 0 && !b.eye) b.home = s_places[(size_t)(i / o_each) % s_places.size()];
		b.hop = (size_t)std::max(0, i - o_bots) * s_places.size() / std::max(1, o_eyes);
		std::string suffix = b.eye ? " Eye " + std::to_string(i - o_bots + 1) : o_bots > 1 || o_record.empty() ? " " + std::to_string(i + 1) : "";
		b.name = !b.eye && (size_t)i < o_names.size() ? o_names[i] : o_name.substr(0, NAME_MAX - suffix.size()) + suffix;
		std::string who = o_seed + "/" + b.name;
		crypto_blake2b_keyed(b.painterSecret, 32, (const uint8_t *)"jet2 netbots", 12, (const uint8_t *)who.data(), who.size());
		b.startAt = i * o_ramp;
		if (i > 0 && i < o_train && !b.eye) b.leader = 0, b.lag = i * 0.7;
		b.character = (int)(Random01() * 24);
	}
	Log("%d %s to %s%s", o_bots, o_record.empty() ? "bots" : "recorder", o_server.c_str(),
	    !o_replay.empty() ? (" replaying " + o_replay + " (" + std::to_string(s_recording.size()) + " states)").c_str() : "");

	double roomAt = 20;
	double saveAt = 60, reportAt = 5, endAt = o_for > 0 ? o_for : 1e300, last = 0;
	size_t sentWas = 0, gotWas = 0, statesWas = 0;
	while (!s_stop && Now() < endAt) {
		double now = Now();
		Enter(now);
		for (Bot & b : s_bots) Tick(b, now);
		if (o_room > 0 && now >= roomAt) {
			// --room: by the list of who is here, as the first bot that is in has it
			roomAt = now + 3;
			const Bot * in = nullptr;
			int coming = 0;
			for (const Bot & b : s_bots) {
				if (b.step == Bot::IN && !in && b.rosterHave) in = &b;
				coming += b.step == Bot::WAITING || b.step == Bot::HELLO || b.step == Bot::JOINING;
			}
			int room = in ? MOST_PLAYERS - (int)in->roster.size() - coming : o_room;
			Bot * pick = nullptr;
			int each = std::max(1, o_each);
			if (room < o_room) {
				for (Bot & b : s_bots)
					if (b.step == Bot::IN && !b.eye && (!pick || b.index % each >= pick->index % each)) pick = &b;
				if (pick) {
					Log("%s leaves a player its place", pick->name.c_str());
					s_ours.erase(pick->slot);
					Leave(*pick);
					pick->gaveWay = true;
				}
			} else if (room > o_room) {
				for (Bot & b : s_bots)
					if (b.gaveWay && (!pick || b.index % each < pick->index % each)) pick = &b;
				if (pick) {
					pick->gaveWay = false;
					pick->step = Bot::WAITING;
					pick->startAt = now;
				}
			}
		}
		if (!o_trails.empty() && now >= saveAt) {
			SaveTrails(o_trails);
			saveAt = now + 60;
		}
		if (now >= reportAt) {
			double span = now - last;
			int in = 0;
			for (Bot & b : s_bots) in += b.step == Bot::IN && !b.eye;
			Log("%d of %d in; sent %.0f kbit/s, got %.0f kbit/s, %.0f states a second each%s", in, o_bots,
			    (s_sentBytes - sentWas) * 8 / span / 1000, (s_gotBytes - gotWas) * 8 / span / 1000,
			    in ? (s_gotStates - statesWas) / span / in : 0.0,
			    s_recordFile ? (", recorded " + std::to_string(s_recorded) + " states").c_str() :
			    o_replay.empty() ? (", " + std::to_string(s_trails.size()) + " trails, " + std::to_string((int)s_kept) + " seconds of skating").c_str() : "");
			sentWas = s_sentBytes, gotWas = s_gotBytes, statesWas = s_gotStates, last = now;
			reportAt = now + 5;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	for (Bot & b : s_bots) Leave(b);
	if (!o_trails.empty()) SaveTrails(o_trails);
	if (s_recordFile) {
		fclose(s_recordFile);
		Log("recorded %zu states (%.1f seconds) in %s", s_recorded, s_recordStart >= 0 ? Now() - s_recordStart : 0.0, o_record.c_str());
	}
	Log("left");
	return 0;
}
