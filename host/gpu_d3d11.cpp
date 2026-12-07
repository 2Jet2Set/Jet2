// The graphics API on D3D11 (gpu.h).
#include "gpu.h"
#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <dxgi1_5.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include "host.h"

namespace gpu {

struct Texture {
	ID3D11Resource * resource = nullptr;
	ID3D11ShaderResourceView * view = nullptr;
	ID3D11RenderTargetView * colour = nullptr;
	ID3D11DepthStencilView * depth = nullptr;
	UINT width = 0, height = 0;
};

struct Shader {
	ID3D11VertexShader * vertex = nullptr;
	ID3D11PixelShader * pixel = nullptr;
	ID3D11InputLayout * layout = nullptr;
};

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

namespace {

void Check(HRESULT hr, const char * what) {
	if (FAILED(hr)) HostFatal("%s failed: %08lx", what, hr);
}

template <class S> S *& StateSlot(std::unordered_map<std::string, S *> & states, const void * desc, size_t bytes) {
	static std::string key;
	key.assign((const char *)desc, bytes);
	auto it = states.find(key);
	return it != states.end() ? it->second : states[key];
}

const UINT COMPILE_FLAGS = D3DCOMPILE_OPTIMIZATION_LEVEL1;

class D3D11 : public Device {
	ID3D11Device * device = nullptr;
	ID3D11DeviceContext * context = nullptr;
	ID3D11DeviceContext1 * context1 = nullptr;
	IDXGISwapChain1 * swapChain = nullptr;
	ID3D11Texture2D * swapBuffer = nullptr;
	ID3D11RenderTargetView * swapTarget = nullptr;
	bool tearing = false;
	UINT outputWidth = 0, outputHeight = 0;

	struct Ring {
		ID3D11Buffer * buffer = nullptr;
		UINT size, position = 0;
		UINT bind;
	};
	Ring vertexRing = { nullptr, 32 << 20, 0, D3D11_BIND_VERTEX_BUFFER };
	Ring indexRing = { nullptr, 8 << 20, 0, D3D11_BIND_INDEX_BUFFER };
	ID3D11Buffer * vertexConstants = nullptr, * pixelConstants = nullptr;
	UINT vertexConstantSize = 0, pixelConstantSize = 0;
	std::unordered_map<std::string, ID3D11BlendState *> blends;
	std::unordered_map<std::string, ID3D11DepthStencilState *> depths;
	std::unordered_map<std::string, ID3D11RasterizerState *> rasters;
	std::unordered_map<std::string, ID3D11SamplerState *> samplers;

	UINT SwapChainFlags() { return tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0; }

	// Room for bytes at an offset that is a multiple of alignment; Unmap after.
	void * Take(Ring & ring, UINT bytes, UINT alignment, UINT & offset) {
		if (!ring.buffer || bytes > ring.size) {
			if (ring.buffer) ring.buffer->Release();
			while (bytes > ring.size) ring.size *= 2;
			D3D11_BUFFER_DESC desc = { ring.size, D3D11_USAGE_DYNAMIC, ring.bind, D3D11_CPU_ACCESS_WRITE, 0, 0 };
			Check(device->CreateBuffer(&desc, nullptr, &ring.buffer), "dynamic buffer");
			ring.position = ring.size;
		}
		UINT start = (ring.position + alignment - 1) / alignment * alignment;
		D3D11_MAP map = D3D11_MAP_WRITE_NO_OVERWRITE;
		if (start + bytes > ring.size) {
			start = 0;
			map = D3D11_MAP_WRITE_DISCARD;
		}
		D3D11_MAPPED_SUBRESOURCE mapped;
		// a failed map (out of memory) loses the one draw, not the game
		HRESULT hr = context->Map(ring.buffer, 0, map, 0, &mapped);
		if (FAILED(hr)) {
			static int logged;
			if (logged++ < 5) HostLog("map failed: %08lx", (unsigned long)hr);
			return nullptr;
		}
		ring.position = start + bytes;
		offset = start;
		return (BYTE *)mapped.pData + start;
	}

