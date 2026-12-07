// Input logging: the launcher's "Input logging" (jsrf.ini "inputlog=1", or JSRF_INPUTLOG=1) writes one file,
// logs\session-YYYYMMDD-HHMMSS.jsrfinput beside the executable, that holds everything needed to play the session again on
// another machine: the build, the settings (jsrf.ini as it was), the saves as they were at boot (save\U and save\T),
// then every change of every pad (after the keyboard is mapped onto the first) on the game's tick it was read on, which
// pads were plugged in when, and where the first player was (stage, position, angle, speed, the game's random number)
// at each change and once a second, with the game's clock and the wall clock beside it.
//
// JSRF_REPLAY=file plays one back (tools/replay.py sets it up): the pads and their plugging come from the file by tick,
// the real pads and keyboard are ignored, and each "where" line is checked against the game's own; the first that
// differs is logged ("replay: diverged ...") so a replay that went its own way says where.
//
// Format, a line each, text:
//   JET2PC INPUT LOG 1
//   version 0.3.8 / exe jsrf.exe <bytes> / recorded <date> / env JSRF_X=... / ini <a line of jsrf.ini>
//   file <path under save\> <bytes> <hex>
//   start
//   m <tick> <mask>                                         pads plugged in (bit per port)
//   p <tick> <port> <buttons> <a0..a7> <lx> <ly> <rx> <ry>  a pad's whole state, from this tick on
//   w|c <tick> <game s> <wall ms> <play> <chapter> <mission> <char> <x> <y> <z> <angle> <speed> <random>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>
#include "host.h"
#include "video.h"
#include "inputlog.h"
// "w": where the player was at a pad change (mid-tick); "c": a checkpoint, at the end of a frame once a second, the
// ones a replay checks

unsigned long HostTicks();                       // host/device.cpp
double HostGameSeconds();
bool HostPlaying();                              // host/start.cpp
void HostWhere(int * chapter, int * mission, int * character);
extern "C" int HostPlayerState(float * f, int * i);

#ifndef JET2PC_VERSION
#define JET2PC_VERSION "?"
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

static bool IniWantsLog() {
	FILE * f = _wfopen(IniFile().c_str(), L"r");
	if (!f) return false;
	char line[256];
	bool on = false;
	while (fgets(line, sizeof line, f))
		if (!strncmp(line, "inputlog=", 9)) on = atoi(line + 9) != 0;
	fclose(f);
	return on;
}

// every file under folder (relative paths with '/'), for the saves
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

// ---- replay -----------------------------------------------------------------------------------------------------------
struct PadEntry { unsigned long tick; LogPad pad; };
struct WhereEntry { unsigned long tick; float x, y, z; int angle; };
static std::vector<PadEntry> s_pads[4];
static std::vector<std::pair<unsigned long, DWORD>> s_masks;
static std::vector<WhereEntry> s_wheres;
static size_t s_padAt[4], s_maskAt, s_whereAt;
static bool s_diverged;

static void LoadReplay(const char * path) {
	FILE * f = fopen(path, "r");
	if (!f) { HostLog("replay: cannot open %s", path); return; }
	s_replaying = true;
	static char line[1 << 16];
	bool started = false;
	while (fgets(line, sizeof line, f)) {
		size_t len = strlen(line);
		if (len && line[len - 1] != '\n' && !feof(f)) {   // a long "file" line: skipped to its end
			int c;
			while ((c = fgetc(f)) != EOF && c != '\n') {}
			continue;
		}
		if (!started) { started = !strncmp(line, "start", 5); continue; }
		unsigned long tick;
		if (line[0] == 'p') {
			unsigned port, b, a[8];
			int lx, ly, rx, ry;
			if (sscanf(line + 1, "%lu %u %u %u %u %u %u %u %u %u %u %d %d %d %d", &tick, &port, &b, &a[0], &a[1], &a[2], &a[3],
			           &a[4], &a[5], &a[6], &a[7], &lx, &ly, &rx, &ry) != 15 || port > 3) continue;
			PadEntry e = { tick };
			e.pad.buttons = (WORD)b;
			for (int i = 0; i < 8; i++) e.pad.analog[i] = (BYTE)a[i];
			e.pad.lx = (SHORT)lx, e.pad.ly = (SHORT)ly, e.pad.rx = (SHORT)rx, e.pad.ry = (SHORT)ry;
			s_pads[port].push_back(e);
		} else if (line[0] == 'm') {
			unsigned mask;
			if (sscanf(line + 1, "%lu %u", &tick, &mask) == 2) s_masks.push_back({ tick, (DWORD)mask });
		} else if (line[0] == 'c') {
			double seconds, wall;
			int play, ch, mi, chr, angle;
			float x, y, z;
			if (sscanf(line + 1, "%lu %lf %lf %d %d %d %d %f %f %f %d", &tick, &seconds, &wall, &play, &ch, &mi, &chr, &x, &y,
			           &z, &angle) == 11 && play)
				s_wheres.push_back({ tick, x, y, z, angle });
		}
	}
	fclose(f);
	HostLog("replay: %s, %u/%u/%u/%u pad states, %u checkpoints", path, (unsigned)s_pads[0].size(),
	        (unsigned)s_pads[1].size(), (unsigned)s_pads[2].size(), (unsigned)s_pads[3].size(), (unsigned)s_wheres.size());
}

// ---- recording ---------------------------------------------------------------------------------------------------------
static LARGE_INTEGER s_frequency, s_wallStart;

