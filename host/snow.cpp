// Snow (snow.h). A top-down map of the stage, made once, holds its heights and snow depth. Trails are drawn into a
// field around the camera that repeats every FIELD units.
#include <windows.h>
#include <math.h>
#include <string.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <vector>
#include "snow.h"
#include "video.h"
#include "host.h"

void HostReadOptions();   // window.cpp

constexpr int MAP = 2048, FIELD_TEXELS = 2048, TILES = 16, COVER = 128, CELL = 8;   // CELL: texels of the map low has one lowest height for
constexpr float FIELD = 512, TILE = FIELD / TILES;
constexpr float DEPTH = 3.0f;     // snow depth in units (a skater is 17 tall)
constexpr float FILL = 100;       // seconds for a trail to fill in by a third
constexpr float SLACK = 8;        // collision heights differ from what is drawn

extern "C" int HostSnow(void) { HostReadOptions(); return g_options.snow; }

static float Mix(float a, float b, float t) { return a + (b - a) * t; }
static float Smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
static float Random() {
	static uint32_t s = 1;
	s = s * 1664525 + 1013904223;
	return (s >> 8) / 16777216.0f;
}

// The map

struct Map {
	uint64_t stage;
	bool coarse;                             // made for low
	float x, z, scale, low = 0, range = 1;   // scale: texels per unit
	std::vector<float> height, lowest;       // lowest: lowest height nearby. Low's is one for each CELL, which leaves out narrow things.
	std::vector<uint8_t> pixels;             // B: snow depth, GR: height, A: distance to a drop. The right half has lowest
											 // in GR.
};
static std::vector<float> s_corners;     // the stage's triangles, nine floats each
static uint64_t s_stage, s_mapStage;
static Map * s_map;
static std::atomic<Map *> s_made;
static std::atomic<int> s_making;
static gpu::Texture * s_mapTexture;
static int s_mapMode;       // SNOW_LOW or SNOW_HIGH, what s_stage's map is made for
static unsigned s_maps;

static void Raise(Map & m, const float * v) {
	float p[3][3];
	for (int i = 0; i < 3; i++) {
		p[i][0] = (v[i * 3] - m.x) * m.scale - 0.5f;
		p[i][1] = v[i * 3 + 1];
		p[i][2] = (v[i * 3 + 2] - m.z) * m.scale - 0.5f;
	}
	float area = (p[1][0] - p[0][0]) * (p[2][2] - p[0][2]) - (p[2][0] - p[0][0]) * (p[1][2] - p[0][2]);
	if (fabsf(area) < 1e-4f) return;
	float k = 1 / area;
	float hx = ((p[1][1] - p[0][1]) * (p[2][2] - p[0][2]) - (p[2][1] - p[0][1]) * (p[1][2] - p[0][2])) * k;
	float hz = ((p[2][1] - p[0][1]) * (p[1][0] - p[0][0]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0])) * k;
	int z0 = std::max((int)ceilf(std::min({ p[0][2], p[1][2], p[2][2] })), 0);
	int z1 = std::min((int)floorf(std::max({ p[0][2], p[1][2], p[2][2] })), MAP - 1);
	for (int z = z0; z <= z1; z++) {
		float from = 1e9f, to = -1e9f;
		for (int i = 0; i < 3; i++) {
			const float * a = p[i], * b = p[(i + 1) % 3];
			if (a[2] == b[2] ? a[2] != z : (z < std::min(a[2], b[2]) || z > std::max(a[2], b[2]))) continue;
			float x = a[2] == b[2] ? a[0] : a[0] + (b[0] - a[0]) * (z - a[2]) / (b[2] - a[2]);
			from = std::min(from, x), to = std::max(to, x);
			if (a[2] == b[2]) from = std::min(from, b[0]), to = std::max(to, b[0]);
		}
		float * row = &m.height[(size_t)z * MAP];
		for (int x = std::max((int)ceilf(from), 0), end = std::min((int)floorf(to), MAP - 1); x <= end; x++)
			row[x] = std::max(row[x], p[0][1] + (x - p[0][0]) * hx + (z - p[0][2]) * hz);
	}
}

// Runs line over every row, then every column
template <class F> static void Lines(std::vector<float> & values, F && line) {
	std::vector<float> from(MAP);
	for (int way = 0; way < 2; way++) for (int j = 0; j < MAP; j++) {
		float * p = way ? &values[j] : &values[(size_t)j * MAP];
		size_t step = way ? MAP : 1;
		for (int i = 0; i < MAP; i++) from[i] = p[i * step];
		for (int i = 0; i < MAP; i++) p[i * step] = line(from.data(), i, way);
	}
}

static Map * MakeMap(const std::vector<float> & corners, bool low) {
	constexpr float NONE = -1e6f;
	float least[3] = { 1e9f, 1e9f, 1e9f }, most[3] = { -1e9f, -1e9f, -1e9f };
	for (size_t i = 0; i < corners.size(); i++) {
		least[i % 3] = std::min(least[i % 3], corners[i]);
		most[i % 3] = std::max(most[i % 3], corners[i]);
	}
	Map * m = new Map;
	m->scale = (MAP - 8) / std::max({ most[0] - least[0], most[2] - least[2], 512.0f });
	m->x = least[0] - 4 / m->scale;
	m->z = least[2] - 4 / m->scale;
	m->low = least[1] - 1;
	m->range = most[1] - least[1] + 2;
	m->height.assign((size_t)MAP * MAP, NONE);
	for (size_t i = 0; i + 8 < corners.size(); i += 9) Raise(*m, &corners[i]);
	std::vector<float> & h = m->height;
	m->pixels.resize((size_t)MAP * MAP * 8);
	auto pack = [m](uint8_t * at, float height) {
		int high = (int)(std::clamp((height - m->low) / m->range, 0.0f, 1.0f) * 65535);
		at[1] = (uint8_t)high, at[2] = (uint8_t)(high >> 8);
	};
	if (low) {
		m->lowest.assign(MAP / CELL * MAP / CELL, 1e9f);
		for (int z = 0; z < MAP; z++) for (int x = 0; x < MAP; x++) {
			float height = h[(size_t)z * MAP + x], & least = m->lowest[z / CELL * (MAP / CELL) + x / CELL];
			pack(&m->pixels[((size_t)z * MAP * 2 + x) * 4], height);
			least = std::min(least, height);
		}
		return m;
	}
	const int reach = std::clamp((int)lroundf(7 * m->scale), 2, 5);
	std::vector<uint8_t> edge((size_t)MAP * MAP);
	std::vector<float> away((size_t)MAP * MAP, 1e6f), & lowest = m->lowest = h;   // away: squared distance to a drop, in
																				  // texels
	for (int z = 1; z < MAP - 1; z++) for (int x = 1; x < MAP - 1; x++) {
		size_t i = (size_t)z * MAP + x;
		for (int j : { 1, MAP }) {
			float step = fabsf(h[i] - h[i + j]);
			if (step > 3) edge[i] = 1;
			if (step > 6) away[i] = away[i + j] = 0;
		}
	}
	const int far = std::clamp((int)ceilf(17 * m->scale), 4, 24), about = std::clamp((int)lroundf(11 * m->scale), 2, 16);
	Lines(away, [&](const float * v, int i, int) {
		float least = v[i];
		for (int k = 1; k <= far; k++) least = std::min({ least, v[std::max(i - k, 0)] + k * k, v[std::min(i + k, MAP - 1)] + k * k });
		return least;
	});
	Lines(lowest, [&](const float * v, int i, int) { return *std::min_element(v + std::max(i - about, 0), v + std::min(i + about + 1, MAP)); });
	for (int z = 0; z < MAP; z++) for (int x = 0; x < MAP; x++) {
		size_t i = (size_t)z * MAP + x;
		// thin near a drop, piled up against walls
		float deep = 0.62f;
		if (h[i] > NONE && x >= 6 && z >= 6 && x < MAP - 6 && z < MAP - 6) {
			bool steps = false;
			for (int k = -reach; k <= reach && !steps; k++) steps = memchr(&edge[i + k * MAP - reach], 1, reach * 2 + 1);
			if (steps) {
				float thin = 1, heap = 0;
				for (int dz = -reach; dz <= reach; dz++) for (int dx = -reach; dx <= reach; dx++) {
					float away = sqrtf((float)(dx * dx + dz * dz)) / m->scale, step = h[i + dz * MAP + dx] - h[i];
					if (step < -2.5f) thin = std::min(thin, away / 5);
					else if (step > 5) heap = std::max(heap, 1 - away / 9);
				}
				deep = std::min(deep + 0.38f * heap * heap, 1.0f) * Smooth(0.1f, 1, thin);
			}
		}
		uint8_t * p = &m->pixels[(i + (size_t)z * MAP) * 4];
		pack(p, h[i]), pack(p + MAP * 4, lowest[i]);
		p[0] = (uint8_t)(deep * 255);
		p[3] = (uint8_t)(std::max(1 - sqrtf(away[i]) / far, 0.0f) * 255);
	}
	return m;
}

