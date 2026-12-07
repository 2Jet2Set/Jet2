// The graphics API under the Xbox device (device.cpp, textures.cpp): D3D11 (gpu_d3d11.cpp) or Vulkan (gpu_vulkan.cpp),
// chosen by the launcher (jsrf.ini "renderer"). Everything is called on the game's thread, but CreateShader and
// ShaderCached, which the shader compile threads call too.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace gpu {

struct Texture;   // a texture, a render target or a depth buffer
struct Shader;    // a vertex or pixel shader, made from HLSL

enum Format : uint8_t { FORMAT_BGRA8, FORMAT_BC1, FORMAT_BC2, FORMAT_BC3, FORMAT_DEPTH };
enum Kind : uint8_t { KIND_2D, KIND_3D, KIND_CUBE };

struct TextureDesc {
	UINT width = 1, height = 1, depth = 1, levels = 1;
	Format format = FORMAT_BGRA8;
	Kind kind = KIND_2D;
	bool target = false;         // drawn to: a colour target (BGRA8) or a depth buffer (DEPTH)
	bool generateMips = false;   // a full chain of levels, made from the first (levels is ignored)
};

// The data of one level of one face: faces first, each with its levels (D3D11's subresource order).
struct SubData {
	const void * data;
	UINT rowPitch, slicePitch;   // bytes a row (of blocks, compressed) and a slice of a volume
};

enum Blend : uint8_t {
	BLEND_ZERO, BLEND_ONE, BLEND_SRC_COLOR, BLEND_INV_SRC_COLOR, BLEND_SRC_ALPHA, BLEND_INV_SRC_ALPHA, BLEND_DEST_ALPHA,
	BLEND_INV_DEST_ALPHA, BLEND_DEST_COLOR, BLEND_INV_DEST_COLOR, BLEND_SRC_ALPHA_SAT, BLEND_FACTOR, BLEND_INV_FACTOR
};
enum BlendOp : uint8_t { OP_ADD, OP_SUBTRACT, OP_REV_SUBTRACT, OP_MIN, OP_MAX };
enum StencilOp : uint8_t { STENCIL_KEEP, STENCIL_ZERO, STENCIL_REPLACE, STENCIL_INCR_SAT, STENCIL_DECR_SAT, STENCIL_INVERT,
                           STENCIL_INCR, STENCIL_DECR };
// comparisons: 0 never, 1 less, 2 equal, 3 less or equal, 4 greater, 5 not equal, 6 greater or equal, 7 always
enum Cull : uint8_t { CULL_NONE, CULL_FRONT, CULL_BACK };   // clockwise triangles are the front, as D3D's default
enum Topology : uint8_t { TOPOLOGY_POINTS, TOPOLOGY_LINES, TOPOLOGY_LINE_STRIP, TOPOLOGY_TRIANGLES, TOPOLOGY_TRIANGLE_STRIP };
enum Address : uint8_t { ADDRESS_WRAP, ADDRESS_MIRROR, ADDRESS_CLAMP, ADDRESS_BORDER };

// The fixed state of a draw. Compared and hashed as bytes: made zeroed, every byte set.
struct State {
	uint8_t blendEnable, srcColour, dstColour, srcAlpha, dstAlpha, blendOp, writeMask;   // writeMask: 1 r, 2 g, 4 b, 8 a
	uint8_t depthEnable, depthWrite, depthFunc;
	uint8_t stencilEnable, stencilRead, stencilWrite, stencilFail, stencilDepthFail, stencilPass, stencilFunc;
	uint8_t wireframe, cull, topology;
	int32_t depthBias;   // in units of the depth buffer's resolution
};

struct Sampler {   // compared and hashed as bytes, as State
	uint8_t minLinear, magLinear, mipLinear, anisotropic, maxAnisotropy;
	uint8_t address[3];
	float lodBias, maxLod;   // maxLod 0: the first level only
	float border[4];
};

struct Draw {
	Texture * colour;
	Texture * depth;                  // or null
	Texture * textures[4];            // or null
	Sampler samplers[4];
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
	const float * vertices;           // float4 a vertex shader input, as the vertex shader's attributes say; or null
	UINT stride, vertexCount;
	const uint32_t * indices;
	UINT indexCount;
};

enum Stage { STAGE_VERTEX, STAGE_PIXEL };

class Device {
public:
	virtual ~Device() {}
	virtual const char * Name() = 0;

	virtual Texture * CreateTexture(const TextureDesc & desc, const SubData * initial) = 0;   // null when it fails
	virtual void Release(Texture * texture) = 0;    // once the draws recorded with it are done
	virtual void ClearColour(Texture * target, const float rgba[4], const RECT * rects, UINT count) = 0;   // rects null: all
	virtual void ClearDepth(Texture * target, bool depth, bool stencil, float z, uint8_t s) = 0;
	virtual void Copy(Texture * to, Texture * from) = 0;   // the same size and format
	// The pixels of a colour target, BGRA, top row first; waits for the GPU.
	virtual bool Read(Texture * texture, std::vector<uint8_t> & pixels, UINT & width, UINT & height) = 0;

	// attributes: the vertex shader's inputs (ATTRn, a float4 each, in order); shaders are cached in shaders\.
	virtual Shader * CreateShader(Stage stage, const std::string & source, uint16_t attributes) = 0;   // null when it fails
	virtual bool ShaderCached(Stage stage, const std::string & source) = 0;

	virtual void Submit(const Draw & draw) = 0;

	// The end of a frame: back's picture in the middle of the window's (black around it), sent to the GPU; Present
	// then shows it.
	virtual void EndFrame(Texture * back) = 0;
	virtual void Present() = 0;
	virtual void Resize(UINT width, UINT height) = 0;   // of the window's buffers
};

Device * CreateD3D11(HWND window, UINT width, UINT height);
Device * CreateVulkan(HWND window, UINT width, UINT height);   // null when Vulkan or dxcompiler.dll is missing

// shaders\ beside the executable: the file a compiled shader of source is kept in
std::wstring ShaderCachePath(const std::string & source, const char * profile, uint32_t flags);

}  // namespace gpu

extern gpu::Device * g_gpu;
