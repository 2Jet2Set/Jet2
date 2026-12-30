// Xbox texture layouts, and the GPU textures made from them. The game may rewrite a texture's memory at any time, so
// each one in use is hashed once a frame and uploaded again when it changed.
//
// HD textures: the pictures in sheets.h are drawn instead of the textures with their hashes, and so are the PNGs in
// the hd folder (see ScanHd). JSRF_TEXDUMP=1 saves every texture the game draws in the texdump folder as
// <hash>_<width>x<height>_<format>.png.
#include "xd3d.h"
#include "video.h"
#include <atomic>
#include <algorithm>
#include <climits>
#include <cmath>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "host.h"
#include "png.h"
#include "sheets.h"
#include "skin.h"
#include "glow.h"


int HostSkinPictureOf(const uint8_t * data, size_t bytes, unsigned width, unsigned height, unsigned format);   // skins.cpp
gpu::Texture * HostSkinTexture(int picture);

static unsigned s_frame = 1;
unsigned g_textureEpoch = 1;   // changes whenever a texture may have to be looked up again (device.cpp caches them)

static void DropUnused();
void HostTextureFrame() {
	DropUnused();
	s_frame++;
	g_textureEpoch++;
}

UINT XBitsPerPixel(DWORD format) {
	switch (format) {
	case 0x00: case 0x01: case 0x0B: case 0x0E: case 0x0F: case 0x13: case 0x19: case 0x1B: case 0x1F:
		return 8;
	case 0x06: case 0x07: case 0x12: case 0x1E: case 0x2A: case 0x2B: case 0x2E: case 0x2F: case 0x33: case 0x36:
	case 0x3A: case 0x3B: case 0x3C: case 0x3F: case 0x40: case 0x41:
		return 32;
	case 0x0C:
		return 4;
	default:
		return 16;
	}
}

bool XIsCompressed(DWORD format) { return format == 0x0C || format == 0x0E || format == 0x0F; }

bool XIsLinear(DWORD format) {
	switch (format) {
	case 0x10: case 0x11: case 0x12: case 0x13: case 0x16: case 0x17: case 0x1B: case 0x1C: case 0x1D: case 0x1E:
	case 0x1F: case 0x20: case 0x24: case 0x25: case 0x2E: case 0x2F: case 0x30: case 0x31: case 0x35: case 0x36:
	case 0x37: case 0x3D: case 0x3E: case 0x3F: case 0x40: case 0x41:
		return true;
	default:
		return false;
	}
}

bool XIsDepth(DWORD format) { return (format >= 0x2A && format <= 0x31); }

XTextureInfo XDecodeTexture(const XPixelContainer * t) {
	XTextureInfo info = {};
	info.format = (t->Format >> 8) & 0xFF;
	info.linear = XIsLinear(info.format);
	info.cube = (t->Format & 4) != 0;
	if (t->Size) {
		info.width = (t->Size & 0xFFF) + 1;
		info.height = ((t->Size >> 12) & 0xFFF) + 1;
		info.pitch = ((t->Size >> 24) + 1) * 64;
		info.depth = 1;
		info.levels = 1;
	} else {
		info.width = 1u << ((t->Format >> 20) & 0xF);
		info.height = 1u << ((t->Format >> 24) & 0xF);
		info.depth = 1u << ((t->Format >> 28) & 0xF);
		info.levels = (t->Format >> 16) & 0xF;
		if (!info.levels) info.levels = 1;
		info.volume = ((t->Format >> 4) & 0xF) == 3;
		info.pitch = info.width * XBitsPerPixel(info.format) / 8;
	}
	return info;
}

static UINT Max1(UINT x) { return x ? x : 1; }

UINT XLevelPitch(const XTextureInfo & info, UINT level) {
	UINT width = Max1(info.width >> level);
	if (info.linear) return info.pitch;
	if (XIsCompressed(info.format)) return ((width + 3) / 4) * (info.format == 0x0C ? 8 : 16);
	return width * XBitsPerPixel(info.format) / 8;
}

UINT XLevelSize(const XTextureInfo & info, UINT level) {
	UINT height = Max1(info.height >> level), depth = Max1(info.depth >> level);
	if (XIsCompressed(info.format)) height = (height + 3) / 4;
	return XLevelPitch(info, level) * height * depth;
}

static UINT FaceSize(const XTextureInfo & info) {
	UINT size = 0;
	for (UINT i = 0; i < info.levels; i++) size += XLevelSize(info, i);
	return info.cube ? (size + 127) & ~127u : size;
}

UINT XLevelOffset(const XTextureInfo & info, UINT face, UINT level) {
	UINT offset = face * FaceSize(info);
	for (UINT i = 0; i < level; i++) offset += XLevelSize(info, i);
	return offset;
}

UINT XTextureBytes(const XTextureInfo & info) { return FaceSize(info) * (info.cube ? 6 : 1); }

// Swizzled textures interleave the bits of x, y and z, each while its dimension has bits left.
static void SwizzleMasks(UINT width, UINT height, UINT depth, UINT & mx, UINT & my, UINT & mz) {
	mx = my = mz = 0;
	UINT bit = 1;
	for (UINT i = 1; i < width || i < height || i < depth; i <<= 1) {
		if (i < width) { mx |= bit; bit <<= 1; }
		if (i < height) { my |= bit; bit <<= 1; }
		if (i < depth) { mz |= bit; bit <<= 1; }
	}
}