static gpu::Shader * s_stampVs, * s_stamp, * s_clear, * s_lie, * s_fall, * s_puff, * s_flake;
static void MakeShaders(bool low);

extern "C" int HostSnowStage(uint64_t key) {
	if ((key == s_stage && s_mapMode == HostSnow()) || s_making) return 0;
	s_stage = key;
	s_mapMode = HostSnow();
	s_corners.clear();
	return 1;
}
extern "C" void HostSnowTriangle(const float * corners) { s_corners.insert(s_corners.end(), corners, corners + 9); }
extern "C" void HostSnowStageDone(void) {
	if (s_corners.empty()) return;
	s_making = 1;
	std::thread([corners = std::move(s_corners), stage = s_stage, low = s_mapMode == SNOW_LOW] {
		double start = HostSeconds();
		Map * m = MakeMap(corners, low);
		HostLog("snow: a map of %zu triangles, %.1f units a texel, in %.0f ms", corners.size() / 9, 1 / m->scale, (HostSeconds() - start) * 1000);
		MakeShaders(low);
		m->stage = stage;
		m->coarse = low;
		s_made = m;
		s_making = 0;
	}).detach();
	s_corners = {};
}

// Height of the ground under open sky
static float Ground(float x, float z) {
	if (!s_map) return -1e6f;
	float u = std::clamp((x - s_map->x) * s_map->scale - 0.5f, 0.0f, MAP - 2.0f), v = std::clamp((z - s_map->z) * s_map->scale - 0.5f, 0.0f, MAP - 2.0f);
	int i = (int)u, j = (int)v;
	const float * h = &s_map->height[(size_t)j * MAP + i];
	return Mix(Mix(h[0], h[1], u - i), Mix(h[MAP], h[MAP + 1], u - i), v - j);
}

static float Lowest(float x, float z) {
	int i = std::clamp((int)lroundf((x - s_map->x) * s_map->scale - 0.5f), 0, MAP - 1), j = std::clamp((int)lroundf((z - s_map->z) * s_map->scale - 0.5f), 0, MAP - 1);
	return s_map->coarse ? s_map->lowest[j / CELL * (MAP / CELL) + i / CELL] : s_map->lowest[(size_t)j * MAP + i];
}

// Height under a foot. Under a roof's edge, uses the ground next to it.
static float Floor(const float * at) {
	float ground = Ground(at[0], at[2]);
	return !s_map || at[1] > ground - SLACK ? ground : Lowest(at[0], at[2]);
}

// Trails

struct Track { float a[2], b[2], deepA, deepB, width; double time; };
struct Walker {
	float from[2], fromDeep, last[3], deep, width, airborne, falling;
	bool in;
	unsigned seen;
};
struct Puff { float at[3], speed[3], size, grows, age, life, alpha, drop, drag, shade; };
static std::vector<Track> s_tracks;      // ring buffer of the last TRACKS
static size_t s_track;
constexpr size_t TRACKS = 65536, PUFFS = 8000;
static std::vector<Track> s_fresh;       // not drawn into the field yet
static std::unordered_map<int, Walker> s_walkers;
static std::vector<Puff> s_puffs;
static double s_time;                    // play time in seconds
static float s_tick = 1 / 60.0f;
static unsigned s_ticks;

extern "C" void HostSnowTick(void) {
	s_tick = 1.0f / std::max(g_options.logic, 1);
	s_time += s_tick;
	s_ticks++;
	if (s_ticks % 512 == 0) std::erase_if(s_walkers, [](auto & w) { return s_ticks - w.second.seen > 512; });
}

static void Puffed(const float * at, float x, float y, float z, float size, float life, float alpha, float grows = 3.5f, float drop = 34, float drag = 2.6f, float shade = 1) {
	if (s_puffs.size() >= PUFFS) return;
	s_puffs.push_back({ { at[0], at[1], at[2] }, { x, y, z }, size, size * grows, 0, life, alpha, drop, drag, shade });
}

// Snow thrown up by a skid: a wave of clumps ahead and to both sides, higher than the skater, and a cloud of powder
static void Sprayed(const float * at, float ground, float vx, float vz, float speed, float many) {
	static float owed;
	const bool low = s_mapMode == SNOW_LOW;   // fewer and larger
	for (owed += many; owed > 1; owed--) {
		float side = (Random() < 0.5f ? -1 : 1) * (0.15f + Random()), go = 0.45f + 0.95f * Random(), wide = side * 0.95f * go, across = (Random() - 0.5f) * 3 / speed;
		float from[3] = { at[0] - vz * across, std::max(at[1], ground) + 0.3f, at[2] + vx * across };
		float up = (34 + speed * 0.85f) * (1 - Random() * Random() * 0.9f), x = vx * go - vz * wide, z = vz * go + vx * wide, small = Random() * Random();
		if (Random() < (low ? 0.8f : 0.9f)) Puffed(from, x, up, z, (0.16f + 0.55f * small) * (low ? 1.7f : 1), 0.6f + 0.7f * Random(), 1, 1.5f, 85, 0.8f, 0.5f + 0.5f * Random());
		else Puffed(from, x * 0.7f, up * 0.55f, z * 0.7f, 1.2f + 1.5f * Random(), 0.7f + 0.9f * Random(), low ? 0.45f : 0.3f, low ? 5.0f : 4.0f, 14, 2.2f, Random());
	}
}

static void Tracked(const Track & t) {
	if (s_mapMode == SNOW_LOW) return;
	if (s_tracks.size() < TRACKS) s_tracks.push_back(t);
	else s_tracks[s_track++ % TRACKS] = t;
	s_fresh.push_back(t);
}

// A foot, wheel or body touching the snow this tick. hard: 0 to 1, for braking or a fall.
extern "C" void HostSnowStep(int who, const float * at, float width, float hard) {
	if (!s_map) return;
	Walker & w = s_walkers[who];
	bool known = w.seen && s_ticks - w.seen < 8;
	w.seen = s_ticks;
	float ground = Floor(at), above = at[1] - ground;
	float deep = above < -SLACK ? 0 : 1 - Smooth(2.0f, 3.8f, above);
	float dx = known ? at[0] - w.last[0] : 0, dy = known ? at[1] - w.last[1] : 0, dz = known ? at[2] - w.last[2] : 0;
	float moved = sqrtf(dx * dx + dz * dz);
	if (moved > 60 * std::max(s_tick * 60, 1.0f)) known = false, moved = 0;
	memcpy(w.last, at, sizeof w.last);
	float speed = moved / s_tick;
	if (deep < 0.08f) {
		if (w.in && known) Tracked({ { w.from[0], w.from[1] }, { at[0], at[2] }, w.fromDeep, 0, w.width, s_time });
		w.in = false;
		w.airborne += s_tick;
		w.falling = std::max(w.falling * 0.9f, -dy / s_tick);
		return;
	}
	if (!known || !w.in) {
		if (known && w.airborne > 0.25f && above > -SLACK) {
			// landing leaves a hollow and a burst
			float hit = std::clamp(w.falling / 120, 0.2f, 1.0f);
			Tracked({ { at[0], at[2] }, { at[0] + dx * 2, at[2] + dz * 2 }, deep, deep * 0.6f, width * (1.5f + 1.2f * hit), s_time });
			for (int n = (int)(34 * hit); n > 0; n--) {
				float turn = Random() * 6.283f, out = 8 + 26 * Random() * hit;
				Puffed(at, cosf(turn) * out + dx / s_tick * 0.35f, 8 + 26 * Random() * hit, sinf(turn) * out + dz / s_tick * 0.35f, 0.5f + 0.9f * Random(), 0.5f + 0.8f * Random(), 0.5f);
			}
		}
		w.in = true;
		w.from[0] = at[0], w.from[1] = at[2];
		w.fromDeep = deep;
	}
	w.airborne = w.falling = 0;
	w.deep = deep;
	w.width = width * (1 + 0.9f * hard);
	float fx = at[0] - w.from[0], fz = at[2] - w.from[1], gone = sqrtf(fx * fx + fz * fz);
	float turned = moved > 0.01f && gone > 0.4f ? 1 - (fx * dx + fz * dz) / (gone * moved) : 0;
	if (gone > 4 || turned > 0.01f || fabsf(deep - w.fromDeep) > 0.25f) {
		Tracked({ { w.from[0], w.from[1] }, { at[0], at[2] }, w.fromDeep, deep, w.width, s_time });
		w.from[0] = at[0], w.from[1] = at[2];
		w.fromDeep = deep;
	}
	// spray behind and to the sides, more at higher speed or when braking
	static float owed;
	if (hard > 0 && speed > 6) Sprayed(at, ground, dx / s_tick, dz / s_tick, speed, s_tick * deep * hard * std::min(1200 + speed * 45, 4000.0f) * (s_mapMode == SNOW_LOW ? 0.3f : 1));
	owed += s_tick * deep * width * std::max(speed - 12, 0.0f) * 0.55f;
	for (; owed > 1; owed--) {
		float side = (Random() - 0.5f) * 2, back = Random(), vx = dx / s_tick, vz = dz / s_tick;
		float at2[3] = { at[0] - dx * back, std::max(at[1], ground) + 0.4f, at[2] - dz * back };
		float carried = 0.25f + 0.35f * Random(), wide = side * 0.16f;
		Puffed(at2, vx * carried - vz * wide, 3 + speed * 0.05f * Random() + 5 * Random(), vz * carried + vx * wide,
		       0.3f + 0.55f * Random(), 0.45f + 0.9f * Random(), 0.42f);
	}
}

