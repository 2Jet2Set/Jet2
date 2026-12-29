// The graphics API under the Xbox device: Vulkan (gpu_vulkan.cpp), Direct3D 11 on Windows without it (gpu_d3d11.cpp), or
// Metal on macOS (gpu_metal.mm). Only CreateShader and ShaderCached may be called off the game's thread.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <string>
#include <vector>

struct SDL_Window;

namespace gpu {

struct Texture;   // a texture, a render target or a depth buffer
struct Shader;    // a vertex or pixel shader, made from HLSL
struct Geometry;  // a repeated draw's vertices and indices, kept on the GPU (device.cpp)

enum Format : uint8_t { FORMAT_BGRA8, FORMAT_BC1, FORMAT_BC2, FORMAT_BC3, FORMAT_DEPTH,
                        // FLOAT16: an HDR colour target. HDR10: the final HDR picture, 10 bits a colour. ASTC: made from BC1.
                        FORMAT_FLOAT16, FORMAT_HDR10, FORMAT_ASTC };
enum Kind : uint8_t { KIND_2D, KIND_3D, KIND_CUBE };

struct TextureDesc {
	UINT width = 1, height = 1, depth = 1, levels = 1;
	Format format = FORMAT_BGRA8;
	Kind kind = KIND_2D;
	bool target = false;         // a colour target (BGRA8, FLOAT16, HDR10) or depth buffer (DEPTH)
	bool readDepth = false;   // read by shaders. Slower to draw with on some GPUs (Intel).
	bool shown = false;       // fully redrawn every EndFrame and drawn nowhere else, so it can go straight to the window
	bool generateMips = false;   // a full mip chain, made from the first level (levels is ignored)
	UINT samples = 1;            // above 1: multisampled (see Samples()), and read as the average
};

// One level of one face, in D3D's subresource order (all levels of a face, then the next)
struct SubData {
	const void * data;
	UINT rowPitch, slicePitch;   // bytes per row (of blocks if compressed) and per volume slice
};

enum Blend : uint8_t {
	BLEND_ZERO, BLEND_ONE, BLEND_SRC_COLOR, BLEND_INV_SRC_COLOR, BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA, BLEND_DEST_ALPHA,
	BLEND_INV_DEST_ALPHA, BLEND_DEST_COLOR, BLEND_INV_DEST_COLOR, BLEND_SRC_ALPHA_SAT, BLEND_FACTOR, BLEND_INV_FACTOR
};
enum BlendOp : uint8_t { OP_ADD, OP_SUBTRACT, OP_REV_SUBTRACT, OP_MIN, OP_MAX };
enum StencilOp : uint8_t { STENCIL_KEEP, STENCIL_ZERO, STENCIL_REPLACE, STENCIL_INCR_SAT, STENCIL_DECR_SAT, STENCIL_INVERT,
                           STENCIL_INCR, STENCIL_DECR };
// comparisons: 0 never, 1 less, 2 equal, 3 less or equal, 4 greater, 5 not equal, 6 greater or equal, 7 always
enum Cull : uint8_t { CULL_NONE, CULL_FRONT, CULL_BACK };   // clockwise is front, as in D3D
enum Topology : uint8_t { TOPOLOGY_POINTS, TOPOLOGY_LINES, TOPOLOGY_LINE_STRIP, TOPOLOGY_TRIANGLES, TOPOLOGY_TRIANGLE_STRIP };
enum Address : uint8_t { ADDRESS_WRAP, ADDRESS_MIRROR, ADDRESS_CLAMP, ADDRESS_BORDER };

// Compared and hashed as bytes, so zero it first
struct State {
	uint8_t blendEnable, srcColour, dstColour, srcAlpha, dstAlpha, blendOp, writeMask;   // writeMask: 1 r, 2 g, 4 b, 8 a
	uint8_t depthEnable, depthWrite, depthFunc;
	uint8_t stencilEnable, stencilRead, stencilWrite, stencilFail, stencilDepthFail, stencilPass, stencilFunc;
	uint8_t wireframe, cull, topology;
	int32_t depthBias;   // in units of the depth buffer's resolution
};

struct Sampler {   // compared and hashed as bytes
	uint8_t minLinear, magLinear, mipLinear, anisotropic, maxAnisotropy;
	uint8_t address[3];
	float lodBias, maxLod;   // maxLod 0: the first level only
	float border[4];
};

struct Draw {
	Texture * colour;
	Texture * depth;                  // or null
	Texture * textures[4];            // or null
	Sampler samplers[4];              // only read for stages with a texture
	Texture * more[2];                // t4 and t5, or null. They have no samplers.
	float viewport[4];                // x, y, width, height in pixels; depth 0 to 1
	RECT scissor;
	Shader * vertexShader, * pixelShader;
	State state;
	float blendFactor[4];
	uint8_t stencilRef;
	const void * vertexConstants;     // register b0
	UINT vertexConstantBytes;
	const void * pixelConstants;      // register b1
	UINT pixelConstantBytes;
	Geometry * geometry;              // or null: the vertices and indices below
	const float * vertices;           // a float4 per vertex shader input, or null
	UINT stride, vertexCount;
	const uint32_t * indices;
	UINT indexCount;
	bool whole;                       // covers the whole target, so its old contents aren't needed
	uint8_t spent = 0;                // no longer needed afterwards: 1 the source's samples, 2 also its depth
	bool kept = false;                    // constants at the same address as the last draw's haven't changed
										  // (gpu_thread.cpp)
};

enum Stage { STAGE_VERTEX, STAGE_PIXEL };

class Device {
public:
	virtual ~Device() {}
	virtual const char * Name() = 0;

