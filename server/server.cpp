// jet2-server: the online world. One program on one machine the internet can reach; every player's game connects to
// it, and it is the world they share: who is where, what they say, and who sprayed which mark of every tag, and for which of
// the three gangs (host/netwire.h). It needs none of the game's files.
//
//     jet2-server [--port 52277] [--name "Tokyo-to"] [--motd "text"] [--players 64] [--data jet2-world]
//     jet2-server --command "who" [--data jet2-world]      (a command to the one running with that data folder)
//
// What it keeps, in the data folder: its key (server.key: a game may be told its public half to check it is talking
// to this server), the world's graffiti (world.dat: who owns each mark, for which gang, and each painter's choice of graffiti, saved
// every minute and when it stops), the pictures players drew (pictures/), the story's save of each player who has one
// (saves/, a file by the painter's key, and the one before it as .old), and two lists it reads again every minute:
// bans.txt (a painter's key or an address a line) and admins.txt (a painter's key a line; the log names each player's
// key as they join). Its console takes commands (help lists them); so does the chat of an admin, as lines that begin
// with '/'.
//
// How a player is sent the others: those in the same stage as them, nearest first, at most wire::SHOWN of them. The
// nearest eight are sent 30 times a second, the next eight 10 times and the rest 5 times, so that a crowd costs what a
// few players do. Everything else is sent as it changes, numbered, and sent again until the game says it has it.
// See host/netwire.h for the packets.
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
typedef int socklen_t;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#ifdef __linux__
#include <sys/random.h>
#endif
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <algorithm>
#include <cmath>
#include <atomic>
#include <chrono>
#include <deque>
#include <list>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "../host/netwire.h"

using namespace wire;
namespace fs = std::filesystem;

// ---- the machine ----------------------------------------------------------------------------------------------------
static double Now() {
	static const auto start = std::chrono::steady_clock::now();
	return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

static void Log(const char * format, ...) {
	char text[1024];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof text, format, args);
	va_end(args);
	time_t t = time(nullptr);
	char when[32];
	strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", localtime(&t));
	printf("%s  %s\n", when, text);
	fflush(stdout);
}

