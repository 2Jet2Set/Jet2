// What can be seen from where: the regions of each stage that its own lists of visible regions leave out and that are in
// sight, with the draw distance at its farthest. Writes src/JSRF/Files/SeenRegions.inc, which JSRF/Files/StageBin.cpp adds
// to the lists (x64/edits.py).
//
//   clang++ -O3 -std=c++20 -o build/seen tools/seen.cpp && build/seen game/Media/Stage game/Media/Mission src/JSRF/Files/SeenRegions.inc [stage...]
//
// Only places a player gets to count (Reach): from where the missions start and what they place (cans, souls, tapes, tags),
// over the ground and along the rails, by steps and jumps that no collision and no death plane is in the way of, and no
// farther than NEAR_THING from a rail or a thing placed: the roofs past the stage's edge have collision too. From a camera
// about a player there the stage's models are drawn to the six sides of a cube with the number of their region in each pixel. Only what the game draws solid hides
// what is behind it; from behind as well, though the game draws no back of a wall: what shows through one is seen by a
// camera in the wall. The rest is seen and hides nothing. A region that no list of the disc has is
// never added (the Garage's white wall), nor one that no region of the camera's list shows: that is another part of the
// stage, made to be seen from within only (the green heights over Kibogaoka's roofs, a piece of Hikage in the air).
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <array>
#include <mutex>
#include <vector>
namespace fs = std::filesystem;
typedef std::vector<uint8_t> Bytes;
struct V { float x, y, z; };
static V operator-(V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V operator+(V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V operator*(V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float Length(V a) { return std::sqrt(Dot(a, a)); }
static V Cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
template <class T> static T At(const Bytes & b, size_t at) { T t; if (at + sizeof t > b.size()) { fprintf(stderr, "read past the end\n"); exit(1); } memcpy(&t, &b[at], sizeof t); return t; }
static uint32_t U(const Bytes & b, size_t at) { return At<uint32_t>(b, at); }
static Bytes Read(const fs::path & p) {
	Bytes b(fs::file_size(p)); FILE * f = fopen(p.c_str(), "rb"); if (!f || fread(b.data(), 1, b.size(), f) != b.size()) exit(1); fclose(f); return b;
}
static V Place(V v, const float * m) {
	return { v.x * m[0] + v.y * m[4] + v.z * m[8] + m[12], v.x * m[1] + v.y * m[5] + v.z * m[9] + m[13], v.x * m[2] + v.y * m[6] + v.z * m[10] + m[14] };
}

struct Triangle { V p[3]; int region; bool solid; };
struct Region { V at[6], normal[6]; std::vector<std::pair<std::vector<V>, std::vector<V>>> subs; std::set<int> list; };
static const float CELL = 100, STEP = 60, JUMP = 100, RISE = 50, NEAR_THING = 250;
static int Cell(float v) { return (int)std::floor(v / CELL); }
static long long Key(int x, int y, int z) { return ((long long)(x + 4096) << 26) | ((long long)(y + 4096) << 13) | (z + 4096); }
typedef std::unordered_map<long long, std::vector<int>> Grid;
struct Walls {
	std::vector<std::array<V, 3>> all; Grid grid;
	void Add(std::array<V, 3> t) {
		for (V v : t) if (!(std::fabs(v.x) < 30000 && std::fabs(v.y) < 30000 && std::fabs(v.z) < 30000)) return;
		V lo = t[0], hi = lo; for (V v : t) lo = { std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z) }, hi = { std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z) };
		for (int x = Cell(lo.x); x <= Cell(hi.x); x++) for (int y = Cell(lo.y); y <= Cell(hi.y); y++) for (int z = Cell(lo.z); z <= Cell(hi.z); z++) grid[Key(x, y, z)].push_back((int)all.size());
		all.push_back(t);
	}
	static bool Hit(const std::array<V, 3> & t, V a, V d) {
		V e = t[1] - t[0], g = t[2] - t[0], h = Cross(d, g); float det = Dot(e, h); if (std::fabs(det) < 1e-6f) return false;
		V o = a - t[0]; float u = Dot(o, h) / det; if (u < 0 || u > 1) return false;
		V q = Cross(o, e); float v = Dot(d, q) / det; if (v < 0 || u + v > 1) return false;
		float w = Dot(g, q) / det; return w > 0.001f && w < 0.999f;
	}
	bool Between(V a, V b) const {
		V d = b - a; int n = std::max(1, (int)(Length(d) / 20)); long long last = -1;
		for (int i = 0; i <= n; i++) {
			V p = a + d * ((float)i / n); long long k = Key(Cell(p.x), Cell(p.y), Cell(p.z)); if (k == last) continue; last = k;
			auto f = grid.find(k); if (f != grid.end()) for (int t : f->second) if (Hit(all[t], a, d)) return true;
		}
		return false;
	}
};

struct Stage { std::vector<Triangle> triangles; std::vector<Region> regions; std::vector<std::array<V, 3>> ground; Walls walls, drawn; std::vector<V> places; };
static const float FAR_PLANE = 10000.0f, NEAR_PLANE = 1.0f;
static const int SIZE = 512, POINTS = 100;

static bool Inside(const V * at, const V * normal, V p) {
	for (int i = 0; i < 6; i++) if (Dot(at[i] - p, normal[i]) < 0) return false;
	return true;
}
static int RegionAt(const Stage & s, V p) {
	for (size_t i = 0; i < s.regions.size(); i++) {
		const Region & r = s.regions[i];
		if (!Inside(r.at, r.normal, p)) continue;
		for (auto & sub : r.subs) if (Inside(sub.first.data(), sub.second.data(), p)) return (int)i;
	}
	return -1;
}

// The places a player gets to (the head of this file). walls: the stage's collision, to which the death planes are added
static std::vector<V> Reach(const Bytes & b, const std::vector<std::array<V, 3>> & ground, Walls & walls, const fs::path & missions, int stage) {
	std::vector<V> node, things; std::vector<std::vector<int>> along; std::vector<char> rail;
	auto put = [&](V p, bool r) { node.push_back(p); along.push_back({}); rail.push_back(r); return (int)node.size() - 1; };
	for (auto & t : ground) {
		int n = std::max(1, (int)std::ceil(std::max({ Length(t[1] - t[0]), Length(t[2] - t[0]), Length(t[2] - t[1]) }) / STEP));
		for (int i = 0; i < n; i++) for (int j = 0; i + j < n; j++) put(t[0] + (t[1] - t[0]) * ((i + 0.33f) / n) + (t[2] - t[0]) * ((j + 0.33f) / n), false);
	}
	size_t rails = U(b, 8), lists = rails + U(b, rails); std::set<uint32_t> paths;
	for (int i = 0; i < 1024; i++) for (uint32_t j = 0; j < U(b, lists + i * 8 + 4); j++) paths.insert(U(b, rails + U(b, lists + i * 8) + j * 4));
	for (uint32_t path : paths) {
		int last = -1; V from{};
		for (uint32_t j = 0; j < U(b, rails + path + 4); j++) {
			V to = At<V>(b, rails + U(b, rails + path) + j * 24); int n = last < 0 ? 1 : std::max(1, (int)std::ceil(Length(to - from) / STEP));
			for (int k = 1; k <= n; k++) { int at = put(last < 0 ? to : from + (to - from) * ((float)k / n), true); if (last >= 0) along[at].push_back(last), along[last].push_back(at); last = at; }
			from = to;
		}
	}
	for (auto & e : fs::directory_iterator(missions)) {
		std::string name = e.path().filename().string(); if (name.size() != 12 || name.substr(8) != ".bin" || name[4] == '2' || name[4] == '3') continue;   // 2x, 3x: versus
		Bytes m = Read(e.path()); if ((int)((U(m, 0) >> 16) * 10 + (U(m, 0) & 0xFFFF)) != stage) continue;
		for (uint32_t i = 0; i < U(m, 0x40); i++) things.push_back(At<V>(m, U(m, 0x3C) + i * 44 + 8));
		for (uint32_t i = 0; i < U(m, 0x88); i++) { size_t o = U(m, 0x84) + i * 8; for (uint32_t j = 0; j < U(m, o + 4); j++) things.push_back(At<V>(m, U(m, o) + j * 16)); }
		for (uint32_t i = 0; i < U(m, 0xB0); i++) things.push_back(At<V>(m, U(m, 0xAC) + i * 48));
		for (uint32_t i = 0; i < U(m, 0x110); i++) things.push_back(At<V>(m, U(m, 0x10C) + i * 16));
		for (uint32_t i = 0; i < U(m, 0xF8); i++) { size_t o = U(m, 0xF4) + i * 48; for (uint32_t j = 0; j < U(m, o + 8); j++) { V p[4]; for (int k = 0; k < 4; k++) p[k] = At<V>(m, U(m, o + 4) + j * 48 + k * 12); walls.Add({ p[0], p[1], p[2] }); walls.Add({ p[0], p[2], p[3] }); } }
	}
	Grid grid; for (size_t i = 0; i < node.size(); i++) grid[Key(Cell(node[i].x), Cell(node[i].y), Cell(node[i].z))].push_back((int)i);
	std::vector<char> on(node.size()); std::vector<int> queue;
	for (V t : things) { int best = -1; float least = 80; for (size_t i = 0; i < node.size(); i++) { float d = Length(node[i] - t); if (d < least) least = d, best = (int)i; } if (best >= 0 && !on[best]) on[best] = 1, queue.push_back(best); }
	for (size_t at = 0; at < queue.size(); at++) {
		V a = node[queue[at]], s = a + V{ 0, 12, 0 }; auto go = [&](int j) { on[j] = 1; queue.push_back(j); };
		for (int j : along[queue[at]]) if (!on[j]) go(j);
		for (int x = Cell(a.x - JUMP); x <= Cell(a.x + JUMP); x++) for (int z = Cell(a.z - JUMP); z <= Cell(a.z + JUMP); z++) for (int y = Cell(a.y + RISE); y >= Cell(a.y) - 25; y--) {
			auto f = grid.find(Key(x, y, z)); if (f == grid.end()) continue;
			for (int j : f->second) {
				V t = node[j]; float up = t.y - a.y; if (on[j] || up > RISE || std::hypot(t.x - a.x, t.z - a.z) > JUMP) continue;
				V e = t + V{ 0, 12, 0 }; bool clear = !walls.Between(s, e);
				if (!clear) { float top = std::min(std::max(a.y, t.y) + 12 + RISE / 2, a.y + RISE + 12); V s1{ a.x, top, a.z }, e1{ t.x, top, t.z }; clear = top >= e.y && !walls.Between(s, s1) && !walls.Between(s1, e1) && !walls.Between(e1, e); }
				if (clear) go(j);
			}
		}
	}
	for (size_t i = 0; i < node.size(); i++) if (rail[i]) things.push_back(node[i]);
	std::vector<V> reached;
	for (int i : queue) for (V t : things) if (Length(t - node[i]) < NEAR_THING) { reached.push_back(node[i]); break; }
	printf("stage %d: %zu places, %zu reached, %zu of them near a thing\n", stage, node.size(), queue.size(), reached.size());
	return reached;
}

struct Mesh { std::vector<V> v; std::vector<uint32_t> i; int kind; };
static Stage Load(const fs::path & bin, const fs::path & missions) {
	Stage s;
	Bytes b = Read(bin);
	std::string stem = bin.filename().string(); stem = stem.substr(0, 6); for (char & c : stem) c = tolower(c);
	std::map<int, Mesh> models;
	for (auto & e : fs::directory_iterator(bin.parent_path())) {
		std::string name = e.path().filename().string(); for (char & c : name) c = tolower(c);
		if (name.size() != 12 || name.substr(0, 6) != stem || !isdigit(name[6]) || name.substr(8) != ".dat") continue;
		Bytes d = Read(e.path());
		for (size_t o = 0; U(d, o);) {
			int kind = U(d, o), model = U(d, o + 4); uint32_t extra = U(d, o + 8), textures = U(d, o + 16); size_t node = o + (textures + 9) * 4;
			if (!models.count(model) && U(d, node)) {
				size_t h = node + U(d, node); Mesh m; m.kind = kind;
				uint32_t at = U(d, h), count = U(d, h + 4), stride = U(d, h + 12), index = U(d, h + 16), indices = U(d, h + 20), strip = U(d, h + 24);
				for (uint32_t i = 0; i < count; i++) m.v.push_back(At<V>(d, node + at + i * stride));
				auto I = [&](uint32_t i) { return (uint32_t)At<uint16_t>(d, node + index + i * 2); };
				if (strip == 0) for (uint32_t i = 0; i + 2 < indices; i += 3) for (int k = 0; k < 3; k++) m.i.push_back(I(i + k));
				else for (uint32_t i = 0; i + 2 < indices; i++) { uint32_t x = I(i), y = I(i + 1), z = I(i + 2); if (x == y || y == z || x == z) continue; if (i & 1) std::swap(x, y); m.i.insert(m.i.end(), { x, y, z }); }
				for (uint32_t i : m.i) if (i >= count) { fprintf(stderr, "%s: index past the vertices\n", name.c_str()); exit(1); }
				models[model] = m;
			}
			o += extra + textures * 4 + 0x14;
		}
	}
	size_t vis = U(b, 0x10), groups = vis + U(b, vis), regions = vis + U(b, vis + 4); uint32_t count = U(b, vis + 8);
	for (uint32_t i = 0; i < count; i++) {
		size_t r = regions + i * 0x154; Region region;
		for (int k = 0; k < 6; k++) region.at[k] = At<V>(b, r + k * 12), region.normal[k] = At<V>(b, r + 72 + k * 12);
		for (uint32_t j = 0, at = U(b, r + 0x90); j < U(b, r + 0x94); j++) {
			std::vector<V> p, n;
			for (int k = 0; k < 6; k++) p.push_back(At<V>(b, vis + at + j * 0x90 + k * 12)), n.push_back(At<V>(b, vis + at + j * 0x90 + 72 + k * 12));
			region.subs.push_back({ p, n });
		}
		for (uint32_t j = 0, at = U(b, r + 0x98); j < U(b, r + 0x9C); j++) region.list.insert(U(b, vis + at + j * 4));
		s.regions.push_back(region);
		size_t objects = vis + U(b, groups + i * 8);
		for (uint32_t j = 0; j < U(b, groups + i * 8 + 4); j++) {
			size_t o = objects + j * 0x50; float m[16]; memcpy(m, &b[o], 64); int type = U(b, o + 0x44); auto found = models.find(U(b, o + 0x40));
			if (found == models.end()) continue;
			const Mesh & mesh = found->second;
			for (size_t t = 0; t < mesh.i.size(); t += 3) {
				Triangle tri; tri.region = i; tri.solid = (type == 0 || type == 3) && mesh.kind == 1;
				for (int k = 0; k < 3; k++) { V v = mesh.v[mesh.i[t + k]]; tri.p[k] = type == 0 ? v : Place(v, m); }
				s.triangles.push_back(tri);
			}
		}
	}
	size_t c = U(b, 0), sets = c + U(b, c);
	for (uint32_t i = 0; i < U(b, c + 4); i++) for (uint32_t j = 0; U(b, sets + i * 0x20 + 0x18) && j < U(b, sets + i * 0x20 + 0x1C); j++) {
		size_t g = c + U(b, sets + i * 0x20 + 0x18) + j * 0x70; float m[16]; memcpy(m, &b[g + 0x18], 64);
		uint32_t v = U(b, g + 0x58), vs = U(b, g + 0x5C), f = U(b, g + 0x60), fs_ = U(b, g + 0x64);
		for (uint32_t k = 0; k < fs_; k++) {
			uint32_t w = U(b, c + f + k * 8), x[3] = { w & 1023, w >> 10 & 1023, w >> 20 & 1023 }; if (x[0] >= vs || x[1] >= vs || x[2] >= vs) continue;
			std::array<V, 3> t; for (int n = 0; n < 3; n++) t[n] = Place(At<V>(b, c + v + x[n] * 16), m);
			V n = Cross(t[1] - t[0], t[2] - t[0]); float l = std::sqrt(Dot(n, n)); if (l > 0) s.walls.Add(t); if (l > 0 && n.y / l > 0.5f) s.ground.push_back(t);
		}
	}
	s.places = Reach(b, s.ground, s.walls, missions, atoi(bin.filename().string().substr(3, 2).c_str()));
	for (auto & t : s.triangles) if (t.solid) s.drawn.Add({ t.p[0], t.p[1], t.p[2] });
	// collision with no floor drawn on it is past the stage's edge
	Walls floors; for (auto & t : s.triangles) { V n = Cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); if (n.y > 0.3f * Length(n)) floors.Add({ t.p[0], t.p[1], t.p[2] }); }
	size_t before = s.places.size();
	s.places.erase(std::remove_if(s.places.begin(), s.places.end(), [&](V p) { return !floors.Between(p + V{ 0, 12, 0 }, p - V{ 0, 25, 0 }); }), s.places.end());
	printf("%zu of %zu places have a floor drawn\n", s.places.size(), before);
	if (getenv("SEEN_PLACES")) for (V p : s.places) printf("F %.0f %.0f %.0f\n", p.x, p.y, p.z);
	return s;
}