static void Unswizzle(const uint8_t * src, uint8_t * dst, UINT width, UINT height, UINT depth, UINT bytes) {
	UINT mx, my, mz;
	SwizzleMasks(width, height, depth, mx, my, mz);
	UINT oz = 0;
	for (UINT z = 0; z < depth; z++, oz = (oz - mz) & mz) {
		UINT oy = 0;
		for (UINT y = 0; y < height; y++, oy = (oy - my) & my) {
			UINT ox = 0;
			uint8_t * out = dst + (size_t)(z * height + y) * width * bytes;
			if (bytes == 4) {
				for (UINT x = 0; x < width; x++, ox = (ox - mx) & mx)
					((uint32_t *)out)[x] = ((const uint32_t *)src)[ox + oy + oz];
			} else if (bytes == 2) {
				for (UINT x = 0; x < width; x++, ox = (ox - mx) & mx)
					((uint16_t *)out)[x] = ((const uint16_t *)src)[ox + oy + oz];
			} else {
				for (UINT x = 0; x < width; x++, ox = (ox - mx) & mx) out[x] = src[ox + oy + oz];
			}
		}
	}
}

static uint32_t Argb(uint32_t a, uint32_t r, uint32_t g, uint32_t b) { return a << 24 | r << 16 | g << 8 | b; }
static uint32_t E4(uint32_t v) { return v * 17; }
static uint32_t E5(uint32_t v) { return v << 3 | v >> 2; }
static uint32_t E6(uint32_t v) { return v << 2 | v >> 4; }

// One row to B8G8R8A8.
static void Convert(DWORD format, const uint8_t * src, uint32_t * dst, UINT width) {
	const uint16_t * w = (const uint16_t *)src;
	const uint32_t * d = (const uint32_t *)src;
	switch (format) {
	case 0x00: case 0x13: for (UINT x = 0; x < width; x++) dst[x] = Argb(255, src[x], src[x], src[x]); break;
	case 0x01: case 0x1B: for (UINT x = 0; x < width; x++) dst[x] = src[x] * 0x01010101u; break;
	case 0x19: case 0x1F: for (UINT x = 0; x < width; x++) dst[x] = Argb(src[x], 255, 255, 255); break;
	case 0x02: case 0x10: for (UINT x = 0; x < width; x++) dst[x] = Argb(w[x] & 0x8000 ? 255 : 0, E5(w[x] >> 10 & 31), E5(w[x] >> 5 & 31), E5(w[x] & 31)); break;
	case 0x03: case 0x1C: for (UINT x = 0; x < width; x++) dst[x] = Argb(255, E5(w[x] >> 10 & 31), E5(w[x] >> 5 & 31), E5(w[x] & 31)); break;
	case 0x04: case 0x1D: for (UINT x = 0; x < width; x++) dst[x] = Argb(E4(w[x] >> 12), E4(w[x] >> 8 & 15), E4(w[x] >> 4 & 15), E4(w[x] & 15)); break;
	case 0x05: case 0x11: for (UINT x = 0; x < width; x++) dst[x] = Argb(255, E5(w[x] >> 11), E6(w[x] >> 5 & 63), E5(w[x] & 31)); break;
	case 0x06: case 0x12: memcpy(dst, src, width * 4); break;
	case 0x07: case 0x1E: for (UINT x = 0; x < width; x++) dst[x] = d[x] | 0xFF000000; break;
	case 0x1A: case 0x20: for (UINT x = 0; x < width; x++) { uint32_t l = w[x] & 255; dst[x] = Argb(w[x] >> 8, l, l, l); } break;
	case 0x28: case 0x17: for (UINT x = 0; x < width; x++) { uint32_t lo = w[x] & 255, hi = w[x] >> 8; dst[x] = Argb(hi, lo, hi, lo); } break;
	case 0x29: case 0x16: for (UINT x = 0; x < width; x++) { uint32_t lo = w[x] & 255, hi = w[x] >> 8; dst[x] = Argb(lo, hi, hi, lo); } break;
	case 0x3A: case 0x3F: for (UINT x = 0; x < width; x++) dst[x] = (d[x] & 0xFF00FF00) | (d[x] >> 16 & 255) | (d[x] & 255) << 16; break;
	case 0x3B: case 0x40: for (UINT x = 0; x < width; x++) { uint32_t v = d[x]; dst[x] = Argb(v & 255, v >> 8 & 255, v >> 16 & 255, v >> 24); } break;
	case 0x3C: case 0x41: for (UINT x = 0; x < width; x++) { uint32_t v = d[x]; dst[x] = Argb(v & 255, v >> 24, v >> 16 & 255, v >> 8 & 255); } break;
	case 0x24: case 0x25:
		for (UINT x = 0; x + 1 < width; x += 2) {
			const uint8_t * p = src + x * 2;
			int y0 = format == 0x24 ? p[0] : p[1], y1 = format == 0x24 ? p[2] : p[3];
			int u = (format == 0x24 ? p[1] : p[0]) - 128, v = (format == 0x24 ? p[3] : p[2]) - 128;
			for (int k = 0; k < 2; k++) {
				int c = (k ? y1 : y0) - 16;
				auto clamp = [](int n) { return n < 0 ? 0 : n > 255 ? 255 : n; };
				dst[x + k] = Argb(255, clamp((298 * c + 409 * v + 128) >> 8), clamp((298 * c - 100 * u - 208 * v + 128) >> 8),
				                  clamp((298 * c + 516 * u + 128) >> 8));
			}
		}
		break;
	default: for (UINT x = 0; x < width; x++) dst[x] = 0xFFFF00FF; break;
	}
}

static uint64_t Hash(const void * data, size_t bytes, uint64_t seed) {
	const uint64_t * p = (const uint64_t *)data;
	uint64_t a = seed ^ 0x9E3779B97F4A7C15ull, b = seed + 0x632BE59BD9B4E019ull;
	size_t words = bytes / 8;
	size_t i = 0;
	for (; i + 2 <= words; i += 2) {
		a = (a ^ p[i]) * 0x100000001B3ull;
		b = (b ^ p[i + 1]) * 0xC2B2AE3D27D4EB4Full;
	}
	const uint8_t * tail = (const uint8_t *)(p + i);
	for (size_t n = i * 8; n < bytes; n++, tail++) a = (a ^ *tail) * 0x100000001B3ull;
	return a ^ (b >> 29) ^ (b << 35);
}

