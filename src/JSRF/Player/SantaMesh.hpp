// Roboy's Santa outfit, made of grids and tubes in his model's space, where he faces -z
#pragma once
#include <math.h>
#include <vector>

struct SantaPoint { float x, y, z; };
static inline SantaPoint operator+(SantaPoint a, SantaPoint b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline SantaPoint operator-(SantaPoint a, SantaPoint b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline SantaPoint operator*(SantaPoint a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static inline SantaPoint Cross(SantaPoint a, SantaPoint b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline SantaPoint Unit(SantaPoint a) { return a * (1 / sqrtf(a.x * a.x + a.y * a.y + a.z * a.z + 1e-12f)); }

struct SantaVertex { SantaPoint at; float weight; unsigned bones; SantaPoint normal; float u, v; };   // layout 0x1118
struct SantaBone { unsigned a, b; float weight; };   // weight is a's, b has the rest
struct SantaRing { SantaPoint at; float a, b, lean = 0; };   // lean is its slope from front to back
enum SantaColour { SANTA_RED, SANTA_WHITE, SANTA_BLACK, SANTA_GOLD };

struct SantaMesh {
	std::vector<SantaVertex> vertices;
	std::vector<unsigned short> indices;

	template<class Bone> void Grid(const std::vector<SantaPoint> & p, int columns, bool wrapRows, bool wrapColumns, SantaColour colour, Bone bone) {
		int rows = (int)p.size() / columns, first = (int)vertices.size();
		for (const SantaPoint & at : p) {
			SantaBone b = bone(at);
			vertices.push_back({ at, b.weight, b.a | b.b << 8, {}, (colour * 4 + 2) / 16.0f, 0.5f });
		}
		for (int r = 0; r < rows - !wrapRows; r++)
			for (int c = 0; c < columns - !wrapColumns; c++) {
				int r1 = (r + 1) % rows * columns, c1 = (c + 1) % columns, r0 = r * columns;
				int q[4] = { r0 + c, r0 + c1, r1 + c, r1 + c1 };
				SantaPoint n = Cross(p[q[3]] - p[q[0]], p[q[2]] - p[q[1]]);
				for (int i : q) vertices[first + i].normal = vertices[first + i].normal + n;
				for (int i : { 0, 1, 2, 2, 1, 3 }) indices.push_back((unsigned short)(first + q[i]));
			}
		for (size_t i = first; i < vertices.size(); i++) vertices[i].normal = Unit(vertices[i].normal);
	}

	// Rings along a path. b is the radius along side, a the one across it. power 2 is an ellipse, more is squarer.
	template<class Bone> void Tube(const std::vector<SantaRing> & path, bool loop, SantaPoint side, SantaColour colour, Bone bone, int sides = 12, float power = 2) {
		std::vector<SantaPoint> p;
		int n = (int)path.size();
		for (int i = 0; i < n; i++) {
			SantaPoint along = path[loop ? (i + 1) % n : i + 1 < n ? i + 1 : i].at - path[loop ? (i + n - 1) % n : i ? i - 1 : 0].at;
			SantaPoint across = Unit(Cross(along, side)), up = Unit(Cross(across, along));
			for (int s = 0; s < sides; s++) {
				float t = s * -6.2831853f / sides, c = cosf(t), d = sinf(t);
				float k = powf(powf(fabsf(c), power) + powf(fabsf(d), power), -1 / power);
				SantaPoint out = across * (path[i].a * c * k) + up * (path[i].b * d * k);
				p.push_back(path[i].at + out + SantaPoint{ 0, out.z * path[i].lean, 0 });
			}
		}
		Grid(p, sides, loop, true, colour, bone);
	}

	template<class Bone> void Ball(SantaPoint at, float r, SantaColour colour, Bone bone) {
		std::vector<SantaRing> path;
		for (int i = 0; i <= 8; i++) {
			float t = i * 3.1415927f / 8;
			path.push_back({ at + SantaPoint{ 0, -cosf(t) * r, 0 }, sinf(t) * r, sinf(t) * r });
		}
		Tube(path, false, { 0, 0, 1 }, colour, bone);
	}

	// A level ring of fur or leather around (x, z)
	template<class Bone> void Band(SantaPoint at, float a, float b, float thick, float high, SantaColour colour, Bone bone, float power = 2.4f) {
		std::vector<SantaRing> path;
		for (int i = 0; i < 24; i++) {
			float t = i * 6.2831853f / 24, c = cosf(t), d = sinf(t), k = powf(powf(fabsf(c), power) + powf(fabsf(d), power), -1 / power);
			path.push_back({ at + SantaPoint{ a * c * k, 0, b * d * k }, thick, high });
		}
		Tube(path, true, { 0, 1, 0 }, colour, bone, 8);
	}

	void Make();
};

// How far the coat reaches from his middle, each 22.5 degrees from the front to the back
static const struct { float y, reach[9]; } SANTA_COAT[] = {
	{ 17.10f, { 1.18f, 1.17f, 1.19f, 1.14f, 1.12f, 1.16f, 1.12f, 1.12f, 1.11f } },
	{ 16.80f, { 1.32f, 1.34f, 1.44f, 1.52f, 1.56f, 1.48f, 1.38f, 1.32f, 1.28f } },
	{ 16.30f, { 1.72f, 1.74f, 1.92f, 2.04f, 2.12f, 1.92f, 1.76f, 1.66f, 1.60f } },
	{ 15.90f, { 1.76f, 1.84f, 2.10f, 2.32f, 2.42f, 2.16f, 2.10f, 2.02f, 1.92f } },
	{ 15.50f, { 1.84f, 1.94f, 2.30f, 2.50f, 2.50f, 2.28f, 2.22f, 2.12f, 2.00f } },
	{ 15.10f, { 1.88f, 1.99f, 2.40f, 2.58f, 2.54f, 2.34f, 2.22f, 2.10f, 1.96f } },
	{ 14.70f, { 1.94f, 2.05f, 2.38f, 2.56f, 2.52f, 2.32f, 2.16f, 2.04f, 1.96f } },
	{ 14.30f, { 1.96f, 2.05f, 2.34f, 2.50f, 2.46f, 2.28f, 2.14f, 2.02f, 1.94f } },
	{ 13.90f, { 2.00f, 2.06f, 2.18f, 2.30f, 2.34f, 2.22f, 2.10f, 1.98f, 1.90f } },
	{ 13.40f, { 2.04f, 2.08f, 2.16f, 2.24f, 2.28f, 2.18f, 2.06f, 1.94f, 1.86f } },
	{ 12.95f, { 2.02f, 2.06f, 2.12f, 2.20f, 2.24f, 2.14f, 2.02f, 1.90f, 1.82f } },
	{ 12.60f, { 1.84f, 1.88f, 1.94f, 2.00f, 2.04f, 1.96f, 1.84f, 1.72f, 1.64f } },
	{ 12.20f, { 1.66f, 1.70f, 1.76f, 1.80f, 1.82f, 1.76f, 1.64f, 1.54f, 1.46f } },
	{ 11.70f, { 1.76f, 1.80f, 1.88f, 1.94f, 1.96f, 1.90f, 1.76f, 1.66f, 1.58f } },
	{ 10.80f, { 1.92f, 1.98f, 2.12f, 2.24f, 2.28f, 2.20f, 2.02f, 1.86f, 1.78f } },
	{  9.90f, { 2.06f, 2.14f, 2.30f, 2.44f, 2.50f, 2.42f, 2.20f, 2.02f, 1.94f } },
	{  9.20f, { 2.16f, 2.24f, 2.42f, 2.58f, 2.64f, 2.56f, 2.32f, 2.14f, 2.04f } },
};

inline void SantaMesh::Make() {
	const SantaPoint UP = { 0, 1, 0 }, BACK = { 0, 0, 1 };
	auto on = [](unsigned bone) { return [bone](SantaPoint) { return SantaBone{ bone, 0, 1 }; }; };
	auto chest = on(9);
	// Bones of the coat below the chest: spine, hips, then half each leg
	auto coat = [](SantaPoint p) -> SantaBone {
		if (p.y > 13.2f) return { 9, 0, 1 };
		if (p.y > 12.8f) return { 9, 8, 0.6f };
		if (p.y > 11.95f) return { 8, 0, 1 };
		if (p.y > 11.2f) return { 1, 8, 0.6f };
		// the front swings with his legs
		float front = fminf(1, fmaxf(0, 0.6f - p.z)) * fminf(1, (11.2f - p.y) * 0.8f), leg = fminf(0.8f, fabsf(p.x) * 0.7f) * front;
		return { 1, p.x < 0 ? 2u : 5u, 1 - fmaxf(leg, p.y > 10 ? 0 : 0.15f) };
	};

	// Hat: over the cap and its visor, with the tip over his left ear
	Tube({ { { 0.02f, 17.95f, 0.36f }, 0.90f, 1.42f }, { { 0.02f, 18.35f, 0.36f }, 0.98f, 1.44f }, { { 0.08f, 18.80f, 0.32f }, 0.90f, 1.16f },
	       { { 0.28f, 19.18f, 0.22f }, 0.70f, 0.84f }, { { 0.66f, 19.44f, 0.12f }, 0.47f, 0.54f }, { { 1.10f, 19.40f, 0.02f }, 0.32f, 0.34f },
	       { { 1.42f, 19.08f, -0.06f }, 0.21f, 0.22f }, { { 1.56f, 18.68f, -0.10f }, 0.12f, 0.12f } }, false, BACK, SANTA_RED, chest, 16, 2.4f);
	Band({ 0.02f, 18.04f, 0.32f }, 0.94f, 1.42f, 0.2f, 0.22f, SANTA_WHITE, chest);
	Ball({ 1.58f, 18.44f, -0.12f }, 0.32f, SANTA_WHITE, chest);

	// Beard: from ear to ear under the eyes, over the chest, and back in under itself
	{
		const int COLUMNS = 17;
		std::vector<SantaPoint> p;
		for (int r = 0; r < 7; r++)
			for (int c = 0; c < COLUMNS; c++) {
				static const float DOWN[] = { 0, 0.12f, 0.4f, 0.75f, 1, 0.92f, 0.5f }, OUT[] = { 0, 0.16f, 0.34f, 0.36f, 0.24f, 0.04f, -0.1f };
				float s = c / 8.0f - 1, w = 1 - s * s, turn = s * 1.35f, lock = c % 2 ? -0.13f : 0.0f;
				float top = 17.18f + 0.42f * s * s, end = 16.95f - 0.74f * w * w + lock * w, y = top + (end - top) * DOWN[r];
				float reach = 1.02f + fmaxf(0, 17.0f - y) * 0.85f + OUT[r] * (0.35f + 0.65f * w);
				p.push_back({ sinf(turn) * reach * 0.94f, y, -cosf(turn) * reach });
			}
		Grid(p, COLUMNS, false, false, SANTA_WHITE, chest);
	}
	for (float x : { -1.0f, 1.0f })   // moustache
		Tube({ { { 0, 17.02f, -1.40f }, 0.02f, 0.02f }, { { x * 0.12f, 17.05f, -1.44f }, 0.15f, 0.15f }, { { x * 0.38f, 16.98f, -1.40f }, 0.17f, 0.17f },
		       { { x * 0.66f, 16.97f, -1.24f }, 0.11f, 0.11f }, { { x * 0.88f, 17.10f, -1.06f }, 0.01f, 0.01f } }, false, UP, SANTA_WHITE, chest, 8);

	// Coat: open around the window in his chest
	{
		const int COLUMNS = 33;
		std::vector<SantaPoint> p;
		for (auto & row : SANTA_COAT) {
			float h = (row.y - 15.42f) / 0.94f, open = h * h < 1 ? 0.76f * sqrtf(1 - h * h) : 0;
			for (int c = 0; c < COLUMNS; c++) {
				float turn = open + (6.2831853f - 2 * open) * c / (COLUMNS - 1), at = fabsf(turn - 3.1415927f), k = (3.1415927f - at) / 0.39269908f;
				int i = k >= 8 ? 7 : (int)k;
				float reach = row.reach[i] + (row.reach[i + 1] - row.reach[i]) * (k - i);
				p.push_back({ sinf(turn) * reach, row.y, -cosf(turn) * reach });
			}
		}
		Grid(p, COLUMNS, false, false, SANTA_RED, coat);
		std::vector<SantaRing> window;
		for (int i = 0; i < 24; i++) {
			float t = i * 6.2831853f / 24, y = sinf(t) * 0.98f;
			window.push_back({ { cosf(t) * 1.46f + 0.04f, 15.42f + y, -1.72f + 0.12f * y + 0.1f * cosf(t) * cosf(t) }, 0.17f, 0.17f });
		}
		Tube(window, true, BACK, SANTA_WHITE, chest, 8);
	}
	Tube({ { { 0.03f, 14.50f, -1.98f }, 0.19f, 0.1f }, { { 0.03f, 14.0f, -2.02f }, 0.19f, 0.1f }, { { 0.03f, 13.4f, -2.06f }, 0.19f, 0.1f }, { { 0.03f, 12.95f, -2.04f }, 0.19f, 0.1f },
	       { { 0.03f, 12.6f, -1.86f }, 0.19f, 0.1f }, { { 0.03f, 12.2f, -1.68f }, 0.19f, 0.1f }, { { 0.03f, 11.7f, -1.78f }, 0.19f, 0.1f },
	       { { 0.03f, 10.8f, -1.94f }, 0.19f, 0.1f }, { { 0.03f, 9.9f, -2.08f }, 0.19f, 0.1f }, { { 0.03f, 9.2f, -2.18f }, 0.19f, 0.1f } }, false, BACK, SANTA_WHITE, coat, 8);
	Band({ 0, 9.2f, -0.06f }, 2.62f, 2.12f, 0.24f, 0.3f, SANTA_WHITE, coat, 2.2f);
	Band({ 0, 12.2f, -0.1f }, 1.80f, 1.58f, 0.12f, 0.34f, SANTA_BLACK, coat, 2.2f);
	Tube({ { { 0.03f, 12.2f, -1.72f }, 0.46f, 0.48f }, { { 0.03f, 12.2f, -1.88f }, 0.46f, 0.48f }, { { 0.03f, 12.2f, -1.91f }, 0.42f, 0.44f },
	       { { 0.03f, 12.2f, -1.91f }, 0.28f, 0.29f }, { { 0.03f, 12.2f, -1.86f }, 0.26f, 0.27f } }, false, UP, SANTA_GOLD, coat, 16, 8);
	Tube({ { { 0.03f, 12.2f, -1.80f }, 0.26f, 0.27f }, { { 0.03f, 12.2f, -1.92f }, 0.26f, 0.27f }, { { 0.03f, 12.2f, -1.92f }, 0.01f, 0.01f } }, false, UP, SANTA_BLACK, coat, 16, 8);
	Tube({ { { 0, 10.6f, -0.05f }, 0.8f, 1.27f }, { { 0, 9.4f, -0.05f }, 0.8f, 1.27f }, { { 0, 8.95f, -0.05f }, 0.3f, 1.1f }, { { 0, 8.9f, -0.05f }, 0.01f, 0.01f } }, false, BACK, SANTA_RED, on(1), 16, 5);
	// The rings at the elbows and knees are where his own are, so the cloth bends as he does
	for (float x : { -1.0f, 1.0f }) {
		unsigned arm = x < 0 ? 13 : 17, leg = x < 0 ? 2 : 5;
		auto shoulder = [arm](SantaPoint p) { return SantaBone{ fabsf(p.x) < 2.3f ? 9 : arm - 1, 0, 1 }; };
		auto sleeve = [arm](SantaPoint p) { return SantaBone{ p.y > 11.98f - 0.24f * p.z ? arm : arm + 1, 0, 1 }; };
		auto trousers = [leg](SantaPoint p) -> SantaBone {
			if (p.y > 7) return p.z > 0.6f ? SantaBone{ 1, leg, 0.5f } : SantaBone{ leg, 0, 1 };
			return p.y > 5.7f && p.z < -0.6f ? SantaBone{ leg, leg + 1, 0.65f } : SantaBone{ leg + 1, 0, 1 };
		};
		// a sloping shoulder, then a sleeve as wide as its round top
		Tube({ { { x * 1.5f, 15.2f, -0.15f }, 1.25f, 1.2f }, { { x * 2.0f, 15.1f, -0.15f }, 1.2f, 1.12f }, { { x * 2.5f, 15.0f, -0.15f }, 1.0f, 0.98f },
		       { { x * 2.95f, 14.9f, -0.15f }, 0.7f, 0.74f }, { { x * 3.22f, 14.82f, -0.15f }, 0.35f, 0.4f }, { { x * 3.28f, 14.8f, -0.15f }, 0.01f, 0.01f } }, false, UP, SANTA_RED, shoulder, 16);
		Tube({ { { x * 2.46f, 15.88f, -0.1f }, 0.01f, 0.01f }, { { x * 2.46f, 15.8f, -0.1f }, 0.36f, 0.36f }, { { x * 2.46f, 15.5f, -0.1f }, 0.68f, 0.68f }, { { x * 2.47f, 15.0f, -0.08f }, 0.84f, 0.84f },
		       { { x * 2.5f, 14.0f, -0.05f }, 0.84f, 0.84f }, { { x * 2.5f, 13.3f, -0.03f }, 0.84f, 0.84f }, { { x * 2.5f, 12.55f, 0 }, 0.84f, 0.84f, -0.6f },
		       { { x * 2.5f, 11.43f, 0 }, 0.86f, 0.86f, 0.3f }, { { x * 2.54f, 10.4f, -0.12f }, 1.0f, 1.0f }, { { x * 2.55f, 9.7f, -0.18f }, 1.06f, 1.06f }, { { x * 2.55f, 9.2f, -0.2f }, 0.9f, 0.9f } }, false, BACK, SANTA_RED, sleeve, 16, 2.2f);
		Band({ x * 2.55f, 9.1f, -0.2f }, 0.86f, 0.86f, 0.24f, 0.3f, SANTA_WHITE, on(arm + 1), 2);
		Tube({ { { x * 0.86f, 10.6f, -0.06f }, 0.98f, 1.22f }, { { x * 0.9f, 8.65f, 0.04f }, 1.14f, 1.32f, 0.54f },
		       { { x * 1.06f, 5.85f, 0.1f }, 1.38f, 1.5f }, { { x * 1.06f, 5.2f, 0.15f }, 1.46f, 1.56f }, { { x * 1.04f, 4.5f, 0.16f }, 1.48f, 1.6f }, { { x * 1.0f, 3.7f, 0.16f }, 1.22f, 1.36f } }, false, BACK, SANTA_RED, trousers, 16, 3.4f);
		Band({ x * 1.0f, 3.6f, 0.16f }, 1.24f, 1.36f, 0.24f, 0.3f, SANTA_WHITE, on(leg + 1), 3.2f);
	}
}