// One side of the cube. id: the region seen; back: whether the nearest solid face is turned away (the point is in a wall)
static const int TILE = 16, TILES = SIZE / TILE;
struct Side { std::vector<float> depth, anyDepth, far_; std::vector<uint8_t> back; };
static void Draw(const Stage & s, V eye, int side, Side & d, std::vector<int> & seen, int & backs, int & solids) {
	static const V ahead[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
	V w = ahead[side], up = side == 2 || side == 3 ? V{ 0, 0, 1 } : V{ 0, 1, 0 }, u = Cross(up, w);
	d.depth.assign(SIZE * SIZE, 0); d.anyDepth.assign(SIZE * SIZE, 0); d.back.assign(SIZE * SIZE, 0);   // 1 / depth: 0 is far
	for (int pass = 0; pass < 2; pass++) {
	if (pass == 1) {
		d.far_.assign(TILES * TILES, 1e9f);
		for (int j = 0; j < SIZE; j++) for (int i = 0; i < SIZE; i++) { float & f = d.far_[j / TILE * TILES + i / TILE]; f = std::min(f, d.depth[j * SIZE + i]); }
	}
	for (const Triangle & t : s.triangles) {
		if (pass == 0 && !t.solid) continue;
		if (pass == 1 && seen[t.region]) continue;
		V face = Cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); bool front = Dot(face, eye - t.p[0]) > 0;
		if (pass == 1 && !front && t.solid) continue;
		V p[4]; int n = 0; V q[3]; for (int k = 0; k < 3; k++) { V v = t.p[k] - eye; q[k] = { Dot(v, u), Dot(v, up), Dot(v, w) }; }
		if (q[0].z > FAR_PLANE && q[1].z > FAR_PLANE && q[2].z > FAR_PLANE) continue;
		if (q[0].z < NEAR_PLANE && q[1].z < NEAR_PLANE && q[2].z < NEAR_PLANE) continue;
		if ((q[0].x > q[0].z && q[1].x > q[1].z && q[2].x > q[2].z) || (-q[0].x > q[0].z && -q[1].x > q[1].z && -q[2].x > q[2].z)) continue;
		if ((q[0].y > q[0].z && q[1].y > q[1].z && q[2].y > q[2].z) || (-q[0].y > q[0].z && -q[1].y > q[1].z && -q[2].y > q[2].z)) continue;
		for (int k = 0; k < 3; k++) {
			V a = q[k], b = q[(k + 1) % 3]; if (a.z >= NEAR_PLANE) p[n++] = a;
			if ((a.z >= NEAR_PLANE) != (b.z >= NEAR_PLANE)) p[n++] = a + (b - a) * ((NEAR_PLANE - a.z) / (b.z - a.z));
		}
		for (int f = 2; f < n; f++) {
			V c[3] = { p[0], p[f - 1], p[f] }; float x[3], y[3], z[3];
			for (int k = 0; k < 3; k++) z[k] = 1 / c[k].z, x[k] = (c[k].x * z[k] + 1) * SIZE / 2, y[k] = (c[k].y * z[k] + 1) * SIZE / 2;
			float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]); if (std::fabs(area) < 1e-6f) continue;
			int x0 = std::max(0, (int)std::ceil(std::min({ x[0], x[1], x[2] }) - 0.5f)), x1 = std::min(SIZE - 1, (int)std::floor(std::max({ x[0], x[1], x[2] }) - 0.5f));
			int y0 = std::max(0, (int)std::ceil(std::min({ y[0], y[1], y[2] }) - 0.5f)), y1 = std::min(SIZE - 1, (int)std::floor(std::max({ y[0], y[1], y[2] }) - 0.5f));
			if (pass == 1 && x0 <= x1 && y0 <= y1) {
				float nearest = std::max({ z[0], z[1], z[2] }); bool hidden = true;
				for (int j = y0 / TILE; hidden && j <= y1 / TILE; j++) for (int i = x0 / TILE; i <= x1 / TILE; i++) if (nearest >= d.far_[j * TILES + i] * 0.9999f) { hidden = false; break; }
				if (hidden) continue;
			}
			for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
				float px = i + 0.5f, py = j + 0.5f;
				float a = ((x[1] - px) * (y[2] - py) - (x[2] - px) * (y[1] - py)) / area, b = ((x[2] - px) * (y[0] - py) - (x[0] - px) * (y[2] - py)) / area, g = 1 - a - b;
				if (a < 0 || b < 0 || g < 0) continue;
				float depth = a * z[0] + b * z[1] + g * z[2]; if (depth < 1 / FAR_PLANE) continue;
				int at = j * SIZE + i;
				if (pass == 0) {
					if (depth > d.anyDepth[at]) d.anyDepth[at] = depth, d.back[at] = front ? 1 : 2;
					if (depth > d.depth[at]) d.depth[at] = depth;   // from behind as well: what shows through the back of a wall is seen by a camera in it
				} else if (depth >= d.depth[at] * 0.9999f) { seen[t.region]++; goto next; }
			}
			next:;
		}
	}
	}
	for (uint8_t b : d.back) backs += b == 2, solids += b != 0;
}