static std::wstring ExecutableFolder() {
	wchar_t path[MAX_PATH];
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	std::wstring s = path;
	return s.substr(0, s.find_last_of(L'\\') + 1);
}

struct Sheet {
	uint64_t hash;
	const uint8_t * file;
	size_t size;
	int languages = 63;   // a bit for each that uses it (HostLanguage)
	const uint8_t * letters = nullptr;   // the menu sheet's L and R
	size_t lettersSize = 0;
	std::once_flag once;
	std::vector<uint32_t> pixels;
	UINT width = 0, height = 0;
	void Load() {
		HostPngLoad(file, size, pixels, width, height);
		std::vector<uint32_t> part;
		UINT w, h;
		if (letters && HostPngLoad(letters, lettersSize, part, w, h))
			for (UINT y = 0; y < h; y++) memcpy(&pixels[(239 * 4 + y) * width + 202 * 4], &part[y * w], w * 4);
	}
	void Ahead() { std::call_once(once, [this] { Load(); }); }
	gpu::Texture * Texture(bool keep = false) {
		Ahead();
		if (pixels.empty()) Load();   // an earlier Texture took them
		gpu::TextureDesc desc;
		desc.width = width;
		desc.height = height;
		desc.generateMips = true;
		gpu::SubData initial = { pixels.data(), width * 4, width * height * 4 };
		gpu::Texture * texture = g_gpu->CreateTexture(desc, &initial);
		if (!keep) std::vector<uint32_t>().swap(pixels);
		if (texture) HostLog("hd: %016llx (%ux%u)", (unsigned long long)hash, width, height);
		return texture;
	}
};

static const uint64_t TITLE_SHEET = 0x4a91a3a993ca8fd4ull, MENU_SHEET = 0xe49049ae7d050019ull;
static Sheet s_sheets[] = {
	{ 0x6fd1bba934f5c9eeull, s_font0, sizeof s_font0 },
	{ 0xba8795473a6be39dull, s_font1, sizeof s_font1 },
	{ 0x9f22cbf97cb32e28ull, s_font1Europe, sizeof s_font1Europe },
	{ 0x035d700dbaf4912aull, s_font2, sizeof s_font2 },
	{ 0xdec548745d15a0ccull, s_font3, sizeof s_font3, 1 },
	{ 0x126f660752d74a52ull, s_font4, sizeof s_font4, 1 },
	{ 0x3b19af53b889b390ull, s_font5, sizeof s_font5, 1 },
	{ 0x471a6a264441a034ull, s_menuJapanese, sizeof s_menuJapanese, 1 },
	{ MENU_SHEET, s_menu, sizeof s_menu, 2 | 8 },
	{ 0xe56bbf90eafbd575ull, s_menu, sizeof s_menu, 4, s_lettersFrench, sizeof s_lettersFrench },
	{ 0x2903604f609789dbull, s_menu, sizeof s_menu, 16, s_lettersSpanish, sizeof s_lettersSpanish },
	{ 0x5e3071b924ade730ull, s_menu, sizeof s_menu, 32, s_lettersItalian, sizeof s_lettersItalian },
	{ TITLE_SHEET, s_title, sizeof s_title },
	{ 0x55b8fd2fa732d202ull, s_titleFrench, sizeof s_titleFrench, 4 },
	{ 0xc852ce7ae0e8b384ull, s_titleGerman, sizeof s_titleGerman, 8 },
	{ 0x95f29a3ce9b35567ull, s_titleSpanish, sizeof s_titleSpanish, 16 },
	{ 0x4dbb4cc425ef5ed9ull, s_titleItalian, sizeof s_titleItalian, 32 },
	{ 0x59dbbffedf4c42feull, s_hud, sizeof s_hud },
	{ 0xf56173a73cbd7111ull, s_copyright, sizeof s_copyright },
};
static Sheet * SheetOf(uint64_t hash) {
	for (Sheet & sheet : s_sheets) if (sheet.hash == hash) return &sheet;
	return nullptr;
}

// Decodes the language's sheets on another thread, so that the first use of one doesn't hold up a frame
extern "C" int HostLanguage(void);   // host/window.cpp
void HostDecodeSheets() {
	std::thread([] {
		for (Sheet & sheet : s_sheets) if (sheet.languages >> HostLanguage() & 1) sheet.Ahead();
	}).detach();
}

