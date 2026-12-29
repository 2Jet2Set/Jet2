#include <windows.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <algorithm>
#include <exception>
#include <filesystem>
#include <string>
#include <vector>
#include "posix/sys.h"
#include "host.h"
#include "video.h"
#include "inputlog.h"

namespace fs = std::filesystem;

// The last RECENT lines logged, for F12 reports
static const int RECENT = 200;
static char s_recent[RECENT][256];
static int s_recentNext;
static SRWLOCK s_recentLock = SRWLOCK_INIT;

// The flight recorder: the last EVENTS small events (files, large allocations, sound buffers), too many for the log.
// Written out only by a crash (Report) or an F12 report.
static const LONG EVENTS = 2048;   // a power of 2
static char s_events[EVENTS][128];
static volatile LONG s_eventNext;
double HostGameSeconds();   // host/device.cpp

void HostEvent(const char * format, ...) {
	char * line = s_events[(InterlockedIncrement(&s_eventNext) - 1) & (EVENTS - 1)];
	int n = snprintf(line, sizeof s_events[0], "%9.3f %5lu ", HostGameSeconds(), GetCurrentThreadId());
	va_list args;
	va_start(args, format);
	vsnprintf(line + n, sizeof s_events[0] - n, format, args);
	va_end(args);
}

// Calls put for each line of a ring, oldest first
template <size_t W, class Put> static void Each(char (*ring)[W], LONG size, LONG next, Put put) {
	for (LONG i = next > size ? next - size : 0; i < next; i++)
		if (ring[i & (size - 1)][0]) put(ring[i & (size - 1)]);
}
template <class Put> static void Events(Put put) { Each(s_events, EVENTS, s_eventNext, put); }

// The last GAME_EVENTS changes in the game's flow (globals, actions, menu choices), kept separately so a load doesn't
// push them out
unsigned long HostTicks();   // host/device.cpp
static const LONG GAME_EVENTS = 4096;   // a power of 2
static char s_game[GAME_EVENTS][112];
static volatile LONG s_gameNext;
void HostGameEvent(const char * format, ...) {
	char * line = s_game[(InterlockedIncrement(&s_gameNext) - 1) & (GAME_EVENTS - 1)];
	int n = snprintf(line, sizeof s_game[0], "%9.3f %7lu ", HostGameSeconds(), HostTicks());
	va_list args;
	va_start(args, format);
	vsnprintf(line + n, sizeof s_game[0] - n, format, args);
	va_end(args);
}

// One line for each of the last FRAMES 60 Hz frames (17 seconds): where the game was, the first pad as the game saw
// it, then HostFrameState's text (src/JSRF/Mission/CMission.cpp)
int HostFlowState();                                              // host/start.cpp
void HostWhere(int * chapter, int * mission, int * character);
extern "C" int HostFrameState(char * out, int size);
extern "C" void HostGameState(void (*put)(const char * line));    // src/JSRF/Event/HostGlue.cpp
extern "C" void HostHeapCheck(void (*put)(const char * line));    // host/crt.cpp: blocks written past their end
static const LONG FRAMES = 1024;   // a power of 2
static char s_frames[FRAMES][400];
static volatile LONG s_frameNext;
void HostFrameRecord() {
	static unsigned long last;
	unsigned long tick = HostTicks();
	if (tick - last < (unsigned long)(g_options.logic / 60)) return;
	last = tick;
	char * line = s_frames[(InterlockedIncrement(&s_frameNext) - 1) & (FRAMES - 1)];
	int chapter = 0, mission = 0, character = 0;
	HostWhere(&chapter, &mission, &character);
	LogPad pad = InputLogShown(0);
	int n = snprintf(line, sizeof s_frames[0], "%9.3f %7lu flow %d at %d/%d/%d pad %04x %d %d %d %d", HostGameSeconds(), tick, HostFlowState(),
	                 chapter, mission, character, pad.buttons, pad.lx, pad.ly, pad.rx, pad.ry);
	for (int i = 0; i < 8; i++) n += snprintf(line + n, sizeof s_frames[0] - n, "%c%u", i ? ',' : ' ', pad.analog[i]);
	n += snprintf(line + n, sizeof s_frames[0] - n, "; ");
	HostFrameState(line + n, (int)sizeof s_frames[0] - n);
}

