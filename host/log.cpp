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

// The last lines logged, for a report (F12): RECENT of them, the oldest overwritten first.
static const int RECENT = 200;
static char s_recent[RECENT][256];
static int s_recentNext;
static SRWLOCK s_recentLock = SRWLOCK_INIT;

// The flight recorder: the last EVENTS of the small things the game does, too many for the log (each file opened,
// each large block of memory taken and given back, each kind of sound buffer, the missions' files), kept in memory
// with the game's clock and the thread, and written into the log only when the game crashes (Report) and into F12's
// report. A line is a few hundred nanoseconds; nothing goes to the disk.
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

// A ring's lines, the oldest first, each given to put (a crash's report logs them; F12's writes them to its file)
template <size_t W, class Put> static void Each(char (*ring)[W], LONG size, LONG next, Put put) {
	for (LONG i = next > size ? next - size : 0; i < next; i++)
		if (ring[i & (size - 1)][0]) put(ring[i & (size - 1)]);
}
template <class Put> static void Events(Put put) { Each(s_events, EVENTS, s_eventNext, put); }

// The game's ring: what the game's flow did, apart from the memory and the files above so that a load does not push it
// out. Each change of a global, each action with an id made or gone (the menus, the missions, the players), a menu's
// choices: GAME_EVENTS of them, with the game's clock and its tick.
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

// The frames' ring: a line for each of the last FRAMES 60 Hz frames (17 seconds), which says where the game was and
// what the player and their pad were doing: the clock and tick, the flow (HostFlowState), chapter, mission and
// character, the first pad as the game was given it (buttons, sticks, the eight pressures), then the game's own words
// (HostFrameState in src/JSRF/Mission/CMission.cpp: the mission's state and the first player's).
int HostFlowState();                                              // host/start.cpp
void HostWhere(int * chapter, int * mission, int * character);
extern "C" int HostFrameState(char * out, int size);
extern "C" void HostGameState(void (*put)(const char * line));    // src/JSRF/Event/HostGlue.cpp
extern "C" void HostHeapCheck(void (*put)(const char * line));    // host/crt.cpp: the blocks written past their end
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