static bool RandomBytes(void * out, size_t n) {
#ifdef _WIN32
	return BCryptGenRandom(nullptr, (PUCHAR)out, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
#elif defined(__APPLE__)
	arc4random_buf(out, n);   // (a Mac runs the tests' server: tools/nettest.py)
	return true;
#else
	uint8_t * p = (uint8_t *)out;
	while (n > 0) {
		ssize_t got = getrandom(p, n, 0);
		if (got <= 0) return false;
		p += got;
		n -= (size_t)got;
	}
	return true;
#endif
}

static bool SameAddress(const sockaddr_in & a, const sockaddr_in & b) {
	return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

static std::string IpText(const sockaddr_in & a) {
	char ip[32] = "?";
	inet_ntop(AF_INET, &a.sin_addr, ip, sizeof ip);
	return ip;
}

static std::string Lower(std::string s) {
	for (char & c : s) c = (char)tolower((unsigned char)c);
	return s;
}

// ---- settings and the world's files ---------------------------------------------------------------------------------
static int s_port = DEFAULT_PORT, s_most = MOST_PLAYERS;
static std::string s_name = "Tokyo-to", s_motd;
static fs::path s_data = "jet2-world";
static SOCKET s_socket = INVALID_SOCKET;
static uint8_t s_lastingSecret[32], s_lastingPublic[32];
static std::atomic<bool> s_stop;

static bool ReadFile(const fs::path & path, std::vector<uint8_t> & out) {
	FILE * f = fopen(path.string().c_str(), "rb");
	if (!f) return false;
	out.clear();
	uint8_t buffer[65536];
	size_t n;
	while ((n = fread(buffer, 1, sizeof buffer, f)) > 0) out.insert(out.end(), buffer, buffer + n);
	fclose(f);
	return true;
}

// Written whole or not at all: to a file beside it, then put in its place
static bool WriteFile(const fs::path & path, const void * data, size_t size) {
	fs::path temporary = path;
	temporary += ".new";
	FILE * f = fopen(temporary.string().c_str(), "wb");
	if (!f) return false;
	bool ok = fwrite(data, 1, size, f) == size;
	ok &= fclose(f) == 0;
	std::error_code error;
	if (ok) fs::rename(temporary, path, error);
	return ok && !error;
}

static std::vector<std::string> Lines(const fs::path & path) {
	std::vector<std::string> lines;
	std::vector<uint8_t> bytes;
	if (!ReadFile(path, bytes)) return lines;
	std::string all(bytes.begin(), bytes.end()), line;
	for (char c : all) {
		if (c == '\n') { lines.push_back(line); line.clear(); }
		else if (c != '\r') line += c;
	}
	if (!line.empty()) lines.push_back(line);
	return lines;
}

static void AddLine(const fs::path & path, const std::string & line) {
	if (FILE * f = fopen(path.string().c_str(), "ab")) {
		fprintf(f, "%s\n", line.c_str());
		fclose(f);
	}
}

// ---- painters and the world's graffiti ------------------------------------------------------------------------------
// A painter is a player as the world knows them for good, by a hash of the secret their game keeps (PainterKey): the
// marks they sprayed stay theirs, drawn with their graffiti, when they have gone. Ids are 1 to 65535.
struct Painter {
	uint8_t key[16];
	uint8_t persona;             // which of their game's players of the world this is (netwire.h's PERSONAS)
	std::string name;
	int gang;                    // the one they are in, or were when last here
	bool known[GANGS + 1];       // in each gang (0: in none), whether their choice of graffiti is known yet,
	Choice choice[GANGS + 1];    // and it: what they sprayed for a gang keeps its look when they join another
	uint64_t seen;       // when they were last here (seconds since 1970)
	uint32_t wins;       // the races they have won (netwire.h's Reputation)
	uint32_t colour;     // what their name is written in in the chat: COLOURED and its red, green and blue; 0: none yet
	Account account;     // their cash and what they bought with it
	int marks;           // how many marks of the world are theirs
};
static std::vector<Painter> s_painters(1);   // [0]: nobody
struct Paint { uint16_t owner[PAINT_MARKS]; uint8_t gang[PAINT_MARKS]; uint32_t revision; };
static Paint s_paint[PAINT_TAGS];
static uint32_t s_paintRevision;
static bool s_dirty;

static int PainterOf(const uint8_t key[16], int persona) {
	for (size_t id = 1; id < s_painters.size(); id++)
		if (!memcmp(s_painters[id].key, key, 16) && s_painters[id].persona == persona) return (int)id;
	return 0;
}

static bool Online(int painter);

// A painter's id for this key: theirs, or a new one; when all are taken, the one of a painter who has no mark left
// and was here longest ago
static int NewPainter(const uint8_t key[16], int persona, const std::string & name) {
	int id = PainterOf(key, persona);
	if (id) return id;
	if (s_painters.size() < 65536) {
		s_painters.push_back({});
		id = (int)s_painters.size() - 1;
	} else {
		for (size_t p = 1; p < s_painters.size(); p++)
			if (!s_painters[p].marks && !Online((int)p) && (!id || s_painters[p].seen < s_painters[id].seen)) id = (int)p;
		if (!id) return 0;
	}
	Painter & p = s_painters[id];
	p = {};
	memcpy(p.key, key, 16);
	p.persona = (uint8_t)persona;
	p.name = name;
	static const char * cash = getenv("JET2_CASH");   // (a test: what a new player has)
	p.account.cash = cash ? (uint32_t)atoi(cash) : CASH_START;
	s_dirty = true;
	return id;
}

// ---- the names' colours ----
// Each painter's name is written in a colour of their own in the chat: one made for them when they first come, or
// the one they ask for (/color RED GREEN BLUE). No two painters' are alike: a colour is not had while another's is
// within COLOUR_APART of it in all of red, green and blue. A player's own other painters (their game's other players
// of the world, of the same key) are not another's: a player's are all one colour, the first one's or the one asked for.
const uint32_t COLOURED = 0x01000000;
const int COLOUR_APART = 5;
static uint32_t RandomNumber();
static uint32_t s_rosterRevision = 1;   // the list of players, which has the names' colours too
static int ColourTaken(uint32_t colour, int but) {   // the painter whose colour is too near it, or 0
	for (size_t id = 1; id < s_painters.size(); id++) {
		uint32_t other = s_painters[id].colour;
		if ((int)id == but || !other || (but && !memcmp(s_painters[id].key, s_painters[but].key, 16))) continue;
		bool alike = true;
		for (int shift = 0; shift < 24; shift += 8) alike &= abs((int)(colour >> shift & 255) - (int)(other >> shift & 255)) <= COLOUR_APART;
		if (alike) return (int)id;
	}
	return 0;
}
// A colour nobody has: a full one of any hue, more or less pale
static uint32_t FreeColour(int painter) {
	uint32_t colour = 0xFFFFFF;
	for (int tries = 0; tries < 1000; tries++) {
		uint32_t random = RandomNumber();
		int hue = (int)(random % 1530), least = (int)(random >> 16 & 127), part[3];
		for (int i = 0; i < 3; i++) {   // (red, green and blue are the same wave round the hues, a third apart)
			int at = (hue + 510 * i) % 1530;
			int full = at < 255 ? at : at < 765 ? 255 : at < 1020 ? 1020 - at : 0;
			part[i] = least + full * (255 - least) / 255;
		}
		colour = (uint32_t)(part[0] << 16 | part[1] << 8 | part[2]);
		if (!ColourTaken(colour, painter)) break;
	}
	return COLOURED | colour;
}
static std::string ColourText(uint32_t colour) {
	return std::to_string(colour >> 16 & 255) + " " + std::to_string(colour >> 8 & 255) + " " + std::to_string(colour & 255);
}
// /color: what theirs is; /color RED GREEN BLUE: that one, if it reads and nobody's is near it; /color random: another
static std::string Colour(int painter, const std::string & words) {
	Painter & p = s_painters[painter];
	const std::string usage = "/color RED GREEN BLUE, each 0 to 255, or /color random.";
	if (words.empty()) return "Your name's colour is " + ColourText(p.colour) + ". " + usage;
	uint32_t colour = 0;
	if (Lower(words) == "random") colour = FreeColour(painter);
	else {
		int part[3], count = 0;
		size_t at = 0;
		while (at < words.size()) {
			size_t end = words.find_first_of(" ,", at);
			if (end == std::string::npos) end = words.size();
			std::string number = words.substr(at, end - at);
			at = end + 1;
			if (number.empty()) continue;
			if (count == 3 || number.size() > 3 || number.find_first_not_of("0123456789") != std::string::npos || atoi(number.c_str()) > 255) return usage;
			part[count++] = atoi(number.c_str());
		}
		if (count != 3) return usage;
		colour = COLOURED | (uint32_t)(part[0] << 16 | part[1] << 8 | part[2]);
		int other = ColourTaken(colour, painter);
		if (other) {
			// where it is too near: whose colour, what that is, and how far one of the three has to go to be clear of it
			uint32_t theirs = s_painters[other].colour;
			std::string clear;
			static const char * const names[] = { "red", "green", "blue" };
			for (int i = 0; i < 3; i++) {
				int at = (int)(theirs >> (16 - 8 * i) & 255), low = at - COLOUR_APART - 1, high = at + COLOUR_APART + 1;
				clear += std::string(i ? ", or " : "") + names[i] + " " + (low >= 0 ? std::to_string(low) + " or less" : "") + (low >= 0 && high <= 255 ? " or " : "") + (high <= 255 ? std::to_string(high) + " or more" : "");
			}
			return ColourText(colour) + " is too near the colour of " + s_painters[other].name + ", " + ColourText(theirs) + ": all three are within " + std::to_string(COLOUR_APART) + " of theirs. Make it " + clear + ".";
		}
	}
	for (Painter & each : s_painters)   // (all of this player's, [0] never: its key is nobody's)
		if (&each != &s_painters[0] && !memcmp(each.key, p.key, 16)) each.colour = colour;
	s_dirty = true;
	s_rosterRevision++;   // (the others' games have it with the list of players)
	return "Your name's colour is " + ColourText(colour) + " now.";
}

static void Painted(int tag, int mark, int painter) {
	uint16_t & owner = s_paint[tag].owner[mark];
	uint8_t & gang = s_paint[tag].gang[mark];
	if (owner == painter && gang == s_painters[painter].gang) return;
	bool theirs = owner && gang == s_painters[painter].gang;   // (their gang's already)
	if (owner && owner < s_painters.size()) s_painters[owner].marks--;
	owner = (uint16_t)painter;
	gang = (uint8_t)s_painters[painter].gang;
	s_painters[painter].marks++;
	// a tag made all their gang's pays whoever sprayed the mark that did it: CASH_MARK for each of its marks, which is
	// the cans it takes (netwire.h's cash). Nothing for a part of one.
	bool whole = !theirs;
	for (int m = 0; m < MarksOf(tag) && whole; m++) whole = s_paint[tag].owner[m] && s_paint[tag].gang[m] == gang;
	// (and not to the same painter for the same tag again within TAG_PAYS seconds: two who spray a wall over by turns
	// are paid for it once each)
	static std::map<uint32_t, uint64_t> paid;
	static const char * again = getenv("JET2_TAG_PAYS");   // (a test: the seconds)
	uint64_t today = (uint64_t)time(nullptr), wait = again ? (uint64_t)atoi(again) : 60;
	uint64_t & last = paid[(uint32_t)painter << 16 | (uint32_t)tag];
	if (whole && today - last >= wait) {
		last = today;
		s_painters[painter].account.cash = std::min<uint32_t>(s_painters[painter].account.cash + CASH_MARK * (uint32_t)MarksOf(tag), CASH_MOST);
	}
	s_paint[tag].revision = ++s_paintRevision;
	s_dirty = true;
}

// world.dat: "J2W1", a version, the paint revision; each tag's revision, owners and gangs; the painters
// (a world of another version is put aside, and a new one begun)
const uint32_t WORLD = 5;

static void SaveWorld() {
	std::vector<uint8_t> out;
	auto put = [&](const void * p, size_t n) { out.insert(out.end(), (const uint8_t *)p, (const uint8_t *)p + n); };
	auto u32 = [&](uint32_t v) { put(&v, 4); };
	put("J2W1", 4);
	u32(WORLD);
	u32(s_paintRevision);
	for (const Paint & p : s_paint) {
		u32(p.revision);
		put(p.owner, sizeof p.owner);
		put(p.gang, sizeof p.gang);
	}
	u32((uint32_t)s_painters.size() - 1);
	for (size_t id = 1; id < s_painters.size(); id++) {
		const Painter & p = s_painters[id];
		put(p.key, 16);
		uint8_t n = (uint8_t)p.name.size();
		put(&n, 1);
		put(p.name.data(), n);
		uint8_t gang = (uint8_t)p.gang;
		put(&gang, 1);
		put(&p.persona, 1);
		for (int g = 0; g <= GANGS; g++) {
			uint8_t known = p.known[g];
			put(&known, 1);
			put(&p.choice[g].custom, 1);
			put(p.choice[g].tag, SIZES);
			put(p.choice[g].hash, sizeof p.choice[g].hash);
		}
		put(&p.seen, 8);
		u32(p.wins);
		u32(p.account.cash);
		u32(p.account.characters);
		put(p.account.tags, sizeof p.account.tags);
	}
	// (after everything a server before the names' colours reads: a world.dat of either is the other's too)
	for (size_t id = 1; id < s_painters.size(); id++) u32(s_painters[id].colour);
	if (WriteFile(s_data / "world.dat", out.data(), out.size())) s_dirty = false;
	else Log("could not write %s", (s_data / "world.dat").string().c_str());
}

static void LoadWorld() {
	std::vector<uint8_t> in;
	if (!ReadFile(s_data / "world.dat", in)) return;
	Reader r{ in.data(), in.size() };
	char magic[4];
	r.bytes(magic, 4);
	uint32_t version = memcmp(magic, "J2W1", 4) ? 0 : r.u32();
	if (version != WORLD) {
		std::error_code error;
		fs::rename(s_data / "world.dat", s_data / "world.old", error);
		Log("world.dat is not a world of this version: a new one is begun, and it is kept as world.old");
		return;
	}
	s_paintRevision = r.u32();
	for (Paint & p : s_paint) {
		p.revision = r.u32();
		r.bytes(p.owner, sizeof p.owner);
		r.bytes(p.gang, sizeof p.gang);
		for (uint8_t & gang : p.gang) gang = gang > GANGS ? 0 : gang;
	}
	uint32_t count = r.u32();
	if (!r.ok || count > 65535) { Log("world.dat is damaged: a new world is begun"); memset(s_paint, 0, sizeof s_paint); s_paintRevision = 0; return; }
	for (uint32_t i = 0; i < count && r.ok; i++) {
		Painter p = {};
		r.bytes(p.key, 16);
		p.name = r.str();
		p.gang = std::min<int>(r.u8(), GANGS);
		p.persona = (uint8_t)std::min<int>(r.u8(), PERSONAS - 1);
		for (int g = 0; g <= GANGS; g++) {
			p.known[g] = r.u8() != 0;
			p.choice[g].custom = r.u8() & (CHOSEN | 31);
			r.bytes(p.choice[g].tag, SIZES);
			r.bytes(p.choice[g].hash, sizeof p.choice[g].hash);
		}
		p.seen = r.u64();
		p.wins = r.u32();
		p.account.cash = std::min(r.u32(), CASH_MOST);
		p.account.characters = r.u32();
		r.bytes(p.account.tags, sizeof p.account.tags);
		// a gang's own character, bought while they were sold, is its gang's alone now: what it cost is given back
		for (int character = 0; character < CHARACTERS; character++)
			if (GangOfCharacter(character) && (p.account.characters >> character & 1)) {
				p.account.characters &= ~(1u << character);
				p.account.cash = (uint32_t)std::min<uint64_t>((uint64_t)p.account.cash + GANG_PAID[GangOfCharacter(character)], CASH_MOST);
				Log("%s is given back $%u for character %d, which is its gang's alone now", p.name.c_str(), GANG_PAID[GangOfCharacter(character)], character);
				s_dirty = true;
			}
		s_painters.push_back(p);
	}
	if (r.ok && r.left >= 4 * (size_t)count)   // the names' colours, which a world of before them has none of
		for (size_t id = 1; id < s_painters.size(); id++) {
			uint32_t colour = r.u32();
			s_painters[id].colour = colour & COLOURED ? colour & (COLOURED | 0xFFFFFF) : 0;
		}
	for (Paint & p : s_paint)
		for (uint16_t & owner : p.owner) {
			if (owner >= s_painters.size()) owner = 0;
			if (&owner - p.owner >= MarksOf((int)(&p - s_paint))) owner = 0;   // (no mark of the world: a save point's, once shared)
			if (owner) s_painters[owner].marks++;
		}
	Log("the world: %u painters, revision %u of its graffiti", (unsigned)s_painters.size() - 1, s_paintRevision);
}

// ---- pictures -------------------------------------------------------------------------------------------------------
// The pictures players drew, in pictures/ as "size-hash", each exactly its size's length. A picture a painter's choice
// names and the server lacks is fetched from that painter's game, a piece at a time, and kept once whole and of its
// hash. Nothing here looks inside one: games copy it into a texture as it is.
struct Picture {
	int size;
	uint64_t hash;
	bool whole;
	std::vector<uint8_t> bytes;
	std::vector<double> asked;   // each piece: when it was last asked for; -1 once here
	size_t missing;
	int painter;                 // whose game it is fetched from
	double used;
};
static std::deque<Picture> s_pictures;   // in memory: those being fetched, and those used lately

static fs::path PicturePath(int size, uint64_t hash) {
	char name[40];
	snprintf(name, sizeof name, "%d-%016llx", size, (unsigned long long)hash);
	return s_data / "pictures" / name;
}

static Picture * FindPicture(int size, uint64_t hash, bool load) {
	for (Picture & p : s_pictures)
		if (p.size == size && p.hash == hash) return &p;
	if (!load) return nullptr;
	std::vector<uint8_t> bytes;
	if (!ReadFile(PicturePath(size, hash), bytes) || bytes.size() != PICTURE[size]) return nullptr;
	while (s_pictures.size() >= 64) {   // the one used longest ago that is whole makes room
		size_t oldest = s_pictures.size();
		for (size_t i = 0; i < s_pictures.size(); i++)
			if (s_pictures[i].whole && (oldest == s_pictures.size() || s_pictures[i].used < s_pictures[oldest].used)) oldest = i;
		if (oldest == s_pictures.size()) break;
		s_pictures.erase(s_pictures.begin() + oldest);
	}
	s_pictures.push_back({ size, hash, true, std::move(bytes), {}, 0, 0, Now() });
	return &s_pictures.back();
}

// The pictures no painter who owns a mark, or is here, names: removed
static void SweepPictures() {
	std::set<std::string> named;
	for (size_t id = 1; id < s_painters.size(); id++) {
		const Painter & p = s_painters[id];
		if (!p.marks && !Online((int)id)) continue;
		for (const Choice & choice : p.choice)
			for (int size = 0; size < SIZES; size++)
				if (choice.custom >> size & 1) named.insert(PicturePath(size, choice.hash[size]).filename().string());
	}
	std::error_code error;
	for (auto & entry : fs::directory_iterator(s_data / "pictures", error)) {
		std::string name = entry.path().filename().string();
		if (!named.count(name) && name.find(".new") == std::string::npos) fs::remove(entry.path(), error);
	}
}

// ---- the things of a race -------------------------------------------------------------------------------------------
// What a player did with a pickup, a bomb or a mine (netwire.h's Item) is numbered and sent to the others who are in
// the same place, for a few seconds: one that comes later than that is of no use to anybody.
struct Did { uint32_t number; double at; int place, slot; Item item; };
static std::deque<Did> s_items;
static uint32_t s_itemNumber;

// ---- chat -----------------------------------------------------------------------------------------------------------
// Every line said, and every notice of a player who came or went, is numbered; a game says the number it has
// everything up to, and is sent the lines after it.
struct Line { uint32_t number; uint8_t kind; std::string name, text; uint32_t colour; uint16_t event; };   // event: the event's whose news it is, which nobody of another event is told (0: everyone's)   // colour: a said line's name's (the painter's), 0: none   // kind 0: said; 1: a notice; 2: an admin's announcement (say), which a game writes large across the picture (one before 0.9.11 shows it as a notice)
static std::deque<Line> s_lines;
static uint32_t s_lineNumber;

static uint16_t SayingOf();   // the event that is being dealt with (below), 0 none
static void Say(uint8_t kind, const std::string & name, const std::string & text, uint32_t colour = 0) {
	s_lines.push_back({ ++s_lineNumber, kind, name, text, colour, kind == 1 ? SayingOf() : (uint16_t)0 });
	while (s_lines.size() > 100) s_lines.pop_front();
	Log("%s%s%s", name.c_str(), name.empty() ? "" : ": ", text.c_str());
}

// ---- players --------------------------------------------------------------------------------------------------------
struct Pending { sockaddr_in address; uint32_t session; Link link; uint8_t game[32]; uint8_t welcome[HEADER + 80]; size_t size; double at; double second; int packets; };   // (second, packets: the packets of the second being counted, of a session that sends its story's save)
static std::deque<Pending> s_pending;

struct Player {
	int slot;                    // 1 to 64, theirs while they are here
	Link link;
	sockaddr_in address;
	int painter;
	std::string name;
	bool admin;
	bool bot;                    // a game that says it is netbots: the others draw it as a plain model
	double heard, joined, stated;
	double second; int packets;  // the packets of the second being counted
	GhostState state;
	uint32_t sprayed;            // the number of their last spray taken
	uint16_t said;               // and of their last line
	uint32_t paintHave, linesHave, rosterHave;
	uint32_t itemsHave;          // the last of the others' doings with the race's things they were sent
	uint16_t itemed;             // the number of their own last taken
	double items = 0, itemAt = 0;
	double sprays, sprayAt, lines, lineAt, pieces, pieceAt, choicesAsked, choiceAt, gangs, gangAt;
	double updated, piecesAsked;
	uint32_t echo;               // the time of theirs they last sent
	double ping = 9;             // how long an answer of theirs takes at best, in seconds (of late)
	uint16_t eventId;            // the event these are of: whether they are in it,
	bool racing;
	uint16_t toldFull = 0;       // the event they were told is full
	uint16_t told = 0; int quiet = 0;   // the event their game was told of last, and how many times since that it is over
	uint8_t lap;                 // how far they have come in it
	uint16_t section;
	uint32_t finished;           // and their time, once they are done
	double there;                // when they were last in its arena
	float gone = 0, goneFrom[3] = {};   // how far they have gone in it, and where that was last measured
	float paint = 0, paintMost = 0;   // a Tagger's Tag: the frames of paint their back still takes, of how many (0: not sprayed yet)
	double sprayedAt = 0, out = 0;    // when they last sprayed a back, and when theirs was full (0: they are in)
};
static std::vector<Player> s_players;
static std::vector<uint8_t> s_banned;        // painters' keys, 16 bytes each
static std::vector<uint32_t> s_bannedIps;
static std::vector<uint8_t> s_admins;

static bool Online(int painter) {
	for (const Player & p : s_players)
		if (p.painter == painter) return true;
	return false;
}

static bool Listed(const std::vector<uint8_t> & list, const uint8_t key[16]) {
	for (size_t i = 0; i + 16 <= list.size(); i += 16)
		if (!memcmp(&list[i], key, 16)) return true;
	return false;
}

static void ReadLists() {
	s_banned.clear();
	s_bannedIps.clear();
	s_admins.clear();
	for (const std::string & line : Lines(s_data / "bans.txt")) {
		uint8_t key[16];
		in_addr ip;
		std::string word = line.substr(0, line.find(' '));
		if (FromHex(word, key, 16)) s_banned.insert(s_banned.end(), key, key + 16);
		else if (inet_pton(AF_INET, word.c_str(), &ip) == 1) s_bannedIps.push_back(ip.s_addr);
	}
	for (const std::string & line : Lines(s_data / "admins.txt")) {
		uint8_t key[16];
		if (FromHex(line.substr(0, line.find(' ')), key, 16)) s_admins.insert(s_admins.end(), key, key + 16);
	}
	for (Player & p : s_players) p.admin = Listed(s_admins, s_painters[p.painter].key);
}

static void SendSealed(Link & link, const sockaddr_in & to, Type type, const Writer & w) {
	if (w.full) return;
	uint8_t packet[MAX_PACKET];
	size_t size = Seal(link, packet, type, w.data, w.size);
	sendto(s_socket, (const char *)packet, (int)size, 0, (const sockaddr *)&to, sizeof to);
}

static void Send(Player & p, Type type, const Writer & w) { SendSealed(p.link, p.address, type, w); }
static void SendSealedTo(Player & p, Type type, const Writer & w) { Send(p, type, w); }

static void Notice(Player & p, const std::string & text) {
	Writer w;
	w.str(text);
	for (int i = 0; i < 2; i++) Send(p, NOTICE, w);
}

static void Remove(size_t index, const std::string & why, bool tell) {
	Player & p = s_players[index];
	if (tell) {
		Writer w;
		w.str(why);
		for (int i = 0; i < 3; i++) Send(p, BYE, w);
	}
	s_painters[p.painter].seen = (uint64_t)time(nullptr);
	Say(1, "", p.name + " left" + (why.empty() ? "." : " (" + why + ")."));
	s_players.erase(s_players.begin() + index);
	s_rosterRevision++;
	s_dirty = true;
}

static Player * FindPlayer(const std::string & who) {
	for (Player & p : s_players)
		if (Lower(p.name) == Lower(who) || std::to_string(p.slot) == who) return &p;
	return nullptr;
}

// Where a player joining begins: the stage with the most players in it (chapter 9's own stages; bots, which are in
// every stage, are not counted), or the Garage
static int StartPlace() {
	std::map<int, int> count;
	for (const Player & p : s_players) {
		if (p.bot) continue;
		int number = p.state.place % 1000;
		if (p.state.place / 1000 == 9 && number > 0 && number < 94 && number % 5 == 0) count[p.state.place]++;
	}
	int best = 9000, most = 0;
	for (auto & c : count)
		if (c.second > most) best = c.first, most = c.second;
	return best;
}

// A name nobody here has: theirs, or theirs with a number
static std::string FreeName(std::string name, const Player * self) {
	auto taken = [&](const std::string & n) {
		for (const Player & p : s_players)
			if (&p != self && Lower(p.name) == Lower(n)) return true;
		return false;
	};
	if (!taken(name)) return name;
	for (int n = 2;; n++) {
		std::string suffix = " " + std::to_string(n);
		std::string tried = name.substr(0, NAME_MAX - suffix.size()) + suffix;
		if (!taken(tried)) return tried;
	}
}

static bool Allowed(double & count, double & at, double rate, double now) {
	count = std::min(std::max(rate * 2, 2.0), count + (now - at) * rate);
	at = now;
	if (count < 1) return false;
	count -= 1;
	return true;
}

// ---- events (netwire.h) ----------------------------------------------------------------------------------------------
// An event's session: its racers, in the order every game has them, the moment its tick 0 is and the tick it begins
// at; and every racer's pads from tick 0. The racers are those in the event as its travel begins (each game comes to
// the track with all of them in it); the clock is set as the count begins (timed).
// A racer's pads are theirs however late they come, while they are here: the others' games wait for them. Only one
// who left, or whose game has not been heard for a while, has the pad before again (fills: which ticks; filled: how
// many), and their own game is told, so that a game that comes back plays what the rest saw.
struct RaceSession { uint16_t id = 0; bool on = false, timed = false; double zero = 0; uint32_t go = 0; std::vector<int> slots;
                std::vector<uint8_t> characters;                         // each racer's, as they were when the racers were fixed
                std::vector<std::vector<RacePad>> pads;
                std::vector<std::vector<std::pair<uint32_t, uint32_t>>> fills;
                std::vector<uint32_t> filled;
                std::vector<std::map<uint32_t, RacePad>> ahead;          // of each racer's own, come out of order
                std::vector<std::vector<uint32_t>> sent;                 // to each racer's game, how far each racer's were sent
                std::vector<unsigned> answers;
                std::vector<double> heard;                               // when each racer's game last asked (RacePads)
                struct Asked { uint32_t stamp = 0, theirs = 0, has[RACE_MOST] = {}; };
                std::vector<Asked> asked; };                             // what each racer's game said it has, as it last asked

// An event: a race or a Tagger's Tag. Several may be on at once, each in a place of its own and each player in one at
// the most. s_event is the one being dealt with: whatever asks of an event asks of it (On sets it)
struct Event {
	EventPhase phase = EVENT_NONE;
	uint16_t id = 0;
	int race = 0;
	std::string by;
	int byPainter = 0;
	double until = 0, began = 0;
	bool one = false;
	int kind = 0, place = 0, laps = 0;   // kind: EVENT_RACE or EVENT_TAG, played in the mission place of chapter 9; laps: a race's
	uint32_t stake = 0;                   // the bet on it, and the painters in it
	std::map<int, uint32_t> bets;         // each painter in the bet, and what they put in: the stake once they match it
	int began_with = 0, downed = 0;       // the players a race began with; those of them who are out of it since (they died in it, left its track or left the server)
	double tagSeconds = 0;                // a Tagger's Tag's time
	RaceSession session;
};
static std::list<Event> s_events;
static Event s_noEvent;                   // (no event: what is asked of it is that nothing is on)
static Event * s_event = &s_noEvent;
static uint16_t s_eventNumber;
struct On {
	Event * was;
	explicit On(Event * e) : was(s_event) { s_event = e ? e : &s_noEvent; }
	~On() { s_event = was; }
};
static uint16_t SayingOf() { return s_event->phase != EVENT_NONE ? s_event->id : 0; }
static Event * EventById(uint16_t id) {
	for (Event & e : s_events)
		if (e.phase != EVENT_NONE && e.id == id) return &e;
	return nullptr;
}
static const char * EventName() { return s_event->kind == EVENT_TAG ? "Tagger's Tag" : "City Rush"; }

static bool InEvent(const Player & p) { return s_event->phase != EVENT_NONE && p.racing && p.eventId == s_event->id; }
static Event * EventOf(const Player & p) { return p.racing ? EventById(p.eventId) : nullptr; }   // the event a player is in

// An event begins: a new one, which s_event is from then on; or why it does not (a player in one already)
static std::string NewEvent(Player * by) {
	if (by && EventOf(*by)) return "You are in an event already.";
	s_events.emplace_back();
	s_event = &s_events.back();
	s_eventNumber = (uint16_t)(s_eventNumber + 1 ? s_eventNumber + 1 : 1);
	s_event->id = s_eventNumber;
	s_event->by = by ? by->name : "The server";
	s_event->byPainter = by ? by->painter : 0;
	return "";
}
// Whether another event is on in a place
static bool PlaceTaken(int place) {
	for (const Event & e : s_events)
		if (e.phase != EVENT_NONE && e.place == place) return true;
	return false;
}

// What a back has left in a Tagger's Tag, in thousandths
static int Left(const Player & p) { return p.paintMost > 0 ? (int)(1000.0f * p.paint / p.paintMost + 0.5f) : 1000; }

static std::vector<Player *> Racers() {
	std::vector<Player *> racers;
	for (Player & p : s_players)
		if (InEvent(p)) racers.push_back(&p);
	std::stable_sort(racers.begin(), racers.end(), [](Player * a, Player * b) {
		if (s_event->kind == EVENT_TAG) {   // those still in, the most paint left first; then those out, the last out first
			if ((a->out == 0) != (b->out == 0)) return a->out == 0;
			return a->out == 0 ? Left(*a) > Left(*b) : a->out > b->out;
		}
		if (!a->finished != !b->finished) return a->finished != 0;
		if (a->finished) return a->finished < b->finished;
		if (a->lap != b->lap) return a->lap > b->lap;
		return a->section > b->section;
	});
	return racers;
}

// A race with as many players as it has places: nobody else can join it
static bool Full() { return (int)Racers().size() >= RACE_MOST; }

static std::string Clock(uint32_t ms) {
	char text[32];
	snprintf(text, sizeof text, "%u:%02u.%02u", ms / 60000, ms / 1000 % 60, ms / 10 % 100);
	return text;
}

// ---- a race session (netwire.h) ----
static void RaceBegin(double now) {
	if (s_event->session.on && !s_event->session.timed && s_event->session.id == s_event->id) {   // (the racers are known: RaceRoster)
		s_event->session.zero = now + RACE_ZERO_MS / 1000.0;
		s_event->session.go = (uint32_t)((s_event->until - s_event->session.zero) * RACE_RATE + 0.5);
		s_event->session.timed = true;
		Log("the race session of %d racers begins: the race at tick %u", (int)s_event->session.slots.size(), s_event->session.go);
		return;
	}
	s_event->session.on = false;
	s_event->session.slots.clear();
	for (Player & p : s_players)
		if (InEvent(p) && !p.bot) s_event->session.slots.push_back(p.slot);
	std::sort(s_event->session.slots.begin(), s_event->session.slots.end());
	if (s_event->session.slots.empty() || (int)s_event->session.slots.size() > RACE_MOST) return;
	s_event->session.characters.clear();
	for (int slot : s_event->session.slots)
		for (Player & p : s_players)
			if (p.slot == slot) s_event->session.characters.push_back(p.state.character);

	s_event->session.id = s_event->id;
	s_event->session.zero = now + RACE_ZERO_MS / 1000.0;
	s_event->session.go = (uint32_t)((s_event->until - s_event->session.zero) * RACE_RATE + 0.5);
	s_event->session.pads.assign(s_event->session.slots.size(), {});
	s_event->session.fills.assign(s_event->session.slots.size(), {});
	s_event->session.filled.assign(s_event->session.slots.size(), 0);
	s_event->session.ahead.assign(s_event->session.slots.size(), {});
	s_event->session.sent.assign(s_event->session.slots.size(), std::vector<uint32_t>(s_event->session.slots.size(), 0));
	s_event->session.answers.assign(s_event->session.slots.size(), 0);
	s_event->session.heard.assign(s_event->session.slots.size(), now);
	s_event->session.asked.assign(s_event->session.slots.size(), {});
	s_event->session.on = s_event->session.timed = true;
	Log("a race session of %d racers begins: the race at tick %u", (int)s_event->session.slots.size(), s_event->session.go);
}
// The travel begins: the racers are those in the race now, and the clock is not set yet
static void RaceRoster(double now) {
	s_event->session.on = false;
	RaceBegin(now);
	s_event->session.timed = false;
	s_event->session.go = 0xFFFFFFFF;
}

static void SendSealedTo(Player & p, Type type, const Writer & w);
static void RaceAnswer(Player & p, int mine);
const double RACE_QUIET = 0.5;   // a racer whose game has not asked for so many seconds is not here, for now (RacePads)
static void RacePads(Player & p, Reader & r, double now) {
	uint16_t id = r.u16();
	On on(EventById(id));
	uint32_t stamp = r.u32();   // (given back: the game reckons how long its question took)
	int n = r.u8();
	if (!r.ok || !s_event->session.on || id != s_event->session.id || s_event->id != id || s_event->phase < EVENT_TRAVEL || s_event->phase > EVENT_RESULTS
	    || (n != 0 && n != (int)s_event->session.slots.size())) return;   // (0: a game that does not know the racers yet)
	uint32_t has[RACE_MOST] = {};
	for (int i = 0; i < n; i++) has[i] = r.u32();
	n = (int)s_event->session.slots.size();
	int mine = -1;
	for (int i = 0; i < n; i++)
		if (s_event->session.slots[i] == p.slot) mine = i;
	if (!r.ok || mine < 0) return;
	uint32_t theirs = r.u32();   // (how far the game knows the server has its own)
	if (!s_event->session.timed) {   // the travel: who the racers are, and no more
		Writer w;
		w.u16(id), w.u32(0), w.u32(0), w.u32(stamp), w.u32(0xFFFFFFFF), w.u8((uint8_t)n);
		for (size_t i = 0; i < s_event->session.slots.size(); i++) w.u8((uint8_t)s_event->session.slots[i]), w.u8(s_event->session.characters[i]);
		w.u32(0), w.u8(0), w.u8(0);
		SendSealedTo(p, RACEPADS, w);
		return;
	}
	// A racer who is here and heard from has their own pads, however late they come: the others' games guess so far
	// past them and then wait, and nothing the late one pressed is put aside for a guess of the server's (it was: their
	// game was made to play the pad before over again, and its player saw their racer do what they had not done). One
	// whose game has not asked for RACE_QUIET seconds, or who is not in the event any more (they left the server, or
	// its arena), has them filled RACE_LATE ticks ahead of the clock: the others' games, which guess no further than a
	// few ticks past what they have of everyone's, are not held back by one who is not there (they waited on each tick
	// of the server's filling, and played at a few frames a second until the event's end). Theirs are their last pad
	// while they may come back, as their own game fills them; nothing pressed, the stick let go, once they are gone. A
	// racer heard again is filled no further ahead, and theirs are taken again from the tick after the fills.
	s_event->session.heard[mine] = now;
	double ticksNow = (Now() - s_event->session.zero) * RACE_RATE;
	for (int i = 0; i < n; i++) {
		std::vector<RacePad> & pads = s_event->session.pads[i];
		bool gone = true;
		for (const Player & q : s_players)
			if (q.slot == s_event->session.slots[i] && InEvent(q)) gone = false;
		bool quiet = now - s_event->session.heard[i] > RACE_QUIET;
		if (!gone && !quiet) continue;
		double want = ticksNow + RACE_LATE;
		if (want <= (double)pads.size()) continue;
		uint32_t to = (uint32_t)want;
		s_event->session.filled[i] += to - (uint32_t)pads.size();
		auto & fills = s_event->session.fills[i];
		if (!fills.empty() && fills.back().second == pads.size()) fills.back().second = to;
		else fills.push_back({ (uint32_t)pads.size(), to });
		pads.resize(to, gone || pads.empty() ? RacePad{} : pads.back());
	}
	size_t had = s_event->session.pads[mine].size();
	GetPads(r, s_event->session.pads[mine], 0, true, s_event->session.ahead[mine]);
	RaceSession::Asked & asked = s_event->session.asked[mine];
	asked.stamp = stamp, asked.theirs = theirs;
	memcpy(asked.has, has, sizeof asked.has);
	RaceAnswer(p, mine);
	// the racer's new pads go on to the others now, not as each next asks: as each last said it has the racers'
	// (what was lost of it, sent again with the next); the time asked of a question given back is theirs of before,
	// which says nothing new of how long an answer takes and is passed over (host/online.cpp keeps the least)
	if (s_event->session.pads[mine].size() > had)
		for (int i = 0; i < n; i++) {
			if (i == mine) continue;
			for (Player & q : s_players)
				if (q.slot == s_event->session.slots[i] && InEvent(q) && s_event->session.asked[i].stamp && now - s_event->session.heard[i] <= RACE_QUIET) RaceAnswer(q, i);
		}
}
// The answer to a racer's game (RACEPAD): the server's clock, the racers, how far the server has its own pads and
// which of them it filled, and the others' pads it was not sent yet
static void RaceAnswer(Player & p, int mine) {
	int n = (int)s_event->session.slots.size();
	const RaceSession::Asked & asked = s_event->session.asked[mine];
	uint32_t stamp = asked.stamp, theirs = asked.theirs;
	const uint32_t * has = asked.has;
	Writer w;
	w.u16(s_event->session.id);
	double ticks = (Now() - s_event->session.zero) * RACE_RATE;   // (as it is this moment, not as the loop's turn began)
	w.u32((uint32_t)(int32_t)floor(ticks));
	w.u32((uint32_t)((ticks - floor(ticks)) * 65536));
	w.u32(stamp);
	w.u32(s_event->session.go);
	w.u8((uint8_t)n);
	for (int i = 0; i < n; i++) w.u8((uint8_t)s_event->session.slots[i]), w.u8(s_event->session.characters[i]);
	w.u32((uint32_t)s_event->session.pads[mine].size());
	{   // the ticks of its own that were filled, of those it does not know of
		const auto & fills = s_event->session.fills[mine];
		size_t first = 0;
		while (first < fills.size() && fills[first].second <= theirs) first++;
		int count = (int)std::min<size_t>(fills.size() - first, 8);
		w.u8((uint8_t)count);
		for (int i = 0; i < count; i++) w.u32(fills[first + i].first), w.u32(fills[first + i].second);
	}
	size_t streamsAt = w.size;
	w.u8(0);
	int streams = 0;
	bool whole = s_event->session.answers[mine]++ % RACE_WHOLE == 0;
	for (int k = 0; k < n; k++) {
		int i = (int)((s_event->session.answers[mine] + k) % n);   // (not the same racers first every time, if there is not the room for all)
		uint32_t & sent = s_event->session.sent[mine][i];
		uint32_t from = whole || sent < has[i] ? has[i] : std::max(has[i], sent > (uint32_t)RACE_AGAIN ? sent - RACE_AGAIN : 0);
		if (i == mine || from >= s_event->session.pads[i].size()) continue;
		if (w.room() < 64) break;
		w.u8((uint8_t)i);
		sent = std::max(sent, PutPads(w, s_event->session.pads[i], 0, from, whole ? 12 : 24));
		streams++;
	}
	w.data[streamsAt] = (uint8_t)streams;
	SendSealedTo(p, RACEPADS, w);
}

// The log's line of a session as it ends: each racer's pads the server filled (they had left, or their game was not
// heard), of the ticks there were
static void SessionReport() {
	RaceSession & session = s_event->session;
	if (!session.on || !session.timed || session.id != s_event->id || session.pads.empty()) return;
	std::string line;
	for (size_t i = 0; i < session.slots.size(); i++) {
		std::string name = "slot " + std::to_string(session.slots[i]);
		for (const Player & p : s_players)
			if (p.slot == session.slots[i]) name = p.name;
		line += (i ? ", " : "") + name + " " + std::to_string(i < session.filled.size() ? session.filled[i] : 0) + " filled of " + std::to_string(session.pads[i].size());
	}
	Log("the %s session is over: %s", EventName(), line.c_str());
}

static void Phase(EventPhase phase, double seconds, double now) {
	if (phase != EVENT_TRAVEL && phase != EVENT_COUNT && phase != EVENT_PLAY && phase != EVENT_RESULTS) SessionReport();
	s_event->phase = phase;
	s_event->until = now + seconds;
	if (phase == EVENT_TRAVEL) RaceRoster(now);
	if (phase == EVENT_COUNT) RaceBegin(now);
	if (phase != EVENT_TRAVEL && phase != EVENT_COUNT && phase != EVENT_PLAY && phase != EVENT_RESULTS) s_event->session.on = false;   // (through the results: the racers are every machine's until they go back)
}

static uint32_t RandomNumber() {
	uint32_t value = 0;
	RandomBytes(&value, sizeof value);
	return value;
}

static std::string StartRace(const std::string & which, Player * by, double now) {
	On on(nullptr);
	if (by && EventOf(*by)) return "You are in an event already.";
	// "/race", "/race chuo", "/race 5", "/race chuo 5": the track by its word, or any; and how many laps, LAPS_USUAL
	// where it is not said
	std::string track = which.substr(0, which.find(' ')), number = which.find(' ') == std::string::npos ? "" : which.substr(which.find(' ') + 1);
	if (!track.empty() && track.find_first_not_of("0123456789") == std::string::npos && number.empty()) number = track, track = "";
	int laps = number.empty() ? LAPS_USUAL : number.size() == 1 && number[0] >= '1' && number[0] <= '0' + LAPS_MOST ? number[0] - '0' : 0;
	std::vector<int> any;
	int race = -1;
	std::string words;
	for (int i = 0; i < RACE_COUNT; i++) {
		if (track == RACES[i].key) race = i;
		if ((RACES[i].laps > 1 || number.empty() || laps == 1) && !PlaceTaken(RACES[i].mission)) any.push_back(i);   // (laps asked for: a track that comes round)
		words += std::string(i ? ", " : "") + RACES[i].key;
	}
	if (track.empty() && any.empty()) return "Every track has a City Rush on.";
	if (track.empty()) race = any[RandomNumber() % any.size()];
	if (race < 0 || !laps) return "/race, /race TRACK, /race LAPS or /race TRACK LAPS, 1 to " + std::to_string(LAPS_MOST) + " laps. The tracks: " + words + ".";
	if (RACES[race].laps == 1) {
		if (!number.empty() && laps > 1) return std::string(RACES[race].name) + " runs from one end to the other: it is one lap.";
		laps = 1;
	}
	if (PlaceTaken(RACES[race].mission)) return std::string("There is a City Rush at ") + RACES[race].name + " already.";
	NewEvent(by);
	s_event->laps = laps;
	s_event->kind = EVENT_RACE;
	s_event->place = RACES[race].mission;
	s_event->race = race;
	if (by) { by->racing = true; by->eventId = s_event->id; by->lap = 0; by->section = 0; by->finished = 0; by->there = 0; }
	static const char * gather = getenv("JET2_GATHER");   // (a test: the seconds to join)
	Phase(EVENT_GATHER, gather ? atof(gather) : 30, now);
	Say(1, "", s_event->by + " started a City Rush at " + RACES[race].name + ", " + std::to_string(laps) + (laps == 1 ? " lap." : " laps."));
	return "";
}

// How far a racer has gone (RACE_IDLE), as their game's states come: in steps of ten units, so that one who stands and
// sways goes nowhere; and no more than a hundred for one step, for one who is put somewhere else
static void Goes(Player & p) {
	On on(EventOf(p));
	if (s_event->phase != EVENT_PLAY || !InEvent(p) || p.state.place != 9000 + s_event->place) return;
	float x = p.state.position[0] - p.goneFrom[0], y = p.state.position[1] - p.goneFrom[1], z = p.state.position[2] - p.goneFrom[2];
	float step = std::sqrt(x * x + y * y + z * z);
	if (!(step >= 10)) return;
	p.gone += std::min(step, 100.0f);
	memcpy(p.goneFrom, p.state.position, sizeof p.goneFrom);
}

// ---- cash (netwire.h) ----
static void Pay(int painter, uint32_t cash) {
	Account & a = s_painters[painter].account;
	a.cash = std::min<uint64_t>((uint64_t)a.cash + cash, CASH_MOST);
	s_dirty = true;
}

// An event's prizes (netwire.h's RacePrize), to the players who stayed to its end, the best first. In a Tagger's Tag
// everyone has a place, by how long they were in; two who drew are both second, and one whom all the others left (left)
// has what one who did not finish a race has
static void PayPrizes(const std::vector<Player *> & racers, bool draw = false, bool left = false) {
	bool tag = s_event->kind == EVENT_TAG;
	int players = 0, laps = tag ? TAG_LAPS : s_event->laps, rest = 0, unfinished = 0;
	for (Player * p : racers) players += !p->bot && p->gone >= RACE_IDLE;
	if (!tag) players += s_event->downed;   // (whoever outlived the others raced them)
	std::string prizes;
	auto add = [&](const std::string & text) { prizes += (prizes.empty() ? "" : ", ") + text; };
	for (size_t i = 0; i < racers.size(); i++) {
		Player * p = racers[i];
		if (p->bot || p->gone < RACE_IDLE) continue;
		int place = tag ? (left ? 0 : draw && i == 0 ? 2 : (int)i + 1) : p->finished ? (int)i + 1 : 0;
		uint32_t prize = RacePrize(place, players < 2, laps);
		Pay(p->painter, prize);
		if (place >= 1 && place <= 3) add(p->name + " $" + std::to_string(prize));
		else (place ? rest : unfinished)++;
	}
	if (rest) add("$" + std::to_string(RacePrize(4, false, laps)) + (tag ? " to everyone else" : " to everyone else who finished"));
	if (unfinished) add("$" + std::to_string(RacePrize(0, false, laps)) + (tag ? " for taking part" : " to everyone who did not finish"));
	if (!prizes.empty()) Say(1, "", "The prizes: " + prizes + ".");
}

// A painter in the bet as it stands: who put in its stake (one who put in less is in it until the gathering ends:
// SettleStake)
static bool InBet(int painter) {
	auto found = s_event->bets.find(painter);
	return found != s_event->bets.end() && found->second >= s_event->stake;
}
static size_t Matched() {
	size_t n = 0;
	for (auto & b : s_event->bets) n += b.second >= s_event->stake;
	return n;
}

// The stakes go back: the event came to nothing, or the bet did
static void RefundBets(bool say) {
	for (auto & b : s_event->bets) Pay(b.first, b.second);
	if (say && !s_event->bets.empty()) Say(1, "", "The bet is off: the stakes are returned.");
	s_event->bets.clear();
	s_event->stake = 0;
}

// An event is over: the pot is for the one who did best of those who bet (racers: best first). A race is theirs who
// finished it; a Tagger's Tag is nobody's when the two best of them stand alike
static void SettleBets(const std::vector<Player *> & racers) {
	if (s_event->bets.empty()) return;
	Player * best = nullptr;
	bool tie = false;
	for (Player * p : racers) {
		if (!InBet(p->painter) || (s_event->kind == EVENT_RACE && !p->finished)) continue;
		if (!best) best = p;
		else if (s_event->kind == EVENT_TAG && p->out == 0 && best->out == 0 && Left(*p) == Left(*best)) tie = true;
	}
	if (s_event->bets.size() < 2 || !best || tie) { RefundBets(true); return; }
	uint32_t pot = 0;
	for (auto & b : s_event->bets) pot += b.second;
	Pay(best->painter, pot);
	Say(1, "", best->name + " wins the bet: $" + std::to_string(pot) + ".");
	s_event->bets.clear();
	s_event->stake = 0;
}

// The gathering is over: the stake is the most that two of them put in (a raise nobody matched falls back to the stake
// before it), and each gets back what they put in past it; one who put in less than it gets theirs back, out of the bet
static void SettleStake() {
	if (s_event->bets.empty()) return;
	uint32_t most = 0, next = 0;
	for (auto & b : s_event->bets)
		if (b.second > most) next = most, most = b.second;
		else if (b.second > next) next = b.second;
	uint32_t stake = s_event->bets.size() < 2 ? most : next;
	bool fell = stake < s_event->stake;
	for (auto it = s_event->bets.begin(); it != s_event->bets.end();) {
		if (it->second > stake) Pay(it->first, it->second - stake), it->second = stake;
		if (it->second < stake) Pay(it->first, it->second), it = s_event->bets.erase(it);
		else ++it;
	}
	s_event->stake = stake;
	if (fell) Say(1, "", "Nobody matched the raise: the bet is $" + std::to_string(stake) + ", the pot $" + std::to_string(stake * (uint32_t)s_event->bets.size()) + ".");
}

// /bet 200 opens the bet of an event that is gathering, and raises it when it is more than the stake: with less than
// BET_AGAIN seconds of the gathering left, it has BET_AGAIN again. /bet matches the stake. Each puts in what they had not
// yet, and whoever bets is in the event
static std::string Bet(Player & p, const std::string & words) {
	Event * e = EventOf(p);
	for (Event & other : s_events)
		if (!e && other.phase == EVENT_GATHER) e = &other;
	On on(e);
	if (s_event->phase != EVENT_GATHER) return "Bets are placed while an event is gathering: start one (/race, /tag), then /bet AMOUNT.";
	const double BET_AGAIN = 10;
	Account & account = s_painters[p.painter].account;
	bool number = !words.empty() && words.size() <= 7 && words.find_first_not_of("0123456789") == std::string::npos && atoi(words.c_str()) >= 1;
	if (!words.empty() && !number) return "/bet AMOUNT: you have $" + std::to_string(account.cash) + ".";
	if (s_event->bets.empty() && !number) return "/bet AMOUNT: you have $" + std::to_string(account.cash) + ".";
	uint32_t asked = number ? (uint32_t)atoi(words.c_str()) : 0;
	bool raise = asked > s_event->stake && !s_event->bets.empty();
	uint32_t stake = s_event->bets.empty() || raise ? asked : s_event->stake;
	uint32_t paid = s_event->bets.count(p.painter) ? s_event->bets[p.painter] : 0;
	if (paid >= stake) return "You are in the bet already: /bet MORE raises it.";
	if (account.cash < stake - paid) return "The bet is $" + std::to_string(stake) + ": you have $" + std::to_string(account.cash) + (paid ? " more." : ".");
	if (!(p.racing && p.eventId == s_event->id)) {
		if (Full()) return std::string("The ") + EventName() + " is full.";
		p.racing = true, p.eventId = s_event->id;
		p.lap = 0, p.section = 0, p.finished = 0, p.there = 0;
	}
	account.cash -= stake - paid;
	s_dirty = true;
	bool first = s_event->bets.empty();
	s_event->stake = stake;
	s_event->bets[p.painter] = stake;
	if (raise && s_event->until - Now() < BET_AGAIN) s_event->until = Now() + BET_AGAIN;
	if (first) Say(1, "", p.name + " bets $" + std::to_string(stake) + " on themselves: /bet to match it.");
	else if (raise) Say(1, "", p.name + " raises the bet to $" + std::to_string(stake) + ": /bet to match it.");
	else Say(1, "", p.name + " is in the bet: the pot is $" + std::to_string(stake * (uint32_t)Matched()) + ".");
	return "";
}

// What a player buys (ITEM_BUY): a character, or a graffiti
static void Buy(Player & p, int kind, int which) {
	Painter & painter = s_painters[p.painter];
	Account & a = painter.account;
	uint32_t price = 0;
	if (kind == BUY_CHARACTER && which < CHARACTERS && !OwnsCharacter(a, which, painter.gang)) price = (uint32_t)CharacterPrice(which);
	else if (kind == BUY_TAG && which < BOARD_TAGS && !OwnsTag(a, which, painter.gang)) price = (uint32_t)TagPrice(which);
	if (!price || a.cash < price) return;
	a.cash -= price;
	if (kind == BUY_CHARACTER) a.characters |= 1u << which;
	else a.tags[which >> 3] |= (uint8_t)(1 << (which & 7));
	s_dirty = true;
	Log("%s bought %s %d for $%u, and has $%u", p.name.c_str(), kind == BUY_CHARACTER ? "character" : "graffiti", which, price, a.cash);
}

// /tag [STAGE]: a Tagger's Tag in a stage of the world
// The stages a Tagger's Tag is played in: the world's own but the Garage (netwire.h's WORLD_STAGE)
static const WorldStage * const s_tagStages = WORLD_STAGE + WORLD_STAGE_FIRST;

// tag [STAGE]: in a stage named, or one at random
static std::string StartTag(const std::string & words, Player * by, double now) {
	On on(nullptr);
	if (by && EventOf(*by)) return "You are in an event already.";
	std::string first = Lower(words.substr(0, words.find(' ')));
	const int count = WORLD_STAGES - WORLD_STAGE_FIRST;
	int stage = -1;
	for (int i = 0; i < count; i++)
		if (first == s_tagStages[i].word) stage = i;
	if (stage < 0 && !first.empty()) {
		std::string usage = "/tag, or /tag STAGE: ";
		for (int i = 0; i < count; i++) usage += std::string(i ? ", " : "") + s_tagStages[i].word;
		return usage;
	}
	if (stage >= 0 && PlaceTaken(s_tagStages[stage].tag)) return std::string("There is a Tagger's Tag in ") + s_tagStages[stage].name + " already.";
	if (stage < 0) {
		std::vector<int> free;
		for (int i = 0; i < count; i++)
			if (!PlaceTaken(s_tagStages[i].tag)) free.push_back(i);
		if (free.empty()) return "Every stage has a Tagger's Tag on.";
		stage = free[RandomNumber() % (uint32_t)free.size()];
	}
	int place = s_tagStages[stage].tag;
	static const char * seconds = getenv("JET2_TAG_SECONDS");   // (a test: how long it is played)
	NewEvent(by);
	s_event->tagSeconds = seconds ? atof(seconds) : 60.0 * TAG_MINUTES;
	s_event->kind = EVENT_TAG;
	s_event->place = place;
	s_event->race = 0;
	if (by) { by->racing = true; by->eventId = s_event->id; by->lap = 0; by->section = 0; by->finished = 0; by->there = 0; }
	static const char * gather = getenv("JET2_GATHER");
	Phase(EVENT_GATHER, gather ? atof(gather) : 30, now);
	Say(1, "", s_event->by + " started a Tagger's Tag in " + s_tagStages[stage].name + ".");
	return "";
}

// A player says they sprayed the tag on another's back: so many frames of paint, of the so many that back takes (which
// the first to spray it says: its character's, as that game has it). No more than a player sprays in the time since
// they last said so. The back that is full is out, and whoever filled it has put them out.
static void Tagged(Player & by, int slot, float sprayed, float most, double now) {
	On on(EventOf(by));
	if (s_event->phase != EVENT_PLAY || s_event->kind != EVENT_TAG || !InEvent(by) || by.out != 0 || by.slot == slot) return;
	if (!(sprayed > 0) || !(most >= 30 && most <= 3600)) { Log("%s: a spray of %g of %g is not counted", by.name.c_str(), sprayed, most); return; }
	// (in a session every game has the same sprays to the frame, and says its own racer's as they are)
	if (!(s_event->session.on && s_event->session.id == s_event->id)) sprayed = std::min(sprayed, (float)std::min(60.0, (now - by.sprayedAt) * 90 + 6));
	by.sprayedAt = now;
	for (Player & victim : s_players) {
		if (victim.slot != slot || !InEvent(victim) || victim.out != 0 || victim.state.place != by.state.place) continue;
		if (victim.paintMost == 0) victim.paintMost = victim.paint = most;
		victim.paint -= sprayed;
		if (getenv("JET2_TAG_LOG")) Log("%s sprayed %.0f off %s: %.0f of %.0f left", by.name.c_str(), sprayed, victim.name.c_str(), victim.paint, victim.paintMost);
		if (victim.paint >= 1) continue;   // (less than a frame of it: none)
		victim.paint = 0;
		victim.out = now;
		if (by.lap < 255) by.lap++;
		Say(1, "", by.name + " tagged " + victim.name + " out.");
	}
}

static void EventTickOne(double now);
static void EventTick(double now) {
	for (auto it = s_events.begin(); it != s_events.end();) {
		On on(&*it);
		EventTickOne(now);
		if (it->phase == EVENT_NONE) SessionReport(), RefundBets(true), it = s_events.erase(it);
		else ++it;
	}
}
static void EventTickOne(double now) {
	if (s_event->phase == EVENT_NONE) {
		RefundBets(true);   // (an event that ended without results: called off, or nobody left in it)
		return;
	}
	// (a Tagger's Tag that is a session is in a stage of its own, which those of the world who are in that stage are
	// not in: its players' games say so by the place, 10000 and the mission)
	int place = 9000 + s_event->place;
	for (Player & p : s_players) {
		if (!InEvent(p)) continue;
		if (p.state.place == place && now - p.stated < 2) p.there = now;
		// one who left the arena in the middle of it (or never came) is out of it. But not one who was tagged out of
		// a Tagger's Tag, whose game takes them back to the world: they keep their place in it, and its prize
		if (s_event->phase >= EVENT_COUNT && now - p.there > 3 && !(s_event->kind == EVENT_TAG && p.out != 0)) p.racing = false;
	}
	std::vector<Player *> racers = Racers();
	if (racers.empty()) {
		Say(1, "", std::string("The ") + EventName() + (s_event->phase == EVENT_GATHER ? " is off: nobody is in." : " is over."));
		s_event->phase = EVENT_NONE;
		return;
	}
	bool all = true, done = true, any = false;
	for (Player * p : racers) {
		all &= p->there > 0 && now - p->there < 1;
		done &= p->finished != 0;
		any |= p->finished != 0;
	}
	switch (s_event->phase) {
	case EVENT_GATHER:
		if (now >= s_event->until) SettleStake(), Phase(EVENT_TRAVEL, 40, now);
		break;
	case EVENT_TRAVEL:
		if (!all && now < s_event->until) break;
		for (Player * p : racers)
			if (p->there == 0) p->racing = false;   // (they did not make it)
		racers = Racers();
		if (s_event->kind == EVENT_TAG && racers.size() < 2) {
			Say(1, "", "The Tagger's Tag is off: it takes two.");
			for (Player * p : racers) p->racing = false;
			s_event->phase = EVENT_NONE;
			return;
		}
		Phase(EVENT_COUNT, 6, now);
		break;
	case EVENT_COUNT:
		if (now < s_event->until) break;
		Phase(EVENT_PLAY, s_event->kind == EVENT_TAG ? s_event->tagSeconds : std::max(480, 160 * s_event->laps), now);
		for (Player * p : racers) p->lap = 0, p->section = 0, p->paint = p->paintMost = 0, p->sprayedAt = 0, p->out = 0, p->gone = 0, memcpy(p->goneFrom, p->state.position, sizeof p->goneFrom);
		s_event->began = now;
		s_event->one = false;
		s_event->downed = 0, s_event->began_with = 0;
		for (Player * p : racers) s_event->began_with += !p->bot;
		// (and those of its session who left since the travel: the players it was fixed with. A race whose others
		// left in the count was a race of one, which went on until its time was up)
		if (s_event->session.on && s_event->session.id == s_event->id) s_event->began_with = std::max(s_event->began_with, (int)s_event->session.slots.size());
		break;
	case EVENT_PLAY:
		if (s_event->kind == EVENT_TAG) {
			// until one is left in, or the time is up: then the one whose back has the most left (racers: best first)
			int in = 0;
			for (Player * p : racers) in += p->out == 0;
			if (in >= 2 && now < s_event->until) break;
			if (racers.size() < 2 && !racers[0]->lap) Say(1, "", "The Tagger's Tag is over: the others left."), PayPrizes(racers, false, true);
			else if (in >= 2 && Left(*racers[1]) == Left(*racers[0]))
				Say(1, "", "The Tagger's Tag is a draw between " + racers[0]->name + " and " + racers[1]->name + "."), PayPrizes(racers, true);
			else {
				Say(1, "", racers[0]->name + " won the Tagger's Tag" + (in >= 2 ? ": the time is up, and their back has the most left." : "."));
				if (!racers[0]->bot) {   // (as a race won against another player: the reputation)
					s_painters[racers[0]->painter].wins++;
					s_rosterRevision++;
				}
				PayPrizes(racers);
			}
			SettleBets(racers);
			Phase(EVENT_RESULTS, 10, now);
			break;
		}
		if (any && !s_event->one) {   // the first is in: the others have a minute
			s_event->one = true;
			s_event->until = std::min(s_event->until, now + 60);
		}
		// the one player left of a race whose other players are out of it (they died in it, left its track or left
		// the server) has won it there and then, whoever of the bots is still on the track: their time is the time
		// it took
		{
			Player * last = nullptr;
			int players = 0;
			for (Player * p : racers)
				if (!p->bot) players++, last = p;
			s_event->downed = std::max(s_event->downed, s_event->began_with - players);
			if (s_event->downed > 0 && players == 1) {
				if (!last->finished) {
					last->finished = std::max<uint32_t>(1, (uint32_t)((now - s_event->began) * 1000));
					Say(1, "", last->name + " is the last player standing.");
					racers = Racers();
				}
				done = true;
			}
		}
		if (!done && now < s_event->until) break;
		{
			std::string name = racers[0]->finished ? racers[0]->name : "";
			uint32_t time = racers[0]->finished;
			Player * winner = time ? racers[0] : nullptr;
			// a race won against another player is the winner's for good (Reputation)
			bool won = winner && !winner->bot && racers.size() >= 2;
			if (won) {
				int players = 0;
				for (Player * p : racers) players += !p->bot;
				if (players + s_event->downed >= 2) {
					s_painters[winner->painter].wins++;
					s_rosterRevision++;
				}
			}
			if (time) Say(1, "", name + " won the City Rush in " + Clock(time) + ".");
			else Say(1, "", "Nobody finished the City Rush.");
			PayPrizes(racers);
		}
		SettleBets(racers);
		Phase(EVENT_RESULTS, 10, now);
		break;
	case EVENT_RESULTS:
		if (now >= s_event->until) {
			s_event->phase = EVENT_NONE;
			}
		break;
	default: break;
	}
}

// The event a player's game is told of: the one they are in; or the one they watch (a spectator is in its place); or
// the newest that is gathering, which they may join; or the newest that is on
static Event * Told(const Player & p) {
	if (Event * e = EventOf(p)) return e;
	Event * gathering = nullptr, * on = nullptr;
	for (Event & e : s_events) {
		if (e.phase == EVENT_NONE) continue;
		if (e.phase >= EVENT_TRAVEL && p.state.place == 9000 + e.place) return &e;
		On is(&e);
		if (e.phase == EVENT_GATHER && !Full()) gathering = &e;
		else on = &e;
	}
	return gathering ? gathering : on;
}
static void SendEventOne(Player & p, double now);
static void SendEvent(double now) {
	for (Player & p : s_players) {
		Event * e = Told(p);
		if (e) p.told = e->id, p.quiet = 0;
		else if (++p.quiet > 50) continue;   // (once it is over, that is said for a while, since a packet may be lost)
		Event over;
		over.id = p.told;
		On on(e ? e : &over);
		SendEventOne(p, now);
	}
}
static void SendEventOne(Player & p, double now) {
	Writer w;
	w.u8(s_event->phase);
	w.u16(s_event->id);
	w.u8((uint8_t)s_event->race);
	w.u8((uint8_t)s_event->kind);
	w.u8((uint8_t)s_event->place);
	w.u32(s_event->stake);
	w.u8((uint8_t)std::min<size_t>(Matched(), 255));
	w.u32((uint32_t)(std::max(0.0, s_event->until - now) * 1000));
	w.str(s_event->by);
	// the racers, first to last
	struct Entry { int slot; bool there; uint8_t lap; uint16_t section; uint32_t finished; bool safe, bet; };
	std::vector<Entry> entries;
	for (Player * p : Racers()) {
		bool tag = s_event->kind == EVENT_TAG;
		entries.push_back({ p->slot, p->there > 0, p->lap, tag ? (uint16_t)Left(*p) : p->section, p->finished, tag && p->out != 0, InBet(p->painter) });
	}
	if (s_event->kind == EVENT_RACE) std::stable_sort(entries.begin(), entries.end(), [](const Entry & a, const Entry & b) {
		if (!a.finished != !b.finished) return a.finished != 0;
		if (a.finished) return a.finished < b.finished;
		if (a.lap != b.lap) return a.lap > b.lap;
		return a.section > b.section;
	});
	w.u8((uint8_t)entries.size());
	for (const Entry & e : entries) {
		w.u8((uint8_t)e.slot);
		w.u8((uint8_t)((e.there ? RACER_THERE : 0) | (e.finished ? RACER_DONE : 0) | (e.safe ? RACER_OUT : 0) | (e.bet ? RACER_BET : 0)));
		w.u8(e.lap);
		w.u16(e.section);
		w.u32(e.finished);
	}
	w.u8((uint8_t)s_event->laps);
	Send(p, EVENT, w);
}

// What a game says of its player in the event: whether they are in (while there is time to join), and how they run
static void EventStatus(Player & p, uint16_t id, int wish, int lap, int section, uint32_t finished, double now) {
	Event * e = EventById(id), * mine = EventOf(p);
	if (!e || (mine && mine != e)) return;   // (one event at a time for a player)
	On on(e);
	if (s_event->phase == EVENT_GATHER) {
		bool in = InEvent(p);
		if (wish == 1 && !in && Full()) {
			if (p.toldFull != id) Notice(p, std::string("The ") + EventName() + " is full.");   // (their game asks until they are in)
			p.toldFull = id;
		} else if (wish == 1 && !in) {
			p.racing = true, p.eventId = id;
			p.lap = 0, p.section = 0, p.finished = 0, p.there = 0;
		} else if (wish == 2 && in) {
			p.racing = false;
			auto bet = s_event->bets.find(p.painter);
			if (bet != s_event->bets.end()) {   // out of the event: out of its bet, with what they put in
				Pay(p.painter, bet->second);
				s_event->bets.erase(bet);
				if (s_event->bets.empty()) s_event->stake = 0;
			}
		}
	} else if (wish == 2 && InEvent(p)) {
		// out of it once it is on: their game took them out (one who died in it). What they bet stays in the pot
		p.racing = false;
		Say(1, "", p.name + " is out of the " + EventName() + ".");
	} else if (s_event->kind == EVENT_RACE && s_event->phase == EVENT_PLAY && InEvent(p) && !p.finished) {
		p.lap = (uint8_t)std::min(lap, s_event->laps);
		p.section = (uint16_t)section;
		if (lap >= s_event->laps) {
			// the game's own time, which the way here does not slow; the server's when the two cannot both be right
			uint32_t here = (uint32_t)((now - s_event->began) * 1000);
			p.finished = finished && finished <= here + 500 && finished + 3000 >= here ? finished : here;
			if (!p.finished) p.finished = 1;
			Say(1, "", p.name + " finished in " + Clock(p.finished) + ".");
		}
	}
}

// ---- commands: the console's, and an admin's in the chat -------------------------------------------------------------
// What an admin does to the players of a place (netwire.h's ITEM_ADMIN): told to every game there as the things of a
// race are, from no player's slot. victim 0: all of them
static void Admin(int place, int what, int b, int victim, const float at[3]) {
	if (place < 0) return;
	s_items.push_back({ ++s_itemNumber, Now(), place, 0, Item{ ITEM_ADMIN, (uint8_t)what, (uint8_t)b, (uint8_t)victim, { at[0], at[1], at[2] } } });
	while (s_items.size() > 256) s_items.pop_front();
}

// The same to each of the players a command names: NAME, * for everyone, nothing for the admin who said it. Everyone
// is told as one of each place that has any, the admin too; whoever is in no stage yet is left out. Whom it was done to
static std::string AdminEach(const std::string & who, Player * by, int what, int b, const char * done) {
	if (who == "*") {
		std::vector<int> places;
		for (const Player & p : s_players)
			if (p.state.place >= 0 && std::find(places.begin(), places.end(), p.state.place) == places.end()) places.push_back(p.state.place);
		for (int place : places) Admin(place, what, b, 0, s_players[0].state.position);
		return std::string("Everyone ") + done + ".";
	}
	Player * p = who.empty() ? by : FindPlayer(who);
	if (!p) return who.empty() ? "Say who: a name, or * for everyone." : "Nobody here is called " + who + ".";
	if (p->state.place < 0) return p->name + " is not in a stage yet.";
	Admin(p->state.place, what, b, p->slot, p->state.position);
	return p->name + " " + done + ".";
}

static std::string Command(const std::string & line, Player * by) {
	std::string word = line.substr(0, line.find(' ')), rest = line.find(' ') == std::string::npos ? "" : line.substr(line.find(' ') + 1);
	bool admin = !by || by->admin;
	if (word == "race") return StartRace(Lower(rest), by, Now());
	if (word == "tag") return StartTag(rest, by, Now());
	if (word == "bet" && by) return Bet(*by, rest);
	if (word == "cash" && by) return "You have $" + std::to_string(s_painters[by->painter].account.cash) + ".";
	if ((word == "color" || word == "colour") && by) return Colour(by->painter, rest);
	if (word == "give" && admin) {
		// give NAME AMOUNT: cash to a player who is here
		size_t space = rest.rfind(' ');
		std::string name = space == std::string::npos ? "" : rest.substr(0, space), amount = space == std::string::npos ? "" : rest.substr(space + 1);
		if (amount.empty() || amount.size() > 7 || amount.find_first_not_of("0123456789") != std::string::npos) return "give NAME AMOUNT";
		for (Player & p : s_players)
			if (Lower(p.name) == Lower(name)) {
				Pay(p.painter, (uint32_t)atoi(amount.c_str()));
				return p.name + " has $" + std::to_string(s_painters[p.painter].account.cash) + " now.";
			}
		return "Nobody here is called that.";
	}
	Event * cancel = by ? EventOf(*by) : nullptr;
	for (Event & e : s_events)
		if (!cancel && e.phase != EVENT_NONE && (admin || e.byPainter == by->painter)) cancel = &e;
	On cancelling(cancel);
	if (word == "cancel" && s_event->phase != EVENT_NONE && (admin || by->painter == s_event->byPainter)) {
		s_event->phase = EVENT_NONE;
		Say(1, "", std::string("The ") + EventName() + " was called off.");
		return "";
	}
	if ((word == "who" || word == "list") && by) {
		// to a player: who is where, stage by stage in the order of the world ("Kibo: A, B. Shibuya: C"), the bots left out
		static const char * const names[] = { "Garage", "Shibuya", "Chuo", "Dogenzaka", "Hikage", "Rokkaku", "Sewage", "Kibo", "Bottom", "Fortified",
			"99th", "Dino", "Expo", "Highway", "Skyscraper", "Showa", "Raden", "Tsuzura", "Racing", "Loading" };
		const int RACING = WORLD_STAGES, LOADING = WORLD_STAGES + 1;
		std::string in[WORLD_STAGES + 2], list;
		for (Player & p : s_players) {
			if (p.bot) continue;
			int mission = p.state.place % 1000, stage = LOADING;
			if (p.state.place / 1000 == 9) {
				if (TagStageOf(mission) >= 0) mission = TagStageOf(mission);   // (a Tagger's Tag's own mission of a stage)
				else if (mission >= 94) mission = 0;                  // (the Garage's other missions)
				else if (mission < 80) mission -= mission % 5;        // (a stage's other missions: 26 is Hikage Street's)
				if (RaceOfMission(mission) >= 0) stage = RACING;
				for (int i = 0; i < WORLD_STAGES; i++)
					if (WORLD_STAGE[i].mission == mission) stage = i;
			}
			in[stage] += (in[stage].empty() ? "" : ", ") + p.name;
		}
		for (int i = 0; i < WORLD_STAGES + 2; i++)
			if (!in[i].empty()) list += (list.empty() ? "" : ". ") + std::string(names[i]) + ": " + in[i];
		if (list.size() > 236) list = list.substr(0, 233) + "...";   // (a line of the chat is 240 characters at most)
		return list.empty() ? "Nobody is here." : list;
	}
	if (word == "who" || word == "list") {
		std::string list = std::to_string(s_players.size()) + " of " + std::to_string(s_most) + " here:";
		for (Player & p : s_players) {
			list += " " + p.name;
			if (!by) list += " (" + std::to_string(p.slot) + ", " + GANG[s_painters[p.painter].gang].name + ", " + IpText(p.address) + ", " + Hex(s_painters[p.painter].key, 16)
			                 + (p.ping < 9 ? ", " + std::to_string((int)(p.ping * 1000 + 0.5)) + " ms" : "") + ")";
			list += ",";
		}
		if (!s_players.empty()) list.pop_back();
		return list;
	}
	// (a line of the chat is 240 characters at most: each of these is one, the commands and no more)
	static const std::string players = "/race [STAGE] [LAPS], /tag [STAGE], /bet [AMOUNT], /cancel, /spectate, /go [STAGE], /who, /cash, /color [RED GREEN BLUE]";
	if (!admin) return word == "help" ? players : "Only an admin can do that. /help lists the commands.";
	if (word == "help") {
		std::string usual = "/give NAME AMOUNT, /kick NAME, /ban NAME, /unban KEY-or-IP, /op NAME, /deop NAME, /say TEXT, /reload, /save";
		std::string fun = "/drop can/cans/health/box [HOW MANY] [NAME or *], /rain [KIND] [HOW MANY], /bomb, /slap, /invincible, /invisible, /fill [NAME or *], /mine [NAME], /bring NAME or *, /goto NAME";
		if (by) return rest == "fun" ? fun : rest == "admin" ? usual : players + ". Admins: /help admin, /help fun";
		return players + "\n" + usual + ", /stop\n" + fun;
	}
	if (word == "drop" || word == "rain") {
		// drop KIND [N] [NAME]: pickups thrown out from where a player is (the admin, where no name is said), for
		// everyone in that stage. drop KIND [N] *, or rain [KIND] [N]: around every player there is, each in their own game
		static const struct { const char * word, * one, * many; int kind; } kinds[] = {
			{ "can", "can", "cans", DROP_CAN }, { "cans", "pack of five cans", "packs of five cans", DROP_CANS },
			{ "health", "health can", "health cans", DROP_HEALTH }, { "box", "item box", "item boxes", DROP_BOX },
		};
		const char * usage = word == "rain" ? "rain [can, cans, health or box] [HOW MANY]" : "drop can, cans, health or box [HOW MANY] [NAME, or * for around everyone]";
		std::string kind = Lower(rest.substr(0, rest.find(' '))), more = rest.find(' ') == std::string::npos ? "" : rest.substr(rest.find(' ') + 1);
		if (word == "rain" && (kind.empty() || kind.find_first_not_of("0123456789") == std::string::npos)) kind = "cans", more = rest;
		int k = 0, n = word == "rain" ? 10 : 5;
		while (k < 4 && kind != kinds[k].word) k++;
		if (k == 4) return usage;
		std::string count = more.substr(0, more.find(' '));
		if (!count.empty() && count.size() < 4 && count.find_first_not_of("0123456789") == std::string::npos) {
			n = std::clamp(atoi(count.c_str()), 1, (int)DROP_MOST);
			more = more.find(' ') == std::string::npos ? "" : more.substr(more.find(' ') + 1);
		}
		if (word == "rain") { if (!more.empty()) return usage; more = "*"; }
		std::string what = std::to_string(n) + " " + (n == 1 ? kinds[k].one : kinds[k].many);
		if (more == "*") {
			AdminEach("*", by, ADMIN_DROP + kinds[k].kind, n | DROP_ROUND, "");
			return what + " fell around everyone.";
		}
		Player * p = more.empty() ? by : FindPlayer(more);
		if (!p) return more.empty() ? usage : "Nobody here is called " + more + ".";
		if (p->state.place < 0) return p->name + " is not in a stage yet.";
		Admin(p->state.place, ADMIN_DROP + kinds[k].kind, n, 0, p->state.position);
		return what + " dropped at " + p->name + ".";
	}
	if (word == "bomb") return AdminEach(rest, by, ADMIN_BOMB, 0, "was bombed");
	if (word == "slap") return AdminEach(rest, by, ADMIN_SLAP, 0, "was slapped");
	if (word == "invincible") return AdminEach(rest, by, ADMIN_POWER, POWER_INVINCIBLE, "is invincible for ten seconds");
	if (word == "invisible") return AdminEach(rest, by, ADMIN_POWER, POWER_INVISIBLE, "is invisible for ten seconds");
	if (word == "fill") return AdminEach(rest, by, ADMIN_FILL, 0, "has all the cans and health they can carry");
	if (word == "mine") {
		// mine [NAME]: a mine where they stand, in the game of everyone in that stage
		Player * p = rest.empty() ? by : FindPlayer(rest);
		if (!p) return rest.empty() ? "mine NAME" : "Nobody here is called " + rest + ".";
		if (p->state.place < 0) return p->name + " is not in a stage yet.";
		Admin(p->state.place, ADMIN_MINE, 0, 0, p->state.position);
		return "A mine lies where " + p->name + " stood.";
	}
	if ((word == "bring" || word == "goto") && by) {
		// bring NAME (or *: everyone in the stage) to where the admin stands; goto NAME: the admin to where they stand
		if (by->state.place < 0) return "You are not in a stage yet.";
		if (rest.empty() || (rest == "*" && word == "goto")) return word == "goto" ? "goto NAME" : "bring NAME, or * for everyone in the stage";
		int brought = 0;
		for (Player & p : s_players) {
			if (&p == by || (rest != "*" && &p != FindPlayer(rest))) continue;
			if (p.state.place != by->state.place) {
				// goto: to whatever stage of the world they are in (the admin's game goes there, as through a door,
				// and stands where they stood). Not on to a race's track, which only its race leads to
				if (word == "goto" && p.state.place / 1000 == 9 && RaceOfMission(p.state.place % 1000) < 0) {
					Admin(by->state.place, ADMIN_MOVE, 1 + p.state.place % 1000, by->slot, p.state.position);
					return "You are on your way to " + p.name + ".";
				}
				if (word == "goto") return p.state.place < 0 ? p.name + " is in no stage yet." : p.name + " is on a race's track.";
				if (rest != "*") return p.name + " is in another stage.";
				continue;
			}
			if (word == "goto") Admin(p.state.place, ADMIN_MOVE, 0, by->slot, p.state.position);
			else Admin(p.state.place, ADMIN_MOVE, 0, p.slot, by->state.position);
			if (rest != "*" || word == "goto") return word == "goto" ? "You are with " + p.name + "." : p.name + " is with you.";
			brought++;
		}
		if (rest == "*" && word == "bring") return std::to_string(brought) + (brought == 1 ? " player is with you." : " players are with you.");
		return FindPlayer(rest) == by ? "That is you." : "Nobody here is called " + rest + ".";
	}
	if (word == "kick" && rest.size() > 1 && rest.back() == '*') {
		// kick NAME*: everyone whose name begins so (netbots' bots: kick Bot*)
		std::string begins = Lower(rest.substr(0, rest.size() - 1));
		int removed = 0;
		for (size_t i = s_players.size(); i-- > 0;)
			if (Lower(s_players[i].name).compare(0, begins.size(), begins) == 0 && &s_players[i] != by) {
				Remove(i, "removed", true);
				removed++;
			}
		return std::to_string(removed) + (removed == 1 ? " player was removed." : " players were removed.");
	}
	if (word == "kick" || word == "ban") {
		Player * p = FindPlayer(rest);
		if (!p) return "Nobody here is called " + rest + ".";
		std::string name = p->name;
		if (word == "ban") {
			AddLine(s_data / "bans.txt", Hex(s_painters[p->painter].key, 16) + " " + name);
			AddLine(s_data / "bans.txt", IpText(p->address) + " " + name);
			ReadLists();
		}
		Remove((size_t)(p - s_players.data()), word == "ban" ? "banned" : "removed", true);
		return name + (word == "ban" ? " is banned." : " was removed.");
	}
	if (word == "unban") {
		std::vector<std::string> kept;
		int removed = 0;
		for (const std::string & l : Lines(s_data / "bans.txt")) {
			if (!rest.empty() && (l.substr(0, l.find(' ')) == rest || (l.find(' ') != std::string::npos && Lower(l.substr(l.find(' ') + 1)) == Lower(rest)))) removed++;
			else kept.push_back(l);
		}
		std::string all;
		for (auto & l : kept) all += l + "\n";
		WriteFile(s_data / "bans.txt", all.data(), all.size());
		ReadLists();
		return std::to_string(removed) + " lines of bans.txt removed.";
	}
	if (word == "op" || word == "deop") {
		Player * p = FindPlayer(rest);
		if (!p) return "Nobody here is called " + rest + ".";
		std::string key = Hex(s_painters[p->painter].key, 16);
		if (word == "op") AddLine(s_data / "admins.txt", key + " " + p->name);
		else {
			std::string all;
			for (const std::string & l : Lines(s_data / "admins.txt"))
				if (l.substr(0, l.find(' ')) != key) all += l + "\n";
			WriteFile(s_data / "admins.txt", all.data(), all.size());
		}
		ReadLists();
		return p->name + (word == "op" ? " is an admin." : " is not an admin.");
	}
	if (word == "say" && !rest.empty()) {
		Say(2, "", rest.substr(0, CHAT_MAX));
		return "";
	}
	if (word == "reload") { ReadLists(); return "Read bans.txt and admins.txt again."; }
	if (word == "save") { SaveWorld(); return "Saved."; }
	if (word == "stop" && !by) { s_stop = true; return "Stopping."; }
	return "No such command: help lists them.";
}

static std::mutex s_consoleLock;
static std::deque<std::string> s_console;

static void ConsoleThread() {
	char line[512];
	while (fgets(line, sizeof line, stdin)) {
		std::string text = line;
		while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) text.pop_back();
		std::lock_guard<std::mutex> guard(s_consoleLock);
		s_console.push_back(text);
	}
}

// The console of a server that runs as a service, whose standard input is nothing: a socket in the data folder,
// console.sock, that only the server's own user (and root) can open. Each connection is one command and its answer;
// jet2-server --command "who" --data FOLDER sends one (server/setup.sh makes "jet2 who" do that).
#ifndef _WIN32
static SOCKET s_consoleSocket = INVALID_SOCKET;

static void OpenConsoleSocket() {
	std::string path = (s_data / "console.sock").string();
	sockaddr_un address = {};
	address.sun_family = AF_UNIX;
	if (path.size() >= sizeof address.sun_path) { Log("no console socket: the data folder's path is too long"); return; }
	strcpy(address.sun_path, path.c_str());
	unlink(path.c_str());
	SOCKET s = socket(AF_UNIX, SOCK_STREAM, 0);
	mode_t was = umask(077);
	bool ok = s != INVALID_SOCKET && !bind(s, (sockaddr *)&address, sizeof address) && !listen(s, 4);
	umask(was);
	if (!ok) {
		if (s != INVALID_SOCKET) closesocket(s);
		Log("no console socket (%s)", path.c_str());
		return;
	}
	fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
	s_consoleSocket = s;
}

static void ConsoleSocket() {
	if (s_consoleSocket == INVALID_SOCKET) return;
	for (;;) {
		SOCKET c = accept(s_consoleSocket, nullptr, nullptr);
		if (c == INVALID_SOCKET) return;
		fcntl(c, F_SETFL, fcntl(c, F_GETFL, 0) & ~O_NONBLOCK);
		timeval wait = { 1, 0 };   // a line, a second at most
		setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char *)&wait, sizeof wait);
		setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, (const char *)&wait, sizeof wait);
		std::string text;
		char buffer[512];
		while (text.size() < 512 && text.find('\n') == std::string::npos) {
			ssize_t n = recv(c, buffer, sizeof buffer, 0);
			if (n <= 0) break;
			text.append(buffer, (size_t)n);
		}
		text = text.substr(0, text.find('\n'));
		while (!text.empty() && (text.back() == '\r' || text.back() == ' ')) text.pop_back();
		std::string answer = text.empty() ? "" : Command(text, nullptr);
		if (!text.empty()) Log("console: %s%s%s", text.c_str(), answer.empty() ? "" : ": ", answer.c_str());
		answer += "\n";
		send(c, answer.data(), answer.size(), 0);
		closesocket(c);
	}
}

