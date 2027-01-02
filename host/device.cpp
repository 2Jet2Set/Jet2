// The Xbox D3D8 device on Vulkan, or Metal on a Mac (gpu.h). Draws read D3D__RenderState and D3D__TextureState, which
// the game keeps current.
#include <SDL3/SDL_video.h>
#include <atomic>
#include <bit>
#include <chrono>
#include "net.h"
#include "xd3d.h"
#include "glow.h"
#include "video.h"
#include "shaderlist.h"
#include <malloc.h>
#include <math.h>
#include <process.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <algorithm>
#include <intrin.h>
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "gpu.h"
#include "host.h"
#include "snow.h"
#include "png.h"
extern "C" void HostNetCancel(void);   // host/online.cpp: leaves the online world

void HostCreateWindow();
void HostSkipToMission();
void HostScriptTick();
bool HostPlaying();
// malloc, because _aligned_malloc's heap can be anywhere in the 64-bit address space and the game gets this memory
// (host/posix/memory.cpp)
static void * AlignedAlloc(size_t bytes, size_t alignment) {
	char * raw = (char *)malloc(bytes + alignment + sizeof(void *));
	if (!raw) return nullptr;
	char * p = (char *)(((size_t)raw + sizeof(void *) + alignment - 1) & ~(alignment - 1));
	((void **)p)[-1] = raw;
	return p;
}
static void AlignedFree(void * p) {
	if (p) free(((void **)p)[-1]);
}

// Drawing the sky and skyline (JSRF/Files/StageBin.cpp, DrawStatic): shells 3700 to 5000 units away, drawn first.
// With a longer draw distance they write no depth, or they'd hide everything farther away.
static bool s_backdrop, s_sky;
extern "C" void HostBackdrop(int on) { s_sky = on; s_backdrop = on && g_options.drawDistance > 5000; }
static bool s_menu;   // no gameplay HUD last frame (HostPlaying): 2D stays 4:3
static bool s_stage;  // a stage was up last frame, maybe under a menu (HostStageUp)
bool HostStageUp();   // host/start.cpp

extern "C" DWORD * D3D__IndexData;
extern float g_viewVolume[4][2];          // MUSASHI's culling planes
struct _D3DMATRIX { float m[4][4]; };
extern _D3DMATRIX g_projectionBuffer;     // MUSASHI's projection matrix

gpu::Device * g_gpu;
static bool s_device;   // set by InitDevice: g_gpu can draw
static UINT s_guestWidth = 640, s_guestHeight = 480;
static UINT s_backWidth, s_backHeight;    // back buffer size on the host
static UINT s_pictureWidth, s_pictureHeight;   // size it's shown at, smaller when supersampled (the render scale)
static float s_wideScale = 1.0f;          // clip space x scale for the back buffer
// Extra width on each side of a wide window, in 640x480 units before narrowing
static float HudOut() { return 320.0f * (1 - s_wideScale) / s_wideScale; }

struct Target {
	gpu::Texture * texture = nullptr;
	gpu::Texture * copy = nullptr;             // sampled while the target is also drawn to
	DWORD format = 0, size = 0;
	UINT width = 0, height = 0;                // guest surface size
	UINT hostWidth = 0, hostHeight = 0;
	UINT samples = 1;                          // more than 1: multisampled
	bool wide = false;
};
static std::unordered_map<size_t, Target *> s_colourTargets;
static std::map<std::pair<size_t, unsigned long long>, Target *> s_depthTargets;
// Bumped when a target is created or freed, to invalidate what draws cache
static unsigned s_targetEpoch = 1;
extern unsigned g_textureEpoch;   // same for textures (textures.cpp)

static XHostResource * s_backSurface, * s_frontSurface, * s_depthSurface;
static XPixelContainer * s_renderTarget, * s_depthStencil;
static XViewport s_viewport = { 0, 0, 640, 480, 0, 1 };
static XMatrix s_transforms[TS_MAX];
static unsigned s_transformed = 1;   // bumped when one of them changes
static XPixelContainer * s_textures[4];
static struct { XResource * buffer; UINT stride; } s_streams[16];
static UINT s_baseVertex;
static float s_constants[192][4];
static DWORD s_constantMode;
static float s_vertexData[16][4];
static XLight s_lights[32];
static bool s_lightOn[32];
static XMaterial s_material;
static float s_bump[4][6];
static const DWORD * s_pixelShader;       // D3DPIXELSHADERDEF of the selected shader

extern "C" int HostPlayerState(float * f, int * i);   // x64/edits.py
extern "C" unsigned HostStateHash(unsigned * parts);   // x64/edits.py
// The game's shader handles are 32-bit indices into this table. 0 is never used. Vertex shader handles have bit 0
// set, as Xbox D3D and the game expect. Objects are numbered 16 apart, clear of the FVF codes and with even pixel
// shader handles.
static SRWLOCK s_handleLock = SRWLOCK_INIT;
static std::vector<void *> s_handleObjects(1);
static std::vector<size_t> s_handleFree;
static DWORD NewHandle(void * object, DWORD tag) {
	AcquireSRWLockExclusive(&s_handleLock);
	size_t index;
	if (!s_handleFree.empty()) {
		index = s_handleFree.back();
		s_handleFree.pop_back();
		s_handleObjects[index] = object;
	} else {
		index = s_handleObjects.size();
		s_handleObjects.push_back(object);
	}
	ReleaseSRWLockExclusive(&s_handleLock);
	return (DWORD)(index << 4) | tag;
}
static void * HandleObject(DWORD handle) {
	size_t index = handle >> 4;
	AcquireSRWLockShared(&s_handleLock);
	void * object = index && index < s_handleObjects.size() ? s_handleObjects[index] : nullptr;
	ReleaseSRWLockShared(&s_handleLock);
	return object;
}
static void ForgetHandle(DWORD handle) {
	size_t index = handle >> 4;
	AcquireSRWLockExclusive(&s_handleLock);
	if (index && index < s_handleObjects.size() && s_handleObjects[index]) {
		s_handleObjects[index] = nullptr;
		s_handleFree.push_back(index);
	}
	ReleaseSRWLockExclusive(&s_handleLock);
}

static void * ContiguousAlloc(size_t bytes, size_t alignment = 4096) {
	void * memory = AlignedAlloc(bytes ? bytes : 1, alignment < 16 ? 16 : alignment);
	if (!memory) HostFatal("out of memory (%zu bytes)", bytes);
	memset(memory, 0, bytes);
	return memory;
}

static void ContiguousFree(void * memory) { AlignedFree(memory); }

struct Target;
static void ShownForget(Target * t);   // the render scale's second back buffer, below
static void ForgetTargets(size_t data) {
	auto it = s_colourTargets.find(data);
	if (it != s_colourTargets.end()) {
		Target * t = it->second;
		ShownForget(t);
		g_gpu->Release(t->texture);
		g_gpu->Release(t->copy);
		delete t;
		s_colourTargets.erase(it);
		s_targetEpoch++;
	}
}

// Textures the game made to render into (D3DUSAGE_RENDERTARGET), by memory address. The graffiti editor's targets are
// plain textures and aren't in here.
static std::unordered_map<size_t, bool> s_sceneTargets;


// s_hdr: float colour targets, which go above white. s_hdr10: HDR10 window buffers, if the display has HDR.
static bool s_hdr, s_hdr10;

static void HostSizeOf(UINT width, UINT height, UINT & hostWidth, UINT & hostHeight, bool & screenSized, bool scene = false) {
	// screen-sized targets are rendered at the window's resolution
	screenSized = width >= s_guestWidth && height >= s_guestHeight && width <= s_guestWidth * 2 && height <= s_guestHeight * 2;
	hostWidth = screenSized ? s_backWidth : width;
	hostHeight = screenSized ? s_backHeight : height;
	// smaller scene targets get the window's scale and shape too, or the boost stretches 512 pixels across the window
	if (scene && !screenSized && g_options.originalBoost && width * 2 <= s_guestWidth) {
		screenSized = true;   // the original boost's ghost stays coarse
	} else if (scene && !screenSized) {
		hostWidth = std::max(1u, (UINT)((unsigned long long)width * s_backWidth / s_guestWidth));
		hostHeight = std::max(1u, (UINT)((unsigned long long)height * s_backHeight / s_guestHeight));
		screenSized = true;
	}
}

static Target * ColourTarget(const XPixelContainer * surface) {
	auto it = s_colourTargets.find(surface->Data);
	XTextureInfo info = XDecodeTexture(surface);
	if (it != s_colourTargets.end()) {
		if (it->second->width == info.width && it->second->height == info.height) return it->second;
		ForgetTargets(surface->Data);
	}
	Target * t = new Target;
	t->format = surface->Format;
	t->size = surface->Size;
	t->width = info.width;
	t->height = info.height;
	HostSizeOf(info.width, info.height, t->hostWidth, t->hostHeight, t->wide, s_sceneTargets.count(surface->Data) != 0);
	gpu::TextureDesc desc;
	desc.width = t->hostWidth;
	desc.height = t->hostHeight;
	desc.target = true;
	if (s_hdr) desc.format = gpu::FORMAT_FLOAT16;
	// anti-aliasing: targets of the back buffer's size are multisampled and share its depth buffer
	if (t->hostWidth == s_backWidth && t->hostHeight == s_backHeight) t->samples = desc.samples = (UINT)std::max(g_options.msaa, 1);
	if (getenv("JSRF_TARGETLOG")) HostLog("colour target %zX: %ux%u, %u samples", surface->Data, t->hostWidth, t->hostHeight, desc.samples);
	t->texture = g_gpu->CreateTexture(desc, nullptr);
	if (!t->texture && desc.samples > 1) {
		HostLog("render target %ux%u with %u samples failed: anti-aliasing off", t->hostWidth, t->hostHeight, desc.samples);
		g_options.msaa = t->samples = desc.samples = 1;
		t->texture = g_gpu->CreateTexture(desc, nullptr);
	}
	if (!t->texture) HostFatal("render target %ux%u failed", t->hostWidth, t->hostHeight);
	float black[4] = { 0, 0, 0, 1 };
	g_gpu->ClearColour(t->texture, black, nullptr, 0);
	s_colourTargets[surface->Data] = t;
	s_targetEpoch++;
	return t;
}

// A depth buffer with the size and samples of the colour target it's used with. data is the game's surface, or 0 for
// the overlay's (HdrEndScene).
static Target * DepthTarget(size_t data, UINT hostWidth, UINT hostHeight, UINT samples) {
	auto key = std::make_pair(data, (unsigned long long)s_hdr << 48 | (unsigned long long)samples << 32 | hostWidth << 16 | hostHeight);
	auto it = s_depthTargets.find(key);
	if (it != s_depthTargets.end()) return it->second;
	Target * t = new Target;
	gpu::TextureDesc desc;
	desc.width = hostWidth;
	desc.height = hostHeight;
	desc.format = gpu::FORMAT_DEPTH;
	desc.readDepth = s_hdr;
	desc.target = true;
	desc.samples = samples;
	t->texture = g_gpu->CreateTexture(desc, nullptr);
	if (!t->texture) HostFatal("depth buffer %ux%u failed", hostWidth, hostHeight);
	g_gpu->ClearDepth(t->texture, true, true, 0.0f, 0);   // far plane (ReverseDepth)
	s_depthTargets[key] = t;
	return t;
}

struct Bound {
	Target * colour;
	gpu::Texture * depth;
};

// Looked up again only when the game's surfaces or the targets change
static gpu::Texture * s_sceneDepth, * s_overlayDepth;   // the scene's (HdrEndScene), and the one for what is drawn over it
static Bound CurrentTargets() {
	static Bound bound;
	static struct { const XPixelContainer * colour, * depth; size_t colourData; DWORD colourFormat, colourSize; size_t depthData; unsigned epoch; } of;
	const XPixelContainer * c = s_renderTarget, * d = s_depthStencil;
	if (of.colour == c && of.depth == d && of.colourData == c->Data && of.colourFormat == c->Format && of.colourSize == c->Size &&
	    of.depthData == (d ? d->Data : 0) && of.epoch == s_targetEpoch)
		return bound;
	bound = {};
	bound.colour = ColourTarget(c);
	if (d) bound.depth = DepthTarget(d->Data, bound.colour->hostWidth, bound.colour->hostHeight, bound.colour->samples)->texture;
	if (s_overlayDepth && bound.depth == s_sceneDepth) bound.depth = s_overlayDepth;
	of = { c, d, c->Data, c->Format, c->Size, d ? d->Data : 0, s_targetEpoch };
	return bound;
}

static Target * BackTarget() {
	static Target * target;
	static unsigned epoch;
	if (epoch != s_targetEpoch) {
		target = ColourTarget(s_backSurface);
		epoch = s_targetEpoch;
	}
	return target;
}

// Set while the game draws a late frame only for the draws' effects on the game. The GPU gets none of it, except what goes
// into textures, which may be drawn once and kept.
static bool s_unseen;
static bool Unseen() { return s_unseen && CurrentTargets().colour == BackTarget(); }

static UINT Log2(UINT v) {
	UINT n = 0;
	while ((1u << n) < v) n++;
	return n;
}

static void EncodeTexture(XPixelContainer * t, UINT width, UINT height, UINT depth, UINT levels, DWORD format, UINT pitch) {
	if (XIsLinear(format)) {
		if (!pitch) pitch = (width * XBitsPerPixel(format) / 8 + 63) & ~63u;
		t->Format = 1 | 2 << 4 | format << 8 | 1 << 16;
		t->Size = (width - 1) | (height - 1) << 12 | (pitch / 64 - 1) << 24;
	} else {
		UINT w = Log2(width), h = Log2(height), d = Log2(depth);
		UINT chain = 1 + std::max({ w, h, d });
		if (!levels || levels > chain) levels = chain;
		if (XIsCompressed(format) && depth == 1) {
			UINT most = 1 + (std::min(w, h) > 1 ? std::max(w, h) : 0);
			levels = std::min(levels, std::max(most, 1u));
		}
		t->Format = 1 | (depth > 1 ? 3 : 2) << 4 | format << 8 | levels << 16 | w << 20 | h << 24 | d << 28;
		t->Size = 0;
	}
}

static XHostResource * NewResource(DWORD type) {
	XHostResource * r = new XHostResource();
	r->Common = 1 | type | XCOMMON_CREATED;
	r->magic = XHOST_MAGIC;
	return r;
}

static XHostResource * NewTexture(DWORD type, UINT width, UINT height, UINT depth, UINT levels, DWORD format) {
	XHostResource * t = NewResource(type);
	EncodeTexture(t, width, height, depth, levels, format, 0);
	XTextureInfo info = XDecodeTexture(t);
	t->memory = ContiguousAlloc(XTextureBytes(info));
	t->Data = (size_t)t->memory;
	ForgetTargets(t->Data);
	s_sceneTargets.erase(t->Data);
	return t;
}

extern "C" {

ULONG __stdcall D3DResource_AddRef(XResource * r) {
	r->Common++;
	return r->Common & XCOMMON_REFCOUNT;
}

ULONG __stdcall D3DResource_Release(XResource * r) {
	if (!r) return 0;
	DWORD count = r->Common & XCOMMON_REFCOUNT;
	if (!count) return 0;
	r->Common--;
	count--;
	if (!count && (r->Common & XCOMMON_CREATED)) {
		XHostResource * host = (XHostResource *)r;
		if ((r->Common & XCOMMON_TYPE) != XCOMMON_VERTEXBUFFER && (r->Common & XCOMMON_TYPE) != XCOMMON_INDEXBUFFER) {
			if (host->magic != XHOST_MAGIC) return 0;
		}
		if (host->magic != XHOST_MAGIC) return 0;
		for (int i = 0; i < 4; i++)
			if (s_textures[i] == (XPixelContainer *)r) s_textures[i] = nullptr;
		if (host->memory) {
			ForgetTargets((size_t)host->memory);
			s_sceneTargets.erase((size_t)host->memory);
			ContiguousFree(host->memory);
		}
		XHostResource * parent = host->parent;
		host->magic = 0;
		delete host;
		if (parent) D3DResource_Release(parent);
	}
	return count;
}

DWORD __stdcall D3DResource_GetType(XResource * r) {
	switch (r->Common & XCOMMON_TYPE) {
	case XCOMMON_VERTEXBUFFER: return 6;
	case XCOMMON_INDEXBUFFER: return 7;
	case XCOMMON_SURFACE: return 1;
	case XCOMMON_TEXTURE: {
		XTextureInfo info = XDecodeTexture((XPixelContainer *)r);
		return info.cube ? 5 : info.volume ? 4 : 3;
	}
	default: return 0;
	}
}

void __stdcall D3DResource_Register(XResource * r, void * base) {
	r->Data += (size_t)base;
	ForgetTargets(r->Data);
	HostTextureTouched(r->Data);
}

void * __stdcall D3D_AllocContiguousMemory(DWORD bytes, DWORD alignment) { return ContiguousAlloc(bytes, alignment); }

void __stdcall D3D_FreeContiguousMemory(void * memory) {
	ForgetTargets((size_t)memory);
	ContiguousFree(memory);
}

HRESULT __stdcall D3DDevice_CreateTexture(UINT width, UINT height, UINT levels, DWORD usage, DWORD format, DWORD, XHostResource ** out) {
	*out = NewTexture(XCOMMON_TEXTURE, width, height, 1, levels, format);
	if (usage & 1) s_sceneTargets[(*out)->Data] = true;   // D3DUSAGE_RENDERTARGET
	return S_OK;
}

HRESULT __stdcall D3DDevice_CreateVolumeTexture(UINT width, UINT height, UINT depth, UINT levels, DWORD, DWORD format, DWORD,
                                                XHostResource ** out) {
	*out = NewTexture(XCOMMON_TEXTURE, width, height, depth, levels, format);
	return S_OK;
}

HRESULT __stdcall D3DDevice_CreateImageSurface(UINT width, UINT height, DWORD format, XHostResource ** out) {
	*out = NewTexture(XCOMMON_SURFACE, width, height, 1, 1, format);
	return S_OK;
}

static HRESULT NewBuffer(DWORD type, UINT bytes, XHostResource ** out) {
	XHostResource * b = NewResource(type);
	b->memory = ContiguousAlloc(bytes);
	b->Data = (size_t)b->memory;
	b->Format = bytes;
	*out = b;
	return S_OK;
}

HRESULT __stdcall D3DDevice_CreateVertexBuffer(UINT bytes, DWORD, DWORD, DWORD, XHostResource ** out) {
	return NewBuffer(XCOMMON_VERTEXBUFFER, bytes, out);
}

HRESULT __stdcall D3DDevice_CreateIndexBuffer(UINT bytes, DWORD, DWORD, DWORD, XHostResource ** out) {
	return NewBuffer(XCOMMON_INDEXBUFFER, bytes, out);
}

void __stdcall D3DVertexBuffer_Lock(XResource * buffer, UINT offset, UINT, BYTE ** data, DWORD) {
	*data = (BYTE *)buffer->Data + offset;
}

static XHostResource * SurfaceOfLevel(XPixelContainer * texture, UINT face, UINT level) {
	XTextureInfo info = XDecodeTexture(texture);
	XHostResource * s = NewResource(XCOMMON_SURFACE);
	UINT width = std::max(info.width >> level, 1u), height = std::max(info.height >> level, 1u);
	if (info.linear) {
		s->Format = texture->Format;
		s->Size = texture->Size;
	} else {
		EncodeTexture(s, width, height, 1, 1, info.format, 0);
	}
	s->Data = texture->Data + XLevelOffset(info, face, level);
	if (texture->Common & XCOMMON_CREATED) {
		s->parent = (XHostResource *)texture;
		D3DResource_AddRef(texture);
	}
	return s;
}

HRESULT __stdcall D3DTexture_GetSurfaceLevel(XPixelContainer * texture, UINT level, XHostResource ** out) {
	*out = SurfaceOfLevel(texture, 0, level);
	return S_OK;
}

static void Describe(const XPixelContainer * t, UINT level, XSurfaceDesc * desc) {
	XTextureInfo info = XDecodeTexture(t);
	desc->Format = info.format;
	desc->Type = 1;
	desc->Usage = 0;
	desc->Size = XLevelSize(info, level);
	desc->MultiSampleType = 0x11;
	desc->Width = std::max(info.width >> level, 1u);
	desc->Height = std::max(info.height >> level, 1u);
}

void __stdcall D3DSurface_GetDesc(XPixelContainer * surface, XSurfaceDesc * desc) { Describe(surface, 0, desc); }

HRESULT __stdcall D3DTexture_GetLevelDesc(XPixelContainer * texture, UINT level, XSurfaceDesc * desc) {
	Describe(texture, level, desc);
	return S_OK;
}

static void LockLevel(XPixelContainer * t, UINT face, UINT level, XLockedRect * locked, const RECT * rect) {
	XTextureInfo info = XDecodeTexture(t);
	locked->Pitch = XLevelPitch(info, level);
	BYTE * bits = (BYTE *)t->Data + XLevelOffset(info, face, level);
	if (rect && info.linear) bits += rect->top * locked->Pitch + rect->left * XBitsPerPixel(info.format) / 8;
	locked->pBits = bits;
	HostTextureTouched(t->Data);
}

void __stdcall D3DSurface_LockRect(XPixelContainer * surface, XLockedRect * locked, const RECT * rect, DWORD) {
	LockLevel(surface, 0, 0, locked, rect);
}

void __stdcall D3DTexture_LockRect(XPixelContainer * texture, UINT level, XLockedRect * locked, const RECT * rect, DWORD) {
	LockLevel(texture, 0, level, locked, rect);
}

void __stdcall D3DVolumeTexture_LockBox(XPixelContainer * texture, UINT level, XLockedBox * locked, const void *, DWORD) {
	XTextureInfo info = XDecodeTexture(texture);
	locked->RowPitch = XLevelPitch(info, level);
	locked->SlicePitch = locked->RowPitch * std::max(info.height >> level, 1u);
	locked->pBits = (BYTE *)texture->Data + XLevelOffset(info, 0, level);
	HostTextureTouched(texture->Data);
}

void __stdcall XGSetSurfaceHeader(UINT width, UINT height, DWORD format, XPixelContainer * surface, UINT offset, UINT pitch) {
	surface->Common = 1 | XCOMMON_SURFACE;
	surface->Data = offset;
	surface->Lock = 0;
	EncodeTexture(surface, width, height, 1, 1, format, pitch);
}

void __stdcall XGSetVertexBufferHeader(UINT, DWORD, DWORD, DWORD, XResource * buffer, UINT data) {
	buffer->Common = 1 | XCOMMON_VERTEXBUFFER;
	buffer->Data = data;
	buffer->Lock = 0;
}

void __stdcall XGSetIndexBufferHeader(UINT, DWORD, DWORD, DWORD, XResource * buffer, UINT data) {
	buffer->Common = 1 | XCOMMON_INDEXBUFFER;
	buffer->Data = data;
	buffer->Lock = 0;
}

}  // extern "C"

static void(__cdecl * volatile s_vblankCallback)(XVBlankData *);
static volatile DWORD s_vblankCount, s_swapCount;
static LARGE_INTEGER s_frequency, s_start;

static double Seconds() {
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	return double(now.QuadPart - s_start.QuadPart) / s_frequency.QuadPart;
}

double HostSeconds() { return Seconds(); }
double g_spent[SPENT_KINDS];
unsigned g_spentCount[SPENT_KINDS];
// since the last fps log line; cached: draws from the geometry cache
static struct { unsigned long long draws, vertices, indices, cached, culled; } s_stats;
// JSRF_SLOW=ms: logs every frame whose work took longer: draws, cached draws, newly cached geometry and where the
// time went
static const double s_slow = getenv("JSRF_SLOW") ? atof(getenv("JSRF_SLOW")) / 1000 : 0;
static struct { unsigned draws, kept, made, streamed; double draw, watch, first, last, gap; ULONG64 cycles, clock, ranAtFirst, clockAtFirst; } s_frameStats;
static void GeometryFrame();
static size_t GeometryKept();

constexpr double REFRESH = 59.94;

// Sleeps to within a millisecond, then spins. A variable refresh display shows frames as they come, so they must
// leave on time. Without spin it only sleeps, for the threads that can be a little late.
static void WaitUntil(double time, bool spin = true) {
	static thread_local HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
	                                                          TIMER_ALL_ACCESS);
	for (;;) {
		double left = time - Seconds();
		if (left <= 0) break;
		if (left > (spin ? 0.0015 : 0) && timer) {
			LARGE_INTEGER due;
			due.QuadPart = -(LONGLONG)((spin ? left - 0.001 : left) * 1e7) - 1;
			SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
			WaitForSingleObject(timer, INFINITE);
		} else if (left > 0.002 || !spin) {
			Sleep(1);
		} else {
			YieldProcessor();
		}
	}
}

// Vblanks pause while the app is in the background (Android), or CRI's stall check stops the music after 5 s.
static HANDLE FrontEvent() {
	static HANDLE front = CreateEventA(nullptr, TRUE, TRUE, nullptr);
	return front;
}

void HostInFront(bool front) {
	if (front) SetEvent(FrontEvent());
	else ResetEvent(FrontEvent());
}

static void WaitInFront() { WaitForSingleObject(FrontEvent(), INFINITE); }

static unsigned __stdcall VBlankThread(void *) {
	for (;;) {
		double next = (floor(Seconds() * REFRESH) + 1) / REFRESH;
		WaitUntil(next, false);
		WaitInFront();
		s_vblankCount = s_vblankCount + 1;
		auto callback = s_vblankCallback;
		if (callback) {
			XVBlankData data = { s_vblankCount, s_swapCount, 0 };
			callback(&data);
		}
	}
}

static void SavePng(gpu::Texture * texture, const wchar_t * path) {
	std::vector<uint8_t> bgra;
	UINT width, height;
	if (!g_gpu->Read(texture, bgra, width, height)) return;
	std::vector<BYTE> rgb((size_t)width * height * 3);
	for (size_t i = 0; i < (size_t)width * height; i++) {
		// BGRA to BGR
		rgb[i * 3] = bgra[i * 4];
		rgb[i * 3 + 1] = bgra[i * 4 + 1];
		rgb[i * 3 + 2] = bgra[i * 4 + 2];
	}
	if (!HostPngSave(path, rgb.data(), width, height, false)) HostLog("could not save %ls", path);
}

// F12 and Report a Problem in the settings write a report to reports\ next to the executable: reportNNN.png, and
// reportNNN.txt with the settings, the log and every draw of the next frame (see DumpDraw).
static FILE * s_report;
static long s_reportFrame = -1;
static wchar_t s_reportPath[MAX_PATH];
static bool s_reportAsked, s_reportSaved;   // from the settings, which are hidden until it's written
static long s_askedFrame;

void HostReport() {
	s_reportAsked = true;
	s_askedFrame = (long)s_swapCount;
}
extern "C" int HostReporting(void) { return s_reportAsked; }
void HostReportText(char * text, int size) { snprintf(text, size, s_reportSaved ? "%ls saved" : "", wcsrchr(s_reportPath, L'\\') + 1); }

static const char * PlaceName(int place);

// Called at the end of each frame, before the swap count increases
static void ReportFrameEnd(gpu::Texture * texture) {
	if (s_report && (long)s_swapCount == s_reportFrame) {
		fprintf(s_report, "\n-- end of frame %ld\n", s_reportFrame);
		fclose(s_report);
		s_report = nullptr;
		HostLog("report saved: %ls.png and .txt", s_reportPath);
		MessageBeep(MB_OK);
		s_reportSaved = true;
		if (s_reportAsked) HostShowReport(s_reportPath);
		s_reportAsked = false;
	}
	extern double HostGameSeconds();
	extern double HostTestTime(const char * text);
	// JSRF_REPORT=s1,s2,...: reports at those seconds after start. "p1.5": 1.5 s after play begins on the game's
	// clock.
	if (const char * at = getenv("JSRF_REPORT")) {
		static int done;
		int index = 0;
		for (const char * p = at; p; p = strchr(p, ','), p = p ? p + 1 : p, index++)
			if (index == done && (*p == 'p' ? HostGameSeconds() >= HostTestTime(p) : Seconds() >= atof(p))) {
				g_dumpRequested = true;
				done++;
				break;
			}
	}
	if (s_reportAsked && (long)s_swapCount == s_askedFrame + 1) g_dumpRequested = true;   // the first without the settings
	if (!g_dumpRequested || s_report) return;
	g_dumpRequested = false;
	wchar_t folder[MAX_PATH];
	GetModuleFileNameW(nullptr, folder, MAX_PATH);
	*(wcsrchr(folder, L'\\') + 1) = 0;
	wcscat_s(folder, L"reports");
	CreateDirectoryW(folder, nullptr);
	for (int n = 0; n < 1000; n++) {
		swprintf_s(s_reportPath, L"%ls\\report%03d", folder, n);
		if (GetFileAttributesW((std::wstring(s_reportPath) + L".txt").c_str()) == INVALID_FILE_ATTRIBUTES) break;
	}
	s_report = _wfopen((std::wstring(s_reportPath) + L".txt").c_str(), L"w");
	if (!s_report) {
		s_reportAsked = false;
		return;
	}
	SavePng(texture, (std::wstring(s_reportPath) + L".png").c_str());   // this frame: the next is drawn without low snow (DrawKept)
	s_reportFrame = (long)s_swapCount + 1;
	SYSTEMTIME now;
	GetLocalTime(&now);
	fprintf(s_report, "Jet2 report, %04d-%02d-%02d %02d:%02d:%02d, frame %ld\n", now.wYear, now.wMonth, now.wDay, now.wHour,
	        now.wMinute, now.wSecond, s_reportFrame);
	fprintf(s_report, "window %dx%d%s, widescreen %d (2D scale %.4f), logic %d Hz, \n",
	        g_options.width, g_options.height, g_options.fullscreen ? " fullscreen" : "", g_options.widescreen, s_wideScale,
	        g_options.logic);
	fprintf(s_report, "in play (the HUD keeps to the edges): %s\n", s_menu ? "no, 2D stays 4:3" : "yes");
	{
		// the first player's position
		float f[5];
		int i[5];
		if (HostPlayerState(f, i))
			fprintf(s_report, "player %.2f %.2f %.2f angle %d (at %.2f,%.2f,%.2f,%d)\n", f[0], f[1], f[2], i[1],
			        f[0], f[1], f[2], i[1]);
	}
	fprintf(s_report, "\n-- the log\n");
	HostLogCopy(s_report);
	fprintf(s_report, "\n-- draws of frame %ld: address, x and y on the 640x480 screen (-1 for 3D)\n", s_reportFrame);
}

