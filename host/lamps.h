// The lamps: each sign, window and bulb of glow.h as a light where it hangs, from the triangles that draw it and what of
// its texture is lit. HdrEndScene adds their light to what is about them, by its depth. Included by device.cpp.
#pragma once
#include <map>

const GlowMap * HostGlowMap(const Glow * glow);   // textures.cpp
unsigned HostTextureMissions();

struct Lamp {
	float at[3], colour[3], normal[3];   // the colour: light times area
	float area;
};
struct LampSet {   // of one kept draw
	std::vector<Lamp> lamps;
	XMatrix view;
	unsigned frame = 0, mission = 0;
	float on = 0;
	bool stage = false;   // stands still: lit while it is out of the picture too
};
static std::vector<LampSet *> s_lampSets;
static unsigned s_lampFrame = 1;
static XMatrix s_lampStage;             // the stage's view, and what the picture's depth is made from
static float s_lampProjection[2], s_lampDepth[2];

constexpr float LAMP_CELL = 40;         // a lamp for about each so many units of a sign
constexpr int LAMPS_DRAWN = 96;
constexpr UINT LAMP_LINES = 360;        // their light is made at no more than so many lines
constexpr float LAMP_LEAST = 0.012f;    // where its light is less than this it ends

static LampSet * LampsMake(const Glow * glow, const float * vertices, UINT width, uint16_t attributes, const std::vector<uint32_t> & indices) {
	const GlowMap * map = HostGlowMap(glow);
	if (!map || !(attributes & 1) || !(attributes & 1 << 9)) return nullptr;
	int uv = 0;
	for (int i = 0; i < 9; i++) if (attributes & 1 << i) uv += 4;
	std::map<std::array<int, 3>, Lamp> cells;
	for (size_t n = 0; n + 2 < indices.size(); n += 3) {
		const float * v[3];
		for (int i = 0; i < 3; i++) v[i] = vertices + (size_t)indices[n + i] * width;
		float a[3], b[3], c[3];
		for (int k = 0; k < 3; k++) a[k] = v[1][k] - v[0][k], b[k] = v[2][k] - v[0][k];
		c[0] = a[1] * b[2] - a[2] * b[1], c[1] = a[2] * b[0] - a[0] * b[2], c[2] = a[0] * b[1] - a[1] * b[0];
		float area = sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]) / 2;
		if (!(area > 0)) continue;
		float longest = sqrtf(std::max({ a[0] * a[0] + a[1] * a[1] + a[2] * a[2], b[0] * b[0] + b[1] * b[1] + b[2] * b[2], 1.0f }));
		int steps = std::clamp((int)(longest / LAMP_CELL * 3), 6, 24);
		float share = area / (steps * (steps + 1) / 2);
		for (int i = 0; i < steps; i++) for (int j = 0; i + j < steps; j++) {
			float s = (i + 1 / 3.0f) / steps, t = (j + 1 / 3.0f) / steps, at[3], u[2];
			for (int k = 0; k < 2; k++) u[k] = v[0][uv + k] + (v[1][uv + k] - v[0][uv + k]) * s + (v[2][uv + k] - v[0][uv + k]) * t;
			const float * light = map->light[(int)((u[1] - floorf(u[1])) * GlowMap::SIDE) & GlowMap::SIDE - 1]
			                                [(int)((u[0] - floorf(u[0])) * GlowMap::SIDE) & GlowMap::SIDE - 1];
			float sum = light[0] + light[1] + light[2];
			if (sum <= 0) continue;
			std::array<int, 3> cell;
			for (int k = 0; k < 3; k++) at[k] = v[0][k] + a[k] * s + b[k] * t, cell[k] = (int)floorf(at[k] / LAMP_CELL);
			Lamp & l = cells[cell];
			for (int k = 0; k < 3; k++) l.at[k] += at[k] * sum * share, l.colour[k] += light[k] * share, l.normal[k] += c[k] / (2 * area) * share;
			l.area += share;
		}
	}
	if (cells.empty()) return nullptr;
	LampSet * set = new LampSet;
	for (auto & [cell, l] : cells) {
		float sum = l.colour[0] + l.colour[1] + l.colour[2];
		for (int k = 0; k < 3; k++) l.at[k] /= sum, l.normal[k] /= l.area;
		set->lamps.push_back(l);
	}
	s_lampSets.push_back(set);
	return set;
}

