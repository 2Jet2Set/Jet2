// The Xbox D3D8 device on D3D11. The XDK's inline functions keep D3D__RenderState and D3D__TextureState up to date,
// so the state is read from them when something is drawn.
#include "xd3d.h"
#include "video.h"
#include <d3dcompiler.h>
#include <dxgi1_5.h>
#include <malloc.h>
#include <math.h>
#include <process.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <wincodec.h>
#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <wrl/client.h>
#include "host.h"

using Microsoft::WRL::ComPtr;

void HostCreateWindow();
void HostSkipToMission();
bool HostPlaying();
static bool s_menu;   // the HUD of play is not up (HostPlaying), as of the last frame: the 2D stays 4:3

extern "C" DWORD * D3D__IndexData;
extern float g_viewVolume[4][2];          // MUSASHI's culling planes
struct _D3DMATRIX { float m[4][4]; };
extern _D3DMATRIX g_projectionBuffer;     // MUSASHI's projection matrix

// ---- the device ---------------------------------------------------------------------------------------------------

static ID3D11Device * s_device;
static ID3D11DeviceContext * s_context;
static ID3D11DeviceContext1 * s_context1;
static IDXGISwapChain1 * s_swapChain;
static ID3D11Texture2D * s_swapBuffer;
static ID3D11RenderTargetView * s_swapTarget;
static bool s_tearing;
static UINT s_guestWidth = 640, s_guestHeight = 480;
static UINT s_backWidth, s_backHeight;    // the host size of the back buffer
static float s_wideScale = 1.0f;          // what x of clip space is multiplied by on the back buffer

struct Target {
	ID3D11Texture2D * texture = nullptr;
	ID3D11RenderTargetView * colour = nullptr;
	ID3D11DepthStencilView * depth = nullptr;
	ID3D11ShaderResourceView * view = nullptr;
	ID3D11Texture2D * copy = nullptr;          // what is sampled while the target is also drawn to
	ID3D11ShaderResourceView * copyView = nullptr;
	DWORD format = 0, size = 0;
	UINT width = 0, height = 0;                // of the guest surface
	UINT hostWidth = 0, hostHeight = 0;
	bool wide = false;
};
static std::unordered_map<DWORD, Target *> s_colourTargets;
static std::map<std::pair<DWORD, UINT>, Target *> s_depthTargets;

static XHostResource * s_backSurface, * s_frontSurface, * s_depthSurface;
static XPixelContainer * s_renderTarget, * s_depthStencil;
static XViewport s_viewport = { 0, 0, 640, 480, 0, 1 };
static XMatrix s_transforms[TS_MAX];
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
static const DWORD * s_pixelShader;       // the D3DPIXELSHADERDEF of the shader selected

// What touches the context outside a draw (clears, copies between targets) runs at once.
template <class F> static void Record(F && run) { run(); }

static void Check(HRESULT hr, const char * what) {
	if (FAILED(hr)) HostFatal("%s failed: %08lx", what, hr);
}

extern "C" int HostPlayerState(float * f, int * i);   // x64/edits.py
extern "C" void * HostWatchAlloc(SIZE_T bytes);   // host/watch.cpp
extern "C" bool HostWatchFree(void * base);
void HostWatchFrame();

// The memory of textures and buffers. Blocks of 8 KB and more are write-watched, page aligned (64 KB, Windows's
// granularity), so the textures in them are hashed only when written; smaller ones are cheap to hash.
static void * ContiguousAlloc(size_t bytes, size_t alignment = 4096) {
	if (bytes >= 8192 && alignment <= 65536)
		if (void * memory = HostWatchAlloc(bytes)) return memory;
	void * memory = _aligned_malloc(bytes ? bytes : 1, alignment < 16 ? 16 : alignment);
	if (!memory) HostFatal("out of memory (%zu bytes)", bytes);
	memset(memory, 0, bytes);
	return memory;
}

static void ContiguousFree(void * memory) {
	if (!HostWatchFree(memory)) _aligned_free(memory);
}

static void ForgetTargets(DWORD data) {
	auto it = s_colourTargets.find(data);
	if (it != s_colourTargets.end()) {
		Target * t = it->second;
		if (t->colour) t->colour->Release();
		if (t->view) t->view->Release();
		if (t->texture) t->texture->Release();
		if (t->copyView) t->copyView->Release();
		if (t->copy) t->copy->Release();
		delete t;
		s_colourTargets.erase(it);
	}
}

// Textures the game made to render into (D3DUSAGE_RENDERTARGET), by their memory: the scene goes into them, as the boost
// effect draws it into a 512x512 and a 128x128 one and lays those over the screen. The graffiti editor's targets are
// plain textures and stay as they are.
static std::unordered_map<DWORD, bool> s_sceneTargets;

static void HostSizeOf(UINT width, UINT height, UINT & hostWidth, UINT & hostHeight, bool & screenSized, bool scene = false) {
	// whatever is as large as the screen is rendered at the window's resolution
	screenSized = width >= s_guestWidth && height >= s_guestHeight && width <= s_guestWidth * 2 && height <= s_guestHeight * 2;
	hostWidth = screenSized ? s_backWidth : width;
	hostHeight = screenSized ? s_backHeight : height;
	// a smaller target of the scene, at the window's scale and shape (and widened as the screen is), or the boost
	// stretches 512 pixels across the window
	if (scene && !screenSized) {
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
	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = t->hostWidth;
	desc.Height = t->hostHeight;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	Check(s_device->CreateTexture2D(&desc, nullptr, &t->texture), "render target");
	s_device->CreateRenderTargetView(t->texture, nullptr, &t->colour);
	s_device->CreateShaderResourceView(t->texture, nullptr, &t->view);
	float black[4] = { 0, 0, 0, 1 };
	s_context->ClearRenderTargetView(t->colour, black);
	s_colourTargets[surface->Data] = t;
	return t;
}

// A depth buffer as large as the colour target it is used with.
static Target * DepthTarget(const XPixelContainer * surface, UINT hostWidth, UINT hostHeight) {
	auto key = std::make_pair(surface->Data, hostWidth << 16 | hostHeight);
	auto it = s_depthTargets.find(key);
	if (it != s_depthTargets.end()) return it->second;
	Target * t = new Target;
	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = hostWidth;
	desc.Height = hostHeight;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	desc.SampleDesc.Count = 1;
	desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	Check(s_device->CreateTexture2D(&desc, nullptr, &t->texture), "depth buffer");
	s_device->CreateDepthStencilView(t->texture, nullptr, &t->depth);
	s_context->ClearDepthStencilView(t->depth, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
	s_depthTargets[key] = t;
	return t;
}

struct Bound {
	Target * colour;
	ID3D11DepthStencilView * depth;
};

static Bound CurrentTargets() {
	Bound b = {};
	b.colour = ColourTarget(s_renderTarget);
	if (s_depthStencil) b.depth = DepthTarget(s_depthStencil, b.colour->hostWidth, b.colour->hostHeight)->depth;
	return b;
}

// ---- resources ----------------------------------------------------------------------------------------------------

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
	t->Data = (DWORD)t->memory;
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
			ForgetTargets((DWORD)host->memory);
			s_sceneTargets.erase((DWORD)host->memory);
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
	r->Data += (DWORD)base;
	ForgetTargets(r->Data);
	HostTextureTouched(r->Data);
}

void * __stdcall D3D_AllocContiguousMemory(DWORD bytes, DWORD alignment) { return ContiguousAlloc(bytes, alignment); }

void __stdcall D3D_FreeContiguousMemory(void * memory) {
	ForgetTargets((DWORD)memory);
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
	b->Data = (DWORD)b->memory;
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

// ---- presentation -------------------------------------------------------------------------------------------------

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

constexpr double REFRESH = 59.94;

// Sleeps on a high resolution timer to within a millisecond, then spins: frames leave on time, which a variable
// refresh display shows as they come.
static void WaitUntil(double time) {
	static thread_local HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
	                                                          TIMER_ALL_ACCESS);
	for (;;) {
		double left = time - Seconds();
		if (left <= 0) break;
		if (left > 0.0015 && timer) {
			LARGE_INTEGER due;
			due.QuadPart = -(LONGLONG)((left - 0.001) * 1e7);
			SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
			WaitForSingleObject(timer, INFINITE);
		} else if (left > 0.002) {
			Sleep(1);
		} else {
			YieldProcessor();
		}
	}
}

static unsigned __stdcall VBlankThread(void *) {
	for (;;) {
		double next = (floor(Seconds() * REFRESH) + 1) / REFRESH;
		WaitUntil(next);
		s_vblankCount = s_vblankCount + 1;
		auto callback = s_vblankCallback;
		if (callback) {
			XVBlankData data = { s_vblankCount, s_swapCount, 0 };
			callback(&data);
		}
	}
}

// Saves the picture in texture as a PNG, through the Windows Imaging Component, without its alpha.
static void SavePng(ID3D11Texture2D * texture, const wchar_t * path) {
	D3D11_TEXTURE2D_DESC desc;
	texture->GetDesc(&desc);
	desc.Usage = D3D11_USAGE_STAGING;
	desc.BindFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.MiscFlags = 0;
	ComPtr<ID3D11Texture2D> staging;
	if (FAILED(s_device->CreateTexture2D(&desc, nullptr, &staging))) return;
	s_context->CopyResource(staging.Get(), texture);
	D3D11_MAPPED_SUBRESOURCE mapped;
	if (FAILED(s_context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return;
	std::vector<BYTE> rgb((size_t)desc.Width * desc.Height * 3);
	for (UINT y = 0; y < desc.Height; y++) {
		const BYTE * from = (const BYTE *)mapped.pData + (size_t)y * mapped.RowPitch;
		BYTE * to = rgb.data() + (size_t)y * desc.Width * 3;
		for (UINT x = 0; x < desc.Width; x++) {
			// the back buffer is BGRA, as WIC's 24-bit format is BGR: the alpha goes
			to[x * 3] = from[x * 4];
			to[x * 3 + 1] = from[x * 4 + 1];
			to[x * 3 + 2] = from[x * 4 + 2];
		}
	}
	s_context->Unmap(staging.Get(), 0);
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	ComPtr<IWICImagingFactory> factory;
	ComPtr<IWICStream> stream;
	ComPtr<IWICBitmapEncoder> encoder;
	ComPtr<IWICBitmapFrameEncode> frame;
	WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
	if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
	    FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromFilename(path, GENERIC_WRITE)) ||
	    FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) ||
	    FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
	    FAILED(encoder->CreateNewFrame(&frame, nullptr)) || FAILED(frame->Initialize(nullptr)) ||
	    FAILED(frame->SetSize(desc.Width, desc.Height)) || FAILED(frame->SetPixelFormat(&format)) ||
	    FAILED(frame->WritePixels(desc.Height, desc.Width * 3, (UINT)rgb.size(), rgb.data())) ||
	    FAILED(frame->Commit()) || FAILED(encoder->Commit()))
		HostLog("could not save %ls", path);
}

// F12: a report of the next frame in reports\ beside the executable, for a picture that looks wrong. reportNNN.png is
// the frame as shown; reportNNN.txt the settings, whether the game is in play, the last lines logged, and every draw
// of the frame with where widescreen put it (see DumpDraw).
static FILE * s_report;
static long s_reportFrame = -1;     // the frame the open report is of
static wchar_t s_reportPath[MAX_PATH];