double HostGameSeconds();
static bool s_shotNow;   // take a shot of this frame (the last one, at JSRF_EXIT)
void HostShotNow() { s_shotNow = true; }

double HostTestTime(const char * text);

// JSRF_CAPTURE="p1,p4": writes every frame between two game times (as in JSRF_EXIT) to capture.bin: width and height
// (32-bit), then each frame's BGRA pixels, top row first. A fast run draws every tick.
static void Capture(gpu::Texture * texture) {
	static const char * range = getenv("JSRF_CAPTURE");
	static FILE * file;
	if (!range) return;
	const char * comma = strchr(range, ',');
	double now = HostGameSeconds();
	if (!comma || now < HostTestTime(range) || now >= HostTestTime(comma + 1)) return;
	std::vector<uint8_t> pixels;
	UINT width, height;
	if (!g_gpu->Read(texture, pixels, width, height)) return;
	if (!file) {
		if (!(file = fopen("capture.bin", "wb"))) { range = nullptr; return; }
		UINT size[2] = { width, height };
		fwrite(size, sizeof size, 1, file);
	}
	fwrite(pixels.data(), 1, pixels.size(), file);
	fflush(file);
}

// F10 writes the next BURST frames to reports/burstNNN.bin: width, height and count (32-bit), then each frame's BGRA
// pixels, top row first. Written at the end, to be the frames the player saw.
volatile bool g_burstRequested;
static void Burst(gpu::Texture * texture) {
	enum { BURST = 90 };
	static std::vector<std::vector<uint8_t>> frames;
	static UINT width, height;
	// JSRF_BURST=seconds: F10 at that game time
	static const char * at = getenv("JSRF_BURST");
	if (at && HostGameSeconds() >= atof(at)) at = nullptr, g_burstRequested = true;
	if (g_burstRequested && frames.empty()) frames.reserve(BURST);
	if (!g_burstRequested) return;
	frames.emplace_back();
	if (!g_gpu->Read(texture, frames.back(), width, height)) frames.pop_back();
	if (frames.size() < BURST) return;
	g_burstRequested = false;
	wchar_t folder[MAX_PATH], path[MAX_PATH];
	GetModuleFileNameW(nullptr, folder, MAX_PATH);
	*(wcsrchr(folder, L'\\') + 1) = 0;
	wcscat_s(folder, L"reports");
	CreateDirectoryW(folder, nullptr);
	for (int n = 0; n < 1000; n++) {
		swprintf_s(path, L"%ls\\burst%03d.bin", folder, n);
		if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) break;
	}
	if (FILE * file = _wfopen(path, L"wb")) {
		UINT head[3] = { width, height, (UINT)frames.size() };
		fwrite(head, sizeof head, 1, file);
		for (auto & frame : frames) fwrite(frame.data(), 1, frame.size(), file);
		fclose(file);
		HostLog("burst saved: %ls", path);
		MessageBeep(MB_OK);
	}
	frames.clear();
	frames.shrink_to_fit();
}

// JSRF_SHOT=n saves the picture every n seconds of the game's clock as shotNNN.bmp.
static void Screenshot(gpu::Texture * texture) {
	ReportFrameEnd(texture);
	Burst(texture);
	Capture(texture);
	static double every = -1, next;
	static int number;
	if (every < 0) {
		const char * value = getenv("JSRF_SHOT");
		every = value ? atof(value) : 0;
		next = every;
	}
	if (!s_shotNow && (!every || HostGameSeconds() < next)) return;
	s_shotNow = false;
	if (every) next = HostGameSeconds() + every;
	std::vector<uint8_t> pixels;
	UINT width, height;
	if (!g_gpu->Read(texture, pixels, width, height)) return;
	char name[32];
	snprintf(name, sizeof name, "shot%03d.bmp", number++);
	if (FILE * file = fopen(name, "wb")) {
		BITMAPFILEHEADER head = { 0x4D42 };
		BITMAPINFOHEADER info = { sizeof info, (LONG)width, -(LONG)height, 1, 32 };
		head.bfOffBits = sizeof head + sizeof info;
		head.bfSize = head.bfOffBits + width * height * 4;
		fwrite(&head, sizeof head, 1, file);
		fwrite(&info, sizeof info, 1, file);
		fwrite(pixels.data(), 1, pixels.size(), file);
		fclose(file);
	}
}

static HANDLE s_gameThread;
static volatile DWORD s_lastPresent;

// Called while the game waits on purpose for the other players (host/net.cpp)
void HostKeepAlive() { s_lastPresent = GetTickCount(); }

static unsigned __stdcall Watchdog(void *) {
	for (int reports = 0; reports < 3;) {
		Sleep(1000);
		if (GetTickCount() - s_lastPresent > 8000) {
			HostLog("no frame for 8 seconds:");
			HostDumpThread(s_gameThread);
			HostDumpOtherThreads();
			s_lastPresent = GetTickCount();
			reports++;
		}
	}
	return 0;
}

// Fullscreen is a borderless window and never changes the display mode. The swap chain has the monitor's proportions
// with the picture centred at the chosen resolution, and Windows scales it up (DXGI_SCALING_STRETCH).

void HostResizeWindow();
void HostSaveDisplayOptions();
void HostMonitorSize(int & width, int & height);   // host/window.cpp
int HostRefreshRate();   // host/sdlwindow.cpp
static void ApplyDisplaySettings();

static void OutputSize(UINT & width, UINT & height) {
	width = (UINT)g_options.width;
	height = (UINT)g_options.height;
	if (!g_options.fullscreen) return;
	int mw, mh;
	HostMonitorSize(mw, mh);
	if (mw <= 0 || mh <= 0) return;
	if ((double)mw / mh > (double)width / height) width = (UINT)((double)height * mw / mh + 0.5);
	else height = (UINT)((double)width * mh / mw + 0.5);
}
void HostFinishDrawing() { if (g_gpu) g_gpu->Finish(); }

static UINT OutputWidth() { UINT w, h; OutputSize(w, h); return w; }
static UINT OutputHeight() { UINT w, h; OutputSize(w, h); return h; }

static void ResizeSwapBuffers() { g_gpu->Resize(OutputWidth(), OutputHeight()); }

// The game's clock is its tick count over the tick rate. Scripted input, screenshots and the exit use it, so tests
// run the same at any speed. JSRF_EXIT=s: exits at that game time ("p5": 5 s after play begins, "m5": after the Load
// Game menu comes up).
static unsigned long s_ticks;
static bool s_ticked;   // HostSkipDraw counted this frame's tick (the port's ActMan), else Present does
static double s_playStart = -1;   // game clock when play first began (HostPlaying), or -1
#ifdef JET2_TESTS
#include "speed.inc"
#else
static bool s_fast;
static const int s_fastTimes = 0;
#endif

double HostGameSeconds() { return s_ticks / (double)g_options.logic; }
unsigned long HostTicks() { return s_ticks; }   // game logic ticks so far
// The number of the frame being drawn. Frames drawn unseen count too, or an overlay that draws once a frame takes the
// next one for the same.
static unsigned long s_drawings;
extern "C" unsigned long HostFrameNumber(void) { return s_drawings; }

static double s_next;   // when the next game frame is due on screen, one logic tick after the last
// The picture is this many seconds behind its song: hurry until the next 60 Hz frame, which asks again if it still is
static unsigned long s_hurryUntil;
void HostCatchUp(double late) {
	s_next = std::min(s_next, Seconds() - late);
	s_hurryUntil = s_ticks + g_options.logic / 60;
}

// The update rate changed in play (host/window.cpp). Applied at the end of a 60 Hz frame, scaling the tick count to
// keep HostGameSeconds continuous.
static int s_newTickRate;
void HostSetTickRate(int rate) { s_newTickRate = rate; }
int HostPendingTickRate() { return s_newTickRate ? s_newTickRate : g_options.logic; }
static void ApplyTickRate() {
	int per = g_options.logic / 60;
	if (!s_newTickRate || s_ticks % per) return;
	if (s_newTickRate != g_options.logic) {
		s_ticks = s_ticks / per * (s_newTickRate / 60);
		g_options.logic = s_newTickRate;
		s_next = Seconds();
		HostLog("update rate %d Hz", g_options.logic);
	}
	s_newTickRate = 0;
}
extern "C" int HostFast(void) { return s_fast; }
// The player takes over from a replay (host/inputlog.cpp): back to real speed
void HostFastOff() { s_fast = false; }

// Parses a test time in seconds of the game's clock: "12", "p2" (after play began) or "m1.5" (after the Load Game
// menu came up). Huge if the mark hasn't come yet.
extern "C" double HostLoadMenuSeconds(void);
double HostTestTime(const char * text) {
	if (*text != 'p' && *text != 'm') return atof(text);
	double mark = *text == 'p' ? s_playStart : HostLoadMenuSeconds();
	return mark < 0 ? 1e30 : mark + atof(text + 1);
}

// JSRF_TRACE=1: writes the first player's state to trace.txt after each 60 Hz frame of play, to compare builds and
// update rates. 2: after every tick.
extern "C" int HostTraceOn(void) { static int on = getenv("JSRF_TRACE") && atoi(getenv("JSRF_TRACE")); return on; }
static void Trace(unsigned long ticks) {
	static FILE * file = getenv("JSRF_TRACE") && atoi(getenv("JSRF_TRACE")) ? fopen("trace.txt", "w") : nullptr;
	static const bool everyTick = file && atoi(getenv("JSRF_TRACE")) == 2;   // one line per tick, numbered in ticks
	int per = everyTick ? 1 : g_options.logic / 60;
	if (!file || s_playStart < 0 || ticks % per) return;
	long frame = (long)(ticks / per) - (long)(s_playStart * (everyTick ? g_options.logic : 60) + 0.5);
	float f[5];
	int i[5];
	if (!HostPlayerState(f, i)) return;
	fprintf(file, "%ld %.9g %.9g %.9g %.9g %.9g %d %d %d %d %08X\n", frame, f[0], f[1], f[2], f[3], f[4], i[0], i[1],
	        i[2], i[3], (unsigned)i[4]);
}

// Hashes the game's state after each 60 Hz frame. Network sessions compare it (host/net.cpp). JSRF_HASHLOG=file logs
// each hash with its parts, to find where two runs diverge.
int HostFlowState();   // host/start.cpp
static void StateHash(unsigned long ticks) {
	static FILE * file = getenv("JSRF_HASHLOG") ? fopen(getenv("JSRF_HASHLOG"), "w") : nullptr;
	void HostDumpGlobals(unsigned long tick);
	HostDumpGlobals(ticks);
	if ((!file && !net::Session()) || ticks % (g_options.logic / 60)) return;
	unsigned parts[6] = {};
	unsigned hash = HostStateHash(parts);
	if (file) {
		fprintf(file, "%lu %08X random %08X globals %08X players %08X actions %u flow %d\n", ticks, hash, parts[0], parts[1],
		        parts[2], parts[3], HostFlowState());
		if (ticks % 600 == 0) fflush(file);
	}
	net::Checkpoint(ticks, hash);
}

void InputLogFrame();
void HostLogWhere();   // host/start.cpp
void HostDiscordFrame();   // host/discord.cpp
void HostSyncFrame();      // host/sync.cpp
void HostFrameRecord();
void HostSpecsFrame(double now, double work);   // host/specs.cpp
extern "C" int HostPlayerCans(int n);
extern "C" int HostPlayerPlace(const float * at, int angleY);
extern "C" void HostGraphicsChange(int item, int direction);   // host/window.cpp
void HostCrashTest(const char * how);
static void TestFrame() {
	// JSRF_CRASH=how: crashes that way once play begins (host/log.cpp, HostCrashTest)
	static const char * crashHow = getenv("JSRF_CRASH");
	if (crashHow && s_playStart >= 0 && HostGameSeconds() > s_playStart + 1) HostCrashTest(crashHow);
#ifdef JET2_TESTS
#include "frame.inc"
#endif
	if (s_playStart < 0 && !s_menu) {
		// round up to a whole 60 Hz frame, to put test times on the same ticks at every update rate
		unsigned long per = g_options.logic / 60;
		s_playStart = (s_ticks + per - 1) / per * per / (double)g_options.logic;
		HostLog("play at %.2f s", s_playStart);
	}
	// JSRF_SETTING="9,1@p2": changes a pause screen graphics setting once at that time (HostGraphicsChange's item,
	// direction)
	static const char * setting = getenv("JSRF_SETTING");
	if (setting && strchr(setting, '@') && HostGameSeconds() >= HostTestTime(strchr(setting, '@') + 1)) {
		int item = 0, direction = 1;
		sscanf(setting, "%d,%d", &item, &direction);
		HostGraphicsChange(item, direction);
		setting = nullptr;
	}
	// JSRF_EXIT="p8,60": whichever time comes first
	static const char * exitAt = getenv("JSRF_EXIT");
	static bool lastShot;
	bool due = false;
	for (const char * p = exitAt; p && *p; p = strchr(p, ','), p = p ? p + 1 : p)
		due |= HostGameSeconds() >= HostTestTime(p);
	if (due) {
		// with JSRF_SHOT, take a last shot of the next frame first
		if (getenv("JSRF_SHOT") && !lastShot) {
			lastShot = s_shotNow = true;
			return;
		}
		HostLog("exit at %.2f s (JSRF_EXIT)", HostGameSeconds());
		HostNetCancel();
		HostLogEnded("JSRF_EXIT");
		fflush(nullptr);
		TerminateProcess(GetCurrentProcess(), 0);
	}
}


// Whether to run this tick's logic without drawing it, when drawing is more than a tick behind. Shows at least 30
// frames a second.
extern "C" int HostSkipDraw(void) {
	static int skipped;
	s_unseen = false;
	// every tick, drawn or not, or a hitch at boot can send a test into the intros
	HostSkipToMission();
	HostScriptTick();   // host/script.cpp: one step of the test script
	Trace(s_ticks);
	StateHash(s_ticks);
	s_ticks++;
	s_ticked = true;
	ApplyTickRate();
	// Network sessions draw every tick, because drawing decides what a player can touch (below). A slow machine slows
	// everyone down instead.
	if (!s_device || s_fast || net::Session()) return 0;
	// Always draw one tick of every 60 Hz frame, unseen when late. Stage objects, pickups and doors only collide if the
	// previous frame drew them, so players would fall through the ground.
	static bool drawn;
	int per = g_options.logic / 60, phase = (int)((s_ticks - 1) % per);
	if (phase == 0) drawn = false;
	double period = 1.0 / (REFRESH * g_options.logic / 60), now = Seconds();
	if (now > s_next + period && skipped + 1 < g_options.logic / 30) {
		skipped++;
		s_unseen = phase == per - 1 && !drawn;
		if (s_unseen) return 0;
		s_next += period;   // normally done in Present
		return 1;
	}
	// Frame rate limit: draw when the next frame is due on the game's clock, and at least once per 60 Hz frame
	static double shownUntil;
	double tick = s_ticks * period;
	int limit = g_options.fpsLimit;
#ifdef __ANDROID__
	// no more than the screen shows, except while loading
	const int shown = s_menu ? 0 : HostRefreshRate();
	if (shown >= 60 && (!limit || limit > shown)) limit = shown;
#endif
	if (limit && limit < g_options.logic) {
		double frame = 1.0 / limit;
		if (shownUntil > tick + frame || shownUntil < tick - 4 * frame) shownUntil = tick;   // the clock or the limit changed
		if (tick < shownUntil && !(per > 1 && phase == per - 1 && !drawn)) {
			s_next += period;
			return 1;
		}
		shownUntil += frame;
	}
	skipped = 0;
	drawn = true;
	return 0;
}

// Updates the window title twice a second: frame rate, 1% lows over two seconds, render size and update rate
static void WindowTitle(double now, double interval) {
	static std::vector<double> intervals;   // last two seconds, oldest first
	static std::vector<double> times;
	static double lastTitle;
	intervals.push_back(interval);
	times.push_back(now);
	size_t old = 0;
	while (old < times.size() && times[old] < now - 2) old++;
	intervals.erase(intervals.begin(), intervals.begin() + old);
	times.erase(times.begin(), times.begin() + old);
	if (now - lastTitle < 0.5 || !g_window) return;
	lastTitle = now;
	size_t recent = 0;
	for (double t : times) recent += t >= now - 0.5;
	std::vector<double> sorted = intervals;
	size_t slowest = sorted.size() / 100;
	std::nth_element(sorted.begin(), sorted.begin() + slowest, sorted.end(), std::greater<double>());
	double low = sorted[slowest] > 0 ? 1 / sorted[slowest] : 0;
	Target * back = ColourTarget(s_backSurface);
	char title[160];
	snprintf(title, sizeof title, "Jet2 - %.0f fps (1%% low %.0f) - %ux%u - %d Hz update - %s", recent / 0.5, low,
	         back->hostWidth, back->hostHeight, g_options.logic, g_gpu->Name());
	HostWindowTitle(title);
}

static void NextScene();

// HDR. The game draws 8 bits per colour, so neon is no brighter than a white wall. With jsrf.ini "hdr=1" the targets
// are 16-bit floats, light textures are drawn at glow.h's nits, and HdrEndScene adds a glow around them. The game's
// white is "paperwhite", in nits, and doesn't change the lights.
//
// Pixel values stay in the game's gamma (2.2) so its blends look the same. HdrPicture converts them to light, then to
// HDR10 (BT.2020, PQ) for the window.
//
// JSRF_HDR=1 tests the float targets on a display without HDR, clamped to white. JSRF_HDRVIEW=1: screenshots are
// grey, with anything brighter than white in green to red and anything below black in purple. JSRF_HDRVIEW=2:
// screenshots have white at half, with the lights above it.
//
// jsrf.ini "hdrpeak" (HDR Peak in the pause menu) is the brightest the display can show, in nits. 0 uses what the
// display reports, which is often too high. HdrPicture fits brighter light under the peak with the BT.2390 curve,
// applied to a pixel's largest channel to keep its colour.
//
// For PEAK_PATTERN_SECONDS after the peak changes, HdrPicture draws a calibration pattern: a 10000-nit square with a
// square at the chosen peak inside it. The right peak is the lowest one where the two look the same.
//
// Device::SetHdrMetadata tells the display the brightest light in the picture, for its own tone mapping.
static float s_hdrPeak = 1000;   // display peak in nits, chosen or reported by the display
static float s_hdrAuto = 1000;   // peak reported by the display
static int s_hdrShowing = -1;    // the pause setting selected this frame (HostGraphicsShowing), or -1
static const double PEAK_PATTERN_SECONDS = 4.0;
static std::chrono::steady_clock::time_point s_peakChanged;
static bool s_peakChangedAny;

// Shows the calibration pattern for a while (host/window.cpp)
void HostHdrPeakChanged() {
	s_peakChanged = std::chrono::steady_clock::now();
	s_peakChangedAny = true;
}

static bool PeakPatternShown() {
	if (s_hdrShowing != 16 || !s_peakChangedAny) return false;
	return std::chrono::duration<double>(std::chrono::steady_clock::now() - s_peakChanged).count() < PEAK_PATTERN_SECONDS;
}

// Called every frame the settings are drawn, for the calibration pattern. Present resets it, so the pattern goes away
// with the settings.
extern "C" void HostGraphicsShowing(int item) { s_hdrShowing = item; }
float HostHdrPeak() { return s_hdrPeak; }

static void ForgetColourTargets() {
	std::vector<size_t> all;
	for (auto & target : s_colourTargets) all.push_back(target.first);
	for (size_t data : all) ForgetTargets(data);
}

static gpu::Texture * s_hdrPicture, * s_hdrView;
static UINT s_hdrPictureWidth, s_hdrPictureHeight;
static bool s_hdrPicture10;

// Scene and desktop white, in nits
static float s_hdrWhite = 200, s_hdrDesktop = 200;

// Updates the peak and the HDR10 metadata. Runs every frame because a Mac's peak changes with its brightness.
static void HdrSettle() {
	float peak = 0;
	// Linux reports 10000 for displays that don't say
	if (s_hdr10 && gpu::DisplayHdr(g_window, &peak, &s_hdrDesktop)) s_hdrAuto = peak >= 1 && peak < 9900 ? peak : 1000;
	s_hdrPeak = g_options.hdrPeak > 0 ? (float)g_options.hdrPeak : s_hdrAuto;
	s_hdrWhite = (float)g_options.paperWhite;
	if (s_hdr10 && g_gpu->HdrLinear()) s_hdrPeak = std::min(s_hdrPeak, s_hdrAuto);
	static float said;
	if (s_hdr10 && (s_hdrPeak > said * 1.3f || s_hdrPeak < said / 1.3f)) {
		said = s_hdrPeak;
		HostLog("hdr: the peak is now %.0f nits, the scene's white %.0f, the desktop's %.0f", s_hdrPeak, s_hdrWhite, s_hdrDesktop);
	}
	static float sentPeak, sentAverage;
	if (!s_hdr10) {
		sentPeak = sentAverage = 0;
		return;
	}
	float average = std::min(s_hdrPeak, s_hdrWhite);
	if (sentPeak == s_hdrPeak && sentAverage == average) return;
	sentPeak = s_hdrPeak;
	sentAverage = average;
	g_gpu->SetHdrMetadata(s_hdrPeak, average);
}

// In nits: the chosen one, or the scene's
static float HdrUiWhite() { return g_options.hdrUiWhite ? (float)g_options.hdrUiWhite : s_hdrWhite; }

// Called when the peak or white setting changes
void HostHdrChanged() {
	if (g_gpu) HdrSettle();
}

// Called after the settings or the window changed. Remakes the window's buffers and the targets.
static void UpdateHdr() {
	static const bool forced = getenv("JSRF_HDR") && atoi(getenv("JSRF_HDR"));
	bool wanted = g_options.hdr;
	bool was = s_hdr;
	s_hdr10 = g_gpu->SetHdr(wanted);
	s_hdr = s_hdr10 || forced;
	HdrSettle();
	static int said = -1;
	if (said != (int)s_hdr10 + 2 * (int)wanted) {
		said = (int)s_hdr10 + 2 * (int)wanted;
		if (s_hdr10) HostLog("hdr: HDR10, white at %.0f nits, the display's peak %.0f nits, the peak used %.0f nits", s_hdrWhite, s_hdrAuto, s_hdrPeak);
		else if (wanted) HostLog("hdr: the display is not in HDR mode (Use HDR is off in Windows, or it isn't supported)");
	}
	if (s_hdr != was) ForgetColourTargets();
}

// Draws the picture on a triangle over the whole target
static void DrawOver(gpu::Texture * to, UINT width, UINT height, gpu::Texture * from, gpu::Shader * ps, const float constants[],
                     UINT constantBytes = 16, bool add = false, gpu::Texture * second = nullptr, gpu::Texture * third = nullptr, gpu::Texture * fourth = nullptr, uint8_t spent = 0, gpu::Texture * depth = nullptr) {
	static gpu::Shader * vs;
	if (!vs) {
		static const char vertex[] =
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"V2P main(uint id : SV_VertexID) {\n"
			"  V2P o; o.uv = float2((id << 1) & 2, id & 2); o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o; }\n";
		vs = g_gpu->CreateShader(gpu::STAGE_VERTEX, vertex, 0);
	}
	if (!vs || !ps) return;
	static const uint32_t indices[3] = { 0, 1, 2 };
	gpu::Draw d;
	memset(&d, 0, sizeof d);
	d.colour = to;
	d.depth = depth;
	d.textures[0] = from;
	d.textures[1] = second;
	d.textures[2] = third;
	d.textures[3] = fourth;
	for (gpu::Sampler & s : d.samplers) {
		s.minLinear = s.magLinear = 1;
		s.address[0] = s.address[1] = s.address[2] = gpu::ADDRESS_CLAMP;
		s.maxAnisotropy = 1;
	}
	d.viewport[2] = (float)width;
	d.viewport[3] = (float)height;
	d.scissor = { 0, 0, (LONG)width, (LONG)height };
	d.vertexShader = vs;
	d.pixelShader = ps;
	d.state.writeMask = 15;
	if (add) {
		d.state.blendEnable = 1;
		d.state.srcColour = d.state.dstColour = d.state.srcAlpha = d.state.dstAlpha = gpu::BLEND_ONE;
	}
	d.state.depthFunc = 7;
	d.state.stencilFunc = 7;
	d.state.topology = gpu::TOPOLOGY_TRIANGLES;
	d.vertexConstants = d.pixelConstants = constants;
	d.vertexConstantBytes = d.pixelConstantBytes = constantBytes;
	d.indices = indices;
	d.indexCount = 3;
	d.whole = !add;
	d.spent = spent;
	g_gpu->Submit(d);
}

// The BT.2390 EETF, for light brighter than the display can show. srcMax is the brightest light, at least the peak
// and at most 10000 nits. If it equals the peak nothing is mapped. In PQ, as a share of srcMax: values below the knee
// KS = 1.5 maxLum - 0.5 stay the same, and a Hermite curve takes the rest from KS to maxLum.
struct HdrTone {
	float srcMax, srcPq, maxLum, knee;
	bool on;
};

static float PqOf(float nits) {   // SMPTE ST 2084's inverse EOTF: nits to 0..1
	float y = powf(std::max(nits, 0.0f) / 10000, 0.1593017578125f);
	return powf((0.8359375f + 18.8515625f * y) / (1 + 18.6875f * y), 78.84375f);
}

static HdrTone HdrToneFor(float peak) {
	HdrTone t;
	t.srcMax = std::min(std::max(GLOW_MOST, peak), 10000.0f);
	t.on = t.srcMax > peak;
	t.srcPq = PqOf(t.srcMax);
	t.maxLum = PqOf(peak) / t.srcPq;
	t.knee = 1.5f * t.maxLum - 0.5f;
	return t;
}

// Colour matrices for HdrPicture's shader: the source's RGB to XYZ to BT.2020, all with D65 white (0.3127, 0.3290).
// Primaries (x, y):
//     BT.2020  R (0.708, 0.292)  G (0.170, 0.797)  B (0.131, 0.046)
//     BT.709   R (0.640, 0.330)  G (0.300, 0.600)  B (0.150, 0.060)
//     DCI-P3   R (0.680, 0.320)  G (0.265, 0.690)  B (0.150, 0.060)