// --command: one command to the running server's console socket, and its answer printed
static int SendCommand(const std::string & line) {
	std::string path = (s_data / "console.sock").string();
	sockaddr_un address = {};
	address.sun_family = AF_UNIX;
	if (path.size() >= sizeof address.sun_path) return 1;
	strcpy(address.sun_path, path.c_str());
	SOCKET s = socket(AF_UNIX, SOCK_STREAM, 0);
	if (s == INVALID_SOCKET || connect(s, (sockaddr *)&address, sizeof address)) {
		fprintf(stderr, "jet2-server: no server is listening at %s\n", path.c_str());
		return 1;
	}
	std::string text = line + "\n";
	send(s, text.data(), text.size(), 0);
	shutdown(s, SHUT_WR);
	char buffer[4096];
	ssize_t n;
	while ((n = recv(s, buffer, sizeof buffer, 0)) > 0) fwrite(buffer, 1, (size_t)n, stdout);
	closesocket(s);
	return 0;
}
#endif

// ---- a player on more than one device (netwire.h) ---------------------------------------------------------------------
// A code and the secret it gives, for LINK_SECONDS and no longer: nothing of it is written anywhere. The session that
// first took it may take it again (its answer may have been lost), and no other.
struct Linking { std::string code; uint8_t secret[32], key[16]; double until; uint32_t taker; };
static std::deque<Linking> s_links;