	ID3D11Buffer * Constants(ID3D11Buffer *& buffer, UINT & size, const void * data, UINT bytes) {
		UINT rounded = (bytes + 15) & ~15u;
		if (buffer && size < rounded) buffer->Release(), buffer = nullptr;
		if (!buffer) {
			D3D11_BUFFER_DESC desc = { rounded, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
			Check(device->CreateBuffer(&desc, nullptr, &buffer), "constant buffer");
			size = rounded;
		}
		D3D11_MAPPED_SUBRESOURCE mapped;
		context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
		memcpy(mapped.pData, data, bytes);
		context->Unmap(buffer, 0);
		return buffer;
	}

	static D3D11_BLEND Blend(uint8_t v) {
		static const D3D11_BLEND map[] = {
			D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_SRC_COLOR, D3D11_BLEND_INV_SRC_COLOR, D3D11_BLEND_SRC_ALPHA,
			D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_DEST_ALPHA, D3D11_BLEND_INV_DEST_ALPHA, D3D11_BLEND_DEST_COLOR,
			D3D11_BLEND_INV_DEST_COLOR, D3D11_BLEND_SRC_ALPHA_SAT, D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR };
		return map[v];
	}
	static D3D11_STENCIL_OP StencilOp(uint8_t v) {
		static const D3D11_STENCIL_OP map[] = {
			D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_ZERO, D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_INCR_SAT,
			D3D11_STENCIL_OP_DECR_SAT, D3D11_STENCIL_OP_INVERT, D3D11_STENCIL_OP_INCR, D3D11_STENCIL_OP_DECR };
		return map[v];
	}

	ID3D11SamplerState * SamplerFor(const Sampler & s) {
		ID3D11SamplerState *& state = StateSlot(samplers, &s, sizeof s);
		if (state) return state;
		static const D3D11_TEXTURE_ADDRESS_MODE address[] = { D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_MIRROR,
		                                                      D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_BORDER };
		D3D11_SAMPLER_DESC desc = {};
		desc.Filter = s.anisotropic ? D3D11_FILTER_ANISOTROPIC
		                            : D3D11_ENCODE_BASIC_FILTER(s.minLinear, s.magLinear, s.mipLinear, 0);
		desc.AddressU = address[s.address[0]];
		desc.AddressV = address[s.address[1]];
		desc.AddressW = address[s.address[2]];
		desc.MipLODBias = s.lodBias;
		desc.MaxAnisotropy = std::clamp<UINT>(s.maxAnisotropy, 1, 16);
		desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
		memcpy(desc.BorderColor, s.border, sizeof desc.BorderColor);
		desc.MaxLOD = s.maxLod;
		device->CreateSamplerState(&desc, &state);
		return state;
	}

public:
	bool Init(HWND window, UINT width, UINT height) {
		D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
		Check(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device,
		                        nullptr, &context), "D3D11CreateDevice");
		context->QueryInterface(__uuidof(ID3D11DeviceContext1), (void **)&context1);
		IDXGIDevice * dxgi;
		IDXGIAdapter * adapter;
		IDXGIFactory2 * factory;
		device->QueryInterface(__uuidof(IDXGIDevice), (void **)&dxgi);
		dxgi->GetAdapter(&adapter);
		adapter->GetParent(__uuidof(IDXGIFactory2), (void **)&factory);
		IDXGIFactory5 * factory5 = nullptr;
		BOOL allowTearing = FALSE;
		if (SUCCEEDED(factory->QueryInterface(__uuidof(IDXGIFactory5), (void **)&factory5)))
			factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof allowTearing);
		// with a variable refresh display or none, frames leave when they are done (fullscreen is a window too)
		tearing = allowTearing != 0;
		DXGI_SWAP_CHAIN_DESC1 desc = {};
		desc.Width = outputWidth = width;
		desc.Height = outputHeight = height;
		desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.BufferCount = 2;
		desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		desc.Flags = SwapChainFlags();
		Check(factory->CreateSwapChainForHwnd(device, window, &desc, nullptr, nullptr, &swapChain), "swap chain");
		factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
		swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&swapBuffer);
		device->CreateRenderTargetView(swapBuffer, nullptr, &swapTarget);
		return true;
	}

	const char * Name() override { return "D3D11"; }