// The picture for the window, at the window's size (supersampling is averaged down): HDR10, or 8 bits clamped to white
// without an HDR display.
// k[0]: HUD white, peak, srcMax (all nits), srcMax in PQ
// k[1]: maxLum, knee, scene white / HUD white, 1 if mapping is on
// k[2]: half sizes of the pattern's squares in pixels, the inner one's PQ value, 1 if the pattern is shown
// k[3]: centre of the pattern
static gpu::Texture * HdrPicture(gpu::Texture * back) {
	static gpu::Shader * hdr10, * clamped;
	if (!hdr10) {
		static const char head[] =
			"Texture2D t : register(t0); SamplerState s : register(s0);\n"
			"cbuffer K : register(b1) { float4 k[4]; };\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"float4 main(V2P i) : SV_Target {\n"
			"  float3 c = max(t.Sample(s, i.uv).rgb, 0);\n";
		static const std::string to10 = std::string(
			// PQ (SMPTE ST 2084) and its inverse, and a 0..1 hash for the dither
			"Texture2D t : register(t0); SamplerState s : register(s0);\n"
			"cbuffer K : register(b1) { float4 k[4]; };\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"float3 Pq(float3 nits) {\n"
			"  float3 y = pow(max(nits, 0) / 10000, 0.1593017578125);\n"
			"  return pow((0.8359375 + 18.8515625 * y) / (1 + 18.6875 * y), 78.84375); }\n"
			"float PqInverse(float e) {\n"
			"  float p = pow(max(e, 0), 1 / 78.84375);\n"
			"  return 10000 * pow(max(p - 0.8359375, 0) / (18.8515625 - 18.6875 * p), 1 / 0.1593017578125); }\n"
			"float Hash(uint x) {\n"
			"  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;\n"
			"  return (x >> 8) * (1.0 / 16777216.0); }\n"
			"float4 main(V2P i) : SV_Target {\n"
			// calibration pattern: raw PQ, no mapping or dither
			"  if (k[2].w > 0) {\n"
			"    float2 d = abs(i.pos.xy - k[3].xy);\n"
			"    float e = max(d.x, d.y);\n"
			"    if (e < k[2].y) return k[3].z > 0 ? k[0].y / k[3].z : k[2].z;\n"
			"    if (e < k[2].x) return k[3].z > 0 ? 10000 / k[3].z : 1;\n"
			"  }\n"
			"  float3 c = max(t.Sample(s, i.uv).rgb, 0);\n"
			// game values (gamma 2.2) to light in nits
			"  float3 l = pow(c, 2.2) * k[0].x;\n"
			// BT.709 to BT.2020. Anything brighter than the scene's white is treated as DCI-P3, for purer light
			// colours.
			"  float3 paint = float3(dot(l, float3(0.627404, 0.329283, 0.043313)), dot(l, float3(0.069097, 0.919541, 0.011362)),\n"
			"                        dot(l, float3(0.016391, 0.088013, 0.895595)));\n"
			"  float3 lamp = max(float3(dot(l, float3(0.753833, 0.198597, 0.047570)), dot(l, float3(0.045744, 0.941777, 0.012479)),\n"
			"                           dot(l, float3(-0.001210, 0.017602, 0.983609))), 0);\n"
			"  l = lerp(paint, lamp, saturate(max(l.r, max(l.g, l.b)) / (k[0].x * k[1].z) - 1));\n"
			// BT.2390 on the largest component, in PQ relative to srcMax. The colour scales with it.
			"  float m = max(l.r, max(l.g, l.b));\n"
			"  if (k[1].w > 0 && m > 0) {\n"
			"    float e = Pq(min(m, k[0].z)).x / k[0].w;\n"
			"    if (e > k[1].y) {\n"
			"      float u = (e - k[1].y) / (1 - k[1].y), u2 = u * u, u3 = u2 * u;\n"
			"      e = (2 * u3 - 3 * u2 + 1) * k[1].y + (u3 - 2 * u2 + u) * (1 - k[1].y) + (-2 * u3 + 3 * u2) * k[1].x;\n"
			"      l *= PqInverse(e * k[0].w) / m;\n"
			"    }\n"
			"  }\n"
			"  if (k[3].z > 0) return float4(l / k[3].z, 1);\n"
			// to PQ, with triangular dither of one 10-bit step either way
			"  float3 q = Pq(l);\n"
			"  uint2 p = uint2(i.pos.xy);\n"
			"  uint seed = p.x * 0x9E3779B1u ^ p.y * 0x85EBCA6Bu;\n"
			"  float3 n = float3(Hash(seed), Hash(seed + 0x68bc21ebu), Hash(seed + 0x02e5be93u))\n"
			"           + float3(Hash(seed ^ 0x1b873593u), Hash(seed + 0x7f4a7c15u), Hash(seed ^ 0x2545f491u)) - 1;\n"
			"  return float4(saturate(q + n / 1023), 1);\n}\n");
		static const std::string to8 = std::string(head) + "  return float4(saturate(c), 1);\n}\n";
		hdr10 = g_gpu->CreateShader(gpu::STAGE_PIXEL, to10, 0);
		clamped = g_gpu->CreateShader(gpu::STAGE_PIXEL, to8, 0);
	}
	if (!s_hdrPicture || s_hdrPictureWidth != s_pictureWidth || s_hdrPictureHeight != s_pictureHeight || s_hdrPicture10 != s_hdr10) {
		if (s_hdrPicture) g_gpu->Release(s_hdrPicture);
		gpu::TextureDesc desc;
		desc.width = s_hdrPictureWidth = s_pictureWidth;
		desc.height = s_hdrPictureHeight = s_pictureHeight;
		desc.format = s_hdr10 ? gpu::FORMAT_HDR10 : gpu::FORMAT_BGRA8;
		desc.target = true;
		desc.shown = true;
		s_hdrPicture10 = s_hdr10;
		s_hdrPicture = g_gpu->CreateTexture(desc, nullptr);
		if (!s_hdrPicture) return back;
	}
	HdrTone tone = HdrToneFor(s_hdrPeak);
	// A tenth of the picture's area, at most a quarter of its width (outer is half the side). At the right edge,
	// because in the middle it covers the settings.
	float outer = std::min(sqrtf(0.1f * s_pictureWidth * s_pictureHeight) / 2, 0.12f * s_pictureWidth);
	static float k[16];
	k[0] = HdrUiWhite();
	k[1] = s_hdrPeak;
	k[2] = tone.srcMax;
	k[3] = tone.srcPq;
	k[4] = tone.maxLum;
	k[5] = tone.knee;
	k[6] = s_hdrWhite / HdrUiWhite();
	k[7] = tone.on ? 1.0f : 0.0f;
	k[8] = outer;
	k[9] = outer / 2;
	k[10] = PqOf(s_hdrPeak);
	k[11] = s_hdr10 && PeakPatternShown() ? 1.0f : 0.0f;
	k[12] = s_pictureWidth - outer - 0.02f * s_pictureWidth;
	k[13] = s_pictureHeight / 2.0f;
	k[14] = g_gpu->HdrLinear() ? s_hdrDesktop : 0;
	DrawOver(s_hdrPicture, s_pictureWidth, s_pictureHeight, back, s_hdr10 ? hdr10 : clamped, k, sizeof k, false, nullptr, nullptr, nullptr, 2);
	return s_hdrPicture;
}

// Glow around lights: everything brighter than white is halved GLOW_LEVELS times and added back up. The scene is also
// scaled by its white over the HUD's (jsrf.ini "hdruiwhite"). The scene ends at the first 2D object drawn over it, or
// when the game says so.
static bool s_hdrSceneDrawn, s_hdrSceneEnded;
static bool s_hdrOverlay;   // this is the first draw over the scene (see Prepare)
static const int GLOW_LEVELS = 7;
static const float GLOW_SPREAD = 0.75f, GLOW_AMOUNT = 0.5f;   // each level's share of the one above, and how much of the
															  // light spreads

static gpu::Texture * GlowTexture(int level, UINT width, UINT height) {
	static struct { gpu::Texture * texture; UINT width, height; } made[GLOW_LEVELS + 2];
	auto & m = made[level];
	if (!m.texture || m.width != width || m.height != height) {
		if (m.texture) g_gpu->Release(m.texture);
		gpu::TextureDesc desc;
		desc.width = m.width = width;
		desc.height = m.height = height;
		desc.target = true;
		desc.format = gpu::FORMAT_FLOAT16;
		m.texture = g_gpu->CreateTexture(desc, nullptr);
	}
	return m.texture;
}

#include "lamps.h"

static void KeptForSnow();
static SnowScreen s_snowScreen;
static gpu::Texture * s_snowScene, * s_snowDepth;   // the scene (the boost has its own copy)
static bool s_snowOver;   // it's done: nothing more this frame is in the snow
static bool s_snowOverlay;
static const float * s_drawBox;   // the draw's box as centre and half size, if known
static bool s_drawSteep;          // all walls, so no snow lies on it
bool g_snowless;                  // the game draws something snow never lies on (Stage/Flood.cpp)
static bool s_drawSolid;          // its vertices' alpha is 1
static unsigned s_drawShows;      // GeometryEntry::shows
static bool s_drawCovered;        // low snow lies on it
static bool s_drawTinted;         // and every pixel needs its colours

// Falling snow, over the scene and under the HUD
static void SnowOver() {
	if (!s_snowScene || s_snowOver || !SnowReady()) return;
	s_snowOver = true;
	SnowFall(s_snowScene, s_snowDepth, s_snowScreen);
}

extern "C" int HostPlayerViews(void);   // src/JSRF/Event/HostGlue.cpp
static void HdrEndScene() {
	if (!s_hdr || !s_hdrSceneDrawn || s_hdrSceneEnded) return;
	s_hdrSceneEnded = true;
	static gpu::Shader * first, * down, * up, * lasts[3];   // last: without lamps, then with them by depth samples
	if (!first) {
		static const std::string head =
			"Texture2D t : register(t0); Texture2D g : register(t1); SamplerState s : register(s0);\n"
			"cbuffer K : register(b1) { float4 k; };\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"float3 At(float2 uv) { return t.Sample(s, uv).rgb; }\n"
			// light above white. Brighter taps count less, or one-pixel lights would flicker.
			"float4 Lamp(float2 uv) {\n"
			"  float3 l = pow(clamp(At(uv), 0, 30), 2.2);\n"
			"  float m = max(l.r, max(l.g, l.b));\n"
			"  l *= max(m - 1, 0) / max(m, 1);\n"
			"  return float4(l, 1) / (1 + m); }\n"
			"float4 main(V2P i) : SV_Target {\n  float2 d = k.xy;\n";
		first = g_gpu->CreateShader(gpu::STAGE_PIXEL, head +
			"  float4 c = Lamp(i.uv + d * float2(-1, -1)) + Lamp(i.uv + d * float2(1, -1)) + Lamp(i.uv + d * float2(-1, 1)) + Lamp(i.uv + d);\n"
			"  return float4(c.rgb / c.a, 1);\n}\n", 0);
		down = g_gpu->CreateShader(gpu::STAGE_PIXEL, head +
			"  float3 c = 4 * At(i.uv) + At(i.uv + d * float2(-1, -1)) + At(i.uv + d * float2(1, -1)) + At(i.uv + d * float2(-1, 1)) + At(i.uv + d);\n"
			"  return float4(c / 8, 1);\n}\n", 0);
		up = g_gpu->CreateShader(gpu::STAGE_PIXEL, head +
			"  float3 c = 4 * At(i.uv);\n"
			"  c += 2 * (At(i.uv + float2(d.x, 0)) + At(i.uv - float2(d.x, 0)) + At(i.uv + float2(0, d.y)) + At(i.uv - float2(0, d.y)));\n"
			"  c += At(i.uv + d) + At(i.uv - d) + At(i.uv + float2(d.x, -d.y)) + At(i.uv + float2(-d.x, d.y));\n"
			"  return float4(c / 16 * k.z, 1);\n}\n", 0);
	}
	Target * back = BackTarget();
	// draw onto the samples from their average, or onto the copy if there are none
	bool many = back->samples > 1;
	if (!many && !back->copy) {
		gpu::TextureDesc desc;
		desc.width = back->hostWidth;
		desc.height = back->hostHeight;
		desc.target = true;
		desc.format = gpu::FORMAT_FLOAT16;
		back->copy = g_gpu->CreateTexture(desc, nullptr);
		if (!back->copy) return;
	}
	gpu::Texture * level[GLOW_LEVELS], * from = back->texture;
	UINT width[GLOW_LEVELS], height[GLOW_LEVELS], w = back->hostWidth, h = back->hostHeight;
	float k[4] = {};
	for (int n = 0; n < GLOW_LEVELS; n++) {
		k[0] = (n ? 1.0f : 0.5f) / w;
		k[1] = (n ? 1.0f : 0.5f) / h;
		width[n] = w = std::max(w / 2, 1u);
		height[n] = h = std::max(h / 2, 1u);
		level[n] = GlowTexture(n, w, h);
		if (!level[n]) return;
		DrawOver(level[n], w, h, from, n ? down : first, k, sizeof k, false, nullptr, nullptr, nullptr, !n);
		from = level[n];
	}
	static float k2[8];
	gpu::Texture * light = LampsLight(back->hostWidth, back->hostHeight, s_sceneDepth, back->samples, k2 + 4);
	float whole = 1;   // sum of the levels' shares
	k[2] = GLOW_SPREAD;
	for (int n = GLOW_LEVELS - 1; n > 0; n--) {
		k[0] = 1.0f / width[n];
		k[1] = 1.0f / height[n];
		DrawOver(level[n - 1], width[n - 1], height[n - 1], level[n], up, k, sizeof k, true);
		whole = 1 + whole * GLOW_SPREAD;
	}
	k2[0] = GLOW_AMOUNT / whole;
	k2[1] = powf(s_hdrWhite / HdrUiWhite(), 1 / 2.2f);   // in the game's gamma
	gpu::Shader *& last = lasts[!light ? 0 : back->samples > 1 ? 2 : 1];
	if (!last) {
		std::string s =
			"Texture2D t : register(t0); Texture2D g : register(t1); Texture2D lamps : register(t2); SamplerState s : register(s0);\n"
			"cbuffer K : register(b1) { float4 k; float4 lamp; };   // glow amount, white / HUD white; depth C and D, light buffer size\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n";
		if (light) s += back->samples > 1 ? "Texture2DMS<float4> z : register(t3);\nfloat Z(int2 p) { return z.Load(p, 0).r; }\n"
		                                  : "Texture2D z : register(t3);\nfloat Z(int2 p) { return z.Load(int3(p, 0)).r; }\n";
		s += "float4 main(V2P i) : SV_Target {\n"
		     "  float3 c = pow(max(t.Load(int3(i.pos.xy, 0)).rgb, 0), 2.2), l = c + g.Sample(s, i.uv).rgb * k.x;\n";
		// lamp light from the four nearest pixels with a similar depth
		if (light) s +=
			"  float w = lamp.y / max(Z(int2(i.pos.xy)) - lamp.x, 1e-7), all = 1e-6;\n"
			"  float2 at = i.uv * lamp.zw - 0.5, f = frac(at);\n"
			"  float3 sum = 0;\n"
			"  for (int n = 0; n < 4; n++) {\n"
			"    int2 o = int2(n & 1, n >> 1);\n"
			"    float4 there = lamps.Load(int3(clamp(int2(floor(at)) + o, 0, int2(lamp.zw) - 1), 0));\n"
			"    float share = ((o.x ? f.x : 1 - f.x) * (o.y ? f.y : 1 - f.y) + 1e-3) / (1e-3 + abs(there.w - w) / w);\n"
			"    sum += there.rgb * share; all += share;\n"
			"  }\n"
			"  l += sum / all * saturate(min(c, 1) * 3 + 0.01);\n";
		s += "  return float4(pow(l, 1 / 2.2) * k.y, 1);\n}\n";
		last = g_gpu->CreateShader(gpu::STAGE_PIXEL, s, 0);
	}
	// Everything drawn over the scene is in front of it, so it gets an empty depth buffer and shares a pass with this
	// draw. In split screen the next view still needs the scene's depth.
	if (HostPlayerViews() <= 1) {
		s_overlayDepth = DepthTarget(0, back->hostWidth, back->hostHeight, back->samples)->texture;
		g_gpu->ClearDepth(s_overlayDepth, true, true, 0.0f, 0);
	}
	DrawOver(many ? back->texture : back->copy, back->hostWidth, back->hostHeight, back->texture, last, k2, sizeof k2, false, level[0], light, light ? s_sceneDepth : nullptr, 0, s_overlayDepth);
	s_targetEpoch++;
	if (many) return;
	std::swap(back->texture, back->copy);
}

// JSRF_HDRVIEW: renders what's brighter than white, for a screenshot
static gpu::Texture * HdrView(gpu::Texture * back, UINT width, UINT height) {
	static gpu::Shader * ps;
	static UINT madeWidth, madeHeight;
	if (!ps) {
		static const char pixel[] =
			"Texture2D t : register(t0); SamplerState s : register(s0);\n"
			"cbuffer K : register(b1) { float4 k; };\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"float4 main(V2P i) : SV_Target {\n"
			"  float3 c = t.Sample(s, i.uv).rgb;\n"
			"  float m = max(c.r, max(c.g, c.b)), n = min(c.r, min(c.g, c.b));\n"
			"  if (k.x > 1) { float3 l = pow(max(c, 0), 2.2); float t = pow(max(m, 0), 2.2); return float4(pow(l * (1 + t / 64) / (1 + t), 1 / 2.2), 1); }\n"
			"  if (n < -0.002) return float4(1, 0, 1, 1);\n"
			"  if (m <= 1.002) return float4((dot(saturate(c), 1.0 / 3) * 0.5).xxx, 1);\n"
			"  if (m <= 1.25) return float4(0, 1, 0, 1);\n"
			"  if (m <= 1.5) return float4(1, 1, 0, 1);\n"
			"  if (m <= 2) return float4(1, 0.5, 0, 1);\n"
			"  return float4(1, 0, 0, 1);\n}\n";
		ps = g_gpu->CreateShader(gpu::STAGE_PIXEL, pixel, 0);
	}
	if (!s_hdrView || madeWidth != width || madeHeight != height) {
		if (s_hdrView) g_gpu->Release(s_hdrView);
		gpu::TextureDesc desc;
		desc.width = madeWidth = width;
		desc.height = madeHeight = height;
		desc.target = true;
		s_hdrView = g_gpu->CreateTexture(desc, nullptr);
		if (!s_hdrView) return back;
	}
	static float k[4] = { (float)atoi(getenv("JSRF_HDRVIEW")) };
	DrawOver(s_hdrView, width, height, back, ps, k);
	return s_hdrView;
}

// Render scale. Only the scene is drawn at the scaled size. When it ends (HostEndScene) it's scaled into a second
// texture of the shown size, which is the back buffer until the frame is shown, so the HUD and menus stay sharp. Its
// depth buffer starts empty.
static struct {
	gpu::Texture * texture, * copy;      // the picture-sized back buffer, and its copy for draws that sample it
	UINT width, height, samples;
	bool hdr;
	Target * target;                     // the back buffer while it uses this texture, else null
	gpu::Texture * sceneTexture, * sceneCopy;   // its own scaled textures
} s_shown;
// In play the game doesn't say when the scene ends, so it ends at the first 2D draw by one of the game's objects
// after a draw with depth to the back buffer (s_scaleScene)
static bool s_scaleScene, s_scaleOverlay;

// Copies a picture to another size. When shrinking, each pixel averages as many taps per side as the scale (two at
// 200%, four at 400%), centred on their share of the pixel or neighbours would bleed in.
static void ScaledCopy(gpu::Texture * to, UINT toWidth, UINT toHeight, gpu::Texture * from, UINT fromWidth, UINT fromHeight, uint8_t spent = 0) {
	static gpu::Shader * ps;
	if (!ps) {
		static const char pixel[] =
			"Texture2D t : register(t0); SamplerState s : register(s0);\n"
			"cbuffer K : register(b1) { float4 k; };\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"float4 main(V2P i) : SV_Target {\n"
			"  float4 c = 0;\n"
			"  int n = (int)k.z;\n"
			"  for (int y = 0; y < n; y++) for (int x = 0; x < n; x++)\n"
			"    c += t.Sample(s, i.uv + ((float2(x, y) + 0.5) / n - 0.5) * k.xy);\n"
			"  return float4(c.rgb / (n * n), 1);\n}\n";
		ps = g_gpu->CreateShader(gpu::STAGE_PIXEL, pixel, 0);
	}
	static float k[4];
	k[0] = fromWidth > toWidth ? 1.0f / toWidth : 0;
	k[1] = fromHeight > toHeight ? 1.0f / toHeight : 0;
	k[2] = (float)std::clamp((int)std::max((fromWidth + toWidth - 1) / toWidth, (fromHeight + toHeight - 1) / toHeight), 1, 4);
	DrawOver(to, toWidth, toHeight, from, ps, k, sizeof k, false, nullptr, nullptr, nullptr, spent);
}

static void ShowAtPictureSize() {
	if (s_shown.target || (s_backWidth == s_pictureWidth && s_backHeight == s_pictureHeight)) return;
	Target * back = BackTarget();
	if (back->hostWidth != s_backWidth || back->hostHeight != s_backHeight) return;
	if (!s_shown.texture || s_shown.width != s_pictureWidth || s_shown.height != s_pictureHeight || s_shown.samples != back->samples ||
	    s_shown.hdr != s_hdr) {
		if (s_shown.texture) g_gpu->Release(s_shown.texture);
		if (s_shown.copy) g_gpu->Release(s_shown.copy);
		s_shown.copy = nullptr;
		gpu::TextureDesc desc;
		desc.width = s_shown.width = s_pictureWidth;
		desc.height = s_shown.height = s_pictureHeight;
		desc.target = true;
		desc.samples = s_shown.samples = back->samples;
		s_shown.hdr = s_hdr;
		if (s_hdr) desc.format = gpu::FORMAT_FLOAT16;
		s_shown.texture = g_gpu->CreateTexture(desc, nullptr);
		if (!s_shown.texture) return;
	}
	ScaledCopy(s_shown.texture, s_pictureWidth, s_pictureHeight, back->texture, back->hostWidth, back->hostHeight, 2);
	s_shown.target = back;
	s_shown.sceneTexture = back->texture;
	s_shown.sceneCopy = back->copy;
	back->texture = s_shown.texture;
	back->copy = s_shown.copy;
	back->hostWidth = s_pictureWidth;
	back->hostHeight = s_pictureHeight;
	s_targetEpoch++;
	Bound b = CurrentTargets();
	if (b.colour == back && b.depth) g_gpu->ClearDepth(b.depth, true, true, 0.0f, 0);
}

// Gives the target its own textures back
static void ShownForget(Target * t) {
	if (!t || t != s_shown.target) return;
	s_shown.target = nullptr;
	s_shown.copy = t->copy;
	t->texture = s_shown.sceneTexture;
	t->copy = s_shown.sceneCopy;
}

// Goes back to the scaled back buffer once the frame is shown
static void ShowAtRenderScale() {
	Target * back = s_shown.target;
	if (!back) return;
	ShownForget(back);
	back->hostWidth = s_backWidth;
	back->hostHeight = s_backHeight;
	s_targetEpoch++;
}

static void Present() {
	s_lastPresent = GetTickCount();
	s_drawings++;
	if (s_unseen) {
		s_unseen = s_ticked = false;
		s_next += 1.0 / (REFRESH * g_options.logic / 60);
		return;
	}
	double & next = s_next;
	double now = Seconds();
	if (next < now - 0.1 && s_ticks > s_hurryUntil) next = now;
	NextScene();
	Target * back = BackTarget();
	static const bool view = getenv("JSRF_HDRVIEW") && atoi(getenv("JSRF_HDRVIEW"));
	Screenshot(s_hdr && view ? HdrView(back->texture, back->hostWidth, back->hostHeight) : back->texture);
	// the front surface has no picture, the game only asks for its size
	if (s_hdr10) HdrSettle();
	g_gpu->EndFrame(s_hdr ? HdrPicture(back->texture) : back->texture, s_pictureWidth, s_pictureHeight);
	ShowAtRenderScale();
	{   // JSRF_TEST_SLOWDRAW=ms: every frame takes that much longer, to simulate a slow machine
		static const char * slow = getenv("JSRF_TEST_SLOWDRAW");
		if (slow) Sleep(atoi(slow));
	}
	if (!s_fast || s_fastTimes > 1) WaitUntil(next);
	g_gpu->Present();
	s_hdrShowing = -1;
	// one frame per logic tick, at the Xbox's 59.94/60 pace
	// Pace keeps the machines of a network session together
	next += 1.0 / (REFRESH * g_options.logic / 60) * net::Pace() / (s_fast && s_fastTimes > 1 ? s_fastTimes : 1);
	s_swapCount = s_swapCount + 1;
	if (s_fast) {
		// one vblank per frame, which the game counts to wait (CActMan::RunFrame)
		s_vblankCount = s_vblankCount + 1;
		if (auto callback = s_vblankCallback) {
			XVBlankData data = { s_vblankCount, s_swapCount, 0 };
			callback(&data);
		}
	}
	HostTextureFrame();
	GeometryFrame();
	HostSkipToMission();
	s_menu = !HostPlaying();
	s_stage = HostStageUp();
	if (!s_ticked) {
		s_ticks++;
		Trace(s_ticks);
	}
	s_ticked = false;
	TestFrame();
	InputLogFrame();   // host/inputlog.cpp
	HostLogWhere();    // host/start.cpp: logs the player's position when it changes
	HostDiscordFrame();   // host/discord.cpp: Discord status and joining friends
	HostSyncFrame();      // host/sync.cpp: story save sync between the player's devices
	HostFrameRecord(); // host/log.cpp: this frame's flight recorder line
	HostPumpMessages();
	ApplyDisplaySettings();
	// log frames that took over two refreshes, and where the time went
	static double lastFrame, lastPresent;
	if (lastFrame && now - lastFrame > 2.0 / REFRESH)
		HostLog("hitch %.1f ms (game %.1f): %u shaders queued, texture hash %.1f ms, texture create %.1f ms x%u",
		        (now - lastFrame) * 1000, (now - lastPresent) * 1000, g_spentCount[SPENT_COMPILE],
		        g_spent[SPENT_HASH] * 1000, g_spent[SPENT_CREATE] * 1000, g_spentCount[SPENT_CREATE]);
	if (lastFrame) WindowTitle(now, now - lastFrame);
	lastFrame = now;
	double took = lastPresent ? now - lastPresent : 0;   // the game's work since the last Present
	lastPresent = Seconds();
	if (HostSpecs() && s_playStart >= 0) HostSpecsFrame(now, took);
	if (s_slow && took > s_slow)
		HostLog("slow frame %.2f ms (logic %.2f of which running %.0f%%, drawing %.2f, longest between draws %.2f, after %.2f, present %.2f): %u draws, %u kept, %u newly kept, %u vertices sent, draws %.2f ms, watch %.2f ms, texture hash %.2f ms, create %.2f ms x%u",
		        took * 1000, (s_frameStats.first - (now - took)) * 1000,
		        100.0 * (s_frameStats.ranAtFirst - s_frameStats.cycles) / std::max<ULONG64>(1, s_frameStats.clockAtFirst - s_frameStats.clock), (s_frameStats.last - s_frameStats.first) * 1000,
		        s_frameStats.gap * 1000, (now - s_frameStats.last) * 1000, (lastPresent - now) * 1000, s_frameStats.draws, s_frameStats.kept, s_frameStats.made, s_frameStats.streamed,
		        s_frameStats.draw * 1000, s_frameStats.watch * 1000, g_spent[SPENT_HASH] * 1000, g_spent[SPENT_CREATE] * 1000, g_spentCount[SPENT_CREATE]);
	s_frameStats = {};
	if (s_slow) {
		QueryThreadCycleTime(GetCurrentThread(), &s_frameStats.cycles);
		s_frameStats.clock = __rdtsc();
	}
	memset(g_spent, 0, sizeof g_spent);
	memset(g_spentCount, 0, sizeof g_spentCount);
	static unsigned frames;
	static double last, work, worst, gpuTime;   // time the game and its draws took, from Present to Present
	frames++;
	work += took;
	worst = std::max(worst, took);
	gpuTime += g_gpu->GpuTime();
	if (now - last >= 2) {
		HostLog("%.1f fps, work %.2f ms a frame, at most %.2f, the GPU's %.2f; a frame %llu draws (%llu kept), %llu out of view, %llu vertices, %llu indices; %zu MB kept",
		        frames / (now - last), work / frames * 1000, worst * 1000, gpuTime / frames, s_stats.draws / frames, s_stats.cached / frames, s_stats.culled / frames,
		        s_stats.vertices / frames, s_stats.indices / frames, GeometryKept() >> 20);
		s_stats = {};
		work = worst = gpuTime = 0;
		frames = 0;
		last = now;
	}
}

// Shared by all renderers (gpu.h): converting 16-bit float pictures to BGRA bytes, and the path of a compiled shader
namespace gpu {

void FloatToBgra(const void * data, UINT rowPitch, UINT width, UINT height, std::vector<uint8_t> & pixels) {
	// half float to 0..255, clamped (NaN too)
	auto byte = [](uint16_t h) -> uint8_t {
		if (h & 0x8000) return 0;
		int e = (h >> 10) & 31, m = h & 1023;
		if (e == 31) return m ? 0 : 255;
		float f = e ? ldexpf((float)(m | 1024), e - 25) : ldexpf((float)m, -24);
		return f >= 1 ? 255 : (uint8_t)(f * 255 + 0.5f);
	};
	pixels.resize((size_t)width * height * 4);
	for (UINT y = 0; y < height; y++) {
		const uint16_t * from = (const uint16_t *)((const BYTE *)data + (size_t)y * rowPitch);
		uint8_t * to = &pixels[(size_t)y * width * 4];
		for (UINT x = 0; x < width; x++, from += 4, to += 4) {
			to[0] = byte(from[2]);
			to[1] = byte(from[1]);
			to[2] = byte(from[0]);
			to[3] = byte(from[3]);
		}
	}
}

std::wstring ShaderCachePath(const std::string & source, const char * profile, uint32_t flags) {
	static std::wstring folder = [] {
		wchar_t path[MAX_PATH];
		GetModuleFileNameW(nullptr, path, MAX_PATH);
		std::wstring s = path;
		s = s.substr(0, s.find_last_of(L'\\') + 1) + L"shaders";
		CreateDirectoryW(s.c_str(), nullptr);
		return s + L"\\";
	}();
	uint64_t hash = 14695981039346656037ull;
	for (const char * p = profile; *p; p++) hash = (hash ^ (uint8_t)*p) * 1099511628211ull;
	hash = (hash ^ flags) * 1099511628211ull;
	for (char c : source) hash = (hash ^ (uint8_t)c) * 1099511628211ull;
	wchar_t name[32];
	swprintf(name, 32, L"%016llx.bin", hash);
	return folder + name;
}

}


static void UpdateHdr();
void HostDecodeSheets();   // host/textures.cpp

static void InitDevice() {
	if (s_device) return;
	HostCreateWindow();
	QueryPerformanceFrequency(&s_frequency);
	QueryPerformanceCounter(&s_start);
#if defined(__APPLE__)
	// JSRF_RENDERER=vulkan uses Vulkan through MoltenVK instead of Metal 4, for comparison
	if (getenv("JSRF_RENDERER") && !strcmp(getenv("JSRF_RENDERER"), "vulkan")) g_gpu = gpu::CreateVulkan(g_window, OutputWidth(), OutputHeight());
	else g_gpu = !g_window ? nullptr : gpu::CreateMetal(g_window, OutputWidth(), OutputHeight());
	const char * why = "Metal 4 could not be started. Jet2 needs a Mac whose graphics have it. The log says what was missing.";
#else
#ifdef _WIN32
	if (g_window && g_options.dx11) g_gpu = gpu::CreateD3D11(g_window, OutputWidth(), OutputHeight());
#endif
	if (g_window && !g_gpu) g_gpu = gpu::CreateVulkan(g_window, OutputWidth(), OutputHeight());
#ifdef _WIN32
	if (g_window && !g_gpu && !g_options.dx11) g_gpu = gpu::CreateD3D11(g_window, OutputWidth(), OutputHeight());
#endif
#ifdef __ANDROID__
	const char * why = "Vulkan could not be started. Jet2 needs a phone or tablet whose graphics driver has Vulkan 1.1.";
#elif defined(_WIN32)
	const char * why = "Neither Vulkan nor DirectX 11 could be started. Try updating your graphics card's driver. The log says what was missing.";
#else
	const char * why = "Vulkan could not be started. Jet2 needs a graphics card with Vulkan 1.1: try updating its driver. The log says what was missing.";
#endif
#endif
	if (!g_gpu) HostFatal("%s", why);
	g_gpu = gpu::CreateThreaded(g_gpu);
	if (HostSpecs()) s_fast = true;
	HostDecodeSheets();
	HostLog("renderer %s", g_gpu->Name());
	if (g_options.msaa > 1) {
		UINT can = g_gpu->Samples(g_options.msaa);
		if (can != (UINT)g_options.msaa) HostLog("anti-aliasing: this card only supports up to %ux MSAA (asked for %dx)", can, g_options.msaa);
		g_options.msaa = can;
	}
	g_gpu->SetVSync(g_options.vsync);
	UpdateHdr();
	HostLog("anti-aliasing %dx MSAA, render scale %d%%, vsync %d", g_options.msaa, g_options.renderScale, g_options.vsync);
	s_device = true;
	_beginthreadex(nullptr, 0, VBlankThread, nullptr, 0, nullptr);
	DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &s_gameThread, 0, FALSE, DUPLICATE_SAME_ACCESS);
	s_lastPresent = GetTickCount();
	_beginthreadex(nullptr, 0, Watchdog, nullptr, 0, nullptr);
}

static void UpdateBackBufferSize() {
	if (g_options.widescreen) {
		s_backWidth = g_options.width;
		s_backHeight = g_options.height;
		float aspect = (float)g_options.width / g_options.height;
		s_wideScale = std::min(1.0f, (4.0f / 3.0f) / aspect);
	} else {
		s_backWidth = std::min(g_options.width, g_options.height * 4 / 3);
		s_backHeight = std::min(g_options.height, g_options.width * 3 / 4);
		s_wideScale = 1.0f;
	}
	// render scale, 33 to 400 percent, limited by the card's largest texture
	s_pictureWidth = s_backWidth;
	s_pictureHeight = s_backHeight;
	int scale = g_options.renderScale;
	while (scale > 100 && ((unsigned long long)s_pictureWidth * scale / 100 > 16384 || (unsigned long long)s_pictureHeight * scale / 100 > 16384)) scale -= 100;
	s_backWidth = s_pictureWidth * scale / 100;
	s_backHeight = s_pictureHeight * scale / 100;
}

static void ResetSizes(const XPresentParameters * pp) {
	s_guestWidth = pp->BackBufferWidth ? pp->BackBufferWidth : 640;
	s_guestHeight = pp->BackBufferHeight ? pp->BackBufferHeight : 480;
	UpdateBackBufferSize();
	DWORD colourFormat = 0x12;
	if (!s_backSurface) {
		s_backSurface = NewTexture(XCOMMON_SURFACE, s_guestWidth, s_guestHeight, 1, 1, colourFormat);
		s_frontSurface = NewTexture(XCOMMON_SURFACE, s_guestWidth, s_guestHeight, 1, 1, colourFormat);
		s_depthSurface = NewTexture(XCOMMON_SURFACE, s_guestWidth, s_guestHeight, 1, 1, 0x2E);
	}
	s_renderTarget = s_backSurface;
	s_depthStencil = s_depthSurface;
	D3DResource_AddRef((XResource *)s_renderTarget);   // the device's own references (see D3DDevice_SetRenderTarget)
	D3DResource_AddRef((XResource *)s_depthStencil);
	s_viewport = { 0, 0, s_guestWidth, s_guestHeight, 0, 1 };
}

// The menu changes the resolution and fullscreen in the middle of a frame, while the back buffer is in use, so
// they're applied after it's shown (ApplyDisplaySettings).
static struct { bool pending; int width, height; bool fullscreen; } s_display;

extern "C" void HostApplyDisplaySettings(int width, int height, bool fullscreen) {
	if (width < 640 || height < 480) return;
	s_display = { true, width, height, fullscreen };
}

// For a changed anti-aliasing or render scale setting (host/window.cpp)
void HostRemakeTargets() {
	if (!s_display.pending) s_display = { true, g_options.width, g_options.height, g_options.fullscreen };
}
void HostSetVSync(bool on) { if (g_gpu) g_gpu->SetVSync(on); }
bool HostHdrShown() { return s_hdr10; }
int HostMaxSamples() { return g_gpu ? (int)g_gpu->Samples(8) : 8; }

static void ApplyDisplaySettings() {
	if (!s_display.pending || !g_gpu) return;
	s_display.pending = false;
	g_options.width = s_display.width;
	g_options.height = s_display.height;
	g_options.fullscreen = s_display.fullscreen;
	HostResizeWindow();
	UpdateBackBufferSize();
	ForgetTargets(s_backSurface->Data);
	ForgetTargets(s_frontSurface->Data);
	// free the depth buffers and scene pictures, or every resolution tried adds a set and the graphics card runs out
	// of memory
	for (auto & depth : s_depthTargets) {
		g_gpu->Release(depth.second->texture);
		delete depth.second;
	}
	s_depthTargets.clear();
	s_targetEpoch++;
	std::vector<size_t> scenes;
	for (auto & target : s_colourTargets) if (s_sceneTargets.count(target.first) || target.second->wide) scenes.push_back(target.first);
	for (size_t data : scenes) ForgetTargets(data);
	ResizeSwapBuffers();
	UpdateHdr();
	HostSaveDisplayOptions();
	HostLog("display %dx%d%s, %dx MSAA, render scale %d%%", g_options.width, g_options.height, g_options.fullscreen ? ", fullscreen" : "",
	        g_options.msaa, g_options.renderScale);
}


static void InitState() {
	static const DWORD initial[89] = {
		0x203, 0x207, 0, 0, 0, 1, 0, 1, 0, 0x1d01, 0x01010101, 0x1e00, 0x1e00, 0x207, 0, 0xffffffff,
		0xffffffff, 0x8006, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000, 0, 0,
		0, 0, 0, 1, 0, 1, 1, 2, 1, 0, 0, 2, 1, 0, 0, 0,
		0, 0x3f800000, 0, 0, 0, 0x3f800000, 0, 0, 0x42800000, 0, 0x3f800000, 0, 0, 0, 0, 0x1b02,
		0x1b02, 0, 0, 2, 0, 0x1e00, 0x900, 0x901, 0xffffffff, 0, 0, 0, 1, 0xffffffff, 0, 0,
		0x200, 0x3f800000, 1, 0, 1, 1, 0, 0, 0 };
	static const BYTE stage[32] = { 1, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1, 2, 1, 1, 1, 2, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	memcpy(&D3D__RenderState[57], initial, sizeof initial);
	D3D__RenderState[RS_ZENABLE] = 1;
	for (int s = 0; s < 4; s++) {
		for (int i = 0; i < 32; i++) D3D__TextureState[s][i] = stage[i];
		D3D__TextureState[s][TSS_TEXCOORDINDEX] = s;
		// the Xbox's state order, not the byte table's
		D3D__TextureState[s][TSS_ADDRESSU] = 1;
		D3D__TextureState[s][TSS_ADDRESSV] = 1;
		D3D__TextureState[s][TSS_ADDRESSW] = 1;
		D3D__TextureState[s][TSS_MAGFILTER] = 1;
		D3D__TextureState[s][TSS_MINFILTER] = 1;
		D3D__TextureState[s][TSS_MIPFILTER] = 0;
		D3D__TextureState[s][TSS_COLOROP] = 1;
		D3D__TextureState[s][TSS_COLORARG1] = 2;
		D3D__TextureState[s][TSS_COLORARG2] = 1;
		D3D__TextureState[s][TSS_ALPHAOP] = 1;
		D3D__TextureState[s][TSS_ALPHAARG1] = 2;
		D3D__TextureState[s][TSS_ALPHAARG2] = 1;
		D3D__TextureState[s][TSS_RESULTARG] = 1;
	}
	D3D__TextureState[0][TSS_COLOROP] = 4;
	D3D__TextureState[0][TSS_ALPHAOP] = 2;
	for (int i = 0; i < TS_MAX; i++) {
		memset(&s_transforms[i], 0, sizeof(XMatrix));
		for (int k = 0; k < 4; k++) s_transforms[i].m[k][k] = 1;
	}
	for (int i = 0; i < 16; i++) s_vertexData[i][3] = 1;
	for (int i = 0; i < 4; i++) s_vertexData[3][i] = 1;
	for (int i = 0; i < 4; i++) s_material.Diffuse[i] = 1;
}

extern "C" {

void * __stdcall Direct3DCreate8(UINT) {
	static int direct3d;
	return &direct3d;
}

void __stdcall Direct3D_SetPushBufferSize(DWORD, DWORD) {}

UINT __stdcall Direct3D_GetAdapterModeCount(UINT) { return 4; }

HRESULT __stdcall Direct3D_EnumAdapterModes(UINT, UINT index, XDisplayMode * mode) {
	static const DWORD formats[4] = { 0x1E, 0x11, 0x12, 0x1C };
	if (index >= 4) return E_FAIL;
	*mode = { 640, 480, 60, 0, formats[index] };
	return S_OK;
}

HRESULT __stdcall Direct3D_CheckDeviceFormat(UINT, DWORD, DWORD, DWORD, DWORD, DWORD) { return S_OK; }
HRESULT __stdcall Direct3D_CheckDepthStencilMatch(UINT, DWORD, DWORD, DWORD, DWORD) { return S_OK; }

HRESULT __stdcall Direct3D_GetDeviceCaps(UINT, DWORD, void * out) {
	struct Caps {
		DWORD deviceType, adapter, caps, caps2, caps3, intervals, cursor, devCaps, misc, raster, zcmp, srcBlend, dstBlend,
		      alphaCmp, shade, texture, filter, cubeFilter, volumeFilter, address, volumeAddress, line, maxWidth, maxHeight,
		      maxVolume, maxRepeat, maxAspect, maxAnisotropy;
		float maxVertexW, guard[4], extents;
		DWORD stencil, fvf, textureOp, stages, textures, vertexProcessing, lights, clipPlanes, blendMatrices, blendIndex;
		float maxPointSize;
		DWORD maxPrimitives, maxVertexIndex, maxStreams, maxStride, vsVersion, vsConstants, psVersion;
		float maxPsValue;
	} c;
	memset(&c, 0xFF, sizeof c);
	c.deviceType = 1;
	c.adapter = 0;
	c.maxWidth = c.maxHeight = 4096;
	c.maxVolume = 512;
	c.maxRepeat = 8192;
	c.maxAspect = 4096;
	c.maxAnisotropy = 4;
	c.maxVertexW = 1e10f;
	c.guard[0] = c.guard[1] = -1e8f;
	c.guard[2] = c.guard[3] = 1e8f;
	c.extents = 0;
	c.fvf = 4;
	c.stages = c.textures = 4;
	c.lights = 8;
	c.clipPlanes = 0;
	c.blendMatrices = 4;
	c.blendIndex = 0;
	c.maxPointSize = 64.0f;
	c.maxPrimitives = c.maxVertexIndex = 0xFFFF;
	c.maxStreams = 16;
	c.maxStride = 255;
	c.vsVersion = 0xFFFE0101;
	c.vsConstants = 192;
	c.psVersion = 0xFFFF0101;
	c.maxPsValue = 1.0f;
	memcpy(out, &c, sizeof c);
	return S_OK;
}

HRESULT __stdcall Direct3D_CreateDevice(UINT, DWORD, void *, DWORD, XPresentParameters * pp, void ** device) {
	HostLog("CreateDevice %ux%u", pp->BackBufferWidth, pp->BackBufferHeight);
	InitDevice();
	ResetSizes(pp);
	InitState();
	HostLog("device ready");
	static int dummy[16];
	*device = dummy;
	return S_OK;
}

HRESULT __stdcall D3DDevice_Reset(XPresentParameters * pp) {
	ResetSizes(pp);
	return S_OK;
}

ULONG __stdcall D3DDevice_AddRef() { return 2; }
ULONG __stdcall D3DDevice_Release() { return 0; }

void __stdcall D3DDevice_Swap(DWORD flags) {
	// 2 flips without showing, and the finish (4) that follows presents
	if (flags != 2) Present();
}

void __stdcall D3DDevice_SetVerticalBlankCallback(void(__cdecl * callback)(XVBlankData *)) { s_vblankCallback = callback; }

void __stdcall D3DDevice_BlockUntilVerticalBlank() {
	if (!s_fast) WaitUntil((floor(Seconds() * REFRESH) + 1) / REFRESH, false);
	WaitInFront();
}

void __stdcall D3DDevice_GetRasterStatus(XRasterStatus * status) {
	double phase = Seconds() * REFRESH;
	phase -= floor(phase);
	status->InVBlank = phase > 0.9;
	status->ScanLine = phase > 0.9 ? 0 : (UINT)(phase / 0.9 * 480) + 1;
}

void __stdcall D3DDevice_GetBackBuffer(INT index, DWORD, XHostResource ** out) {
	XHostResource * surface = index == -1 ? s_frontSurface : s_backSurface;
	D3DResource_AddRef(surface);
	*out = surface;
}

LONG __stdcall D3DDevice_GetDepthStencilSurface(XHostResource ** out) {
	D3DResource_AddRef(s_depthSurface);
	*out = s_depthSurface;
	return 0;
}

// Holds a reference to its targets like the Xbox does, because the game releases a texture's surface right after
// making it the target
void __stdcall D3DDevice_SetRenderTarget(XPixelContainer * colour, XPixelContainer * depth) {
	if (colour && colour != s_renderTarget) {
		D3DResource_AddRef((XResource *)colour);
		XPixelContainer * old = s_renderTarget;
		s_renderTarget = colour;
		if (old) D3DResource_Release((XResource *)old);
	}
	if (depth != s_depthStencil) {
		if (depth) D3DResource_AddRef((XResource *)depth);
		XPixelContainer * old = s_depthStencil;
		s_depthStencil = depth;
		if (old) D3DResource_Release((XResource *)old);
	}
	XTextureInfo info = XDecodeTexture(s_renderTarget);
	s_viewport = { 0, 0, info.width, info.height, 0, 1 };
}

void __stdcall D3DDevice_SetViewport(const XViewport * viewport) { s_viewport = *viewport; }

void __stdcall D3DDevice_Clear(DWORD count, const XRect * rects, DWORD flags, DWORD colour, float z, DWORD stencil) {
	if (Unseen()) return;
	static DWORD snowed;
	if (snowed != s_swapCount) snowed = s_swapCount, SnowFrame(), KeptForSnow();
	Bound b = CurrentTargets();
	if (flags & 0xF0) {
		std::array<float, 4> rgba = { ((colour >> 16) & 255) / 255.0f, ((colour >> 8) & 255) / 255.0f, (colour & 255) / 255.0f,
		                              (colour >> 24) / 255.0f };
		bool whole = !count && s_viewport.X == 0 && s_viewport.Y == 0 && s_viewport.Width >= b.colour->width &&
		             s_viewport.Height >= b.colour->height;
		if (whole) {
			g_gpu->ClearColour(b.colour->texture, rgba.data(), nullptr, 0);
		} else {
			float sx = (float)b.colour->hostWidth / b.colour->width, sy = (float)b.colour->hostHeight / b.colour->height;
			std::vector<RECT> list;
			XRect view = { (LONG)s_viewport.X, (LONG)s_viewport.Y, (LONG)(s_viewport.X + s_viewport.Width),
			               (LONG)(s_viewport.Y + s_viewport.Height) };
			for (DWORD i = 0; i < (count ? count : 1); i++) {
				XRect r = count ? rects[i] : view;
				list.push_back({ (LONG)(r.x1 * sx), (LONG)(r.y1 * sy), (LONG)(r.x2 * sx), (LONG)(r.y2 * sy) });
			}
			g_gpu->ClearColour(b.colour->texture, rgba.data(), list.data(), (UINT)list.size());
		}
	}
	if ((flags & 3) && b.depth) g_gpu->ClearDepth(b.depth, (flags & 1) != 0, (flags & 2) != 0, 1 - z, (uint8_t)stencil);
}

void __stdcall D3DDevice_CopyRects(XPixelContainer * source, const RECT * rects, UINT count, XPixelContainer * destination,
                                   const POINT * points) {
	auto from = s_colourTargets.find(source->Data);
	if (from != s_colourTargets.end()) {
		Target * s = from->second;
		Target * d = ColourTarget(destination);
		s = from->second = s_colourTargets[source->Data];
		if (s != d && s->hostWidth == d->hostWidth && s->hostHeight == d->hostHeight) {
			g_gpu->Copy(d->texture, s->texture);
		} else if (s != d && s->wide && d->wide) {
			// both are screen-sized, and one is the back buffer at the picture's size (render scale)
			ScaledCopy(d->texture, d->hostWidth, d->hostHeight, s->texture, s->hostWidth, s->hostHeight);
		}
		return;
	}
	XTextureInfo si = XDecodeTexture(source), di = XDecodeTexture(destination);
	if (si.format != di.format || !si.linear || !di.linear) return;
	UINT bytes = XBitsPerPixel(si.format) / 8;
	RECT all = { 0, 0, (LONG)si.width, (LONG)si.height };
	for (UINT i = 0; i < (count ? count : 1); i++) {
		RECT r = rects ? rects[i] : all;
		POINT p = points ? points[i] : POINT{ r.left, r.top };
		for (LONG y = r.top; y < r.bottom; y++)
			memcpy((BYTE *)destination->Data + (p.y + y - r.top) * di.pitch + p.x * bytes,
			       (BYTE *)source->Data + y * si.pitch + r.left * bytes, (r.right - r.left) * bytes);
	}
	HostTextureTouched(destination->Data);
}

void __fastcall D3DDevice_SetRenderState_Simple(DWORD, DWORD) {}

#define STATE_SETTER(name, index) \
	void __stdcall D3DDevice_SetRenderState_##name(DWORD value) { D3D__RenderState[index] = value; }
STATE_SETTER(PSTextureModes, RS_PSTEXTUREMODES)
STATE_SETTER(VertexBlend, RS_VERTEXBLEND)
STATE_SETTER(FogColor, RS_FOGCOLOR)
STATE_SETTER(FillMode, RS_FILLMODE)
STATE_SETTER(BackFillMode, RS_BACKFILLMODE)
STATE_SETTER(TwoSidedLighting, RS_TWOSIDEDLIGHTING)
STATE_SETTER(NormalizeNormals, RS_NORMALIZENORMALS)
STATE_SETTER(ZEnable, RS_ZENABLE)
STATE_SETTER(StencilEnable, RS_STENCILENABLE)
STATE_SETTER(StencilFail, RS_STENCILFAIL)
STATE_SETTER(FrontFace, RS_FRONTFACE)
STATE_SETTER(CullMode, RS_CULLMODE)
STATE_SETTER(TextureFactor, RS_TEXTUREFACTOR)
STATE_SETTER(ZBias, RS_ZBIAS)
STATE_SETTER(LogicOp, RS_LOGICOP)
STATE_SETTER(EdgeAntiAlias, RS_EDGEANTIALIAS)
STATE_SETTER(MultiSampleAntiAlias, RS_MULTISAMPLEANTIALIAS)
STATE_SETTER(MultiSampleMask, RS_MULTISAMPLEMASK)
STATE_SETTER(MultiSampleMode, RS_MULTISAMPLEMODE)
STATE_SETTER(MultiSampleRenderTargetMode, RS_MULTISAMPLERTMODE)
STATE_SETTER(ShadowFunc, RS_SHADOWFUNC)
STATE_SETTER(LineWidth, RS_LINEWIDTH)
STATE_SETTER(Dxt1NoiseEnable, RS_DXT1NOISE)
STATE_SETTER(YuvEnable, RS_YUVENABLE)
STATE_SETTER(OcclusionCullEnable, RS_OCCLUSIONCULL)
STATE_SETTER(StencilCullEnable, RS_STENCILCULL)
STATE_SETTER(RopZCmpAlwaysRead, RS_ROPZCMPALWAYSREAD)
STATE_SETTER(RopZRead, RS_ROPZREAD)
STATE_SETTER(DoNotCullUncompressed, RS_DONOTCULLUNCOMPRESSED)

void __stdcall D3DDevice_SetTextureState_TexCoordIndex(DWORD stage, DWORD value) { D3D__TextureState[stage][TSS_TEXCOORDINDEX] = value; }
void __stdcall D3DDevice_SetTextureState_BorderColor(DWORD stage, DWORD value) { D3D__TextureState[stage][TSS_BORDERCOLOR] = value; }
void __stdcall D3DDevice_SetTextureState_ColorKeyColor(DWORD stage, DWORD value) { D3D__TextureState[stage][TSS_COLORKEYCOLOR] = value; }
void __stdcall D3DDevice_SetTextureState_BumpEnv(DWORD stage, DWORD type, DWORD value) { D3D__TextureState[stage][type] = value; }

void __stdcall D3DDevice_SetTransform(DWORD state, const XMatrix * matrix) {
	if (state >= TS_MAX) return;
	if (memcmp(&s_transforms[state], matrix, sizeof *matrix)) s_transforms[state] = *matrix, s_transformed++;
	// the game culls against the 4:3 view, so widen its two side planes to the window
	if (state == TS_PROJECTION && (const void *)matrix == (const void *)&g_projectionBuffer && s_wideScale < 1.0f) {
		float tangent = matrix->m[2][3] / s_wideScale;
		float length = sqrtf(1.0f + tangent * tangent);
		g_viewVolume[1][0] = length;
		g_viewVolume[1][1] = -tangent;
		g_viewVolume[2][0] = length;
		g_viewVolume[2][1] = tangent;
	}
}

void __stdcall D3DDevice_GetTransform(DWORD state, XMatrix * matrix) {
	if (state < TS_MAX) *matrix = s_transforms[state];
}

void __stdcall D3DDevice_SetTexture(DWORD stage, XPixelContainer * texture) {
	if (stage < 4) s_textures[stage] = texture;
}

void __stdcall D3DDevice_GetTexture(DWORD stage, XPixelContainer ** out) {
	*out = stage < 4 ? s_textures[stage] : nullptr;
	if (*out) D3DResource_AddRef(*out);
}

void __stdcall D3DDevice_SetStreamSource(UINT stream, XResource * buffer, UINT stride) {
	if (stream < 16) s_streams[stream] = { buffer, stride };
}

void __stdcall D3DDevice_SetIndices(XResource * indices, UINT base) {
	D3D__IndexData = indices ? (DWORD *)indices->Data : nullptr;
	s_baseVertex = base;
}

void __stdcall D3DDevice_SetShaderConstantMode(DWORD mode) { s_constantMode = mode; }

void __stdcall D3DDevice_SetVertexShaderConstant(INT index, const void * data, DWORD count) {
	int first = index + 96;
	if (first < 0 || first >= 192) return;
	if (first + count > 192) count = 192 - first;
	memcpy(s_constants[first], data, count * 16);
}

// Returns S_OK, which the game reads (x64/include/xtl_d3d8.h)
LONG __stdcall D3DDevice_SetLight(DWORD index, const XLight * light) {
	if (index < 32) s_lights[index] = *light;
	return 0;
}

LONG __stdcall D3DDevice_LightEnable(DWORD index, BOOL enable) {
	if (index < 32) s_lightOn[index] = enable != 0;
	return 0;
}

void __stdcall D3DDevice_SetMaterial(const XMaterial * material) { s_material = *material; }

void __stdcall D3DDevice_SetGammaRamp(DWORD, const void *) {}

void __stdcall D3DDevice_GetGammaRamp(BYTE * ramp) {
	for (int c = 0; c < 3; c++)
		for (int i = 0; i < 256; i++) ramp[c * 256 + i] = (BYTE)i;
}

void __stdcall D3DDevice_SetTile(DWORD, const void *) {}
void __stdcall D3DDevice_GetTile(DWORD, void * tile) { memset(tile, 0, 24); }

}  // extern "C"

struct PixelShaderObject {
	DWORD definition[60];     // D3DPIXELSHADERDEF
};

extern "C" {

HRESULT __stdcall D3DDevice_CreatePixelShader(const DWORD * definition, DWORD * handle) {
	PixelShaderObject * shader = new PixelShaderObject;
	memcpy(shader->definition, definition, sizeof shader->definition);
	*handle = NewHandle(shader, 8);
	return S_OK;
}

void __stdcall D3DDevice_DeletePixelShader(DWORD handle) {
	PixelShaderObject * shader = (PixelShaderObject *)HandleObject(handle);
	if (shader && s_pixelShader == shader->definition) s_pixelShader = nullptr;
	if (shader) ForgetHandle(handle);
	delete shader;
}

void __stdcall D3DDevice_SetPixelShader(DWORD handle) {
	PixelShaderObject * shader = (PixelShaderObject *)HandleObject(handle);
	s_pixelShader = shader ? shader->definition : nullptr;
	if (shader) {
		// the definition starts with the render states in the same order
		memcpy(D3D__RenderState, shader->definition, 57 * sizeof(DWORD));
		D3D__RenderState[RS_PSTEXTUREMODES] = shader->definition[54];
		D3D__RenderState[RS_PSDOTMAPPING] = shader->definition[55];
		D3D__RenderState[RS_PSINPUTTEXTURE] = shader->definition[56];
	}
}

static DWORD PackColour(const float * f) {
	auto byte = [](float v) { return (DWORD)(std::min(std::max(v, 0.0f), 1.0f) * 255.0f + 0.5f); };
	return byte(f[3]) << 24 | byte(f[0]) << 16 | byte(f[1]) << 8 | byte(f[2]);
}

void __stdcall D3DDevice_SetPixelShaderConstant(DWORD index, const float * data, DWORD count) {
	if (!s_pixelShader) return;
	DWORD mapping0 = s_pixelShader[57], mapping1 = s_pixelShader[58], mappingFinal = s_pixelShader[59];
	for (DWORD n = 0; n < count; n++, index++, data += 4) {
		DWORD colour = PackColour(data);
		for (int stage = 0; stage < 8; stage++) {
			if (((mapping0 >> (4 * stage)) & 15) == index) D3D__RenderState[RS_PSCONSTANT0 + stage] = colour;
			if (((mapping1 >> (4 * stage)) & 15) == index) D3D__RenderState[RS_PSCONSTANT1 + stage] = colour;
		}
		if ((mappingFinal & 15) == index) D3D__RenderState[RS_PSFINALCONSTANT0] = colour;
		if (((mappingFinal >> 4) & 15) == index) D3D__RenderState[RS_PSFINALCONSTANT1] = colour;
	}
}

}  // extern "C"

struct Slot {
	BYTE stream, type;
	WORD offset;
};

struct VertexLayout {
	Slot slot[16] = {};
	uint16_t attributes = 0;
	uint16_t streams = 0;   // one bit per stream its attributes are read from
};

struct VertexShaderObject {
	VertexLayout layout;
	std::vector<DWORD> program;
	std::vector<std::pair<DWORD, std::vector<float>>> constants;
	uint64_t id = 0;
	uint64_t serial = 0;        // unique per object, since a later one may get the same address
	UINT constantCount = 1;     // c registers its shader has (ProgramConstantCount)
	// host shader for each set of supplied attributes (see ProgramShader)
	struct { uint16_t attributes; gpu::Shader * shader; } shaders[4] = {};
	int shaderCount = 0;
};

static std::unordered_map<uint64_t, VertexShaderObject *> s_programs;   // by id
static DWORD s_vertexHandle = 2;
static VertexLayout s_fvfLayout;
static DWORD s_fvfOfLayout = 0xFFFFFFFF;

static UINT TypeSize(BYTE type) {
	UINT count = type >> 4;
	switch (type & 15) {
	case 0: return 4;                               // D3DCOLOR
	case 1: case 5: return 2 * count;               // shorts
	case 4: return count;                           // bytes
	case 6: return 4;                               // packed 11,11,10
	case 2: return type == 0x72 ? 12 : 4 * count;   // floats
	default: return 0;
	}
}

static void ParseDeclaration(const DWORD * token, VertexShaderObject & shader) {
	UINT stream = 0, offset = 0;
	for (; *token != 0xFFFFFFFF; token++) {
		DWORD t = *token;
		switch (t >> 29) {
		case 1:
			stream = t & 15;
			offset = 0;
			break;
		case 2:
			if (t & 0x10000000) {
				UINT n = (t >> 16) & 15;
				offset += (t & 0x08000000) ? n : 4 * n;
			} else {
				UINT reg = t & 31;
				BYTE type = (BYTE)(t >> 16);
				if (type != 0x02 && reg < 16) {
					shader.layout.slot[reg] = { (BYTE)stream, type, (WORD)offset };
					shader.layout.attributes |= 1 << reg;
					shader.layout.streams |= 1 << stream;
				}
				offset += TypeSize(type);
			}
			break;
		case 4: {
			UINT n = (t >> 25) & 15;
			shader.constants.push_back({ t & 255, std::vector<float>((const float *)(token + 1), (const float *)(token + 1 + 4 * n)) });
			token += 4 * n;
			break;
		}
		}
	}
}

static void LayoutFromFvf(DWORD fvf, VertexLayout & layout) {
	layout = VertexLayout();
	WORD offset = 0;
	auto add = [&](int reg, BYTE type) {
		layout.slot[reg] = { 0, type, offset };
		layout.attributes |= 1 << reg;
		layout.streams = 1;
		offset += (WORD)TypeSize(type);
	};
	DWORD position = fvf & 0xE;
	if (position == 4) {
		add(0, 0x42);
	} else if (position) {
		add(0, 0x32);
		if (position >= 6) {
			int weights = (position - 4) / 2;
			add(1, (BYTE)(weights << 4 | 2));
		}
	}
	if (fvf & 0x10) add(2, 0x32);
	if (fvf & 0x40) add(3, 0x40);
	if (fvf & 0x80) add(4, 0x40);
	int count = (fvf >> 8) & 15;
	static const BYTE sizes[4] = { 0x22, 0x32, 0x42, 0x12 };
	for (int i = 0; i < count && i < 4; i++) add(9 + i, sizes[(fvf >> (16 + 2 * i)) & 3]);
}

static VertexShaderObject * CurrentProgramObject() {
	return (s_vertexHandle & 1) ? (VertexShaderObject *)HandleObject(s_vertexHandle - 1) : nullptr;
}

static const VertexLayout & CurrentLayout() {
	if (VertexShaderObject * object = CurrentProgramObject()) return object->layout;
	if (s_fvfOfLayout != s_vertexHandle) {
		LayoutFromFvf(s_vertexHandle, s_fvfLayout);
		s_fvfOfLayout = s_vertexHandle;
	}
	return s_fvfLayout;
}

extern "C" {

HRESULT __stdcall D3DDevice_CreateVertexShader(const DWORD * declaration, const DWORD * function, DWORD * handle, DWORD) {
	VertexShaderObject * shader = new (AlignedAlloc(sizeof(VertexShaderObject), 16)) VertexShaderObject;
	static uint64_t serials;
	shader->serial = ++serials;
	if (declaration) ParseDeclaration(declaration, *shader);
	if (function) {
		UINT length = function[0] >> 16;
		shader->program.assign(function + 1, function + 1 + 4 * length);
		uint64_t hash = 0xCBF29CE484222325ull;
		for (DWORD word : shader->program) hash = (hash ^ word) * 0x100000001B3ull;
		shader->id = hash;
		shader->constantCount = ProgramConstantCount(shader->program.data(), length);
		s_programs[hash] = shader;
	}
	*handle = NewHandle(shader, 0) | 1;
	return S_OK;
}

void __stdcall D3DDevice_DeleteVertexShader(DWORD handle) {
	VertexShaderObject * shader = (VertexShaderObject *)HandleObject(handle - 1);
	if (!shader) return;
	ForgetHandle(handle - 1);
	if (s_vertexHandle == handle) s_vertexHandle = 2;
	if (auto it = s_programs.find(shader->id); it != s_programs.end() && it->second == shader) s_programs.erase(it);
	shader->~VertexShaderObject();
	AlignedFree(shader);
}

void __stdcall D3DDevice_SetVertexShader(DWORD handle) {
	s_vertexHandle = handle;
	if (VertexShaderObject * shader = CurrentProgramObject())
		for (auto & [address, values] : shader->constants)
			if (address + values.size() / 4 <= 192) memcpy(s_constants[address], values.data(), values.size() * 4);
	// like the Xbox's SetVertexShader: colours missing from the vertices are white diffuse and black specular,
	// whatever SetVertexData left there
	VertexShaderObject * object = CurrentProgramObject();
	if (object && !object->program.empty()) return;
	uint16_t attributes = CurrentLayout().attributes;
	static const float white[4] = { 1, 1, 1, 1 }, black[4] = { 0, 0, 0, 0 };
	if (!(attributes & 1 << 3)) memcpy(s_vertexData[3], white, 16);
	if (!(attributes & 1 << 4)) memcpy(s_vertexData[4], black, 16);
	if (!(attributes & 1 << 7)) memcpy(s_vertexData[7], white, 16);
	if (!(attributes & 1 << 8)) memcpy(s_vertexData[8], black, 16);
}

}  // extern "C"

// Logs a shader that doesn't compile and writes its source to shaderN.hlsl
void HostShaderFailed(const std::string & source, const char * errors) {
	HostLog("shader failed:\n%.1500s", errors);
	static volatile LONG dumps;
	char name[32];
	snprintf(name, sizeof name, "shader%ld.hlsl", InterlockedIncrement(&dumps) - 1);
	if (FILE * file = fopen(name, "w")) {
		fputs(source.c_str(), file);
		fclose(file);
	}
}

#ifdef JET2_TESTS
#include "shaders.inc"
#else
static const bool s_seeing = false;
static void SeenShaders(const VertexShaderObject *, const uint32_t *, uint16_t, const uint32_t *) {}
static void SeenDraw(const gpu::State &, bool, bool) {}
#endif

// Shaders compile on worker threads, and their draws are skipped until they're ready. Cached ones (in shaders\) load
// at once, or the boost's first frame would be black. The device is free threaded, s_shaderLock guards the maps.
static SRWLOCK s_shaderLock = SRWLOCK_INIT;
static std::unordered_map<std::string, gpu::Shader *> s_vertexShaders;
static std::unordered_map<std::string, gpu::Shader *> s_pixelShaders;
static std::vector<std::function<void()>> s_compileJobs;
static std::atomic<int> s_compiling;
int HostCompiling() { return s_compiling; }
static CONDITION_VARIABLE s_compileReady = CONDITION_VARIABLE_INIT;

static unsigned __stdcall CompileThread(void *) {
	g_systemHeap = true;
	for (;;) {
		AcquireSRWLockExclusive(&s_shaderLock);
		while (s_compileJobs.empty()) SleepConditionVariableSRW(&s_compileReady, &s_shaderLock, INFINITE, 0);
		std::function<void()> job = std::move(s_compileJobs.back());
		s_compileJobs.pop_back();
		ReleaseSRWLockExclusive(&s_shaderLock);
		job();
		s_compiling--;
	}
}

// Called with s_shaderLock held.
static void QueueCompile(std::function<void()> job) {
	static bool started = [] {
		SYSTEM_INFO info;
		GetSystemInfo(&info);
		int threads = HostSpecs() ? (int)info.dwNumberOfProcessors : std::clamp((int)info.dwNumberOfProcessors - 2, 1, 8);
		for (int i = 0; i < threads; i++) {
			HANDLE thread = (HANDLE)_beginthreadex(nullptr, 0, CompileThread, nullptr, 0, nullptr);
			if (!HostSpecs()) SetThreadPriority(thread, THREAD_PRIORITY_BELOW_NORMAL);
			CloseHandle(thread);
		}
		return true;
	}();
	s_compileJobs.push_back(std::move(job));
	s_compiling++;
	g_spentCount[SPENT_COMPILE]++;
	WakeConditionVariable(&s_compileReady);
}

static gpu::Shader * ShaderFor(std::unordered_map<std::string, gpu::Shader *> & shaders, const std::string & key,
                               gpu::Stage stage, uint16_t attributes, const std::function<std::string()> & write) {
	AcquireSRWLockExclusive(&s_shaderLock);
	auto it = shaders.find(key);
	if (it != shaders.end()) {
		gpu::Shader * shader = it->second;
		ReleaseSRWLockExclusive(&s_shaderLock);
		return shader;
	}
	shaders[key] = nullptr;
	std::string source = write();
	auto job = [&shaders, key, source, stage, attributes] {
		gpu::Shader * shader = g_gpu->CreateShader(stage, source, attributes);
		if (!shader) return;
		AcquireSRWLockExclusive(&s_shaderLock);
		shaders[key] = shader;
		ReleaseSRWLockExclusive(&s_shaderLock);
	};
	if (!s_seeing && !g_gpu->ShaderCached(stage, source)) {
		QueueCompile(std::move(job));
		ReleaseSRWLockExclusive(&s_shaderLock);
		return nullptr;
	}
	ReleaseSRWLockExclusive(&s_shaderLock);
	job();
	AcquireSRWLockShared(&s_shaderLock);
	gpu::Shader * shader = shaders[key];
	ReleaseSRWLockShared(&s_shaderLock);
	return shader;
}

// Between HostAskShaders(1) and (0) draws only ask for their shaders. (0) returns whether all were ready.
static bool s_asking, s_askReady;
extern "C" int HostAskShaders(int on) {
	if (on) s_askReady = true;
	s_asking = on;
	return s_askReady && !s_unseen;
}

static gpu::Shader * VertexShaderFor(const std::string & key, uint16_t attributes, const VertexShaderObject * program,
                                     const uint32_t * fixed) {
	return ShaderFor(s_vertexShaders, key, gpu::STAGE_VERTEX, attributes, [&] {
		return program ? ProgramVertexSource(program->program.data(), (UINT)program->program.size() / 4, attributes)
		               : FixedVertexSource(fixed, attributes);
	});
}

static gpu::Shader * PixelShaderFor(const uint32_t * key) {
	static std::string name;
	name.assign((const char *)key, PIXEL_KEY_SIZE * 4);
	return ShaderFor(s_pixelShaders, name, gpu::STAGE_PIXEL, 0, [&] { return PixelSource(key, PIXEL_KEY_SIZE); });
}

// ShaderFor takes a lock and hashes a string, so draws look here first (game thread only)
static uint64_t Mix(uint64_t h) {
	h ^= h >> 32;
	h *= 0x9E3779B97F4A7C15ull;
	return h ^ h >> 29;
}

static gpu::Shader * ProgramShader(VertexShaderObject * object, uint16_t attributes) {
	auto & shaders = object->shaders;
	int & count = object->shaderCount;
	for (int i = 0; i < count; i++)
		if (shaders[i].attributes == attributes) return shaders[i].shader;
	static std::string key;
	key.assign("p");
	key.append((const char *)&object->id, sizeof object->id);
	key.append((const char *)&attributes, sizeof attributes);
	gpu::Shader * shader = VertexShaderFor(key, attributes, object, nullptr);
	if (shader && count < 4) shaders[count++] = { attributes, shader };
	return shader;
}

struct FixedKey {
	uint32_t fixed[4], attributes;
	bool operator==(const FixedKey & o) const { return !memcmp(this, &o, sizeof *this); }
};
struct FixedKeyHash {
	size_t operator()(const FixedKey & k) const {
		return (size_t)Mix(Mix(Mix(k.fixed[0] | (uint64_t)k.fixed[1] << 32) ^ (k.fixed[2] | (uint64_t)k.fixed[3] << 32)) ^ k.attributes);
	}
};

static gpu::Shader * FixedShader(const uint32_t * fixed, uint16_t attributes) {
	static std::unordered_map<FixedKey, gpu::Shader *, FixedKeyHash> found;
	static FixedKey last;
	static gpu::Shader * lastShader;
	FixedKey k = { { fixed[0], fixed[1], fixed[2], fixed[3] }, attributes };
	if (lastShader && k == last) return lastShader;
	auto it = found.find(k);
	gpu::Shader * shader;
	if (it != found.end()) {
		shader = it->second;
	} else {
		static std::string key;
		key.assign("f");
		key.append((const char *)fixed, 16);
		key.append((const char *)&attributes, sizeof attributes);
		shader = VertexShaderFor(key, attributes, nullptr, fixed);
		if (!shader) return nullptr;
		found[k] = shader;
	}
	last = k;
	lastShader = shader;
	return shader;
}

// Pixel key words past this are unused (shaders.cpp, MakePixelKey)
constexpr int PIXEL_KEY_USED = 48;
struct PixelKey {
	uint32_t words[PIXEL_KEY_USED];
	bool operator==(const PixelKey & o) const { return !memcmp(words, o.words, sizeof words); }
};
struct PixelKeyHash {
	size_t operator()(const PixelKey & k) const {
		return (size_t)HostHashBytes(k.words, sizeof k.words);
	}
};

static gpu::Shader * PixelShader(const uint32_t * key) {
	static std::unordered_map<PixelKey, gpu::Shader *, PixelKeyHash> found;
	static PixelKey last;
	static gpu::Shader * lastShader;
	if (lastShader && !memcmp(key, last.words, sizeof last.words)) return lastShader;
	PixelKey k;
	memcpy(k.words, key, sizeof k.words);
	auto it = found.find(k);
	gpu::Shader * shader;
	if (it != found.end()) {
		shader = it->second;
	} else {
		shader = PixelShaderFor(key);
		if (!shader) return nullptr;
		found[k] = shader;
	}
	last = k;
	lastShader = shader;
	return shader;
}

// For a first start (host/specs.cpp), what tools/shaderlist.py saw the game use
static gpu::Shader * ListedVertex(const uint32_t * v) {
	if (!(v[0] >> 16)) return FixedShader(v + 1, (uint16_t)v[0]);
	auto it = s_programs.find(v[1] | (uint64_t)v[2] << 32);
	return it == s_programs.end() ? nullptr : ProgramShader(it->second, (uint16_t)v[0]);
}

static const uint32_t * ListedPixel(int n) {
	static const std::vector<uint32_t> keys = [] {
		std::vector<uint32_t> all((size_t)LISTED_PIXEL_COUNT * PIXEL_KEY_SIZE);
		const uint32_t * p = LISTED_PIXELS;
		for (int i = 0; i < LISTED_PIXEL_COUNT; i++) {
			uint64_t used = p[0] | (uint64_t)p[1] << 32;
			p += 2;
			for (int w = 0; w < PIXEL_KEY_USED; w++) if (used >> w & 1) all[(size_t)i * PIXEL_KEY_SIZE + w] = *p++;
		}
		return all;
	}();
	return &keys[(size_t)n * PIXEL_KEY_SIZE];
}

void HostCompileListed() {
	for (const auto & v : LISTED_VERTICES) ListedVertex(v);
	for (int i = 0; i < LISTED_PIXEL_COUNT; i++) PixelShader(ListedPixel(i));
}

// The driver compiles its own part when something is first drawn, so this draws every listed state once into a small
// picture nobody sees: some each call. Returns how far it is, 1 at the end. samples above 1: only what's multisampled.
double HostDrawListed(UINT samples) {
	static const int count = (int)std::size(LISTED_DRAWS);
	static gpu::Texture * colour, * depth;
	static UINT of;
	static int at;
	if (of != samples) {
		of = samples, at = 0;
		gpu::TextureDesc desc;
		desc.width = desc.height = 16;
		desc.target = true;
		desc.samples = samples;
		if (s_hdr) desc.format = gpu::FORMAT_FLOAT16;
		colour = g_gpu->CreateTexture(desc, nullptr);
		desc.format = gpu::FORMAT_DEPTH;
		desc.readDepth = s_hdr;
		depth = g_gpu->CreateTexture(desc, nullptr);
	}
	static const float vertices[3 * 64] = {};
	static const uint8_t constants[4096] = {};
	static const uint32_t indices[3] = { 0, 1, 2 };
	std::vector<gpu::Draw> draws;
	for (; draws.size() < 64 && at < count; at++) {
		const uint32_t * l = LISTED_DRAWS[at];
		if (samples > 1 && !(l[2] & 1)) continue;
		gpu::Draw d;
		memset(&d, 0, sizeof d);
		d.vertexShader = ListedVertex(LISTED_VERTICES[l[0]]);
		d.pixelShader = PixelShader(ListedPixel(l[1]));
		if (!d.vertexShader || !d.pixelShader || !colour || !depth) continue;
		d.colour = colour;
		d.depth = l[2] & 2 ? depth : nullptr;
		d.viewport[2] = d.viewport[3] = 16;
		d.scissor = { 0, 0, 1, 1 };
		memcpy(&d.state, l + 3, sizeof d.state);
		d.vertexConstants = d.pixelConstants = constants;
		d.vertexConstantBytes = sizeof constants, d.pixelConstantBytes = 1024;
		d.vertices = vertices;
		d.stride = std::popcount(LISTED_VERTICES[l[0]][0] & 0xFFFF) * 16;
		d.vertexCount = d.indexCount = 3;
		d.indices = indices;
		draws.push_back(d);
	}
	g_gpu->Prepare(draws.data(), (int)draws.size());
	for (const gpu::Draw & d : draws) g_gpu->Submit(d);
	g_gpu->Finish();
	return at / (double)count;
}

// Vertex shader constants, as declared in shaders.cpp: a common header, then a program's c registers or the fixed
// pipeline's. A draw sends only what its shader reads.
struct VertexHeader {
	float screen[4];
	float screenView[4];
	float depthRange[4];
	float reverse[4];
	float defaults[16][4];
};

struct ProgramConstants {
	VertexHeader head;
	float c[192][4];
};

struct FixedConstants {
	VertexHeader head;
	XMatrix worldViewProjection, worldView, view, texture[4];
	XMatrix normal;   // NormalMatrix of worldView
	float materialDiffuse[4], materialAmbient[4], materialSpecular[4], materialEmissive[4];
	float materialPower[4];
	float ambient[4];
	struct { float diffuse[4], specular[4], ambient[4], position[4], direction[4], attenuation[4]; } lights[8];
};

struct PixelConstants {
	float constant0[8][4], constant1[8][4];
	float finalConstant0[4], finalConstant1[4];
	float fogColour[4], textureFactor[4], alphaReference[4];
	float textureScale[4][4];
	float bumpMatrix[4][4], bumpLuminance[4][4];
	float glow[4];   // only in the light shaders
	float snow[SNOW_CONSTANTS][4];   // only in the snow shaders
};

// One draw, filled in by Prepare. Its constants are in s_programConstants or s_fixedConstants and s_pixelConstants,
// which the next draw overwrites, so send it first.
struct DrawRecord {
	gpu::Draw draw;
	gpu::Texture * copyTo, * copyFrom;   // copy made first when a target is sampled while drawn to
};
static ProgramConstants s_programConstants;
static FixedConstants s_fixedConstants;
static PixelConstants s_pixelConstants;
static const Glow * s_drawGlow;   // of the last draw

static void Unpack(DWORD colour, float * out) {
	out[0] = ((colour >> 16) & 255) / 255.0f;
	out[1] = ((colour >> 8) & 255) / 255.0f;
	out[2] = (colour & 255) / 255.0f;
	out[3] = (colour >> 24) / 255.0f;
}

static float AsFloat(DWORD v) {
	float f;
	memcpy(&f, &v, 4);
	return f;
}

static XMatrix Multiply(const XMatrix & a, const XMatrix & b) {
	XMatrix r;
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
	return r;
}

// Combined transforms, rebuilt when one changes
struct Transforms {
	XMatrix worldView, worldViewProjection;
};
static const Transforms & Together() {
	static Transforms t;
	static unsigned of;
	if (of != s_transformed) {
		of = s_transformed;
		t.worldView = Multiply(s_transforms[TS_WORLD], s_transforms[TS_VIEW]);
		t.worldViewProjection = Multiply(t.worldView, s_transforms[TS_PROJECTION]);
	}
	return t;
}

// Returns the inverse transpose of the world-view 3x3, for normals as row vectors. Not normalized unless the game
// asks (NORMALIZENORMALS), because the Xbox lit scaled models by their rescaled normals (the race markers'
// portraits).
static XMatrix NormalMatrix(const XMatrix & a) {
	const float (*m)[4] = a.m;
	float c00 = m[1][1] * m[2][2] - m[1][2] * m[2][1], c01 = m[1][2] * m[2][0] - m[1][0] * m[2][2],
	      c02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
	float det = m[0][0] * c00 + m[0][1] * c01 + m[0][2] * c02;
	XMatrix r = {};
	r.m[3][3] = 1;
	if (det == 0) {   // not invertible: use the matrix itself
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++) r.m[i][j] = m[i][j];
		return r;
	}
	float k = 1 / det;
	// the inverse transpose
	r.m[0][0] = c00 * k;
	r.m[0][1] = c01 * k;
	r.m[0][2] = c02 * k;
	r.m[1][0] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * k;
	r.m[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * k;
	r.m[1][2] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * k;
	r.m[2][0] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * k;
	r.m[2][1] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * k;
	r.m[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * k;
	return r;
}

static uint8_t BlendFactor(DWORD v, bool alpha) {
	switch (v) {
	case 0: return gpu::BLEND_ZERO;
	case 1: return gpu::BLEND_ONE;
	case 0x300: return alpha ? gpu::BLEND_SRC_ALPHA : gpu::BLEND_SRC_COLOR;
	case 0x301: return alpha ? gpu::BLEND_INV_SRC_ALPHA : gpu::BLEND_INV_SRC_COLOR;
	case 0x302: return gpu::BLEND_SRC_ALPHA;
	case 0x303: return gpu::BLEND_INV_SRC_ALPHA;
	case 0x304: return gpu::BLEND_DEST_ALPHA;
	case 0x305: return gpu::BLEND_INV_DEST_ALPHA;
	case 0x306: return alpha ? gpu::BLEND_DEST_ALPHA : gpu::BLEND_DEST_COLOR;
	case 0x307: return alpha ? gpu::BLEND_INV_DEST_ALPHA : gpu::BLEND_INV_DEST_COLOR;
	case 0x308: return gpu::BLEND_SRC_ALPHA_SAT;
	case 0x8001: case 0x8003: return gpu::BLEND_FACTOR;
	case 0x8002: case 0x8004: return gpu::BLEND_INV_FACTOR;
	default: return gpu::BLEND_ONE;
	}
}

static uint8_t BlendOp(DWORD v) {
	switch (v) {
	case 0x800A: return gpu::OP_SUBTRACT;
	case 0x800B: case 0xF005: return gpu::OP_REV_SUBTRACT;
	case 0x8007: return gpu::OP_MIN;
	case 0x8008: return gpu::OP_MAX;
	default: return gpu::OP_ADD;
	}
}

static uint8_t Compare(DWORD v) { return (uint8_t)(v & 7); }

// Depth is reversed (1 near, 0 far) in a float buffer, because the Xbox's 24-bit depth makes distant layers flicker.
// The shaders compute it from w (shaders.cpp): reversed depth times w is C w + D, with C = 1 - m33 / m34 and D =
// -m43. Comparisons are swapped, a clear to z becomes 1 - z, and the shaders add the z bias.
static uint8_t ReverseCompare(uint8_t f) { return f == 1 ? 4 : f == 4 ? 1 : f == 3 ? 6 : f == 6 ? 3 : f; }   // swaps less and greater
static void ReverseDepth(float out[4]) {
	const XMatrix & p = s_transforms[TS_PROJECTION];
	bool perspective = p.m[0][2] == 0 && p.m[1][2] == 0 && p.m[0][3] == 0 && p.m[1][3] == 0 && p.m[3][3] == 0 && p.m[2][3] != 0;
	out[0] = perspective ? (float)(1.0 - (double)p.m[2][2] / p.m[2][3]) : 0;
	out[1] = perspective ? -p.m[3][2] : 0;
	out[2] = perspective;
	out[3] = (float)((int32_t)D3D__RenderState[RS_ZBIAS] * 16 / 16777216.0);
}

static uint8_t StencilOp(DWORD v) {
	switch (v) {
	case 0: return gpu::STENCIL_ZERO;
	case 0x1E01: return gpu::STENCIL_REPLACE;
	case 0x1E02: return gpu::STENCIL_INCR_SAT;
	case 0x1E03: return gpu::STENCIL_DECR_SAT;
	case 0x150A: return gpu::STENCIL_INVERT;
	case 0x8507: return gpu::STENCIL_INCR;
	case 0x8508: return gpu::STENCIL_DECR;
	default: return gpu::STENCIL_KEEP;
	}
}

static void FixedState(bool hasDepth, bool programmed, gpu::Draw & r) {
	const DWORD * rs = D3D__RenderState;
	gpu::State & s = r.state;
	memset(&s, 0, sizeof s);
	s.blendEnable = rs[RS_ALPHABLENDENABLE] != 0;
	s.srcColour = BlendFactor(rs[RS_SRCBLEND], false);
	s.dstColour = BlendFactor(rs[RS_DESTBLEND], false);
	s.srcAlpha = BlendFactor(rs[RS_SRCBLEND], true);
	s.dstAlpha = BlendFactor(rs[RS_DESTBLEND], true);
	s.blendOp = BlendOp(rs[RS_BLENDOP]);
	DWORD mask = rs[RS_COLORWRITEENABLE];
	s.writeMask = (mask & (1 << 16) ? 1 : 0) | (mask & (1 << 8) ? 2 : 0) | (mask & 1 ? 4 : 0) | (mask & (1 << 24) ? 8 : 0);
	Unpack(rs[RS_BLENDCOLOR], r.blendFactor);
	s.depthEnable = hasDepth && rs[RS_ZENABLE] != 0;
	s.depthWrite = rs[RS_ZWRITEENABLE] != 0 && !s_backdrop;
	// Additive draws of stage geometry (fixed function) don't write depth, or what's behind them goes missing
	// (Skyscraper District's searchlights). Additive parts of models (vertex programs) do, or their outline hulls
	// cover them (mystery tapes, graffiti souls).
	if (!programmed && rs[RS_ALPHABLENDENABLE] && rs[RS_DESTBLEND] == 1 /* D3DBLEND_ONE */)
		s.depthWrite = 0;
	s.depthFunc = ReverseCompare(Compare(rs[RS_ZFUNC]));
	s.stencilEnable = hasDepth && rs[RS_STENCILENABLE] != 0;
	s.stencilRead = (uint8_t)rs[RS_STENCILMASK];
	s.stencilWrite = (uint8_t)rs[RS_STENCILWRITEMASK];
	s.stencilFail = StencilOp(rs[RS_STENCILFAIL]);
	s.stencilDepthFail = StencilOp(rs[RS_STENCILZFAIL]);
	s.stencilPass = StencilOp(rs[RS_STENCILPASS]);
	s.stencilFunc = Compare(rs[RS_STENCILFUNC]);
	r.stencilRef = (uint8_t)(rs[RS_STENCILREF] & 255);
	s.wireframe = rs[RS_FILLMODE] == 0x1B01;
	s.cull = rs[RS_CULLMODE] == 0x900 ? gpu::CULL_FRONT : rs[RS_CULLMODE] == 0x901 ? gpu::CULL_BACK : gpu::CULL_NONE;
	s.depthBias = 0;   // added by the shaders (ReverseDepth)
}

// hd: an HD replacement (textures.cpp), always filtered and mipmapped because it's larger than the game's texture
static gpu::Sampler SamplerOf(int stage, bool smooth, bool hd) {
	const DWORD * t = D3D__TextureState[stage];
	auto address = [](DWORD v) -> uint8_t {
		switch (v) {
		case 2: return gpu::ADDRESS_MIRROR;
		case 3: case 5: return gpu::ADDRESS_CLAMP;
		case 4: return gpu::ADDRESS_BORDER;
		default: return gpu::ADDRESS_WRAP;
		}
	};
	gpu::Sampler s;
	memset(&s, 0, sizeof s);
	bool minLinear = smooth || t[TSS_MINFILTER] >= 2, magLinear = smooth || t[TSS_MAGFILTER] >= 2, mipLinear = t[TSS_MIPFILTER] >= 2;
	s.minLinear = minLinear;
	s.magLinear = magLinear;
	s.mipLinear = mipLinear;
	// the launcher's Anisotropic filtering applies to whatever the game filters
	s.anisotropic = t[TSS_MINFILTER] == 3 || (minLinear && g_options.anisotropy > 1);
	s.address[0] = address(t[TSS_ADDRESSU]);
	s.address[1] = address(t[TSS_ADDRESSV]);
	s.address[2] = address(t[TSS_ADDRESSW]);
	s.lodBias = std::clamp(AsFloat(t[TSS_MIPMAPLODBIAS]), -8.0f, 8.0f);
	if (!(s.lodBias == s.lodBias)) s.lodBias = 0;
	s.maxAnisotropy = (uint8_t)std::clamp<UINT>(std::max<UINT>(t[TSS_MAXANISOTROPY], g_options.anisotropy), 1, 16);
	Unpack(t[TSS_BORDERCOLOR], s.border);
	s.maxLod = t[TSS_MIPFILTER] == 0 ? 0 : 1000.0f;
	if (hd) {
		s.minLinear = s.magLinear = s.mipLinear = 1;
		s.maxLod = 1000.0f;
	}
	return s;
}

// Where widescreen puts a 4:3 draw. PLACE_EXTEND is for full-width menu backdrops: in the middle, with the outer
// columns stretched over the side bars (PLACE_BAR_LEFT and _RIGHT).
enum Place { PLACE_MIDDLE, PLACE_STRETCH, PLACE_EXTEND, PLACE_BAR_LEFT, PLACE_BAR_RIGHT,
             PLACE_UNKNOWN /* from PlaceQuick: depends on the vertices */ };
static const float BAR_COLUMN = 8.0f;   // the column stretched over the bars, in pixels from the picture's edge
static float s_placeMove;   // how far to move this draw (see TitleDraw), in target pixels before narrowing
static float s_placeLow, s_placeHigh, s_placeTop, s_placeBottom;   // extent of the last draw placed, for dumps
static float s_placeW;   // w of the last draw placed, for dumps

static const char * PlaceName(int place) {
	static const char * names[] = { "middle", "stretch", "extend", "bar-left", "bar-right" };
	return place >= 0 && place < (int)(sizeof names / sizeof *names) ? names[place] : "?";
}

static std::vector<float> s_fetched;      // the draw's vertices, one float4 per attribute
static std::vector<uint32_t> s_expanded;   // its indices, as lists

// Writes a dump line to the open report (F12) or the log (JSRF_DUMP)
static bool s_dumpToReport;
static void out(const char * format, ...) {
	char line[2048];
	va_list args;
	va_start(args, format);
	vsnprintf(line, sizeof line, format, args);
	va_end(args);
	if (s_dumpToReport) fprintf(s_report, "%s\n", line);
	else HostLog("%s", line);
}

// JSRF_DUMP=n (or tSECONDS) logs the state of every draw in that frame and writes each shader to dumpNNN.hlsl. F12
// puts the draws in its report.
extern "C" int HostCurrentDrawAction(void ** vtable);   // src/JSRF/Event/HostGlue.cpp

// Whether this frame's draws are dumped (JSRF_DUMP, F12). They then skip the geometry cache, because the dump needs
// their vertices.
static bool Dumping() {
	static long frame = [] { const char * v = getenv("JSRF_DUMP"); return v && *v != 't' ? atol(v) : -1; }();
	// JSRF_DUMP=t47: the first frame after 47 seconds
	static double after = [] { const char * v = getenv("JSRF_DUMP"); return v && *v == 't' ? atof(v + 1) : -1.0; }();
	if (after >= 0 && frame < 0 && Seconds() >= after) frame = (long)s_swapCount + 1;
	return (long)s_swapCount == frame || (s_report && (long)s_swapCount == s_reportFrame);
}

static void DumpDraw(const VertexShaderObject * program, const uint32_t * fixed, uint16_t attributes,
                     const uint32_t * pixelKey, Place place) {
	if (!Dumping()) return;
	bool report = s_report && (long)s_swapCount == s_reportFrame;
	s_dumpToReport = report;
	static std::map<std::string, int> written;
	auto save = [&](const std::string & source) {
		auto it = written.find(source);
		if (it != written.end()) return it->second;
		int n = (int)written.size();
		written[source] = n;
		char name[32];
		snprintf(name, sizeof name, "dump%03d.hlsl", n);
		if (FILE * file = fopen(name, "w")) {
			fputs(source.c_str(), file);
			fclose(file);
		}
		return n;
	};
	int vs = -1, ps = -1;
	if (!report) {
		vs = save(program ? ProgramVertexSource(program->program.data(), (UINT)program->program.size() / 4, attributes)
		                  : FixedVertexSource(fixed, attributes));
		ps = save(PixelSource(pixelKey, PIXEL_KEY_SIZE));
	}
	const DWORD * rs = D3D__RenderState;
	void * vtable;
	int action = HostCurrentDrawAction(&vtable);
	out("action %x vtable %p w %g", action, vtable, s_placeW);
	if (pixelKey[PIXEL_KEY_GLOW]) out("glow, stage %u", pixelKey[PIXEL_KEY_GLOW] - 1);
	out("draw %s vs%d ps%d place %s x %.0f-%.0f y %.0f-%.0f attr %04x fixed %08x %08x tex %d%d%d%d light %d amb %08x tf %08x",
	        program ? "prog" : "fixed", vs, ps, PlaceName(place), s_placeLow, s_placeHigh, s_placeTop, s_placeBottom, attributes, fixed[0], fixed[3], pixelKey[4] & 0xFF, pixelKey[5] & 0xFF, pixelKey[6] & 0xFF,
	        pixelKey[7] & 0xFF, rs[RS_LIGHTING], rs[RS_AMBIENT], rs[RS_TEXTUREFACTOR]);
	XTextureInfo target = XDecodeTexture(s_renderTarget);
	out("  target %p %ux%u viewport %u %u %u %u z %g-%g", s_renderTarget ? (void *)s_renderTarget->Data : nullptr, target.width,
	        target.height, s_viewport.X, s_viewport.Y, s_viewport.Width, s_viewport.Height, s_viewport.MinZ, s_viewport.MaxZ);
	{
		// the state that decides how it lands, and the first vertex as the game gave it
		out("  blend %u %x %x op %x | alpha test %u %x ref %u | z %u %x write %u | stencil %u %x ref %u pass %x | cull %x | write mask %x | combiners %s",
		        rs[RS_ALPHABLENDENABLE], rs[RS_SRCBLEND], rs[RS_DESTBLEND], rs[RS_BLENDOP], rs[RS_ALPHATESTENABLE],
		        rs[RS_ALPHAFUNC], rs[RS_ALPHAREF], rs[RS_ZENABLE], rs[RS_ZFUNC], rs[RS_ZWRITEENABLE], rs[RS_STENCILENABLE],
		        rs[RS_STENCILFUNC], rs[RS_STENCILREF], rs[RS_STENCILPASS], rs[RS_CULLMODE], rs[RS_COLORWRITEENABLE],
		        s_pixelShader ? "yes" : "no");
		for (int i = 0; i < 4; i++) {
			const XPixelContainer * t = s_textures[i];
			const DWORD * ts = D3D__TextureState[i];
			if (!t && ts[TSS_COLOROP] <= 1) continue;
			XTextureInfo info = t ? XDecodeTexture(t) : XTextureInfo{};
			auto it = t ? s_colourTargets.find(t->Data) : s_colourTargets.end();
			char what[96] = "none";
			if (t && it != s_colourTargets.end())
				snprintf(what, sizeof what, "render target %ux%u (drawn at %ux%u%s)", it->second->width, it->second->height,
				         it->second->hostWidth, it->second->hostHeight, it->second->wide ? ", widened" : "");
			else if (t)
				snprintf(what, sizeof what, "texture %ux%u format %x%s levels %u filter %u %u %u bias %g", info.width, info.height, info.format, info.linear ? " linear" : "", info.levels,
				         (unsigned)ts[TSS_MINFILTER], (unsigned)ts[TSS_MAGFILTER], (unsigned)ts[TSS_MIPFILTER], AsFloat(ts[TSS_MIPMAPLODBIAS]));
			out("  stage %d %s | colour %u %x %x alpha %u %x %x | address %u %u | coordinates %x transform %x | bump %g %g %g %g",
			        i, what, ts[TSS_COLOROP], ts[TSS_COLORARG1], ts[TSS_COLORARG2], ts[TSS_ALPHAOP], ts[TSS_ALPHAARG1],
			        ts[TSS_ALPHAARG2], ts[TSS_ADDRESSU], ts[TSS_ADDRESSV], ts[TSS_TEXCOORDINDEX], ts[TSS_TEXTURETRANSFORMFLAGS],
			        AsFloat(ts[TSS_BUMPENVMAT00]), AsFloat(ts[TSS_BUMPENVMAT01]), AsFloat(ts[TSS_BUMPENVMAT10]), AsFloat(ts[TSS_BUMPENVMAT11]));
			if (ts[TSS_TEXTURETRANSFORMFLAGS]) {
				const XMatrix & m = s_transforms[TS_TEXTURE0 + i];
				out("    texture matrix %g %g %g %g | %g %g %g %g | %g %g %g %g | %g %g %g %g", m.m[0][0], m.m[0][1], m.m[0][2], m.m[0][3],
				    m.m[1][0], m.m[1][1], m.m[1][2], m.m[1][3], m.m[2][0], m.m[2][1], m.m[2][2], m.m[2][3], m.m[3][0], m.m[3][1], m.m[3][2], m.m[3][3]);
			}
		}
		std::string line = "  vertex 0:";
		const float * v = s_fetched.data();
		for (int i = 0; i < 16 && !s_fetched.empty(); i++) {
			if (!(attributes & (1 << i))) continue;
			char part[96];
			snprintf(part, sizeof part, " v%d %g %g %g %g", i, v[0], v[1], v[2], v[3]);
			line += part;
			v += 4;
		}
		out("%s", line.c_str());
	}
	if (program) {
		const float (* c)[4] = s_programConstants.c;
		for (UINT i = 0; i < program->constantCount; i++)
			if (c[i][0] || c[i][1] || c[i][2] || c[i][3])
				out("  c%d %g %g %g %g", (int)i - 96, c[i][0], c[i][1], c[i][2], c[i][3]);
	} else {
		static const char * names[3] = { "world", "view", "projection" };
		static const int states[3] = { TS_WORLD, TS_VIEW, TS_PROJECTION };
		for (int k = 0; k < 3; k++) {
			const XMatrix & m = s_transforms[states[k]];
			out("  %s %g %g %g %g | %g %g %g %g | %g %g %g %g | %g %g %g %g", names[k], m.m[0][0], m.m[0][1],
			        m.m[0][2], m.m[0][3], m.m[1][0], m.m[1][1], m.m[1][2], m.m[1][3], m.m[2][0], m.m[2][1], m.m[2][2],
			        m.m[2][3], m.m[3][0], m.m[3][1], m.m[3][2], m.m[3][3]);
		}
	}
}

// A game texture's host texture, valid while both epochs are unchanged
struct TextureMemo {
	const XPixelContainer * texture;
	size_t data;
	DWORD format, size;
	unsigned textureEpoch, targetEpoch;
	bool found;
	HostTexture host;
};
static TextureMemo s_textureMemo[256];

extern "C" void * HostDrawActionObject(void);   // src/JSRF/Event/HostGlue.cpp

extern "C" void HostEndScene(void) {
	if (s_unseen) return;
	SnowOver();
	HdrEndScene();
	ShowAtPictureSize();
}

static void NextScene() {
	SnowDrawn();
	s_snowScene = nullptr;
	s_snowOver = false;
	s_hdrSceneDrawn = s_hdrSceneEnded = false;
	if (s_overlayDepth) s_overlayDepth = nullptr, s_targetEpoch++;
	s_scaleScene = false;
}

// Around the boost's quads, which show a picture that has its snow already
extern "C" void HostBoostQuads(int on) {
	if (s_unseen) return;
	if (s_asking) s_snowOver = on;
	else if (on) SnowOver(), s_snowOver = true;
	else if (HostPlayerViews() > 1) s_snowScene = nullptr, s_snowOver = false;   // the next player's scene
}

static SnowScreen s_drawScreen;
// What the snow does to a draw in the scene
static uint32_t SnowWord(const Bound & b, const VertexHeader & head, bool programmed, bool transformed, gpu::Texture * const views[4]) {
	const DWORD * rs = D3D__RenderState;
	if (!SnowReady() || s_snowOver || !b.depth) return 0;
	bool low = HostSnow() == SNOW_LOW;
	if (low && !transformed) {
		if (s_drawTinted) return SNOW_LOW_COVER;
		if (s_sky) return views[0] ? SNOW_LOW_SKY : 0;
		if (s_snowScene == b.colour->texture) return 0;
	}
	if (transformed) return rs[RS_STENCILENABLE] && rs[RS_ALPHABLENDENABLE] && rs[RS_DESTBLEND] == 0x303 && !views[0] && !HostDrawActionObject() ? SNOW_SHADE : 0;
	if (!head.reverse[2]) return 0;
	const XMatrix & p = s_transforms[TS_PROJECTION];
	float range = s_viewport.MaxZ - s_viewport.MinZ;
	s_drawScreen = { { (float)s_viewport.X, (float)s_viewport.Y, (float)s_viewport.Width, (float)s_viewport.Height },
	                 { (float)b.colour->width, (float)b.colour->height }, { (float)b.colour->hostWidth, (float)b.colour->hostHeight },
	                 head.screen[2], head.screen[3], p.m[0][0], p.m[1][1], p.m[2][3],
	                 1 - s_viewport.MaxZ + range * head.reverse[0], range * head.reverse[1] };
	if (s_sky) return SNOW_SKY;
	bool blended = rs[RS_ALPHABLENDENABLE] != 0;
	bool added = blended && rs[RS_DESTBLEND] == 1, times = blended && rs[RS_DESTBLEND] == 0;
	uint32_t word = SNOW_HAZE | (added ? SNOW_ADDED : 0) | (times ? SNOW_TIMES : 0);
	if (!views[0] || views[2] || views[3] || added) return low ? 0 : programmed && rs[RS_ZWRITEENABLE] ? word | SNOW_DUST : word;
	if (!rs[RS_ZWRITEENABLE]) return low ? 0 : word | (s_drawBox && !s_drawSteep && !times ? SNOW_COVER : 0);   // painted on the ground
	if (!programmed && !blended) s_snowScene = b.colour->texture, s_snowDepth = b.depth, s_snowScreen = s_drawScreen;
	if (low) return 0;
	if (s_drawSteep || g_snowless) return word;
	if (programmed) return SnowStands(s_constants + 96 + 11) ? word | SNOW_COVER | SNOW_DUST : word;   // c11: the first bone
	bool near = true;
	if (s_drawBox) {
		const XMatrix & m = Together().worldView;
		float away = 0, half = 0;
		for (int i = 0; i < 3; i++) {
			float at = s_drawBox[0] * m.m[0][i] + s_drawBox[1] * m.m[1][i] + s_drawBox[2] * m.m[2][i] + m.m[3][i];
			away += at * at;
			half += s_drawBox[3 + i] * s_drawBox[3 + i];
		}
		near = sqrtf(away) - sqrtf(half) < SNOW_NEAR;
	}
	return times ? word : word | SNOW_COVER | (near ? SNOW_RAISE : 0);
}

// Stage 1 reads the vertices' second coordinates as they are
static bool StraightCoordinates() { return D3D__TextureState[1][TSS_TEXCOORDINDEX] == 1 && !D3D__TextureState[1][TSS_TEXTURETRANSFORMFLAGS]; }

static bool Prepare(uint16_t attributes, Place place, DrawRecord & r) {
	const DWORD * rs = D3D__RenderState;
	Bound b = CurrentTargets();

	// textures first: a target that is both drawn to and sampled is sampled from a copy
	gpu::Texture * views[4] = {};
	int dimensions[4] = {};
	float scales[4][2] = { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } };
	bool smooth[4] = {}, hd[4] = {};
	unsigned solid = 0, shows = 0;   // whose alpha is 1, or above 0, a bit each
	const Glow * glow = nullptr;
	int glowStage = 0;
	float blur[4][2] = {};   // blur step in texture coordinates, 0 for none (textureScale.zw in the pixel shader)
	for (int i = 0; i < 4; i++) {
		XPixelContainer * t = s_textures[i];
		if (!t) continue;
		TextureMemo & memo = s_textureMemo[((size_t)t >> 4 ^ (size_t)t >> 12) & 255];
		if (memo.texture != t || memo.data != t->Data || memo.format != t->Format || memo.size != t->Size ||
		    memo.textureEpoch != g_textureEpoch || memo.targetEpoch != s_targetEpoch) {
			auto it = s_colourTargets.find(t->Data);
			if (it != s_colourTargets.end()) {
				Target * target = it->second;
				XTextureInfo info = XDecodeTexture(t);
				if (target->width == info.width && target->height == info.height) {
					if (target == b.colour) {
						if (!target->copy) {
							gpu::TextureDesc desc;
							desc.width = target->hostWidth;
							desc.height = target->hostHeight;
							desc.target = true;
							if (s_hdr) desc.format = gpu::FORMAT_FLOAT16;
							target->copy = g_gpu->CreateTexture(desc, nullptr);
						}
						r.copyTo = target->copy;
						r.copyFrom = target->texture;
						views[i] = target->copy;
					} else {
						views[i] = target->texture;
					}
					dimensions[i] = 2;
					// targets without alpha (the boost's R5G6B5 pictures) read alpha 1, as on the Xbox, or the boost
					// washes the screen out white
					switch (info.format) {
					case 0x03: case 0x05: case 0x07: case 0x11: case 0x1C: case 0x1E: dimensions[i] |= PIXEL_OPAQUE; break;
					}
					if (info.linear) {
						scales[i][0] = 1.0f / info.width;
						scales[i][1] = 1.0f / info.height;
					}
					// filter pictures of the scene, and blur the small ones (the boost's 128x128 ghost), or they look
					// blocky
					if (s_sceneTargets.count(t->Data) && !(g_options.originalBoost && info.width * 2 <= s_guestWidth)) {
						smooth[i] = true;
						if (info.width * 2 <= s_guestWidth) {
							dimensions[i] |= PIXEL_BLUR;
							blur[i][0] = 1.0f / target->hostWidth;
							blur[i][1] = 1.0f / target->hostHeight;
						}
					}
					continue;
				}
			}
			memo.found = HostGetTexture(t, memo.host);
			memo.texture = t;
			memo.data = t->Data;
			memo.format = t->Format;
			memo.size = t->Size;
			memo.textureEpoch = g_textureEpoch;
			memo.targetEpoch = s_targetEpoch;
		}
		if (memo.found) {
			views[i] = memo.host.texture;
			dimensions[i] = memo.host.dimension;
			scales[i][0] = memo.host.scaleU;
			scales[i][1] = memo.host.scaleV;
			hd[i] = memo.host.hd;
			solid |= memo.host.solid << i;
			if (i == 1 && memo.host.made == s_drawShows && StraightCoordinates()) shows = 2;
			if (s_hdr && memo.host.glow && !glow) glow = memo.host.glow, glowStage = i + 1;
		}
	}
	s_drawTinted = false;
	bool covered = s_drawCovered && dimensions[0] == 2 && !(D3D__TextureState[0][TSS_TEXCOORDINDEX] >> 16) && !rs[RS_ALPHABLENDENABLE] && !s_snowOver && SnowReady();
	gpu::Draw & d = r.draw;
	d.colour = b.colour->texture;
	d.depth = b.depth;
	for (int i = 0; i < 4; i++) d.textures[i] = views[i];
	d.more[0] = d.more[1] = nullptr;
	d.viewport[0] = d.viewport[1] = 0;
	d.viewport[2] = (float)b.colour->hostWidth;
	d.viewport[3] = (float)b.colour->hostHeight;
	float wide = (b.colour->wide && place != PLACE_STRETCH) ? s_wideScale : 1.0f;
	// don't narrow a scene in a corner of its texture (character select's second view), or it leaves a black wedge at
	// the panel's left
	if (b.colour != BackTarget() && s_sceneTargets.count(s_renderTarget->Data) &&
	    (s_viewport.X != 0 || s_viewport.Y != 0 || s_viewport.Width < b.colour->width || s_viewport.Height < b.colour->height))
		wide = 1.0f;
	// clip space x offset after scaling
	float shift = 0;
	if (wide < 1.0f && place == PLACE_MIDDLE) shift = s_placeMove * 2.0f / b.colour->width * wide;   // part of the title
	// side bar: one column of the picture stretched across it, a few pixels in because the outermost are often darker
	bool bar = wide < 1.0f && (place == PLACE_BAR_LEFT || place == PLACE_BAR_RIGHT);
	if (bar) {
		const float in = 2.0f * BAR_COLUMN / b.colour->width;   // that column's distance from the edge, in clip x
		float across = (1 - wide) * b.colour->width * 0.5f;
		shift = place == PLACE_BAR_LEFT ? across * (1 - in) - 1 : 1 - across * (1 - in);
		wide = across;
	}
	{
		float sx = (float)b.colour->hostWidth / b.colour->width, sy = (float)b.colour->hostHeight / b.colour->height;
		RECT scissor = { (LONG)(s_viewport.X * sx), (LONG)(s_viewport.Y * sy),
		                       (LONG)ceilf((s_viewport.X + s_viewport.Width) * sx), (LONG)ceilf((s_viewport.Y + s_viewport.Height) * sy) };
		bool fullWidth = s_viewport.X == 0 && s_viewport.Width >= b.colour->width;
		if (bar) {
			LONG inner = (LONG)(b.colour->hostWidth * (1 - s_wideScale) * 0.5f);
			if (place == PLACE_BAR_LEFT) scissor.left = 0, scissor.right = inner;
			else scissor.left = (LONG)b.colour->hostWidth - inner, scissor.right = (LONG)b.colour->hostWidth;
		} else if (!fullWidth && wide < 1.0f) {
			float centre = b.colour->hostWidth * 0.5f, moved = centre * shift;
			scissor.left = (LONG)(centre + (scissor.left - centre) * wide + moved);
			scissor.right = (LONG)ceilf(centre + (scissor.right - centre) * wide + moved);
		}
		d.scissor = scissor;
	}

	VertexShaderObject * object = CurrentProgramObject();
	bool programmed = object && !object->program.empty();
	bool transformed = !object && (s_vertexHandle & 0xE) == 4;

	VertexHeader & head = programmed ? s_programConstants.head : s_fixedConstants.head;
	head.screen[0] = 2.0f / b.colour->width;
	head.screen[1] = 2.0f / b.colour->height;
	head.screen[2] = wide;
	head.screen[3] = shift;
	head.screenView[0] = (float)s_viewport.X;
	head.screenView[1] = (float)s_viewport.Y;
	head.screenView[2] = (float)s_viewport.Width;
	head.screenView[3] = (float)s_viewport.Height;
	head.depthRange[0] = s_viewport.MinZ;
	head.depthRange[1] = s_viewport.MaxZ;
	// screen coordinates name pixel centres, so shift by half a host pixel, or there's a gap at the top and left
	head.depthRange[2] = 1.0f / b.colour->hostWidth;
	head.depthRange[3] = 1.0f / b.colour->hostHeight;
	ReverseDepth(head.reverse);
	memcpy(head.defaults, s_vertexData, sizeof head.defaults);

	uint32_t fixed[4] = {};
	gpu::Shader * vertex;
	if (programmed) {
		UINT count = object->constantCount;
		memcpy(s_programConstants.c, s_constants, count * 16);
		if (!(s_constantMode & 0x10)) {
			// reserved constants read by the compiler's viewport code
			float scale[4] = { s_viewport.Width * 0.5f, s_viewport.Height * -0.5f, s_viewport.MaxZ - s_viewport.MinZ, 0 };
			float offset[4] = { s_viewport.X + s_viewport.Width * 0.5f, s_viewport.Y + s_viewport.Height * 0.5f, s_viewport.MinZ, 0 };
			if (count > 58) memcpy(s_programConstants.c[58], scale, 16);
			if (count > 59) memcpy(s_programConstants.c[59], offset, 16);
		}
		d.vertexConstants = &s_programConstants;
		d.vertexConstantBytes = sizeof(VertexHeader) + count * 16;
		vertex = ProgramShader(object, attributes);
	} else {
		FixedConstants & vc = s_fixedConstants;
		d.vertexConstants = &vc;
		d.vertexConstantBytes = sizeof(VertexHeader);
		if (transformed) {
			fixed[0] = FIXED_TRANSFORMED;
		} else {
			if (rs[RS_LIGHTING]) fixed[0] |= FIXED_LIGHTING;
			if (rs[RS_NORMALIZENORMALS]) fixed[0] |= FIXED_NORMALIZE;
			if (rs[RS_COLORVERTEX]) fixed[0] |= FIXED_COLORVERTEX;
			if (rs[RS_SPECULARENABLE]) fixed[0] |= FIXED_SPECULAR;
			if (rs[RS_FOGENABLE] && rs[RS_FOGTABLEMODE]) fixed[0] |= FIXED_FOG;
			if (rs[RS_RANGEFOGENABLE]) fixed[0] |= FIXED_RANGEFOG;
			if (rs[RS_LOCALVIEWER]) fixed[0] |= FIXED_LOCALVIEWER;
			for (int s = 0; s < 4; s++) {
				DWORD index = D3D__TextureState[s][TSS_TEXCOORDINDEX];
				fixed[1] |= ((index & 7) | ((index >> 16) & 15) << 4) << (8 * s);
				DWORD flags = D3D__TextureState[s][TSS_TEXTURETRANSFORMFLAGS];
				fixed[2] |= ((flags & 7) | (flags & 0x100 ? 0x80 : 0)) << (8 * s);
			}
			d.vertexConstantBytes = offsetof(FixedConstants, materialDiffuse);
			if (rs[RS_LIGHTING]) {
				int count = 0;
				for (int i = 0; i < 32 && count < 8; i++) {
					if (!s_lightOn[i]) continue;
					const XLight & l = s_lights[i];
					auto & out = vc.lights[count];
					memcpy(out.diffuse, l.Diffuse, 16);
					memcpy(out.specular, l.Specular, 16);
					memcpy(out.ambient, l.Ambient, 16);
					memcpy(out.position, l.Position, 12);
					out.position[3] = l.Range;
					memcpy(out.direction, l.Direction, 12);
					out.attenuation[0] = l.Attenuation0;
					out.attenuation[1] = l.Attenuation1;
					out.attenuation[2] = l.Attenuation2;
					fixed[3] |= (l.Type & 3) << (8 + 2 * count);
					count++;
				}
				fixed[0] |= count << 8;
				fixed[3] |= (rs[RS_DIFFUSEMATERIALSOURCE] & 3) | (rs[RS_AMBIENTMATERIALSOURCE] & 3) << 2 |
				            (rs[RS_SPECULARMATERIALSOURCE] & 3) << 4 | (rs[RS_EMISSIVEMATERIALSOURCE] & 3) << 6;
				memcpy(vc.materialDiffuse, s_material.Diffuse, 16);
				memcpy(vc.materialAmbient, s_material.Ambient, 16);
				memcpy(vc.materialSpecular, s_material.Specular, 16);
				memcpy(vc.materialEmissive, s_material.Emissive, 16);
				vc.materialPower[0] = s_material.Power;
				Unpack(rs[RS_AMBIENT], vc.ambient);
				d.vertexConstantBytes = sizeof(FixedConstants);
			}
			static unsigned of;
			if (of != s_transformed) {
				of = s_transformed;
				const Transforms & t = Together();
				vc.worldView = t.worldView;
				vc.normal = NormalMatrix(t.worldView);
				vc.view = s_transforms[TS_VIEW];
				vc.worldViewProjection = t.worldViewProjection;
				for (int s = 0; s < 4; s++) vc.texture[s] = s_transforms[TS_TEXTURE0 + s];
			}
		}
		// where the light is all in the vertices, they get snow's colours, not every pixel
		const bool plain = !s_pixelShader && D3D__TextureState[0][TSS_COLOROP] == 4 && !dimensions[1];
		const uint32_t low = covered && plain ? FIXED_SNOW : s_sky && !transformed && !dimensions[0] && HostSnow() == SNOW_LOW && SnowReady() ? FIXED_SNOW_SKY : 0;
		fixed[0] |= low;
		vertex = FixedShader(fixed, attributes);
		if (vertex) s_drawTinted = covered && !plain;
		else if (low) {
			covered = false;
			fixed[0] &= ~low;
			vertex = FixedShader(fixed, attributes);
		}
	}
	if (!vertex) return false;
	if (covered) {
		views[0] = d.textures[0] = SnowCover();
		if (glowStage == 1) glow = nullptr, glowStage = 0;
	}

	uint32_t pixelKey[PIXEL_KEY_SIZE];
	MakePixelKey(pixelKey, s_pixelShader != nullptr, dimensions);
	// The game tests and blends alpha even on walls and the ground, and then a GPU can't skip what is hidden behind
	const bool blended = rs[RS_ALPHABLENDENABLE], sure = s_drawSolid && rs[RS_ZWRITEENABLE] && (!rs[RS_LIGHTING] || (s_material.Diffuse[3] == 1 && (rs[RS_DIFFUSEMATERIALSOURCE] & 3) != 2)),
		solidDraw = sure && PixelSolid(pixelKey, solid) && (!blended || (rs[RS_SRCBLEND] == 0x302 && rs[RS_DESTBLEND] == 0x303 && BlendOp(rs[RS_BLENDOP]) == gpu::OP_ADD));
	if (pixelKey[1] == 5 && !(rs[RS_ALPHAREF] & 255) && (solidDraw || (sure && !blended && shows && PixelSolid(pixelKey, solid | shows)))) pixelKey[1] = 0;
	pixelKey[PIXEL_KEY_GLOW] = glowStage;
	uint32_t snow = SnowWord(b, head, programmed, transformed, views);
	pixelKey[PIXEL_KEY_SNOW] = snow;
	s_drawGlow = glow;
	gpu::Shader * pixel = PixelShader(pixelKey);
	if (!pixel && snow) {   // no snow until its shader is ready
		pixelKey[PIXEL_KEY_SNOW] = snow = 0;
		pixel = PixelShader(pixelKey);
	}
	if (!pixel) return false;

	// the pixel constants are rebuilt only when these inputs change
	static struct PixelInputs {
		DWORD constants[16], finals[2], fog, factor, alphaReference, fogStart, fogEnd, fogDensity;
		DWORD bump[4][6];
		float scales[4][2], blur[4][2];
		const Glow * glow;
		double white;   // double: no padding for memcmp
	} inputs;
	static bool made;
	PixelInputs now;
	memcpy(now.constants, &rs[RS_PSCONSTANT0], sizeof now.constants);
	now.finals[0] = rs[RS_PSFINALCONSTANT0];
	now.finals[1] = rs[RS_PSFINALCONSTANT1];
	now.fog = rs[RS_FOGCOLOR];
	now.factor = rs[RS_TEXTUREFACTOR];
	now.alphaReference = rs[RS_ALPHAREF] & 255;
	now.fogStart = rs[RS_FOGSTART];
	now.fogEnd = rs[RS_FOGEND];
	now.fogDensity = rs[RS_FOGDENSITY];
	for (int i = 0; i < 4; i++) {
		const DWORD * t = D3D__TextureState[i];
		now.bump[i][0] = t[TSS_BUMPENVMAT00];
		now.bump[i][1] = t[TSS_BUMPENVMAT10];
		now.bump[i][2] = t[TSS_BUMPENVMAT01];
		now.bump[i][3] = t[TSS_BUMPENVMAT11];
		now.bump[i][4] = t[TSS_BUMPENVLSCALE];
		now.bump[i][5] = t[TSS_BUMPENVLOFFSET];
	}
	memcpy(now.scales, scales, sizeof now.scales);
	memcpy(now.blur, blur, sizeof now.blur);
	now.glow = glow;
	now.white = s_hdrWhite;
	if (!made || memcmp(&now, &inputs, sizeof now)) {
		inputs = now;
		made = true;
		PixelConstants & pc = s_pixelConstants;
		if (glow) {
			pc.glow[0] = powf(std::max(glow->nits / s_hdrWhite, 1.0f), 1 / 2.2f) - 1;
			memcpy(pc.glow + 1, &glow->bright, 12);
		}
		for (int i = 0; i < 8; i++) {
			Unpack(rs[RS_PSCONSTANT0 + i], pc.constant0[i]);
			Unpack(rs[RS_PSCONSTANT1 + i], pc.constant1[i]);
		}
		Unpack(rs[RS_PSFINALCONSTANT0], pc.finalConstant0);
		Unpack(rs[RS_PSFINALCONSTANT1], pc.finalConstant1);
		Unpack(rs[RS_FOGCOLOR], pc.fogColour);
		Unpack(rs[RS_TEXTUREFACTOR], pc.textureFactor);
		pc.alphaReference[0] = (float)(rs[RS_ALPHAREF] & 255);
		pc.alphaReference[1] = AsFloat(rs[RS_FOGSTART]);
		pc.alphaReference[2] = AsFloat(rs[RS_FOGEND]);
		pc.alphaReference[3] = AsFloat(rs[RS_FOGDENSITY]);
		for (int i = 0; i < 4; i++) {
			pc.textureScale[i][0] = scales[i][0];
			pc.textureScale[i][1] = scales[i][1];
			pc.textureScale[i][2] = blur[i][0];
			pc.textureScale[i][3] = blur[i][1];
			const DWORD * t = D3D__TextureState[i];
			pc.bumpMatrix[i][0] = AsFloat(t[TSS_BUMPENVMAT00]);
			pc.bumpMatrix[i][1] = AsFloat(t[TSS_BUMPENVMAT10]);
			pc.bumpMatrix[i][2] = AsFloat(t[TSS_BUMPENVMAT01]);
			pc.bumpMatrix[i][3] = AsFloat(t[TSS_BUMPENVMAT11]);
			pc.bumpLuminance[i][0] = AsFloat(t[TSS_BUMPENVLSCALE]);
			pc.bumpLuminance[i][1] = AsFloat(t[TSS_BUMPENVLOFFSET]);
		}
	}
	d.pixelConstants = &s_pixelConstants;
	bool deep = snow && snow < SNOW_SHADE;   // high's, with its constants and textures
	d.pixelConstantBytes = deep ? sizeof s_pixelConstants : glow ? offsetof(PixelConstants, snow) : offsetof(PixelConstants, glow);
	if (deep) memcpy(s_pixelConstants.snow, SnowConstants(s_drawScreen), sizeof s_pixelConstants.snow);

	d.vertexShader = vertex;
	d.pixelShader = pixel;
	for (int i = 0; i < 4; i++)
		if (views[i]) d.samplers[i] = SamplerOf(i, smooth[i], hd[i]);
	if (covered) {
		d.samplers[0] = { 1, 1, 1, 0, 1 };
		d.samplers[0].maxLod = 1000;
		d.samplers[0].address[0] = d.samplers[0].address[1] = gpu::ADDRESS_WRAP;
	}
	if (deep) SnowTextures(d, snow & SNOW_DUST && (views[2] || views[3]));
	FixedState(b.depth != nullptr, programmed, d);
	if (solidDraw) d.state.blendEnable = 0;
	if (snow == SNOW_SHADE) d.state.srcColour = gpu::BLEND_DEST_COLOR, d.state.dstColour = gpu::BLEND_ZERO;
	// 2D draws that are still the scene: the shadows' full-screen quad has no action object, the spotlights' uses the stencil
	bool overlay = transformed && b.colour == BackTarget() && !D3D__RenderState[RS_STENCILENABLE] && HostDrawActionObject();
	s_hdrOverlay = overlay && s_hdr && s_hdrSceneDrawn && !s_hdrSceneEnded;
	s_scaleOverlay = overlay && s_scaleScene && !s_shown.target;
	s_snowOverlay = overlay && s_snowScene && !s_snowOver;
	DumpDraw(programmed ? object : nullptr, fixed, attributes, pixelKey, place);
	SeenShaders(programmed ? object : nullptr, fixed, attributes, pixelKey);
	return true;
}

// Converts one attribute to four floats per vertex; out advances stride floats. One loop per format, because this
// runs for every vertex drawn.
static void FetchAttribute(const BYTE * source, UINT sourceStride, BYTE type, float * out, UINT stride, UINT count) {
	int n = type >> 4;
	if (n > 4) n = 4;
	switch (type & 15) {
	case 2:
		if (type == 0x72) {
			for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
				const float * f = (const float *)source;
				out[0] = f[0]; out[1] = f[1]; out[2] = 0; out[3] = f[2];
			}
		} else if (n == 3) {
			for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
				const float * f = (const float *)source;
				out[0] = f[0]; out[1] = f[1]; out[2] = f[2]; out[3] = 1;
			}
		} else if (n == 2) {
			for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
				const float * f = (const float *)source;
				out[0] = f[0]; out[1] = f[1]; out[2] = 0; out[3] = 1;
			}
		} else if (n == 4) {
			for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) memcpy(out, source, 16);
		} else {
			for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
				const float * f = (const float *)source;
				out[0] = n > 0 ? f[0] : 0; out[1] = 0; out[2] = 0; out[3] = 1;
			}
		}
		return;
	case 0:
		for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
			DWORD c = *(const DWORD *)source;
			out[0] = ((c >> 16) & 255) * (1.0f / 255);
			out[1] = ((c >> 8) & 255) * (1.0f / 255);
			out[2] = (c & 255) * (1.0f / 255);
			out[3] = (c >> 24) * (1.0f / 255);
		}
		return;
	case 1:
	case 5:
	case 4: {
		// up to four signed shorts, normalised (1) or not (5), or unsigned bytes normalised (4)
		int kind = type & 15;
		for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
			float v[4] = { 0, 0, 0, 1 };
			for (int k = 0; k < n; k++)
				v[k] = kind == 1 ? std::max(((const SHORT *)source)[k] * (1.0f / 32767), -1.0f)
				     : kind == 5 ? (float)((const SHORT *)source)[k] : source[k] * (1.0f / 255);
			out[0] = v[0]; out[1] = v[1]; out[2] = v[2]; out[3] = v[3];
		}
		return;
	}
	case 6:
		for (UINT i = 0; i < count; i++, source += sourceStride, out += stride) {
			int32_t p = *(const int32_t *)source;
			out[0] = (float)(p << 21 >> 21) * (1.0f / 1023);
			out[1] = (float)(p << 10 >> 21) * (1.0f / 1023);
			out[2] = (float)(p >> 22) * (1.0f / 511);
			out[3] = 1;
		}
		return;
	default:
		for (UINT i = 0; i < count; i++, out += stride) { out[0] = 0; out[1] = 0; out[2] = 0; out[3] = 1; }
		return;
	}
}