// The player's own pictures as graffiti: ss.png, s.png, m.png, l.png and xl.png in mods/graffiti replace their
// graffiti of that size, also online. Sizes are 128x128 (ss and s), 384x256, 512x256 and 1024x256. Pictures are
// scaled to fit. Those over 4096 pixels a side or 8 MB are skipped.
std::wstring HostGraffitiFolder();   // host/files.cpp
namespace {
const UINT MOD_WIDE[5] = { 128, 128, 384, 512, 1024 }, MOD_HIGH[5] = { 128, 128, 256, 256, 256 };

// Encodes BGRA pixels as DXT3 (Xbox format 0x0E, as graffiti are stored), or DXT1 (0x0C) without alpha
void ModEncode(const std::vector<uint32_t> & pixels, UINT wide, UINT high, uint8_t * out, bool alpha = true) {
	for (UINT by = 0; by < high; by += 4)
		for (UINT bx = 0; bx < wide; bx += 4, out += alpha ? 16 : 8) {
			int c[16][3], low[3] = { 255, 255, 255 }, top[3] = { 0, 0, 0 }, seen = 0;
			uint64_t alphas = 0;
			for (int i = 0; i < 16; i++) {
				uint32_t p = pixels[(by + i / 4) * wide + bx + i % 4];
				int a = alpha ? ((p >> 24) * 15 + 127) / 255 : 15;
				alphas |= (uint64_t)a << i * 4;
				for (int k = 0; k < 3; k++) c[i][k] = p >> (16 - k * 8) & 255;   // red, green, blue
				if (!a) continue;
				seen++;
				for (int k = 0; k < 3; k++) low[k] = std::min(low[k], c[i][k]), top[k] = std::max(top[k], c[i][k]);
			}
			if (!seen) for (int k = 0; k < 3; k++) low[k] = top[k] = 0;
			// the two colours are opposite corners of the colour box, picked by how green and blue change with red
			long withGreen = 0, withBlue = 0;
			for (int i = 0; i < 16; i++) {
				if (!(alphas >> i * 4 & 15)) continue;
				int r = c[i][0] * 2 - low[0] - top[0];
				withGreen += r * (c[i][1] * 2 - low[1] - top[1]);
				withBlue += r * (c[i][2] * 2 - low[2] - top[2]);
			}
			int a[3] = { top[0], withGreen < 0 ? low[1] : top[1], withBlue < 0 ? low[2] : top[2] };
			int b[3] = { low[0], withGreen < 0 ? top[1] : low[1], withBlue < 0 ? top[2] : low[2] };
			auto pack = [](const int * v) { return (uint16_t)((v[0] * 31 + 127) / 255 << 11 | (v[1] * 63 + 127) / 255 << 5 | (v[2] * 31 + 127) / 255); };
			uint16_t c0 = pack(a), c1 = pack(b);
			int four[4][3];
			for (int k = 0; k < 3; k++) {
				int bits = k == 1 ? 63 : 31, shift = k == 0 ? 11 : k == 1 ? 5 : 0;
				four[0][k] = (c0 >> shift & bits) * 255 / bits, four[1][k] = (c1 >> shift & bits) * 255 / bits;
				four[2][k] = (2 * four[0][k] + four[1][k]) / 3, four[3][k] = (four[0][k] + 2 * four[1][k]) / 3;
			}
			uint32_t choices = 0;
			for (int i = 0; i < 16; i++) {
				int best = 0, least = INT_MAX;
				for (int n = 0; n < 4; n++) {
					int d = 0;
					for (int k = 0; k < 3; k++) d += (c[i][k] - four[n][k]) * (c[i][k] - four[n][k]);
					if (d < least) least = d, best = n;
				}
				choices |= (uint32_t)best << i * 2;
			}
			if (!alpha) {
				if (c0 < c1) std::swap(c0, c1), choices ^= 0x55555555;   // keep 4-colour mode
				if (c0 == c1) choices = 0;
				memcpy(out, &c0, 2), memcpy(out + 2, &c1, 2), memcpy(out + 4, &choices, 4);
				continue;
			}
			memcpy(out, &alphas, 8);
			memcpy(out + 8, &c0, 2), memcpy(out + 10, &c1, 2), memcpy(out + 12, &choices, 4);
		}
}

// Scales a picture to fit in the middle of wide by high, averaging pixels weighted by alpha
std::vector<uint32_t> ModFit(const std::vector<uint32_t> & from, UINT fromWide, UINT fromHigh, UINT wide, UINT high) {
	std::vector<uint32_t> to((size_t)wide * high, 0);
	double scale = std::min((double)wide / fromWide, (double)high / fromHigh);
	UINT w = std::max(1u, std::min(wide, (UINT)(fromWide * scale + 0.5))), h = std::max(1u, std::min(high, (UINT)(fromHigh * scale + 0.5)));
	UINT left = (wide - w) / 2, above = (high - h) / 2;
	for (UINT y = 0; y < h; y++)
		for (UINT x = 0; x < w; x++) {
			UINT x0 = (UINT)((uint64_t)x * fromWide / w), x1 = std::max(x0 + 1, (UINT)((uint64_t)(x + 1) * fromWide / w));
			UINT y0 = (UINT)((uint64_t)y * fromHigh / h), y1 = std::max(y0 + 1, (UINT)((uint64_t)(y + 1) * fromHigh / h));
			uint64_t sum[4] = {}, count = 0;
			for (UINT sy = y0; sy < y1 && sy < fromHigh; sy++)
				for (UINT sx = x0; sx < x1 && sx < fromWide; sx++, count++) {
					uint32_t p = from[(size_t)sy * fromWide + sx], a = p >> 24;
					sum[3] += a;
					for (int k = 0; k < 3; k++) sum[k] += (p >> k * 8 & 255) * a;
				}
			if (!count || !sum[3]) continue;
			uint32_t p = (uint32_t)((sum[3] + count / 2) / count) << 24;
			for (int k = 0; k < 3; k++) p |= (uint32_t)std::min<uint64_t>(255, (sum[k] + sum[3] / 2) / sum[3]) << k * 8;
			to[(size_t)(above + y) * wide + left + x] = p;
		}
	return to;
}

// The five pictures, encoded, empty if missing
const std::vector<uint8_t> * ModGraffiti() {
	static std::vector<uint8_t> made[5];
	static bool looked;
	if (looked) return made;
	looked = true;
	static const wchar_t * const names[5] = { L"ss.png", L"s.png", L"m.png", L"l.png", L"xl.png" };
	std::wstring folder = HostGraffitiFolder();
	for (int size = 0; size < 5; size++) {
		std::wstring path = folder + names[size];
		WIN32_FILE_ATTRIBUTE_DATA data;
		if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) || data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
		if (data.nFileSizeHigh || data.nFileSizeLow > 8 << 20) { HostLog("graffiti: %ls is over 8 MB, skipped", names[size]); continue; }
		std::vector<uint32_t> pixels;
		UINT wide = 0, high = 0;
		if (!HostPngLoad(path.c_str(), pixels, wide, high) || !wide || !high) { HostLog("graffiti: %ls is not a supported picture", names[size]); continue; }
		if (wide > 4096 || high > 4096) { HostLog("graffiti: %ls is over 4096 pixels a side, skipped", names[size]); continue; }
		made[size].resize(MOD_WIDE[size] * MOD_HIGH[size]);
		ModEncode(ModFit(pixels, wide, high, MOD_WIDE[size], MOD_HIGH[size]), MOD_WIDE[size], MOD_HIGH[size], made[size].data());
		HostLog("graffiti: using %ls, %u by %u", names[size], wide, high);
	}
	return made;
}
}

