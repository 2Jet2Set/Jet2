// Xbox texture layouts, and D3D11 textures made from them. A texture's memory belongs to the game, which may rewrite
// it at any time: each one in use is looked at once a frame (hashed, unless its memory is watched and was not written)
// and uploaded again when it changed.
#include "xd3d.h"
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <functional>
#include <stdlib.h>
#include "host.h"

int HostWatchChanged(const void * data, SIZE_T bytes, uint32_t & seen);   // watch.cpp

static ID3D11Device * s_device;
static ID3D11DeviceContext * s_context;
static unsigned s_frame = 1;

void HostTextureInit(ID3D11Device * device, ID3D11DeviceContext * context) {
	s_device = device;
	s_context = context;
}

void HostTextureFrame() { s_frame++; }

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

struct CacheKey {
	DWORD data, format, size;
	bool operator==(const CacheKey & o) const { return data == o.data && format == o.format && size == o.size; }
};
struct CacheHash {
	size_t operator()(const CacheKey & k) const { return k.data * 31u ^ k.format * 17u ^ k.size; }
};
struct CacheEntry {
	ID3D11Resource * resource = nullptr;
	ID3D11ShaderResourceView * view = nullptr;
	uint64_t hash = 0;
	uint32_t written = 0;   // the generation of its pages last seen (HostWatchChanged)
	unsigned checked = 0;
	unsigned used = 0;
	ID3D11ShaderResourceView * mask = nullptr;   // sharp 2D: where its pictures are graphics (HostTextureMask)
	uint64_t maskHash = 0;                       // the hash it was made for
	bool masked = false;
};
static std::unordered_map<CacheKey, CacheEntry, CacheHash> s_cache;

void HostTextureTouched(DWORD data) {
	for (auto & [key, entry] : s_cache)
		if (key.data == data) entry.checked = 0, entry.written = ~0u;   // hashed again, written or not
}

static bool Create(const XTextureInfo & info, const uint8_t * data, CacheEntry & entry) {
	UINT faces = info.cube ? 6 : 1;
	bool compressed = XIsCompressed(info.format);
	DXGI_FORMAT format = info.format == 0x0C ? DXGI_FORMAT_BC1_UNORM : info.format == 0x0E ? DXGI_FORMAT_BC2_UNORM
		: info.format == 0x0F ? DXGI_FORMAT_BC3_UNORM : DXGI_FORMAT_B8G8R8A8_UNORM;
	UINT levels = info.levels;
	if (compressed) {
		// D3D11 wants whole blocks at the top level
		if ((info.width & 3) || (info.height & 3)) return false;
	}
	UINT largest = info.width > info.height ? info.width : info.height;
	if (info.volume && info.depth > largest) largest = info.depth;
	UINT possible = 1;
	while (largest >> possible) possible++;
	if (levels > possible) levels = possible;
	std::vector<std::vector<uint8_t>> storage;
	std::vector<D3D11_SUBRESOURCE_DATA> initial;
	storage.reserve(faces * levels);
	UINT bytes = XBitsPerPixel(info.format) / 8;
	for (UINT face = 0; face < faces; face++) {
		for (UINT level = 0; level < levels; level++) {
			const uint8_t * source = data + XLevelOffset(info, face, level);
			UINT width = Max1(info.width >> level), height = Max1(info.height >> level);
			UINT depth = info.volume ? Max1(info.depth >> level) : 1;
			D3D11_SUBRESOURCE_DATA sub = {};
			if (compressed) {
				sub.pSysMem = source;
				sub.SysMemPitch = XLevelPitch(info, level);
				sub.SysMemSlicePitch = sub.SysMemPitch * ((height + 3) / 4);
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
				sub.pSysMem = out;
				sub.SysMemPitch = width * 4;
				sub.SysMemSlicePitch = width * height * 4;
			}
			initial.push_back(sub);
		}
	}
	HRESULT hr;
	D3D11_SHADER_RESOURCE_VIEW_DESC view = {};
	view.Format = format;
	if (info.volume) {
		D3D11_TEXTURE3D_DESC desc = {};
		desc.Width = info.width;
		desc.Height = info.height;
		desc.Depth = info.depth;
		desc.MipLevels = levels;
		desc.Format = format;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		ID3D11Texture3D * texture = nullptr;
		hr = s_device->CreateTexture3D(&desc, initial.data(), &texture);
		entry.resource = texture;
		view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE3D;
		view.Texture3D.MipLevels = levels;
	} else {
		D3D11_TEXTURE2D_DESC desc = {};
		desc.Width = info.width;
		desc.Height = info.height;
		desc.MipLevels = levels;
		desc.ArraySize = faces;
		desc.Format = format;
		desc.SampleDesc.Count = 1;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		desc.MiscFlags = info.cube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;
		ID3D11Texture2D * texture = nullptr;
		hr = s_device->CreateTexture2D(&desc, initial.data(), &texture);
		entry.resource = texture;
		view.ViewDimension = info.cube ? D3D11_SRV_DIMENSION_TEXTURECUBE : D3D11_SRV_DIMENSION_TEXTURE2D;
		if (info.cube) view.TextureCube.MipLevels = levels;
		else view.Texture2D.MipLevels = levels;
	}
	if (FAILED(hr)) {
		HostLog("texture %ux%u format %02lx failed: %08lx", info.width, info.height, info.format, hr);
		return false;
	}
	s_device->CreateShaderResourceView(entry.resource, &view, &entry.view);
	return true;
}