// Expands primitives Vulkan and Metal don't have into lists. index(i) is the draw's i-th vertex.
template <class F> static gpu::Topology Expand(DWORD type, UINT count, std::vector<uint32_t> & out, F index) {
	// sized once and written through a pointer, for speed
	auto room = [&](size_t n) { out.resize(n); return out.data(); };
	switch (type) {
	case 1: case 2: case 4: case 5: case 6: {
		uint32_t * o = room(count);
		for (UINT i = 0; i < count; i++) o[i] = index(i);
		return type == 1 ? gpu::TOPOLOGY_POINTS : type == 2 ? gpu::TOPOLOGY_LINES : type == 4 ? gpu::TOPOLOGY_LINE_STRIP
			: type == 5 ? gpu::TOPOLOGY_TRIANGLES : gpu::TOPOLOGY_TRIANGLE_STRIP;
	}
	case 3: {
		uint32_t * o = room(count ? count + 1 : 0);
		for (UINT i = 0; i < count; i++) o[i] = index(i);
		if (count) o[count] = index(0);
		return gpu::TOPOLOGY_LINE_STRIP;
	}
	case 7: case 10: {
		uint32_t * o = room(count > 2 ? (size_t)(count - 2) * 3 : 0);
		for (UINT i = 2; i < count; i++, o += 3) { o[0] = index(0); o[1] = index(i - 1); o[2] = index(i); }
		break;
	}
	case 8: {
		uint32_t * o = room((size_t)(count / 4) * 6);
		for (UINT i = 0; i + 3 < count; i += 4, o += 6) {
			o[0] = index(i); o[1] = index(i + 1); o[2] = index(i + 2);
			o[3] = index(i); o[4] = index(i + 2); o[5] = index(i + 3);
		}
		break;
	}
	case 9: {
		uint32_t * o = room(count >= 4 ? (size_t)((count - 2) / 2) * 6 : 0);
		for (UINT i = 0; i + 3 < count; i += 2, o += 6) {
			o[0] = index(i); o[1] = index(i + 1); o[2] = index(i + 2);
			o[3] = index(i + 2); o[4] = index(i + 1); o[5] = index(i + 3);
		}
		break;
	}
	default:
		out.clear();
		break;
	}
	return gpu::TOPOLOGY_TRIANGLES;
}