static std::string NewCode() {
	static const char * fixed = getenv("JET2_LINK_CODE");   // (a test: the code every player is given)
	if (fixed) return LinkCode(fixed);
	std::string code;
	while (code.size() < LINK_CODE) {
		uint8_t one;
		RandomBytes(&one, 1);
		if (one < 250) code += (char)('0' + one % 10);   // (each digit as likely as another)
	}
	return code;
}

// So many in so long from one address, counted here: true while it has some left
static bool Few(std::map<uint32_t, std::pair<double, int>> & counts, const sockaddr_in & from, int most, double seconds, double now) {
	if (counts.size() > 4096) counts.clear();
	auto & count = counts[from.sin_addr.s_addr];
	if (now - count.first >= seconds) count = { now, 0 };
	return ++count.second <= most;
}

static void LinkMessage(Pending & from, Reader & r, double now) {
	if (now - from.second >= 1) from.second = now, from.packets = 0;
	if (++from.packets > 20) return;
	int op = r.u8();
	Writer w;
	w.u8((uint8_t)op);
	if (op == LINK_MAKE) {
		uint8_t secret[32], key[16];
		r.bytes(secret, 32);
		PainterKey(secret, key);
		Linking * mine = nullptr;
		for (Linking & l : s_links)
			if (!memcmp(l.key, key, 16) && l.until - now > 60) mine = &l;   // (asked again: the same code, while it has a minute left)
		static std::map<uint32_t, std::pair<double, int>> made;
		if (r.ok && !Listed(s_banned, key) && (mine || Few(made, from.address, 12, 3600, now))) {
			if (!mine) {
				while (s_links.size() >= 256) crypto_wipe(s_links.front().secret, 32), s_links.pop_front();
				Linking fresh = {};
				for (bool taken = true; taken;) {   // (a code is one player's)
					fresh.code = NewCode();
					taken = false;
					for (const Linking & l : s_links) taken |= l.code == fresh.code && !getenv("JET2_LINK_CODE");
				}
				memcpy(fresh.secret, secret, 32);
				memcpy(fresh.key, key, 16);
				fresh.until = now + LINK_SECONDS;
				for (size_t i = 0; i < s_links.size();)
					if (s_links[i].code == fresh.code) crypto_wipe(s_links[i].secret, 32), s_links.erase(s_links.begin() + i);
					else i++;
				s_links.push_back(fresh);
				mine = &s_links.back();
				Log("a code to link a device was asked for from %s, for the player with key %s", IpText(from.address).c_str(), Hex(key, 16).c_str());
			}
			w.str(mine->code);
			w.u16((uint16_t)(mine->until - now));
			SendSealed(from.link, from.address, LINK, w);
		}
		crypto_wipe(secret, 32);
		return;
	}
	if (op != LINK_TAKE) return;
	std::string code = LinkCode(r.str());
	if (!r.ok) return;
	Linking * found = nullptr;
	for (Linking & l : s_links)
		if (l.code == code && code.size() == LINK_CODE && l.until > now && (!l.taker || l.taker == from.session)) found = &l;
	// (a code is not to be guessed: a few wrong ones from an address, and it is answered no more for a while)
	static std::map<uint32_t, std::pair<double, int>> wrong;
	static std::map<uint32_t, uint32_t> answered;   // (the same wrong one asked again by its session is one)
	if (!found) {
		if (answered.size() > 4096) answered.clear();
		uint32_t tried = (uint32_t)std::hash<std::string>()(code) | 1;
		if (answered[from.session] != tried && !Few(wrong, from.address, 10, 600, now)) return;
		answered[from.session] = tried;
	}
	w.u8(found ? 1 : 0);
	if (found) {
		if (!found->taker) Log("a device at %s is linked to the player with key %s", IpText(from.address).c_str(), Hex(found->key, 16).c_str());
		found->taker = from.session;
		w.bytes(found->secret, 32);
	}
	SendSealed(from.link, from.address, LINK, w);
	crypto_wipe(w.data, sizeof w.data);
}