// Whether it is in the snow now
extern "C" int HostSnowIn(int who) {
	auto w = s_walkers.find(who);
	return w != s_walkers.end() && w->second.in && s_ticks - w->second.seen < 8;
}

// Ground height, or far below if unknown
extern "C" float HostSnowGround(float x, float z) { return Ground(x, z); }

// Footprints for someone walking, left and right in turn
extern "C" void HostSnowWalk(int who, const float * at) {
	constexpr float STEP = 5.5f;
	if (!s_map) return;
	Walker & w = s_walkers[who];
	bool known = w.seen && s_ticks - w.seen < 30;
	w.seen = s_ticks;
	float dx = at[0] - w.from[0], dz = at[2] - w.from[1], gone = sqrtf(dx * dx + dz * dz);
	if (known && gone < STEP) return;
	w.from[0] = at[0], w.from[1] = at[2];
	if (!known || gone > STEP * 4 || fabsf(at[1] - Floor(at)) > 5) return;
	w.fromDeep = -w.fromDeep;
	if (!w.fromDeep) w.fromDeep = 1;
	dx /= gone, dz /= gone;
	float x = at[0] - dz * w.fromDeep, z = at[2] + dx * w.fromDeep;
	Tracked({ { x - dx * 0.9f, z - dz * 0.9f }, { x + dx * 0.9f, z + dz * 0.9f }, 0.85f, 1, 0.75f, s_time });
}

static void MovePuffs(float dt) {
	for (size_t i = 0; i < s_puffs.size();) {
		Puff & p = s_puffs[i];
		p.age += dt;
		if (p.age >= p.life) { p = s_puffs.back(); s_puffs.pop_back(); continue; }
		p.speed[1] -= p.drop * dt;
		float still = 1 / (1 + p.drag * dt);
		for (int k = 0; k < 3; k++) p.speed[k] *= still, p.at[k] += p.speed[k] * dt;
		i++;
	}
}

// View and light

static float s_view[16], s_eye[3], s_sun[3] = { 0.4f, 0.8f, 0.45f }, s_light[3] = { 1, 1, 1 }, s_ambient[3] = { 0.5f, 0.5f, 0.5f };
static float s_back[3][3];       // inverse rotation of the view
static bool s_viewed;
static unsigned s_viewSerial;

extern "C" void HostSnowView(const float * view) {
	if (!HostSnow()) return;
	memcpy(s_view, view, sizeof s_view);
	const float * m = view;
	float c00 = m[5] * m[10] - m[6] * m[9], c01 = m[6] * m[8] - m[4] * m[10], c02 = m[4] * m[9] - m[5] * m[8];
	float det = m[0] * c00 + m[1] * c01 + m[2] * c02;
	if (!det) return;
	float k = 1 / det;
	float r[3][3] = { { c00 * k, (m[2] * m[9] - m[1] * m[10]) * k, (m[1] * m[6] - m[2] * m[5]) * k },
	                  { c01 * k, (m[0] * m[10] - m[2] * m[8]) * k, (m[2] * m[4] - m[0] * m[6]) * k },
	                  { c02 * k, (m[1] * m[8] - m[0] * m[9]) * k, (m[0] * m[5] - m[1] * m[4]) * k } };
	memcpy(s_back, r, sizeof r);
	for (int i = 0; i < 3; i++) s_eye[i] = -(m[12] * r[0][i] + m[13] * r[1][i] + m[14] * r[2][i]);
	s_viewed = true;
	s_viewSerial++;
}

// The light at the camera: direction, colour and ambient
extern "C" void HostSnowLight(const float * direction, unsigned colour, unsigned ambient) {
	float length = sqrtf(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
	float ease = std::min(s_tick * 2, 1.0f);
	for (int i = 0; i < 3; i++) {
		if (length > 0) s_sun[i] = Mix(s_sun[i], -direction[i] / length, ease);
		s_light[i] = Mix(s_light[i], (colour >> (16 - 8 * i) & 255) / 255.0f, ease);
		s_ambient[i] = Mix(s_ambient[i], (ambient >> (16 - 8 * i) & 255) / 255.0f, ease);
	}
}

// The field

static gpu::Texture * s_field;
static int s_tile[TILES][TILES][2];      // which world tile each part of the field holds
static double s_epoch;                   // time the field's values are relative to
constexpr int CELLS = 32;                // cells across the field, one bit each if it has a trail
static uint32_t s_trailed[CELLS];

static const char STAMP_VS[] = R"(
struct VIn { float4 at : ATTR0; float4 line_ : ATTR1; float4 deep : ATTR2; };
struct V2P { float4 pos : SV_Position; float2 at : TEXCOORD0; float4 line_ : TEXCOORD1; float4 deep : TEXCOORD2; };
V2P main(VIn i) {
	V2P o;
	o.pos = float4(i.at.xy, 0, 1);
	o.at = i.at.zw;
	o.line_ = i.line_;
	o.deep = i.deep;
	return o;
}
)";
static const char NOISE[] = R"(
struct V2P { float4 pos : SV_Position; float2 at : TEXCOORD0; float4 line_ : TEXCOORD1; float4 deep : TEXCOORD2; };
float Hash(float2 p) {
	uint2 q = (uint2)(int2)p * uint2(1597334673, 3812015801);
	uint n = (q.x ^ q.y) * 1597334673;
	return (n ^ n >> 15) * (1.0 / 4294967296.0);
}
float Noise(float2 p, float2 around) {
	float2 c = floor(p), f = p - c;
	f = f * f * f * (f * (f * 6 - 15) + 10);
	float2 a = c - around * floor(c / around), b = c + 1 - around * floor((c + 1) / around);
	return lerp(lerp(Hash(a), Hash(float2(b.x, a.y)), f.x), lerp(Hash(float2(a.x, b.y)), Hash(b), f.x), f.y);
}
)";
// a trail: a ragged hollow with ridges on both sides
static const char STAMP_PS[] = R"(
float4 main(V2P i) : SV_Target {
	float2 along = i.line_.zw - i.line_.xy, from = i.at - i.line_.xy;
	float reach = dot(from, along) / max(dot(along, along), 1e-4), t = saturate(reach);
	float past = abs(reach - t) * length(along) / i.deep.z;   // no ridge at the ends
	float rough = Noise(i.at * 0.6, 65536) * 0.6 + Noise(i.at * 1.7, 65536) * 0.4;
	float d = length(from - along * t) / i.deep.z + (rough - 0.5) * 0.3;
	float deep = lerp(i.deep.x, i.deep.y, t);
	float hollow = (1 - smoothstep(0.25, 1.1, d)) * (0.9 + 0.1 * rough) * saturate(1 - past * past);
	float rim = saturate(1 - abs(d - 1.35) / 0.55) * saturate(1 - past * 4);
	return float4(hollow * deep, rim * rim * (3 - 2 * rim) * deep * (0.55 + 0.35 * Noise(i.at * 0.35, 65536) + 0.25 * Noise(i.at * 1.3, 65536)), 0, 0) * i.deep.w;
}
)";
static const char CLEAR_PS[] = "float4 main(V2P i) : SV_Target { return 0; }\n";
// slopes of untouched snow: wind ripples and lumps
static const char LIE_PS[] = R"(
float High(float2 p) {
	float h = 0;
	h += Noise(p / 32, 16) * 4.0;
	h += Noise(p / 16, 32) * 1.6;
	h += Noise(float2(p.x + p.y, p.y) / float2(8, 16), float2(64, 32)) * 0.6;
	h += Noise(float2(p.x + p.y, p.y) / float2(4, 8), float2(128, 64)) * 0.3;
	h += Noise(p / 2, 256) * 0.16;
	h += Noise(p, 512) * 0.09;
	return h;
}
float4 main(V2P i) : SV_Target {
	const float e = 0.25;
	return float4(0, 0, High(i.at + float2(e, 0)) - High(i.at - float2(e, 0)), High(i.at + float2(0, e)) - High(i.at - float2(0, e))) / (2 * e);
}
)";

static std::vector<float> s_quads;
static std::vector<uint32_t> s_indices;

// Draws part of the world, no larger than one repeat of the field
static void Quad(float x0, float z0, float x1, float z1, const float line[4], const float deep[4]) {
	float ox = floorf((x0 + 0.01f) / FIELD) * FIELD, oz = floorf((z0 + 0.01f) / FIELD) * FIELD;
	for (int k = 0; k < 4; k++) {
		float x = k & 1 ? x1 : x0, z = k & 2 ? z1 : z0;
		float v[12] = { (x - ox) / FIELD * 2 - 1, 1 - (z - oz) / FIELD * 2, x, z, line[0], line[1], line[2], line[3], deep[0], deep[1], deep[2], deep[3] };
		s_quads.insert(s_quads.end(), v, v + 12);
	}
}