static void LampsForget(LampSet *& set) {
	if (!set) return;
	std::erase(s_lampSets, set);
	delete set;
	set = nullptr;
}

static void LampsDrawn(LampSet & set, const XMatrix & view, const XMatrix & projection, float wide, const float reverse[4]) {
	static XMatrix last;
	if (!memcmp(&view, &last, sizeof last)) s_lampStage = view;   // two draws alike: the stage's
	last = view;
	set.view = view;
	set.stage = !memcmp(&view, &s_lampStage, sizeof view);
	set.frame = s_lampFrame;
	set.mission = HostTextureMissions();
	s_lampProjection[0] = projection.m[0][0] * wide;
	s_lampProjection[1] = projection.m[1][1];
	s_lampDepth[0] = reverse[0];
	s_lampDepth[1] = reverse[1];
}

// The frame's lamps as quads over what each lights: the picture's place; its place and reach; its light and area; its normal
struct LampVertex { float at[4], lamp[4], colour[4], normal[4]; };
static const std::vector<LampVertex> & LampQuads() {
	struct Seen { float weight; float at[3], colour[3], normal[3], area, reach; };
	static std::vector<Seen> seen;
	static std::vector<LampVertex> quads;
	seen.clear();
	quads.clear();
	for (LampSet * set : s_lampSets) {
		bool drawn = set->frame == s_lampFrame;
		if (set->mission != HostTextureMissions() || (!drawn && !set->stage)) { set->on = 0; continue; }
		const XMatrix & m = drawn ? set->view : s_lampStage;
		bool inside = false;
		size_t first = seen.size();
		for (const Lamp & l : set->lamps) {
			Seen s;
			for (int k = 0; k < 3; k++) {
				s.at[k] = l.at[0] * m.m[0][k] + l.at[1] * m.m[1][k] + l.at[2] * m.m[2][k] + m.m[3][k];
				s.normal[k] = l.normal[0] * m.m[0][k] + l.normal[1] * m.m[1][k] + l.normal[2] * m.m[2][k];
			}
			if (s.at[2] > 1 && fabsf(s.at[0] * s_lampProjection[0]) < s.at[2] * 0.95f && fabsf(s.at[1] * s_lampProjection[1]) < s.at[2] * 0.95f) inside = true;
			float most = std::max({ l.colour[0], l.colour[1], l.colour[2] });
			s.reach = std::min(sqrtf(most / (3.1416f * LAMP_LEAST)), 260.0f);
			float away = sqrtf(s.at[0] * s.at[0] + s.at[1] * s.at[1] + s.at[2] * s.at[2]);
			if (s.at[2] < -s.reach || s.reach < 4) continue;
			s.area = l.area;
			s.weight = most / (away * away + 10000);
			for (int k = 0; k < 3; k++) s.colour[k] = l.colour[k];
			seen.push_back(s);
		}
		// one that is in the picture and not drawn is switched off
		float to = drawn || !inside ? 1.0f : 0.0f;
		set->on += (to - set->on) * 0.1f;
		for (size_t i = first; i < seen.size(); i++) for (float & c : seen[i].colour) c *= set->on;
	}
	if (seen.size() > LAMPS_DRAWN) {
		std::nth_element(seen.begin(), seen.begin() + LAMPS_DRAWN, seen.end(), [](const Seen & a, const Seen & b) { return a.weight > b.weight; });
		seen.resize(LAMPS_DRAWN);
	}
	for (const Seen & s : seen) {
		float low[2] = { -1, -1 }, high[2] = { 1, 1 }, near_ = s.at[2] - s.reach, far_ = s.at[2] + s.reach;
		if (near_ > 1)
			for (int k = 0; k < 2; k++) {
				float a = (s.at[k] - s.reach) * s_lampProjection[k], b = (s.at[k] + s.reach) * s_lampProjection[k];
				low[k] = std::max(a / (a < 0 ? near_ : far_), -1.0f);
				high[k] = std::min(b / (b > 0 ? near_ : far_), 1.0f);
			}
		if (low[0] >= high[0] || low[1] >= high[1]) continue;
		for (int c = 0; c < 4; c++) {
			LampVertex v = { { c & 1 ? high[0] : low[0], c & 2 ? high[1] : low[1], 0, 1 }, { s.at[0], s.at[1], s.at[2], s.reach },
			                 { s.colour[0], s.colour[1], s.colour[2], s.area }, { s.normal[0], s.normal[1], s.normal[2], 0 } };
			quads.push_back(v);
		}
	}
	s_lampFrame++;
	return quads;
}