static double WallMs() {
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	return (now.QuadPart - s_wallStart.QuadPart) * 1000.0 / s_frequency.QuadPart;
}

static void StartLog() {
	std::wstring folder = ExeFolder() + L"logs";
	CreateDirectoryW(folder.c_str(), nullptr);
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t name[64];
	swprintf_s(name, L"\\session-%04d%02d%02d-%02d%02d%02d.jsrfinput", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	s_log = _wfopen((folder + name).c_str(), L"w");
	if (!s_log) return;
	setvbuf(s_log, nullptr, _IOFBF, 1 << 16);
	fprintf(s_log, "JET2PC INPUT LOG 1\nversion %s\n", JET2PC_VERSION);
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
			if (line[0]) fprintf(s_log, "ini %s\n", line);
		}
		fclose(ini);
	}
	// the saves (U: the saved games, T: the title's own); Z: is a cache of the disc and is made again
	std::vector<std::wstring> files;
	Files(SaveFolder(), L"U\\", files);
	Files(SaveFolder(), L"T\\", files);
	for (const std::wstring & rel : files) EmbedFile(SaveFolder() + L"\\" + rel, rel);
	fprintf(s_log, "start\n");
	fflush(s_log);
	HostLog("input logging to logs%ls", name);
}

// at boot, before the game reads its saves
static struct InputLogInit {
	InputLogInit() {
		QueryPerformanceFrequency(&s_frequency);
		QueryPerformanceCounter(&s_wallStart);
		if (const char * replay = getenv("JSRF_REPLAY")) { LoadReplay(replay); return; }
		const char * env = getenv("JSRF_INPUTLOG");
		if (env ? atoi(env) != 0 : IniWantsLog()) StartLog();
	}
} s_inputLogInit;

static void Where(char kind, unsigned long tick) {
	float f[5] = {};
	int i[5] = {};
	int ch = 0, mi = 0, chr = 0;
	HostWhere(&ch, &mi, &chr);
	bool playing = HostPlaying() && HostPlayerState(f, i);
	fprintf(s_log, "%c %lu %.4f %.1f %d %d %d %d %.3f %.3f %.3f %d %.4f %08X\n", kind, tick, HostGameSeconds(), WallMs(), playing,
	        ch, mi, chr, f[0], f[1], f[2], i[1], f[3], (unsigned)i[4]);
}

bool InputReplaying() { return s_replaying; }

void InputLogPad(int port, LogPad & pad) {
	unsigned long tick = HostTicks();
	if (s_replaying) {
		std::vector<PadEntry> & list = s_pads[port];
		size_t & at = s_padAt[port];
		while (at < list.size() && list[at].tick <= tick) at++;
		pad = at ? list[at - 1].pad : LogPad{};
		return;
	}
	if (!s_log) return;
	static LogPad last[4];
	static bool any[4];
	if (any[port] && !memcmp(&pad, &last[port], sizeof pad)) return;
	any[port] = true;
	last[port] = pad;
	fprintf(s_log, "p %lu %d %u", tick, port, pad.buttons);
	for (int i = 0; i < 8; i++) fprintf(s_log, " %u", pad.analog[i]);
	fprintf(s_log, " %d %d %d %d\n", pad.lx, pad.ly, pad.rx, pad.ry);
	Where('w', tick);
}

DWORD InputLogMask(DWORD mask) {
	unsigned long tick = HostTicks();
	if (s_replaying) {
		while (s_maskAt < s_masks.size() && s_masks[s_maskAt].first <= tick) s_maskAt++;
		return s_maskAt ? s_masks[s_maskAt - 1].second : 1;
	}
	static DWORD last = ~0u;
	if (s_log && mask != last) {
		last = mask;
		fprintf(s_log, "m %lu %lu\n", tick, mask);
	}
	return mask;
}

// Once a frame (host/device.cpp Present): a "where" line a second while recording; the checkpoints while replaying.
void InputLogFrame() {
	unsigned long tick = HostTicks();
	if (s_log) {
		static unsigned long lastWhere;
		if (tick - lastWhere >= (unsigned long)g_options.logic) {
			lastWhere = tick;
			Where('c', tick);
			fflush(s_log);
		}
		return;
	}
	if (!s_replaying) return;
	while (s_whereAt < s_wheres.size() && s_wheres[s_whereAt].tick < tick) s_whereAt++;   // a tick no frame was shown at
	if (s_whereAt >= s_wheres.size() || s_wheres[s_whereAt].tick != tick) return;
	const WhereEntry & w = s_wheres[s_whereAt++];
	float f[5] = {};
	int i[5] = {};
	if (!HostPlayerState(f, i)) return;
	float d = fabsf(f[0] - w.x) + fabsf(f[1] - w.y) + fabsf(f[2] - w.z);
	if (d > 0.01f && !s_diverged) {
		s_diverged = true;
		HostLog("replay: diverged at tick %lu (%.2f s): recorded %.3f %.3f %.3f, here %.3f %.3f %.3f", tick,
		        HostGameSeconds(), w.x, w.y, w.z, f[0], f[1], f[2]);
	}
	if (s_whereAt == s_wheres.size())
		HostLog("replay: last checkpoint at tick %lu, %s", tick, s_diverged ? "diverged" : "matched throughout");
}

// at exit, what is left
static struct InputLogExit { ~InputLogExit() { if (s_log) fflush(s_log); } } s_inputLogExit;
