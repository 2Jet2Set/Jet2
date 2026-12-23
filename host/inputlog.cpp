// Input logging, always on (JSRF_INPUTLOG=0 turns it off, for tests). Each run writes
// logs\session-YYYYMMDD-HHMMSS.jsrfinput next to the executable, with what's needed to replay it on another machine:
// the build, jsrf.ini, the saves and graffiti at boot, every pad change, and regular checkpoints of the first player.
// Test builds replay one with JSRF_REPLAY=file.
//
// Loads take a different time on each machine, so presses are timed in ticks from the start of a segment, not from
// boot. A new segment begins whenever HostFlowState changes, which includes the end of every load.
//
// Format, one line each, text:
//   JET2 INPUT LOG 2 ("JET2PC INPUT LOG" before 0.5.2)
//   version 0.3.8 / exe Jet2.exe <bytes> / recorded <date> / env JSRF_X=... / ini <a line of jsrf.ini>
//   file <path under save\> <bytes> <hex>
//   start
//   s <tick> <segment> <flow state>                                 a segment begins
//   m <tick> <segment> <rel> <mask>                                 pads plugged in (bit per port)
//   p <tick> <segment> <rel> <port> <buttons> <a0..a7> <lx> <ly> <rx> <ry>   a pad's whole state from then on
//   w|c <tick> <segment> <rel> <game s> <wall ms> <play> <chapter> <mission> <char> <x> <y> <z> <angle> <speed>
//   <random>
//     w: at a pad change; c: a checkpoint about once a second, which a replay checks
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include <string>
#include <vector>
#include <algorithm>
#include "host.h"
#include "video.h"
#include "inputlog.h"

unsigned long HostTicks();                       // host/device.cpp
double HostGameSeconds();
bool HostPlaying();                              // host/start.cpp
int HostFlowState();
void HostWhere(int * chapter, int * mission, int * character);
extern "C" int HostPlayerState(float * f, int * i);

#ifndef JET2_VERSION
#define JET2_VERSION "?"
#endif

static FILE * s_log;
static bool s_replaying;

static std::wstring ExeFolder() {
	wchar_t path[MAX_PATH];
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	std::wstring s = path;
	return s.substr(0, s.find_last_of(L'\\') + 1);
}

static std::wstring Widen(const char * s) {
	std::wstring w;
	while (*s) w += (wchar_t)(unsigned char)*s++;
	return w;
}

static std::wstring IniFile() {
	if (const char * own = getenv("JSRF_INI")) return Widen(own);
	return ExeFolder() + L"jsrf.ini";
}

static std::wstring SaveFolder() {
	if (const char * own = getenv("JSRF_SAVE")) return Widen(own);
	return ExeFolder() + L"save";
}

// Relative paths of every file under folder
static void Files(const std::wstring & folder, const std::wstring & rel, std::vector<std::wstring> & out) {
	WIN32_FIND_DATAW found;
	HANDLE h = FindFirstFileW((folder + L"\\" + rel + L"*").c_str(), &found);
	if (h == INVALID_HANDLE_VALUE) return;
	do {
		std::wstring name = found.cFileName;
		if (name == L"." || name == L"..") continue;
		if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) Files(folder, rel + name + L"\\", out);
		else out.push_back(rel + name);
	} while (FindNextFileW(h, &found));
	FindClose(h);
}

static void EmbedFile(const std::wstring & full, const std::wstring & rel) {
	FILE * in = _wfopen(full.c_str(), L"rb");
	if (!in) return;
	std::vector<unsigned char> bytes;
	unsigned char buffer[65536];
	size_t n;
	while ((n = fread(buffer, 1, sizeof buffer, in)) > 0) bytes.insert(bytes.end(), buffer, buffer + n);
	fclose(in);
	std::string name;
	for (wchar_t c : rel) name += c == L'\\' ? '/' : (char)c;
	fprintf(s_log, "file %s %u ", name.c_str(), (unsigned)bytes.size());
	static const char digits[] = "0123456789abcdef";
	std::string hex(bytes.size() * 2, '0');
	for (size_t i = 0; i < bytes.size(); i++) hex[2 * i] = digits[bytes[i] >> 4], hex[2 * i + 1] = digits[bytes[i] & 15];
	fputs(hex.c_str(), s_log);
	fputc('\n', s_log);
}