// Copies the player's picture for a graffiti size to out (may be null). Returns 1 if there is one.
extern "C" int HostModGraffiti(int size, void * out) {
	if (size < 0 || size >= 5) return 0;
	const std::vector<uint8_t> & picture = ModGraffiti()[size];
	if (picture.empty()) return 0;
	if (out) memcpy(out, picture.data(), picture.size());
	return 1;
}

extern "C" int HostModGraffitiAny(void) {
	for (int size = 0; size < 5; size++) if (HostModGraffiti(size, nullptr)) return 1;
	return 0;
}

// BGRA to DXT3 (alpha) or DXT1, for skins sent online
void HostEncodeBlocks(const std::vector<uint32_t> & pixels, UINT wide, UINT high, bool alpha, uint8_t * out) {
	ModEncode(pixels, wide, high, out, alpha);
}

// One 4x4 BC1/2/3 block to BGRA
void HostDecodeBlock(DWORD format, const uint8_t * block, uint32_t out[16]) { skin::DecodeBlock(format, block, out); }

// Saves the top level of a 2D texture once (JSRF_TEXDUMP)
static void Dump(const XTextureInfo & info, const uint8_t * data, uint64_t hash) {
	static const bool on = getenv("JSRF_TEXDUMP") && atoi(getenv("JSRF_TEXDUMP"));
	static std::unordered_set<uint64_t> done;
	if (!on || info.cube || info.volume || !done.insert(hash).second) return;
	static const std::wstring folder = [] {
		std::wstring f = ExecutableFolder() + L"texdump\\";
		CreateDirectoryW(f.c_str(), nullptr);
		return f;
	}();
	UINT width = info.width, height = info.height;
	std::vector<uint32_t> pixels((size_t)width * height);
	if (XIsCompressed(info.format)) {
		UINT blockBytes = info.format == 0x0C ? 8 : 16;
		for (UINT by = 0; by < height / 4; by++)
			for (UINT bx = 0; bx < width / 4; bx++) {
				uint32_t block[16];
				HostDecodeBlock(info.format, data + ((size_t)by * (width / 4) + bx) * blockBytes, block);
				for (int i = 0; i < 16; i++) pixels[(size_t)(by * 4 + i / 4) * width + bx * 4 + i % 4] = block[i];
			}
	} else {
		UINT bytes = XBitsPerPixel(info.format) / 8, pitch = XLevelPitch(info, 0);
		const uint8_t * source = data;
		std::vector<uint8_t> linear;
		if (!info.linear) {
			linear.resize((size_t)width * height * bytes);
			Unswizzle(data, linear.data(), width, height, 1, bytes);
			source = linear.data();
			pitch = width * bytes;
		}
		for (UINT y = 0; y < height; y++) Convert(info.format, source + (size_t)y * pitch, &pixels[(size_t)y * width], width);
	}
	wchar_t name[64];
	swprintf_s(name, L"%016llx_%ux%u_%02x.png", (unsigned long long)hash, width, height, (unsigned)info.format);
	if (!HostPngSave((folder + name).c_str(), pixels.data(), width, height, true)) HostLog("could not save %ls%ls", folder.c_str(), name);
}