// ---- sharp 2D -------------------------------------------------------------------------------------------------------
// Which texels of a texture are graphics, flat colours with edges between them that a stretched 2D draw may sharpen
// (host/shaders.cpp, Sharp), and which are pictures, kept as filtered: the portraits, the static, gradients. A sheet
// holds many of both, each a shape on its own, so each part apart from the others (an island: texels joined through
// ones not transparent) is judged whole. One is graphics when a few colours make up nearly all its solid texels and
// most neighbours among those are the same colour; a picture has many colours, and neighbours that differ.

// The top level as B8G8R8A8, the block formats decoded.
static void DecodeBlock(const uint8_t * block, DWORD format, uint32_t out[16]) {
	const uint8_t * colour = format == 0x0C ? block : block + 8;
	uint16_t c0 = colour[0] | colour[1] << 8, c1 = colour[2] | colour[3] << 8;
	uint32_t r[4], g[4], b[4];
	r[0] = E5(c0 >> 11); g[0] = E6(c0 >> 5 & 63); b[0] = E5(c0 & 31);
	r[1] = E5(c1 >> 11); g[1] = E6(c1 >> 5 & 63); b[1] = E5(c1 & 31);
	bool three = format == 0x0C && c0 <= c1;
	if (three) {
		r[2] = (r[0] + r[1]) / 2; g[2] = (g[0] + g[1]) / 2; b[2] = (b[0] + b[1]) / 2;
		r[3] = g[3] = b[3] = 0;
	} else {
		r[2] = (2 * r[0] + r[1]) / 3; g[2] = (2 * g[0] + g[1]) / 3; b[2] = (2 * b[0] + b[1]) / 3;
		r[3] = (r[0] + 2 * r[1]) / 3; g[3] = (g[0] + 2 * g[1]) / 3; b[3] = (b[0] + 2 * b[1]) / 3;
	}
	uint32_t bits = colour[4] | colour[5] << 8 | colour[6] << 16 | (uint32_t)colour[7] << 24;
	uint8_t alpha[16];
	if (format == 0x0C) {
		for (int i = 0; i < 16; i++) alpha[i] = three && ((bits >> (2 * i)) & 3) == 3 ? 0 : 255;
	} else if (format == 0x0E) {
		for (int i = 0; i < 16; i++) alpha[i] = (uint8_t)E4((block[i / 2] >> (4 * (i & 1))) & 15);
	} else {
		uint32_t a[8] = { block[0], block[1] };
		if (a[0] > a[1]) for (int i = 2; i < 8; i++) a[i] = ((8 - i) * a[0] + (i - 1) * a[1]) / 7;
		else {
			for (int i = 2; i < 6; i++) a[i] = ((6 - i) * a[0] + (i - 1) * a[1]) / 5;
			a[6] = 0; a[7] = 255;
		}
		uint64_t ab = 0;
		for (int i = 0; i < 6; i++) ab |= (uint64_t)block[2 + i] << (8 * i);
		for (int i = 0; i < 16; i++) alpha[i] = (uint8_t)a[(ab >> (3 * i)) & 7];
	}
	for (int i = 0; i < 16; i++) {
		int k = (bits >> (2 * i)) & 3;
		out[i] = Argb(alpha[i], r[k], g[k], b[k]);
	}
}