// Everything for a crash or F12 report
template <class Put> static void Recorder(Put put) {
	static thread_local void * s_put;
	s_put = &put;
	HostGameState([](const char * line) { (*(Put *)s_put)(line); });
	HostHeapCheck([](const char * line) { (*(Put *)s_put)(line); });
	put("the last frames (game seconds, tick, flow, chapter/mission/character, pad 1: buttons lx ly rx ry pressures; the game):");
	Each(s_frames, FRAMES, s_frameNext, put);
	put("last game events (game seconds, tick):");
	Each(s_game, GAME_EVENTS, s_gameNext, put);
	put("last memory and file events (game seconds, thread):");
	Events(put);
}

void HostRecentLog(FILE * out) {
	AcquireSRWLockExclusive(&s_recentLock);
	for (int i = 0; i < RECENT; i++) {
		const char * line = s_recent[(s_recentNext + i) % RECENT];
		if (*line) fprintf(out, "%s\n", line);
	}
	ReleaseSRWLockExclusive(&s_recentLock);
	fprintf(out, "\n");
	Recorder([out](const char * line) { fprintf(out, "%s\n", line); });
}

// The last line of a log when the game closed normally (HostLogEnded)
static const char ENDED[] = "ended: ";

// A crash log includes the run's input recording (host/inputlog.cpp), so one file from a player is enough to replay
// the run. Report appends it, or the next start if there was no report (OpenLog). Past RECORDING_MOST bytes the
// oldest presses are left out.
static const size_t RECORDING_MOST = 6u << 20;
static const char RECORDING[] = "RECORDING ";
static char s_session[160];    // the last run's recording (ReadEnding)
static bool s_recorded;        // whether its log already contains it

// Whether the log at path ends with the ENDED line, and whether it has a CRASH line
static void ReadEnding(const char * path, bool * ended, bool * crash) {
	*ended = *crash = false;
	s_session[0] = 0, s_recorded = false;
	FILE * file = fopen(path, "rb");
	if (!file) return;
	static char text[1 << 16];
	char last[512] = "";
	while (fgets(text, sizeof text, file)) {
		if (!strncmp(text, "CRASH ", 6)) *crash = true;
		if (!strncmp(text, RECORDING, sizeof RECORDING - 1)) s_recorded = true;
		if (!strncmp(text, "input logging to ", 17)) {
			const char * name = text + 17;
			for (const char * c = name; *c; c++) if (*c == '\\' || *c == '/') name = c + 1;
			snprintf(s_session, sizeof s_session, "%s", name);
			s_session[strcspn(s_session, "\r\n")] = 0;
		}
		if (text[0] != '\r' && text[0] != '\n') snprintf(last, sizeof last, "%s", text);
	}
	fclose(file);
	*ended = !strncmp(last, ENDED, sizeof ENDED - 1);
}

// Appends the last run's recording to its log, now at path
static void AddRecording(const char * path) {
	if (s_recorded || !s_session[0]) return;
	if (FILE * file = fopen(path, "a")) {
		InputLogCopy(s_session, file, RECORDING_MOST);
		fclose(file);
	}
}

#ifndef JET2_VERSION
#define JET2_VERSION "?"
#endif

const char * HostIniPath();   // host/window.cpp

static std::string MachineText() {
	sys::Machine machine = sys::ThisMachine();
	char text[512];
	snprintf(text, sizeof text, "%s\n%s, %d threads; memory %.1f GB\n", machine.system.c_str(), machine.processor.c_str(), machine.threads, machine.memory);
	return text;
}

char g_card[128];

void HostMachine(char * text, size_t size) {
	std::string machine = MachineText();
	while (!machine.empty() && machine.back() == '\n') machine.pop_back();
	std::replace(machine.begin(), machine.end(), '\n', ';');
	snprintf(text, size, "%s; %s", g_card[0] ? g_card : "no card", machine.c_str());
}

// A timestamp for log names, "2026-01-31_23-59-59", which sorts by time
static std::string Stamp(time_t when, const char * format = "%Y-%m-%d_%H-%M-%S") {
	char text[32] = "";
	if (const struct tm * t = localtime(&when)) strftime(text, sizeof text, format, t);
	return text;
}