// HD pictures on disk: hd\<hash>.png, or hd\<hash>_<anything>.png, are drawn instead of the ones built in from
// sheets.h while they're there. A file that changes is read again the next time its texture is asked for, so new
// glyphs and menus can be tried out without a build. JSRF_HD=0 keeps the built-in pictures only.
namespace {
struct DiskSheet {
	std::filesystem::path path;
	uintmax_t size = 0;
	std::filesystem::file_time_type written{};
	gpu::Texture * texture = nullptr;
};
std::unordered_map<uint64_t, DiskSheet> s_diskSheets;
bool s_hdScanned = false;

void ScanHd() {
	s_hdScanned = true;
	if (const char * on = getenv("JSRF_HD")) if (!atoi(on)) return;
	std::error_code ec;
#ifdef _WIN32
	std::filesystem::path folder = ExecutableFolder() + L"hd";
#else
	// GetModuleFileNameW answers with a Windows path on these systems too, but the folder has to be scanned by its
	// native one (native.h)
	std::filesystem::path folder = HostNativePath((ExecutableFolder() + L"hd").c_str());
#endif
	std::filesystem::directory_iterator files(folder, ec), last;
	for (; !ec && files != last; files.increment(ec)) {
		const std::filesystem::directory_entry & entry = *files;
		if (!entry.is_regular_file(ec)) continue;
		std::wstring name = entry.path().filename().wstring();
		if (name.size() < 16) continue;   // <hash> then nothing, a dot or an underscore
		uint64_t hash = 0;
		bool hex = true;
		for (int k = 0; k < 16; k++) {
			wchar_t c = name[k];
			int digit = c >= L'0' && c <= L'9' ? c - L'0' : c >= L'a' && c <= L'f' ? c - L'a' + 10 : c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1;
			if (digit < 0) { hex = false; break; }
			hash = hash << 4 | digit;
		}
		if (!hex || !hash) continue;
		if (name.size() > 16 && name[16] != L'.' && name[16] != L'_') continue;
		DiskSheet & sheet = s_diskSheets[hash];
		if (sheet.path.empty()) sheet.path = entry.path();   // the first file of a hash in the folder is the one
	}
}

gpu::Texture * DiskTexture(uint64_t hash) {
	if (!s_hdScanned) ScanHd();
	auto found = s_diskSheets.find(hash);
	if (found == s_diskSheets.end()) return nullptr;
	DiskSheet & sheet = found->second;
	std::error_code ec;
	uintmax_t size = std::filesystem::file_size(sheet.path, ec);
	std::filesystem::file_time_type written = std::filesystem::last_write_time(sheet.path, ec);
	if (sheet.texture && size == sheet.size && written == sheet.written) return sheet.texture;
	std::wstring path = sheet.path.wstring();
	std::vector<uint32_t> pixels;
	UINT width = 0, height = 0;
	if (!HostPngLoad(path.c_str(), pixels, width, height)) {
		HostLog("hd: cannot read %ls", path.c_str());
		s_diskSheets.erase(found);
		return nullptr;
	}
	gpu::TextureDesc desc;
	desc.width = width;
	desc.height = height;
	desc.generateMips = true;
	gpu::SubData initial = { pixels.data(), width * 4, width * height * 4 };
	sheet.texture = g_gpu->CreateTexture(desc, &initial);
	sheet.size = size;
	sheet.written = written;
	if (sheet.texture) HostLog("hd: %016llx from %ls (%ux%u)", (unsigned long long)hash, path.c_str(), width, height);
	return sheet.texture;
}
}  // namespace

static bool CreateReplacement(const XTextureInfo & info, uint64_t hash, gpu::Texture *& texture) {
	if (info.cube || info.volume) return false;
	if (gpu::Texture * disk = DiskTexture(hash)) {
		texture = disk;
		return true;
	}
	Sheet * sheet = SheetOf(hash);
	if (!sheet) return false;
	texture = sheet->Texture(hash == TITLE_SHEET);   // OnlineTexture uses it too
	return texture != nullptr;
}

// Drawn instead of MENU_SHEET while a PlayStation pad is used
int HostPlayStation();   // host/input.cpp
static gpu::Texture * PadTexture() {
	static Sheet sheet = { MENU_SHEET, s_menuPlayStation, sizeof s_menuPlayStation };
	static gpu::Texture * texture = sheet.Texture();
	return texture;
}
// The map's right stick uses the sheet's R and isn't R2, so it needs the plain sheet
static bool s_plainSheet;
extern "C" void HostPlainSheet(int plain) {
	s_plainSheet = plain != 0;
	g_textureEpoch++;
}

// The title's Online is drawn from the English sheet in every language: the other sheets have nothing there, and the
// Japanese one "3P VS"
static bool s_onlineSheet;
extern "C" void HostOnlineSheet(int on) {
	s_onlineSheet = on != 0;
	g_textureEpoch++;
}
static gpu::Texture * OnlineTexture() {
	static gpu::Texture * texture = SheetOf(TITLE_SHEET)->Texture();
	return texture;
}

struct CacheKey {
	size_t data;
	DWORD format, size;
	bool operator==(const CacheKey & o) const { return data == o.data && format == o.format && size == o.size; }
};
struct CacheHash {
	// mix the high bits down: addresses are whole pages apart, so the low bits hardly differ
	size_t operator()(const CacheKey & k) const {
		uint64_t h = (k.data ^ (uint64_t)k.format << 32 ^ (uint64_t)k.size << 13) * 0x9E3779B97F4A7C15ull;
		return (size_t)(h ^ h >> 29);
	}
};
struct CacheEntry {
	gpu::Texture * texture = nullptr;
	uint64_t hash = 0;
	bool menu = false;   // the menu sheet, in any language but Japanese
	uint64_t seen = 0;      // HostHashBytes of the source, much faster than Hash, which names the hd files
	uint64_t probe = 0;     // from HostProbeBytes
	bool changed = false;   // modified after it was made
	uint8_t turn = 0;       // which frame it gets its full check
	bool hd = false, solid = false;
	unsigned made = 0;
	const Glow * glow = nullptr;
	int skin = -1;          // character texture id (host/skins.cpp), or -1
	unsigned checked = 0;
	unsigned used = 0;
};
static std::unordered_map<CacheKey, CacheEntry, CacheHash> s_cache;

// Set when a mission's file is loaded. The next frame frees the textures not drawn since the previous mission began.
// Each stage has its own addresses, so they are never asked for again.
static std::atomic<bool> s_newMission;
static std::atomic<unsigned> s_missions;
void HostTextureMission() { s_newMission = true; s_missions++; }
unsigned HostTextureMissions() { return s_missions; }
static void DropUnused() {
	static unsigned since;
	if (!s_newMission.exchange(false)) return;
	size_t before = s_cache.size();
	for (auto it = s_cache.begin(); it != s_cache.end();) {
		if (it->second.checked >= since) { ++it; continue; }
		g_gpu->Release(it->second.texture);
		it = s_cache.erase(it);
	}
	HostLog("textures: %u of %u let go", (unsigned)(before - s_cache.size()), (unsigned)before);
	since = s_frame;
}

void HostTextureTouched(size_t data) {
	g_textureEpoch++;
	for (auto & [key, entry] : s_cache)
		if (key.data == data) entry.checked = 0;   // hash it again
}