static const char * PlaceName(int place);

// At the end of each frame, before the swap count moves on: finishes a report of this frame, or starts one of the next.
static void ReportFrameEnd(ID3D11Texture2D * texture) {
	if (s_report && (long)s_swapCount == s_reportFrame) {
		fprintf(s_report, "\n-- end of frame %ld\n", s_reportFrame);
		fclose(s_report);
		s_report = nullptr;
		SavePng(texture, (std::wstring(s_reportPath) + L".png").c_str());
		HostLog("report saved: %ls.png and .txt", s_reportPath);
		MessageBeep(MB_OK);
	}
	extern double HostGameSeconds();
	extern double HostTestTime(const char * text);
	// JSRF_REPORT=s1,s2,...: reports at those seconds after start, as F12 would, for testing; "p1.5" is on the game's
	// clock, 1.5 s after play begins (as JSRF_INPUT's times)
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
	if (!s_report) return;
	s_reportFrame = (long)s_swapCount + 1;
	SYSTEMTIME now;
	GetLocalTime(&now);
	fprintf(s_report, "Jet2PC report, %04d-%02d-%02d %02d:%02d:%02d, frame %ld\n", now.wYear, now.wMonth, now.wDay, now.wHour,
	        now.wMinute, now.wSecond, s_reportFrame);
	fprintf(s_report, "window %dx%d%s, widescreen %d (2D scale %.4f), logic %d Hz, \n",
	        g_options.width, g_options.height, g_options.fullscreen ? " fullscreen" : "", g_options.widescreen, s_wideScale,
	        g_options.logic);
	fprintf(s_report, "in play (the HUD keeps to the edges): %s\n", s_menu ? "no, 2D stays 4:3" : "yes");
	{
		// where the first player is: tools/test.py --at puts a test there
		float f[5];
		int i[5];
		if (HostPlayerState(f, i))
			fprintf(s_report, "player %.2f %.2f %.2f angle %d (tools/test.py --at %.2f,%.2f,%.2f,%d)\n", f[0], f[1], f[2], i[1],
			        f[0], f[1], f[2], i[1]);
	}
	fprintf(s_report, "\n-- the last lines logged\n");
	HostRecentLog(s_report);
	fprintf(s_report, "\n-- the draws of frame %ld: place, x and y on the 640x480 picture (-1: 3D, not placed)\n", s_reportFrame);
}

double HostGameSeconds();
static bool s_shotNow;   // a shot is wanted of this frame (the last one, at JSRF_EXIT)

double HostTestTime(const char * text);

// JSRF_CAPTURE="p1,p4": every frame drawn from the first time of the game's clock to the second (as JSRF_EXIT's) goes
// to capture.bin: the width and height (two 32-bit words), then each frame's BGRA pixels, top row first. With
// JSRF_FAST every tick is drawn, so a capture at 240 Hz has 240 frames a second (tools/capture.py makes a video).
static void Capture(ID3D11Texture2D * texture) {
	static const char * range = getenv("JSRF_CAPTURE");
	static FILE * file;
	if (!range) return;
	const char * comma = strchr(range, ',');
	double now = HostGameSeconds();
	if (!comma || now < HostTestTime(range) || now >= HostTestTime(comma + 1)) return;
	D3D11_TEXTURE2D_DESC desc;
	texture->GetDesc(&desc);
	if (!file) {
		if (!(file = fopen("capture.bin", "wb"))) { range = nullptr; return; }
		UINT size[2] = { desc.Width, desc.Height };
		fwrite(size, sizeof size, 1, file);
	}
	desc.Usage = D3D11_USAGE_STAGING;
	desc.BindFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.MiscFlags = 0;
	static ID3D11Texture2D * staging;
	if (!staging && FAILED(s_device->CreateTexture2D(&desc, nullptr, &staging))) return;
	s_context->CopyResource(staging, texture);
	D3D11_MAPPED_SUBRESOURCE mapped;
	if (SUCCEEDED(s_context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped))) {
		for (UINT y = 0; y < desc.Height; y++) fwrite((BYTE *)mapped.pData + y * mapped.RowPitch, 4, desc.Width, file);
		s_context->Unmap(staging, 0);
		fflush(file);
	}
}

// JSRF_SHOT=n saves the picture every n seconds of the game's clock as shotNNN.bmp.
static void Screenshot(ID3D11Texture2D * texture) {
	ReportFrameEnd(texture);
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
	D3D11_TEXTURE2D_DESC desc;
	texture->GetDesc(&desc);
	desc.Usage = D3D11_USAGE_STAGING;
	desc.BindFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	ID3D11Texture2D * staging;
	if (FAILED(s_device->CreateTexture2D(&desc, nullptr, &staging))) return;
	s_context->CopyResource(staging, texture);
	D3D11_MAPPED_SUBRESOURCE mapped;
	if (SUCCEEDED(s_context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped))) {
		char name[32];
		snprintf(name, sizeof name, "shot%03d.bmp", number++);
		if (FILE * file = fopen(name, "wb")) {
			BITMAPFILEHEADER head = { 0x4D42 };
			BITMAPINFOHEADER info = { sizeof info, (LONG)desc.Width, -(LONG)desc.Height, 1, 32 };
			head.bfOffBits = sizeof head + sizeof info;
			head.bfSize = head.bfOffBits + desc.Width * desc.Height * 4;
			fwrite(&head, sizeof head, 1, file);
			fwrite(&info, sizeof info, 1, file);
			for (UINT y = 0; y < desc.Height; y++) fwrite((BYTE *)mapped.pData + y * mapped.RowPitch, 4, desc.Width, file);
			fclose(file);
		}
		s_context->Unmap(staging, 0);
	}
	staging->Release();
}

static HANDLE s_gameThread;
static volatile DWORD s_lastPresent;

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

// ---- fullscreen ----------------------------------------------------------------------------------------------------
// Fullscreen is a borderless window over the whole monitor; the display keeps its mode and the swap chain is the same
// one as in a window, so switching changes nothing but sizes. The swap chain's buffers have the monitor's proportions
// around the game's picture, which they hold in the middle at the resolution chosen, and Windows scales them to the
// monitor (DXGI_SCALING_STRETCH): the picture fills it as far as its proportions allow, without being distorted.

void HostResizeWindow();
void HostSaveDisplayOptions();
void HostMonitorSize(int & width, int & height);   // host/window.cpp
static void ApplyDisplaySettings();

static UINT SwapChainFlags() { return s_tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0; }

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
static UINT OutputWidth() { UINT w, h; OutputSize(w, h); return w; }
static UINT OutputHeight() { UINT w, h; OutputSize(w, h); return h; }

// The swap chain's buffers to the output size, after the resolution or fullscreen changed.
static void ResizeSwapBuffers() {
	s_context->OMSetRenderTargets(0, nullptr, nullptr);
	s_context->ClearState();
	s_context->Flush();
	if (s_swapTarget) s_swapTarget->Release(), s_swapTarget = nullptr;
	if (s_swapBuffer) s_swapBuffer->Release(), s_swapBuffer = nullptr;
	HRESULT hr = s_swapChain->ResizeBuffers(0, OutputWidth(), OutputHeight(), DXGI_FORMAT_UNKNOWN, SwapChainFlags());
	if (FAILED(hr)) HostLog("display: ResizeBuffers failed (%08lx)", (unsigned long)hr);
	s_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&s_swapBuffer);
	s_device->CreateRenderTargetView(s_swapBuffer, nullptr, &s_swapTarget);
}

// The back buffer into the window's, in the middle when their sizes differ.
static void CopyToWindow() {
	Target * back = ColourTarget(s_backSurface);
	ID3D11RenderTargetView * none = nullptr;
	s_context->OMSetRenderTargets(1, &none, nullptr);
	UINT outputWidth = OutputWidth(), outputHeight = OutputHeight();
	if (back->hostWidth == outputWidth && back->hostHeight == outputHeight) {
		s_context->CopyResource(s_swapBuffer, back->texture);
	} else {
		float black[4] = { 0, 0, 0, 1 };
		s_context->ClearRenderTargetView(s_swapTarget, black);
		UINT width = std::min(back->hostWidth, outputWidth), height = std::min(back->hostHeight, outputHeight);
		UINT srcX = (back->hostWidth - width) / 2, srcY = (back->hostHeight - height) / 2;
		UINT dstX = (outputWidth - width) / 2, dstY = (outputHeight - height) / 2;
		D3D11_BOX box = { srcX, srcY, 0, srcX + width, srcY + height, 1 };
		s_context->CopySubresourceRegion(s_swapBuffer, 0, dstX, dstY, 0, back->texture, 0, &box);
	}
}


// ---- testing (tools/test.py) ----------------------------------------------------------------------------------------
// The game's clock: its ticks so far over the tick rate. Scripted input, screenshots and the exit go by it, so a test
// does the same at any speed, and a load the game waits through does not move its presses.
// JSRF_FAST=1: no frame waits for its time, and the game runs as fast as the machine does.
// JSRF_EXIT=s: the game exits at s seconds of its clock (or s after play begins, as "p5").
static unsigned long s_ticks;
static bool s_ticked;   // HostSkipDraw counted this frame's tick (the port's ActMan); without it (Jet2's, jsrf_x86.exe) Present does
static double s_playStart = -1;   // the game's clock when play first began (HostPlaying), -1 before
static const bool s_fast = getenv("JSRF_FAST") && atoi(getenv("JSRF_FAST"));

double HostGameSeconds() { return s_ticks / (double)g_options.logic; }
extern "C" unsigned long HostFrameNumber(void) { return (unsigned long)s_swapCount; }   // the frames shown so far

static double s_next;   // when the next frame of the game is due on the screen: a tick of its logic after the last one

// The update rate changed in play (the pause screen's settings, host/window.cpp): taken at the end of a 60 Hz frame,
// with the tick count scaled so the game's clock (HostGameSeconds) goes on from where it was.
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

// The time a test names, as the game's clock: "12" or "p3" (three seconds after play begins). Not yet: a huge time.
double HostTestTime(const char * text) {
	if (*text != 'p') return atof(text);
	return s_playStart < 0 ? 1e30 : s_playStart + atof(text + 1);
}

// JSRF_TRACE=1: trace.txt has the first player's state (src/JSRF/Event/HostGlue.cpp) at the end of each 60 Hz frame
// from play on, numbered from the start of play, to compare the builds and the update rates frame by frame
static void Trace(unsigned long ticks) {
	static FILE * file = getenv("JSRF_TRACE") && atoi(getenv("JSRF_TRACE")) ? fopen("trace.txt", "w") : nullptr;
	int per = g_options.logic / 60;
	if (!file || s_playStart < 0 || ticks % per) return;
	long frame = (long)(ticks / per) - (long)(s_playStart * 60 + 0.5);
	float f[5];
	int i[5];
	if (!HostPlayerState(f, i)) return;
	fprintf(file, "%ld %.9g %.9g %.9g %.9g %.9g %d %d %d %d %08X\n", frame, f[0], f[1], f[2], f[3], f[4], i[0], i[1],
	        i[2], i[3], (unsigned)i[4]);
}