	Texture * CreateTexture(const TextureDesc & d, const SubData * initial) override {
		static const DXGI_FORMAT formats[] = { DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_BC1_UNORM, DXGI_FORMAT_BC2_UNORM,
		                                       DXGI_FORMAT_BC3_UNORM, DXGI_FORMAT_D24_UNORM_S8_UINT };
		DXGI_FORMAT format = formats[d.format];
		Texture * t = new Texture;
		t->width = d.width;
		t->height = d.height;
		HRESULT hr;
		bool depth = d.format == FORMAT_DEPTH;
		if (d.kind == KIND_3D) {
			D3D11_TEXTURE3D_DESC desc = {};
			desc.Width = d.width;
			desc.Height = d.height;
			desc.Depth = d.depth;
			desc.MipLevels = d.levels;
			desc.Format = format;
			desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			ID3D11Texture3D * texture = nullptr;
			hr = device->CreateTexture3D(&desc, (const D3D11_SUBRESOURCE_DATA *)initial, &texture);
			t->resource = texture;
		} else {
			D3D11_TEXTURE2D_DESC desc = {};
			desc.Width = d.width;
			desc.Height = d.height;
			desc.MipLevels = d.generateMips ? 0 : d.levels;
			desc.ArraySize = d.kind == KIND_CUBE ? 6 : 1;
			desc.Format = format;
			desc.SampleDesc.Count = 1;
			desc.BindFlags = depth ? D3D11_BIND_DEPTH_STENCIL
			                       : D3D11_BIND_SHADER_RESOURCE | (d.target || d.generateMips ? D3D11_BIND_RENDER_TARGET : 0);
			desc.MiscFlags = (d.kind == KIND_CUBE ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0) |
			                 (d.generateMips ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0);
			ID3D11Texture2D * texture = nullptr;
			hr = device->CreateTexture2D(&desc, d.generateMips ? nullptr : (const D3D11_SUBRESOURCE_DATA *)initial, &texture);
			t->resource = texture;
			if (SUCCEEDED(hr) && d.generateMips && initial)
				context->UpdateSubresource(texture, 0, nullptr, initial[0].data, initial[0].rowPitch, 0);
		}
		if (FAILED(hr)) {
			HostLog("texture %ux%u format %d failed: %08lx", d.width, d.height, d.format, hr);
			delete t;
			return nullptr;
		}
		if (depth) {
			device->CreateDepthStencilView(t->resource, nullptr, &t->depth);
		} else {
			device->CreateShaderResourceView(t->resource, nullptr, &t->view);
			if (d.target) device->CreateRenderTargetView(t->resource, nullptr, &t->colour);
			if (d.generateMips) context->GenerateMips(t->view);
		}
		return t;
	}

	void Release(Texture * t) override {
		if (!t) return;
		if (t->view) t->view->Release();
		if (t->colour) t->colour->Release();
		if (t->depth) t->depth->Release();
		if (t->resource) t->resource->Release();
		delete t;
	}

	void ClearColour(Texture * target, const float rgba[4], const RECT * rects, UINT count) override {
		if (!target->colour) return;
		if (!rects || !context1) {
			context->ClearRenderTargetView(target->colour, rgba);
			return;
		}
		context1->ClearView(target->colour, rgba, rects, count);
	}

	void ClearDepth(Texture * target, bool depth, bool stencil, float z, uint8_t s) override {
		if (!target->depth) return;
		context->ClearDepthStencilView(target->depth, (depth ? D3D11_CLEAR_DEPTH : 0) | (stencil ? D3D11_CLEAR_STENCIL : 0), z, s);
	}

	void Copy(Texture * to, Texture * from) override { context->CopyResource(to->resource, from->resource); }

