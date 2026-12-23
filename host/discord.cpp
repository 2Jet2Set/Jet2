// Discord Rich Presence: the player's stage and event, the world's player count, and a Join button (HostNetJoin in
// host/online.cpp).
//
// Discord listens on a local pipe (discord-ipc-0 to -9). A message is two words, opcode and length, then JSON. A
// separate thread owns the pipe and retries every ten seconds if Discord isn't running.
//
// build.py sets DISCORD_APP, the application ID, from the discord= line of .local/online.txt. Without one there's no
// presence. JSRF_DISCORD overrides it for tests.
#include "host.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <algorithm>
#include <mutex>
#include <string>
#include <thread>
#include <chrono>
#include <windows.h>
#include "posix/sys.h"
#include "netwire.h"

#ifndef DISCORD_APP
#define DISCORD_APP ""
#endif

extern "C" int HostInStory(void);       // host/start.cpp
extern "C" int HostStagePiece(void);    // src/JSRF/Event/HostGlue.cpp
void HostWhere(int * chapter, int * mission, int * character);
extern "C" int HostNetPresence(char * state, int stateSize, char * secret, int secretSize, int * players, int * most, int * mission);   // host/online.cpp
extern "C" void HostNetJoin(const char * secret);
extern "C" void HostNetJoinStep(void);

#ifdef __ANDROID__
void HostDiscordFrame() {}
#else

namespace {

// Shared by the two threads. Never freed, since the pipe's thread may outlive the game's.
struct Shared {
	std::mutex lock;
	std::string activity, join;
};
Shared & s_shared = *new Shared;
std::string s_app;

std::string Json(const std::string & text) {
	std::string out;
	for (char c : text) {
		if (c == '"' || c == '\\') out += '\\';
		if ((unsigned char)c >= 0x20) out += c;
	}
	return out;
}
std::string Hex(const std::string & text) {
	std::string out;
	char two[3];
	for (unsigned char c : text) snprintf(two, sizeof two, "%02x", c), out += two;
	return out;
}
std::string Unhex(const std::string & hex) {
	std::string out;
	for (size_t i = 0; i + 1 < hex.size(); i += 2) out += (char)strtol(hex.substr(i, 2).c_str(), nullptr, 16);
	return out;
}

enum { OP_HANDSHAKE, OP_FRAME, OP_CLOSE, OP_PING, OP_PONG };

bool Tell(unsigned op, const std::string & json) {
	std::string packet(8, 0);
	unsigned words[2] = { op, (unsigned)json.size() };   // little-endian
	memcpy(&packet[0], words, 8);
	return sys::DiscordWrite((packet + json).data(), 8 + json.size());
}

// A key's string value. No escapes, since we don't need them.
std::string Value(const std::string & json, const char * key) {
	size_t at = json.find(std::string("\"") + key + "\"");
	if (at == std::string::npos) return "";
	at = json.find(':', at);
	size_t from = at == std::string::npos ? at : json.find('"', at), to = from == std::string::npos ? from : json.find('"', from + 1);
	return to == std::string::npos ? "" : json.substr(from + 1, to - from - 1);
}

void Thread() {
	std::string in, sent;
	bool ready = false;
	double sentAt = 0;
	unsigned nonce = 0;
	long long pid = GetCurrentProcessId();
	for (;;) {
		if (!sys::DiscordIsOpen()) {
			in.clear(), sent.clear(), ready = false;
			if (!sys::DiscordOpen() || !Tell(OP_HANDSHAKE, "{\"v\":1,\"client_id\":\"" + s_app + "\"}")) {
				sys::DiscordClose();
				std::this_thread::sleep_for(std::chrono::seconds(10));
				continue;
			}
		}
		char data[4096];
		int got = sys::DiscordRead(data, sizeof data);
		bool ok = got >= 0;
		if (got > 0) in.append(data, got);
		while (ok && in.size() >= 8) {
			unsigned words[2];
			memcpy(words, in.data(), 8);
			if (words[1] > 1 << 20) { ok = false; break; }
			if (in.size() < 8 + (size_t)words[1]) break;
			std::string json = in.substr(8, words[1]);
			in.erase(0, 8 + (size_t)words[1]);
			if (words[0] == OP_PING) ok = Tell(OP_PONG, json);
			else if (words[0] == OP_CLOSE) {
				static std::string last;   // once: with nobody logged in, Discord closes every connection
				if (json != last) HostLog("discord: closed by Discord: %s", json.c_str());
				last = json;
				ok = false;
			} else if (words[0] == OP_FRAME && Value(json, "evt") == "READY") {
				HostLog("discord: connected");
				ready = true;
				ok = Tell(OP_FRAME, "{\"nonce\":\"" + std::to_string(++nonce) + "\",\"cmd\":\"SUBSCRIBE\",\"evt\":\"ACTIVITY_JOIN\"}");
			} else if (words[0] == OP_FRAME && Value(json, "evt") == "ACTIVITY_JOIN") {
				std::lock_guard<std::mutex> guard(s_shared.lock);
				s_shared.join = Unhex(Value(json, "secret"));
			} else if (words[0] == OP_FRAME && Value(json, "evt") == "ERROR") {
				HostLog("discord: %s", json.c_str());
			}
		}
		// Discord allows 5 updates in 20 seconds
		if (ok && ready && HostSeconds() - sentAt >= 4) {
			std::string activity;
			{
				std::lock_guard<std::mutex> guard(s_shared.lock);
				activity = s_shared.activity;
			}
			if (!activity.empty() && activity != sent) {
				ok = Tell(OP_FRAME, "{\"nonce\":\"" + std::to_string(++nonce) + "\",\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" +
				                           std::to_string(pid) + ",\"activity\":" + activity + "}}");
				sent = activity, sentAt = HostSeconds();
			}
		}
		if (!ok) {
			sys::DiscordClose();
			std::this_thread::sleep_for(std::chrono::seconds(10));
		} else {
			std::this_thread::sleep_for(std::chrono::milliseconds(250));
		}
	}
}

std::string Named(const char * name) {
	std::string text = name;
	if (!text.empty()) text[0] = (char)toupper((unsigned char)text[0]);
	return text;
}
// WORLD_STAGE has the story's stages in the same order as the map's pieces (HostStagePiece)
std::string PieceName(int piece) {
	if (piece == 22) return Named(wire::WORLD_STAGE[0].name);
	if (piece >= 0 && piece < 14) return Named(wire::WORLD_STAGE[wire::WORLD_STAGE_FIRST + piece].name);
	return "";
}

}  // namespace