extern "C" int HostPlayerCans(int n);
extern "C" int HostPlayerPlace(const float * at, int angleY);
static void TestFrame() {
	// JSRF_CANS=n: the first player starts play with n cans, once (kept topped up, the HUD's can popped up at each refill)
	static const int cans = getenv("JSRF_CANS") ? atoi(getenv("JSRF_CANS")) : 0;
	static bool cansGiven;
	if (cans && !cansGiven && !s_menu) cansGiven = HostPlayerCans(cans) != 0;
	// JSRF_AT=x,y,z,angle: the first player put there once play begins (a report's "player" line, tools/test.py --at)
	static const char * at = getenv("JSRF_AT");
	static bool placed;
	if (at && !placed && s_playStart >= 0) {
		float f[3] = {};
		int angle = 0;
		sscanf(at, "%f,%f,%f,%d", &f[0], &f[1], &f[2], &angle);
		placed = HostPlayerPlace(f, angle) != 0;
	}
	if (s_playStart < 0 && !s_menu) {
		// at the end of a 60 Hz frame, so that a test's times are on the same ticks at every update rate
		unsigned long per = g_options.logic / 60;
		s_playStart = (s_ticks + per - 1) / per * per / (double)g_options.logic;
		HostLog("play at %.2f s", s_playStart);
	}
	// JSRF_EXIT="p8,60": at whichever of the times comes first
	static const char * exitAt = getenv("JSRF_EXIT");
	static bool lastShot;
	bool due = false;
	for (const char * p = exitAt; p && *p; p = strchr(p, ','), p = p ? p + 1 : p)
		due |= HostGameSeconds() >= HostTestTime(p);
	if (due) {
		// with shots, the next frame is the last one shot
		if (getenv("JSRF_SHOT") && !lastShot) {
			lastShot = s_shotNow = true;
			return;
		}
		HostLog("exit at %.2f s (JSRF_EXIT)", HostGameSeconds());
		fflush(nullptr);
		TerminateProcess(GetCurrentProcess(), 0);
	}
}


// Whether the game should run this tick's logic without drawing it: when the frames fall more than a tick behind (the
// GPU or the draws cannot keep up with the tick rate), the logic keeps to its clock and frames are left out instead,
// or the game itself slows down with the frame rate. At least 30 frames a second are drawn.
extern "C" int HostSkipDraw(void) {
	static int skipped;
	// every tick, not only those drawn: at 240 Hz a hitch at boot left the one tick of the logos' load undrawn, and a
	// test went into the intros
	HostSkipToMission();
	Trace(s_ticks);   // the state after the ticks done
	s_ticks++;
	s_ticked = true;
	ApplyTickRate();
	if (!s_device || s_fast || g_options.authentic) return 0;
	double period = 1.0 / (REFRESH * g_options.logic / 60), now = Seconds();
	if (now > s_next + period && skipped + 1 < g_options.logic / 30) {
		s_next += period;   // the tick Present would have counted
		skipped++;
		return 1;
	}
	skipped = 0;
	return 0;
}

// The window's title, twice a second: the frames a second over the last half second, the 1% lows (the frame rate of
// the slowest one in a hundred of the last two seconds' frames), the size the game is drawn at and its update rate.
static void WindowTitle(double now, double interval) {
	static std::vector<double> intervals;   // of the last two seconds, oldest first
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
	snprintf(title, sizeof title, "Jet2 - %.0f fps (1%% low %.0f) - %ux%u - %d Hz update", recent / 0.5, low,
	         back->hostWidth, back->hostHeight, g_options.logic);
	SetWindowTextA(g_window, title);
}

static void Present() {
	s_lastPresent = GetTickCount();
	double & next = s_next;
	double now = Seconds();
	if (next < now - 0.1) next = now;
	Target * back = ColourTarget(s_backSurface);
	CopyToWindow();
	Screenshot(back->texture);
	s_context->CopyResource(ColourTarget(s_frontSurface)->texture, back->texture);
	if (!s_fast) WaitUntil(next);
	s_swapChain->Present(0, s_tearing ? DXGI_PRESENT_ALLOW_TEARING : 0);
	// a frame a tick of the game's logic, at the same pace the Xbox's 59.94 Hz has to 60
	next += 1.0 / (REFRESH * g_options.logic / 60);
	s_swapCount = s_swapCount + 1;
	if (s_fast) {
		// a blank a frame, as the game's waits for one count them (CActMan::IdleSub)
		s_vblankCount = s_vblankCount + 1;
		if (auto callback = s_vblankCallback) {
			XVBlankData data = { s_vblankCount, s_swapCount, 0 };
			callback(&data);
		}
	}
	HostTextureFrame();
	HostWatchFrame();
	HostSkipToMission();
	s_menu = !HostPlaying();
	if (!s_ticked) {
		s_ticks++;
		Trace(s_ticks);
	}
	s_ticked = false;
	TestFrame();
	HostPumpMessages();
	ApplyDisplaySettings();
	// a frame that took longer than two refreshes, and what it spent its time on
	static double lastFrame, lastPresent;
	if (lastFrame && now - lastFrame > 2.0 / REFRESH)
		HostLog("hitch %.1f ms (game %.1f): %u shaders queued, texture hash %.1f ms, texture create %.1f ms x%u",
		        (now - lastFrame) * 1000, (now - lastPresent) * 1000, g_spentCount[SPENT_COMPILE],
		        g_spent[SPENT_HASH] * 1000, g_spent[SPENT_CREATE] * 1000, g_spentCount[SPENT_CREATE]);
	if (lastFrame) WindowTitle(now, now - lastFrame);
	lastFrame = now;
	double took = lastPresent ? now - lastPresent : 0;   // the game's work since the last Present
	lastPresent = Seconds();
	memset(g_spent, 0, sizeof g_spent);
	memset(g_spentCount, 0, sizeof g_spentCount);
	static unsigned frames;
	static double last, work, worst;   // the time the game and its draws took a frame, from Present to Present
	frames++;
	work += took;
	worst = std::max(worst, took);
	if (now - last >= 2) {
		HostLog("%.1f fps, work %.2f ms a frame, at most %.2f", frames / (now - last), work / frames * 1000, worst * 1000);
		work = worst = 0;
		frames = 0;
		last = now;
	}
}

void HostProfileStart(HANDLE gameThread);   // host/profile.cpp

static void InitDevice() {
	if (s_device) return;
	HostCreateWindow();
	QueryPerformanceFrequency(&s_frequency);
	QueryPerformanceCounter(&s_start);
	UINT flags = 0;
	D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
	Check(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, &level, 1, D3D11_SDK_VERSION, &s_device,
	                        nullptr, &s_context), "D3D11CreateDevice");
	s_context->QueryInterface(__uuidof(ID3D11DeviceContext1), (void **)&s_context1);
	IDXGIDevice * dxgi;
	IDXGIAdapter * adapter;
	IDXGIFactory2 * factory;
	s_device->QueryInterface(__uuidof(IDXGIDevice), (void **)&dxgi);
	dxgi->GetAdapter(&adapter);
	adapter->GetParent(__uuidof(IDXGIFactory2), (void **)&factory);
	IDXGIFactory5 * factory5 = nullptr;
	BOOL tearing = FALSE;
	if (SUCCEEDED(factory->QueryInterface(__uuidof(IDXGIFactory5), (void **)&factory5)))
		factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing, sizeof tearing);
	// with a variable refresh display or none, frames leave when they are done (fullscreen is a window too)
	s_tearing = tearing != 0;
	DXGI_SWAP_CHAIN_DESC1 desc = {};
	desc.Width = OutputWidth();
	desc.Height = OutputHeight();
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	desc.BufferCount = 2;
	desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	desc.Flags = SwapChainFlags();
	Check(factory->CreateSwapChainForHwnd(s_device, g_window, &desc, nullptr, nullptr, &s_swapChain), "swap chain");
	factory->MakeWindowAssociation(g_window, DXGI_MWA_NO_ALT_ENTER);
	s_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&s_swapBuffer);
	s_device->CreateRenderTargetView(s_swapBuffer, nullptr, &s_swapTarget);
	HostTextureInit(s_device, s_context);
	_beginthreadex(nullptr, 0, VBlankThread, nullptr, 0, nullptr);
	DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &s_gameThread, 0, FALSE, DUPLICATE_SAME_ACCESS);
	s_lastPresent = GetTickCount();
	_beginthreadex(nullptr, 0, Watchdog, nullptr, 0, nullptr);
	HostProfileStart(s_gameThread);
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

// The menu's resolution and fullscreen (JSRF/Input/RoboyMenuInput.cpp) change them during the game's frame, while its
// back buffer is drawn to; they are made at the end of it, after it is shown (ApplyDisplaySettings).
static struct { bool pending; int width, height; bool fullscreen; } s_display;

extern "C" void HostApplyDisplaySettings(int width, int height, bool fullscreen) {
	if (width < 640 || height < 480) return;
	s_display = { true, width, height, fullscreen };
}

static void ApplyDisplaySettings() {
	if (!s_display.pending || !s_swapChain) return;
	s_display.pending = false;
	g_options.width = s_display.width;
	g_options.height = s_display.height;
	g_options.fullscreen = s_display.fullscreen;
	HostResizeWindow();
	UpdateBackBufferSize();
	ForgetTargets(s_backSurface->Data);
	ForgetTargets(s_frontSurface->Data);
	// the depth buffers are kept by size and the pictures of the scene (the boost's, character select's) are sized by
	// the window: let them all go, to be made again at the new size; kept, each resolution tried added its own, and
	// going through the list in the pause screen's settings ran the graphics card out of memory ("map failed")
	for (auto & depth : s_depthTargets) {
		if (depth.second->depth) depth.second->depth->Release();
		if (depth.second->texture) depth.second->texture->Release();
		delete depth.second;
	}
	s_depthTargets.clear();
	std::vector<DWORD> scenes;
	for (auto & target : s_colourTargets) if (s_sceneTargets.count(target.first)) scenes.push_back(target.first);
	for (DWORD data : scenes) ForgetTargets(data);
	ResizeSwapBuffers();
	HostSaveDisplayOptions();
	HostLog("display %dx%d%s", g_options.width, g_options.height, g_options.fullscreen ? ", fullscreen" : "");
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
		// the order of the Xbox's states, not of the byte table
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
	// 2 flips without showing: the finish (4) that follows presents
	if (flags != 2) Present();
}

void __stdcall D3DDevice_SetVerticalBlankCallback(void(__cdecl * callback)(XVBlankData *)) { s_vblankCallback = callback; }

void __stdcall D3DDevice_BlockUntilVerticalBlank() { if (!s_fast) WaitUntil((floor(Seconds() * REFRESH) + 1) / REFRESH); }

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

void __stdcall D3DDevice_GetDepthStencilSurface(XHostResource ** out) {
	D3DResource_AddRef(s_depthSurface);
	*out = s_depthSurface;
}