// The HUD's place, in 640x480 units out from the original's (src/JSRF/Hud/HudEdge.hpp). HUD Width and HUD Height scale
// its distance from the middle.
static const float HUD_SIDE = 265.5f;     // the health gauge's right edge, from the middle
static const float HUD_NEARER = 24.0f;    // how far a wide window cuts the original's TV margin
static const float HUD_FURTHER = 45.0f;   // how far in the sides can go before they meet
static float HudNearer() { return std::min(HudOut(), HUD_NEARER); }
static float HudSide() { return HUD_SIDE + HudOut() + HudNearer(); }

// The least and most HUD Width in this window. The speed number is at the window's edge at the most.
extern "C" int HostHudWidthLimit(int most) {
	float side = HUD_SIDE + (most ? HudOut() + HUD_NEARER : -HUD_FURTHER);
	return (int)(100 * side / HudSide() + (most ? 0.01f : 0.99f));
}

// gauges: the game's own parts, which stay in the 4:3 picture in menus. The port's (chat, race clock, skip prompt)
// keep to the window's edge everywhere.
BOOL PauseSettingsSeeThrough();   // src/JSRF/Menu/PauseSettings.cpp
extern "C" float HostHudX(int gauges) {
	if (!CurrentTargets().colour->wide || (gauges && s_menu && !PauseSettingsSeeThrough())) return 0;
	float side = HudSide() * std::clamp(g_options.hudWidth, HostHudWidthLimit(0), HostHudWidthLimit(1)) / 100;
	return side - HUD_SIDE - (gauges ? 0 : HudNearer());
}
extern "C" float HostHudY(void) { return 2.0f * (g_options.hudHeight - 100); }