	virtual Texture * CreateTexture(const TextureDesc & desc, const SubData * initial) = 0;   // null on failure
	virtual void Release(Texture * texture) = 0;    // freed once its draws are done
	virtual void ClearColour(Texture * target, const float rgba[4], const RECT * rects, UINT count) = 0;   // null rects: the whole target
	virtual void ClearDepth(Texture * target, bool depth, bool stencil, float z, uint8_t s) = 0;
	virtual void Copy(Texture * to, Texture * from) = 0;   // size and format must match
	// BGRA, top row first. Waits for the GPU. Clamps FLOAT16 to white.
	virtual bool Read(Texture * texture, std::vector<uint8_t> & pixels, UINT & width, UINT & height) = 0;

	// attributes: the vertex shader's inputs (ATTRn, a float4 each). Compiled shaders are cached in shaders/.
	virtual Shader * CreateShader(Stage stage, const std::string & source, uint16_t attributes) = 0;   // null on failure
	virtual bool ShaderCached(Stage stage, const std::string & source) = 0;

	// stride is in bytes, a float4 per input. Null on failure.
	virtual Geometry * CreateGeometry(const float * vertices, UINT stride, UINT vertexCount, const uint32_t * indices,
	                                  UINT indexCount) = 0;
	virtual void Release(Geometry * geometry) = 0;   // freed once its draws are done

	virtual void Submit(const Draw & draw) = 0;
	virtual void Prepare(const Draw *, int) {}   // builds what these draws need, on every core

	// The highest supported sample count, up to wanted
	virtual UINT Samples(UINT wanted) = 0;
	// Switches the window to HDR10 (10 bits a colour, PQ curve, BT.2020) or back. If true, it's HDR10 and EndFrame
	// takes a FORMAT_HDR10 picture. False if the display or card has no HDR.
	virtual bool SetHdr(bool on) { return false; }
	// True if HDR output is linear with the desktop's white at 1 (macOS) instead of PQ
	virtual bool HdrLinear() { return false; }
	// For the display's tone mapping, in nits: the picture's peak and the highest frame average. Resent when the
	// window's buffers are recreated or HDR is switched on.
	virtual void SetHdrMetadata(float maxNits, float maxAverageNits) {}
	// Draws back centred in the window with black around it, scaled down if larger than width x height
	// (supersampling), and submits the frame. Present then shows it.
	virtual void EndFrame(Texture * back, UINT width, UINT height) = 0;
	virtual void Present() = 0;
	virtual void Finish() {}   // waits for the drawing thread (gpu_thread.cpp)
	virtual float GpuTime() { return 0; }   // of the last finished frame in ms, 0 if unknown
	virtual void SetVSync(bool on) = 0;   // Present waits for the display's refresh
	virtual void Resize(UINT width, UINT height) = 0;
};

Device * CreateVulkan(SDL_Window * window, UINT width, UINT height);   // null without Vulkan 1.1 or DXC
Device * CreateD3D11(SDL_Window * window, UINT width, UINT height);    // Windows; null without it
Device * CreateMetal(SDL_Window * window, UINT width, UINT height);    // macOS: Metal 4 (gpu_metal.mm); null without it
Device * CreateThreaded(Device * device);   // runs device on its own thread (gpu_thread.cpp)

// Whether the window's display is in HDR mode, with its peak and desktop white in nits. A Mac's peak changes with the
// screen brightness and rises once HDR is on screen.
bool DisplayHdr(SDL_Window * window, float * peak, float * white);
// Converts a FORMAT_FLOAT16 picture to BGRA. rowPitch is in bytes.
void FloatToBgra(const void * data, UINT rowPitch, UINT width, UINT height, std::vector<uint8_t> & pixels);

// A compiled shader's cache file, in shaders/ next to the executable
std::wstring ShaderCachePath(const std::string & source, const char * profile, uint32_t flags);

}  // namespace gpu

extern gpu::Device * g_gpu;
