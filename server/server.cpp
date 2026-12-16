// jet2-server: the online world. One program on one machine the internet can reach; every player's game connects to
// it, and it is the world they share: who is where, what they say, and who sprayed which mark of every tag. It needs
// none of the game's files.
//
//     jet2-server [--port 52277] [--name "Tokyo-to"] [--motd "text"] [--players 64] [--data jet2-world]
//     jet2-server --command "who" [--data jet2-world]      (a command to the one running with that data folder)
//
// What it keeps, in the data folder: its key (server.key: a game may be told its public half to check it is talking
// to this server), the world's graffiti (world.dat: who owns each mark, and each painter's choice of graffiti, saved
// every minute and when it stops), the pictures players drew (pictures/), and two lists it reads again every minute:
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
#include <sys/random.h>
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
#include <atomic>
#include <chrono>
#include <deque>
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
	std::string name;
	bool known;          // whether choice is theirs yet
	Choice choice;
	uint64_t seen;       // when they were last here (seconds since 1970)
	int marks;           // how many marks of the world are theirs
};
static std::vector<Painter> s_painters(1);   // [0]: nobody
struct Paint { uint16_t owner[PAINT_MARKS]; uint32_t revision; };
static Paint s_paint[PAINT_TAGS];
static uint32_t s_paintRevision;
static bool s_dirty;

static int PainterOf(const uint8_t key[16]) {
	for (size_t id = 1; id < s_painters.size(); id++)
		if (!memcmp(s_painters[id].key, key, 16)) return (int)id;
	return 0;
}

static bool Online(int painter);

// A painter's id for this key: theirs, or a new one; when all are taken, the one of a painter who has no mark left
// and was here longest ago
static int NewPainter(const uint8_t key[16], const std::string & name) {
	int id = PainterOf(key);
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
	p.name = name;
	s_dirty = true;
	return id;
}

static void Painted(int tag, int mark, int painter) {
	uint16_t & owner = s_paint[tag].owner[mark];
	if (owner == painter) return;
	if (owner && owner < s_painters.size()) s_painters[owner].marks--;
	owner = (uint16_t)painter;
	s_painters[painter].marks++;
	s_paint[tag].revision = ++s_paintRevision;
	s_dirty = true;
}

// world.dat: "J2W1", a version, the paint revision; each tag's revision and owners; the painters
static void SaveWorld() {
	std::vector<uint8_t> out;
	auto put = [&](const void * p, size_t n) { out.insert(out.end(), (const uint8_t *)p, (const uint8_t *)p + n); };
	auto u32 = [&](uint32_t v) { put(&v, 4); };
	put("J2W1", 4);
	u32(1);
	u32(s_paintRevision);
	for (const Paint & p : s_paint) {
		u32(p.revision);
		put(p.owner, sizeof p.owner);
	}
	u32((uint32_t)s_painters.size() - 1);
	for (size_t id = 1; id < s_painters.size(); id++) {
		const Painter & p = s_painters[id];
		put(p.key, 16);
		uint8_t n = (uint8_t)p.name.size();
		put(&n, 1);
		put(p.name.data(), n);
		uint8_t known = p.known;
		put(&known, 1);
		put(&p.choice.custom, 1);
		put(p.choice.tag, SIZES);
		put(p.choice.hash, sizeof p.choice.hash);
		put(&p.seen, 8);
	}
	if (WriteFile(s_data / "world.dat", out.data(), out.size())) s_dirty = false;
	else Log("could not write %s", (s_data / "world.dat").string().c_str());
}