static void Stamp(const Track & t, float x0, float z0, float x1, float z1) {
	float reach = t.width * 2.2f;
	x0 = std::max(x0, std::min(t.a[0], t.b[0]) - reach), x1 = std::min(x1, std::max(t.a[0], t.b[0]) + reach);
	z0 = std::max(z0, std::min(t.a[1], t.b[1]) - reach), z1 = std::min(z1, std::max(t.a[1], t.b[1]) + reach);
	if (x0 >= x1 || z0 >= z1) return;
	float line[4] = { t.a[0], t.a[1], t.b[0], t.b[1] }, deep[4] = { t.deepA, t.deepB, t.width, (float)exp((t.time - s_epoch) / FILL) };
	// split where the field repeats
	float mx = (floorf(x0 / FIELD) + 1) * FIELD, mz = (floorf(z0 / FIELD) + 1) * FIELD;
	for (int i = 0; i < 4; i++) {
		float a = i & 1 ? mx : x0, b = i & 1 ? x1 : std::min(x1, mx), c = i & 2 ? mz : z0, d = i & 2 ? z1 : std::min(z1, mz);
		if (a >= b || c >= d) continue;
		Quad(a, c, b, d, line, deep);
		constexpr float CELL = FIELD / CELLS;
		for (int z = (int)floorf(c / CELL); z * CELL < d; z++) for (int x = (int)floorf(a / CELL); x * CELL < b; x++)
			s_trailed[z & CELLS - 1] |= 1u << (x & CELLS - 1);
	}
}

static void Send(gpu::Shader * ps, uint8_t mask, bool most) {
	size_t count = s_quads.size() / 48;
	if (count && s_stampVs && ps) {
		for (size_t n = s_indices.size() / 6; n < count; n++)
			for (uint32_t k : { 0, 1, 2, 2, 1, 3 }) s_indices.push_back((uint32_t)n * 4 + k);
		static const float none[4] = {};
		gpu::Draw d;
		memset(&d, 0, sizeof d);
		d.colour = s_field;
		d.viewport[2] = d.viewport[3] = FIELD_TEXELS;
		d.scissor = { 0, 0, FIELD_TEXELS, FIELD_TEXELS };
		d.vertexShader = s_stampVs;
		d.pixelShader = ps;
		d.state.writeMask = mask;
		d.state.depthFunc = d.state.stencilFunc = 7;
		d.state.topology = gpu::TOPOLOGY_TRIANGLES;
		if (most) {
			d.state.blendEnable = 1;
			d.state.srcColour = d.state.dstColour = d.state.srcAlpha = d.state.dstAlpha = gpu::BLEND_ONE;
			d.state.blendOp = gpu::OP_MAX;
		}
		d.vertexConstants = d.pixelConstants = none;
		d.vertexConstantBytes = d.pixelConstantBytes = sizeof none;
		d.vertices = s_quads.data();
		d.stride = 48;
		d.vertexCount = (UINT)count * 4;
		d.indices = s_indices.data();
		d.indexCount = (UINT)count * 6;
		g_gpu->Submit(d);
	}
	s_quads.clear();
}

static void MakeField() {
	gpu::TextureDesc desc;
	desc.width = desc.height = FIELD_TEXELS;
	desc.format = gpu::FORMAT_FLOAT16;
	desc.target = true;
	s_field = g_gpu->CreateTexture(desc, nullptr);
	if (!s_field) return;
	const float none[4] = {};
	g_gpu->ClearColour(s_field, none, nullptr, 0);
	Quad(0, 0, FIELD, FIELD, none, none);
	Send(s_lie, 12, false);
	for (auto & row : s_tile) for (auto & t : row) t[0] = INT_MIN;
}

static float s_middle[2];

static void MoveField() {
	if (s_time - s_epoch > FILL * 9) {
		s_epoch = s_time;
		for (auto & row : s_tile) for (auto & t : row) t[0] = INT_MIN;
	}
	int cx = (int)lroundf(s_eye[0] / TILE), cz = (int)lroundf(s_eye[2] / TILE);
	s_middle[0] = cx * TILE, s_middle[1] = cz * TILE;
	float left = s_middle[0] - FIELD / 2, top = s_middle[1] - FIELD / 2;
	static std::vector<std::array<float, 2>> moved;
	moved.clear();
	float bounds[4] = { 1e9f, 1e9f, -1e9f, -1e9f };
	const float none[4] = {};
	for (int z = cz - TILES / 2; z < cz + TILES / 2; z++) for (int x = cx - TILES / 2; x < cx + TILES / 2; x++) {
		int * t = s_tile[z & TILES - 1][x & TILES - 1];
		if (t[0] == x && t[1] == z) continue;
		t[0] = x, t[1] = z;
		float at[2] = { x * TILE, z * TILE };
		moved.push_back({ at[0], at[1] });
		constexpr int EACH = CELLS / TILES;
		for (int k = 0; k < EACH; k++) s_trailed[(z * EACH + k) & CELLS - 1] &= ~(((1u << EACH) - 1) << (x * EACH & CELLS - 1));
		Quad(at[0], at[1], at[0] + TILE, at[1] + TILE, none, none);
		bounds[0] = std::min(bounds[0], at[0]), bounds[1] = std::min(bounds[1], at[1]);
		bounds[2] = std::max(bounds[2], at[0] + TILE), bounds[3] = std::max(bounds[3], at[1] + TILE);
	}
	if (!moved.empty()) {
		Send(s_clear, 3, false);
		for (const Track & t : s_tracks) {
			if (s_time - t.time > FILL * 4 || std::max(t.a[0], t.b[0]) + 8 < bounds[0] || std::min(t.a[0], t.b[0]) - 8 > bounds[2] ||
			    std::max(t.a[1], t.b[1]) + 8 < bounds[1] || std::min(t.a[1], t.b[1]) - 8 > bounds[3]) continue;
			for (auto & at : moved) Stamp(t, at[0], at[1], at[0] + TILE, at[1] + TILE);
		}
	}
	for (const Track & t : s_fresh) Stamp(t, left, top, left + FIELD, top + FIELD);
	s_fresh.clear();
	for (auto & [who, w] : s_walkers)   // the cell each one is in
		if (w.in && s_ticks - w.seen < 8)
			Stamp({ { w.from[0], w.from[1] }, { w.last[0], w.last[2] }, w.fromDeep, w.deep, w.width, s_time }, left, top, left + FIELD, top + FIELD);
	Send(s_stamp, 3, true);
}

void SnowFrame() {
	if (Map * made = s_made.exchange(nullptr)) {
		delete s_map;
		s_map = made;
		s_map->pixels.shrink_to_fit();
		if (s_mapTexture) g_gpu->Release(s_mapTexture);
		gpu::TextureDesc desc;
		desc.width = MAP * 2;
		desc.height = MAP;
		gpu::SubData data = { made->pixels.data(), MAP * 8, MAP * MAP * 8 };
		s_mapTexture = g_gpu->CreateTexture(desc, &data);
		s_map->pixels = {};
		s_mapStage = made->stage;
		s_maps++;
		s_tracks.clear();
		s_track = 0;
		s_walkers.clear();
		s_puffs.clear();
		for (auto & row : s_tile) for (auto & t : row) t[0] = INT_MIN;
	}
	if (!HostSnow() || !s_mapTexture) return;
	if (HostSnow() == SNOW_HIGH && !s_field) MakeField();
	if (HostSnow() == SNOW_HIGH && s_field) MoveField();
	static double moved;
	MovePuffs((float)std::clamp(s_time - moved, 0.0, 0.1));
	moved = s_time;
}

void SnowDrawn() { s_viewed = false; }
static bool Mapped() { return s_mapTexture && s_mapStage == s_stage && !s_making && !s_made && s_mapMode == HostSnow(); }
bool SnowReady() { return s_viewed && Mapped() && (s_field || s_mapMode == SNOW_LOW); }
unsigned SnowKept() { return HostSnow() != SNOW_LOW ? HostSnow() / SNOW_HIGH : Mapped() ? 1 + s_maps : 0; }
const float * SnowEye() { return s_eye; }

void SnowTextures(gpu::Draw & d) {
	d.textures[2] = s_mapTexture;
	d.textures[3] = s_field;
	for (int i = 2; i < 4; i++) {
		gpu::Sampler & s = d.samplers[i];
		memset(&s, 0, sizeof s);
		s.minLinear = s.magLinear = 1;
		s.maxAnisotropy = 1;
	}
}