typedef unsigned long long Key;   // segment << 32 | ticks since it began
static unsigned long s_segment, s_segmentStart;
static int s_flow = -2;
static std::vector<int> s_flows;   // for a replay: each segment's recorded flow state
static bool s_diverged;

static void Diverged(const char * format, ...) {
	if (s_diverged) return;
	s_diverged = true;
	char text[512];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof text, format, args);
	va_end(args);
	HostLog("replay: diverged at tick %lu (segment %lu +%lu): %s", HostTicks(), s_segment, HostTicks() - s_segmentStart, text);
}

// Also starts a new segment if the flow changed
static Key Now() {
	unsigned long tick = HostTicks();
	int flow = HostFlowState();
	if (flow != s_flow) {
		if (s_flow != -2) s_segment++;
		s_flow = flow;
		s_segmentStart = tick;
		if (s_log) fprintf(s_log, "s %lu %lu %d\n", tick, s_segment, flow);
		if (s_replaying) {
			if (s_segment < s_flows.size() && s_flows[s_segment] != flow)
				Diverged("flow state %d, recorded %d", flow, s_flows[s_segment]);
			else if (s_segment >= s_flows.size() && !s_flows.empty())
				Diverged("flow state %d, past the recording's last segment", flow);
		}
	}
	return (Key)s_segment << 32 | (tick - s_segmentStart);
}

struct PadEntry { Key key; LogPad pad; };
struct WhereEntry { Key key; float x, y, z; int angle; };
static std::vector<PadEntry> s_pads[4];
static std::vector<std::pair<Key, DWORD>> s_masks;
static std::vector<WhereEntry> s_wheres;
static size_t s_padAt[4], s_maskAt, s_whereAt;

#ifdef JET2_TESTS
#include "replay.inc"
#else
static void LoadReplay(const char *) {}
#endif

static LARGE_INTEGER s_frequency, s_wallStart;

static double WallMs() {
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	return (now.QuadPart - s_wallStart.QuadPart) * 1000.0 / s_frequency.QuadPart;
}

static std::wstring s_path;   // this run's recording

bool InputLogCopy(const char * session, FILE * out, size_t most) {
	if (!session && !s_log) return false;
	if (!session) fflush(s_log);
	std::wstring path = session ? ExeFolder() + L"logs\\" + Widen(session) : s_path;
	FILE * in = _wfopen(path.c_str(), L"rb");
	if (!in) return false;
	std::string all;
	static char part[1 << 16];   // static because a crash report runs on a small stack
	for (size_t n; (n = fread(part, 1, sizeof part, in)) > 0;) all.append(part, n);
	fclose(in);
	std::string name;
	for (size_t i = path.find_last_of(L"\\/") + 1; i < path.size(); i++) name += (char)path[i];
	fprintf(out, "RECORDING %s %zu bytes (the run's input recording)\n", name.c_str(), all.size());
	size_t header = all.find("\nstart\n");
	header = header == std::string::npos ? 0 : header + 7;
	if (all.size() <= most || all.size() - header <= most / 2) {
		fwrite(all.data(), 1, all.size(), out);
	} else {
		// too long: keep the header (build, settings, saves) and the newest presses
		size_t from = all.find('\n', all.size() - most / 2) + 1;
		fwrite(all.data(), 1, header, out);
		fprintf(out, "# the oldest %zu bytes are left out here, the full recording is logs\\%s\n", from - header, name.c_str());
		fwrite(all.data() + from, 1, all.size() - from, out);
	}
	if (!all.empty() && all.back() != '\n') fputc('\n', out);
	fprintf(out, "RECORDING END\n");
	return true;
}