// All of it, for a crash's report and F12's: the game's state now, then the three rings
template <class Put> static void Recorder(Put put) {
	static thread_local void * s_put;
	s_put = &put;
	HostGameState([](const char * line) { (*(Put *)s_put)(line); });
	HostHeapCheck([](const char * line) { (*(Put *)s_put)(line); });
	put("the last frames (game seconds, tick, flow, chapter/mission/character, pad 1: buttons lx ly rx ry pressures; the game):");
	Each(s_frames, FRAMES, s_frameNext, put);
	put("the game's last events (game seconds, tick):");
	Each(s_game, GAME_EVENTS, s_gameNext, put);
	put("the last events of memory and files (game seconds, thread):");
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

// The line a run's log ends with when the game closed as it should (HostLogEnded). A log without it was cut short: a
// crash, the process ended from outside, or the machine went down.
static const char ENDED[] = "ended: ";

// A crash's log carries the run's input recording (host/inputlog.cpp: the build, the settings, the saves as they were
// and every press), so that the one file a player sends is enough to play the run again. Report appends it as the game crashes; the log of a run that was cut short with no report gets it from the
// next start (OpenLog). Past RECORDING_MOST bytes the oldest presses are left out.
static const size_t RECORDING_MOST = 6u << 20;
static const char RECORDING[] = "RECORDING ";
static char s_session[160];    // the last run's recording, by name (ReadEnding)
static bool s_recorded;        // and whether its log has it already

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

// The last run's recording, appended to its log (the one cut short, now at path) unless it is there already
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

// The machine, for a log's header: the system, the processor and the memory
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

// A time as the logs' names have it, "2026-01-31_23-59-59", which sort as they were written
static std::string Stamp(time_t when, const char * format = "%Y-%m-%d_%H-%M-%S") {
	char text[32] = "";
	if (const struct tm * t = localtime(&when)) strftime(text, sizeof text, format, t);
	return text;
}

// The first lines of every log, what is needed to read the rest: the game's version and build, the machine and the
// settings as jsrf.ini has them (the server's key left out). The display follows when the window is made, the card and
// its driver when the renderer starts, the pads as they are found.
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

// What OpenLog found of the last run, said in this run's log once it is open
static std::string s_lastRun;

// The log just opened: its header, and what was found of the last run
static FILE * Started(FILE * file) {
	if (file) {
		Header(file);
		if (!s_lastRun.empty()) fprintf(file, "%s\n", s_lastRun.c_str());
	}
	return file;
}

// Deletes the oldest of the last runs' logs, those cut short or the others, past kept of them
static void Prune(bool crashed, size_t kept) {
	std::vector<fs::path> found;
	std::error_code error;
	for (fs::directory_iterator each("logs", error), end; !error && each != end; each.increment(error)) {
		std::string name = each->path().filename().string();
		if (name.starts_with("jsrf-") && name.ends_with(".log") && (name.find("-crashed") != std::string::npos) == crashed) found.push_back(each->path());
	}
	std::sort(found.begin(), found.end());   // (the first are the oldest)
	for (size_t i = 0; i + kept < found.size(); i++) fs::remove(found[i], error);
}

// jsrf.log is this run's. The last run's is moved first to logs\jsrf-<when it was last written>.log, with "-crashed"
// before the .log when it did not end as it should (no ENDED line: a player sends that one, not the new jsrf.log), and
// "-2", "-3" ... when a log of the same second is there already; nothing in logs\ is replaced. The newest KEPT logs
// are kept and the newest KEPT_CRASHED of those cut short besides. When jsrf.log can't be moved (on Windows, a second
// game running from the same folder writes it), this run's log is logs\jsrf-<now>-<process id>.log instead, and the
// other game's is left alone.
static FILE * OpenLog() {
	const size_t KEPT = 50, KEPT_CRASHED = 20;
	std::error_code error;
	const fs::path logs = "logs";
	fs::create_directory(logs, error);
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
			s_lastRun = "jsrf.log is another game's, running: this one's log is " + name.string();
			return Started(fopen(name.string().c_str(), "w"));
		}
		if (!ended) {
			s_lastRun = std::string("the last run did not end as it should (") + (crash ? "a crash" : "cut short, no crash seen") +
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

// JSRF_CRASH=overrun (HostCrashTest): a block of the game's heap written twelve bytes past its end, and then a fault
// somewhere else, as such a write ends: the report names the block (host/crt.cpp's HostHeapCheck)
static void Overrun() {
	volatile char * block = (volatile char *)malloc(100);
	for (int i = 0; i < 112; i++) block[i] = (char)0xEE;
	*(volatile int *)0x10 = 1;
}

// What a crash's report has past the frames: the flight recorder, and the run's recording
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
	__android_log_write(ANDROID_LOG_INFO, "Jet2", line);   // (logcat: an app has no standard output)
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

// The game closes as it should, for why: the log's last line says so (ENDED), which the next start looks for
void HostCoverWrite();   // host/cover.cpp: a test's coverage, saved as the game ends
void HostInputEnd();     // host/input.cpp: a pad that has to be told
void HostLogEnded(const char * why) {
	HostLog("%s%s", ENDED, why);
	HostCoverWrite();
	HostInputEnd();
}

// For the C units of src/ (CRI): one line, as it is
extern "C" void HostLogLine(const char * line) {
	HostLog("%s", line);
}

void HostFatal(const char * format, ...) {
	va_list args;
	va_start(args, format);
	Print(format, args);
	va_end(args);
	ExitProcess(1);
}

static void Frames(void * const * frames, int count) {
	HostLog(" frames:");
	for (int i = 0; i < count; i++) HostLog("  %p %s", frames[i], sys::Place(frames[i]).c_str());
}

// Where a thread is, when it has stopped presenting (host/posix/kernel.cpp has the threads)
int KernelFrames(void * thread, void ** frames, int most);
void HostDumpThread(void * thread) {
	void * frames[32];
	int count = KernelFrames(thread, frames, 32);
	if (count) Frames(frames, count);
	else HostLog("  (a thread's frames are not read from outside on this system)");
}
void KernelOtherThreads(void (*each)(void * thread, unsigned id, int suspended));
void HostDumpOtherThreads() {
	KernelOtherThreads([](void * thread, unsigned id, int suspended) {
		HostLog("thread %u, suspended %d:", id, suspended);
		HostDumpThread(thread);
	});
}

// A crash: what it was and the frames as offsets into the program, which is loaded somewhere else each run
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

// A line, and the caller's frames
extern "C" void HostLogStack(const char * why) {
	void * frames[32];
	HostLog("%s", why);
	Frames(frames, sys::Backtrace(frames, 32));
}

// JSRF_CRASH=av|overrun|stack|abort|throw (a test): ends the game as that, to see what the report of a crash has of it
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