static void LoadWorld() {
	std::vector<uint8_t> in;
	if (!ReadFile(s_data / "world.dat", in)) return;
	Reader r{ in.data(), in.size() };
	char magic[4];
	r.bytes(magic, 4);
	if (memcmp(magic, "J2W1", 4) || r.u32() != 1) { Log("world.dat is not a world of this version: a new one is begun"); return; }
	s_paintRevision = r.u32();
	for (Paint & p : s_paint) {
		p.revision = r.u32();
		r.bytes(p.owner, sizeof p.owner);
	}
	uint32_t count = r.u32();
	if (!r.ok || count > 65535) { Log("world.dat is damaged: a new world is begun"); memset(s_paint, 0, sizeof s_paint); s_paintRevision = 0; return; }
	for (uint32_t i = 0; i < count && r.ok; i++) {
		Painter p = {};
		r.bytes(p.key, 16);
		p.name = r.str();
		p.known = r.u8() != 0;
		p.choice.custom = r.u8() & 31;
		r.bytes(p.choice.tag, SIZES);
		r.bytes(p.choice.hash, sizeof p.choice.hash);
		p.seen = r.u64();
		s_painters.push_back(p);
	}
	for (Paint & p : s_paint)
		for (uint16_t & owner : p.owner) {
			if (owner >= s_painters.size()) owner = 0;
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
		if (!p.known || (!p.marks && !Online((int)id))) continue;
		for (int size = 0; size < SIZES; size++)
			if (p.choice.custom >> size & 1) named.insert(PicturePath(size, p.choice.hash[size]).filename().string());
	}
	std::error_code error;
	for (auto & entry : fs::directory_iterator(s_data / "pictures", error)) {
		std::string name = entry.path().filename().string();
		if (!named.count(name) && name.find(".new") == std::string::npos) fs::remove(entry.path(), error);
	}
}

// ---- chat -----------------------------------------------------------------------------------------------------------
// Every line said, and every notice of a player who came or went, is numbered; a game says the number it has
// everything up to, and is sent the lines after it.
struct Line { uint32_t number; uint8_t kind; std::string name, text; };   // kind 0: said; 1: a notice
static std::deque<Line> s_lines;
static uint32_t s_lineNumber;

static void Say(uint8_t kind, const std::string & name, const std::string & text) {
	s_lines.push_back({ ++s_lineNumber, kind, name, text });
	while (s_lines.size() > 100) s_lines.pop_front();
	Log("%s%s%s", name.c_str(), name.empty() ? "" : ": ", text.c_str());
}

// ---- players --------------------------------------------------------------------------------------------------------
struct Pending { sockaddr_in address; uint32_t session; Link link; uint8_t game[32]; uint8_t welcome[HEADER + 80]; size_t size; double at; };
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
	double sprays, sprayAt, lines, lineAt, pieces, pieceAt, choicesAsked, choiceAt;
	double updated, piecesAsked;
	uint32_t echo;               // the time of theirs they last sent
};
static std::vector<Player> s_players;
static uint32_t s_rosterRevision = 1;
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
	count = std::min(rate * 2, count + (now - at) * rate);
	at = now;
	if (count < 1) return false;
	count -= 1;
	return true;
}