static void StartLog() {
	std::wstring folder = ExeFolder() + L"logs";
	CreateDirectoryW(folder.c_str(), nullptr);
	// the names sort by time
	const size_t KEPT_SESSIONS = 20;
	std::vector<std::wstring> old;
	WIN32_FIND_DATAW entry;
	HANDLE find = FindFirstFileW((folder + L"\\session-*.jsrfinput").c_str(), &entry);
	if (find != INVALID_HANDLE_VALUE) {
		do old.push_back(entry.cFileName);
		while (FindNextFileW(find, &entry));
		FindClose(find);
	}
	std::sort(old.begin(), old.end());
	for (size_t i = 0; i + KEPT_SESSIONS - 1 < old.size(); i++) DeleteFileW((folder + L"\\" + old[i]).c_str());
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t name[64];
	swprintf_s(name, L"\\session-%04d%02d%02d-%02d%02d%02d.jsrfinput", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	s_path = folder + name;
	s_log = _wfopen(s_path.c_str(), L"w");
	if (!s_log) return;
	setvbuf(s_log, nullptr, _IOFBF, 1 << 16);
	fprintf(s_log, "JET2 INPUT LOG 2\nversion %s\n", JET2_VERSION);
	wchar_t exe[MAX_PATH];
	GetModuleFileNameW(nullptr, exe, MAX_PATH);
	WIN32_FILE_ATTRIBUTE_DATA data = {};
	GetFileAttributesExW(exe, GetFileExInfoStandard, &data);
	std::string exeName;
	for (const wchar_t * p = wcsrchr(exe, L'\\') + 1; *p; p++) exeName += (char)*p;
	fprintf(s_log, "exe %s %lu\n", exeName.c_str(), data.nFileSizeLow);
	fprintf(s_log, "recorded %04d-%02d-%02d %02d:%02d:%02d\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	for (char ** e = _environ; e && *e; e++)
		if (!strncmp(*e, "JSRF_", 5)) fprintf(s_log, "env %s\n", *e);
	if (FILE * ini = _wfopen(IniFile().c_str(), L"r")) {
		char line[512];
		while (fgets(line, sizeof line, ini)) {
			line[strcspn(line, "\r\n")] = 0;
			if (!strncmp(line, "serverkey=", 10)) continue;   // never log the server's key
			if (line[0]) fprintf(s_log, "ini %s\n", line);
		}
		fclose(ini);
	}
	// the game's save, and an older version's in save\U (host/files.cpp moves it). Never the online key.
	std::vector<std::wstring> files;
	if (GetFileAttributesW((SaveFolder() + L"\\JSRFDATA.SAV").c_str()) != INVALID_FILE_ATTRIBUTES) files.push_back(L"JSRFDATA.SAV");
	Files(SaveFolder(), L"U\\", files);
	for (const std::wstring & rel : files) EmbedFile(SaveFolder() + L"\\" + rel, rel);
	// the player's graffiti, stored under graffiti/
	std::wstring mods = getenv("JSRF_SAVE") ? SaveFolder() : ExeFolder() + L"mods";
	files.clear();
	Files(mods, L"graffiti\\", files);
	for (const std::wstring & rel : files) EmbedFile(mods + L"\\" + rel, rel);
	fprintf(s_log, "start\n");
	fflush(s_log);
	HostLog("input logging to logs%ls", name);
}

// runs at boot, before the game reads its saves
static struct InputLogInit {
	InputLogInit() {
		QueryPerformanceFrequency(&s_frequency);
		QueryPerformanceCounter(&s_wallStart);
#ifdef JET2_TESTS
		if (const char * replay = getenv("JSRF_REPLAY")) { LoadReplay(replay); return; }
#endif
		const char * env = getenv("JSRF_INPUTLOG");
		if (!env || atoi(env) != 0) StartLog();
	}
} s_inputLogInit;


static void Where(char kind, unsigned long tick, Key key) {
	float f[5] = {};
	int i[5] = {};
	int ch = 0, mi = 0, chr = 0;
	HostWhere(&ch, &mi, &chr);
	int playing = HostPlaying() && HostPlayerState(f, i) ? 1 : 0;
	fprintf(s_log, "%c %lu %lu %lu %.4f %.1f %d %d %d %d %.3f %.3f %.3f %d %.4f %08X\n", kind, tick, (unsigned long)(key >> 32),
	        (unsigned long)(key & 0xFFFFFFFF), HostGameSeconds(), WallMs(), playing, ch, mi, chr, f[0], f[1], f[2], i[1], f[3],
	        (unsigned)i[4]);
}

bool InputReplaying() { return s_replaying; }

static LogPad s_shown[4];
LogPad InputLogShown(int port) { return s_shown[port & 3]; }

void InputLogPad(int port, LogPad & pad) {
	if (!s_replaying) s_shown[port] = pad;
	if (!s_replaying && !s_log) return;
	Key key = Now();
	if (s_replaying) {
		std::vector<PadEntry> & list = s_pads[port];
		size_t & at = s_padAt[port];
		while (at < list.size() && list[at].key <= key) at++;
		pad = at ? list[at - 1].pad : LogPad{};
		s_shown[port] = pad;
		return;
	}
	static LogPad last[4];
	static bool any[4];
	if (any[port] && !memcmp(&pad, &last[port], sizeof pad)) return;
	any[port] = true;
	last[port] = pad;
	unsigned long tick = HostTicks();
	fprintf(s_log, "p %lu %lu %lu %d %u", tick, (unsigned long)(key >> 32), (unsigned long)(key & 0xFFFFFFFF), port, pad.buttons);
	for (int i = 0; i < 8; i++) fprintf(s_log, " %u", pad.analog[i]);
	fprintf(s_log, " %d %d %d %d\n", pad.lx, pad.ly, pad.rx, pad.ry);
	Where('w', tick, key);
}

DWORD InputLogMask(DWORD mask) {
	if (!s_replaying && !s_log) return mask;
	Key key = Now();
	if (s_replaying) {
		while (s_maskAt < s_masks.size() && s_masks[s_maskAt].first <= key) s_maskAt++;
		return s_maskAt ? s_masks[s_maskAt - 1].second : 1;
	}
	static DWORD last = ~0u;
	if (mask != last) {
		last = mask;
		fprintf(s_log, "m %lu %lu %lu %lu\n", HostTicks(), (unsigned long)(key >> 32), (unsigned long)(key & 0xFFFFFFFF), mask);
	}
	return mask;
}

// Called once a frame from Present (host/device.cpp)
void HostFastOff();   // host/device.cpp

void InputLogFrame() {
	if (!s_replaying && !s_log) return;
	Key key = Now();
	unsigned long tick = HostTicks();
	static const unsigned long handover = getenv("JSRF_REPLAY_HANDOVER") ? strtoul(getenv("JSRF_REPLAY_HANDOVER"), nullptr, 10) : 0;
	if (s_replaying && handover && tick >= handover) {
		s_replaying = false;
		HostFastOff();
		HostLog("replay: handed over to the player at tick %lu%s", tick, s_diverged ? " (it had diverged)" : "");
		return;
	}
	if (s_log) {
		static unsigned long lastWhere;
		if (tick - lastWhere >= (unsigned long)g_options.logic) {
			lastWhere = tick;
			Where('c', tick, key);
			fflush(s_log);
		}
		return;
	}
	while (s_whereAt < s_wheres.size() && s_wheres[s_whereAt].key < key) s_whereAt++;   // skip ticks that weren't shown
	if (s_whereAt >= s_wheres.size() || s_wheres[s_whereAt].key != key) return;
	const WhereEntry & w = s_wheres[s_whereAt++];
	float f[5] = {};
	int i[5] = {};
	if (!HostPlayerState(f, i)) {
		Diverged("no player, recorded at %.3f %.3f %.3f", w.x, w.y, w.z);
		return;
	}
	float d = fabsf(f[0] - w.x) + fabsf(f[1] - w.y) + fabsf(f[2] - w.z);
	if (d > 0.01f)
		Diverged("recorded %.3f %.3f %.3f, here %.3f %.3f %.3f", w.x, w.y, w.z, f[0], f[1], f[2]);
	if (s_whereAt == s_wheres.size())
		HostLog("replay: last checkpoint at tick %lu, %s", tick, s_diverged ? "diverged" : "matched throughout");
}

static struct InputLogExit { ~InputLogExit() { if (s_log) fflush(s_log); } } s_inputLogExit;