// How far off screen the HUD is drawn while hidden (H, host/input.cpp). 0 in menus.
extern "C" int HostHudHidden(void);
extern "C" float HostHudAway(void) { return !s_menu && HostHudHidden() ? 8000.0f : 0; }
#ifdef __ANDROID__
#include <jni.h>
extern "C" JNIEXPORT jboolean JNICALL Java_org_jet2set_jet2_TouchPad_nativeMenu(JNIEnv *, jclass) { return s_menu; }
extern "C" int HostNetJoinable(void);   // host/online.cpp
extern "C" JNIEXPORT jint JNICALL Java_org_jet2set_jet2_TouchPad_nativeJoin(JNIEnv *, jclass) { return s_menu ? 0 : HostNetJoinable(); }
#endif

// Room for the touch controls (TouchPad.java) and the phone's keyboard. They are placed in heights of the screen, on
// which the picture can have bars; these give a distance from the screen's side or top in the picture's 640x480 units.
extern "C" int HostTouchShown(void);    // host/pads.cpp
extern "C" float HostKeyboard(void);
static float ScreenShape(float * fromSide, float * fromTop) {
	int width = 0, height = 0;
	SDL_GetWindowSizeInPixels(g_window, &width, &height);
	if (width <= 0 || height <= 0 || !s_pictureWidth || !s_pictureHeight) return 2;
	float scale = std::min((float)width / s_pictureWidth, (float)height / s_pictureHeight), shown = s_pictureHeight * scale;
	float across = std::min(shown / 480, s_pictureWidth * scale / 640);   // narrower than 4:3 is squeezed
	if (fromSide) *fromSide = (*fromSide * height - (width - s_pictureWidth * scale) / 2) / across;
	if (fromTop) *fromTop = (*fromTop * height - (height - shown) / 2) * 480 / shown;
	return (float)width / height;
}
// How far the bottom right's parts move in, to be left of X
extern "C" float HostTouchRoom(void) {
	float side = 0.50f;
	if (!HostTouchShown()) return 0;
	ScreenShape(&side, nullptr);
	return std::max(0.0f, side - 14);
}
// Where the chat's lowest row is, from the picture's left side, and how many rows fit above it
extern "C" int HostChatPlace(float * left, float * foot) {
	float side = 0.50f, keyboard = 1 - HostKeyboard();
	float shape = ScreenShape(&side, &keyboard);
	if (HostKeyboard() > 0) {
		*foot = keyboard - 24;
		return std::clamp((int)((*foot - 8) / 17) + 1, 1, 12);
	}
	if (!HostTouchShown()) return 12;
	if (shape < 1.7f) {   // no room between the thumbs: above the stick, under a race's clock
		*foot = 220;
		return 8;
	}
	*left = std::max(*left, side);
	return 12;
}