// ---- the story's saves (netwire.h) ------------------------------------------------------------------------------------
// saves/KEY: "J2SV", the revision, the weight and the hash, then the save as the game sent it. The one it took the
// place of is KEY.old. In memory: those asked for lately, and those being sent.
struct Kept { uint8_t key[16]; uint32_t revision, weight; uint64_t hash; std::vector<uint8_t> bytes; double used; };
static std::deque<Kept> s_kept;
struct Upload { uint8_t key[16]; uint32_t weight; uint64_t hash; std::vector<uint8_t> bytes; std::vector<bool> have; size_t missing; double heard; };
static std::deque<Upload> s_uploads;
static size_t s_saves;   // how many players' saves there are
const size_t SAVES_MOST = 20000;

static fs::path SavePath(const uint8_t key[16]) { return s_data / "saves" / Hex(key, 16); }

static Kept * FindSave(const uint8_t key[16], double now) {
	for (Kept & k : s_kept)
		if (!memcmp(k.key, key, 16)) { k.used = now; return &k; }
	std::vector<uint8_t> file;
	if (!ReadFile(SavePath(key), file) || file.size() <= 20 || file.size() > 20 + SAVE_MOST || memcmp(file.data(), "J2SV", 4)) return nullptr;
	Kept k = {};
	memcpy(k.key, key, 16);
	memcpy(&k.revision, &file[4], 4);
	memcpy(&k.weight, &file[8], 4);
	memcpy(&k.hash, &file[12], 8);
	k.bytes.assign(file.begin() + 20, file.end());
	k.used = now;
	while (s_kept.size() >= 64) {   // the one asked for longest ago makes room
		size_t oldest = 0;
		for (size_t i = 1; i < s_kept.size(); i++)
			if (s_kept[i].used < s_kept[oldest].used) oldest = i;
		s_kept.erase(s_kept.begin() + oldest);
	}
	s_kept.push_back(std::move(k));
	return &s_kept.back();
}