UINT SnowSort(const float * vertices, UINT width, std::vector<uint32_t> & triangles) {
	std::vector<uint32_t> rest;
	size_t walls = 0;
	for (size_t i = 0; i + 2 < triangles.size(); i += 3) {
		const float * a = vertices + triangles[i] * width, * b = vertices + triangles[i + 1] * width, * c = vertices + triangles[i + 2] * width;
		float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
		float x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx;
		bool wall = y * y < 0.03f * (x * x + z * z) && std::max({ a[1], b[1], c[1] }) - std::min({ a[1], b[1], c[1] }) > 6;
		if (!wall) rest.insert(rest.end(), &triangles[i], &triangles[i] + 3);
		else for (int k = 0; k < 3; k++) triangles[walls++] = triangles[i + k];
	}
	std::copy(rest.begin(), rest.end(), triangles.begin() + walls);
	return (UINT)walls;
}

// A view space row in the world
static void ToWorld(const float * v, float * out) {
	for (int k = 0; k < 3; k++) out[k] = v[0] * s_back[0][k] + v[1] * s_back[1][k] + v[2] * s_back[2][k];
}
static bool Open(const float * at) { return at[1] > Lowest(at[0], at[2]) - SLACK; }

bool SnowOpen(const float * m) {
	float at[3];
	ToWorld(m + 12, at);
	for (int k = 0; k < 3; k++) at[k] += s_eye[k];
	return Open(at);
}

UINT SnowLies(const float * m, std::vector<float> & vertices, UINT width, std::vector<uint32_t> & triangles, bool & moves) {
	constexpr float LEAST = 2000, NARROW = 32;   // square units worth a draw, and what is too narrow to matter
	static std::vector<uint32_t> lies, rest;
	static std::unordered_map<uint64_t, uint32_t> cuts;   // an edge's middle vertex, or 0
	lies.clear(), rest.clear(), cuts.clear();
	float t[4][3], area = 0;
	for (int i = 0; i < 4; i++) ToWorld(m + i * 4, t[i]);
	for (int k = 0; k < 3; k++) t[3][k] += s_eye[k];
	moves = false;
	for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) moves |= fabsf(t[i][k] - (i == k)) > 0.05f;
	auto place = [&](uint32_t n) {
		const float * v = &vertices[(size_t)n * width];
		std::array<float, 3> p;
		for (int k = 0; k < 3; k++) p[k] = v[0] * t[0][k] + v[1] * t[1][k] + v[2] * t[2][k] + t[3][k];
		return p;
	};
	auto rise = [](const std::array<float, 3> & a, const std::array<float, 3> & b, const std::array<float, 3> & c, float & x, float & z) {
		float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
		x = uy * vz - uz * vy, z = ux * vy - uy * vx;
		return uz * vx - ux * vz;
	};
	float all = 0, x, z;
	for (size_t i = 0; i < triangles.size(); i += 3) all += std::max(rise(place(triangles[i]), place(triangles[i + 1]), place(triangles[i + 2]), x, z), 0.0f) / 2;
	const size_t most = vertices.size() + (size_t)(all / 1000) * width;   // cuts no more than its size is worth
	// decided from the edge alone, so both triangles at it are cut the same and no gap opens
	auto cut = [&](uint32_t a, uint32_t b) {
		if (a > b) std::swap(a, b);
		auto [at, made] = cuts.try_emplace((uint64_t)a << 32 | b, 0);
		if (!made) return at->second;
		auto p = place(a), q = place(b);
		const float length = fabsf(p[0] - q[0]) + fabsf(p[2] - q[2]);
		auto open = [&](float along) {
			float between[3];
			for (int k = 0; k < 3; k++) between[k] = Mix(p[k], q[k], along);
			return Open(between);
		};
		// where a roof's edge crosses it, nearest the middle
		const int steps = std::min((int)(length / NARROW), 64);
		float from = -1, to = 0;
		bool was = steps > 1 && open(0.5f / steps);
		for (int i = 1; i < steps; i++) {
			bool is = open((i + 0.5f) / steps);
			if (is != was && (from < 0 || abs(2 * i - steps) < fabsf((from + to) * steps - steps))) from = (i - 0.5f) / steps, to = (i + 0.5f) / steps;
			was = is;
		}
		if (from < 0 || vertices.size() >= most) return 0u;
		const bool first = open(from);
		for (int i = 0; i < 4; i++) {
			float middle = (from + to) / 2;
			(open(middle) == first ? from : to) = middle;
		}
		at->second = (uint32_t)(vertices.size() / width);
		vertices.resize(vertices.size() + width);
		for (UINT i = 0; i < width; i++) vertices[(size_t)at->second * width + i] = Mix(vertices[(size_t)a * width + i], vertices[(size_t)b * width + i], from);
		return at->second;
	};
	for (size_t i = 0; i < triangles.size(); i += 3) {
		uint32_t v[3] = { triangles[i], triangles[i + 1], triangles[i + 2] }, middle = 0;
		auto a = place(v[0]), b = place(v[1]), c = place(v[2]);
		float y = rise(a, b, c, x, z), centre[3];
		bool up = y > 0 && y * y > 0.5f * (x * x + z * z);
		float longest = 0;
		int side = 0;
		for (int k = 0; up && !moves && k < 3; k++) {
			auto p = place(v[k]), q = place(v[(k + 1) % 3]);
			float length = fabsf(p[0] - q[0]) + fabsf(p[2] - q[2]);
			if (uint32_t n = length > longest ? cut(v[k], v[(k + 1) % 3]) : 0) longest = length, middle = n, side = k;
		}
		if (middle) {
			uint32_t from = v[side], to = v[(side + 1) % 3], third = v[(side + 2) % 3];
			triangles.insert(triangles.end(), { from, middle, third, middle, to, third });
			continue;
		}
		for (int k = 0; k < 3; k++) centre[k] = (a[k] + b[k] + c[k]) / 3;
		up = up && (moves || Open(centre));
		(up ? lies : rest).insert((up ? lies : rest).end(), v, v + 3);
		if (up) area += y / 2;
	}
	triangles = rest;
	triangles.insert(triangles.end(), lies.begin(), lies.end());
	return (UINT)(area < LEAST ? triangles.size() : rest.size());
}

// Lumps and grain, lit from one side
gpu::Texture * SnowCover() {
	static gpu::Texture * texture;
	if (texture) return texture;
	std::vector<float> high((size_t)COVER * COVER);
	for (auto [cells, tall] : { std::pair(4, 5.0f), { 8, 2.4f }, { 32, 0.35f }, { 64, 0.25f } }) {
		std::vector<float> knots(cells * cells);
		for (float & k : knots) k = Random();
		for (int z = 0; z < COVER; z++) for (int x = 0; x < COVER; x++) {
			float u = x * cells / (float)COVER, v = z * cells / (float)COVER, fu = Smooth(0, 1, u - (int)u), fv = Smooth(0, 1, v - (int)v);
			int i = (int)u, j = (int)v, i2 = (i + 1) % cells, j2 = (j + 1) % cells;
			high[z * COVER + x] += tall * Mix(Mix(knots[j * cells + i], knots[j * cells + i2], fu), Mix(knots[j2 * cells + i], knots[j2 * cells + i2], fu), fv);
		}
	}
	std::vector<uint8_t> pixels((size_t)COVER * COVER * 4);
	for (int z = 0; z < COVER; z++) for (int x = 0; x < COVER; x++) {
		float slope = high[z * COVER + (x + 1) % COVER] + high[(z + 1) % COVER * COVER + x] - 2 * high[z * COVER + x];
		float light = std::clamp(0.95f + slope * 0.16f, 0.0f, 1.0f);
		uint8_t * p = &pixels[(z * COVER + x) * 4];
		p[0] = (uint8_t)(std::min(light * 1.04f, 1.0f) * 255), p[1] = (uint8_t)(light * 253), p[2] = (uint8_t)(light * 247), p[3] = 255;
	}
	gpu::TextureDesc desc;
	desc.width = desc.height = COVER;
	desc.generateMips = true;
	gpu::SubData data = { pixels.data(), COVER * 4, COVER * COVER * 4 };
	return texture = g_gpu->CreateTexture(desc, &data);
}

static void Haze(float * out) {
	float l = 0, c[3];
	for (int i = 0; i < 3; i++) c[i] = s_ambient[i] * 0.75f + s_light[i] * 0.4f;
	l = c[0] * 0.3f + c[1] * 0.59f + c[2] * 0.11f;
	static const float cold[3] = { 0.93f, 1.0f, 1.09f };
	for (int i = 0; i < 3; i++) out[i] = std::min(Mix(c[i], l, 0.7f) * cold[i], 0.92f);
}