// The device holds a reference to its targets, as the Xbox's does: the game releases a surface of a texture right
// after making it the target, and only this keeps it alive.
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
	Bound b = CurrentTargets();
	if (flags & 0xF0) {
		std::array<float, 4> rgba = { ((colour >> 16) & 255) / 255.0f, ((colour >> 8) & 255) / 255.0f, (colour & 255) / 255.0f,
		                              (colour >> 24) / 255.0f };
		bool whole = !count && s_viewport.X == 0 && s_viewport.Y == 0 && s_viewport.Width >= b.colour->width &&
		             s_viewport.Height >= b.colour->height;
		ComPtr<ID3D11RenderTargetView> target = b.colour->colour;
		if (whole || !s_context1) {
			Record([target, rgba] { s_context->ClearRenderTargetView(target.Get(), rgba.data()); });
		} else {
			float sx = (float)b.colour->hostWidth / b.colour->width, sy = (float)b.colour->hostHeight / b.colour->height;
			std::vector<D3D11_RECT> list;
			XRect view = { (LONG)s_viewport.X, (LONG)s_viewport.Y, (LONG)(s_viewport.X + s_viewport.Width),
			               (LONG)(s_viewport.Y + s_viewport.Height) };
			for (DWORD i = 0; i < (count ? count : 1); i++) {
				XRect r = count ? rects[i] : view;
				list.push_back({ (LONG)(r.x1 * sx), (LONG)(r.y1 * sy), (LONG)(r.x2 * sx), (LONG)(r.y2 * sy) });
			}
			Record([target, rgba, list] { s_context1->ClearView(target.Get(), rgba.data(), list.data(), (UINT)list.size()); });
		}
	}
	UINT depthFlags = (flags & 1 ? D3D11_CLEAR_DEPTH : 0) | (flags & 2 ? D3D11_CLEAR_STENCIL : 0);
	if (depthFlags && b.depth) {
		ComPtr<ID3D11DepthStencilView> depth = b.depth;
		Record([depth, depthFlags, z, stencil] { s_context->ClearDepthStencilView(depth.Get(), depthFlags, z, (UINT8)stencil); });
	}
}