// A save sent whole: kept as the revision after the one that was there
static bool KeepSave(const Upload & u, double now) {
	Kept * was = FindSave(u.key, now);
	if (!was) {
		// (a new player's: so many from one address in an hour and so many in all, that the disk is not to be filled)
		if (s_saves >= SAVES_MOST) return false;
		s_saves++;
	}
	std::vector<uint8_t> file(20);
	uint32_t revision = (was ? was->revision : 0) + 1;
	memcpy(&file[0], "J2SV", 4);
	memcpy(&file[4], &revision, 4);
	memcpy(&file[8], &u.weight, 4);
	memcpy(&file[12], &u.hash, 8);
	file.insert(file.end(), u.bytes.begin(), u.bytes.end());
	std::error_code error;
	fs::path path = SavePath(u.key), old = path;
	old += ".old";
	if (was) fs::copy_file(path, old, fs::copy_options::overwrite_existing, error);
	if (!WriteFile(path, file.data(), file.size())) return false;
	if (!was) {
		s_kept.push_back({});
		was = &s_kept.back();
		memcpy(was->key, u.key, 16);
	}
	was->revision = revision, was->weight = u.weight, was->hash = u.hash, was->bytes = u.bytes, was->used = now;
	Log("the story's save of %s is kept: revision %u, %u bytes, played %u minutes", Hex(u.key, 16).c_str(), revision, (unsigned)u.bytes.size(), u.weight / 60);
	return true;
}

static void SaveMessage(Pending & from, Reader & r, double now) {
	if (now - from.second >= 1) from.second = now, from.packets = 0;
	if (++from.packets > 300) return;
	int op = r.u8();
	uint8_t secret[32], key[16];
	r.bytes(secret, 32);
	PainterKey(secret, key);
	crypto_wipe(secret, 32);
	if (!r.ok || Listed(s_banned, key)) return;
	Kept * kept = FindSave(key, now);
	auto info = [&] {
		Writer w;
		w.u8(SAVE_ASK);
		w.u32(kept ? kept->revision : 0);
		w.u32(kept ? (uint32_t)kept->bytes.size() : 0);
		w.u64(kept ? kept->hash : 0);
		w.u32(kept ? kept->weight : 0);
		SendSealed(from.link, from.address, SAVE, w);
	};
	if (op == SAVE_ASK) return info();
	if (op == SAVE_GET) {
		uint32_t revision = r.u32();
		int n = r.u8();
		if (!r.ok || n > 16) return;
		if (!kept || kept->revision != revision) return info();
		for (; n > 0; n--) {
			size_t index = r.u16(), at = index * PIECE;
			if (!r.ok || at >= kept->bytes.size()) return;
			size_t length = std::min(PIECE, kept->bytes.size() - at);
			Writer w;
			w.u8(SAVE_GET);
			w.u32(revision);
			w.u16((uint16_t)index);
			w.u16((uint16_t)length);
			w.bytes(&kept->bytes[at], length);
			SendSealed(from.link, from.address, SAVE, w);
		}
		return;
	}
	if (op != SAVE_PUT) return;
	uint32_t base = r.u32(), size = r.u32();
	uint64_t hash = r.u64();
	uint32_t weight = r.u32();
	size_t index = r.u16(), length = r.u16(), at = index * PIECE;
	uint8_t bytes[PIECE];
	if (length > PIECE) return;
	r.bytes(bytes, length);
	if (!r.ok || !size || size > SAVE_MOST || at >= size || length != std::min(PIECE, (size_t)size - at)) return;
	// (the one it has already, sent again; or one made of another revision than the one here: what is here is said)
	if (kept && kept->hash == hash && kept->bytes.size() == size) return info();
	if (base != (kept ? kept->revision : 0)) return info();
	Upload * upload = nullptr;
	for (Upload & u : s_uploads)
		if (!memcmp(u.key, key, 16) && u.hash == hash && u.bytes.size() == size) upload = &u;
	if (!upload) {
		if (!kept) {
			// a player who has none yet: no more than a few from one address in an hour
			static std::map<uint32_t, std::pair<double, int>> made;
			if (s_saves >= SAVES_MOST || !Few(made, from.address, 20, 3600, now)) return;
		}
		for (size_t i = 0; i < s_uploads.size();)   // (another of the same player's, begun before: this one is the newer)
			if (!memcmp(s_uploads[i].key, key, 16)) s_uploads.erase(s_uploads.begin() + i);
			else i++;
		if (s_uploads.size() >= 64) return;
		Upload fresh = {};
		memcpy(fresh.key, key, 16);
		fresh.hash = hash;
		fresh.bytes.resize(size);
		fresh.have.assign((size + PIECE - 1) / PIECE, false);
		fresh.missing = fresh.have.size();
		s_uploads.push_back(std::move(fresh));
		upload = &s_uploads.back();
	}
	upload->weight = weight;
	upload->heard = now;
	if (!upload->have[index]) {
		memcpy(&upload->bytes[at], bytes, length);
		upload->have[index] = true;
		upload->missing--;
	}
	Writer w;
	w.u8(SAVE_PUT);
	w.u64(hash);
	w.u16((uint16_t)index);
	SendSealed(from.link, from.address, SAVE, w);
	if (upload->missing) return;
	Upload whole = std::move(*upload);
	s_uploads.erase(s_uploads.begin() + (upload - &s_uploads[0]));
	if (PictureHash(whole.bytes.data(), whole.bytes.size()) != hash) return;   // (not the one named: dropped, and its game sends it again)
	if (KeepSave(whole, now)) kept = FindSave(key, now), info();
}