// Seen, and left out after a look at it in the game: the stage, the region the camera is in, the region
static const int LEFT_OUT[][3] = {
	{ 33, 20, 25 },   // Highway Zero: the unlit side of the next building, a black wall over a roof
};

int main(int argc, char ** argv) {
	if (argc < 4) return 1;
	std::vector<fs::path> bins;
	for (auto & e : fs::directory_iterator(argv[1])) { std::string n = e.path().filename().string(); if (n.size() == 10 && n.substr(5) == "_.bin" && (argc < 5 || std::find(argv + 4, argv + argc, n.substr(3, 2)) != argv + argc)) bins.push_back(e.path()); }
	std::sort(bins.begin(), bins.end(), [](auto & a, auto & b) { return a.filename().string().substr(3) < b.filename().string().substr(3); });
	FILE * out = fopen(argv[3], "w"); if (!out) return 1;
	fprintf(out, "// Made by tools/seen.cpp: regions in sight that the disc's lists leave out. The stage (its regions and the lengths of\n// their lists together), the region the camera is in, the region seen\n");
	for (auto & bin : bins) {
		Stage s = Load(bin, argv[2]); int total = 0; std::set<int> listed; for (auto & r : s.regions) total += (int)r.list.size(), listed.insert(r.list.begin(), r.list.end());
		std::vector<V> points; std::vector<int> where, have(s.regions.size()); std::mt19937 random(1); std::uniform_real_distribution<float> f(0, 1);
		if (s.places.empty()) continue;
		for (int tries = 0; tries < 400000; tries++) {
			V foot = s.places[random() % s.places.size()] + V{ 0, 8, 0 }, p = foot + V{ 60 * (2 * f(random) - 1), 100 * f(random), 60 * (2 * f(random) - 1) };
			int r = RegionAt(s, p); if (r < 0 || have[r] >= POINTS * 2 || s.walls.Between(foot, p + (p - foot) * 0.15f) || s.drawn.Between(foot, p + (p - foot) * 0.15f)) continue;
			have[r]++; points.push_back(p); where.push_back(r);
		}
		std::vector<std::map<int, int>> found(s.regions.size()); std::vector<int> used(s.regions.size()); std::atomic<size_t> next{ 0 }; std::mutex lock; std::vector<std::thread> threads;
		for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency() - 2); k++) threads.emplace_back([&] {
			Side side;
			for (size_t i; (i = next++) < points.size();) {
				{ std::lock_guard<std::mutex> g(lock); if (used[where[i]] >= POINTS) continue; }
				std::vector<int> seen(s.regions.size()); int backs = 0, solids = 0;
				for (int n = 0; n < 6; n++) Draw(s, points[i], n, side, seen, backs, solids);
				if (!solids || backs > solids * 0.2) continue;   // in a wall or under the ground: there over half is back faces
				std::lock_guard<std::mutex> g(lock); used[where[i]]++;
				for (size_t r = 0; r < seen.size(); r++) if (seen[r]) found[where[i]][(int)r]++;
			}
		});
		for (auto & t : threads) t.join();
		if (getenv("SEEN_POINTS")) for (size_t r = 0; r < s.regions.size(); r++) if (!s.regions[r].list.empty()) {
			V lo = s.regions[r].subs.empty() ? V{} : s.regions[r].subs[0].first[0], hi = lo;
			for (auto & sub : s.regions[r].subs) for (V v : sub.first) lo = { std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z) }, hi = { std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z) };
			printf("  region %zu: %d tried, %d used, %zu subs, %.0f %.0f %.0f to %.0f %.0f %.0f\n", r, have[r], used[r], s.regions[r].subs.size(), lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
		}
		int added = 0, had = 0, unseen = 0, empty = 0; std::string name = bin.filename().string().substr(3, 2);
		fprintf(out, "// Stg%s\n", name.c_str());
		for (size_t r = 0; r < s.regions.size(); r++) {
			if (s.regions[r].list.empty()) continue;
			if (!used[r]) empty++;
			std::string line;
			if (getenv("SEEN_PAIRS")) for (auto & [seen, times] : found[r]) printf("P %zu %d %d %d %d\n", r, seen, times, used[r], (int)s.regions[r].list.count(seen));
			auto near = [&](int seen) { for (int l : s.regions[r].list) if (s.regions[l].list.count(seen)) return true; return false; };
			for (auto & [seen, times] : found[r]) if (!s.regions[r].list.count(seen) && listed.count(seen) && near(seen) && std::none_of(std::begin(LEFT_OUT), std::end(LEFT_OUT), [&](auto & l) { return l[0] == atoi(name.c_str()) && l[1] == (int)r && l[2] == seen; })) { added++; char text[64]; snprintf(text, sizeof text, "{%zu,%d,%zu,%d},", s.regions.size(), total, r, seen); line += text; }
			for (int l : s.regions[r].list) had++, unseen += used[r] && !found[r].count(l);
			if (!line.empty()) fprintf(out, "%s\n", line.c_str());
		}
		int usedAll = 0; for (int x : used) usedAll += x;
		printf("%s: %zu triangles, %zu regions, %d points (%d regions with none); lists %d, added %d, of every pair %zu; listed but not seen %d\n", name.c_str(), s.triangles.size(), s.regions.size(), usedAll, empty, had, added, (size_t)std::count_if(s.regions.begin(), s.regions.end(), [](auto & r) { return !r.list.empty(); }) * listed.size(), unseen); fflush(stdout);
	}
	fclose(out);
}