const float * SnowConstants(const SnowScreen & s) {
	static float v[SNOW_CONSTANTS][4];
	static SnowScreen of;
	static unsigned serial;
	if (serial == s_viewSerial && of == s) return v[0];
	of = s;
	serial = s_viewSerial;
	// pixel to view space (kx x + c), then rotated into the world
	float kx = 2 * s.target[0] / (s.host[0] * s.wide * s.viewport[2]), ky = -2 * s.target[1] / (s.host[1] * s.viewport[3]);
	float cx = (((-1 - s.shift) / s.wide + 1) * s.target[0] / 2 - s.viewport[0] - s.viewport[2] / 2) * 2 / s.viewport[2];
	float cy = (s.viewport[1] + s.viewport[3] / 2) * 2 / s.viewport[3];
	for (int i = 0; i < 3; i++) {
		v[0][i] = kx / s.x * s_back[0][i];
		v[1][i] = ky / s.y * s_back[1][i];
		v[2][i] = cx / s.x * s_back[0][i] + cy / s.y * s_back[1][i] + s_back[2][i] / s.w;
		v[3][i] = s_eye[i];
	}
	v[0][3] = s.farDepth;
	v[1][3] = (float)fmod(s_time, 3600);
	v[2][3] = (float)exp((s_epoch - s_time) / FILL);
	v[3][3] = DEPTH;
	v[4][0] = s_map->scale, v[4][1] = -s_map->x * s_map->scale - 0.5f, v[4][2] = -s_map->z * s_map->scale - 0.5f, v[4][3] = MAP - 2;
	v[5][0] = s_map->range * 65280 / 65535, v[5][1] = s_map->range * 255 / 65535, v[5][2] = s_map->low;
	v[6][0] = s_middle[0], v[6][1] = s_middle[1], v[6][2] = FIELD / 2 - TILE, v[6][3] = SNOW_NEAR;
	float length = sqrtf(s_sun[0] * s_sun[0] + s_sun[1] * s_sun[1] + s_sun[2] * s_sun[2]);
	for (int i = 0; i < 3; i++) v[7][i] = s_sun[i] / std::max(length, 0.01f);
	Haze(v[8]);
	v[7][3] = Smooth(0.2f, 0.7f, v[8][1]);   // day or night
	v[8][3] = 1 / 1700.0f;
	memcpy(v[9], s_trailed, sizeof s_trailed);
	return v[0];
}

// Shaders

const char * const SNOW_CONSTANTS_SOURCE =
	"\tfloat4 snowX, snowY, snowZ;   // world position per pixel x, y and at 0, all times w. w: far depth, time, how far trails have filled\n"
	"\tfloat4 snowEye, snowMap, snowHeight, snowField, snowSun, snowHaze, snowTrailed[8];\n";

const char * const SNOW_FUNCTIONS_SOURCE = R"(
float4 SnowField(float2 at) { return texture3.SampleLevel(sampler3, at / 512, 0); }
float4 SnowMap(float2 at, float side) {
	return texture2.SampleLevel(sampler2, (clamp(at * snowMap.x + snowMap.yz, 0, snowMap.w) + float2(side + 0.5, 0.5)) * float2(1.0 / 4096, 1.0 / 2048), 0);
}
float SnowHigh(float4 map) { return dot(map.rg, snowHeight.xy) + snowHeight.z; }
uint SnowTrailed(float2 at) {
	uint2 c = (uint2)(int2)floor(at / 16) & 31;
	return asuint(snowTrailed[c.y >> 2][c.y & 3]) >> c.x & 1;
}
// snow height for a given depth
float SnowLie(float2 at, float whole, float trails) {
	float4 f = SnowField(at) * snowZ.w * trails;
	float hollow = saturate(f.r);
	return whole * (1 - 0.94 * hollow + 0.5 * saturate(f.g) * (1 - hollow));
}
float SnowHash(float2 p) {
	float3 q = frac(p.xyx * float3(0.1031, 0.1030, 0.0973));
	q += dot(q, q.yzx + 33.33);
	return frac((q.x + q.y) * q.z);
}
)";

// White in the sun and blue in the shade, or an overcast sky
std::string SnowToneSource(const char * colour, bool sky) {
	const std::string c = colour, light = "dot(" + c + ".rgb, float3(0.3, 0.59, 0.11))";
	return "\t" + c + ".rgb = " + (sky ? c + ".rgb * 0.3 + " + light + " * float3(0.62, 0.66, 0.71);\n"
		: light + " * (float3(1.75, 2.0, 2.5) - float3(0.8, 1.06, 1.6) * " + light + ");\n");
}

std::string SnowStartSource(uint32_t word) {
	if (word >= SNOW_SHADE) return {};
	std::string s = R"(
	float3 snowView = i.pos.x * snowX.xyz + i.pos.y * snowY.xyz + snowZ.xyz, snowP = snowEye.xyz + i.pos.w * snowView;
	float snowOne = rsqrt(dot(snowView, snowView)), snowFar = i.pos.w / snowOne;   // 1 / length of the view ray
)";
	if (word & SNOW_RAISE) s += "\tdepth = i.pos.z;\n";
	if (!(word & (SNOW_COVER | SNOW_RAISE))) return s;
	s += R"(
	float3 snowDx = ddx(snowP), snowDy = ddy(snowP), snowN = cross(snowDx, snowDy), snowAt = snowP;
	snowN *= (dot(snowN, snowView) > 0 ? -1 : 1) / max(length(snowN), 1e-12);
	float snowPixel = max(length(snowDx), length(snowDy)), snowCover = 0, snowSunk = 0, snowSunny = 1, snowDull = 1;
	float3 snowOut = snowP + float3(snowN.x, 0, snowN.z) * 1.6 / snowMap.x;
	float4 snowLies = SnowMap(snowOut.xz, 0);
	float snowOver = snowOut.y - SnowHigh(snowLies);   // the ground
	[branch] if (snowN.y > SNOW_LEAST || (abs(snowOver) < 6 && snowN.y > -0.3)) {
		float2 snowBig = SnowField(snowP.xz * 0.11).ba;
		float snowPatch = snowBig.x + snowBig.y, snowOpen = 1, snowSide = 0;
		// wind blows some in under a roof's edge
		[branch] if (snowOver < -8) {
			snowSide = 2048;
			snowOver = snowOut.y - SnowHigh(SnowMap(snowOut.xz, snowSide));
			snowOpen = snowOver > -8 ? smoothstep(0.42, 0.62, snowLies.a + snowPatch * 0.5) : 0;
		}
		snowCover = SNOW_LIES * snowOpen;
		// piled against a wall
		float snowBank = snowEye.w * snowLies.b * 1.1 + 0.6 + snowPatch * 1.5;
		snowBank = smoothstep(0, 1, snowBank - snowOver) * smoothstep(-5, -3.5, snowOver) * smoothstep(-0.3, -0.1, snowN.y) * step(snowLies.a, 0.95) * snowOpen;
		snowCover = max(snowCover, snowBank);
		[branch] if (snowCover > 0.004) {
			float snowWhole = snowEye.w * snowLies.b * snowCover;
			bool snowTrod = snowPixel < 2 && abs(snowOver) < 6 && all(abs(snowP.xz - snowField.xy) < snowField.z);
			float snowTrails = saturate(2 - snowPixel);
)";
	for (const char * name : { "SNOW_LEAST", "SNOW_LIES" }) {
		bool least = name[5] == 'L' && name[6] == 'E', dust = word & SNOW_DUST;
		const char * is = least ? dust ? "0.7" : "0.2" : dust ? "smoothstep(0.7, 0.97, snowN.y) * 0.85" : "smoothstep(0.42, 0.72, snowN.y + snowPatch * 0.3)";
		s.replace(s.find(name), strlen(name), is);
	}
	if (word & SNOW_RAISE) s += R"(
			float snowLift = snowWhole * saturate((snowField.w - snowFar) / 70);
			[branch] if (snowLift > 0.02 && snowN.y > 0.6 && abs(snowOver) < 4) {
				// march down the view ray to the snow's surface
				float3 along = snowView * snowOne;
				float rise = max(-dot(along, snowN) / snowN.y, 0.02), back = min(snowLift * 1.4 / rise, 50);
				// stop where the ground height changes, like the edge of a step
				for (int n = 0; n < 5 && abs(SnowHigh(SnowMap(snowP.xz - along.xz * back, snowSide)) + snowOver - snowP.y - dot(snowN.xz, along.xz) * back / snowN.y) > 0.9; n++) back *= 0.5;
				float low = min(snowLift / rise, back);
				[branch] if (snowTrod && (SnowTrailed(snowP.xz) | SnowTrailed(snowP.xz - along.xz * back * 0.5) | SnowTrailed(snowP.xz - along.xz * back))) {
					int steps = clamp((int)(back * 1.6), 4, 14);
					float stride = back / steps, high = back;   // the surface is between these two
					low = 0;
					for (int k = 0; k <= steps; k++) {
						if (rise * back < SnowLie(snowP.xz - along.xz * back, snowLift, snowTrails)) {
							low = back;
							break;
						}
						high = back;
						back -= stride;
					}
					for (int j = 0; j < 5 && low < high; j++) {
						float middle = (low + high) * 0.5;
						if (rise * middle < SnowLie(snowP.xz - along.xz * middle, snowLift, snowTrails)) low = middle;
						else high = middle;
					}
				}
				low = clamp(low, 0, snowFar * 0.9);
				snowAt = snowP - along * low;
				depth = snowX.w + (i.pos.z - snowX.w) / (1 - low / snowFar);
			}
)";
	if (word & SNOW_COVER) s += R"(
			float2 slope = snowBig * 0.35;
			[branch] if (snowPixel < 1) slope += SnowField(snowAt.xz).ba * saturate(1.6 - snowPixel * 1.6) * 0.6;
			[branch] if (snowPixel < 0.175) slope += SnowField(snowAt.xz * 2.3).ba * saturate(1.4 - snowPixel * 8) * 0.5;
			float shaded = 0;
			[branch] if (snowTrod && snowN.y > 0.5 && SnowTrailed(snowAt.xz)) {
				float e = max(0.3, snowPixel * 0.7);
				float4 high = float4(SnowLie(snowAt.xz + float2(e, 0), snowWhole, snowTrails), SnowLie(snowAt.xz - float2(e, 0), snowWhole, snowTrails),
				                     SnowLie(snowAt.xz + float2(0, e), snowWhole, snowTrails), SnowLie(snowAt.xz - float2(0, e), snowWhole, snowTrails));
				slope += (high.xz - high.yw) / (2 * e);
				high.x = dot(high, 0.25);
				snowSunk = saturate(1 - high.x / max(snowWhole, 0.01));
				shaded = saturate((SnowLie(snowAt.xz + snowSun.xz * 1.3, snowWhole, snowTrails) - high.x - snowSun.y * 0.9) * 0.9);
			}
			float3 tilt = normalize(snowN + float3(-slope.x, 0, -slope.y) * 0.8);
			snowSunny = clamp(1 + (dot(tilt, snowSun.xyz) - dot(snowN, snowSun.xyz)) * 0.9, 0.3, 1.35) * (1 - 0.35 * shaded);
			snowDull = clamp(1 + (tilt.y - snowN.y) * 0.45 + dot(tilt.xz - snowN.xz, snowSun.xz) * 0.3, 0.5, 1.2);
)";
	s += "\t\t}\n\t}\n";
	return s;
}