static bool DecodeTop(const XTextureInfo & info, const uint8_t * data, std::vector<uint32_t> & out) {
	UINT width = info.width, height = info.height;
	out.assign((size_t)width * height, 0);
	const uint8_t * source = data + XLevelOffset(info, 0, 0);
	UINT pitch = XLevelPitch(info, 0);
	if (XIsCompressed(info.format)) {
		if ((width & 3) || (height & 3)) return false;
		UINT blockBytes = info.format == 0x0C ? 8 : 16;
		uint32_t texels[16];
		for (UINT by = 0; by < height / 4; by++)
			for (UINT bx = 0; bx < width / 4; bx++) {
				DecodeBlock(source + (size_t)by * pitch + (size_t)bx * blockBytes, info.format, texels);
				for (int i = 0; i < 16; i++) out[(size_t)(by * 4 + i / 4) * width + bx * 4 + (i & 3)] = texels[i];
			}
		return true;
	}
	UINT bytes = XBitsPerPixel(info.format) / 8;
	std::vector<uint8_t> linear;
	if (!info.linear) {
		linear.resize((size_t)width * height * bytes);
		Unswizzle(source, linear.data(), width, height, 1, bytes);
		source = linear.data();
		pitch = width * bytes;
	}
	for (UINT y = 0; y < height; y++) Convert(info.format, source + (size_t)y * pitch, out.data() + (size_t)y * width, width);
	return true;
}

static void Classify(const std::vector<uint32_t> & texels, UINT width, UINT height, std::vector<uint8_t> & mask) {
	size_t count = (size_t)width * height;
	mask.assign(count, 255);
	std::vector<int> island(count, -1);
	std::vector<size_t> stack, members;
	std::vector<uint32_t> histogram(4096);
	auto solid = [&](size_t i) { return (texels[i] >> 24) >= 230; };
	auto differ = [&](uint32_t a, uint32_t b) {
		for (int shift = 0; shift < 24; shift += 8)
			if (abs((int)(a >> shift & 255) - (int)(b >> shift & 255)) > 24) return true;
		return false;
	};
	int islands = 0;
	for (size_t start = 0; start < count; start++) {
		if (island[start] >= 0 || (texels[start] >> 24) < 26) continue;
		members.clear();
		stack.push_back(start);
		island[start] = islands;
		while (!stack.empty()) {
			size_t i = stack.back();
			stack.pop_back();
			members.push_back(i);
			UINT x = (UINT)(i % width), y = (UINT)(i / width);
			size_t next[4] = { x > 0 ? i - 1 : count, x + 1 < width ? i + 1 : count, y > 0 ? i - width : count,
			                   y + 1 < height ? i + width : count };
			for (size_t n : next)
				if (n < count && island[n] < 0 && (texels[n] >> 24) >= 26) {
					island[n] = islands;
					stack.push_back(n);
				}
		}
		// the colours of its solid texels, to 4 bits a channel, and how many of their neighbours differ
		std::fill(histogram.begin(), histogram.end(), 0);
		size_t solids = 0, pairs = 0, different = 0;
		for (size_t i : members) {
			if (!solid(i)) continue;
			uint32_t c = texels[i];
			histogram[(c >> 20 & 15) << 8 | (c >> 12 & 15) << 4 | (c >> 4 & 15)]++;
			solids++;
			UINT x = (UINT)(i % width);
			if (x + 1 < width && solid(i + 1)) { pairs++; different += differ(c, texels[i + 1]); }
			if (i + width < count && solid(i + width)) { pairs++; different += differ(c, texels[i + width]); }
		}
		std::vector<uint32_t> counts;
		for (uint32_t n : histogram) if (n) counts.push_back(n);
		std::sort(counts.begin(), counts.end(), std::greater<uint32_t>());
		size_t covered = 0, colours = 0;
		while (colours < counts.size() && covered * 10 < solids * 9) covered += counts[colours++];
		bool graphic = colours <= 5 && different * 2 <= pairs;
		if (!graphic)
			for (size_t i : members) mask[i] = 0;
		islands++;
	}
}