void __stdcall D3DDevice_CopyRects(XPixelContainer * source, const RECT * rects, UINT count, XPixelContainer * destination,
                                   const POINT * points) {
	auto from = s_colourTargets.find(source->Data);
	if (from != s_colourTargets.end()) {
		Target * s = from->second;
		Target * d = ColourTarget(destination);
		s = from->second = s_colourTargets[source->Data];
		if (s != d && s->hostWidth == d->hostWidth && s->hostHeight == d->hostHeight) {
			ComPtr<ID3D11Texture2D> to = d->texture, from = s->texture;
			Record([to, from] { s_context->CopyResource(to.Get(), from.Get()); });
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

// ---- state --------------------------------------------------------------------------------------------------------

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
	s_transforms[state] = *matrix;
	// the game culls against the 4:3 view it asked for: widen its two side planes to what the window shows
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

void __stdcall D3DDevice_GetTexture2(DWORD stage, XPixelContainer ** out) {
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

void __stdcall D3DDevice_SetLight(DWORD index, const XLight * light) {
	if (index < 32) s_lights[index] = *light;
}

void __stdcall D3DDevice_LightEnable(DWORD index, BOOL enable) {
	if (index < 32) s_lightOn[index] = enable != 0;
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

// ---- pixel shaders ------------------------------------------------------------------------------------------------

struct PixelShaderObject {
	DWORD definition[60];     // D3DPIXELSHADERDEF
};

extern "C" {

HRESULT __stdcall D3DDevice_CreatePixelShader(const DWORD * definition, DWORD * handle) {
	PixelShaderObject * shader = new PixelShaderObject;
	memcpy(shader->definition, definition, sizeof shader->definition);
	*handle = (DWORD)shader;
	return S_OK;
}

void __stdcall D3DDevice_DeletePixelShader(DWORD handle) {
	PixelShaderObject * shader = (PixelShaderObject *)handle;
	if (shader && s_pixelShader == shader->definition) s_pixelShader = nullptr;
	delete shader;
}

void __stdcall D3DDevice_SetPixelShader(DWORD handle) {
	PixelShaderObject * shader = (PixelShaderObject *)handle;
	s_pixelShader = shader ? shader->definition : nullptr;
	if (shader) {
		// the definition's leading words are the render states of the same order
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

// ---- vertex shaders -----------------------------------------------------------------------------------------------

struct Slot {
	BYTE stream, type;
	WORD offset;
};

struct VertexLayout {
	Slot slot[16] = {};
	uint16_t attributes = 0;
};

struct VertexShaderObject {
	VertexLayout layout;
	std::vector<DWORD> program;
	std::vector<std::pair<DWORD, std::vector<float>>> constants;
	uint64_t id = 0;
};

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
	return (s_vertexHandle & 1) ? (VertexShaderObject *)(s_vertexHandle - 1) : nullptr;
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
	VertexShaderObject * shader = new (_aligned_malloc(sizeof(VertexShaderObject), 16)) VertexShaderObject;
	if (declaration) ParseDeclaration(declaration, *shader);
	if (function) {
		UINT length = function[0] >> 16;
		shader->program.assign(function + 1, function + 1 + 4 * length);
		uint64_t hash = 0xCBF29CE484222325ull;
		for (DWORD word : shader->program) hash = (hash ^ word) * 0x100000001B3ull;
		shader->id = hash;
	}
	*handle = (DWORD)shader | 1;
	return S_OK;
}

void __stdcall D3DDevice_DeleteVertexShader(DWORD handle) {
	VertexShaderObject * shader = (VertexShaderObject *)(handle - 1);
	if (s_vertexHandle == handle) s_vertexHandle = 2;
	shader->~VertexShaderObject();
	_aligned_free(shader);
}

void __stdcall D3DDevice_SetVertexShader(DWORD handle) {
	s_vertexHandle = handle;
	if (VertexShaderObject * shader = CurrentProgramObject())
		for (auto & [address, values] : shader->constants)
			if (address + values.size() / 4 <= 192) memcpy(s_constants[address], values.data(), values.size() * 4);
	// as the Xbox's SetVertexShader does for the fixed pipeline: the colours the vertices do not carry are white
	// diffuse and black specular, front and back, whatever SetVertexData left in those registers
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

// ---- shaders on the host ------------------------------------------------------------------------------------------

struct VertexVariant {
	ID3D11VertexShader * shader = nullptr;
	ID3D11InputLayout * layout = nullptr;
};

static const UINT COMPILE_FLAGS = D3DCOMPILE_OPTIMIZATION_LEVEL1;

// Compiled shaders are kept in shaders\ beside the executable, one file for each source, so each compiles once.
static std::wstring CachePath(const std::string & source, const char * profile) {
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
	hash = (hash ^ COMPILE_FLAGS) * 1099511628211ull;
	for (char c : source) hash = (hash ^ (uint8_t)c) * 1099511628211ull;
	wchar_t name[32];
	swprintf(name, 32, L"%016llx.bin", hash);
	return folder + name;
}

static ID3DBlob * Compile(const std::string & source, const char * profile) {
	ID3DBlob * code = nullptr, * errors = nullptr;
	std::wstring cached = CachePath(source, profile);
	if (SUCCEEDED(D3DReadFileToBlob(cached.c_str(), &code))) return code;
	HRESULT hr = D3DCompile(source.data(), source.size(), nullptr, nullptr, nullptr, "main", profile, COMPILE_FLAGS, 0,
	                        &code, &errors);
	if (FAILED(hr)) {
		HostLog("shader failed:\n%.1500s", errors ? (const char *)errors->GetBufferPointer() : "");
		static volatile LONG dumps;
		char name[32];
		snprintf(name, sizeof name, "shader%ld.hlsl", InterlockedIncrement(&dumps) - 1);
		if (FILE * file = fopen(name, "w")) {
			fputs(source.c_str(), file);
			fclose(file);
		}
		code = nullptr;
	} else {
		D3DWriteBlobToFile(code, cached.c_str(), TRUE);
	}
	if (errors) errors->Release();
	return code;
}

// Whether a shader is compiled already in shaders\ (a read of it is quick enough for the frame it is first drawn in).
static bool Cached(const std::string & source, const char * profile) {
	return GetFileAttributesW(CachePath(source, profile).c_str()) != INVALID_FILE_ATTRIBUTES;
}

// Shaders compile on worker threads, so a new one never holds up a frame: until it is ready its draws are skipped. One
// compiled before (in shaders\) is loaded at once instead, and its first draw is not lost: the boost's first frame
// lays the scene over the screen with a shader of its own, and skipping that draw left the frame black.
// The device is free threaded; the maps are shared under s_shaderLock.
static SRWLOCK s_shaderLock = SRWLOCK_INIT;
static std::unordered_map<std::string, VertexVariant> s_vertexShaders;
static std::unordered_map<std::string, ID3D11PixelShader *> s_pixelShaders;
static std::vector<std::function<void()>> s_compileJobs;
static CONDITION_VARIABLE s_compileReady = CONDITION_VARIABLE_INIT;

static unsigned __stdcall CompileThread(void *) {
	for (;;) {
		AcquireSRWLockExclusive(&s_shaderLock);
		while (s_compileJobs.empty()) SleepConditionVariableSRW(&s_compileReady, &s_shaderLock, INFINITE, 0);
		std::function<void()> job = std::move(s_compileJobs.back());
		s_compileJobs.pop_back();
		ReleaseSRWLockExclusive(&s_shaderLock);
		job();
	}
}

// Called with s_shaderLock held.
static void QueueCompile(std::function<void()> job) {
	static bool started = [] {
		SYSTEM_INFO info;
		GetSystemInfo(&info);
		int threads = std::clamp((int)info.dwNumberOfProcessors - 2, 1, 8);
		for (int i = 0; i < threads; i++) {
			HANDLE thread = (HANDLE)_beginthreadex(nullptr, 0, CompileThread, nullptr, 0, nullptr);
			SetThreadPriority(thread, THREAD_PRIORITY_BELOW_NORMAL);
			CloseHandle(thread);
		}
		return true;
	}();
	s_compileJobs.push_back(std::move(job));
	g_spentCount[SPENT_COMPILE]++;
	WakeConditionVariable(&s_compileReady);
}

static VertexVariant VertexShaderFor(const std::string & key, uint16_t attributes, const VertexShaderObject * program,
                                     const uint32_t * fixed) {
	AcquireSRWLockExclusive(&s_shaderLock);
	auto it = s_vertexShaders.find(key);
	if (it != s_vertexShaders.end()) {
		VertexVariant v = it->second;
		ReleaseSRWLockExclusive(&s_shaderLock);
		return v;
	}
	s_vertexShaders[key];
	std::string source = program ? ProgramVertexSource(program->program.data(), (UINT)program->program.size() / 4, attributes)
	                             : FixedVertexSource(fixed, attributes);
	auto job = [key, source, attributes] {
		ID3DBlob * code = Compile(source, "vs_5_0");
		if (!code) return;
		VertexVariant v;
		s_device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &v.shader);
		D3D11_INPUT_ELEMENT_DESC elements[16];
		UINT count = 0;
		for (int i = 0; i < 16; i++)
			if (attributes & (1 << i)) {
				elements[count] = { "ATTR", (UINT)i, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, count * 16, D3D11_INPUT_PER_VERTEX_DATA, 0 };
				count++;
			}
		if (count) s_device->CreateInputLayout(elements, count, code->GetBufferPointer(), code->GetBufferSize(), &v.layout);
		code->Release();
		AcquireSRWLockExclusive(&s_shaderLock);
		s_vertexShaders[key] = v;
		ReleaseSRWLockExclusive(&s_shaderLock);
	};
	if (!Cached(source, "vs_5_0")) {
		QueueCompile(std::move(job));
		ReleaseSRWLockExclusive(&s_shaderLock);
		return {};
	}
	ReleaseSRWLockExclusive(&s_shaderLock);
	job();
	AcquireSRWLockShared(&s_shaderLock);
	VertexVariant v = s_vertexShaders[key];
	ReleaseSRWLockShared(&s_shaderLock);
	return v;
}

static ID3D11PixelShader * PixelShaderFor(const uint32_t * key) {
	static std::string name;
	name.assign((const char *)key, PIXEL_KEY_SIZE * 4);
	AcquireSRWLockExclusive(&s_shaderLock);
	auto it = s_pixelShaders.find(name);
	if (it != s_pixelShaders.end()) {
		ID3D11PixelShader * shader = it->second;
		ReleaseSRWLockExclusive(&s_shaderLock);
		return shader;
	}
	s_pixelShaders[name] = nullptr;
	std::string source = PixelSource(key, PIXEL_KEY_SIZE);
	auto job = [name = name, source] {
		ID3DBlob * code = Compile(source, "ps_5_0");
		if (!code) return;
		ID3D11PixelShader * shader = nullptr;
		s_device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader);
		code->Release();
		AcquireSRWLockExclusive(&s_shaderLock);
		s_pixelShaders[name] = shader;
		ReleaseSRWLockExclusive(&s_shaderLock);
	};
	if (!Cached(source, "ps_5_0")) {
		QueueCompile(std::move(job));
		ReleaseSRWLockExclusive(&s_shaderLock);
		return nullptr;
	}
	ReleaseSRWLockExclusive(&s_shaderLock);
	job();
	AcquireSRWLockShared(&s_shaderLock);
	ID3D11PixelShader * shader = s_pixelShaders[name];
	ReleaseSRWLockShared(&s_shaderLock);
	return shader;
}

// ---- buffers ------------------------------------------------------------------------------------------------------

struct Ring {
	ID3D11Buffer * buffer = nullptr;
	UINT size, position = 0;
	UINT bind;
	// Room for bytes at an offset that is a multiple of alignment; Done() unmaps.
	void * Take(UINT bytes, UINT alignment, UINT & offset) {
		if (!buffer || bytes > size) {
			if (buffer) buffer->Release();
			while (bytes > size) size *= 2;
			D3D11_BUFFER_DESC desc = { size, D3D11_USAGE_DYNAMIC, bind, D3D11_CPU_ACCESS_WRITE, 0, 0 };
			Check(s_device->CreateBuffer(&desc, nullptr, &buffer), "dynamic buffer");
			position = size;
		}
		UINT start = (position + alignment - 1) / alignment * alignment;
		D3D11_MAP map = D3D11_MAP_WRITE_NO_OVERWRITE;
		if (start + bytes > size) {
			start = 0;
			map = D3D11_MAP_WRITE_DISCARD;
		}
		D3D11_MAPPED_SUBRESOURCE mapped;
		// a failed map (out of memory) loses the one draw, not the game
		HRESULT hr = s_context->Map(buffer, 0, map, 0, &mapped);
		if (FAILED(hr)) {
			static int logged;
			if (logged++ < 5) HostLog("map failed: %08lx", (unsigned long)hr);
			return nullptr;
		}
		position = start + bytes;
		offset = start;
		return (BYTE *)mapped.pData + start;
	}
	void Done() { s_context->Unmap(buffer, 0); }
};

static Ring s_vertexRing = { nullptr, 32 << 20, 0, D3D11_BIND_VERTEX_BUFFER };
static Ring s_indexRing = { nullptr, 8 << 20, 0, D3D11_BIND_INDEX_BUFFER };

static ID3D11Buffer * ConstantBuffer(ID3D11Buffer *& buffer, const void * data, UINT bytes) {
	if (!buffer) {
		D3D11_BUFFER_DESC desc = { (bytes + 15) & ~15u, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
		Check(s_device->CreateBuffer(&desc, nullptr, &buffer), "constant buffer");
	}
	D3D11_MAPPED_SUBRESOURCE mapped;
	s_context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	memcpy(mapped.pData, data, bytes);
	s_context->Unmap(buffer, 0);
	return buffer;
}

struct VertexConstants {
	float c[192][4];
	float screen[4];
	float screenView[4];
	float depthRange[4];
	float defaults[16][4];
	XMatrix worldViewProjection, worldView, view, texture[4];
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
};

// The state of one draw.
struct DrawRecord {
	ComPtr<ID3D11RenderTargetView> colour;
	ComPtr<ID3D11DepthStencilView> depth;
	ComPtr<ID3D11ShaderResourceView> views[4];
	ComPtr<ID3D11Texture2D> copyTo, copyFrom;   // a target sampled while drawn to is sampled from a copy made first
	D3D11_VIEWPORT viewport;
	D3D11_RECT scissor;
	ID3D11VertexShader * vertexShader;          // shaders and states are kept for good once made
	ID3D11InputLayout * layout;
	ID3D11PixelShader * pixelShader;
	ID3D11SamplerState * samplers[4];
	ID3D11BlendState * blend;
	float blendFactor[4];
	ID3D11DepthStencilState * depthState;
	UINT stencilRef;
	ID3D11RasterizerState * raster;
	VertexConstants vc;
	PixelConstants pc;
	bool transformed, positions;                // 2D vertices; attribute 0, the position, is the first of each vertex
	bool programmed;
	bool used[192];                             // the constants its program reads
	UINT stride, vertexCount;                   // bytes a vertex
	D3D11_PRIMITIVE_TOPOLOGY topology;
};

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

// ---- pipeline state -----------------------------------------------------------------------------------------------

static D3D11_BLEND BlendFactor(DWORD v, bool alpha) {
	switch (v) {
	case 0: return D3D11_BLEND_ZERO;
	case 1: return D3D11_BLEND_ONE;
	case 0x300: return alpha ? D3D11_BLEND_SRC_ALPHA : D3D11_BLEND_SRC_COLOR;
	case 0x301: return alpha ? D3D11_BLEND_INV_SRC_ALPHA : D3D11_BLEND_INV_SRC_COLOR;
	case 0x302: return D3D11_BLEND_SRC_ALPHA;
	case 0x303: return D3D11_BLEND_INV_SRC_ALPHA;
	case 0x304: return D3D11_BLEND_DEST_ALPHA;
	case 0x305: return D3D11_BLEND_INV_DEST_ALPHA;
	case 0x306: return alpha ? D3D11_BLEND_DEST_ALPHA : D3D11_BLEND_DEST_COLOR;
	case 0x307: return alpha ? D3D11_BLEND_INV_DEST_ALPHA : D3D11_BLEND_INV_DEST_COLOR;
	case 0x308: return D3D11_BLEND_SRC_ALPHA_SAT;
	case 0x8001: case 0x8003: return D3D11_BLEND_BLEND_FACTOR;
	case 0x8002: case 0x8004: return D3D11_BLEND_INV_BLEND_FACTOR;
	default: return D3D11_BLEND_ONE;
	}
}

static D3D11_BLEND_OP BlendOp(DWORD v) {
	switch (v) {
	case 0x800A: return D3D11_BLEND_OP_SUBTRACT;
	case 0x800B: case 0xF005: return D3D11_BLEND_OP_REV_SUBTRACT;
	case 0x8007: return D3D11_BLEND_OP_MIN;
	case 0x8008: return D3D11_BLEND_OP_MAX;
	default: return D3D11_BLEND_OP_ADD;
	}
}

static D3D11_COMPARISON_FUNC Compare(DWORD v) { return (D3D11_COMPARISON_FUNC)((v & 7) + 1); }

static D3D11_STENCIL_OP StencilOp(DWORD v) {
	switch (v) {
	case 0: return D3D11_STENCIL_OP_ZERO;
	case 0x1E01: return D3D11_STENCIL_OP_REPLACE;
	case 0x1E02: return D3D11_STENCIL_OP_INCR_SAT;
	case 0x1E03: return D3D11_STENCIL_OP_DECR_SAT;
	case 0x150A: return D3D11_STENCIL_OP_INVERT;
	case 0x8507: return D3D11_STENCIL_OP_INCR;
	case 0x8508: return D3D11_STENCIL_OP_DECR;
	default: return D3D11_STENCIL_OP_KEEP;
	}
}

template <class T> static std::string Bytes(const T & value) { return std::string((const char *)&value, sizeof value); }

// The slot of a state object made from a description, in a cache keyed by its bytes. The key is built in a buffer kept
// for it, so a lookup of one already made allocates nothing; this runs for every draw.
template <class T, class S> static S *& StateSlot(std::unordered_map<std::string, S *> & states, const T & desc) {
	static std::string key;
	key.assign((const char *)&desc, sizeof desc);
	auto it = states.find(key);
	return it != states.end() ? it->second : states[key];
}

static void FixedState(bool hasDepth, DrawRecord & r) {
	const DWORD * rs = D3D__RenderState;
	{
		D3D11_BLEND_DESC desc = {};
		auto & t = desc.RenderTarget[0];
		t.BlendEnable = rs[RS_ALPHABLENDENABLE] != 0;
		t.SrcBlend = BlendFactor(rs[RS_SRCBLEND], false);
		t.DestBlend = BlendFactor(rs[RS_DESTBLEND], false);
		t.SrcBlendAlpha = BlendFactor(rs[RS_SRCBLEND], true);
		t.DestBlendAlpha = BlendFactor(rs[RS_DESTBLEND], true);
		t.BlendOp = t.BlendOpAlpha = BlendOp(rs[RS_BLENDOP]);
		DWORD mask = rs[RS_COLORWRITEENABLE];
		t.RenderTargetWriteMask = (mask & (1 << 16) ? 1 : 0) | (mask & (1 << 8) ? 2 : 0) | (mask & 1 ? 4 : 0) | (mask & (1 << 24) ? 8 : 0);
		static std::unordered_map<std::string, ID3D11BlendState *> states;
		ID3D11BlendState *& state = StateSlot(states, desc);
		if (!state) s_device->CreateBlendState(&desc, &state);
		r.blend = state;
		Unpack(rs[RS_BLENDCOLOR], r.blendFactor);
	}
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		memset(&desc, 0, sizeof desc);
		desc.DepthEnable = hasDepth && rs[RS_ZENABLE] != 0;
		desc.DepthWriteMask = rs[RS_ZWRITEENABLE] ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
		// an additive draw (blended onto the screen with ONE) adds light and hides nothing, so it leaves the depth as it
		// is: Skyscraper District's searchlight beams are drawn so with z write on, before the chain-link floor and the
		// buildings behind them, which then failed the depth test and were missing wherever a beam was in front
		if (!g_options.authentic && rs[RS_ALPHABLENDENABLE] && rs[RS_DESTBLEND] == 1 /* D3DBLEND_ONE */)
			desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		desc.DepthFunc = Compare(rs[RS_ZFUNC]);
		desc.StencilEnable = hasDepth && rs[RS_STENCILENABLE] != 0;
		desc.StencilReadMask = (UINT8)rs[RS_STENCILMASK];
		desc.StencilWriteMask = (UINT8)rs[RS_STENCILWRITEMASK];
		desc.FrontFace.StencilFailOp = StencilOp(rs[RS_STENCILFAIL]);
		desc.FrontFace.StencilDepthFailOp = StencilOp(rs[RS_STENCILZFAIL]);
		desc.FrontFace.StencilPassOp = StencilOp(rs[RS_STENCILPASS]);
		desc.FrontFace.StencilFunc = Compare(rs[RS_STENCILFUNC]);
		desc.BackFace = desc.FrontFace;
		static std::unordered_map<std::string, ID3D11DepthStencilState *> states;
		ID3D11DepthStencilState *& state = StateSlot(states, desc);
		if (!state) s_device->CreateDepthStencilState(&desc, &state);
		r.depthState = state;
		r.stencilRef = rs[RS_STENCILREF] & 255;
	}
	{
		D3D11_RASTERIZER_DESC desc = {};
		desc.FillMode = rs[RS_FILLMODE] == 0x1B01 ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;
		desc.CullMode = rs[RS_CULLMODE] == 0x900 ? D3D11_CULL_FRONT : rs[RS_CULLMODE] == 0x901 ? D3D11_CULL_BACK : D3D11_CULL_NONE;
		desc.DepthClipEnable = TRUE;
		desc.ScissorEnable = TRUE;
		desc.DepthBias = -(INT)rs[RS_ZBIAS] * 16;
		static std::unordered_map<std::string, ID3D11RasterizerState *> states;
		ID3D11RasterizerState *& state = StateSlot(states, desc);
		if (!state) s_device->CreateRasterizerState(&desc, &state);
		r.raster = state;
	}
}

// hd: an HD replacement (textures.cpp), larger than the game's texture: filtered, and minified through its mipmaps,
// as the original would be drawn at its own size, whatever the game's filter
static ID3D11SamplerState * Sampler(int stage, bool smooth, bool hd) {
	const DWORD * t = D3D__TextureState[stage];
	auto address = [](DWORD v) {
		switch (v) {
		case 2: return D3D11_TEXTURE_ADDRESS_MIRROR;
		case 3: case 5: return D3D11_TEXTURE_ADDRESS_CLAMP;
		case 4: return D3D11_TEXTURE_ADDRESS_BORDER;
		default: return D3D11_TEXTURE_ADDRESS_WRAP;
		}
	};
	D3D11_SAMPLER_DESC desc = {};
	bool minLinear = smooth || t[TSS_MINFILTER] >= 2, magLinear = smooth || t[TSS_MAGFILTER] >= 2, mipLinear = t[TSS_MIPFILTER] >= 2;
	desc.Filter = D3D11_ENCODE_BASIC_FILTER(minLinear ? 1 : 0, magLinear ? 1 : 0, mipLinear ? 1 : 0, 0);
	if (t[TSS_MINFILTER] == 3) desc.Filter = D3D11_FILTER_ANISOTROPIC;
	// the launcher's Anisotropic filtering: what the game smooths is filtered anisotropically (the game itself only
	// ever asks for bilinear; the Xbox could do 4x)
	if (minLinear && g_options.anisotropy > 1) desc.Filter = D3D11_FILTER_ANISOTROPIC;
	desc.AddressU = address(t[TSS_ADDRESSU]);
	desc.AddressV = address(t[TSS_ADDRESSV]);
	desc.AddressW = address(t[TSS_ADDRESSW]);
	desc.MipLODBias = std::clamp(AsFloat(t[TSS_MIPMAPLODBIAS]), -8.0f, 8.0f);
	if (!(desc.MipLODBias == desc.MipLODBias)) desc.MipLODBias = 0;
	desc.MaxAnisotropy = std::clamp<UINT>(std::max<UINT>(t[TSS_MAXANISOTROPY], g_options.anisotropy), 1, 16);
	desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	Unpack(t[TSS_BORDERCOLOR], desc.BorderColor);
	desc.MaxLOD = t[TSS_MIPFILTER] == 0 ? 0 : D3D11_FLOAT32_MAX;
	if (hd) {
		if (desc.Filter != D3D11_FILTER_ANISOTROPIC) desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		desc.MaxLOD = D3D11_FLOAT32_MAX;
	}
	static std::unordered_map<std::string, ID3D11SamplerState *> states;
	ID3D11SamplerState *& state = StateSlot(states, desc);
	if (!state) s_device->CreateSamplerState(&desc, &state);
	return state;
}

// ---- drawing ------------------------------------------------------------------------------------------------------

// Where widescreen puts a draw of the 4:3 picture: in the middle, stretched across the window, or at one of its sides.
// PLACE_EXTEND, a picture across the whole width outside play: in the middle, its outer columns drawn out over the bars
// at the sides (PLACE_BAR_LEFT and _RIGHT), so a menu's backdrop reaches the edges while what is drawn on it lines up.
enum Place { PLACE_MIDDLE, PLACE_STRETCH, PLACE_LEFT, PLACE_RIGHT, PLACE_EXTEND, PLACE_BAR_LEFT, PLACE_BAR_RIGHT };
// In play, only the HUD keeps to a side (see PlaceOf).
static const float BAR_COLUMN = 8.0f;   // the column of a picture extended over the bars, in pixels from its edge
static float s_placeLow, s_placeHigh, s_placeTop, s_placeBottom;   // the extent of the last draw placed, for a dump
static float s_placeW;   // the w of the last draw placed, for a dump   // the last draw placed is 2D: in the middle, it is cut at the 4:3 picture's edges

static const char * PlaceName(int place) {
	static const char * names[] = { "middle", "stretch", "left", "right", "extend", "bar-left", "bar-right" };
	return place >= 0 && place < (int)(sizeof names / sizeof *names) ? names[place] : "?";
}

static std::vector<float> s_fetched;      // the vertices of the draw, one float4 an attribute
static std::vector<uint32_t> s_expanded;   // its indices, as lists

// A line of a dump: to the open report (F12) or to the log (JSRF_DUMP).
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

// Fills in everything but the vertices. attributes: what the vertices supply; place: where widescreen puts the draw.
// JSRF_DUMP=n: the state of every draw of that frame in the log, and each shader once as dumpNNN.hlsl. F12: the same in
// the report of the next frame (see ReportFrameEnd), without the shaders.
extern "C" int HostCurrentDrawAction(void ** vtable);   // src/JSRF/Event/HostGlue.cpp

static void DumpDraw(const VertexShaderObject * program, const uint32_t * fixed, uint16_t attributes,
                     const uint32_t * pixelKey, const VertexConstants & vc, Place place) {
	static long frame = [] { const char * v = getenv("JSRF_DUMP"); return v ? atol(v) : -1; }();
	bool report = s_report && (long)s_swapCount == s_reportFrame;
	if ((long)s_swapCount != frame && !report) return;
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
	out("draw %s vs%d ps%d place %s x %.0f-%.0f y %.0f-%.0f attr %04x fixed %08x %08x tex %d%d%d%d light %d amb %08x tf %08x",
	        program ? "prog" : "fixed", vs, ps, PlaceName(place), s_placeLow, s_placeHigh, s_placeTop, s_placeBottom, attributes, fixed[0], fixed[3], pixelKey[4] & 0xFF, pixelKey[5] & 0xFF, pixelKey[6] & 0xFF,
	        pixelKey[7] & 0xFF, rs[RS_LIGHTING], rs[RS_AMBIENT], rs[RS_TEXTUREFACTOR]);
	XTextureInfo target = XDecodeTexture(s_renderTarget);
	out("  target %p %ux%u viewport %u %u %u %u z %g-%g", s_renderTarget ? s_renderTarget->Data : 0, target.width,
	        target.height, s_viewport.X, s_viewport.Y, s_viewport.Width, s_viewport.Height, s_viewport.MinZ, s_viewport.MaxZ);
	{
		// the state that decides how it lands: blending, the tests, the texture stages and what each samples, and the
		// first vertex as the game gave it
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
				snprintf(what, sizeof what, "texture %ux%u format %x%s", info.width, info.height, info.format, info.linear ? " linear" : "");
			out("  stage %d %s | colour %u %x %x alpha %u %x %x | address %u %u | coordinates %x transform %x | bump %g %g %g %g",
			        i, what, ts[TSS_COLOROP], ts[TSS_COLORARG1], ts[TSS_COLORARG2], ts[TSS_ALPHAOP], ts[TSS_ALPHAARG1],
			        ts[TSS_ALPHAARG2], ts[TSS_ADDRESSU], ts[TSS_ADDRESSV], ts[TSS_TEXCOORDINDEX], ts[TSS_TEXTURETRANSFORMFLAGS],
			        AsFloat(ts[TSS_BUMPENVMAT00]), AsFloat(ts[TSS_BUMPENVMAT01]), AsFloat(ts[TSS_BUMPENVMAT10]), AsFloat(ts[TSS_BUMPENVMAT11]));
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
		for (int i = 0; i < 192; i++)
			if (vc.c[i][0] || vc.c[i][1] || vc.c[i][2] || vc.c[i][3])
				out("  c%d %g %g %g %g", i - 96, vc.c[i][0], vc.c[i][1], vc.c[i][2], vc.c[i][3]);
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

static bool Prepare(uint16_t attributes, Place place, DrawRecord & r) {
	const DWORD * rs = D3D__RenderState;
	Bound b = CurrentTargets();

	// textures first: a target that is both drawn to and sampled is sampled from a copy
	ID3D11ShaderResourceView * views[4] = {};
	int dimensions[4] = {};
	float scales[4][2] = { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } };
	bool smooth[4] = {}, hd[4] = {};
	float blur[4][2] = {};   // the blur's step on the texture, 0 for none (textureScale.zw in the pixel shader)
	for (int i = 0; i < 4; i++) {
		XPixelContainer * t = s_textures[i];
		if (!t) continue;
		auto it = s_colourTargets.find(t->Data);
		if (it != s_colourTargets.end()) {
			Target * target = it->second;
			XTextureInfo info = XDecodeTexture(t);
			if (target->width == info.width && target->height == info.height) {
				if (target == b.colour) {
					if (!target->copy) {
						D3D11_TEXTURE2D_DESC desc;
						target->texture->GetDesc(&desc);
						desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
						s_device->CreateTexture2D(&desc, nullptr, &target->copy);
						s_device->CreateShaderResourceView(target->copy, nullptr, &target->copyView);
					}
					r.copyTo = target->copy;
					r.copyFrom = target->texture;
					views[i] = target->copyView;
				} else {
					views[i] = target->view;
				}
				dimensions[i] = 2;
				// a target of a format without alpha (the boost's pictures of the scene are R5G6B5) reads alpha 1, as on
				// the Xbox; the host's target keeps the alpha its draws wrote, and the boost's picture, blended by its
				// texture's alpha with white, washed the screen out white
				switch (info.format) {
				case 0x03: case 0x05: case 0x07: case 0x11: case 0x1C: case 0x1E: dimensions[i] |= PIXEL_OPAQUE; break;
				}
				if (info.linear) {
					scales[i][0] = 1.0f / info.width;
					scales[i][1] = 1.0f / info.height;
				}
				// a picture of the scene is filtered, and one much smaller than the screen (the boost's 128x128 ghost of
				// the frame before, stretched over the screen) is blurred too, where point sampling drew it in blocks
				if (s_sceneTargets.count(t->Data) && !g_options.authentic) {
					smooth[i] = true;
					if (info.width * 2 <= s_guestWidth) {
						blur[i][0] = 1.0f / target->hostWidth;
						blur[i][1] = 1.0f / target->hostHeight;
					}
				}
				continue;
			}
		}
		HostTexture texture;
		if (HostGetTexture(t, texture)) {
			views[i] = texture.view;
			dimensions[i] = texture.dimension;
			scales[i][0] = texture.scaleU;
			scales[i][1] = texture.scaleV;
			hd[i] = texture.hd && !g_options.authentic;
		}
	}
	r.colour = b.colour->colour;
	r.depth = b.depth;
	for (int i = 0; i < 4; i++) r.views[i] = views[i];
	r.viewport = { 0, 0, (float)b.colour->hostWidth, (float)b.colour->hostHeight, 0, 1 };
	float wide = (b.colour->wide && place != PLACE_STRETCH) ? s_wideScale : 1.0f;
	// a picture of the scene drawn in a corner of its texture (character select's second view: 256x256 of a 512x512,
	// laid in a panel as a 4:3 picture is) is not widened: narrowed about the texture's middle, the scene moved right
	// inside its corner and left a black wedge down the panel's left side
	if (b.colour != ColourTarget(s_backSurface) && s_sceneTargets.count(s_renderTarget->Data) &&
	    (s_viewport.X != 0 || s_viewport.Y != 0 || s_viewport.Width < b.colour->width || s_viewport.Height < b.colour->height))
		wide = 1.0f;
	// x of clip space moved after the scale: the left or right edge of the 4:3 picture onto that of the window
	float shift = wide < 1.0f && place == PLACE_LEFT ? wide - 1 : wide < 1.0f && place == PLACE_RIGHT ? 1 - wide : 0;
	// a bar: one column of pixels of the picture, a few in from its edge on that side (the outermost are often a darker
	// border), stretched across the bar
	bool bar = wide < 1.0f && (place == PLACE_BAR_LEFT || place == PLACE_BAR_RIGHT);
	if (bar) {
		const float in = 2.0f * BAR_COLUMN / b.colour->width;   // that column's distance from the edge, in clip x
		float across = (1 - wide) * b.colour->width * 0.5f;
		shift = place == PLACE_BAR_LEFT ? across * (1 - in) - 1 : 1 - across * (1 - in);
		wide = across;
	}
	{
		float sx = (float)b.colour->hostWidth / b.colour->width, sy = (float)b.colour->hostHeight / b.colour->height;
		D3D11_RECT scissor = { (LONG)(s_viewport.X * sx), (LONG)(s_viewport.Y * sy),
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
		r.scissor = scissor;
	}

	VertexShaderObject * object = CurrentProgramObject();
	bool programmed = object && !object->program.empty();
	bool transformed = !object && (s_vertexHandle & 0xE) == 4;

	static VertexConstants vc;
	vc.screen[0] = 2.0f / b.colour->width;
	vc.screen[1] = 2.0f / b.colour->height;
	vc.screen[2] = wide;
	vc.screen[3] = shift;
	vc.screenView[0] = (float)s_viewport.X;
	vc.screenView[1] = (float)s_viewport.Y;
	vc.screenView[2] = (float)s_viewport.Width;
	vc.screenView[3] = (float)s_viewport.Height;
	vc.depthRange[0] = s_viewport.MinZ;
	vc.depthRange[1] = s_viewport.MaxZ;
	// screen coordinates name pixel centres: half a pixel of the target as drawn, not of the guest's 640x480, or the
	// whole picture moves down and right and leaves a gap at the top and left
	vc.depthRange[2] = 1.0f / b.colour->hostWidth;
	vc.depthRange[3] = 1.0f / b.colour->hostHeight;
	memcpy(vc.defaults, s_vertexData, sizeof vc.defaults);

	uint32_t fixed[4] = {};
	static std::string key;   // kept, so it is not allocated a draw
	if (programmed) {
		memcpy(vc.c, s_constants, sizeof vc.c);
		if (!(s_constantMode & 0x10)) {
			// the reserved constants the compiler's viewport code reads
			float scale[4] = { s_viewport.Width * 0.5f, s_viewport.Height * -0.5f, s_viewport.MaxZ - s_viewport.MinZ, 0 };
			float offset[4] = { s_viewport.X + s_viewport.Width * 0.5f, s_viewport.Y + s_viewport.Height * 0.5f, s_viewport.MinZ, 0 };
			memcpy(vc.c[58], scale, 16);
			memcpy(vc.c[59], offset, 16);
		}
		key.assign("p");
		key.append((const char *)&object->id, sizeof object->id);
		key.append((const char *)&attributes, sizeof attributes);
	} else {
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
			}
			XMatrix worldView = Multiply(s_transforms[TS_WORLD], s_transforms[TS_VIEW]);
			vc.worldView = worldView;
			vc.view = s_transforms[TS_VIEW];
			vc.worldViewProjection = Multiply(worldView, s_transforms[TS_PROJECTION]);
			for (int s = 0; s < 4; s++) vc.texture[s] = s_transforms[TS_TEXTURE0 + s];
		}
		key.assign("f");
		key.append((const char *)fixed, sizeof fixed);
		key.append((const char *)&attributes, sizeof attributes);
	}
	VertexVariant vertex = VertexShaderFor(key, attributes, programmed ? object : nullptr, fixed);
	if (!vertex.shader) return false;

	uint32_t pixelKey[PIXEL_KEY_SIZE];
	MakePixelKey(pixelKey, s_pixelShader != nullptr, dimensions);
	ID3D11PixelShader * pixel = PixelShaderFor(pixelKey);
	if (!pixel) return false;

	static PixelConstants pc;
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

	r.vc = vc;
	r.pc = pc;
	r.vertexShader = vertex.shader;
	r.layout = vertex.layout;
	r.pixelShader = pixel;
	for (int i = 0; i < 4; i++) r.samplers[i] = Sampler(i, smooth[i], hd[i]);
	FixedState(b.depth != nullptr, r);
	r.transformed = transformed;
	r.programmed = programmed;
	if (programmed) ProgramConstantsRead(object->program.data(), (UINT)object->program.size() / 4, r.used);
	DumpDraw(programmed ? object : nullptr, fixed, attributes, pixelKey, vc, place);
	return true;
}

// One attribute of count vertices to four floats each; out advances stride floats a vertex. A loop for each format, as
// this runs for every vertex of every draw.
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

// Turns what D3D11 has no topology for into lists: index(i) is the vertex the i-th of the draw names.
template <class F> static D3D11_PRIMITIVE_TOPOLOGY Expand(DWORD type, UINT count, std::vector<uint32_t> & out, F index) {
	// sized once and written through a pointer: this runs for every draw
	auto room = [&](size_t n) { out.resize(n); return out.data(); };
	switch (type) {
	case 1: case 2: case 4: case 5: case 6: {
		uint32_t * o = room(count);
		for (UINT i = 0; i < count; i++) o[i] = index(i);
		return type == 1 ? D3D11_PRIMITIVE_TOPOLOGY_POINTLIST : type == 2 ? D3D11_PRIMITIVE_TOPOLOGY_LINELIST
			: type == 4 ? D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP : type == 5 ? D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
			: D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
	}
	case 3: {
		uint32_t * o = room(count ? count + 1 : 0);
		for (UINT i = 0; i < count; i++) o[i] = index(i);
		if (count) o[count] = index(0);
		return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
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
	return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
}


// Where widescreen puts a 2D draw. Only the HUD of play moves to the window's edges, known by the game's action that
// draws it (HostHudSide), each part to the edge on its side of the 4:3 picture. A single quad of one colour across the width (a fade, an event scene's bars) or the
// boost's picture of the scene over the whole screen (a flat 3D quad unprojected to the viewport's corners) is
// stretched to the window's. Everything else, menus, message boxes, text, stays 4:3 in the middle,
// as it is drawn: what the game draws beyond the 4:3 picture's edges shows in the bars.
extern "C" int HostHudSide(void);   // src/JSRF/Event/HostGlue.cpp

// How far text at x on the 640x480 picture moves, handed to the text renderer by a part of the HUD (the renderer draws
// it later, in the middle, with all the text): as far as the part's own pictures, on the picture before it is
// narrowed. 0 for any other text.
// HostForceHudSide(1 or -1): what is drawn until HostForceHudSide(0) goes to that side, in play or not (the hold-start-
// to-skip prompt, src/JSRF/Event/ActMan.cpp, in the bottom right corner of the window in event scenes)
static int s_forcedSide;
extern "C" void HostForceHudSide(int side) { s_forcedSide = side; }

extern "C" float HostHudTextShift(float x) {
	if ((s_menu && !s_forcedSide) || s_wideScale >= 1.0f || !ColourTarget(s_renderTarget)->wide) return 0;
	int side = s_forcedSide ? s_forcedSide : HostHudSide();
	if (side == 2) side = x < 320 ? -1 : 1;
	return side * 320.0f * (1 - s_wideScale) / s_wideScale;
}
static Place PlaceOf(uint16_t attributes, UINT count) {
	s_placeLow = s_placeHigh = s_placeTop = s_placeBottom = -1;
	if (s_wideScale >= 1.0f || !count || !ColourTarget(s_renderTarget)->wide) return PLACE_MIDDLE;
	// the HUD keeps to its side, the rest is looked at only for a few quads: those across the screen may be stretched
	int hud = s_forcedSide ? s_forcedSide : s_menu ? 0 : HostHudSide();
	if (hud == -1 || hud == 1) return hud < 0 ? PLACE_LEFT : PLACE_RIGHT;
	if (!hud && count > 24) return PLACE_MIDDLE;   // a few quads: the bars of an event scene are two in one draw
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
		// a flat picture facing the screen has the same w at every corner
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
	// a part of the HUD that goes to the side it is drawn on
	if (hud) return (low + high) * 0.5f < target.width * 0.5f ? PLACE_LEFT : PLACE_RIGHT;
	float edge = transformed ? 1.0f : 2.0f;
	bool across = low <= edge && high >= target.width - edge;
	bool whole = across && top <= edge && bottom >= target.height - edge;
	// a quad of one colour across the width (a fade, the bars of an event scene) is stretched to the window's, and the
	// boost's picture of the scene over the whole screen; a picture of the game's own (a menu's backdrop, a strip of
	// text) keeps its proportions
	// (a texture left set on a stage that is disabled is not drawn: one colour all the same)
	XPixelContainer * t = D3D__TextureState[0][TSS_COLOROP] > 1 ? s_textures[0] : nullptr;
	// only a flat quad over the whole target: a lit mesh across it (character select's grey backdrop, whose black backing
	// of the two pictures of the stage then stood out past the panels as black boxes) or a quad in a smaller viewport
	// (the shadows in those pictures) keeps its proportions
	bool fullView = s_viewport.X == 0 && s_viewport.Y == 0 && s_viewport.Width >= target.width && s_viewport.Height >= target.height;
	// a lit mesh over the whole screen in a menu (character select's grey backdrop) keeps its proportions in the middle
	// and its edge colour is drawn out over the bars, so the window is grey to its edges and not black at the sides
	if (!t && whole && fullView && s_menu && !transformed && D3D__RenderState[RS_LIGHTING]) return PLACE_EXTEND;
	if (!t) return across && fullView && (transformed || !D3D__RenderState[RS_LIGHTING]) ? PLACE_STRETCH : PLACE_MIDDLE;
	// the picture of the scene on any stage: the boost's ghost of the frame before is on stage 1, under its ripples
	bool scene = false;
	for (int i = 0; i < 4; i++)
		if (s_textures[i] && D3D__TextureState[i][TSS_COLOROP] > 1 && s_sceneTargets.count(s_textures[i]->Data)) scene = true;
	return whole && scene ? PLACE_STRETCH : PLACE_MIDDLE;
}

// Draws a record with its vertices (one float4 an attribute) and indices.
static void Execute(const DrawRecord & r, const float * vertices, const uint32_t * indices, UINT indexCount) {
	if (r.copyTo) s_context->CopyResource(r.copyTo.Get(), r.copyFrom.Get());
	ID3D11ShaderResourceView * nothing[4] = {};
	s_context->PSSetShaderResources(0, 4, nothing);
	ID3D11RenderTargetView * colour = r.colour.Get();
	s_context->OMSetRenderTargets(1, &colour, r.depth.Get());
	ID3D11ShaderResourceView * views[4] = { r.views[0].Get(), r.views[1].Get(), r.views[2].Get(), r.views[3].Get() };
	s_context->PSSetShaderResources(0, 4, views);
	s_context->RSSetViewports(1, &r.viewport);
	s_context->RSSetScissorRects(1, &r.scissor);

	const VertexConstants * vc = &r.vc;
	static ID3D11Buffer * vertexBuffer, * pixelBuffer;
	ID3D11Buffer * v = ConstantBuffer(vertexBuffer, vc, sizeof *vc);
	ID3D11Buffer * p = ConstantBuffer(pixelBuffer, &r.pc, sizeof r.pc);
	s_context->VSSetConstantBuffers(0, 1, &v);
	s_context->PSSetConstantBuffers(1, 1, &p);
	s_context->VSSetShader(r.vertexShader, nullptr, 0);
	s_context->PSSetShader(r.pixelShader, nullptr, 0);
	s_context->IASetInputLayout(r.layout);
	s_context->PSSetSamplers(0, 4, r.samplers);
	s_context->OMSetBlendState(r.blend, r.blendFactor, 0xFFFFFFFF);
	s_context->OMSetDepthStencilState(r.depthState, r.stencilRef);
	s_context->RSSetState(r.raster);

	UINT stride = r.stride, offset = 0;
	if (stride) {
		void * out = s_vertexRing.Take(r.vertexCount * stride, 16, offset);
		if (!out) return;
		memcpy(out, vertices, r.vertexCount * stride);
		s_vertexRing.Done();
		s_context->IASetVertexBuffers(0, 1, &s_vertexRing.buffer, &stride, &offset);
	}
	UINT indexOffset;
	void * i = s_indexRing.Take(indexCount * 4, 4, indexOffset);
	if (!i) return;
	memcpy(i, indices, (size_t)indexCount * 4);
	s_indexRing.Done();
	s_context->IASetIndexBuffer(s_indexRing.buffer, DXGI_FORMAT_R32_UINT, indexOffset);
	s_context->IASetPrimitiveTopology(r.topology);
	s_context->DrawIndexed(indexCount, 0, 0);
}

// The boost at full frame rate (src/JSRF/Event/PlayerCameraModes.cpp): the scene's picture of this frame, shrunk into
// the small picture its ripple reads the frame after, where the Xbox drew the scene into that one every other frame
// instead of into the screen's. Four bilinear taps a pixel, a box over 4x4 of the larger picture, keep it as soft as
// a scene drawn small. Each draw sets its whole state (Execute), so this one leaves none behind that matters.
extern "C" void HostShrinkScene(void * from, void * to) {
	if (!s_device || !from || !to) return;
	Target * src = ColourTarget((XPixelContainer *)from), * dst = ColourTarget((XPixelContainer *)to);
	if (!src || !dst || src == dst) return;
	static ID3D11VertexShader * vs;
	static ID3D11PixelShader * ps;
	static ID3D11SamplerState * sampler;
	static ID3D11RasterizerState * raster;
	if (!vs) {
		static const char source[] =
			"Texture2D t : register(t0); SamplerState s : register(s0); cbuffer K : register(b0) { float4 texel; };\n"
			"void vsmain(uint id : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TEXCOORD0) {\n"
			"  uv = float2((id << 1) & 2, id & 2); pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1); }\n"
			"float4 psmain(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {\n"
			"  float2 d = texel.xy * 0.25;\n"
			"  return 0.25 * (t.Sample(s, uv + float2(-d.x, -d.y)) + t.Sample(s, uv + float2(d.x, -d.y))\n"
			"              + t.Sample(s, uv + float2(-d.x, d.y)) + t.Sample(s, uv + float2(d.x, d.y))); }\n";
		ID3DBlob * code = nullptr, * errors = nullptr;
		if (SUCCEEDED(D3DCompile(source, sizeof source - 1, nullptr, nullptr, nullptr, "vsmain", "vs_4_0", 0, 0, &code, &errors))) {
			s_device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &vs);
			code->Release();
		}
		if (SUCCEEDED(D3DCompile(source, sizeof source - 1, nullptr, nullptr, nullptr, "psmain", "ps_4_0", 0, 0, &code, &errors))) {
			s_device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &ps);
			code->Release();
		}
		if (errors) HostLog("boost shrink: %s", (const char *)errors->GetBufferPointer()), errors->Release();
		D3D11_SAMPLER_DESC sd = {};
		sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
		sd.MaxLOD = D3D11_FLOAT32_MAX;
		s_device->CreateSamplerState(&sd, &sampler);
		D3D11_RASTERIZER_DESC rd = {};
		rd.FillMode = D3D11_FILL_SOLID;
		rd.CullMode = D3D11_CULL_NONE;
		rd.DepthClipEnable = TRUE;
		s_device->CreateRasterizerState(&rd, &raster);
	}
	if (!vs || !ps) return;
	// the smaller picture's pixel, as a share of its size: the taps half of it apart
	float texel[4] = { 1.0f / dst->hostWidth, 1.0f / dst->hostHeight, 0, 0 };
	static ID3D11Buffer * constants;
	ID3D11Buffer * c = ConstantBuffer(constants, texel, sizeof texel);
	ID3D11ShaderResourceView * nothing[4] = {};
	s_context->PSSetShaderResources(0, 4, nothing);
	s_context->OMSetRenderTargets(1, &dst->colour, nullptr);
	ID3D11ShaderResourceView * view = src->view;
	s_context->PSSetShaderResources(0, 1, &view);
	D3D11_VIEWPORT viewport = { 0, 0, (float)dst->hostWidth, (float)dst->hostHeight, 0, 1 };
	s_context->RSSetViewports(1, &viewport);
	s_context->RSSetState(raster);
	s_context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
	s_context->OMSetDepthStencilState(nullptr, 0);
	s_context->VSSetShader(vs, nullptr, 0);
	s_context->PSSetShader(ps, nullptr, 0);
	s_context->PSSetConstantBuffers(0, 1, &c);
	s_context->PSSetSamplers(0, 1, &sampler);
	s_context->IASetInputLayout(nullptr);
	s_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	s_context->Draw(3, 0);
	s_context->PSSetShaderResources(0, 4, nothing);
}

// Draws vertices already converted (s_fetched, one float4 per attribute) through the indices in s_expanded, or keeps
// draws them.
static void Submit(D3D11_PRIMITIVE_TOPOLOGY topology, uint16_t attributes, UINT vertexCount) {
	if (s_expanded.empty() || !vertexCount) return;
	UINT width = 0;
	for (int i = 0; i < 16; i++)
		if (attributes & (1 << i)) width += 4;
	Place place = PlaceOf(attributes, vertexCount);
	// a picture extended to the edges is drawn three times: in the middle, then over each bar
	Place passes[3] = { place, PLACE_BAR_LEFT, PLACE_BAR_RIGHT };
	int count = place == PLACE_EXTEND ? 3 : 1;
	for (int i = 0; i < count; i++) {
		static DrawRecord r;
		r.copyTo.Reset();
		r.copyFrom.Reset();
		// the launcher's No fog: the game's fog left off
		DWORD fog = D3D__RenderState[RS_FOGENABLE];
		if (g_options.noFog) D3D__RenderState[RS_FOGENABLE] = 0;
		bool prepared = Prepare(attributes, passes[i], r);
		D3D__RenderState[RS_FOGENABLE] = fog;
		if (!prepared) return;
		r.positions = (attributes & 1) != 0;
		r.stride = width * 4;
		r.vertexCount = vertexCount;
		r.topology = topology;
		Execute(r, s_fetched.data(), s_expanded.data(), (UINT)s_expanded.size());
	}
}

// Fetches vertices [first, first + count) of the layout; up/upStride: the memory of a Draw*UP call.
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

static void DrawIndices(DWORD type, UINT count, const WORD * indices, UINT base, const BYTE * up, UINT stride) {
	if (!count) return;
	UINT low = 0xFFFFFFFF, high = 0;
	for (UINT i = 0; i < count; i++) {
		low = std::min<UINT>(low, indices[i]);
		high = std::max<UINT>(high, indices[i]);
	}
	UINT vertices = high - low + 1;
	uint16_t attributes = Fetch(base + low, vertices, up, stride);
	D3D11_PRIMITIVE_TOPOLOGY topology = Expand(type, count, s_expanded, [&](UINT i) { return (uint32_t)(indices[i] - low); });
	Submit(topology, attributes, vertices);
}

// Immediate mode (Begin, SetVertexData, End): every vertex carries all sixteen registers; the ones set inside the
// brackets or part of the vertex shader's declaration are sent.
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
	if (!count) return;
	uint16_t attributes = Fetch(first, count, nullptr, 0);
	D3D11_PRIMITIVE_TOPOLOGY topology = Expand(type, count, s_expanded, [](UINT i) { return i; });
	Submit(topology, attributes, count);
}

void __stdcall D3DDevice_DrawVerticesUP(DWORD type, UINT count, const BYTE * data, UINT stride) {
	if (!count) return;
	uint16_t attributes = Fetch(0, count, data, stride);
	D3D11_PRIMITIVE_TOPOLOGY topology = Expand(type, count, s_expanded, [](UINT i) { return i; });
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
	if (!type || !count) return;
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
	D3D11_PRIMITIVE_TOPOLOGY topology = Expand(type, count, s_expanded, [](UINT i) { return i; });
	Submit(topology, attributes, count);
}

}  // extern "C"