// ---- packets --------------------------------------------------------------------------------------------------------
static void Hello(const uint8_t * packet, size_t size, const sockaddr_in & from, double now) {
	if (size < HELLO_SIZE) return;   // (padded: no answer is longer than the question)
	for (uint32_t ip : s_bannedIps)
		if (ip == from.sin_addr.s_addr) return;
	const uint8_t * game = packet + HEADER;
	for (Pending & p : s_pending)
		if (SameAddress(p.address, from) && !memcmp(p.game, game, 32)) {   // asked again: the same answer
			sendto(s_socket, (const char *)p.welcome, (int)p.size, 0, (const sockaddr *)&from, sizeof from);
			return;
		}
	int fromHere = 0;
	for (Pending & p : s_pending) fromHere += p.address.sin_addr.s_addr == from.sin_addr.s_addr;
	if (fromHere >= 8) return;
	while (s_pending.size() >= 1024) s_pending.pop_front();
	Pending p = {};
	p.address = from;
	p.at = now;
	memcpy(p.game, game, 32);
	uint8_t fresh[32], freshPublic[32], a[32], b[32];
	if (!RandomBytes(fresh, 32)) return;
	crypto_x25519_public_key(freshPublic, fresh);
	crypto_x25519(a, s_lastingSecret, game);
	crypto_x25519(b, fresh, game);
	SessionKey(s_lastingPublic, freshPublic, game, a, b, p.link.key);
	crypto_wipe(fresh, 32);
	crypto_wipe(a, 32);
	crypto_wipe(b, 32);
	do RandomBytes(&p.session, 4); while (!p.session);
	p.link.session = p.session;
	p.link.server = true;
	Header(p.welcome, WELCOME, p.session);
	memcpy(p.welcome + HEADER, s_lastingPublic, 32);
	memcpy(p.welcome + HEADER + 32, freshPublic, 32);
	WelcomeProof(p.link.key, p.session, p.welcome + HEADER + 64);
	p.size = HEADER + 80;
	sendto(s_socket, (const char *)p.welcome, (int)p.size, 0, (const sockaddr *)&from, sizeof from);
	s_pending.push_back(p);
}

static void Info(const uint8_t * packet, size_t size, const sockaddr_in & from) {
	if (size < 64) return;
	uint8_t answer[64] = {};
	Header(answer, INFO, 0);
	Writer w;
	w.bytes(packet + HEADER, 4);   // their number
	w.u8((uint8_t)s_players.size());
	w.u8((uint8_t)s_most);
	w.str(s_name.substr(0, 32));
	memcpy(answer + HEADER, w.data, std::min(w.size, sizeof answer - HEADER));
	sendto(s_socket, (const char *)answer, (int)sizeof answer, 0, (const sockaddr *)&from, sizeof from);
}

static void Join(Pending & pending, Reader & r, double now) {
	std::string version = r.str();
	uint8_t secret[32], key[16];
	r.bytes(secret, 32);
	std::string name = r.str();
	int persona = r.u8();
	if (!r.ok) return;
	if (persona >= PERSONAS) persona = 0;
	PainterKey(secret, key);
	crypto_wipe(secret, 32);
	auto refuse = [&](const std::string & why) {
		Writer w;
		w.str(why);
		for (int i = 0; i < 2; i++) SendSealed(pending.link, pending.address, REFUSE, w);
	};
	if (!PlainText(name, NAME_MAX)) name = "Rudie";
	if (Listed(s_banned, key)) { refuse("You are banned from this server."); return; }
	// the same painter again (their game started again): the old connection goes
	for (size_t i = 0; i < s_players.size(); i++)
		if (!memcmp(s_painters[s_players[i].painter].key, key, 16)) { Remove(i, "", false); break; }
	if ((int)s_players.size() >= s_most) { refuse("The server is full (" + std::to_string(s_most) + " players)."); return; }
	int painter = NewPainter(key, persona, name);
	if (!painter) { refuse("The server has no room for a new player."); return; }
	Player p = {};
	for (int slot = 1; slot <= MOST_PLAYERS && !p.slot; slot++) {
		bool taken = false;
		for (Player & other : s_players) taken |= other.slot == slot;
		if (!taken) p.slot = slot;
	}
	p.link = pending.link;
	p.address = pending.address;
	p.painter = painter;
	p.name = FreeName(name, nullptr);
	p.admin = Listed(s_admins, key);
	p.bot = version == "netbots";
	p.heard = p.joined = p.second = now;
	p.state.place = -1;
	p.sprayAt = p.lineAt = p.pieceAt = p.choiceAt = now;
	p.gangs = 2, p.gangAt = now;
	p.linesHave = s_lineNumber;   // (the lines said before they came are not theirs)
	p.itemsHave = s_itemNumber;
	p.itemed = 0;
	s_painters[painter].name = p.name;
	s_painters[painter].seen = (uint64_t)time(nullptr);
	if (!p.bot && !s_painters[painter].colour) {
		for (size_t id = 1; id < s_painters.size() && !s_painters[painter].colour; id++)   // (their other players' colour, if they have one)
			if (!memcmp(s_painters[id].key, s_painters[painter].key, 16)) s_painters[painter].colour = s_painters[id].colour;
		if (!s_painters[painter].colour) s_painters[painter].colour = FreeColour(painter);
		s_dirty = true;
	}   // (a bot's name has none: the colours are the players')
	s_players.push_back(p);
	s_rosterRevision++;
	Say(1, "", p.name + " joined.");
	Log("%s joined from %s, version %s, painter %d, key %s%s", p.name.c_str(), IpText(p.address).c_str(), version.c_str(), painter,
	    Hex(key, 16).c_str(), p.admin ? " (admin)" : "");
}

static void Accept(Player & p) {
	Writer w;
	w.u8((uint8_t)p.slot);
	w.u16((uint16_t)p.painter);
	w.u8((uint8_t)s_most);
	w.u32((uint32_t)StartPlace());
	w.str(s_name.substr(0, 32));
	w.str(s_motd.substr(0, 200));
	w.str(p.name);
	// the gang they were in, and the graffiti they have for each gang: their game equips those of the gang they pick
	const Painter & painter = s_painters[p.painter];
	w.u8((uint8_t)painter.gang);
	for (int g = 1; g <= GANGS; g++) {
		w.u8(painter.known[g] ? 1 : 0);
		PutChoice(w, painter.choice[g]);
	}
	// which of their game's players of the world this is, and all of them: the gang, the cash and the reputation of each
	w.u8(painter.persona);
	std::vector<const Painter *> all;
	for (size_t id = 1; id < s_painters.size() && all.size() < (size_t)PERSONAS; id++)
		if (!memcmp(s_painters[id].key, painter.key, 16)) all.push_back(&s_painters[id]);
	w.u8((uint8_t)all.size());
	for (const Painter * one : all) {
		w.u8(one->persona);
		w.u8((uint8_t)one->gang);
		w.u32(one->account.cash);
		w.u16((uint16_t)std::min(Reputation(s_paint, one->gang, (int)one->wins), 65535));
	}
	Send(p, ACCEPT, w);
}

static void SendPieces(Player & to, Reader & r, double now) {
	int size = r.u8();
	uint64_t hash = r.u64();
	int n = r.u8();
	if (!r.ok || size >= SIZES || n > 16) return;
	Picture * p = FindPicture(size, hash, true);
	if (!p || !p->whole) return;
	p->used = now;
	for (; n > 0; n--) {
		size_t index = r.u16(), from = index * PIECE;
		if (!r.ok || from >= p->bytes.size()) return;
		if (!Allowed(to.pieces, to.pieceAt, 200, now)) return;
		size_t length = std::min(PIECE, p->bytes.size() - from);
		bool empty = true;
		for (size_t i = 0; i < length && empty; i++) empty = p->bytes[from + i] == 0;
		Writer w;
		w.u8((uint8_t)size);
		w.u64(hash);
		w.u16((uint16_t)index);
		w.u16((uint16_t)(empty ? 0 : length));   // (a piece of nothing but zeros is named, not sent)
		if (!empty) w.bytes(&p->bytes[from], length);
		Send(to, PIECES, w);
	}
}

// A piece of a picture, from the game of the painter whose choice names it and nobody else
static void TakePiece(Player & from, Reader & r) {
	int size = r.u8();
	uint64_t hash = r.u64();
	size_t index = r.u16(), length = r.u16();
	uint8_t bytes[PIECE] = {};
	if (length > PIECE) return;
	r.bytes(bytes, length);
	if (!r.ok || size >= SIZES) return;
	Picture * p = FindPicture(size, hash, false);
	if (!p || p->whole || p->painter != from.painter) return;
	size_t at = index * PIECE;
	if (at >= p->bytes.size() || p->asked[index] < 0) return;
	size_t expected = std::min(PIECE, p->bytes.size() - at);
	if (length != 0 && length != expected) return;
	memcpy(&p->bytes[at], bytes, expected);
	p->asked[index] = -1;
	if (--p->missing) return;
	if (PictureHash(p->bytes.data(), p->bytes.size()) != hash) {
		Log("%s's picture of size %d is not the one named: dropped", from.name.c_str(), size);
		s_pictures.erase(s_pictures.begin() + (p - &s_pictures[0]));
		return;
	}
	p->whole = true;
	WriteFile(PicturePath(size, hash), p->bytes.data(), p->bytes.size());
	Log("%s's graffiti of size %d is kept", from.name.c_str(), size);
}

// The pictures a player's choice names that the server lacks: asked of their game, twelve pieces a tenth of a second
static void AskPieces(Player & p, double now) {
	if (now - p.piecesAsked < 0.1) return;
	p.piecesAsked = now;
	const Painter & painter = s_painters[p.painter];
	if (!painter.known[painter.gang]) return;
	const Choice & choice = painter.choice[painter.gang];
	int budget = 12;
	for (int size = 0; size < SIZES && budget > 0; size++) {
		if (!(choice.custom >> size & 1)) continue;
		uint64_t hash = choice.hash[size];
		Picture * picture = FindPicture(size, hash, true);
		if (picture && picture->whole) continue;
		if (!picture) {
			int fetching = 0;
			for (Picture & q : s_pictures) fetching += !q.whole;
			if (fetching >= 16) return;
			Picture fresh = {};
			fresh.size = size;
			fresh.hash = hash;
			fresh.bytes.resize(PICTURE[size]);
			fresh.asked.assign((PICTURE[size] + PIECE - 1) / PIECE, 0.0);
			fresh.missing = fresh.asked.size();
			fresh.painter = p.painter;
			fresh.used = now;
			s_pictures.push_back(fresh);
			picture = &s_pictures.back();
		}
		picture->painter = p.painter;
		Writer w;
		w.u8((uint8_t)size);
		w.u64(hash);
		std::vector<uint16_t> pieces;
		for (size_t i = 0; i < picture->asked.size() && (int)pieces.size() < std::min(budget, 16); i++)
			if (picture->asked[i] >= 0 && (picture->asked[i] == 0 || now - picture->asked[i] > 0.5)) {
				picture->asked[i] = now;
				pieces.push_back((uint16_t)i);
			}
		if (pieces.empty()) continue;
		budget -= (int)pieces.size();
		w.u8((uint8_t)pieces.size());
		for (uint16_t piece : pieces) w.u16(piece);
		Send(p, PIECEASK, w);
	}
}

static void Status(Player & p, Reader & r, double now) {
	p.echo = r.u32();
	if (p.echo) {
		// (the least of late: a game answers a fifth of a second after it heard, at worst)
		double took = (double)(uint32_t)((uint32_t)(Now() * 1000) - p.echo) / 1000.0;
		p.ping = std::min(took, p.ping * 1.01 + 0.0005);
	}
	uint32_t paintHave = r.u32(), linesHave = r.u32(), rosterHave = r.u32();
	bool chosen = r.u8() != 0;
	Choice choice;
	GetChoice(r, choice);
	int gang = r.u8();
	uint16_t eventId = r.u16();
	int wish = r.u8(), lap = r.u8(), section = r.u16();
	uint32_t finished = r.u32();
	if (!r.ok || gang > GANGS) return;
	EventStatus(p, eventId, wish, lap, section, finished, now);
	p.paintHave = paintHave <= s_paintRevision ? paintHave : 0;
	p.linesHave = linesHave <= s_lineNumber ? linesHave : s_lineNumber;
	p.rosterHave = rosterHave;
	if (chosen) {
		Painter & painter = s_painters[p.painter];
		// a gang is picked once: whoever has one is in it for good
		if (painter.gang != 0) gang = painter.gang;
		if (gang != painter.gang) {
			painter.gang = gang;
			s_rosterRevision++;
			if (Allowed(p.gangs, p.gangAt, 0.2, now))
				Say(1, "", p.name + (gang ? std::string(" joined ") + GANG[gang].the + "." : " left their gang."));
		}
		// (of the board's graffiti only those they have)
		for (int size = 0; size < SIZES; size++) {
			int tag = choice.tag[size];
			if ((choice.custom >> size & 1) || tag >= BOARD_TAGS) continue;
			if (!OwnsTag(painter.account, tag, gang)) choice.tag[size] = (uint8_t)SignatureTag(gang, size);
		}
		if (!painter.known[gang] || memcmp(&painter.choice[gang], &choice, sizeof choice)) s_dirty = true;
		painter.known[gang] = true;
		painter.choice[gang] = choice;
	}
	// their sprays, in the order they made them: each once, and no faster than a player sprays
	for (int n = r.u8(); n > 0; n--) {
		uint32_t number = r.u32();
		int tag = r.u16(), mark = r.u8();
		if (!r.ok) break;
		if (number <= p.sprayed) continue;
		if (!Allowed(p.sprays, p.sprayAt, 10, now)) break;
		p.sprayed = number;
		if (tag < PAINT_TAGS && mark < MarksOf(tag)) Painted(tag, mark, p.painter);   // (only a mark the world has: not a save point's)
	}
	// their lines: each once, no more than one in a second or so; one that begins with '/' is a command
	for (int n = r.u8(); n > 0; n--) {
		uint16_t number = r.u16();
		std::string text = r.str();
		if (!r.ok) break;
		if ((uint16_t)(number - p.said) == 0 || (uint16_t)(number - p.said) > 0x8000) continue;
		p.said = number;
		if (!PlainText(text, CHAT_MAX)) continue;
		if (text[0] == '/') {
			// (a command may remove a player, this one among them, and move the others in the list)
			int slot = p.slot;
			std::string answer = Command(text.substr(1), &p);
			Log("%s: %s%s%s", p.name.c_str(), text.c_str(), answer.empty() ? "" : " -> ", answer.substr(0, 80).c_str());
			for (Player & q : s_players)
				if (q.slot == slot && !answer.empty()) Notice(q, answer);
			return;
		}
		if (!Allowed(p.lines, p.lineAt, 0.8, now)) { Notice(p, "Slow down."); continue; }
		Say(0, p.name, text, s_painters[p.painter].colour);
	}
	// what they have of the others' doings with a race's things, and their own: each once
	uint32_t itemsHave = r.u32();
	if (!r.ok) return;
	if (itemsHave > p.itemsHave && itemsHave <= s_itemNumber) p.itemsHave = itemsHave;
	for (int n = r.u8(); n > 0; n--) {
		uint16_t number = r.u16();
		Item item;
		if (!GetItem(r, item)) break;
		if ((uint16_t)(number - p.itemed) == 0 || (uint16_t)(number - p.itemed) > 0x8000) continue;
		p.itemed = number;
		if (!Allowed(p.items, p.itemAt, 20, now)) continue;
		if (item.kind == ITEM_ADMIN) continue;   // (the server's own to send)
		if (item.kind == ITEM_BUY) { Buy(p, item.a, item.b); continue; }
		if (p.state.place < 0) continue;
		if (item.kind == ITEM_TAGGED) { Tagged(p, item.victim, item.at[0], item.at[1], now); continue; }
		s_items.push_back({ ++s_itemNumber, now, p.state.place, p.slot, item });
		while (s_items.size() > 256) s_items.pop_front();
	}
}