// Whether alpha is 1 everywhere. BC3 is not looked at.
static bool Solid(DWORD format, const std::vector<gpu::SubData> & levels) {
	if (format == 0x0F) return false;
	for (const gpu::SubData & level : levels) {
		if (format == 0x0C || format == 0x0E) {
			const uint64_t * at = (const uint64_t *)level.data, * end = at + level.slicePitch / 8;
			if (format == 0x0E) {
				for (; at < end; at += 2) if (~*at) return false;
			} else for (; at < end; at++) if ((*at & 0xFFFF) <= (*at >> 16 & 0xFFFF) && *at >> 32 & *at >> 33 & 0x55555555) return false;
		} else for (const uint32_t * at = (const uint32_t *)level.data, * end = at + level.slicePitch / 4; at < end; at++) if (*at >> 24 != 255) return false;
	}
	return true;
}

static bool Create(const XTextureInfo & info, const uint8_t * data, CacheEntry & entry) {
	UINT faces = info.cube ? 6 : 1;
	bool compressed = XIsCompressed(info.format);
	gpu::TextureDesc desc;
	desc.width = info.width;
	desc.height = info.height;
	desc.depth = info.depth;
	desc.levels = info.levels;
	desc.kind = info.volume ? gpu::KIND_3D : info.cube ? gpu::KIND_CUBE : gpu::KIND_2D;
	desc.format = info.format == 0x0C ? gpu::FORMAT_BC1 : info.format == 0x0E ? gpu::FORMAT_BC2
		: info.format == 0x0F ? gpu::FORMAT_BC3 : gpu::FORMAT_BGRA8;
	UINT levels = info.levels;
	if (compressed) {
		// compressed formats need whole blocks
		if ((info.width & 3) || (info.height & 3)) return false;
	}
	UINT largest = info.width > info.height ? info.width : info.height;
	if (info.volume && info.depth > largest) largest = info.depth;
	UINT possible = 1;
	while (largest >> possible) possible++;
	if (levels > possible) levels = possible;
	desc.levels = levels;
	std::vector<std::vector<uint8_t>> storage;
	std::vector<gpu::SubData> initial;
	storage.reserve(faces * levels);
	UINT bytes = XBitsPerPixel(info.format) / 8;
	for (UINT face = 0; face < faces; face++) {
		for (UINT level = 0; level < levels; level++) {
			const uint8_t * source = data + XLevelOffset(info, face, level);
			UINT width = Max1(info.width >> level), height = Max1(info.height >> level);
			UINT depth = info.volume ? Max1(info.depth >> level) : 1;
			gpu::SubData sub = {};
			if (compressed) {
				sub.data = source;
				sub.rowPitch = XLevelPitch(info, level);
				sub.slicePitch = sub.rowPitch * ((height + 3) / 4);
			} else {
				std::vector<uint8_t> linear;
				UINT pitch = XLevelPitch(info, level);
				if (!info.linear) {
					linear.resize((size_t)width * height * depth * bytes);
					Unswizzle(source, linear.data(), width, height, depth, bytes);
					source = linear.data();
					pitch = width * bytes;
				}
				storage.emplace_back((size_t)width * height * depth * 4);
				uint32_t * out = (uint32_t *)storage.back().data();
				for (UINT y = 0; y < height * depth; y++)
					Convert(info.format, source + (size_t)y * pitch, out + (size_t)y * width, width);
				sub.data = out;
				sub.rowPitch = width * 4;
				sub.slicePitch = width * height * 4;
			}
			initial.push_back(sub);
		}
	}
	entry.texture = g_gpu->CreateTexture(desc, initial.data());
	entry.solid = !info.cube && !info.volume && Solid(info.format, initial);
	if (!entry.texture) HostLog("texture %ux%u format %02lx failed", info.width, info.height, info.format);
	return entry.texture != nullptr;
}

static std::unordered_map<const Glow *, GlowMap> s_glowMaps;
const GlowMap * HostGlowMap(const Glow * glow) {
	auto it = s_glowMaps.find(glow);
	return it == s_glowMaps.end() ? nullptr : &it->second;
}

static void MakeGlowMap(const Glow * glow, const XTextureInfo & info, const uint8_t * data) {
	if (!glow || info.cube || info.volume || !XIsCompressed(info.format) || info.width < 4 || info.height < 4 || s_glowMaps.count(glow)) return;
	GlowMap & map = s_glowMaps[glow];
	UINT blockBytes = info.format == 0x0C ? 8 : 16, wide = info.width / 4, high = info.height / 4;
	std::vector<uint32_t> count(GlowMap::SIDE * GlowMap::SIDE);
	for (UINT y = 0; y < std::max(high * 4, (UINT)GlowMap::SIDE); y++)
		for (UINT x = 0; x < std::max(wide * 4, (UINT)GlowMap::SIDE); x++) {
			UINT tx = x % (wide * 4), ty = y % (high * 4);
			static uint32_t block[16];
			static const uint8_t * of;
			const uint8_t * at = data + ((size_t)(ty / 4) * wide + tx / 4) * blockBytes;
			if (at != of || !(x | y)) HostDecodeBlock(info.format, of = at, block);
			uint32_t p = block[ty % 4 * 4 + tx % 4];
			UINT my = y * GlowMap::SIDE / std::max(high * 4, (UINT)GlowMap::SIDE), mx = x * GlowMap::SIDE / std::max(wide * 4, (UINT)GlowMap::SIDE);
			count[my * GlowMap::SIDE + mx]++;
			float c[3] = { (p >> 16 & 255) / 255.0f, (p >> 8 & 255) / 255.0f, (p & 255) / 255.0f };
			float top = std::max({ c[0], c[1], c[2] }), low = std::min({ c[0], c[1], c[2] });
			auto part = [](float v) { return std::clamp(v * 4, 0.0f, 1.0f); };
			float lit = part(top - glow->bright) * part(top - low - glow->colour) * part(std::min(c[0], c[1]) - c[2] - glow->warm) * (p >> 24) / 255.0f;
			if (lit > 0) for (int k = 0; k < 3; k++) map.light[my][mx][k] += powf(c[k], 2.2f) * glow->nits * lit;
		}
	for (int i = 0; i < GlowMap::SIDE * GlowMap::SIDE; i++)
		for (float & c : map.light[i / GlowMap::SIDE][i % GlowMap::SIDE]) c /= std::max(count[i], 1u);
}