// What the lamps light: a pixel's place from its depth
static const char LAMP_HEAD[] = R"(
cbuffer K : register(b1) {
	float4 lens;   // the depth's C and D, the picture's width and height in view units a unit away
	float4 size;   // the picture's, and the lamps' picture's
};
struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
float3 Place(float2 uv, float w) { return float3((uv * float2(2, -2) + float2(-1, 1)) * lens.zw, 1) * w; }
float W(float d) { return lens.y / max(d - lens.x, 1e-7); }
)";

static gpu::Shader * LampPass(const char * text, bool samples) {
	return g_gpu->CreateShader(gpu::STAGE_PIXEL, std::string(LAMP_HEAD) +
		(samples ? "Texture2DMS<float4> z : register(t0);\nfloat Z(int2 p) { return W(z.Load(clamp(p, 0, int2(size.xy) - 1), 0).r); }\n"
		         : "Texture2D z : register(t0);\nfloat Z(int2 p) { return W(z.Load(int3(clamp(p, 0, int2(size.xy) - 1), 0)).r); }\n") + text, 0);
}

// The lamps' light on the scene, made small, each pixel's surface found once, which HdrEndScene lays on by the
// depth in its alpha. Null without any.
static gpu::Texture * LampsLight(UINT width, UINT height, gpu::Texture * depth, UINT samples, float size[4]) {
	const std::vector<LampVertex> & quads = LampQuads();
	UINT part = std::max((height + LAMP_LINES - 1) / LAMP_LINES, 1u), w = (width + part - 1) / part, h = (height + part - 1) / part;
	gpu::Texture * surface = GlowTexture(GLOW_LEVELS, w, h), * half = GlowTexture(GLOW_LEVELS + 1, w, h);
	if (quads.empty() || !depth || !surface || !half) return nullptr;
	static gpu::Shader * vs, * ps, * dark, * find[2];
	bool many = samples > 1;
	if (!vs) {
		vs = g_gpu->CreateShader(gpu::STAGE_VERTEX,
			"struct VIn { float4 a0 : ATTR0; float4 a1 : ATTR1; float4 a2 : ATTR2; float4 a3 : ATTR3; };\n"
			"struct V2P { float4 pos : SV_Position; nointerpolation float4 lamp : TEXCOORD0; nointerpolation float4 colour : TEXCOORD1; nointerpolation float4 normal : TEXCOORD2; };\n"
			"V2P main(VIn i) { V2P o; o.pos = float4(i.a0.xy, 0, 1); o.lamp = i.a1; o.colour = i.a2; o.normal = i.a3; return o; }\n", 15);
		ps = g_gpu->CreateShader(gpu::STAGE_PIXEL, std::string(LAMP_HEAD) + R"(
Texture2D s : register(t0);   // the normal, the depth
struct L2P { float4 pos : SV_Position; nointerpolation float4 lamp : TEXCOORD0; nointerpolation float4 colour : TEXCOORD1; nointerpolation float4 normal : TEXCOORD2; };
float4 main(L2P i) : SV_Target {
	float4 found = s.Load(int3(i.pos.xy, 0));
	float3 n = found.xyz, at = Place(i.pos.xy / size.zw, found.w), to = i.lamp.xyz - at;
	float away = dot(to, to), reach = i.lamp.w * i.lamp.w, lands = dot(n, to);
	if (away > reach || lands < 0) discard;
	float dist = sqrt(away);
	to /= dist;
	lands /= dist;
	float edge = 1 - away * away / (reach * reach);
	float facing = lerp(1, abs(dot(i.normal.xyz, to)), 0.8 * saturate(length(i.normal.xyz)));
	float3 light = i.colour.rgb * (facing * edge * edge * lands / (away + i.colour.a));
	return float4(light / 3.1416, 0);
}
)", 0);
		dark = g_gpu->CreateShader(gpu::STAGE_PIXEL, std::string(LAMP_HEAD) +
			"Texture2D s : register(t0);\nfloat4 main(V2P i) : SV_Target { return float4(0, 0, 0, s.Load(int3(i.pos.xy, 0)).w); }\n", 0);
	}
	if (!find[many])
		find[many] = LampPass(R"(
float4 main(V2P i) : SV_Target {
	int2 p = int2(i.pos.xy / size.zw * size.xy);
	float2 one = 1 / size.xy, uv = (p + 0.5) * one;
	float w = Z(p);
	float3 at = Place(uv, w);
	float3 r = Place(uv + float2(one.x, 0), Z(p + int2(1, 0))) - at, l = at - Place(uv - float2(one.x, 0), Z(p - int2(1, 0)));
	float3 d = Place(uv + float2(0, one.y), Z(p + int2(0, 1))) - at, u = at - Place(uv - float2(0, one.y), Z(p - int2(0, 1)));
	float3 n = normalize(cross(abs(r.z) < abs(l.z) ? r : l, abs(d.z) < abs(u.z) ? d : u));
	return float4(dot(n, at) > 0 ? -n : n, min(w, 60000));
}
)", many);
	if (!vs || !ps || !dark) return nullptr;
	const float k[8] = { s_lampDepth[0], s_lampDepth[1], 1 / s_lampProjection[0], 1 / s_lampProjection[1], (float)width, (float)height, (float)w, (float)h };
	DrawOver(surface, w, h, depth, find[many], k, sizeof k);
	static std::vector<uint32_t> indices;
	for (uint32_t n = (uint32_t)indices.size() / 6 * 4; n < quads.size(); n += 4)
		for (uint32_t c : { 0, 1, 2, 2, 1, 3 }) indices.push_back(n + c);
	DrawOver(half, w, h, surface, dark, k, sizeof k);
	gpu::Draw d;
	memset(&d, 0, sizeof d);
	d.colour = half;
	d.textures[0] = surface;
	for (gpu::Sampler & s : d.samplers) s.address[0] = s.address[1] = s.address[2] = gpu::ADDRESS_CLAMP, s.maxAnisotropy = 1;
	d.viewport[2] = (float)w;
	d.viewport[3] = (float)h;
	d.scissor = { 0, 0, (LONG)w, (LONG)h };
	d.vertexShader = vs;
	d.pixelShader = ps;
	d.state.writeMask = 15;
	d.state.blendEnable = 1;
	d.state.srcColour = d.state.dstColour = d.state.srcAlpha = d.state.dstAlpha = gpu::BLEND_ONE;
	d.state.depthFunc = d.state.stencilFunc = 7;
	d.state.topology = gpu::TOPOLOGY_TRIANGLES;
	d.vertexConstants = d.pixelConstants = k;
	d.vertexConstantBytes = d.pixelConstantBytes = sizeof k;
	d.vertices = &quads[0].at[0];
	d.stride = sizeof(LampVertex);
	d.vertexCount = (UINT)quads.size();
	d.indices = indices.data();
	d.indexCount = (UINT)quads.size() / 4 * 6;
	g_gpu->Submit(d);
	size[0] = s_lampDepth[0], size[1] = s_lampDepth[1], size[2] = (float)w, size[3] = (float)h;
	return half;
}