// Called once a frame (host/device.cpp)
void HostDiscordFrame() {
	static int state;   // 0: not started; 1: on; -1: no application ID
	static double next;
	static long long began;
	if (state == 0) {
		const char * app = getenv("JSRF_DISCORD");
		s_app = app ? app : DISCORD_APP;
		for (char c : s_app)
			if (c < '0' || c > '9') s_app.clear();
		state = s_app.empty() ? -1 : 1;
		if (state < 0) return;
		began = (long long)time(nullptr);
		std::thread(Thread).detach();
	}
	if (state < 0) return;
	HostNetJoinStep();
	double now = HostSeconds();
	if (now < next) return;
	next = now + 1;
	std::string join;
	{
		std::lock_guard<std::mutex> guard(s_shared.lock);
		join.swap(s_shared.join);
	}
	if (!join.empty()) HostNetJoin(join.c_str());

	// line 1 is where the player is, line 2 what they're doing
	char doing[64] = "", secret[200] = "";
	int players = 0, most = 0, mission = -1, chapter = 0, storyMission = 0, character = 0;
	std::string details, state2, party;
	if (HostNetPresence(doing, sizeof doing, secret, sizeof secret, &players, &most, &mission)) {
		for (int i = 0; i < wire::WORLD_STAGES; i++)
			if (wire::WORLD_STAGE[i].mission == mission) details = Named(wire::WORLD_STAGE[i].name);
		if (wire::RaceOfMission(mission) >= 0) details = Named(wire::RACES[wire::RaceOfMission(mission)].name);
		if (details.empty() && HostInStory()) details = PieceName(HostStagePiece());
		if (details.empty()) details = "In the world";
		state2 = doing;
		// the party is the world. Its ID must not be the join secret.
		party = ",\"party\":{\"id\":\"world-" + Hex(strchr(secret, '@') ? strchr(secret, '@') + 1 : "") + "\",\"size\":[" + std::to_string(players) + "," +
		        std::to_string(most) + "]},\"secrets\":{\"join\":\"" + Hex(secret) + "\"}";
	} else if (HostInStory()) {
		HostWhere(&chapter, &storyMission, &character);
		details = PieceName(HostStagePiece());
		if (chapter >= 1 && chapter <= 8) state2 = "Story, chapter " + std::to_string(chapter);
		if (details.empty()) details = state2.empty() ? "Playing" : state2, state2.clear();
	} else {
		details = "At the title";
	}
	std::string activity = "{\"details\":\"" + Json(details) + "\"";
	if (!state2.empty()) activity += ",\"state\":\"" + Json(state2) + "\"";
	activity += ",\"timestamps\":{\"start\":" + std::to_string(began) + "}" + party + ",\"instance\":" + (party.empty() ? "false" : "true") + "}";
	std::lock_guard<std::mutex> guard(s_shared.lock);
	s_shared.activity = activity;
}

#endif