bool HostTextureShows(const XPixelContainer * texture, unsigned made, const float * at, UINT width, const std::vector<uint32_t> & indices, bool strip) {
	XTextureInfo info = XDecodeTexture(texture);
	if (info.format != 0x06 || info.levels != 1 || info.cube || info.volume) return false;   // light maps are A8R8G8B8
	static std::vector<uint32_t> pixels;
	static unsigned of;
	if (of != made) {
		of = made;
		pixels.resize((size_t)info.width * info.height);
		Unswizzle((const uint8_t *)texture->Data, (uint8_t *)pixels.data(), info.width, info.height, 1, 4);
	}
	const float size[2] = { (float)info.width, (float)info.height };
	for (size_t i = 0; i + 2 < indices.size(); i += strip ? 1 : 3) {
		int low[2], high[2];
		for (int k = 0; k < 2; k++) {
			auto [least, most] = std::minmax({ at[indices[i] * width + k], at[indices[i + 1] * width + k], at[indices[i + 2] * width + k] });
			if (!(least >= 0 && most <= 1)) return false;
			low[k] = std::max((int)floorf(least * size[k] - 0.5f), 0);
			high[k] = std::min((int)floorf(most * size[k] - 0.5f) + 1, (int)size[k] - 1);
		}
		for (int y = low[1]; y <= high[1]; y++) for (int x = low[0]; x <= high[0]; x++)
			if (!(pixels[(size_t)y * info.width + x] >> 24)) return false;
	}
	return true;
}

bool HostGetTexture(const XPixelContainer * texture, HostTexture & out) {
	if (!texture->Data) return false;
	XTextureInfo info = XDecodeTexture(texture);
	if (XIsDepth(info.format) || info.width > 4096 || info.height > 4096) return false;
	CacheKey key = { texture->Data, texture->Format & ~3u, texture->Size };
	CacheEntry & entry = s_cache[key];
	if (entry.checked != s_frame) {
		entry.checked = s_frame;
		const uint8_t * data = (const uint8_t *)texture->Data;
		UINT bytes = XTextureBytes(info);
		if (IsBadReadPtr(data, bytes)) return false;
		double start;
		// like the geometry in device.cpp: unchanged ones get a full check every 16th frame, a sampled one in between
		static const bool check = getenv("JSRF_KEEPCHECK");
		uint64_t probe = bytes > 4096 ? HostProbeBytes(data, bytes) : 0;
		bool probed = probe && entry.texture && !entry.changed && probe == entry.probe && ((s_frame + entry.turn) & 15);
		uint64_t seen = probed && !check ? entry.seen : HostHashBytes(data, bytes);
		if (probed && seen != entry.seen) HostLog("keepcheck: missed, a texture %ux%u, format %x", info.width, info.height, info.format);
		if (!entry.texture) {
			static uint8_t turn;
			entry.turn = turn++;
		} else if (seen != entry.seen) {
			entry.changed = true;
		}
		entry.probe = probe;
		uint64_t hash = entry.hash;
		if (!entry.texture || seen != entry.seen) {
			start = HostSeconds();
			hash = Hash(data, bytes, info.format);
			g_spent[SPENT_HASH] += HostSeconds() - start;
		}
		entry.seen = seen;
		if (!entry.texture || hash != entry.hash) {
			g_gpu->Release(entry.texture);
			entry.texture = nullptr;
			start = HostSeconds();
			Dump(info, data, hash);
			entry.hd = CreateReplacement(info, hash, entry.texture);
			entry.solid = false;
			static unsigned last;
			entry.made = ++last;
			bool made = entry.hd || Create(info, data, entry);
			g_spent[SPENT_CREATE] += HostSeconds() - start;
			g_spentCount[SPENT_CREATE]++;
			if (!made) return false;
			entry.hash = hash;
			const Sheet * sheet = SheetOf(hash);
			entry.menu = sheet && sheet->file == s_menu;
			entry.glow = GlowOf(hash);
			MakeGlowMap(entry.glow, info, data);
			entry.skin = info.cube || info.volume ? -1 : HostSkinPictureOf(data, bytes, info.width, info.height, info.format);
		}
	}
	if (!entry.texture) return false;
	out.texture = entry.texture;
	out.scaleU = info.linear ? 1.0f / info.width : 1.0f;
	out.scaleV = info.linear ? 1.0f / info.height : 1.0f;
	out.dimension = info.cube ? 6 : info.volume ? 3 : 2;
	out.hd = entry.hd;
	out.solid = entry.solid && entry.skin < 0;
	out.made = entry.made;
	out.glow = entry.glow;
	if (entry.menu && !s_plainSheet && HostPlayStation())
		if (gpu::Texture * sheet = PadTexture()) out.texture = sheet, out.hd = true;
	if (s_onlineSheet)
		if (gpu::Texture * sheet = OnlineTexture()) out.texture = sheet, out.hd = true;
	if (entry.skin >= 0)
		if (gpu::Texture * skin = HostSkinTexture(entry.skin)) out.texture = skin, out.hd = true;
	return true;
}
