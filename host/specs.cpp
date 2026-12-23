// A first start. The launcher runs the game hidden, with its own jsrf.ini and JSRF_SPECS=<the screen's refresh rate>.
// It compiles every shader the game uses, then finds the best settings this computer can hold, in 30 seconds: in a
// busy stage at the lowest ones, better ones are tried in turn for TEST seconds each. What keeps up is confirmed until
// the time is over, then written to that jsrf.ini. With JSRF_SPECS=0 it only compiles.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>
#include "host.h"
#include "video.h"

void HostSetTickRate(int rate);   // host/device.cpp
int HostPendingTickRate();
void HostRemakeTargets();
int HostMaxSamples();
int HostCompiling();
void HostCompileListed();
double HostDrawListed(UINT samples);
void HostSetIniText(const char * key, const char * value);   // host/window.cpp

bool HostSpecs() {
	static const bool on = getenv("JSRF_SPECS") != nullptr;
	return on;
}

static const double END = 30, TEST = 0.8;   // seconds
static const double ROOM = 1.3;   // busier places, other players and the rest of the system take this much more
static const double SCALE_ROOM = 1.05;   // the screen's own resolution matters most
static const double LEAST_ROOM = 1.2;   // what's confirmed may measure a little slower than when it was tried

// In the order they matter. Once one is too slow, the higher ones of its setting aren't tried.
static const struct Step { int * option; const char * key; int value; } STEPS[] = {
	{ &g_options.anisotropy, "anisotropy", 4 }, { &g_options.anisotropy, "anisotropy", 8 }, { &g_options.anisotropy, "anisotropy", 16 },
	{ &g_options.objectDistance, "objectdistance", 2500 }, { &g_options.msaa, "msaa", 2 }, { &g_options.msaa, "msaa", 4 },
	{ &g_options.objectDistance, "objectdistance", 10000 }, { &g_options.msaa, "msaa", 8 }, { &g_options.snow, "snow", 2 },
};
static const int COUNT = sizeof STEPS / sizeof *STEPS;

static void Keep(const char * key, int value) {
	char text[16];
	snprintf(text, sizeof text, "%d", value);
	HostSetIniText(key, text);
}

static void Set(const Step & step, int value) {
	*step.option = value;
	if (step.option == &g_options.msaa) HostRemakeTargets();
}

// Read by the launcher, and by GameActivity.java on Android. step 1: compiling, 2: finding the settings
static void Progress(int step, double part) {
	static int last;
	int now = step * 1000 + std::clamp((int)(part * 1000), 0, 999);
	if (now / 5 == last / 5) return;
	last = now;
	static const std::string path = std::string(getenv("JSRF_SAVE") ? getenv("JSRF_SAVE") : ".") + "/progress";
	if (FILE * file = fopen(path.c_str(), "w")) {
		fprintf(file, "%d\n", now);
		fclose(file);
	}
}

static double Middle(std::vector<double> & list) {
	std::nth_element(list.begin(), list.begin() + list.size() / 2, list.end());
	return list[list.size() / 2];
}