std::string SnowTexelSource(uint32_t word) {
	return word & SNOW_COVER ? "\tt0.rgb = lerp(t0.rgb, float3(0.93, 0.95, 0.98), snowCover);\n" : "";
}

std::string SnowEndSource(uint32_t word) {
	if (word & (SNOW_LOW_COVER | SNOW_LOW_SKY))
		return SnowToneSource("result", word & SNOW_LOW_SKY);
	if (word == SNOW_SHADE) return "\tresult.rgb = lerp(1, float3(0.70, 0.79, 0.92), saturate(result.a * 2));\n";
	std::string s;
	// makes daylight duller and darkens the area around lights
	if (word & SNOW_HAZE && !(word & (SNOW_TIMES | SNOW_ADDED)))
		s += "\tresult.rgb = lerp(dot(result.rgb, float3(0.3, 0.59, 0.11)) * float3(0.95, 1, 1.07), result.rgb, 0.82);\n"
		     "\tresult.rgb = result.rgb * (1.22 - 0.22 * result.rgb) + 0.015;\n";
	if (word & SNOW_COVER) s += R"(
	[branch] if (snowCover > 0) {
		// white unless the light is strongly coloured, blue in shade
		float light = dot(result.rgb, float3(0.3, 0.59, 0.11)), most = max(result.r, max(result.g, result.b)), least = min(result.r, min(result.g, result.b));
		float3 hue = lerp(1, result.rgb / max(light, 0.02), smoothstep(0.62, 0.95, (most - least) / max(most, 0.02)));
		float sunny = smoothstep(0.5, 0.9, light);
		light = lerp(lerp(light, sqrt(light) * 1.04, 0.45 + 0.55 * snowSun.w), 0.9 * light, sunny);
		float3 snow = light * hue * lerp(float3(0.88, 0.97, 1.12), 1, sunny);
		// sides facing away get the sky's light
		float shade = lerp(snowDull, snowSunny, sunny);
		snow *= lerp(float3(0.42, 0.55, 0.78), float3(1.01, 1, 0.985), min(shade, 1)) * max(shade, 1);
		snow *= lerp(1, float3(0.74, 0.86, 1), snowSunk);
		result.rgb = lerp(result.rgb, snow, snowCover);
		// glints that change with the view
		[branch] if (snowFar < 240) {
			float glint = SnowHash(floor(snowAt.xz * (snowFar < 60 ? 8 : snowFar < 120 ? 4 : 2))), turn = frac(glint * 91.7 + dot(snowView, float3(17, 13, 19)) * snowOne);
			glint = smoothstep(0.985, 1, glint) * smoothstep(0.75, 1, 1 - abs(turn * 2 - 1)) * saturate(2 - snowFar / 120);
			result.rgb += glint * snowCover * light * (0.35 + 1.4 * sunny);
		}
	}
)";
	if (word & SNOW_SKY) s += R"(
	{
		float up = snowView.y * snowOne, light = dot(result.rgb, float3(0.3, 0.59, 0.11));
		result.rgb = lerp(result.rgb, lerp(light * float3(0.9, 0.97, 1.06), snowHaze.rgb, 0.45), 0.72);
		result.rgb = lerp(result.rgb, snowHaze.rgb, 0.96 * exp(-max(up, 0) * 5));
	}
)";
	if (word & SNOW_HAZE) {
		s += "\tfloat snowThick = 1 - exp(-pow(snowFar * snowHaze.w, 1.2));\n";
		s += word & SNOW_ADDED ? "\tresult.rgb *= 1 - snowThick;\n" : word & SNOW_TIMES ? "\tresult.rgb = lerp(result.rgb, 1, snowThick);\n"
		   : "\tresult.rgb = lerp(result.rgb, snowHaze.rgb, snowThick);\n";
	}
	return s;
}

// Falling snow

static const char FALL_VS[] = R"(
Texture2D map : register(t2);
cbuffer VSC : register(b0) {
	row_major float4x4 toClip;
	float4 eye;       // w: box size
	float4 drift;     // w: flake size
	float4 relative;  // screen motion during the exposure, w: minimum size / w
	float4 where, high;
	float4 colour;
	float4 shape;     // x: pixel height / width, y: time, z: near limit
};
struct V2P { float4 pos : SV_Position; float4 colour : COLOR0; float3 at : TEXCOORD0; };
uint Next(inout uint s) { s = s * 1664525 + 1013904223; return (s ^ s >> 13) * 1597334677; }
float One(inout uint s) { return Next(s) * (1.0 / 4294967296.0); }
V2P main(uint id : SV_VertexID) {
	uint s = (id >> 2) * 2654435769;
	Next(s);
	float3 p = float3(One(s), One(s), One(s));
	float speed = (6 + floor(One(s) * 5)) / 8, big = One(s), turn = One(s) * 6.283;
	p = p * eye.w + drift.xyz * speed;
	float2 sway = sin(shape.y * float2(1.1, 0.8) * (0.7 + big) + turn * float2(1, 2.3)) * (0.6 + 1.4 * big);
	p.xz += sway;
	p -= eye.w * floor((p - eye.xyz) / eye.w + 0.5);
	float3 from = p - eye.xyz;
	float away = length(from);
	float2 g = clamp(p.xz * where.x + where.yz, 0, where.w);
	float ground = dot(map.Load(int3(g + 0.5, 0)).rg, high.xy) + high.z;
	float4 a = mul(float4(p, 1), toClip), b = mul(float4(p + relative.xyz, 1), toClip);
	V2P o;
	o.at = 0;
	o.colour = 0;
	o.pos = float4(0, 0, -1, 1);
	if (p.y < ground || a.w < shape.z || b.w < shape.z) return o;
	float size = drift.w * (0.55 + 0.9 * big * big), least = relative.w * a.w, seen = size / max(size, least);
	size = max(size, least);
	float2 pa = a.xy / a.w * float2(1, shape.x), pb = b.xy / b.w * float2(1, shape.x), axis = pb - pa;
	float span = length(axis);
	axis = span > 1e-5 ? axis / span : float2(1, 0);
	float radius = size * shape.w / a.w;
	float2 corner = float2((id & 1) ? 1 : -1, (id & 2) ? 1 : -1);
	float2 at = (corner.x > 0 ? pb : pa) + (axis * corner.x + float2(-axis.y, axis.x) * corner.y) * radius;
	o.at = float3(corner.x * (1 + span * 0.5 / radius), corner.y, span * 0.5 / radius);
	float3 light = colour.rgb;
	float fade = saturate((eye.w * 0.5 - away) / (eye.w * 0.12)) * saturate((away - shape.z) / (shape.z * 3)) * saturate((p.y - ground) / 3);
	o.colour = float4(light, colour.a * seen * seen * fade * radius / (radius + span * 0.35));
	o.pos = float4(at.x, at.y / shape.x, a.z / a.w, 1);
	return o;
}
)";
static const char PUFF_VS[] = R"(
cbuffer VSC : register(b0) { row_major float4x4 toClip; float4 colour; float4 shape; };
struct VIn { float4 at : ATTR0; float4 look : ATTR1; };
struct V2P { float4 pos : SV_Position; float4 colour : COLOR0; float3 at : TEXCOORD0; };
V2P main(VIn i) {
	float4 p = mul(float4(i.at.xyz, 1), toClip);
	V2P o;
	o.at = float3(i.look.xy, 0);
	float radius = i.at.w * shape.w;
	p.xy += i.look.xy * radius * float2(1, 1 / shape.x);
	o.colour = float4(colour.rgb * lerp(float3(0.66, 0.77, 0.95), 1, i.look.w), i.look.z * saturate(p.w / 6 - 0.4));
	o.pos = p;
	return o;
}
)";
static const char FALL_PS[] = R"(
struct V2P { float4 pos : SV_Position; float4 colour : COLOR0; float3 at : TEXCOORD0; };
float4 main(V2P i) : SV_Target {
	float2 d = float2(max(abs(i.at.x) - i.at.z, 0), i.at.y);
	float a = saturate(1 - dot(d, d));
	return float4(i.colour.rgb, i.colour.a * a * a);
}
)";