// Leaves out the server's key
static void Header(FILE * file) {
	char exe[MAX_PATH];
	GetModuleFileNameA(nullptr, exe, MAX_PATH);
	const char * exeName = strrchr(exe, '\\') ? strrchr(exe, '\\') + 1 : exe;
	fprintf(file, "Jet2 %s, %s (%d-bit), built %s, started %s\n", JET2_VERSION, exeName, (int)sizeof(void *) * 8, __DATE__,
	        Stamp(time(nullptr), "%Y-%m-%d %H:%M:%S").c_str());
	std::string folder(exe, exeName - exe);
	std::replace(folder.begin(), folder.end(), '\\', (char)fs::path::preferred_separator);
	fprintf(file, "folder %s\n", folder.c_str());
	fputs(MachineText().c_str(), file);
	if (FILE * ini = fopen(HostIniPath(), "r")) {
		char line[512], all[4096] = "";
		size_t used = 0;
		while (fgets(line, sizeof line, ini)) {
			line[strcspn(line, "\r\n")] = 0;
			if (!line[0] || !strncmp(line, "serverkey=", 10)) continue;
			used += snprintf(all + used, used < sizeof all ? sizeof all - used : 0, "%s%s", used ? " " : "", line);
			if (used >= sizeof all) break;
		}
		fclose(ini);
		fprintf(file, "settings: %s\n", all);
	} else {
		fprintf(file, "settings: no jsrf.ini, the defaults\n");
	}
	for (const char * name : { "JSRF_DATA", "JSRF_START", "JSRF_SAVE", "JSRF_INI", "JSRF_REPLAY" })
		if (const char * value = getenv(name)) fprintf(file, "%s=%s\n", name, value);
}

static std::string s_lastRun;

static FILE * Started(FILE * file) {
	if (file) {
		Header(file);
		if (!s_lastRun.empty()) fprintf(file, "%s\n", s_lastRun.c_str());
	}
	return file;
}

// Deletes the oldest crashed or normal logs, past kept of them
static void Prune(bool crashed, size_t kept) {
	std::vector<fs::path> found;
	std::error_code error;
	for (fs::directory_iterator each("logs", error), end; !error && each != end; each.increment(error)) {
		std::string name = each->path().filename().string();
		if (name.starts_with("jsrf-") && name.ends_with(".log") && (name.find("-crashed") != std::string::npos) == crashed) found.push_back(each->path());
	}
	std::sort(found.begin(), found.end());   // oldest first
	for (size_t i = 0; i + kept < found.size(); i++) fs::remove(found[i], error);
}

// Opens jsrf.log for this run. The last run's is first moved to logs\jsrf-<last write time>.log, with "-crashed"
// added if it has no ENDED line and "-2", "-3"... if the name is taken. If jsrf.log can't be moved (on Windows, a
// second game from the same folder is writing it), this run logs to logs\jsrf-<now>-<process id>.log instead.
static FILE * OpenLog() {
	const size_t KEPT = 50, KEPT_CRASHED = 20;
	std::error_code error;
	const fs::path logs = "logs";
	fs::create_directory(logs, error);
	if (HostSpecs()) return Started(fopen("logs/specs.log", "w"));
	struct stat data;
	if (!stat("jsrf.log", &data)) {
		bool ended, crash;
		ReadEnding("jsrf.log", &ended, &crash);
		const std::string stem = "jsrf-" + Stamp(data.st_mtime) + (ended ? "" : "-crashed");
		fs::path name = logs / (stem + ".log");
		for (int n = 2; fs::exists(name, error) && n < 1000; n++) name = logs / (stem + "-" + std::to_string(n) + ".log");
		fs::rename("jsrf.log", name, error);
		if (error) {
			name = logs / ("jsrf-" + Stamp(time(nullptr)) + "-" + std::to_string(GetCurrentProcessId()) + ".log");
			s_lastRun = "jsrf.log is in use by another running game, so this log is " + name.string();
			return Started(fopen(name.string().c_str(), "w"));
		}
		if (!ended) {
			s_lastRun = std::string("the last run didn't exit cleanly (") + (crash ? "a crash" : "cut short, no crash seen") +
			            "): its log is " + name.string();
			AddRecording(name.string().c_str());
		}
		Prune(false, KEPT);
		Prune(true, KEPT_CRASHED);
	}
	return Started(fopen("jsrf.log", "w"));
}

static FILE * LogFile() {
	static FILE * file = OpenLog();
	return file;
}