// One frame of finding the settings, true at the end. work: the game thread's seconds for it.
static bool Measure(double now, double work) {
	static const double refresh = std::max(atof(getenv("JSRF_SPECS")), 30.0), start = now;
	static int settle = 60, frames, step = -1;   // step -1: finding the update rate and render scale
	static double began, from, worked;
	static std::vector<double> shown, ticks;           // each part of this test: seconds a frame, and the game's part of it
	static std::vector<std::pair<int, int>> kept;      // steps, and the value before them
	static int before, slow;
	static std::vector<const int *> full;              // options at the most this computer can hold
	Progress(2, (now - start) / END);
	if (HostCompiling()) settle = std::max(settle, 16);   // draws are skipped until their shaders are ready
	if (settle) {
		settle--;
		began = from = now, worked = 0, frames = 0;
		return false;
	}
	frames++, worked += work;
	if (frames % 8 || now - from < 0.08) return false;
	shown.push_back((now - from) / frames);
	ticks.push_back(worked / frames);
	from = now, worked = 0, frames = 0;
	if (now - began < TEST) return false;

	const int logic = HostPendingTickRate();
	const double frame = Middle(shown), tick = Middle(ticks), room = step == COUNT ? LEAST_ROOM : ROOM;
	const bool holds = frame * room * std::min(refresh, (double)logic) <= 1 && tick * room * logic <= 1;
	HostLog("specs: %.1f s: update rate %d, scale %d, anisotropy %d, objects %d, msaa %d, snow %d: %.2f ms a frame, %.2f of the game's: %s", now - start, logic, g_options.renderScale,
	        g_options.anisotropy, g_options.objectDistance, g_options.msaa, g_options.snow, frame * 1000, tick * 1000, holds ? "holds" : "too slow");
	shown.clear(), ticks.clear();
	settle = 16;
	if (step < 0) {
		if (!holds && logic > 60) {
			HostSetTickRate(logic / 2);
			return false;
		}
		const int scale = g_options.renderScale > 50 ? g_options.renderScale - 25 : g_options.renderScale > 33 && g_options.height > 1400 ? 33 : 0;
		if (frame * SCALE_ROOM * logic > 1 && scale) {
			g_options.renderScale = scale;
			HostRemakeTargets();
			return false;
		}
		step = holds ? 0 : COUNT;
	} else if (step < COUNT) {
		if (holds) kept.push_back({ step++, before });
		else {
			Set(STEPS[step], before);
			full.push_back(STEPS[step].option);
		}
	} else if (slow = holds ? 0 : slow + 1; slow == 2 && !kept.empty()) {   // once may be chance
		Set(STEPS[kept.back().first], kept.back().second);
		kept.pop_back();
		slow = 0;
	}
	while (step < COUNT && (std::count(full.begin(), full.end(), STEPS[step].option) || (STEPS[step].option == &g_options.msaa && STEPS[step].value > HostMaxSamples()))) step++;
	if (step == COUNT) return now - start > END - TEST;
	before = *STEPS[step].option;
	Set(STEPS[step], STEPS[step].value);
	return false;
}

// After every frame of play
void HostSpecsFrame(double now, double work) {
	static const bool measure = atof(getenv("JSRF_SPECS")) > 0;
	static int phase, total;
	static double done;
	switch (phase) {
	case 0:
		if (!total) HostCompileListed(), total = std::max(HostCompiling(), 1);
		if (int left = HostCompiling()) {
			Progress(1, 0.7 * (1 - (double)left / total));
			Sleep(20);
			return;
		}
		HostLog("specs: %d shaders compiled at %.1f s", total, now);
		phase++;
		return;
	case 1: {
		double part = HostDrawListed(1);
		Progress(1, 0.7 + 0.3 * part);
		if (part < 1) return;
		HostLog("specs: drawn at %.1f s", now);
		phase++;
		return;
	}
	case 2:
		if (measure && !Measure(now, work)) return;
		phase++;
		return;
	case 3:   // again with the anti-aliasing chosen
		if (g_options.msaa > 1 && HostDrawListed(g_options.msaa) < 1) return;
		HostLog("specs: drawn with %dx MSAA at %.1f s", g_options.msaa, now);
		done = now;
		phase++;
		return;
	case 4:   // time to save the driver's part (gpu_vulkan.cpp)
		if (now - done < 1.5) return;
		if (measure) {
			Keep("logic", HostPendingTickRate());
			Keep("renderscale", g_options.renderScale);
			Keep("anisotropy", g_options.anisotropy);
			Keep("objectdistance", g_options.objectDistance);
			Keep("msaa", g_options.msaa);
			Keep("snow", g_options.snow);
		}
		Keep("specs", 1);
		HostLogEnded("specs");
		fflush(nullptr);
		TerminateProcess(GetCurrentProcess(), 0);
	}
}