static void Receive(double now) {
	for (;;) {
		uint8_t packet[MAX_PACKET + 64];
		sockaddr_in from = {};
		socklen_t fromSize = sizeof from;
		int got = (int)recvfrom(s_socket, (char *)packet, (int)sizeof packet, 0, (sockaddr *)&from, &fromSize);
		if (got < 0) {
#ifdef _WIN32
			int error = WSAGetLastError();
			if (error == WSAECONNRESET || error == WSAEMSGSIZE) continue;
#endif
			return;
		}
		int type = Kind(packet, (size_t)got);
		if (!type) continue;
		if (type == HELLO) { Hello(packet, (size_t)got, from, now); continue; }
		if (type == INFOASK) { Info(packet, (size_t)got, from); continue; }
		if (!Sealed(type)) continue;
		uint32_t session = SessionOf(packet);
		size_t bodySize = 0;
		Player * player = nullptr;
		for (Player & p : s_players)
			if (p.link.session == session) player = &p;
		if (!player) {
			// a session that has not joined yet: JOIN, or the story's save (SAVE) and the linking of a device (LINK), which are sent on a session of their own
			for (size_t i = 0; i < s_pending.size(); i++) {
				Pending & pending = s_pending[i];
				if (pending.session != session || (type != JOIN && type != SAVE && type != LINK)) continue;
				if (!Open(pending.link, packet, (size_t)got, bodySize)) break;
				Reader r{ packet + HEADER, bodySize };
				pending.address = from;
				if (type == SAVE || type == LINK) {   // (the story's save, or a device to link: of a game or a launcher that is not in the world on this session, which stays one that has not joined)
					pending.at = now;
					if (type == SAVE) SaveMessage(pending, r, now);
					else LinkMessage(pending, r, now);
					break;
				}
				Join(pending, r, now);
				s_pending.erase(s_pending.begin() + i);
				for (Player & p : s_players)
					if (p.link.session == session) Accept(p);
				break;
			}
			continue;
		}
		Player & p = *player;
		if (!Open(p.link, packet, (size_t)got, bodySize)) continue;
		p.address = from;   // (their router may have given them another port: the key says it is them)
		if (now - p.second >= 1) { p.second = now; p.packets = 0; }
		if (++p.packets > 600) continue;   // faster than any game sends: not listened to for the rest of the second
		p.heard = now;
		Reader r{ packet + HEADER, bodySize };
		switch (type) {
		case JOIN: Accept(p); break;   // the answer was lost
		case STATE: {
			GhostState state;
			if (GetState(r, state)) {
				// (a character they have not bought is not theirs to be seen as)
				if (!p.bot && !OwnsCharacter(s_painters[p.painter].account, state.character, s_painters[p.painter].gang)) state.character = (uint8_t)GangCharacter(s_painters[p.painter].gang);
				p.state = state;
				p.stated = now;
				Goes(p);
			}
			break;
		}
		case RACEPAD: RacePads(p, r, now); break;
		case STATUS: Status(p, r, now); break;
		case CHOICEASK: {
			if (!Allowed(p.choicesAsked, p.choiceAt, 20, now)) break;
			Writer w;
			w.u8(0);
			int n = 0;
			for (int count = std::min<int>(r.u8(), 24); count > 0; count--) {
				uint32_t owner = r.u32();
				size_t id = owner / OWNER_GANGS;
				int gang = (int)(owner % OWNER_GANGS);
				if (!r.ok) break;
				if (!id || id >= s_painters.size() || !s_painters[id].known[gang]) continue;
				w.u32(owner);
				PutChoice(w, s_painters[id].choice[gang]);
				n++;
			}
			w.data[0] = (uint8_t)n;
			if (n) Send(p, CHOICES, w);
			break;
		}
		case PIECEASK: SendPieces(p, r, now); break;
		case PIECES: TakePiece(p, r); break;
		case BYE: {
			Remove((size_t)(&p - s_players.data()), "", false);
			break;
		}
		default: break;
		}
	}
}

// ---- what is sent -----------------------------------------------------------------------------------------------------
static uint32_t Milliseconds() { return (uint32_t)(Now() * 1000); }

// Thirty times a second: each player is sent the others of their stage, by how around they are
static void SendStates(unsigned tick) {
	for (Player & to : s_players) {
		if (to.state.place < 0) continue;
		struct Other { int slot; const GhostState * state; };
		std::vector<std::pair<float, Other>> around;
		auto add = [&](int slot, const GhostState & state) {
			float dx = state.position[0] - to.state.position[0], dy = state.position[1] - to.state.position[1],
			      dz = state.position[2] - to.state.position[2];
			around.push_back({ dx * dx + dy * dy + dz * dz, Other{ slot, &state } });
		};
		for (Player & other : s_players)
			if (&other != &to && other.state.place == to.state.place && Now() - other.stated <= 2) add(other.slot, other.state);
		std::sort(around.begin(), around.end(), [](auto & a, auto & b) { return a.first < b.first; });
		Writer w;
		w.u8(0);
		int n = 0;
		for (size_t i = 0; i < around.size() && i < (size_t)SHOWN; i++) {
			int every = i < 8 ? 1 : i < 16 ? 3 : 6;
			if ((tick + (unsigned)around[i].second.slot) % every) continue;
			Writer one;
			one.u8((uint8_t)around[i].second.slot);
			PutState(one, *around[i].second.state);
			if (one.size > w.room()) {
				w.data[0] = (uint8_t)n;
				Send(to, STATES, w);
				w = Writer();
				w.u8(0);
				n = 0;
			}
			w.bytes(one.data, one.size);
			n++;
		}
		if (n) {
			w.data[0] = (uint8_t)n;
			Send(to, STATES, w);
		}
	}
}

// Five times a second: what each player lacks of the graffiti, the chat and the list of players
static void SendUpdates(double now) {
	for (Player & to : s_players) {
		{
			Writer w;
			w.u32(Milliseconds());
			w.u32(to.sprayed);
			w.u16(to.said);
			w.u8((uint8_t)s_players.size());
			w.u16(to.itemed);
			const Account & account = s_painters[to.painter].account;
			w.u32(account.cash);
			w.u32(account.characters);
			w.bytes(account.tags, sizeof account.tags);
			// and where everyone is, after it, where a game before 0.9.16 does not look: of each player their slot and
			// the mission of the world they are in (NOWHERE: in none), for the map of the whole city
			w.u8((uint8_t)s_players.size());
			for (const Player & p : s_players) {
				w.u8((uint8_t)p.slot);
				w.u8((uint8_t)(p.state.place >= 9000 && p.state.place < 9000 + NOWHERE ? p.state.place - 9000 : NOWHERE));
			}
			Send(to, UPDATE, w);
		}
		if (to.itemsHave < s_itemNumber) {
			Writer w;
			w.u8(0);
			int n = 0;
			uint32_t last = to.itemsHave;
			for (const Did & did : s_items) {
				if (did.number <= to.itemsHave || n == 40) continue;
				last = did.number;
				if (did.slot == to.slot || did.place != to.state.place || now - did.at > 3) continue;
				w.u32(did.number);
				w.u8((uint8_t)did.slot);
				PutItem(w, did.item);
				n++;
			}
			w.data[0] = (uint8_t)n;
			if (n) Send(to, ITEMS, w);
			else to.itemsHave = last;   // (none of them for this one)
		}
		if (to.paintHave < s_paintRevision) {
			std::vector<int> changed;
			for (int tag = 0; tag < PAINT_TAGS; tag++)
				if (s_paint[tag].revision > to.paintHave) changed.push_back(tag);
			std::sort(changed.begin(), changed.end(), [](int a, int b) { return s_paint[a].revision < s_paint[b].revision; });
			Writer w;
			w.u32(to.paintHave);
			size_t n = std::min(changed.size(), (MAX_BODY - 5) / (4 + 2 + 3 * PAINT_MARKS));
			w.u8((uint8_t)n);
			for (size_t i = 0; i < n; i++) {
				w.u32(s_paint[changed[i]].revision);
				w.u16((uint16_t)changed[i]);
				w.bytes(s_paint[changed[i]].owner, sizeof s_paint[0].owner);
				w.bytes(s_paint[changed[i]].gang, sizeof s_paint[0].gang);
			}
			Send(to, PAINT, w);
		}
		if (to.linesHave < s_lineNumber) {
			Writer w;
			w.u8(0);
			int n = 0;
			std::vector<uint32_t> colours;
			Event * in = EventOf(to);
			for (const Line & line : s_lines) {
				if (line.number <= to.linesHave || (line.event && in && in->id != line.event)) continue;
				Writer one;
				one.u32(line.number);
				one.u8(line.kind);
				one.str(line.name);
				one.str(line.text);
				if (one.size + 3 * (colours.size() + 1) > w.room()) break;
				w.bytes(one.data, one.size);
				colours.push_back(line.colour);
				n++;
			}
			// the colour of each line's name, after the lines, where a game before 0.9.16 does not look: red, green
			// and blue, all 0 for none
			// (a painter's black is sent a shade off it, which nobody sees)
			for (uint32_t colour : colours) {
				if (colour == COLOURED) colour |= 1;
				w.u8((uint8_t)(colour >> 16)), w.u8((uint8_t)(colour >> 8)), w.u8((uint8_t)colour);
			}
			w.data[0] = (uint8_t)n;
			if (n) Send(to, CHATS, w);
			else to.linesHave = s_lineNumber;   // (lines too old to have been kept)
		}
		if (to.rosterHave != s_rosterRevision) {
			std::vector<Writer> parts(1);
			// (and the colour of each one's name, after a part's players, where a game before 0.9.16 does not look:
			// red, green and blue, all 0 for none, a painter's black a shade off it; so a part keeps room for them)
			std::vector<std::vector<uint32_t>> colours(1), cashes(1);
			auto wire = [](uint32_t colour) { return colour == COLOURED ? colour | 1 : colour; };
			auto room = [&](const Writer & one) {
				if (one.size + 7 * (colours.back().size() + 1) > parts.back().room() - 8) parts.emplace_back(), colours.emplace_back(), cashes.emplace_back();
			};
			for (Player & p : s_players) {
				Writer one;
				one.u8((uint8_t)p.slot);
				one.u16((uint16_t)(p.painter | (p.bot ? 0x8000 : 0)));   // (painters stay below 0x8000)
				one.u8((uint8_t)s_painters[p.painter].gang);
				one.u16((uint16_t)std::min<uint32_t>(s_painters[p.painter].wins, 65535));
				one.str(p.name);
				room(one);
				parts.back().bytes(one.data, one.size);
				colours.back().push_back(wire(s_painters[p.painter].colour));
				cashes.back().push_back(p.bot ? 0 : s_painters[p.painter].account.cash);
			}
			for (size_t i = 0; i < parts.size(); i++) {
				Writer w;
				w.u32(s_rosterRevision);
				w.u8((uint8_t)i);
				w.u8((uint8_t)parts.size());
				int n = 0;
				Reader count{ parts[i].data, parts[i].size };
				while (count.left) { count.u8(); count.u16(); count.u8(); count.u16(); count.str(); n++; }
				w.u8((uint8_t)n);
				w.bytes(parts[i].data, parts[i].size);
				for (uint32_t colour : colours[i]) w.u8((uint8_t)(colour >> 16)), w.u8((uint8_t)(colour >> 8)), w.u8((uint8_t)colour);
				// (then each one's cash, after the colours, where a game before 0.9.18 does not look)
				for (uint32_t cash : cashes[i]) w.u32(cash);
				Send(to, ROSTER, w);
			}
		}
		AskPieces(to, now);
	}
}

// ---- the program ------------------------------------------------------------------------------------------------------
static void Stop(int) { s_stop = true; }

static bool OpenSocket() {
#ifdef _WIN32
	WSADATA data;
	if (WSAStartup(MAKEWORD(2, 2), &data)) return false;
#endif
	s_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s_socket == INVALID_SOCKET) return false;
	sockaddr_in local = {};
	local.sin_family = AF_INET;
	local.sin_addr.s_addr = htonl(INADDR_ANY);
	local.sin_port = htons((uint16_t)s_port);
	if (bind(s_socket, (sockaddr *)&local, sizeof local)) return false;
#ifdef _WIN32
	u_long on = 1;
	ioctlsocket(s_socket, FIONBIO, &on);
	BOOL off = FALSE;
	DWORD bytes = 0;
	WSAIoctl(s_socket, _WSAIOW(IOC_VENDOR, 12), &off, sizeof off, nullptr, 0, &bytes, nullptr, nullptr);
#else
	fcntl(s_socket, F_SETFL, fcntl(s_socket, F_GETFL, 0) | O_NONBLOCK);
#endif
	int size = 1 << 20;
	setsockopt(s_socket, SOL_SOCKET, SO_RCVBUF, (const char *)&size, sizeof size);
	setsockopt(s_socket, SOL_SOCKET, SO_SNDBUF, (const char *)&size, sizeof size);
	return true;
}

static bool LoadKey() {
	std::vector<uint8_t> key;
	if (!ReadFile(s_data / "server.key", key) || key.size() != 32) {
		key.resize(32);
		if (!RandomBytes(key.data(), 32) || !WriteFile(s_data / "server.key", key.data(), 32)) return false;
		Log("made a new key for this server (server.key)");
	}
	memcpy(s_lastingSecret, key.data(), 32);
	crypto_x25519_public_key(s_lastingPublic, s_lastingSecret);
	return true;
}

int main(int argc, char ** argv) {
	std::string command;
	for (int i = 1; i + 1 < argc; i += 2) {
		std::string option = argv[i], value = argv[i + 1];
		if (option == "--port") s_port = atoi(value.c_str());
		else if (option == "--command") command = value;
		else if (option == "--name") s_name = value;
		else if (option == "--motd") s_motd = value;
		else if (option == "--players") s_most = std::max(1, std::min(MOST_PLAYERS, atoi(value.c_str())));
		else if (option == "--data") s_data = value;
		else { fprintf(stderr, "usage: jet2-server [--port N] [--name TEXT] [--motd TEXT] [--players N] [--data FOLDER] [--command TEXT]\n"); return 2; }
	}
#ifndef _WIN32
	signal(SIGPIPE, SIG_IGN);   // (a console connection that went away)
	if (!command.empty()) return SendCommand(command);
#endif
	std::error_code error;
	fs::create_directories(s_data / "pictures", error);
	fs::create_directories(s_data / "saves", error);
	for (auto & entry : fs::directory_iterator(s_data / "saves", error))
		if (entry.path().extension().empty()) s_saves++;
	if (!LoadKey()) { Log("could not read or make %s", (s_data / "server.key").string().c_str()); return 1; }
	if (!OpenSocket()) { Log("could not open UDP port %d", s_port); return 1; }
	LoadWorld();
	ReadLists();
	signal(SIGINT, Stop);
	signal(SIGTERM, Stop);
	std::thread(ConsoleThread).detach();
#ifndef _WIN32
	OpenConsoleSocket();
#endif
	Log("\"%s\" on UDP port %d, %d players at most; its key: %s", s_name.c_str(), s_port, s_most, Hex(s_lastingPublic, 32).c_str());

	double nextEvent = 0, nextState = 0, nextUpdate = 0, nextSecond = 0, nextSave = Now() + 60;
	unsigned tick = 0;
	while (!s_stop) {
		double now = Now();
		double wait = std::max(0.0, std::min(nextState, nextUpdate) - now);
		fd_set set;
		FD_ZERO(&set);
		FD_SET(s_socket, &set);
		timeval timeout = {};
		timeout.tv_usec = (int)(std::min(wait, 0.05) * 1e6);
		select((int)s_socket + 1, &set, nullptr, nullptr, &timeout);
		now = Now();
		if (FD_ISSET(s_socket, &set)) Receive(now);
#ifndef _WIN32
		ConsoleSocket();
#endif
		{
			std::deque<std::string> lines;
			{
				std::lock_guard<std::mutex> guard(s_consoleLock);
				lines.swap(s_console);
			}
			for (const std::string & line : lines)
				if (!line.empty()) {
					std::string answer = Command(line, nullptr);
					if (!answer.empty()) Log("%s", answer.c_str());
				}
		}
		if (now >= nextState) {
			nextState = std::max(nextState + 1.0 / 30, now - 0.1);
			SendStates(tick++);
		}
		if (now >= nextEvent) {
			nextEvent = now + 0.1;
			EventTick(now);
			// the roster again when a player's cash is another (it is over their head, beside their reputation): looked
			// at every few seconds, not sent with each spray that pays
			{
				static double looked;
				static uint64_t was;
				if (now - looked >= 3) {
					looked = now;
					uint64_t sum = 0;
					for (const Player & p : s_players) sum = sum * 1000003 + p.slot * 7919 + s_painters[p.painter].account.cash;
					if (sum != was) was = sum, s_rosterRevision++;
				}
			}
			SendEvent(now);
		}
		if (now >= nextUpdate) {
			nextUpdate = std::max(nextUpdate + 0.2, now - 0.5);
			SendUpdates(now);
		}
		if (now >= nextSecond) {
			nextSecond = now + 1;
			for (size_t i = 0; i < s_players.size();)
				if (now - s_players[i].heard > 15) Remove(i, "connection lost", false);
				else i++;
			for (size_t i = 0; i < s_pending.size();)   // (any of them: one that sends its story's save is heard of after it came)
				if (now - s_pending[i].at > 15) s_pending.erase(s_pending.begin() + i);
				else i++;
			for (size_t i = 0; i < s_links.size();)
				if (now > s_links[i].until) crypto_wipe(s_links[i].secret, 32), s_links.erase(s_links.begin() + i);
				else i++;
			for (size_t i = 0; i < s_uploads.size();)
				if (now - s_uploads[i].heard > 20) s_uploads.erase(s_uploads.begin() + i);
				else i++;
			for (size_t i = 0; i < s_pictures.size();)   // fetches whose painter has gone
				if (!s_pictures[i].whole && !Online(s_pictures[i].painter)) s_pictures.erase(s_pictures.begin() + i);
				else i++;
		}
		if (now >= nextSave) {
			nextSave = now + 60;
			ReadLists();   // (bans.txt and admins.txt may have been edited by hand)
			for (Player & p : s_players) s_painters[p.painter].seen = (uint64_t)time(nullptr);
			if (s_dirty) {
				SaveWorld();
				SweepPictures();
			}
		}
	}
	// (nobody is told: a game that is told the server closed leaves the world, and one that only stops hearing it
	// connects again by itself, as the bots do, once the server is back: an update is a few seconds' pause)
	for (size_t i = s_players.size(); i-- > 0;) Remove(i, "the server stopped", false);
	SaveWorld();
#ifndef _WIN32
	if (s_consoleSocket != INVALID_SOCKET) unlink((s_data / "console.sock").string().c_str());
#endif
	Log("stopped");
	return 0;
}