struct FallConstants { float toClip[4][4], eye[4], drift[4], relative[4], where[4], high[4], colour[4], shape[4]; };

static void ToClip(const SnowScreen & s, float out[4][4]) {
	float ax = s.x * s.viewport[2] / s.target[0] * s.wide, bx = ((2 * s.viewport[0] + s.viewport[2]) / s.target[0] - 1) * s.wide + s.shift;
	float ay = s.y * s.viewport[3] / s.target[1], by = 1 - (2 * s.viewport[1] + s.viewport[3]) / s.target[1];
	for (int i = 0; i < 4; i++) {
		const float * v = s_view + i * 4;
		float w = v[2] * s.w;
		out[i][0] = v[0] * ax + w * bx;
		out[i][1] = v[1] * ay + w * by;
		out[i][2] = w * s.farDepth + (i == 3) * s.nearDepth;
		out[i][3] = w;
	}
}

// Runs on the map's thread
static void MakeShaders(bool low) {
	if (!s_flake) {
		s_fall = g_gpu->CreateShader(gpu::STAGE_VERTEX, FALL_VS, 0);
		s_puff = g_gpu->CreateShader(gpu::STAGE_VERTEX, PUFF_VS, 3);
		s_flake = g_gpu->CreateShader(gpu::STAGE_PIXEL, FALL_PS, 0);
	}
	if (low || s_lie) return;
	s_stampVs = g_gpu->CreateShader(gpu::STAGE_VERTEX, STAMP_VS, 7);
	s_stamp = g_gpu->CreateShader(gpu::STAGE_PIXEL, std::string(NOISE) + STAMP_PS, 0);
	s_clear = g_gpu->CreateShader(gpu::STAGE_PIXEL, std::string(NOISE) + CLEAR_PS, 0);
	s_lie = g_gpu->CreateShader(gpu::STAGE_PIXEL, std::string(NOISE) + LIE_PS, 0);
}

void SnowFall(gpu::Texture * colour, gpu::Texture * depth, const SnowScreen & screen) {
	const bool low = s_mapMode == SNOW_LOW;
	const uint32_t flakes = low ? 900 : 9000;   // a layer
	static gpu::Geometry * geometries[2];
	gpu::Geometry *& geometry = geometries[low];
	if (!geometry) {
		std::vector<uint32_t> indices;
		for (uint32_t n = 0; n < flakes; n++) for (uint32_t k : { 0, 1, 2, 2, 1, 3 }) indices.push_back(n * 4 + k);
		geometry = g_gpu->CreateGeometry(nullptr, 0, flakes * 4, indices.data(), (UINT)indices.size());
	}
	if (!s_fall || !s_puff || !s_flake || !geometry) return;
	static double last;
	static double drift[3];
	static float eye[3], speed[3];
	double dt = std::clamp(s_time - last, 0.0, 0.1);
	last = s_time;
	// gusts
	float t = (float)fmod(s_time, 6283.185), gust = 0.55f + 0.3f * sinf(t * 0.31f) + 0.15f * sinf(t * 0.83f + 1);
	float wind[3] = { 17 * gust, -15 - 4 * gust, 9 * gust * (1 + 0.4f * sinf(t * 0.13f)) };
	for (int i = 0; i < 3; i++) {
		drift[i] += wind[i] * dt;
		if (dt > 0) speed[i] = Mix(speed[i], fabsf(s_eye[i] - eye[i]) > 60 ? 0 : (s_eye[i] - eye[i]) / (float)dt, 0.4f);
		eye[i] = s_eye[i];
	}
	FallConstants c;
	memset(&c, 0, sizeof c);
	ToClip(screen, c.toClip);
	const float * v = SnowConstants(screen);
	memcpy(c.where, v + 16, 16);
	memcpy(c.high, v + 20, 16);
	for (int i = 0; i < 3; i++) {
		c.eye[i] = s_eye[i];
		c.colour[i] = std::min(v[32 + i] * 1.25f + 0.08f, 1.0f);
	}
	c.shape[0] = screen.host[1] / screen.host[0];
	c.shape[1] = t;
	c.shape[3] = screen.x * screen.viewport[2] / screen.target[0] * screen.wide;
	gpu::Draw d;
	memset(&d, 0, sizeof d);
	d.colour = colour;
	d.depth = depth;
	SnowTextures(d);
	d.viewport[2] = screen.host[0];
	d.viewport[3] = screen.host[1];
	d.scissor = { (LONG)(screen.viewport[0] / screen.target[0] * screen.host[0]), (LONG)(screen.viewport[1] / screen.target[1] * screen.host[1]),
	              (LONG)((screen.viewport[0] + screen.viewport[2]) / screen.target[0] * screen.host[0]),
	              (LONG)((screen.viewport[1] + screen.viewport[3]) / screen.target[1] * screen.host[1]) };
	d.pixelShader = s_flake;
	d.state.blendEnable = 1;
	d.state.srcColour = gpu::BLEND_SRC_ALPHA;
	d.state.dstColour = gpu::BLEND_INV_SRC_ALPHA;
	d.state.srcAlpha = gpu::BLEND_ZERO;
	d.state.dstAlpha = gpu::BLEND_ONE;
	d.state.writeMask = 15;
	d.state.depthEnable = 1;
	d.state.depthFunc = 6;
	d.state.stencilFunc = 7;
	d.state.topology = gpu::TOPOLOGY_TRIANGLES;
	d.pixelConstants = &c;
	d.pixelConstantBytes = 16;
	if (!s_puffs.empty()) {
		static std::vector<float> quads;
		quads.clear();
		for (const Puff & p : s_puffs) {
			float age = p.age / p.life, size = Mix(p.size, p.grows, sqrtf(age)), alpha = p.alpha * (1 - age) * (1 - age) * std::min(p.age * 30, 1.0f);
			for (int k = 0; k < 4; k++) {
				float q[8] = { p.at[0], p.at[1], p.at[2], size, k & 1 ? 1.0f : -1.0f, k & 2 ? 1.0f : -1.0f, alpha, p.shade };
				quads.insert(quads.end(), q, q + 8);
			}
		}
		for (size_t n = s_indices.size() / 6; n < s_puffs.size(); n++)
			for (uint32_t k : { 0, 1, 2, 2, 1, 3 }) s_indices.push_back((uint32_t)n * 4 + k);
		struct { float toClip[4][4], colour[4], shape[4]; } pc;
		memcpy(pc.toClip, c.toClip, sizeof pc.toClip);
		memcpy(pc.colour, c.colour, 16);
		memcpy(pc.shape, c.shape, 16);
		d.vertexShader = s_puff;
		d.vertexConstants = &pc;
		d.vertexConstantBytes = sizeof pc;
		d.vertices = quads.data();
		d.stride = 32;
		d.vertexCount = (UINT)s_puffs.size() * 4;
		d.indices = s_indices.data();
		d.indexCount = (UINT)s_puffs.size() * 6;
		g_gpu->Submit(d);
	}
	d.vertexShader = s_fall;
	d.geometry = geometry;
	d.vertices = nullptr;
	d.stride = 0;
	d.vertexConstants = &c;
	d.vertexConstantBytes = sizeof c;
	static const struct { float box, size, alpha, nearest; bool low; } layers[] = {
		{ 640, 0.34f, 0.8f, 12 }, { 200, 0.13f, 0.9f, 4 }, { 60, 0.055f, 0.75f, 2 }, { 240, 0.36f, 0.9f, 8, true }, { 80, 0.12f, 0.9f, 3, true } };
	for (const auto & l : layers) {
		if (l.low != low) continue;
		c.eye[3] = l.box;
		c.drift[3] = l.size;
		c.colour[3] = l.alpha;
		c.shape[2] = l.nearest;
		for (int i = 0; i < 3; i++) {
			c.drift[i] = (float)fmod(drift[i], l.box * 8);
			c.relative[i] = (wind[i] - speed[i] * 0.5f) / 130;
		}
		c.relative[3] = 1.4f / screen.host[0] / c.shape[3];   // 0.7 of a pixel
		g_gpu->Submit(d);
	}
}

extern "C" const float * HostSnowEye(void) { return s_eye; }