	bool Read(Texture * texture, std::vector<uint8_t> & pixels, UINT & width, UINT & height) override {
		D3D11_TEXTURE2D_DESC desc;
		((ID3D11Texture2D *)texture->resource)->GetDesc(&desc);
		desc.Usage = D3D11_USAGE_STAGING;
		desc.BindFlags = 0;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		desc.MiscFlags = 0;
		desc.MipLevels = 1;
		ID3D11Texture2D * staging;
		if (FAILED(device->CreateTexture2D(&desc, nullptr, &staging))) return false;
		context->CopySubresourceRegion(staging, 0, 0, 0, 0, texture->resource, 0, nullptr);
		D3D11_MAPPED_SUBRESOURCE mapped;
		bool done = SUCCEEDED(context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped));
		if (done) {
			width = desc.Width;
			height = desc.Height;
			pixels.resize((size_t)width * height * 4);
			for (UINT y = 0; y < height; y++)
				memcpy(&pixels[(size_t)y * width * 4], (BYTE *)mapped.pData + (size_t)y * mapped.RowPitch, width * 4);
			context->Unmap(staging, 0);
		}
		staging->Release();
		return done;
	}

	bool ShaderCached(Stage stage, const std::string & source) override {
		return GetFileAttributesW(ShaderCachePath(source, stage == STAGE_VERTEX ? "vs_5_0" : "ps_5_0", COMPILE_FLAGS).c_str()) !=
		       INVALID_FILE_ATTRIBUTES;
	}

	Shader * CreateShader(Stage stage, const std::string & source, uint16_t attributes) override {
		const char * profile = stage == STAGE_VERTEX ? "vs_5_0" : "ps_5_0";
		ID3DBlob * code = nullptr, * errors = nullptr;
		std::wstring cached = ShaderCachePath(source, profile, COMPILE_FLAGS);
		if (FAILED(D3DReadFileToBlob(cached.c_str(), &code))) {
			HRESULT hr = D3DCompile(source.data(), source.size(), nullptr, nullptr, nullptr, "main", profile, COMPILE_FLAGS, 0,
			                        &code, &errors);
			if (FAILED(hr)) {
				HostShaderFailed(source, errors ? (const char *)errors->GetBufferPointer() : "");
				if (errors) errors->Release();
				return nullptr;
			}
			if (errors) errors->Release();
			D3DWriteBlobToFile(code, cached.c_str(), TRUE);
		}
		Shader * shader = new Shader;
		if (stage == STAGE_VERTEX) {
			device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader->vertex);
			D3D11_INPUT_ELEMENT_DESC elements[16];
			UINT count = 0;
			for (int i = 0; i < 16; i++)
				if (attributes & (1 << i)) {
					elements[count] = { "ATTR", (UINT)i, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, count * 16, D3D11_INPUT_PER_VERTEX_DATA, 0 };
					count++;
				}
			if (count) device->CreateInputLayout(elements, count, code->GetBufferPointer(), code->GetBufferSize(), &shader->layout);
		} else {
			device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader->pixel);
		}
		code->Release();
		return shader;
	}

	void Submit(const Draw & r) override {
		ID3D11ShaderResourceView * nothing[4] = {};
		context->PSSetShaderResources(0, 4, nothing);
		context->OMSetRenderTargets(1, &r.colour->colour, r.depth ? r.depth->depth : nullptr);
		ID3D11ShaderResourceView * views[4];
		ID3D11SamplerState * states[4];
		for (int i = 0; i < 4; i++) {
			views[i] = r.textures[i] ? r.textures[i]->view : nullptr;
			states[i] = SamplerFor(r.samplers[i]);
		}
		context->PSSetShaderResources(0, 4, views);
		D3D11_VIEWPORT viewport = { r.viewport[0], r.viewport[1], r.viewport[2], r.viewport[3], 0, 1 };
		context->RSSetViewports(1, &viewport);
		context->RSSetScissorRects(1, &r.scissor);
		ID3D11Buffer * v = Constants(vertexConstants, vertexConstantSize, r.vertexConstants, r.vertexConstantBytes);
		ID3D11Buffer * p = Constants(pixelConstants, pixelConstantSize, r.pixelConstants, r.pixelConstantBytes);
		context->VSSetConstantBuffers(0, 1, &v);
		context->PSSetConstantBuffers(1, 1, &p);
		context->VSSetShader(r.vertexShader->vertex, nullptr, 0);
		context->PSSetShader(r.pixelShader->pixel, nullptr, 0);
		context->IASetInputLayout(r.vertexShader->layout);
		context->PSSetSamplers(0, 4, states);

		const State & s = r.state;
		{
			D3D11_BLEND_DESC desc = {};
			auto & t = desc.RenderTarget[0];
			t.BlendEnable = s.blendEnable;
			t.SrcBlend = Blend(s.srcColour);
			t.DestBlend = Blend(s.dstColour);
			t.SrcBlendAlpha = Blend(s.srcAlpha);
			t.DestBlendAlpha = Blend(s.dstAlpha);
			t.BlendOp = t.BlendOpAlpha = (D3D11_BLEND_OP)(s.blendOp + 1);
			t.RenderTargetWriteMask = s.writeMask;
			ID3D11BlendState *& state = StateSlot(blends, &desc, sizeof desc);
			if (!state) device->CreateBlendState(&desc, &state);
			context->OMSetBlendState(state, r.blendFactor, 0xFFFFFFFF);
		}
		{
			D3D11_DEPTH_STENCIL_DESC desc;
			memset(&desc, 0, sizeof desc);
			desc.DepthEnable = s.depthEnable;
			desc.DepthWriteMask = s.depthWrite ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
			desc.DepthFunc = (D3D11_COMPARISON_FUNC)(s.depthFunc + 1);
			desc.StencilEnable = s.stencilEnable;
			desc.StencilReadMask = s.stencilRead;
			desc.StencilWriteMask = s.stencilWrite;
			desc.FrontFace.StencilFailOp = StencilOp(s.stencilFail);
			desc.FrontFace.StencilDepthFailOp = StencilOp(s.stencilDepthFail);
			desc.FrontFace.StencilPassOp = StencilOp(s.stencilPass);
			desc.FrontFace.StencilFunc = (D3D11_COMPARISON_FUNC)(s.stencilFunc + 1);
			desc.BackFace = desc.FrontFace;
			ID3D11DepthStencilState *& state = StateSlot(depths, &desc, sizeof desc);
			if (!state) device->CreateDepthStencilState(&desc, &state);
			context->OMSetDepthStencilState(state, r.stencilRef);
		}
		{
			D3D11_RASTERIZER_DESC desc = {};
			desc.FillMode = s.wireframe ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;
			desc.CullMode = s.cull == CULL_FRONT ? D3D11_CULL_FRONT : s.cull == CULL_BACK ? D3D11_CULL_BACK : D3D11_CULL_NONE;
			desc.DepthClipEnable = TRUE;
			desc.ScissorEnable = TRUE;
			desc.DepthBias = s.depthBias;
			ID3D11RasterizerState *& state = StateSlot(rasters, &desc, sizeof desc);
			if (!state) device->CreateRasterizerState(&desc, &state);
			context->RSSetState(state);
		}

		UINT stride = r.stride, offset = 0;
		if (stride && r.vertices) {
			void * out = Take(vertexRing, r.vertexCount * stride, 16, offset);
			if (!out) return;
			memcpy(out, r.vertices, (size_t)r.vertexCount * stride);
			context->Unmap(vertexRing.buffer, 0);
			context->IASetVertexBuffers(0, 1, &vertexRing.buffer, &stride, &offset);
		}
		UINT indexOffset;
		void * i = Take(indexRing, r.indexCount * 4, 4, indexOffset);
		if (!i) return;
		memcpy(i, r.indices, (size_t)r.indexCount * 4);
		context->Unmap(indexRing.buffer, 0);
		context->IASetIndexBuffer(indexRing.buffer, DXGI_FORMAT_R32_UINT, indexOffset);
		static const D3D11_PRIMITIVE_TOPOLOGY topologies[] = {
			D3D11_PRIMITIVE_TOPOLOGY_POINTLIST, D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP,
			D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP };
		context->IASetPrimitiveTopology(topologies[s.topology]);
		context->DrawIndexed(r.indexCount, 0, 0);
		context->PSSetShaderResources(0, 4, nothing);
	}

	void EndFrame(Texture * back) override {
		ID3D11RenderTargetView * none = nullptr;
		context->OMSetRenderTargets(1, &none, nullptr);
		if (back->width == outputWidth && back->height == outputHeight) {
			context->CopyResource(swapBuffer, back->resource);
		} else {
			float black[4] = { 0, 0, 0, 1 };
			context->ClearRenderTargetView(swapTarget, black);
			UINT width = std::min(back->width, outputWidth), height = std::min(back->height, outputHeight);
			UINT srcX = (back->width - width) / 2, srcY = (back->height - height) / 2;
			UINT dstX = (outputWidth - width) / 2, dstY = (outputHeight - height) / 2;
			D3D11_BOX box = { srcX, srcY, 0, srcX + width, srcY + height, 1 };
			context->CopySubresourceRegion(swapBuffer, 0, dstX, dstY, 0, back->resource, 0, &box);
		}
	}

	void Present() override { swapChain->Present(0, tearing ? DXGI_PRESENT_ALLOW_TEARING : 0); }

	void Resize(UINT width, UINT height) override {
		context->OMSetRenderTargets(0, nullptr, nullptr);
		context->ClearState();
		context->Flush();
		if (swapTarget) swapTarget->Release(), swapTarget = nullptr;
		if (swapBuffer) swapBuffer->Release(), swapBuffer = nullptr;
		outputWidth = width;
		outputHeight = height;
		HRESULT hr = swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, SwapChainFlags());
		if (FAILED(hr)) HostLog("display: ResizeBuffers failed (%08lx)", (unsigned long)hr);
		swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&swapBuffer);
		device->CreateRenderTargetView(swapBuffer, nullptr, &swapTarget);
	}
};

}  // namespace

Device * CreateD3D11(HWND window, UINT width, UINT height) {
	D3D11 * d = new D3D11;
	d->Init(window, width, height);
	return d;
}

}  // namespace gpu

gpu::Device * g_gpu;