static ID3D11ShaderResourceView * MakeMask(const XTextureInfo & info, const uint8_t * data) {
	std::vector<uint32_t> texels;
	if (!DecodeTop(info, data, texels)) return nullptr;
	std::vector<uint8_t> mask;
	Classify(texels, info.width, info.height, mask);
	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = info.width;
	desc.Height = info.height;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	D3D11_SUBRESOURCE_DATA initial = { mask.data(), info.width, 0 };
	ID3D11Texture2D * texture = nullptr;
	if (FAILED(s_device->CreateTexture2D(&desc, &initial, &texture))) return nullptr;
	ID3D11ShaderResourceView * view = nullptr;
	s_device->CreateShaderResourceView(texture, nullptr, &view);
	texture->Release();
	return view;
}

// The mask of a 2D texture, after HostGetTexture this frame: made once for each version of it; null if none
ID3D11ShaderResourceView * HostTextureMask(const XPixelContainer * texture) {
	XTextureInfo info = XDecodeTexture(texture);
	if (info.cube || info.volume) return nullptr;
	auto it = s_cache.find({ texture->Data, texture->Format & ~3u, texture->Size });
	if (it == s_cache.end() || !it->second.view) return nullptr;
	CacheEntry & entry = it->second;
	if (!entry.masked || entry.maskHash != entry.hash) {
		if (entry.mask) entry.mask->Release();
		double start = HostSeconds();
		entry.mask = MakeMask(info, (const uint8_t *)texture->Data);
		g_spent[SPENT_CREATE] += HostSeconds() - start;
		entry.masked = true;
		entry.maskHash = entry.hash;
	}
	return entry.mask;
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
		// in watched memory with none of its pages written since it was last looked at, it is the same; the writes
		// are taken before it is read, so one during the read is seen next time
		int written = HostWatchChanged(data, bytes, entry.written);
		if (!entry.view || written != 0) {
			if (IsBadReadPtr(data, bytes)) return false;
			double start = HostSeconds();
			uint64_t hash = Hash(data, bytes, info.format);
			g_spent[SPENT_HASH] += HostSeconds() - start;
			if (!entry.view || hash != entry.hash) {
				if (entry.view) entry.view->Release();
				if (entry.resource) entry.resource->Release();
				entry.view = nullptr;
				entry.resource = nullptr;
				start = HostSeconds();
				bool made = Create(info, data, entry);
				g_spent[SPENT_CREATE] += HostSeconds() - start;
				g_spentCount[SPENT_CREATE]++;
				if (!made) return false;
				entry.hash = hash;
			}
		}
	}
	if (!entry.view) return false;
	out.view = entry.view;
	out.scaleU = info.linear ? 1.0f / info.width : 1.0f;
	out.scaleV = info.linear ? 1.0f / info.height : 1.0f;
	out.dimension = info.cube ? 6 : info.volume ? 3 : 2;
	return true;
}