// JSRF_CRASH=overrun: writes 12 bytes past the end of a block, then faults elsewhere. The report should name the
// block (HostHeapCheck).
static void Overrun() {
	volatile char * block = (volatile char *)malloc(100);
	for (int i = 0; i < 112; i++) block[i] = (char)0xEE;
	*(volatile int *)0x10 = 1;
}

static void Aftermath() {
	Recorder([](const char * line) { HostLog("  %s", line); });
}
static void AftermathRecording() {
	if (FILE * file = LogFile()) {
		InputLogCopy(nullptr, file, RECORDING_MOST);
		fflush(file);
	}
}

static void Print(const char * format, va_list args) {
	FILE * file = LogFile();
	char line[2048];
	vsnprintf(line, sizeof line, format, args);
	AcquireSRWLockExclusive(&s_recentLock);
	snprintf(s_recent[s_recentNext], sizeof s_recent[0], "%s", line);
	s_recentNext = (s_recentNext + 1) % RECENT;
	ReleaseSRWLockExclusive(&s_recentLock);
#ifdef __ANDROID__
	__android_log_write(ANDROID_LOG_INFO, "Jet2", line);   // apps have no standard output, so use logcat
#else
	printf("%s\n", line);
	fflush(stdout);
#endif
	if (file) {
		fprintf(file, "%s\n", line);
		fflush(file);
	}
}

void HostLog(const char * format, ...) {
	va_list args;
	va_start(args, format);
	Print(format, args);
	va_end(args);
}

// Logs a normal exit as the last line (ENDED)
void HostCoverWrite();   // host/cover.cpp
void HostInputEnd();     // host/input.cpp
void HostLogEnded(const char * why) {
	HostLog("%s%s", ENDED, why);
	HostCoverWrite();
	HostInputEnd();
}

// For the C files in src/ (CRI)
extern "C" void HostLogLine(const char * line) {
	HostLog("%s", line);
}

void HostFatal(const char * format, ...) {
	char why[512];
	va_list args;
	va_start(args, format);
	vsnprintf(why, sizeof why, format, args);
	va_end(args);
	HostLog("%s", why);
	HostErrorBox(why);
	ExitProcess(1);
}

static void Frames(void * const * frames, int count) {
	HostLog(" frames:");
	for (int i = 0; i < count; i++) HostLog("  %p %s", frames[i], sys::Place(frames[i]).c_str());
}

// Where a thread that stopped presenting is stuck (host/posix/kernel.cpp has the threads)
int KernelFrames(void * thread, void ** frames, int most);
void HostDumpThread(void * thread) {
	void * frames[32];
	int count = KernelFrames(thread, frames, 32);
	if (count) Frames(frames, count);
	else HostLog("  (stack traces of other threads are not supported on this system)");
}
void KernelOtherThreads(void (*each)(void * thread, unsigned id, int suspended));
void HostDumpOtherThreads() {
	KernelOtherThreads([](void * thread, unsigned id, int suspended) {
		HostLog("thread %u, suspended %d:", id, suspended);
		HostDumpThread(thread);
	});
}

// Frames are logged as program offsets, since the load address varies
static void Report(const sys::Crash & crash) {
	HostLog("CRASH %s, access %p; image %p", crash.what, crash.access, sys::image);
	if (crash.registers[0]) HostLog("  %s", crash.registers);
	Frames(crash.frames, crash.count);
	Aftermath();
	AftermathRecording();
}
static struct CrashInstaller {
	CrashInstaller() { sys::OnCrash(Report); }
} installer;

extern "C" void HostLogStack(const char * why) {
	void * frames[32];
	HostLog("%s", why);
	Frames(frames, sys::Backtrace(frames, 32));
}

// JSRF_CRASH=av|overrun|stack|abort|throw crashes the game that way, to test the report
static int Recurse(int n) {
	volatile char pad[4096];
	pad[0] = (char)n;
	return Recurse(n + 1) + pad[0];
}
void HostCrashTest(const char * how) {
	HostLog("test: crashing as %s", how);
	if (!strcmp(how, "abort")) abort();
	if (!strcmp(how, "overrun")) Overrun();
	if (!strcmp(how, "stack")) Recurse(0);
	if (!strcmp(how, "throw")) throw 1;
	*(volatile int *)0x10 = 1;
}