// PlaceQuick places a draw from the state alone, or returns PLACE_UNKNOWN when it depends on the vertices, which
// PlaceOf looks at.
//
// The title's animation (src/JSRF/Menu/CTitleScreen.cpp) leaves strips just outside the 4:3 picture, where a wide
// window would show them. They're moved out in proportion to their distance: at TITLE_OUT (of 640) from the edge
// they're past the window's (the nearest stands 55 out).
static const float TITLE_OUT = 40.0f;
static bool TitleDraw() {
	void * vtable;
	return HostCurrentDrawAction(&vtable) == 0x1DD9;   // eACTID_TITLESCREEN
}

static Place PlaceQuick(UINT count) {
	s_placeMove = 0;
	if (s_wideScale >= 1.0f || !count || !CurrentTargets().colour->wide) return PLACE_MIDDLE;
	if (count <= 24 && TitleDraw()) return PLACE_UNKNOWN;
	if (count > 24) return PLACE_MIDDLE;
	if (D3D__TextureState[0][TSS_COLOROP] > 1 && s_textures[0]) {
		// textured: stretched only if it's a picture of the scene over the whole target
		for (int i = 0; i < 4; i++)
			if (s_textures[i] && D3D__TextureState[i][TSS_COLOROP] > 1 && s_sceneTargets.count(s_textures[i]->Data)) return PLACE_UNKNOWN;
		return PLACE_MIDDLE;
	}
	// single colour: stretched only if it covers the whole target, and is unlit or in a menu
	XTextureInfo target = XDecodeTexture(s_renderTarget);
	bool fullView = s_viewport.X == 0 && s_viewport.Y == 0 && s_viewport.Width >= target.width && s_viewport.Height >= target.height;
	if (!fullView) return PLACE_MIDDLE;
	bool transformed = !CurrentProgramObject() && (s_vertexHandle & 0xE) == 4;
	if (!transformed && D3D__RenderState[RS_LIGHTING] && !s_menu) return PLACE_MIDDLE;
	return PLACE_UNKNOWN;
}

static Place PlaceOf(uint16_t attributes, UINT count) {
	s_placeLow = s_placeHigh = s_placeTop = s_placeBottom = -1;
	s_placeMove = 0;
	if (s_wideScale >= 1.0f || !count || !CurrentTargets().colour->wide) return PLACE_MIDDLE;
	// only draws of a few quads are stretched (an event scene's bars are two quads in one draw)
	if (count > 24) return PLACE_MIDDLE;
	UINT floats = 0;
	int at[16];
	for (int i = 0; i < 16; i++) {
		at[i] = attributes & (1 << i) ? (int)floats : -1;
		if (at[i] >= 0) floats += 4;
	}
	if (at[0] < 0) return PLACE_MIDDLE;
	VertexShaderObject * object = CurrentProgramObject();
	bool programmed = object && !object->program.empty();
	bool transformed = !object && (s_vertexHandle & 0xE) == 4;

	static float c[192][4];
	XMatrix all;
	if (programmed) {
		memcpy(c, s_constants, sizeof c);
		if (!(s_constantMode & 0x10)) {
			float scale[4] = { s_viewport.Width * 0.5f, s_viewport.Height * -0.5f, s_viewport.MaxZ - s_viewport.MinZ, 0 };
			float offset[4] = { s_viewport.X + s_viewport.Width * 0.5f, s_viewport.Y + s_viewport.Height * 0.5f, s_viewport.MinZ, 0 };
			memcpy(c[58], scale, 16);
			memcpy(c[59], offset, 16);
		}
	} else if (!transformed) {
		all = Multiply(Multiply(s_transforms[TS_WORLD], s_transforms[TS_VIEW]), s_transforms[TS_PROJECTION]);
	}
	float low = 1e30f, high = -1e30f, top = 1e30f, bottom = -1e30f, first = 0;
	for (UINT n = 0; n < count; n++) {
		const float * vertex = s_fetched.data() + (size_t)n * floats;
		float x, y, w;
		if (transformed) {
			x = vertex[at[0]];
			y = vertex[at[0] + 1];
			w = 1;
		} else if (programmed) {
			float v[16][4], pos[4];
			for (int i = 0; i < 16; i++) memcpy(v[i], at[i] >= 0 ? vertex + at[i] : s_vertexData[i], 16);
			RunVertexProgram(object->program.data(), (UINT)object->program.size() / 4, v, c, pos);
			x = pos[0];
			y = pos[1];
			w = pos[3];
		} else {
			const float * p = vertex + at[0];
			float cx = p[0] * all.m[0][0] + p[1] * all.m[1][0] + p[2] * all.m[2][0] + all.m[3][0];
			float cy = p[0] * all.m[0][1] + p[1] * all.m[1][1] + p[2] * all.m[2][1] + all.m[3][1];
			w = p[0] * all.m[0][3] + p[1] * all.m[1][3] + p[2] * all.m[2][3] + all.m[3][3];
			x = s_viewport.X + (cx / (w ? w : 1) + 1) * s_viewport.Width * 0.5f;
			y = s_viewport.Y + (1 - cy / (w ? w : 1)) * s_viewport.Height * 0.5f;
		}
		// flat and facing the screen: same w at every corner
		if (n == 0) first = w;
		else if (fabsf(w - first) > fabsf(first) * 1e-4f) return PLACE_MIDDLE;
		low = std::min(low, x);
		high = std::max(high, x);
		top = std::min(top, y);
		bottom = std::max(bottom, y);
	}
	XTextureInfo target = XDecodeTexture(s_renderTarget);
	s_placeLow = low;
	s_placeHigh = high;
	s_placeTop = top;
	s_placeBottom = bottom;
	s_placeW = first;
	if (count <= 24 && TitleDraw() && (high <= 0 || low >= target.width)) {
		float bar = target.width * 0.5f * (1 / s_wideScale - 1);
		s_placeMove = (high <= 0 ? high : low - target.width) * bar / (TITLE_OUT * target.width / 640.0f);
		return PLACE_MIDDLE;
	}
	float edge = transformed ? 1.0f : 2.0f;
	bool across = low <= edge && high >= target.width - edge;
	bool whole = across && top <= edge && bottom >= target.height - edge;
	// Stretch single-colour quads across the width (a fade, an event scene's bars) and the boost's full-screen
	// picture of the scene. The game's own pictures keep their proportions. A texture on a disabled stage doesn't
	// count.
	XPixelContainer * t = D3D__TextureState[0][TSS_COLOROP] > 1 ? s_textures[0] : nullptr;
	// only over the whole target: the shadows in character select's two pictures use a smaller viewport and keep
	// their proportions
	bool fullView = s_viewport.X == 0 && s_viewport.Y == 0 && s_viewport.Width >= target.width && s_viewport.Height >= target.height;
	// character select's grey backdrop: stays in the middle, with its edge colour extended over the bars
	if (!t && whole && fullView && s_menu && !transformed && D3D__RenderState[RS_LIGHTING]) return PLACE_EXTEND;
	if (!t) return across && fullView && (transformed || !D3D__RenderState[RS_LIGHTING]) ? PLACE_STRETCH : PLACE_MIDDLE;
	// the picture of the scene can be on any stage: the boost's ghost of the last frame is on stage 1
	bool scene = false;
	for (int i = 0; i < 4; i++)
		if (s_textures[i] && D3D__TextureState[i][TSS_COLOROP] > 1 && s_sceneTargets.count(s_textures[i]->Data)) scene = true;
	return whole && scene ? PLACE_STRETCH : PLACE_MIDDLE;
}

// For the boost at full frame rate (src/JSRF/Event/PlayerCameraModes.cpp): shrinks this frame's scene into the small
// picture its ripple reads next frame. Four bilinear taps per pixel (a 4x4 box) keep it as soft as a scene drawn
// small.
extern "C" void HostShrinkScene(void * from, void * to) {
	if (!s_device || !from || !to || s_unseen) return;
	Target * src = ColourTarget((XPixelContainer *)from), * dst = ColourTarget((XPixelContainer *)to);
	if (!src || !dst || src == dst) return;
	static gpu::Shader * vs, * ps;
	if (!vs || !ps) {
		static const char vertex[] =
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"V2P main(uint id : SV_VertexID) {\n"
			"  V2P o; o.uv = float2((id << 1) & 2, id & 2); o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o; }\n";
		static const char pixel[] =
			"Texture2D t : register(t0); SamplerState s : register(s0); cbuffer K : register(b1) { float4 texel; };\n"
			"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
			"float4 main(V2P i) : SV_Target {\n"
			"  float2 d = texel.xy * 0.25, uv = i.uv;\n"
			"  return 0.25 * (t.Sample(s, uv + float2(-d.x, -d.y)) + t.Sample(s, uv + float2(d.x, -d.y))\n"
			"              + t.Sample(s, uv + float2(-d.x, d.y)) + t.Sample(s, uv + float2(d.x, d.y))); }\n";
		vs = ShaderFor(s_vertexShaders, "shrink", gpu::STAGE_VERTEX, 0, [] { return vertex; });
		ps = ShaderFor(s_pixelShaders, "shrink", gpu::STAGE_PIXEL, 0, [] { return pixel; });
	}
	if (s_asking) s_askReady &= vs && ps;
	if (!vs || !ps || s_asking) return;
	// one pixel of the smaller picture; the taps are half of it apart
	static float texel[4];
	texel[0] = 1.0f / dst->hostWidth;
	texel[1] = 1.0f / dst->hostHeight;
	static const uint32_t indices[3] = { 0, 1, 2 };
	gpu::Draw d;
	memset(&d, 0, sizeof d);
	d.colour = dst->texture;
	d.textures[0] = src->texture;
	for (gpu::Sampler & s : d.samplers) {
		s.minLinear = s.magLinear = s.mipLinear = 1;
		s.address[0] = s.address[1] = s.address[2] = gpu::ADDRESS_CLAMP;
		s.maxLod = 1000.0f;
		s.maxAnisotropy = 1;
	}
	d.viewport[2] = (float)dst->hostWidth;
	d.viewport[3] = (float)dst->hostHeight;
	d.scissor = { 0, 0, (LONG)dst->hostWidth, (LONG)dst->hostHeight };
	d.vertexShader = vs;
	d.pixelShader = ps;
	d.state.writeMask = 15;
	d.state.depthFunc = 7;
	d.state.stencilFunc = 7;
	d.state.topology = gpu::TOPOLOGY_TRIANGLES;
	d.vertexConstants = d.pixelConstants = texel;
	d.vertexConstantBytes = d.pixelConstantBytes = sizeof texel;
	d.indices = indices;
	d.indexCount = 3;
	g_gpu->Submit(d);
}