// ---- commands: the console's, and an admin's in the chat -------------------------------------------------------------
static std::string Command(const std::string & line, Player * by) {
	std::string word = line.substr(0, line.find(' ')), rest = line.find(' ') == std::string::npos ? "" : line.substr(line.find(' ') + 1);
	bool admin = !by || by->admin;
	if (word == "who" || word == "list") {
		std::string list = std::to_string(s_players.size()) + " of " + std::to_string(s_most) + " here:";
		for (Player & p : s_players) {
			list += " " + p.name;
			if (!by) list += " (" + std::to_string(p.slot) + ", " + IpText(p.address) + ", " + Hex(s_painters[p.painter].key, 16) + ")";
			list += ",";
		}
		if (!s_players.empty()) list.pop_back();
		return list;
	}
	if (!admin) return word == "help" ? "/who lists the players here." : "Only an admin can do that. /who lists the players here.";
	if (word == "help")
		return "who, kick NAME (NAME* for everyone whose name begins so), ban NAME, unban KEY-or-IP, op NAME, deop NAME, say TEXT, reload (bans.txt and admins.txt), "
		       "save" + std::string(by ? "" : ", stop");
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
		Say(1, "", rest.substr(0, CHAT_MAX));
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
	if (!r.ok) return;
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
	int painter = NewPainter(key, name);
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
	p.linesHave = s_lineNumber;   // (the lines said before they came are not theirs)
	s_painters[painter].name = p.name;
	s_painters[painter].seen = (uint64_t)time(nullptr);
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
	if (!painter.known) return;
	int budget = 12;
	for (int size = 0; size < SIZES && budget > 0; size++) {
		if (!(painter.choice.custom >> size & 1)) continue;
		uint64_t hash = painter.choice.hash[size];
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
	uint32_t paintHave = r.u32(), linesHave = r.u32(), rosterHave = r.u32();
	bool chosen = r.u8() != 0;
	Choice choice;
	GetChoice(r, choice);
	if (!r.ok) return;
	p.paintHave = paintHave <= s_paintRevision ? paintHave : 0;
	p.linesHave = linesHave <= s_lineNumber ? linesHave : s_lineNumber;
	p.rosterHave = rosterHave;
	if (chosen) {
		Painter & painter = s_painters[p.painter];
		if (!painter.known || memcmp(&painter.choice, &choice, sizeof choice)) s_dirty = true;
		painter.known = true;
		painter.choice = choice;
	}
	// their sprays, in the order they made them: each once, and no faster than a player sprays
	for (int n = r.u8(); n > 0; n--) {
		uint32_t number = r.u32();
		int tag = r.u16(), mark = r.u8();
		if (!r.ok) break;
		if (number <= p.sprayed) continue;
		if (!Allowed(p.sprays, p.sprayAt, 10, now)) break;
		p.sprayed = number;
		if (tag < PAINT_TAGS && mark < PAINT_MARKS) Painted(tag, mark, p.painter);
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
			for (Player & q : s_players)
				if (q.slot == slot && !answer.empty()) Notice(q, answer);
			return;
		}
		if (!Allowed(p.lines, p.lineAt, 0.8, now)) { Notice(p, "Slow down."); continue; }
		Say(0, p.name, text);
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
			// a session that has not joined yet: JOIN alone
			for (size_t i = 0; i < s_pending.size(); i++) {
				Pending & pending = s_pending[i];
				if (pending.session != session || type != JOIN) continue;
				if (!Open(pending.link, packet, (size_t)got, bodySize)) break;
				Reader r{ packet + HEADER, bodySize };
				pending.address = from;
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
		if (++p.packets > 150) continue;   // faster than any game sends: not listened to for the rest of the second
		p.heard = now;
		Reader r{ packet + HEADER, bodySize };
		switch (type) {
		case JOIN: Accept(p); break;   // the answer was lost
		case STATE: {
			GhostState state;
			if (GetState(r, state)) { p.state = state; p.stated = now; }
			break;
		}
		case STATUS: Status(p, r, now); break;
		case CHOICEASK: {
			if (!Allowed(p.choicesAsked, p.choiceAt, 20, now)) break;
			Writer w;
			w.u8(0);
			int n = 0;
			for (int count = std::min<int>(r.u8(), 24); count > 0; count--) {
				int id = r.u16();
				if (!r.ok) break;
				if (id <= 0 || id >= (int)s_painters.size() || !s_painters[id].known) continue;
				w.u16((uint16_t)id);
				PutChoice(w, s_painters[id].choice);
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
		std::vector<std::pair<float, Player *>> around;
		for (Player & other : s_players) {
			if (&other == &to || other.state.place != to.state.place || Now() - other.stated > 2) continue;
			float dx = other.state.position[0] - to.state.position[0], dy = other.state.position[1] - to.state.position[1],
			      dz = other.state.position[2] - to.state.position[2];
			around.push_back({ dx * dx + dy * dy + dz * dz, &other });
		}
		std::sort(around.begin(), around.end(), [](auto & a, auto & b) { return a.first < b.first; });
		Writer w;
		w.u8(0);
		int n = 0;
		for (size_t i = 0; i < around.size() && i < (size_t)SHOWN; i++) {
			int every = i < 8 ? 1 : i < 16 ? 3 : 6;
			if ((tick + (unsigned)around[i].second->slot) % every) continue;
			Writer one;
			one.u8((uint8_t)around[i].second->slot);
			PutState(one, around[i].second->state);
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
			Send(to, UPDATE, w);
		}
		if (to.paintHave < s_paintRevision) {
			std::vector<int> changed;
			for (int tag = 0; tag < PAINT_TAGS; tag++)
				if (s_paint[tag].revision > to.paintHave) changed.push_back(tag);
			std::sort(changed.begin(), changed.end(), [](int a, int b) { return s_paint[a].revision < s_paint[b].revision; });
			Writer w;
			w.u32(to.paintHave);
			size_t n = std::min(changed.size(), (MAX_BODY - 5) / (4 + 2 + 2 * PAINT_MARKS));
			w.u8((uint8_t)n);
			for (size_t i = 0; i < n; i++) {
				w.u32(s_paint[changed[i]].revision);
				w.u16((uint16_t)changed[i]);
				w.bytes(s_paint[changed[i]].owner, sizeof s_paint[0].owner);
			}
			Send(to, PAINT, w);
		}
		if (to.linesHave < s_lineNumber) {
			Writer w;
			w.u8(0);
			int n = 0;
			for (const Line & line : s_lines) {
				if (line.number <= to.linesHave) continue;
				Writer one;
				one.u32(line.number);
				one.u8(line.kind);
				one.str(line.name);
				one.str(line.text);
				if (one.size > w.room()) break;
				w.bytes(one.data, one.size);
				n++;
			}
			w.data[0] = (uint8_t)n;
			if (n) Send(to, CHATS, w);
			else to.linesHave = s_lineNumber;   // (lines too old to have been kept)
		}
		if (to.rosterHave != s_rosterRevision) {
			std::vector<Writer> parts(1);
			for (Player & p : s_players) {
				Writer one;
				one.u8((uint8_t)p.slot);
				one.u16((uint16_t)(p.painter | (p.bot ? 0x8000 : 0)));   // (painters stay below 0x8000)
				one.str(p.name);
				if (one.size > parts.back().room() - 8) parts.emplace_back();
				parts.back().bytes(one.data, one.size);
			}
			for (size_t i = 0; i < parts.size(); i++) {
				Writer w;
				w.u32(s_rosterRevision);
				w.u8((uint8_t)i);
				w.u8((uint8_t)parts.size());
				int n = 0;
				Reader count{ parts[i].data, parts[i].size };
				while (count.left) { count.u8(); count.u16(); count.str(); n++; }
				w.u8((uint8_t)n);
				w.bytes(parts[i].data, parts[i].size);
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

	double nextState = 0, nextUpdate = 0, nextSecond = 0, nextSave = Now() + 60;
	unsigned tick = 0;
	while (!s_stop) {
		double now = Now();
		double wait = std::max(0.0, std::min(nextState, nextUpdate) - now);
		fd_set set;
		FD_ZERO(&set);
		FD_SET(s_socket, &set);
		timeval timeout = { 0, (long)(std::min(wait, 0.05) * 1e6) };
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
		if (now >= nextUpdate) {
			nextUpdate = std::max(nextUpdate + 0.2, now - 0.5);
			SendUpdates(now);
		}
		if (now >= nextSecond) {
			nextSecond = now + 1;
			for (size_t i = 0; i < s_players.size();)
				if (now - s_players[i].heard > 15) Remove(i, "connection lost", false);
				else i++;
			while (!s_pending.empty() && now - s_pending.front().at > 15) s_pending.pop_front();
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
	for (size_t i = s_players.size(); i-- > 0;) Remove(i, "the server stopped", true);
	SaveWorld();
#ifndef _WIN32
	if (s_consoleSocket != INVALID_SOCKET) unlink((s_data / "console.sock").string().c_str());
#endif
	Log("stopped");
	return 0;
}