// Draws from cached geometry, or from s_fetched (one float4 per attribute) and s_expanded
static void DrawPlaced(Place place, uint16_t attributes, gpu::Topology topology, gpu::Geometry * geometry, UINT vertexCount,
                       UINT indexCount) {
	UINT width = 0;
	for (int i = 0; i < 16; i++)
		if (attributes & (1 << i)) width += 4;
	// an extended picture is drawn in the middle, then over each bar
	Place passes[3] = { place, PLACE_BAR_LEFT, PLACE_BAR_RIGHT };
	int count = place == PLACE_EXTEND ? 3 : 1;
	for (int i = 0; i < count; i++) {
		static DrawRecord r;
		r.copyTo = r.copyFrom = nullptr;
		DWORD fog = D3D__RenderState[RS_FOGENABLE];
		if (g_options.noFog) D3D__RenderState[RS_FOGENABLE] = 0;
		bool prepared = Prepare(attributes, passes[i], r);
		D3D__RenderState[RS_FOGENABLE] = fog;
		if (s_asking) s_askReady &= prepared;
		if (!prepared || s_asking) return;
		gpu::Draw & d = r.draw;
		// a stage behind the pause screen counts as the scene too, or changing the HUD's white there changes the
		// whole picture
		if (s_hdr && !s_hdrSceneDrawn && (!s_menu || s_stage) && d.depth && d.colour == BackTarget()->texture)
			s_hdrSceneDrawn = true, s_sceneDepth = d.depth;
		if (s_snowOverlay) SnowOver();
		bool again = s_hdrOverlay;
		if (again) HdrEndScene();
		if (!s_scaleScene && !s_menu && d.depth && d.colour == BackTarget()->texture) s_scaleScene = true;
		if (s_scaleOverlay) again = true, ShowAtPictureSize();
		if (again) {
			// the first HUD draw: finish the scene and prepare this draw again
			if (g_options.noFog) D3D__RenderState[RS_FOGENABLE] = 0;
			prepared = Prepare(attributes, passes[i], r);
			D3D__RenderState[RS_FOGENABLE] = fog;
			if (!prepared) return;
		}
		d.whole = d.kept = false;
		d.spent = 0;
		d.geometry = geometry;
		d.vertices = geometry ? nullptr : s_fetched.data();
		d.stride = width * 4;
		d.vertexCount = vertexCount;
		d.indices = geometry ? nullptr : s_expanded.data();
		d.indexCount = indexCount;
		d.state.topology = topology;
		SeenDraw(d.state, CurrentTargets().colour->samples > 1, d.depth);
		s_stats.draws++;
		s_stats.cached += geometry != nullptr;
		s_stats.vertices += vertexCount;
		s_stats.indices += indexCount;
		s_frameStats.draws++;
		s_frameStats.kept += geometry != nullptr;
		if (!geometry) s_frameStats.streamed += vertexCount;
		if (r.copyTo) g_gpu->Copy(r.copyTo, r.copyFrom);
		double start = s_slow ? Seconds() : 0;
		// JSRF_SKIP=a-b skips the frame's draws a to b-1 (debug)
		static long skipA = -1, skipB = -1;
		static bool skipRead = (sscanf(getenv("JSRF_SKIP") ? getenv("JSRF_SKIP") : "", "%ld-%ld", &skipA, &skipB), true);
		static DWORD skipFrame;
		static long skipIndex;
		if (skipFrame != s_swapCount) skipFrame = s_swapCount, skipIndex = 0;
		long drawIndex = skipIndex++;
		if (Dumping()) out("  (draw index %ld)", drawIndex);
		static long only = getenv("JSRF_ONLY") ? atol(getenv("JSRF_ONLY")) : -1;
		if (!(drawIndex >= skipA && drawIndex < skipB) && (only < 0 || drawIndex == only || drawIndex < 3))
		g_gpu->Submit(d);
		if (s_slow) {
			double end = Seconds();
			s_frameStats.draw += end - start;
			if (!s_frameStats.first) {
				s_frameStats.first = start;
				QueryThreadCycleTime(GetCurrentThread(), &s_frameStats.ranAtFirst);
				s_frameStats.clockAtFirst = __rdtsc();
			}
			else s_frameStats.gap = std::max(s_frameStats.gap, start - s_frameStats.last);
			s_frameStats.last = end;
		}
	}
}

static void Submit(gpu::Topology topology, uint16_t attributes, UINT vertexCount) {
	if (s_expanded.empty() || !vertexCount) return;
	Place place = Dumping() ? PLACE_UNKNOWN : PlaceQuick(vertexCount);
	if (place == PLACE_UNKNOWN) place = PlaceOf(attributes, vertexCount);
	DrawPlaced(place, attributes, topology, nullptr, vertexCount, (UINT)s_expanded.size());
}

// Fetches vertices [first, first + count) of the layout. up and upStride: the memory of a Draw*UP call.
static uint16_t Fetch(UINT first, UINT count, const BYTE * up, UINT upStride) {
	const VertexLayout & layout = CurrentLayout();
	uint16_t attributes = 0;
	for (int i = 0; i < 16; i++) {
		if (!(layout.attributes & (1 << i))) continue;
		if (!up && !s_streams[layout.slot[i].stream].buffer) continue;
		attributes |= 1 << i;
	}
	UINT width = 0;
	for (int i = 0; i < 16; i++)
		if (attributes & (1 << i)) width += 4;
	s_fetched.resize((size_t)width * count);
	UINT at = 0;
	for (int i = 0; i < 16; i++) {
		if (!(attributes & (1 << i))) continue;
		const Slot & slot = layout.slot[i];
		UINT stride = up ? upStride : s_streams[slot.stream].stride;
		const BYTE * base = up ? up : (const BYTE *)s_streams[slot.stream].buffer->Data;
		FetchAttribute(base + (size_t)first * stride + slot.offset, stride, slot.type, s_fetched.data() + at, width, count);
		at += 4;
	}
	return attributes;
}

// Geometry cache. The game draws the stage from buffers it wrote once, so a repeated draw is kept on the GPU once its
// memory stayed the same for a few frames. The key is the memory it reads, the counts and the layout. The game can
// still write that memory, so a cached draw is used only if:
// - its pages weren't written (host/watch.cpp, read once a frame) and its first and last words are the same (catches
//   later writes in the same frame), or
// - its hash is the same, when a page was written or isn't watched
// Changed entries are dropped. Those that keep changing are ignored for a while, longer each time.

static uint64_t Rotate(uint64_t v, int n) { return v << n | v >> (64 - n); }

static uint64_t Fold(uint64_t a, uint64_t b) {
	unsigned __int128 r = (unsigned __int128)a * b;
	return (uint64_t)r ^ (uint64_t)(r >> 64);
}

// Eight sums at once, 64 bytes per step. The last step covers the last 64 bytes.
typedef uint64_t Lanes __attribute__((vector_size(64)));
__attribute__((always_inline)) static inline uint64_t HashBytes(const void * data, size_t bytes) {
	const BYTE * p = (const BYTE *)data;
	constexpr uint64_t A = 0x9E3779B97F4A7C15ull, B = 0xD6E8FEB86659FD93ull;
	if (bytes < 64) {
		uint64_t w[8] = {};
		memcpy(w, p, bytes);
		return Fold(Fold(w[0] ^ A, w[1] ^ B) ^ w[4] ^ bytes, Fold(w[2] ^ B, w[3] ^ A) ^ w[5]) ^ Fold(w[6] ^ A, w[7] ^ B);
	}
	Lanes sum = { A ^ bytes, 0xC2B2AE3D27D4EB4Full, 0x165667B19E3779F9ull, 0x27D4EB2F165667C5ull,
	              0x9FB21C651E98DF25ull, B, 0xFF51AFD7ED558CCDull, 0xC4CEB9FE1A85EC53ull };
	Lanes key = { 0xBE4BA423396CFEB8ull, 0x1CAD21F72C81017Cull, 0xDB979083E96DD4DEull, 0x1F67B3B7A4A44072ull,
	              0x78E5C0CC4EE679CBull, 0x2172FFCC7DD05A82ull, 0x8E2443F7744608B8ull, 0x4C263A81E69035E0ull };
	auto step = [&](const BYTE * at) __attribute__((always_inline)) {
		Lanes w;
		memcpy(&w, at, 64);
		Lanes k = w ^ key;
		sum += __builtin_shufflevector(w, w, 1, 0, 3, 2, 5, 4, 7, 6) + (k & 0xFFFFFFFFull) * (k >> 32);
		key += A;   // makes the order count
	};
	const BYTE * last = p + bytes - 64;
	for (size_t n = 1; p < last; p += 64, n++) {
		step(p);
		if (n & 15) continue;
		sum ^= sum >> 47 ^ key;
		sum = (sum & 0xFFFFFFFFull) * 0x9E3779B1ull + ((sum >> 32) * 0x9E3779B1ull << 32);
	}
	step(last);
	return Fold(Fold(sum[0] ^ A, sum[1]) ^ Fold(sum[2] ^ B, sum[3]), Fold(sum[4] ^ B, sum[5]) ^ Fold(sum[6] ^ A, sum[7]) ^ bytes);
}

#ifdef __x86_64__
__attribute__((target("avx2"))) static uint64_t HashBytesAvx2(const void * data, size_t bytes) { return HashBytes(data, bytes); }
#endif
uint64_t HostHashBytes(const void * data, size_t bytes) {
#ifdef __x86_64__
	static const bool avx2 = __builtin_cpu_supports("avx2");
	if (avx2) return HashBytesAvx2(data, bytes);
#endif
	return HashBytes(data, bytes);
}

// Samples sixteen words and the last one, to notice memory that was reused or moved
uint64_t HostProbeBytes(const void * data, size_t bytes) {
	const BYTE * p = (const BYTE *)data;
	uint64_t h = bytes, w;
	size_t step = (bytes - 8) / 16;
	for (int i = 0; i < 17; i++) memcpy(&w, p + i * step, 8), h = Rotate(h ^ w, 23) * 0x9E3779B97F4A7C15ull;
	return h;
}
constexpr size_t PROBED_INDICES = 1024, PROBED = 8192;   // in bytes. Anything smaller, or changed before, is fully checked
														 // every frame.

struct GeometryKey {
	size_t indices, vertices;   // index data (0 if none) and stream 0 data
	uint64_t layout;           // vertex shader object's serial (odd) or FVF (even)
	UINT count, first;         // indices or vertices drawn; the first vertex, or the base of the indices
	UINT stride, type;
	bool operator==(const GeometryKey & o) const { return !memcmp(this, &o, sizeof *this); }
};
struct GeometryKeyHash {
	size_t operator()(const GeometryKey & k) const {
		uint64_t h = Mix(k.indices ^ Mix(k.vertices));
		h = Mix(h ^ k.layout);
		h = Mix(h ^ (k.count | (uint64_t)k.first << 32));
		return (size_t)Mix(h ^ (k.stride | (uint64_t)k.type << 32));
	}
};
struct GeometryEntry;
typedef std::pair<const GeometryKey, GeometryEntry> GeometryNode;
struct GeometryEntry {
	gpu::Geometry * geometry = nullptr;
	gpu::Geometry * flat = nullptr;   // with snow: the parts it can lie on. The rest is in geometry.
	bool steep = false;               // geometry is all walls
	bool covered = false;             // low snow lies on all of geometry. It always does on flat.
	bool moves = false;               // not part of the stage, so it may be under a roof now
	bool solid = false;               // every vertex's alpha is 1
	unsigned shows = 0;               // the light map (stage 1) whose alpha is above 0 all over it
	uint64_t indexHash = 0, vertexHash = 0, probe = 0, indexProbe = 0;
	GeometryNode * next = nullptr;   // the draw that followed this one last time
	UINT low = 0, vertexCount = 0, indexCount = 0, bytes = 0;
	uint16_t attributes = 0;
	uint8_t topology = 0;
	LampSet * lamps = nullptr;
	float middle[3], half[3];   // bounding box centre and half size, half[0] < 0 if unknown
	uint8_t stable = 0;     // frames in a row it was unchanged
	uint8_t changes = 0;    // times it changed
	bool seen = false;      // its hashes are valid
	unsigned seenFrame = 0;
	unsigned frame = 0;     // frame it was last drawn
	uint8_t turn = 0;       // which frame a large one gets its full check
	unsigned retry = 0;     // frame to look at it again, after changing too often
};
static std::unordered_map<GeometryKey, GeometryEntry, GeometryKeyHash> s_geometry;
static GeometryNode * s_lastNode;
static unsigned s_drawFrame = 1;
static size_t s_geometryBytes;
constexpr UINT KEEP_A_FRAME = 2 << 20;   // rough limit on bytes newly cached per frame, to spread out a stage coming into view
static UINT s_keepRoom = KEEP_A_FRAME;
static GeometryEntry * s_watching;      // entry of the draw going the uncached way, for Watch

static size_t GeometryKept() { return s_geometryBytes; }

static void Drop(GeometryEntry & e);
// Snow changes how geometry is kept
static void KeptForSnow() {
	static unsigned snow;
	if (snow == SnowKept()) return;
	snow = SnowKept();
	for (auto & [key, e] : s_geometry)
		if (e.geometry) Drop(e);
}

static void Drop(GeometryEntry & e) {
	LampsForget(e.lamps);
	g_gpu->Release(e.geometry);
	if (e.flat) g_gpu->Release(e.flat);
	e.geometry = e.flat = nullptr;
	s_geometryBytes -= e.bytes;
	e.bytes = 0;
}

// Ignores an entry that changes too often, from a second (at 240 Hz) up to half a minute
static void Changed(GeometryEntry & e) {
	e.stable = 0;
	e.seen = false;
	if (e.changes < 255) e.changes++;
	if (e.changes >= 3) e.retry = s_drawFrame + (240u << std::min(e.changes - 3, 5));
}

// Now and then frees entries that weren't drawn for a while, sooner when a lot is cached
static void GeometryFrame() {
	s_drawFrame++;
	s_keepRoom = KEEP_A_FRAME;
	if (s_drawFrame % 512) return;
	unsigned age = s_geometryBytes > (768u << 20) ? 512 : 8192;
	for (auto it = s_geometry.begin(); it != s_geometry.end();) {
		GeometryEntry & e = it->second;
		if (s_drawFrame - e.frame > age) {
			if (e.geometry) Drop(e);
			it = s_geometry.erase(it);
		} else {
			e.next = nullptr;
			++it;
		}
	}
	s_lastNode = nullptr;
}

// Whether the draw's box is entirely off screen or behind the camera
static bool OutOfView(const GeometryEntry & e) {
	const float (*m)[4] = Together().worldViewProjection.m;
	auto past = [&](float x, float y, float w) {
		float middle = m[3][0] * x + m[3][1] * y + m[3][3] * w, reach = 0;
		for (int i = 0; i < 3; i++) {
			float along = m[i][0] * x + m[i][1] * y + m[i][3] * w;
			middle += along * e.middle[i];
			reach += fabsf(along) * e.half[i];
		}
		return middle + reach < 0;
	};
	float wide = s_wideScale;   // the widescreen edges
	return past(wide, 0, 1) || past(-wide, 0, 1) || past(0, 1, 1) || past(0, -1, 1) || past(0, 0, 1);
}

// Draws count indices (or vertices from first, without indices) from the cache if its memory is unchanged. Otherwise
// returns false, with s_watching set if Watch should look at the draw afterwards.
static bool DrawKept(DWORD type, UINT count, const WORD * indices, UINT first) {
	s_watching = nullptr;
	if (Dumping()) return false;
	const VertexLayout & layout = CurrentLayout();
	const XResource * buffer = s_streams[0].buffer;
	UINT stride = s_streams[0].stride;
	if (layout.streams != 1 || !buffer || !stride) return false;
	GeometryKey key = { (size_t)indices, buffer->Data, (s_vertexHandle & 1) ? CurrentProgramObject()->serial << 1 | 1 : (uint64_t)s_vertexHandle << 1,
	                    count, first, stride, type };
	GeometryNode * node = s_lastNode ? s_lastNode->second.next : nullptr;   // usually the same order as last frame
	if (!node || !(node->first == key)) {
		node = &*s_geometry.try_emplace(key).first;
		if (s_lastNode) s_lastNode->second.next = node;
	}
	s_lastNode = node;
	GeometryEntry & e = node->second;
	e.frame = s_drawFrame;
	if (!e.geometry) {
		if (e.retry <= s_drawFrame) s_watching = &e;
		return false;
	}
	const BYTE * vertices = (const BYTE *)(size_t)buffer->Data + (size_t)(first + e.low) * stride;
	size_t vertexBytes = (size_t)e.vertexCount * stride, indexBytes = (size_t)count * 2;
	// large ones get a full check every 16th frame and a sampled one in between
	static const bool check = getenv("JSRF_KEEPCHECK");
	bool steady = !e.changes && ((s_drawFrame + e.turn) & 15), same = true;
	if (indices) {
		bool probed = steady && indexBytes > PROBED_INDICES;
		same = !probed || HostProbeBytes(indices, indexBytes) == e.indexProbe;
		if (same && (!probed || check)) {
			same = HostHashBytes(indices, indexBytes) == e.indexHash;
			if (probed && !same) HostLog("keepcheck: missed, %u indices", count);
		}
	}
	if (same) {
		bool probed = steady && vertexBytes > PROBED;
		same = !probed || HostProbeBytes(vertices, vertexBytes) == e.probe;
		if (same && (!probed || check)) same = HostHashBytes(vertices, vertexBytes) == e.vertexHash;
		if (probed && check && !same && HostProbeBytes(vertices, vertexBytes) == e.probe) HostLog("keepcheck: missed, %u vertices of %u bytes", e.vertexCount, stride);
	}
	if (!same) {
		Drop(e);
		Changed(e);
		if (e.retry <= s_drawFrame) s_watching = &e;
		return false;
	}
	Place place = PlaceQuick(e.vertexCount);
	if (place == PLACE_UNKNOWN) return false;   // depends on its vertices, so don't use the cache
	if (e.half[0] >= 0 && !s_placeMove && OutOfView(e)) s_stats.culled++;
	else {
		s_drawBox = e.half[0] >= 0 ? e.middle : nullptr;
		s_drawSteep = e.steep;
		s_drawSolid = e.solid;
		s_drawShows = e.shows;
		const DWORD * rs = D3D__RenderState;
		bool low = SnowKept() > 1 && (!e.moves || SnowOpen(&Together().worldView.m[0][0])), painted = rs[RS_ALPHABLENDENABLE] && !rs[RS_ZWRITEENABLE] && rs[RS_DESTBLEND] > 1;   // on the ground, under low snow
		s_drawCovered = e.covered && low;
		if (!s_drawCovered || !painted) DrawPlaced(place, e.attributes, (gpu::Topology)e.topology, e.geometry, e.vertexCount, e.indexCount);
		s_drawSteep = false;
		s_drawCovered = low;
		if (e.flat && !(low && painted)) DrawPlaced(place, e.attributes, (gpu::Topology)e.topology, e.flat, e.vertexCount, e.indexCount);
		s_drawBox = nullptr;
		s_drawCovered = s_drawSolid = s_drawSteep = false;
	}
	if (e.lamps && CurrentTargets().colour == BackTarget())
		LampsDrawn(*e.lamps, Together().worldView, s_transforms[TS_PROJECTION], s_wideScale, s_fixedConstants.head.reverse);
	return true;
}

// Whether alpha cuts holes in a texture, like a grate's or leaves
static bool Holes(const XPixelContainer * texture) {
	XTextureInfo info = XDecodeTexture(texture);
	const uint64_t * at = (const uint64_t *)(size_t)texture->Data, * end = at + (size_t)((info.width + 3) / 4) * ((info.height + 3) / 4) * (info.format == 0x0C ? 1 : 2);
	if (info.format == 0x0C) {
		for (; at < end; at++)
			if ((*at & 0xFFFF) <= (*at >> 16 & 0xFFFF) && *at >> 32 & *at >> 33 & 0x55555555) return true;
	} else if (info.format == 0x0E) {
		for (; at < end; at += 2)
			if (*at - 0x1111111111111111 & ~*at & 0x8888888888888888) return true;
	}
	return false;
}

// After an uncached draw: updates its entry, and caches s_fetched and s_expanded once it was the same for a few
// frames. low: the lowest vertex index.
static void Watch(GeometryEntry & e, const WORD * indices, UINT count, UINT first, UINT low, UINT vertexCount, uint16_t attributes,
                  gpu::Topology topology) {
	if (s_expanded.empty() || !vertexCount || !attributes) return;
	struct Timed {
		double start = s_slow ? Seconds() : 0;
		~Timed() { if (s_slow) s_frameStats.watch += Seconds() - start; }
	} timed;
	UINT stride = s_streams[0].stride;
	const BYTE * vertices = (const BYTE *)(size_t)s_streams[0].buffer->Data + (size_t)(first + low) * stride;
	size_t vertexBytes = (size_t)vertexCount * stride, indexBytes = (size_t)count * 2;
	uint64_t indexHash = indices ? HostHashBytes(indices, indexBytes) : 0, vertexHash = HostHashBytes(vertices, vertexBytes);
	if (e.seen && indexHash == e.indexHash && vertexHash == e.vertexHash) {
		if (e.seenFrame != s_drawFrame && e.stable < 255) e.stable++;
	} else {
		if (e.seen) Changed(e);
		e.indexHash = indexHash;
		e.vertexHash = vertexHash;
		e.seen = e.retry <= s_drawFrame;
	}
	e.seenFrame = s_drawFrame;
	if (e.stable < 2 || !s_keepRoom) return;
	UINT width = 0;
	for (int i = 0; i < 16; i++)
		if (attributes & (1 << i)) width += 4;
	UINT bytes = (UINT)(s_fetched.size() + s_expanded.size()) * 4;
	// fixed pipeline only, since vertex programs can move vertices anywhere
	const VertexShaderObject * object = CurrentProgramObject();
	bool fixed = (object ? object->program.empty() : (s_vertexHandle & 0xE) == 2) && (attributes & 1), plain = fixed && topology == gpu::TOPOLOGY_TRIANGLES;
	e.solid = fixed;
	if (fixed && attributes & 1 << 3)
		for (size_t at = 4 * std::popcount(attributes & 7u) + 3; at < s_fetched.size(); at += width) if (s_fetched[at] < 1) e.solid = false;
	UINT walls = 0;
	e.steep = e.covered = e.moves = false;
	if (plain && SnowKept() == 1) {
		walls = SnowSort(s_fetched.data(), width, s_expanded);
		e.steep = walls > 0;
	} else if (fixed && SnowKept() > 1 && topology >= gpu::TOPOLOGY_TRIANGLES && s_textures[0] && !Holes(s_textures[0])) {
		static std::vector<uint32_t> list;
		list.clear();
		if (plain) list = s_expanded;
		else for (size_t i = 2; i < s_expanded.size(); i++) {
			uint32_t a = s_expanded[i - 2], b = s_expanded[i - 1], c = s_expanded[i];
			if (a != b && b != c && a != c) list.insert(list.end(), { i & 1 ? b : a, i & 1 ? a : b, c });
		}
		walls = SnowLies(&Together().worldView.m[0][0], s_fetched, width, list, e.moves);
		if (walls < list.size()) {
			s_expanded = list;
			topology = gpu::TOPOLOGY_TRIANGLES;
			e.covered = !walls;
		}
	}
	e.shows = 0;
	if (HostTexture light; e.solid && attributes & 1 << 10 && topology >= gpu::TOPOLOGY_TRIANGLES && s_textures[1] && StraightCoordinates() && HostGetTexture(s_textures[1], light) && !light.solid &&
	    HostTextureShows(s_textures[1], light.made, s_fetched.data() + 4 * std::popcount(attributes & 1023u), width, s_expanded, topology == gpu::TOPOLOGY_TRIANGLE_STRIP)) e.shows = light.made;
	UINT all = (UINT)s_expanded.size();
	if (walls && walls < all) {
		e.flat = g_gpu->CreateGeometry(s_fetched.data(), width * 4, (UINT)s_fetched.size() / width, s_expanded.data() + walls, all - walls);
		bytes += (UINT)s_fetched.size() * 4;
	}
	e.geometry = g_gpu->CreateGeometry(s_fetched.data(), width * 4, (UINT)s_fetched.size() / width, s_expanded.data(), e.flat ? walls : all);
	if (!e.geometry) {
		if (e.flat) g_gpu->Release(e.flat);
		e.flat = nullptr;
		return;
	}
	s_keepRoom -= std::min(s_keepRoom, bytes);
	s_frameStats.made++;
	s_geometryBytes += bytes;
	e.bytes = bytes;
	static uint8_t turn;
	e.turn = turn++;
	if (indexBytes > PROBED_INDICES) e.indexProbe = HostProbeBytes(indices, indexBytes);
	if (vertexBytes > PROBED) e.probe = HostProbeBytes(vertices, vertexBytes);
	e.low = low;
	e.vertexCount = vertexCount;
	e.indexCount = (UINT)s_expanded.size();
	e.attributes = attributes;
	e.topology = (uint8_t)topology;
	e.half[0] = -1;
	if (plain) {
		float low[3] = { INFINITY, INFINITY, INFINITY }, high[3] = { -INFINITY, -INFINITY, -INFINITY };
		for (UINT v = 0; v < vertexCount; v++)
			for (int i = 0; i < 3; i++) low[i] = std::min(low[i], s_fetched[v * width + i]), high[i] = std::max(high[i], s_fetched[v * width + i]);
		for (int i = 0; i < 3; i++) e.middle[i] = (low[i] + high[i]) / 2, e.half[i] = (high[i] - low[i]) * 0.5001f + 0.001f;
	}
	if (s_drawGlow && !CurrentProgramObject() && topology == gpu::TOPOLOGY_TRIANGLES) e.lamps = LampsMake(s_drawGlow, s_fetched.data(), width, attributes, s_expanded);
}

static void DrawIndices(DWORD type, UINT count, const WORD * indices, UINT base, const BYTE * up, UINT stride) {
	if (!count || Unseen()) return;
	GeometryEntry * watching = nullptr;
	if (!up) {
		if (DrawKept(type, count, indices, base)) return;
		watching = s_watching;
	}
	UINT low = 0xFFFFFFFF, high = 0;
	for (UINT i = 0; i < count; i++) {
		low = std::min<UINT>(low, indices[i]);
		high = std::max<UINT>(high, indices[i]);
	}
	UINT vertices = high - low + 1;
	uint16_t attributes = Fetch(base + low, vertices, up, stride);
	gpu::Topology topology = Expand(type, count, s_expanded, [&](UINT i) { return (uint32_t)(indices[i] - low); });
	Submit(topology, attributes, vertices);
	if (watching) Watch(*watching, indices, count, base, low, vertices, attributes, topology);
}

// Immediate mode. Every vertex carries all sixteen registers, but only those set inside Begin/End or in the shader's
// declaration are sent.
static DWORD s_immediateType;
static std::vector<float> s_immediate;
static uint16_t s_immediateSet;

static void SetVertexData(INT index, float a, float b, float c, float d) {
	int reg = index == -1 ? 0 : index;
	if (reg < 0 || reg > 15) return;
	float * v = s_vertexData[reg];
	v[0] = a; v[1] = b; v[2] = c; v[3] = d;
	if (s_immediateType) {
		s_immediateSet |= 1 << reg;
		if (index == -1 || index == 0)
			s_immediate.insert(s_immediate.end(), &s_vertexData[0][0], &s_vertexData[0][0] + 64);
	}
}

extern "C" {

void __stdcall D3DDevice_DrawVertices(DWORD type, UINT first, UINT count) {
	if (!count || Unseen()) return;
	if (DrawKept(type, count, nullptr, first)) return;
	GeometryEntry * watching = s_watching;
	uint16_t attributes = Fetch(first, count, nullptr, 0);
	gpu::Topology topology = Expand(type, count, s_expanded, [](UINT i) { return i; });
	Submit(topology, attributes, count);
	if (watching) Watch(*watching, nullptr, count, first, 0, count, attributes, topology);
}

void __stdcall D3DDevice_DrawVerticesUP(DWORD type, UINT count, const BYTE * data, UINT stride) {
	if (!count || Unseen()) return;
	uint16_t attributes = Fetch(0, count, data, stride);
	gpu::Topology topology = Expand(type, count, s_expanded, [](UINT i) { return i; });
	Submit(topology, attributes, count);
}

void __stdcall D3DDevice_DrawIndexedVertices(DWORD type, UINT count, const WORD * indices) {
	DrawIndices(type, count, indices, s_baseVertex, nullptr, 0);
}

void __stdcall D3DDevice_DrawIndexedVerticesUP(DWORD type, UINT count, const WORD * indices, const BYTE * data, UINT stride) {
	DrawIndices(type, count, indices, 0, data, stride);
}

void __stdcall D3DDevice_Begin(DWORD type) {
	s_immediateType = type;
	s_immediate.clear();
	s_immediateSet = 0;
}

void __stdcall D3DDevice_SetVertexData2f(INT index, float a, float b) { SetVertexData(index, a, b, 0, 1); }
void __stdcall D3DDevice_SetVertexData4f(INT index, float a, float b, float c, float d) { SetVertexData(index, a, b, c, d); }

void __stdcall D3DDevice_End() {
	DWORD type = s_immediateType;
	s_immediateType = 0;
	UINT count = (UINT)(s_immediate.size() / 64);
	if (!type || !count || Unseen()) return;
	uint16_t attributes = s_immediateSet | CurrentLayout().attributes | 1;
	UINT width = 0;
	for (int i = 0; i < 16; i++)
		if (attributes & (1 << i)) width += 4;
	s_fetched.resize((size_t)width * count);
	float * out = s_fetched.data();
	for (UINT n = 0; n < count; n++)
		for (int i = 0; i < 16; i++)
			if (attributes & (1 << i)) {
				memcpy(out, &s_immediate[(size_t)n * 64 + 4 * i], 16);
				out += 4;
			}
	gpu::Topology topology = Expand(type, count, s_expanded, [](UINT i) { return i; });
	Submit(topology, attributes, count);
}

}  // extern "C"
