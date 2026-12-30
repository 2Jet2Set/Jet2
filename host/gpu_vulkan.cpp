// Vulkan 1.1+ backend (gpu.h). Uses dynamic rendering and push descriptors. device.cpp's HLSL shaders are compiled to
// SPIR-V by Microsoft's DirectX Shader Compiler (dxc.cpp). Drivers without dynamic rendering (many phones) use
// single-subpass render passes instead. SDL loads Vulkan and creates the surface.
//
// Each frame is one command buffer, plus one submitted before it that uploads the frame's new textures. Images stay
// in VK_IMAGE_LAYOUT_GENERAL, except depth buffers no shader reads, with a barrier between passes and copies. Each pass
// has its own secondary buffer and begins once its draws are known, to load and store only what's needed. On phones
// that costs more than drawing.
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR   // for its full-screen extension
#include "gpu.h"
#include <vulkan/vulkan.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <map>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include "astc.h"
#include "dxc.h"
#include "host.h"

void HostDecodeBlock(DWORD format, const uint8_t * block, uint32_t out[16]);   // host/textures.cpp
#ifdef __ANDROID__
std::atomic<bool> g_surfaceNew;   // the app is back in front with a new surface (host/sdlwindow.cpp)
#endif

namespace gpu {

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion) X(vkEnumerateInstanceExtensionProperties)
#define VK_INSTANCE(X) \
	X(vkDestroySurfaceKHR) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures) \
	X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
	X(vkGetPhysicalDeviceFormatProperties) X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) \
	X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
	X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkGetPhysicalDeviceFeatures2)
#define VK_DEVICE(X) \
	X(vkGetDeviceQueue) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) \
	X(vkCmdBindDescriptorSets) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) \
	X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit) X(vkCreateCommandPool) X(vkResetCommandPool) \
	X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) \
	X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) \
	X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkCreateImage) \
	X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) \
	X(vkCreateSampler) X(vkCreateShaderModule) X(vkCreateDescriptorSetLayout) X(vkCreatePipelineLayout) \
	X(vkCreateGraphicsPipelines) X(vkCreatePipelineCache) X(vkGetPipelineCacheData) X(vkCmdPipelineBarrier) \
	X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyImage) X(vkCmdBlitImage) X(vkCmdClearColorImage) \
	X(vkCmdClearDepthStencilImage) X(vkCmdClearAttachments) X(vkCmdExecuteCommands) X(vkCmdBeginRendering) X(vkCmdEndRendering) \
	X(vkCmdBindPipeline) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdSetBlendConstants) X(vkCmdSetStencilReference) \
	X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDrawIndexed) X(vkCmdPushDescriptorSetKHR) X(vkCmdCopyBuffer) \
	X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) \
	X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults)

#define VK_DECLARE(name) static PFN_##name name;
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkSetHdrMetadataEXT vkSetHdrMetadataEXT;   // null if the device lacks VK_EXT_hdr_metadata
VK_GLOBAL(VK_DECLARE)
VK_INSTANCE(VK_DECLARE)
VK_DEVICE(VK_DECLARE)

namespace {

const uint32_t FRAMES = 2;
const VkFormat COLOUR_FORMAT = VK_FORMAT_B8G8R8A8_UNORM;
const VkFormat FLOAT_FORMAT = VK_FORMAT_R16G16B16A16_SFLOAT;
const VkFormat HDR10_FORMAT = VK_FORMAT_A2B10G10R10_UNORM_PACK32;

// A driver allows only a few thousand allocations, so images share blocks

struct Block {
	VkDeviceMemory memory;
	VkDeviceSize size;
	uint32_t type;
	std::map<VkDeviceSize, VkDeviceSize> free;   // offset to size
};

struct Allocation {
	Block * block = nullptr;
	VkDeviceSize offset = 0, size = 0;
};

}  // namespace

struct Texture {
	VkImage image = VK_NULL_HANDLE;
	VkImageView view = VK_NULL_HANDLE;        // sampled: every level
	VkImageView attachment = VK_NULL_HANDLE;  // drawn to: the first level
	Allocation memory;
	VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
	UINT width = 0, height = 0;
	VkFormat format = VK_FORMAT_UNDEFINED;
	bool depth = false;
	VkImageLayout layout = VK_IMAGE_LAYOUT_GENERAL;   // its own, still compressed, if no shader reads the depth
	// A multisampled colour target's samples: attachment is their view, image their average. A depth buffer's own
	// image has the samples.
	VkImage msaa = VK_NULL_HANDLE;
	Allocation msaaMemory;
	uint8_t samples = 1;
	bool dirty = false;   // msaa was drawn to since the last resolve
	bool spent = false;   // msaa or depth was not stored
	uint8_t clear = 0;    // cleared by the next pass: 1 colour, 2 depth, 4 stencil
	VkClearValue clearTo = {};
};

struct Shader {
	VkShaderModule module = VK_NULL_HANDLE;
	uint16_t attributes = 0;
	bool reads = false;   // a vertex shader that reads a texture
};

// Part of the pool (Vulkan::Pool), or a separate buffer
struct Span {
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;   // only for a separate buffer
	VkDeviceSize offset = 0;
	uint32_t handle = 0;
	uint8_t size = 0;   // log2 of its bytes, or 0 for a separate buffer
};

struct Geometry {
	Span vertices, indices;
	uint32_t indexCount = 0, firstIndex = 0;
	int32_t vertexOffset = 0;
	VkIndexType indexType = VK_INDEX_TYPE_UINT16;
};

namespace {

struct Chunk {   // host-visible memory a frame streams its data through
	VkBuffer buffer;
	VkDeviceMemory memory;
	BYTE * mapped;
	VkDeviceSize size, used;
};

struct Frame {
	VkCommandPool pool;
	VkCommandBuffer commands, uploads, shows;   // shows: draws to the window's image, the only one that waits for it
	std::vector<VkCommandBuffer> passes;
	size_t passesUsed = 0;
	VkFence fence;
	VkSemaphore acquired;
	bool uploading = false, timed = false;
	std::vector<Chunk> chunks;
	size_t chunk = 0;
	std::vector<Texture *> released;
	std::vector<Geometry *> releasedGeometry;
	std::vector<VkDescriptorSet> sets;   // without push descriptors: reused each frame
	size_t setsUsed = 0;
};

struct Slice {
	VkBuffer buffer;
	VkDeviceSize offset;
	BYTE * data;
};

class Vulkan : public Device {
	VkInstance instance = VK_NULL_HANDLE;
	VkPhysicalDevice physical = VK_NULL_HANDLE;
	VkPhysicalDeviceProperties properties = {};
	VkPhysicalDeviceMemoryProperties memoryProperties = {};
	VkDevice device = VK_NULL_HANDLE;
	VkQueue queue = VK_NULL_HANDLE;
	uint32_t family = 0;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	std::vector<Texture> swapImages;
	VkSurfaceTransformFlagBitsKHR transform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	int turn = 0;   // quarter turns to draw the picture with, for a portrait screen on its side
	std::vector<VkSemaphore> rendered;   // per swapchain image: its frame is drawn
	VkExtent2D swapExtent = {};
	VkFormat swapFormat = COLOUR_FORMAT;
	VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
	uint32_t swapIndex = 0;
	bool needSwapchain = false;   // an acquire or present failed, but not as out of date
	bool acquired = false;   // EndFrame acquired an image for Present
	bool vsync = false;
	bool wireframe = false, anisotropy = false;
	bool pushes = true;      // some phones lack VK_KHR_push_descriptor and use descriptor sets
	bool blocks4x4 = true;   // many phones can't read BC, so it becomes ASTC or plain colours (CreateTexture)
	bool astc = false, astcPlain = false;   // astcPlain: VK_EXT_astc_decode_mode
	uint32_t instanceVersion = 0;
	bool dynamicRendering = true;   // Vulkan 1.3 or VK_KHR_dynamic_rendering, else render passes
	std::unordered_map<uint32_t, VkRenderPass> renderPasses;   // keyed by PipelineKey's targets
	std::map<std::array<VkImageView, 3>, VkFramebuffer> framebuffers;   // keyed by colour, depth and resolve attachment
	bool surfaceCapabilities2 = false, fullScreenExclusive = false;
	bool colourSpaces = false;            // VK_EXT_swapchain_colorspace: HDR10 can be requested
	bool hdrWanted = false, hdr = false;  // what SetHdr asked for, and what we got
	float metaPeak = 0, metaAverage = 0;  // SetHdrMetadata's, resent with a new swapchain
	UINT outputWidth = 0, outputHeight = 0;
	bool windowSized = false;   // the surface leaves its size to us (CreateSwapchain)
	SDL_Window * window = nullptr;
	VkFormat depthFormat = VK_FORMAT_D24_UNORM_S8_UINT;

	VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VkPipelineCache pipelineCache = VK_NULL_HANDLE;
	struct PipelineKey {
		Shader * vs, * ps;
		State state;
		uint32_t targets;   // 1 has depth, 32 no shader reads it, samples from bit 8, colour format from bit 16
		bool operator==(const PipelineKey & o) const { return !memcmp(this, &o, sizeof *this); }
	};
	struct PipelineKeyHash {
		size_t operator()(const PipelineKey & k) const {
			uint64_t h = 0, words[(sizeof(PipelineKey) + 7) / 8] = {};
			memcpy(words, &k, sizeof k);
			for (uint64_t w : words) {
				h = (h ^ w) * 0x9E3779B97F4A7C15ull;
				h ^= h >> 29;
			}
			return (size_t)h;
		}
	};
	std::unordered_map<PipelineKey, VkPipeline, PipelineKeyHash> pipelines;
	PipelineKey lastPipelineKey = {};
	VkPipeline lastPipeline = VK_NULL_HANDLE;
	std::unordered_map<std::string, VkSampler> samplers;

	// CreateGeometry's buffers: 4 MB each, split into power-of-two blocks of at least 256 bytes. Anything over 1 MB
	// gets a separate buffer. A block is free once the frames that may draw from it are done. Draws from one buffer
	// differ only by offset, so it stays bound.
	struct Pool {
		std::vector<VkBuffer> pages;
		uint32_t used = PAGE;
		std::vector<uint32_t> free[21];   // by log2 of the size: page << 14 | offset / 256
		static const uint32_t PAGE = 4 << 20;
	} pool;

	// A draw and everything it binds
	struct Recorded {
		VkPipeline pipeline;
		VkDescriptorBufferInfo constants[2];
		VkImageView views[4], more[2];
		VkSampler samplers[4];
		VkViewport viewport;
		VkRect2D scissor;
		float blendFactor[4];
		uint32_t stencilRef;
		VkBuffer vertexBuffer, indexBuffer;
		VkIndexType indexType;
		uint32_t indexCount, firstIndex;
		int32_t vertexOffset;
	};
	Recorded next = {};    // the draw being made, on top of the last one's state
	Recorded bound = {};   // what the pass has bound
	Sampler samplerOf[4];  // each stage's last state, and its sampler
	VkSampler samplerFor[4] = {};
	uint32_t vertexConstantBytes = 0, pixelConstantBytes = 0;   // bytes last sent, 0 for none
	const void * vertexAt = nullptr, * pixelAt = nullptr;       // the last draw's constants (Draw::kept)
	alignas(16) BYTE lastVertexConstants[4096], lastPixelConstants[1024];
	VkSampler anySampler = VK_NULL_HANDLE;   // for stages without a texture
	unsigned newPipelines = 0;
	double cacheSaved = 0;
	SRWLOCK memoryLock = SRWLOCK_INIT;
	std::vector<Block *> blocks;
	Texture * blank = nullptr;   // read by empty texture slots

	Frame frames[FRAMES];
	uint32_t frameIndex = 0;
	Frame & frame() { return frames[frameIndex]; }

	VkCommandBuffer cb = VK_NULL_HANDLE;
	bool written = true;   // something was drawn or copied since the last barrier
	// the pass being recorded
	VkCommandBuffer pass = VK_NULL_HANDLE;
	Texture * renderColour = nullptr, * renderDepth = nullptr;
	uint32_t loads = 0;    // RenderPassFor's how
	RECT covered;          // by the pass's draws
	VkClearValue clearTo[2];
	bool vertexReads = false, readsOwn = false;   // a vertex shader reads a texture; a draw reads the target's resolved image

	bool Fail(const char * what, VkResult r = VK_SUCCESS) {
		HostLog("vulkan: %s (%d)", what, (int)r);
		return false;
	}

	bool HasInstanceExtension(const char * name) {
		uint32_t count = 0;
		if (vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr) != VK_SUCCESS) return false;
		std::vector<VkExtensionProperties> list(count);
		if (vkEnumerateInstanceExtensionProperties(nullptr, &count, list.data()) != VK_SUCCESS) return false;
		for (auto & e : list)
			if (!strcmp(e.extensionName, name)) return true;
		return false;
	}

	bool CreateInstance() {
		if (!SDL_Vulkan_LoadLibrary(nullptr)) return Fail("no Vulkan library (the graphics driver doesn't support Vulkan)");
		vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
		if (!vkGetInstanceProcAddr) return Fail("no vkGetInstanceProcAddr");
#define VK_LOAD_GLOBAL(name) name = (PFN_##name)vkGetInstanceProcAddr(nullptr, #name);
		VK_GLOBAL(VK_LOAD_GLOBAL)
		uint32_t version = 0;
		if (!vkEnumerateInstanceVersion || vkEnumerateInstanceVersion(&version) != VK_SUCCESS || version < VK_API_VERSION_1_1)
			return Fail("Vulkan 1.1 is needed");
		VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
		app.pApplicationName = "Jet2";
		app.apiVersion = instanceVersion = std::min<uint32_t>(version, VK_API_VERSION_1_3);
		// the extensions SDL's surface needs: VK_KHR_surface and the platform's
		Uint32 needed = 0;
		const char * const * names = SDL_Vulkan_GetInstanceExtensions(&needed);
		if (!names) return Fail("SDL returned no surface extensions");
		std::vector<const char *> extensions(names, names + needed);
		surfaceCapabilities2 = HasInstanceExtension(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
		if (surfaceCapabilities2) extensions.push_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
		colourSpaces = HasInstanceExtension(VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME);
		if (colourSpaces) extensions.push_back(VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME);
		VkInstanceCreateInfo info = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
		// the loader hides portability drivers (MoltenVK) unless asked for them
		if (HasInstanceExtension(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
			extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
			info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
		}
		info.pApplicationInfo = &app;
		info.enabledExtensionCount = (uint32_t)extensions.size();
		info.ppEnabledExtensionNames = extensions.data();
		// JSRF_VKDEBUG=1: the validation layer, if installed (Vulkan SDK)
		const char * layer = "VK_LAYER_KHRONOS_validation";
		if (getenv("JSRF_VKDEBUG") && atoi(getenv("JSRF_VKDEBUG"))) {
			info.enabledLayerCount = 1;
			info.ppEnabledLayerNames = &layer;
		}
		VkResult r = vkCreateInstance(&info, nullptr, &instance);
		if (r != VK_SUCCESS && info.enabledLayerCount) {
			info.enabledLayerCount = 0;
			r = vkCreateInstance(&info, nullptr, &instance);
		}
		if (r != VK_SUCCESS) return Fail("vkCreateInstance", r);
#define VK_LOAD_INSTANCE(name) name = (PFN_##name)vkGetInstanceProcAddr(instance, #name);
		VK_INSTANCE(VK_LOAD_INSTANCE)
		return true;
	}

	bool HasExtension(VkPhysicalDevice d, const char * name) {
		uint32_t count = 0;
		vkEnumerateDeviceExtensionProperties(d, nullptr, &count, nullptr);
		std::vector<VkExtensionProperties> list(count);
		vkEnumerateDeviceExtensionProperties(d, nullptr, &count, list.data());
		for (auto & e : list)
			if (!strcmp(e.extensionName, name)) return true;
		return false;
	}

	bool MakeSurface() {
		if (SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) return true;
		surface = VK_NULL_HANDLE;
		HostLog("vulkan: %s", SDL_GetError());
		return Fail("SDL_Vulkan_CreateSurface");
	}

	bool CreateDevice() {
		if (!MakeSurface()) return false;
		uint32_t count = 0;
		vkEnumeratePhysicalDevices(instance, &count, nullptr);
		std::vector<VkPhysicalDevice> devices(count);
		vkEnumeratePhysicalDevices(instance, &count, devices.data());
		int best = -1;
		for (VkPhysicalDevice d : devices) {
			VkPhysicalDeviceProperties p;
			vkGetPhysicalDeviceProperties(d, &p);
			if (p.apiVersion < VK_API_VERSION_1_1 || !HasExtension(d, VK_KHR_SWAPCHAIN_EXTENSION_NAME))
				continue;
			uint32_t families = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(d, &families, nullptr);
			std::vector<VkQueueFamilyProperties> fp(families);
			vkGetPhysicalDeviceQueueFamilyProperties(d, &families, fp.data());
			for (uint32_t f = 0; f < families; f++) {
				VkBool32 present = VK_FALSE;
				vkGetPhysicalDeviceSurfaceSupportKHR(d, f, surface, &present);
				if (!(fp[f].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !present) continue;
				int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 1 : 0;
				if (score > best) best = score, physical = d, family = f;
				break;
			}
		}
		if (!physical) return Fail("no GPU supports Vulkan 1.1 and can present to the window");
		vkGetPhysicalDeviceProperties(physical, &properties);
		vkGetPhysicalDeviceMemoryProperties(physical, &memoryProperties);
		fullScreenExclusive = surfaceCapabilities2 && HasExtension(physical, VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME);
		VkPhysicalDeviceFeatures available;
		vkGetPhysicalDeviceFeatures(physical, &available);
		// Vulkan 1.3's, the extension's, or render passes (JSRF_NODYNAMIC forces them, for tests)
		static const bool passes = getenv("JSRF_NODYNAMIC") && atoi(getenv("JSRF_NODYNAMIC"));
		bool core13 = properties.apiVersion >= VK_API_VERSION_1_3 && instanceVersion >= VK_API_VERSION_1_3;
		bool dynamicExtension = !core13 && HasExtension(physical, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
		VkPhysicalDeviceVulkan13Features available13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
		VkPhysicalDeviceDynamicRenderingFeaturesKHR availableDynamic = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR };
		VkPhysicalDeviceFeatures2 query = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
		if (core13) query.pNext = &available13;
		else if (dynamicExtension) query.pNext = &availableDynamic;
		vkGetPhysicalDeviceFeatures2(physical, &query);
		dynamicRendering = !passes && (core13 ? available13.dynamicRendering : availableDynamic.dynamicRendering);
		if (!dynamicRendering) HostLog("vulkan: using render passes instead of dynamic rendering%s", passes ? " (JSRF_NODYNAMIC)" : "");
		static const bool decoded = getenv("JSRF_NOBC") && atoi(getenv("JSRF_NOBC"));   // for tests
		blocks4x4 = available.textureCompressionBC && !decoded;
		astc = !blocks4x4 && available.textureCompressionASTC_LDR;
		astcPlain = astc && HasExtension(physical, VK_EXT_ASTC_DECODE_MODE_EXTENSION_NAME);
		if (!blocks4x4) HostLog("vulkan: no BC textures: %s", astc ? "BC1 is made ASTC" : "they are decoded");
		VkPhysicalDeviceFeatures features = {};
		features.textureCompressionBC = blocks4x4;
		features.textureCompressionASTC_LDR = astc;
		features.samplerAnisotropy = anisotropy = available.samplerAnisotropy;
		features.fillModeNonSolid = wireframe = available.fillModeNonSolid;
		VkPhysicalDeviceVulkan13Features features13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
		features13.dynamicRendering = VK_TRUE;
		VkPhysicalDeviceDynamicRenderingFeaturesKHR featuresDynamic = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR };
		featuresDynamic.dynamicRendering = VK_TRUE;
		float priority = 1;
		VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
		qi.queueFamilyIndex = family;
		qi.queueCount = 1;
		qi.pQueuePriorities = &priority;
		std::vector<const char *> extensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
		static const bool sets = getenv("JSRF_NOPUSH") && atoi(getenv("JSRF_NOPUSH"));   // for tests
		pushes = HasExtension(physical, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME) && !sets;
		if (pushes) extensions.push_back(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
		else HostLog("vulkan: using descriptor sets instead of push descriptors");
		if (fullScreenExclusive) extensions.push_back(VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME);
		// portability drivers require it
		if (HasExtension(physical, "VK_KHR_portability_subset")) extensions.push_back("VK_KHR_portability_subset");
		bool hdrMetadata = HasExtension(physical, VK_EXT_HDR_METADATA_EXTENSION_NAME);
		if (hdrMetadata) extensions.push_back(VK_EXT_HDR_METADATA_EXTENSION_NAME);
		if (astcPlain) extensions.push_back(VK_EXT_ASTC_DECODE_MODE_EXTENSION_NAME);
		if (dynamicRendering && !core13) extensions.push_back(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
		VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
		if (dynamicRendering) di.pNext = core13 ? (void *)&features13 : (void *)&featuresDynamic;
		di.queueCreateInfoCount = 1;
		di.pQueueCreateInfos = &qi;
		di.enabledExtensionCount = (uint32_t)extensions.size();
		di.ppEnabledExtensionNames = extensions.data();
		di.pEnabledFeatures = &features;
		VkResult r = vkCreateDevice(physical, &di, nullptr, &device);
		if (r != VK_SUCCESS) return Fail("vkCreateDevice", r);
#define VK_LOAD_DEVICE(name) name = (PFN_##name)vkGetDeviceProcAddr(device, #name);
		VK_DEVICE(VK_LOAD_DEVICE)
		if (dynamicRendering && !core13) {   // same commands under the extension's names
			vkCmdBeginRendering = (PFN_vkCmdBeginRendering)vkGetDeviceProcAddr(device, "vkCmdBeginRenderingKHR");
			vkCmdEndRendering = (PFN_vkCmdEndRendering)vkGetDeviceProcAddr(device, "vkCmdEndRenderingKHR");
		}
		vkSetHdrMetadataEXT = hdrMetadata ? (PFN_vkSetHdrMetadataEXT)vkGetDeviceProcAddr(device, "vkSetHdrMetadataEXT") : nullptr;
		vkGetDeviceQueue(device, family, 0, &queue);
		VkFormatProperties fp;
		vkGetPhysicalDeviceFormatProperties(physical, VK_FORMAT_D24_UNORM_S8_UINT, &fp);
		if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) depthFormat = VK_FORMAT_D32_SFLOAT_S8_UINT;
		// packed per vendor: NVIDIA 10.8.8.6 bits, Intel on Windows 18.14, the rest as Vulkan does
		uint32_t v = properties.driverVersion;
		char driver[32];
		if (properties.vendorID == 0x10DE) snprintf(driver, sizeof driver, "%u.%u", v >> 22, (v >> 14) & 0xFF);
		else if (properties.vendorID == 0x8086) snprintf(driver, sizeof driver, "%u.%u", v >> 14, v & 0x3FFF);
		else snprintf(driver, sizeof driver, "%u.%u.%u", VK_API_VERSION_MAJOR(v), VK_API_VERSION_MINOR(v), VK_API_VERSION_PATCH(v));
		snprintf(g_card, sizeof g_card, "%s, driver %s", properties.deviceName, driver);
		HostLog("vulkan: %s, driver %s, Vulkan %u.%u, vendor %04x device %04x", properties.deviceName, driver,
		        VK_API_VERSION_MAJOR(properties.apiVersion), VK_API_VERSION_MINOR(properties.apiVersion), properties.vendorID,
		        properties.deviceID);
		if (fullScreenExclusive) HostLog("vulkan: exclusive fullscreen disabled");
		return true;
	}

	// HDR10 metadata (SetHdrMetadata): BT.2020 primaries, D65 white, 0.0001 nit black
	void SendHdrMetadata() {
		if (!vkSetHdrMetadataEXT || !hdr || !swapchain || metaPeak <= 0) return;
		VkHdrMetadataEXT data = { VK_STRUCTURE_TYPE_HDR_METADATA_EXT };
		data.displayPrimaryRed = { 0.708f, 0.292f };
		data.displayPrimaryGreen = { 0.170f, 0.797f };
		data.displayPrimaryBlue = { 0.131f, 0.046f };
		data.whitePoint = { 0.3127f, 0.3290f };
		data.maxLuminance = metaPeak;
		data.minLuminance = 0.0001f;
		data.maxContentLightLevel = metaPeak;
		data.maxFrameAverageLightLevel = metaAverage;
		vkSetHdrMetadataEXT(device, 1, &swapchain, &data);
	}

	void ForgetSwapImages() {
		for (Texture & t : swapImages) {
			ForgetFramebuffers(&t);
			vkDestroyImageView(device, t.attachment, nullptr);
		}
		swapImages.clear();
		for (VkSemaphore s : rendered) vkDestroySemaphore(device, s, nullptr);
		rendered.clear();
	}

#ifdef __ANDROID__
	// The app gets a new surface whenever it returns to the front, so replace the old one and everything made for it.
	// Callers of CreateSwapchain wait for the device first.
	bool RemakeSurface() {
		ForgetSwapImages();
		if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
		swapchain = VK_NULL_HANDLE;
		if (surface) vkDestroySurfaceKHR(instance, surface, nullptr);
		surface = VK_NULL_HANDLE;
		return MakeSurface();
	}
#endif

	bool CreateSwapchain() {
		if (HostSpecs()) return true;   // nothing is shown
		VkSurfaceCapabilitiesKHR caps;
#ifdef __ANDROID__
		if ((g_surfaceNew.exchange(false) || !surface) && !RemakeSurface()) return false;
#endif
		VkResult r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps);
#ifdef __ANDROID__
		if (r == VK_ERROR_SURFACE_LOST_KHR && RemakeSurface()) r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps);
#endif
		if (r != VK_SUCCESS) return Fail("surface capabilities", r);
		VkExtent2D extent = caps.currentExtent;
		windowSized = extent.width == 0xFFFFFFFF;
		if (windowSized) extent = { outputWidth, outputHeight };
		// Wayland leaves the size to the swapchain, so use the window's, in pixels. There's no resize event, so
		// Present checks it each frame.
		int windowWidth = 0, windowHeight = 0;
		if (windowSized && SDL_GetWindowSizeInPixels(window, &windowWidth, &windowHeight) && windowWidth > 0 && windowHeight > 0)
			extent = { (uint32_t)windowWidth, (uint32_t)windowHeight };
		if (!extent.width || !extent.height) {   // minimised
			swapExtent = extent;
			return true;
		}
		uint32_t count = 0;
		vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &count, nullptr);
		std::vector<VkSurfaceFormatKHR> formats(count);
		vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &count, formats.data());
		if (formats.empty()) return Fail("no surface formats");
		VkSurfaceFormatKHR format = formats[0];
		for (auto & f : formats)
			if (f.format == COLOUR_FORMAT && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) format = f;
		// HDR10: 10 bits a colour, PQ curve, BT.2020
		hdr = false;
		if (hdrWanted && colourSpaces)
			for (auto & f : formats)
				if (f.colorSpace == VK_COLOR_SPACE_HDR10_ST2084_EXT &&
				    (f.format == HDR10_FORMAT || (f.format == VK_FORMAT_A2R10G10B10_UNORM_PACK32 && !hdr))) {
					format = f;
					hdr = true;
					if (f.format == HDR10_FORMAT) break;
				}
		swapFormat = format.format;
		vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &count, nullptr);
		std::vector<VkPresentModeKHR> modes(count);
		vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &count, modes.data());
		// without vsync, show frames as soon as they're done, since the game paces itself
		presentMode = VK_PRESENT_MODE_FIFO_KHR;
		if (!vsync) {
			for (auto m : modes) if (m == VK_PRESENT_MODE_MAILBOX_KHR) presentMode = m;
			for (auto m : modes) if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) presentMode = m;
		}
		VkSwapchainCreateInfoKHR info = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
		VkSurfaceFullScreenExclusiveInfoEXT fullScreen = { VK_STRUCTURE_TYPE_SURFACE_FULL_SCREEN_EXCLUSIVE_INFO_EXT };
		fullScreen.fullScreenExclusive = VK_FULL_SCREEN_EXCLUSIVE_DISALLOWED_EXT;
		if (fullScreenExclusive) info.pNext = &fullScreen;
		info.surface = surface;
		// with two, a slightly late frame waits a whole extra refresh (30 fps)
		info.minImageCount = std::max(caps.minImageCount, 3u);
		if (caps.maxImageCount) info.minImageCount = std::min(info.minImageCount, caps.maxImageCount);
		info.imageFormat = format.format;
		info.imageColorSpace = format.colorSpace;
		info.imageExtent = extent;
		info.imageArrayLayers = 1;
		info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		info.preTransform = caps.currentTransform;
		info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
#ifdef __ANDROID__
		// rotate it ourselves, or the system draws every picture once more
		transform = caps.currentTransform;
		turn = transform == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR ? 1 : transform == VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR ? 2
		     : transform == VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR ? 3 : 0;
		if (!turn && caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
		if (turn & 1) std::swap(info.imageExtent.width, info.imageExtent.height);
		if (!(caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)) info.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
#endif
		info.presentMode = presentMode;
		info.clipped = VK_TRUE;
		info.oldSwapchain = swapchain;
		VkSwapchainKHR created;
		r = vkCreateSwapchainKHR(device, &info, nullptr, &created);
		if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
		swapchain = VK_NULL_HANDLE;
		ForgetSwapImages();
		if (r != VK_SUCCESS) {
			swapExtent = {};
			return Fail("vkCreateSwapchainKHR", r);
		}
		swapchain = created;
		swapExtent = extent;
		SendHdrMetadata();
		vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr);
		std::vector<VkImage> images(count);
		vkGetSwapchainImagesKHR(device, swapchain, &count, images.data());
		for (VkImage image : images) {
			Texture & t = swapImages.emplace_back();
			t.image = image;
			t.format = swapFormat;
			t.width = info.imageExtent.width;
			t.height = info.imageExtent.height;
			VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
			vi.image = image;
			vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
			vi.format = swapFormat;
			vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
			vkCreateImageView(device, &vi, nullptr, &t.attachment);
			VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
			VkSemaphore semaphore;
			vkCreateSemaphore(device, &s, nullptr, &semaphore);
			rendered.push_back(semaphore);
		}
		return true;
	}

	std::wstring PipelineCachePath() {
		wchar_t path[MAX_PATH];
		GetModuleFileNameW(nullptr, path, MAX_PATH);
		std::wstring s = path;
		s = s.substr(0, s.find_last_of(L'\\') + 1) + L"shaders";
		CreateDirectoryW(s.c_str(), nullptr);
		return s + L"\\vulkan_pipelines.bin";
	}

	void SavePipelineCache() {
		size_t size = 0;
		if (vkGetPipelineCacheData(device, pipelineCache, &size, nullptr) != VK_SUCCESS || !size) return;
		std::vector<char> data(size);
		if (vkGetPipelineCacheData(device, pipelineCache, &size, data.data()) != VK_SUCCESS) return;
		if (FILE * f = _wfopen(PipelineCachePath().c_str(), L"wb")) {
			fwrite(data.data(), 1, size, f);
			fclose(f);
		}
	}

	bool CreateObjects() {
		VkDescriptorSetLayoutBinding bindings[12] = {};
		for (uint32_t i = 0; i < 12; i++) {
			bindings[i].binding = i;
			bindings[i].descriptorCount = 1;
			bindings[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
			bindings[i].descriptorType = i < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
			                           : i < 6 || i > 9 ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLER;
		}
		VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
		li.flags = pushes ? VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR : 0;
		li.bindingCount = 12;
		li.pBindings = bindings;
		if (vkCreateDescriptorSetLayout(device, &li, nullptr, &setLayout) != VK_SUCCESS) return Fail("descriptor set layout");
		VkPipelineLayoutCreateInfo pi = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
		pi.setLayoutCount = 1;
		pi.pSetLayouts = &setLayout;
		if (vkCreatePipelineLayout(device, &pi, nullptr, &pipelineLayout) != VK_SUCCESS) return Fail("pipeline layout");
		std::vector<char> cached;
		if (FILE * f = _wfopen(PipelineCachePath().c_str(), L"rb")) {
			fseek(f, 0, SEEK_END);
			cached.resize(ftell(f));
			fseek(f, 0, SEEK_SET);
			cached.resize(fread(cached.data(), 1, cached.size(), f));
			fclose(f);
		}
		VkPipelineCacheCreateInfo ci = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
		ci.initialDataSize = cached.size();
		ci.pInitialData = cached.data();
		if (vkCreatePipelineCache(device, &ci, nullptr, &pipelineCache) != VK_SUCCESS) {
			ci.initialDataSize = 0;
			vkCreatePipelineCache(device, &ci, nullptr, &pipelineCache);
		}
		for (Frame & f : frames) {
			VkCommandPoolCreateInfo pool = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
			pool.queueFamilyIndex = family;
			vkCreateCommandPool(device, &pool, nullptr, &f.pool);
			VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
			ai.commandPool = f.pool;
			ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
			ai.commandBufferCount = 1;
			vkAllocateCommandBuffers(device, &ai, &f.commands);
			vkAllocateCommandBuffers(device, &ai, &f.uploads);
			vkAllocateCommandBuffers(device, &ai, &f.shows);
			VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
			fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
			vkCreateFence(device, &fi, nullptr, &f.fence);
			VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
			vkCreateSemaphore(device, &s, nullptr, &f.acquired);
		}
		return true;
	}

	uint32_t MemoryType(uint32_t bits, VkMemoryPropertyFlags wanted) {
		for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++)
			if ((bits & (1u << i)) && (memoryProperties.memoryTypes[i].propertyFlags & wanted) == wanted) return i;
		return UINT32_MAX;
	}

	bool Allocate(const VkMemoryRequirements & needs, Allocation & out) {
		uint32_t type = MemoryType(needs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (type == UINT32_MAX) type = MemoryType(needs.memoryTypeBits, 0);
		if (type == UINT32_MAX) return false;
		AcquireSRWLockExclusive(&memoryLock);
		for (Block * b : blocks) {
			if (b->type != type) continue;
			for (auto it = b->free.begin(); it != b->free.end(); ++it) {
				VkDeviceSize start = (it->first + needs.alignment - 1) / needs.alignment * needs.alignment;
				VkDeviceSize end = it->first + it->second;
				if (start + needs.size > end) continue;
				VkDeviceSize first = it->first;
				b->free.erase(it);
				if (start > first) b->free[first] = start - first;
				if (start + needs.size < end) b->free[start + needs.size] = end - (start + needs.size);
				out = { b, start, needs.size };
				ReleaseSRWLockExclusive(&memoryLock);
				return true;
			}
		}
		const VkDeviceSize BLOCK = 32ull << 20;
		Block * b = new Block;
		b->size = std::max(BLOCK, needs.size);
		b->type = type;
		VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
		ai.allocationSize = b->size;
		ai.memoryTypeIndex = type;
		VkResult allocated = vkAllocateMemory(device, &ai, nullptr, &b->memory);
		if (allocated != VK_SUCCESS) {
			delete b;
			VkDeviceSize reserved = 0;
			for (Block * block : blocks) reserved += block->size;
			size_t pooled = blocks.size();
			ReleaseSRWLockExclusive(&memoryLock);
			HostLog("vulkan: out of video memory (request %llu bytes, %zu pooled blocks, %llu bytes reserved, memory type %u, result %d)",
			        (unsigned long long)needs.size, pooled, (unsigned long long)reserved, type, (int)allocated);
			return false;
		}
		blocks.push_back(b);
		if (needs.size < b->size) b->free[needs.size] = b->size - needs.size;
		out = { b, 0, needs.size };
		ReleaseSRWLockExclusive(&memoryLock);
		return true;
	}

	void Free(Allocation & a) {
		if (!a.block) return;
		AcquireSRWLockExclusive(&memoryLock);
		auto & free = a.block->free;
		VkDeviceSize start = a.offset, size = a.size;
		auto next = free.lower_bound(start);
		if (next != free.end() && next->first == start + size) {
			size += next->second;
			next = free.erase(next);
		}
		if (next != free.begin()) {
			auto previous = std::prev(next);
			if (previous->first + previous->second == start) {
				start = previous->first;
				size += previous->second;
				free.erase(previous);
			}
		}
		free[start] = size;
		if (free.size() == 1 && start == 0 && size == a.block->size) {
			Block * empty = a.block;
			blocks.erase(std::find(blocks.begin(), blocks.end(), empty));
			vkFreeMemory(device, empty->memory, nullptr);
			delete empty;
		}
		ReleaseSRWLockExclusive(&memoryLock);
		a.block = nullptr;
	}

	Slice Stream(VkDeviceSize bytes, VkDeviceSize alignment) {
		Frame & f = frame();
		for (;;) {
			if (f.chunk < f.chunks.size()) {
				Chunk & c = f.chunks[f.chunk];
				VkDeviceSize start = (c.used + alignment - 1) / alignment * alignment;
				if (start + bytes <= c.size) {
					c.used = start + bytes;
					return { c.buffer, start, c.mapped + start };
				}
				f.chunk++;
				continue;
			}
			Chunk c = {};
			c.size = std::max<VkDeviceSize>(32ull << 20, bytes + alignment);
			VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
			bi.size = c.size;
			bi.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
			           VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
			if (vkCreateBuffer(device, &bi, nullptr, &c.buffer) != VK_SUCCESS) HostFatal("vulkan: buffer of %llu bytes", (unsigned long long)c.size);
			VkMemoryRequirements needs;
			vkGetBufferMemoryRequirements(device, c.buffer, &needs);
			VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
			ai.allocationSize = needs.size;
			ai.memoryTypeIndex = MemoryType(needs.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
			                                                          VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
			if (ai.memoryTypeIndex == UINT32_MAX)
				ai.memoryTypeIndex = MemoryType(needs.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
			if (vkAllocateMemory(device, &ai, nullptr, &c.memory) != VK_SUCCESS) HostFatal("vulkan: out of memory for buffers (%llu bytes, aligned to %llu, %zu chunks)", (unsigned long long)bytes, (unsigned long long)alignment, f.chunks.size());
			vkBindBufferMemory(device, c.buffer, c.memory, 0);
			vkMapMemory(device, c.memory, 0, VK_WHOLE_SIZE, 0, (void **)&c.mapped);
			f.chunks.push_back(c);
			f.chunk = f.chunks.size() - 1;
		}
	}

	// Waits for earlier draws and copies. Vertex shaders only wait if one reads a target, so they overlap the last pass.
	void Barrier(bool vertices = false) {
		if (!written) return;
		written = false;
		const VkPipelineStageFlags stages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
		                                    VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
		const VkAccessFlags writes = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
		VkMemoryBarrier b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER };
		b.srcAccessMask = writes;
		b.dstAccessMask = writes | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_SHADER_READ_BIT;
		vkCmdPipelineBarrier(cb, stages, stages | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | (vertices ? VK_PIPELINE_STAGE_VERTEX_SHADER_BIT : 0), 0, 1, &b,
		                     0, nullptr, 0, nullptr);
	}

	// Ends the target's draws and waits for what they wrote
	void Outside() {
		EndPass();
		Barrier();
	}

	enum : uint32_t { LOAD_CLEAR = 1, LOAD_NONE = 2, CLEAR_DEPTH = 4, CLEAR_STENCIL = 8, DROP_SAMPLES = 1 << 11, DROP_DEPTH = 1 << 12, AVERAGE = 1 << 13 };

	// targets is PipelineKey's, how is made of the flags above. Everything stays in GENERAL, as with dynamic rendering.
	VkRenderPass RenderPassFor(uint32_t targets, uint32_t how = 0) {
		targets |= how << 1;
		VkRenderPass & pass = renderPasses[targets];
		if (pass) return pass;
		VkAttachmentDescription a[3] = {};
		VkAttachmentReference colourRef = { 0, VK_IMAGE_LAYOUT_GENERAL }, depthRef = { 1, VK_IMAGE_LAYOUT_GENERAL }, averageRef = { 1 + (targets & 1), VK_IMAGE_LAYOUT_GENERAL };
		for (VkAttachmentDescription & d : a) {
			d.format = (VkFormat)(targets >> 16);
			d.samples = (VkSampleCountFlagBits)(targets >> 8 & 15);
			d.loadOp = d.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
			d.storeOp = d.stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
			d.initialLayout = d.finalLayout = VK_IMAGE_LAYOUT_GENERAL;
		}
		if (how & (LOAD_CLEAR | LOAD_NONE)) a[0].loadOp = how & LOAD_NONE ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : VK_ATTACHMENT_LOAD_OP_CLEAR;
		if (how & DROP_SAMPLES) a[0].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		VkSubpassDescription subpass = {};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colourRef;
		uint32_t count = 1;
		if (targets & 1) {
			VkAttachmentDescription & d = a[count++];
			d.format = depthFormat;
			if (targets & 32) d.initialLayout = d.finalLayout = depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
			if (how & CLEAR_DEPTH) d.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
			if (how & CLEAR_STENCIL) d.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
			if (how & DROP_DEPTH) d.storeOp = d.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
			subpass.pDepthStencilAttachment = &depthRef;
		}
		if (how & AVERAGE) {
			VkAttachmentDescription & d = a[count++];
			d.samples = VK_SAMPLE_COUNT_1_BIT;
			d.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
			subpass.pResolveAttachments = &averageRef;
		}
		VkRenderPassCreateInfo info = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
		info.attachmentCount = count;
		info.pAttachments = a;
		info.subpassCount = 1;
		info.pSubpasses = &subpass;
		if (vkCreateRenderPass(device, &info, nullptr, &pass) != VK_SUCCESS) HostFatal("vulkan: render pass of %08x", targets);
		return pass;
	}

	// Cached until one of its textures is destroyed (ForgetFramebuffers)
	VkFramebuffer FramebufferFor(Texture * colour, Texture * depth, uint32_t how) {
		VkImageView average = how & AVERAGE ? colour->view : VK_NULL_HANDLE;
		VkFramebuffer & framebuffer = framebuffers[{ colour->attachment, depth ? depth->attachment : VK_NULL_HANDLE, average }];
		if (framebuffer) return framebuffer;
		VkImageView views[3] = { colour->attachment };
		uint32_t count = 1;
		if (depth) views[count++] = depth->attachment;
		if (average) views[count++] = average;
		VkFramebufferCreateInfo info = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
		info.renderPass = RenderPassFor(TargetsOf(colour, depth), how);
		info.attachmentCount = count;
		info.pAttachments = views;
		info.width = colour->width;
		info.height = colour->height;
		info.layers = 1;
		if (vkCreateFramebuffer(device, &info, nullptr, &framebuffer) != VK_SUCCESS)
			HostFatal("vulkan: framebuffer of %ux%u", colour->width, colour->height);
		return framebuffer;
	}

	static uint32_t TargetsOf(Texture * colour, Texture * depth) {
		return (depth != nullptr) | (depth && depth->layout != VK_IMAGE_LAYOUT_GENERAL) << 5 | (uint32_t)colour->samples << 8 | (uint32_t)colour->format << 16;
	}

	void BeginPass(Texture * colour, Texture * depth) {
		Frame & f = frame();
		if (f.passesUsed == f.passes.size()) {
			VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, f.pool, VK_COMMAND_BUFFER_LEVEL_SECONDARY, 1 };
			vkAllocateCommandBuffers(device, &ai, &f.passes.emplace_back());
		}
		pass = f.passes[f.passesUsed++];
		const uint32_t targets = TargetsOf(colour, depth);
		const VkFormat format = (VkFormat)(targets >> 16);
		VkCommandBufferInheritanceRenderingInfo formats = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO };
		formats.colorAttachmentCount = 1;
		formats.pColorAttachmentFormats = &format;
		formats.depthAttachmentFormat = formats.stencilAttachmentFormat = depth ? depthFormat : VK_FORMAT_UNDEFINED;
		formats.rasterizationSamples = (VkSampleCountFlagBits)(targets >> 8 & 15);
		VkCommandBufferInheritanceInfo from = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO };
		if (dynamicRendering) from.pNext = &formats;
		else from.renderPass = RenderPassFor(targets);
		VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
		bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
		bi.pInheritanceInfo = &from;
		vkBeginCommandBuffer(pass, &bi);
		bound = {};
		covered = { INT32_MAX, INT32_MAX, 0, 0 };   // LONG_MAX has 64 bits outside Windows, -1 in a LONG
	}

	// Starts recording a pass to these targets, unless it's the current one
	void Render(Texture * colour, Texture * depth, bool whole = false) {
		if (renderColour == colour && renderDepth == depth) return;
		EndPass();
		if (colour->spent && !whole && !colour->clear) {   // refill the samples from the resolved image
			Picture(colour, colour, false);
			EndPass();
		}
		loads = whole ? LOAD_NONE : colour->clear;
		clearTo[0] = colour->clearTo;
		colour->clear = 0;
		colour->dirty = colour->msaa;
		colour->spent = false;
		if (depth) {
			if (depth->spent && !(depth->clear & 2)) {
				static bool logged;
				if (!logged) logged = true, HostLog("vulkan: a depth buffer drawn with after its frame, without a clear");
				depth->clear = 6;
				depth->clearTo.depthStencil = { 0, 0 };
			}
			loads |= depth->clear << 1;
			clearTo[1] = depth->clearTo;
			depth->clear = 0;
			depth->dirty = depth->spent = false;
		}
		renderColour = colour;
		renderDepth = depth;
		BeginPass(colour, depth);
	}

	// Puts the finished pass in the frame's commands. average: resolve its samples. spent is Draw's.
	void EndPass(bool average = false, int spent = 0) {
		if (!renderColour) return;
		Texture * colour = renderColour, * depth = renderDepth;
		average = average && colour->msaa;
		bool apart = average && readsOwn;   // can't resolve inside a pass that reads the result
		uint32_t how = loads;
		if (average && !apart) how |= AVERAGE | (spent ? DROP_SAMPLES : 0);
		if (depth && spent > 1 && !apart) how |= DROP_DEPTH;
		vkEndCommandBuffer(pass);
		Barrier(vertexReads);
		VkRect2D area = { {}, { colour->width, colour->height } };
		if (!how && !depth && covered.right)   // all that a phone's GPU has to load and store
			area = { { covered.left, covered.top }, { (uint32_t)(covered.right - covered.left), (uint32_t)(covered.bottom - covered.top) } };
		if (dynamicRendering) {
			VkRenderingAttachmentInfo c = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
			c.imageView = colour->attachment;
			c.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
			c.loadOp = how & LOAD_NONE ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : how & LOAD_CLEAR ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
			c.storeOp = how & DROP_SAMPLES ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
			c.clearValue = clearTo[0];
			VkRenderingAttachmentInfo d = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, st;
			if (how & AVERAGE) {
				c.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
				c.resolveImageView = colour->view;
				c.resolveImageLayout = VK_IMAGE_LAYOUT_GENERAL;
			}
			VkRenderingInfo info = { VK_STRUCTURE_TYPE_RENDERING_INFO };
			info.flags = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
			info.renderArea = area;
			info.layerCount = 1;
			info.colorAttachmentCount = 1;
			info.pColorAttachments = &c;
			if (depth) {
				d.imageView = depth->attachment;
				d.imageLayout = depth->layout;
				d.storeOp = how & DROP_DEPTH ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
				d.clearValue = clearTo[1];
				st = d;
				d.loadOp = how & CLEAR_DEPTH ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
				st.loadOp = how & CLEAR_STENCIL ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
				info.pDepthAttachment = &d;
				info.pStencilAttachment = &st;
			}
			vkCmdBeginRendering(cb, &info);
		} else {
			VkRenderPassBeginInfo begin = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
			begin.renderPass = RenderPassFor(TargetsOf(colour, depth), how);
			begin.framebuffer = FramebufferFor(colour, depth, how);
			begin.renderArea = area;
			begin.clearValueCount = 2;
			begin.pClearValues = clearTo;
			vkCmdBeginRenderPass(cb, &begin, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS);
		}
		vkCmdExecuteCommands(cb, 1, &pass);
		if (dynamicRendering) vkCmdEndRendering(cb);
		else vkCmdEndRenderPass(cb);
		written = true;
		vertexReads = readsOwn = false;
		renderColour = renderDepth = nullptr;
		if (depth) depth->spent = how & DROP_DEPTH;
		if (apart) {
			Render(colour, depth);
			EndPass(true, spent);
			return;
		}
		colour->dirty = colour->msaa && !average;
		colour->spent = how & DROP_SAMPLES;
	}

	// Records a draw, setting only what changed since the last
	void Record(const Recorded & d) {
		const bool first = !bound.pipeline;
		if (d.pipeline != bound.pipeline) vkCmdBindPipeline(pass, VK_PIPELINE_BIND_POINT_GRAPHICS, d.pipeline);
		VkWriteDescriptorSet writes[12];
		VkDescriptorImageInfo images[10];
		uint32_t count = 0;
		// Each register maps to its own one-element Vulkan binding. Descriptor writes cannot run across bindings.
		auto write = [&](uint32_t binding, VkDescriptorType type) -> VkWriteDescriptorSet & {
			VkWriteDescriptorSet & w = writes[count++];
			w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
			w.dstBinding = binding;
			w.descriptorCount = 1;
			w.descriptorType = type;
			return w;
		};
		for (uint32_t i = 0; i < 2; i++)
			if (first || d.constants[i].offset != bound.constants[i].offset || d.constants[i].buffer != bound.constants[i].buffer || d.constants[i].range != bound.constants[i].range)
				write(i, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER).pBufferInfo = &d.constants[i];
		for (uint32_t i = 0; i < 4; i++) {
			if (first || d.views[i] != bound.views[i]) {
				images[i] = { VK_NULL_HANDLE, d.views[i], VK_IMAGE_LAYOUT_GENERAL };
				write(2 + i, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE).pImageInfo = &images[i];
			}
			if (first || d.samplers[i] != bound.samplers[i]) {
				images[4 + i] = { d.samplers[i], VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
				write(6 + i, VK_DESCRIPTOR_TYPE_SAMPLER).pImageInfo = &images[4 + i];
			}
		}
		if (d.more[0] && (first || memcmp(d.more, bound.more, sizeof d.more))) for (uint32_t i = 0; i < 2; i++) {
			images[8 + i] = { VK_NULL_HANDLE, d.more[i], VK_IMAGE_LAYOUT_GENERAL };
			write(10 + i, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE).pImageInfo = &images[8 + i];
		}
		if (count && !pushes) {
			VkDescriptorSet set = DescriptorSet(d);
			vkCmdBindDescriptorSets(pass, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &set, 0, nullptr);
		} else if (count) {
			vkCmdPushDescriptorSetKHR(pass, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, count, writes);
		}
		if (first || memcmp(&d.viewport, &bound.viewport, sizeof d.viewport)) vkCmdSetViewport(pass, 0, 1, &d.viewport);
		if (first || memcmp(&d.scissor, &bound.scissor, sizeof d.scissor)) vkCmdSetScissor(pass, 0, 1, &d.scissor);
		if (first || memcmp(d.blendFactor, bound.blendFactor, sizeof d.blendFactor)) vkCmdSetBlendConstants(pass, d.blendFactor);
		if (first || d.stencilRef != bound.stencilRef) vkCmdSetStencilReference(pass, VK_STENCIL_FACE_FRONT_AND_BACK, d.stencilRef);
		if (d.vertexBuffer && d.vertexBuffer != bound.vertexBuffer) {
			VkDeviceSize none = 0;
			vkCmdBindVertexBuffers(pass, 0, 1, &d.vertexBuffer, &none);
		}
		if (d.indexBuffer != bound.indexBuffer || d.indexType != bound.indexType) vkCmdBindIndexBuffer(pass, d.indexBuffer, 0, d.indexType);
		vkCmdDrawIndexed(pass, d.indexCount, 1, d.firstIndex, d.vertexOffset, 0);
		VkBuffer vertices = d.vertexBuffer ? d.vertexBuffer : bound.vertexBuffer;
		bound = d;
		bound.vertexBuffer = vertices;
	}

	// Draws one picture onto another, whole or at (x, y), filtered if scaled and rotated for the window
	void Picture(Texture * to, Texture * from, bool turned, int x = 0, int y = 0, int width = 0, int height = 0) {
		static Shader * vs, * ps;
		if (!vs) {
			vs = CreateShader(STAGE_VERTEX,
				"cbuffer K : register(b0) { float4 at, turn; };\n"
				"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
				"V2P main(uint id : SV_VertexID) {\n"
				"  V2P o; o.uv = float2(id & 1, id >> 1);\n"
				"  float2 p = at.xy + o.uv * at.zw;\n"
				"  o.pos = float4(dot(p, turn.xy), dot(p, turn.zw), 0, 1); return o; }\n", 0);
			ps = CreateShader(STAGE_PIXEL,
				"Texture2D t : register(t0); SamplerState s : register(s0);\n"
				"struct V2P { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
				"float4 main(V2P i) : SV_Target { return t.Sample(s, i.uv); }\n", 0);
			if (!vs || !ps) HostFatal("vulkan: no shaders to show the picture");
		}
		static const float turns[4][4] = { { 1, 0, 0, 1 }, { 0, 1, -1, 0 }, { -1, 0, 0, -1 }, { 0, -1, 1, 0 } };
		static const uint32_t indices[4] = { 0, 1, 2, 3 };
		const int quarter = turned ? turn : 0;
		const float w = (float)(quarter & 1 ? to->height : to->width), h = (float)(quarter & 1 ? to->width : to->height);   // to's size, upright
		if (!width) width = (int)w, height = (int)h;
		float constants[8] = { 2 * x / w - 1, 1 - 2 * y / h, 2 * width / w, -2 * height / h };
		memcpy(constants + 4, turns[quarter], 16);
		Draw d = {};
		d.colour = to;
		d.textures[0] = from;
		d.samplers[0].minLinear = d.samplers[0].magLinear = (UINT)width != from->width || (UINT)height != from->height;
		for (uint8_t & a : d.samplers[0].address) a = ADDRESS_CLAMP;
		d.samplers[0].maxAnisotropy = 1;
		d.viewport[2] = (float)to->width;
		d.viewport[3] = (float)to->height;
		d.scissor = { 0, 0, (LONG)to->width, (LONG)to->height };
		d.vertexShader = vs;
		d.pixelShader = ps;
		d.state.writeMask = 15;
		d.state.depthFunc = d.state.stencilFunc = 7;
		d.state.topology = TOPOLOGY_TRIANGLE_STRIP;
		d.vertexConstants = d.pixelConstants = constants;
		d.vertexConstantBytes = d.pixelConstantBytes = sizeof constants;
		d.indices = indices;
		d.indexCount = 4;
		d.whole = width == (int)w && height == (int)h;
		Submit(d);
	}

	VkCommandBuffer Uploads() {
		Frame & f = frame();
		if (!f.uploading) {
			VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
			bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
			vkBeginCommandBuffer(f.uploads, &bi);
			f.uploading = true;
		}
		return f.uploads;
	}

	VkQueryPool times = VK_NULL_HANDLE;   // start and end of each frame's commands
	float tick = 0;                       // ns per count
	std::atomic<float> gpuTime { 0 };
	float GpuTime() override { return gpuTime; }

	void BeginCommands(VkCommandBuffer commands) {
		VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
		bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		cb = commands;
		vkBeginCommandBuffer(cb, &bi);
	}

	void BeginFrameCommands() {
		BeginCommands(frame().commands);
		if (!times) return;
		vkCmdResetQueryPool(cb, times, frameIndex * 2, 2);
		vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, times, frameIndex * 2);
	}

	void EndCommands() {
		EndPass();
		Frame & f = frame();
		if (times && cb == f.commands) vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, times, frameIndex * 2 + 1);
		f.timed = times;
		vkEndCommandBuffer(cb);
	}

	// Submits the uploads, the frame's commands, then those that show it, which wait on `wait`
	void SubmitCommands(VkSemaphore wait = VK_NULL_HANDLE, VkSemaphore signal = VK_NULL_HANDLE) {
		EndCommands();
		Frame & f = frame();
		VkCommandBuffer list[2];
		uint32_t count = 0;
		if (f.uploading) {
			VkMemoryBarrier b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT };
			vkCmdPipelineBarrier(f.uploads, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &b, 0, nullptr, 0, nullptr);
			vkEndCommandBuffer(f.uploads);
			list[count++] = f.uploads;
			f.uploading = false;
		}
		list[count++] = f.commands;
		VkPipelineStageFlags stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		VkSubmitInfo si[2] = { { VK_STRUCTURE_TYPE_SUBMIT_INFO }, { VK_STRUCTURE_TYPE_SUBMIT_INFO } };
		si[0].commandBufferCount = count;
		si[0].pCommandBuffers = list;
		si[1].commandBufferCount = 1;
		si[1].pCommandBuffers = &f.shows;
		si[1].waitSemaphoreCount = si[1].signalSemaphoreCount = 1;
		si[1].pWaitSemaphores = &wait;
		si[1].pWaitDstStageMask = &stage;
		si[1].pSignalSemaphores = &signal;
		vkResetFences(device, 1, &f.fence);
		VkResult r = vkQueueSubmit(queue, wait ? 2 : 1, si, f.fence);
		if (r != VK_SUCCESS) HostFatal("vulkan: vkQueueSubmit failed (%d)", (int)r);
	}

	// Waits for the frame's commands, then reuses it
	void Restart(bool resetStream) {
		Frame & f = frame();
		vkWaitForFences(device, 1, &f.fence, VK_TRUE, UINT64_MAX);
		uint64_t at[2];
		if (f.timed && vkGetQueryPoolResults(device, times, frameIndex * 2, 2, sizeof at, at, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS && at[1] > at[0])
			gpuTime = (at[1] - at[0]) * tick / 1e6f;
		for (Texture * t : f.released) Destroy(t);
		f.released.clear();
		for (Geometry * g : f.releasedGeometry) {
			FreeBlock(g->vertices);
			FreeBlock(g->indices);
			delete g;
		}
		f.releasedGeometry.clear();
		if (resetStream) {
			for (Chunk & c : f.chunks) c.used = 0;
			f.chunk = 0;
			next = {};
		}
		vkResetCommandPool(device, f.pool, 0);
		f.setsUsed = f.passesUsed = 0;
		BeginFrameCommands();
	}

	bool CreateGeometryBuffer(VkDeviceSize bytes, VkBuffer & buffer, VkDeviceMemory & memory) {
		VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
		bi.size = bytes;
		bi.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		if (vkCreateBuffer(device, &bi, nullptr, &buffer) != VK_SUCCESS) return false;
		VkMemoryRequirements needs;
		vkGetBufferMemoryRequirements(device, buffer, &needs);
		VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
		ai.allocationSize = needs.size;
		ai.memoryTypeIndex = MemoryType(needs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (ai.memoryTypeIndex == UINT32_MAX) ai.memoryTypeIndex = MemoryType(needs.memoryTypeBits, 0);
		if (ai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(device, &ai, nullptr, &memory) != VK_SUCCESS) {
			vkDestroyBuffer(device, buffer, nullptr);
			return false;
		}
		vkBindBufferMemory(device, buffer, memory, 0);
		return true;
	}

	bool AllocateBlock(VkDeviceSize bytes, Span & block) {
		uint32_t size = 8;
		while (size <= 20 && (1u << size) < bytes) size++;
		block = {};
		if (size > 20) {
			if (!CreateGeometryBuffer(bytes, block.buffer, block.memory)) return false;
		} else {
			if (!pool.free[size].empty()) {
				block.handle = pool.free[size].back();
				pool.free[size].pop_back();
			} else {
				if (pool.used + (1u << size) > Pool::PAGE) {
					VkBuffer page;
					VkDeviceMemory memory;
					if (!CreateGeometryBuffer(Pool::PAGE, page, memory)) return false;
					pool.pages.push_back(page);
					pool.used = 0;
				}
				block.handle = (uint32_t)(pool.pages.size() - 1) << 14 | pool.used >> 8;
				pool.used += 1u << size;
			}
			block.size = (uint8_t)size;
			block.buffer = pool.pages[block.handle >> 14];
			block.offset = (VkDeviceSize)(block.handle & 0x3FFF) << 8;
		}
		return true;
	}

	// Copies data into the pool with the frame's uploads, before its draws
	void Upload(VkBuffer buffer, VkDeviceSize offset, const void * data, VkDeviceSize bytes) {
		Slice staged = Stream(bytes, 4);
		memcpy(staged.data, data, bytes);
		VkBufferCopy copy = { staged.offset, offset, bytes };
		vkCmdCopyBuffer(Uploads(), staged.buffer, buffer, 1, &copy);
	}

	void FreeBlock(Span & block) {
		if (block.size) {
			pool.free[block.size].push_back(block.handle);
		} else if (block.buffer) {
			vkDestroyBuffer(device, block.buffer, nullptr);
			vkFreeMemory(device, block.memory, nullptr);
		}
		block = {};
	}

	void ForgetFramebuffers(Texture * t) {
		for (auto i = framebuffers.begin(); i != framebuffers.end();) {
			if (t->attachment && std::find(i->first.begin(), i->first.end(), t->attachment) != i->first.end()) {
				vkDestroyFramebuffer(device, i->second, nullptr);
				i = framebuffers.erase(i);
			} else {
				++i;
			}
		}
	}

	void Destroy(Texture * t) {
		ForgetFramebuffers(t);
		if (t->view) vkDestroyImageView(device, t->view, nullptr);
		if (t->attachment && t->attachment != t->view) vkDestroyImageView(device, t->attachment, nullptr);
		if (t->image) vkDestroyImage(device, t->image, nullptr);
		if (t->msaa) vkDestroyImage(device, t->msaa, nullptr);
		Free(t->msaaMemory);
		Free(t->memory);
		delete t;
	}

	// Call before reading a target: does its pending clear and averages its samples. spent is Draw's.
	void Resolve(Texture * t, int spent = 0) {
		if (!t->dirty && renderColour != t) return;
		if (t->depth) {
			Outside();
			VkImageSubresourceRange range = { (t->clear & 2 ? VK_IMAGE_ASPECT_DEPTH_BIT : 0u) | (t->clear & 4 ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u), 0, 1, 0, 1 };
			vkCmdClearDepthStencilImage(cb, t->image, VK_IMAGE_LAYOUT_GENERAL, &t->clearTo.depthStencil, 1, &range);
			t->clear = 0;
			t->dirty = t->spent = false;
			written = true;
			return;
		}
		if (renderColour != t) Render(t, nullptr);
		EndPass(true, spent);
	}

	VkSampler SamplerFor(const Sampler & s) {
		static std::string key;
		key.assign((const char *)&s, sizeof s);
		VkSampler & sampler = samplers[key];
		if (sampler) return sampler;
		static const VkSamplerAddressMode address[] = { VK_SAMPLER_ADDRESS_MODE_REPEAT, VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT,
		                                                VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER };
		VkSamplerCreateInfo info = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
		info.minFilter = s.minLinear || s.anisotropic ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
		info.magFilter = s.magLinear || s.anisotropic ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
		info.mipmapMode = s.mipLinear || s.anisotropic ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
		info.addressModeU = address[s.address[0]];
		info.addressModeV = address[s.address[1]];
		info.addressModeW = address[s.address[2]];
		info.mipLodBias = std::clamp(s.lodBias, -properties.limits.maxSamplerLodBias, properties.limits.maxSamplerLodBias);
		info.anisotropyEnable = s.anisotropic && anisotropy;
		info.maxAnisotropy = std::min((float)std::max<int>(s.maxAnisotropy, 1), properties.limits.maxSamplerAnisotropy);
		info.minLod = 0;
		info.maxLod = s.maxLod;
		// pick the nearest of Vulkan's borders: black, clear or white
		float luminance = (s.border[0] + s.border[1] + s.border[2]) / 3;
		info.borderColor = s.border[3] < 0.5f ? VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK
		                 : luminance < 0.5f ? VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK : VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
		vkCreateSampler(device, &info, nullptr, &sampler);
		return sampler;
	}

	static PipelineKey KeyOf(const Draw & r) {
		PipelineKey k;
		memset(&k, 0, sizeof k);
		k.vs = r.vertexShader;
		k.ps = r.pixelShader;
		k.state = r.state;
		k.targets = TargetsOf(r.colour, r.depth);
		return k;
	}

	VkPipeline PipelineFor(const Draw & r) {
		const PipelineKey k = KeyOf(r);
		// usually the same as the last draw's
		if (lastPipeline && k == lastPipelineKey) return lastPipeline;
		VkPipeline & pipeline = pipelines[k];
		if (pipeline) {
			lastPipelineKey = k;
			lastPipeline = pipeline;
			return pipeline;
		}
		double start = HostSeconds();
		pipeline = Build(r, k);
		g_spent[SPENT_COMPILE] += HostSeconds() - start;
		newPipelines++;
		return pipeline;
	}

	// Called from several threads (Prepare)
	VkPipeline Build(const Draw & r, const PipelineKey & k) {
		const State & s = r.state;
		VkPipelineShaderStageCreateInfo stages[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO },
		                                              { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
		stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stages[0].module = r.vertexShader->module;
		stages[0].pName = "main";
		stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[1].module = r.pixelShader->module;
		stages[1].pName = "main";
		VkVertexInputAttributeDescription attributes[16];
		uint32_t count = 0;
		for (int i = 0; i < 16; i++)
			if (r.vertexShader->attributes & (1 << i)) {
				// DXC assigns locations densely in declaration order, and the vertex data is packed the same way
				attributes[count] = { count, 0, VK_FORMAT_R32G32B32A32_SFLOAT, count * 16 };
				count++;
			}
		VkVertexInputBindingDescription binding = { 0, count * 16, VK_VERTEX_INPUT_RATE_VERTEX };
		VkPipelineVertexInputStateCreateInfo input = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
		if (count) {
			input.vertexBindingDescriptionCount = 1;
			input.pVertexBindingDescriptions = &binding;
			input.vertexAttributeDescriptionCount = count;
			input.pVertexAttributeDescriptions = attributes;
		}
		static const VkPrimitiveTopology topologies[] = {
			VK_PRIMITIVE_TOPOLOGY_POINT_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP,
			VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP };
		VkPipelineInputAssemblyStateCreateInfo assembly = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
		assembly.topology = topologies[s.topology];
		VkPipelineViewportStateCreateInfo viewport = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
		viewport.viewportCount = 1;
		viewport.scissorCount = 1;
		VkPipelineRasterizationStateCreateInfo raster = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
		raster.polygonMode = s.wireframe && wireframe ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
		raster.cullMode = s.cull == CULL_FRONT ? VK_CULL_MODE_FRONT_BIT : s.cull == CULL_BACK ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE;
		raster.frontFace = VK_FRONT_FACE_CLOCKWISE;
		raster.depthBiasEnable = s.depthBias != 0;
		raster.depthBiasConstantFactor = (float)s.depthBias;
		raster.lineWidth = 1;
		VkPipelineMultisampleStateCreateInfo multisample = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
		multisample.rasterizationSamples = (VkSampleCountFlagBits)r.colour->samples;
		VkPipelineDepthStencilStateCreateInfo depth = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
		depth.depthTestEnable = s.depthEnable;
		depth.depthWriteEnable = s.depthEnable && s.depthWrite;
		depth.depthCompareOp = (VkCompareOp)s.depthFunc;
		depth.stencilTestEnable = s.stencilEnable;
		depth.front.failOp = (VkStencilOp)s.stencilFail;
		depth.front.passOp = (VkStencilOp)s.stencilPass;
		depth.front.depthFailOp = (VkStencilOp)s.stencilDepthFail;
		depth.front.compareOp = (VkCompareOp)s.stencilFunc;
		depth.front.compareMask = s.stencilRead;
		depth.front.writeMask = s.stencilWrite;
		depth.back = depth.front;
		static const VkBlendFactor factors[] = {
			VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_SRC_COLOR, VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
			VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_DST_ALPHA,
			VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA, VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR,
			VK_BLEND_FACTOR_SRC_ALPHA_SATURATE, VK_BLEND_FACTOR_CONSTANT_COLOR, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR };
		VkPipelineColorBlendAttachmentState attachment = {};
		attachment.blendEnable = s.blendEnable;
		attachment.srcColorBlendFactor = factors[s.srcColour];
		attachment.dstColorBlendFactor = factors[s.dstColour];
		attachment.srcAlphaBlendFactor = factors[s.srcAlpha];
		attachment.dstAlphaBlendFactor = factors[s.dstAlpha];
		attachment.colorBlendOp = attachment.alphaBlendOp = (VkBlendOp)s.blendOp;
		attachment.colorWriteMask = s.writeMask;
		VkPipelineColorBlendStateCreateInfo blend = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
		blend.attachmentCount = 1;
		blend.pAttachments = &attachment;
		VkDynamicState dynamics[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS,
		                              VK_DYNAMIC_STATE_STENCIL_REFERENCE };
		VkPipelineDynamicStateCreateInfo dynamic = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
		dynamic.dynamicStateCount = 4;
		dynamic.pDynamicStates = dynamics;
		VkPipelineRenderingCreateInfo rendering = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
		rendering.colorAttachmentCount = 1;
		rendering.pColorAttachmentFormats = &r.colour->format;
		if (r.depth) rendering.depthAttachmentFormat = rendering.stencilAttachmentFormat = depthFormat;
		VkGraphicsPipelineCreateInfo info = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &rendering };
		info.stageCount = 2;
		info.pStages = stages;
		info.pVertexInputState = &input;
		info.pInputAssemblyState = &assembly;
		info.pViewportState = &viewport;
		info.pRasterizationState = &raster;
		info.pMultisampleState = &multisample;
		info.pDepthStencilState = &depth;
		info.pColorBlendState = &blend;
		info.pDynamicState = &dynamic;
		info.layout = pipelineLayout;
		if (!dynamicRendering) {   // compatible with any render pass of the same targets
			info.pNext = nullptr;
			info.renderPass = RenderPassFor(k.targets);
			info.subpass = 0;
		}
		VkPipeline pipeline = VK_NULL_HANDLE;
		VkResult result = vkCreateGraphicsPipelines(device, pipelineCache, 1, &info, nullptr, &pipeline);
		if (result != VK_SUCCESS) {
			static int logged;
			if (logged++ < 5) HostLog("vulkan: pipeline failed (%d)", (int)result);
			pipeline = VK_NULL_HANDLE;
		}
		return pipeline;
	}

public:
	bool Init(SDL_Window * w, UINT width, UINT height) {
		window = w;
		outputWidth = width;
		outputHeight = height;
		if (!dxc::Load() || !CreateInstance() || !CreateDevice() || !CreateObjects()) return false;
		if (!CreateSwapchain()) return false;
		if (properties.limits.timestampComputeAndGraphics && properties.limits.timestampPeriod > 0) {
			VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
			qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
			qi.queryCount = FRAMES * 2;
			vkCreateQueryPool(device, &qi, nullptr, &times);
			tick = properties.limits.timestampPeriod;
		}
		BeginFrameCommands();
		uint32_t white = 0xFFFFFFFF;
		TextureDesc d;
		SubData sub = { &white, 4, 4 };
		blank = CreateTexture(d, &sub);
		return blank != nullptr;
	}

	const char * Name() override { return "Vulkan"; }

	// A BC1 texture as ASTC, or null if a block has no exact match
	Texture * CreateAstc(const TextureDesc & d, const SubData * initial) {
		TextureDesc made = d;
		made.format = FORMAT_ASTC;
		uint32_t count = (d.kind == KIND_CUBE ? 6 : 1) * d.levels;
		std::vector<std::vector<uint8_t>> blocks(count);
		std::vector<SubData> data(count);
		for (uint32_t i = 0; i < count; i++) {
			UINT wide = (std::max(d.width >> i % d.levels, 1u) + 3) / 4, high = (std::max(d.height >> i % d.levels, 1u) + 3) / 4;
			blocks[i].resize((size_t)wide * high * 16);
			for (UINT y = 0; y < high; y++)
				for (UINT x = 0; x < wide; x++)
					if (!astc::FromDxt1((const uint8_t *)initial[i].data + (size_t)y * initial[i].rowPitch + x * 8, &blocks[i][((size_t)y * wide + x) * 16])) return nullptr;
			data[i] = { blocks[i].data(), wide * 16, wide * high * 16 };
		}
		return CreateTexture(made, data.data());
	}

	// A BC texture as plain colours, for GPUs that can't read BC
	Texture * CreateDecoded(const TextureDesc & d, const SubData * initial) {
		TextureDesc plain = d;
		plain.format = FORMAT_BGRA8;
		if (!initial) return CreateTexture(plain, nullptr);
		const DWORD format = d.format == FORMAT_BC1 ? 0x0C : d.format == FORMAT_BC2 ? 0x0E : 0x0F;   // the Xbox's format numbers
		const UINT blockBytes = d.format == FORMAT_BC1 ? 8 : 16;
		uint32_t levels = d.generateMips ? 1 : d.levels, count = (d.kind == KIND_CUBE ? 6 : 1) * levels;
		std::vector<std::vector<uint32_t>> pixels(count);
		std::vector<SubData> data(count);
		for (uint32_t i = 0; i < count; i++) {
			UINT w = std::max(d.width >> i % levels, 1u), h = std::max(d.height >> i % levels, 1u);
			UINT z = d.kind == KIND_3D ? std::max(d.depth >> i % levels, 1u) : 1;
			pixels[i].resize((size_t)w * h * z);
			for (UINT k = 0; k < z; k++)
				for (UINT by = 0; by < (h + 3) / 4; by++)
					for (UINT bx = 0; bx < (w + 3) / 4; bx++) {
						uint32_t block[16];
						HostDecodeBlock(format, (const uint8_t *)initial[i].data + (size_t)k * initial[i].slicePitch +
						                        (size_t)by * initial[i].rowPitch + (size_t)bx * blockBytes, block);
						for (UINT p = 0; p < 16; p++)
							if (bx * 4 + p % 4 < w && by * 4 + p / 4 < h)
								pixels[i][((size_t)k * h + by * 4 + p / 4) * w + bx * 4 + p % 4] = block[p];
					}
			data[i] = { pixels[i].data(), w * 4, w * h * 4 };
		}
		return CreateTexture(plain, data.data());
	}

	Texture * CreateTexture(const TextureDesc & d, const SubData * initial) override {
		if (!blocks4x4 && d.format >= FORMAT_BC1 && d.format <= FORMAT_BC3) {
			if (astc && initial && d.format == FORMAT_BC1 && d.kind != KIND_3D && !d.generateMips)
				if (Texture * t = CreateAstc(d, initial)) return t;
			return CreateDecoded(d, initial);
		}
		static const VkFormat formats[] = { COLOUR_FORMAT, VK_FORMAT_BC1_RGBA_UNORM_BLOCK, VK_FORMAT_BC2_UNORM_BLOCK,
		                                    VK_FORMAT_BC3_UNORM_BLOCK, VK_FORMAT_UNDEFINED, FLOAT_FORMAT, HDR10_FORMAT, VK_FORMAT_ASTC_4x4_UNORM_BLOCK };
		VkFormat format = d.format == FORMAT_DEPTH ? depthFormat : formats[d.format];
		Texture * t = new Texture;
		t->format = format;
		t->width = d.width;
		t->height = d.height;
		t->depth = d.format == FORMAT_DEPTH;
		if (t->depth && !d.readDepth) t->layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		t->aspect = t->depth ? VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
		uint32_t levels = d.levels;
		if (d.generateMips) {
			levels = 1;
			while (std::max(d.width, d.height) >> levels) levels++;
		}
		uint32_t layers = d.kind == KIND_CUBE ? 6 : 1;
		VkImageCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
		info.flags = d.kind == KIND_CUBE ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;
		info.imageType = d.kind == KIND_3D ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
		info.format = format;
		info.extent = { d.width, d.height, d.kind == KIND_3D ? d.depth : 1 };
		info.mipLevels = levels;
		info.arrayLayers = layers;
		UINT samples = d.target && d.kind == KIND_2D ? std::max(d.samples, 1u) : 1;
		t->samples = (uint8_t)samples;
		info.samples = t->depth ? (VkSampleCountFlagBits)samples : VK_SAMPLE_COUNT_1_BIT;
		info.tiling = VK_IMAGE_TILING_OPTIMAL;
		info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
		if (t->depth && !d.readDepth) info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		else if (t->depth) info.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		else info.usage |= VK_IMAGE_USAGE_SAMPLED_BIT | (d.target ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0);
		info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VkResult r = vkCreateImage(device, &info, nullptr, &t->image);
		VkMemoryRequirements needs;
		if (r == VK_SUCCESS) vkGetImageMemoryRequirements(device, t->image, &needs);
		if (r != VK_SUCCESS || !Allocate(needs, t->memory)) {
			HostLog("vulkan: texture %ux%u format %d failed (%d)", d.width, d.height, d.format, (int)r);
			if (t->image) vkDestroyImage(device, t->image, nullptr);
			delete t;
			return nullptr;
		}
		vkBindImageMemory(device, t->image, t->memory.block->memory, t->memory.offset);
		VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
		vi.image = t->image;
		vi.format = format;
		vi.subresourceRange = { t->aspect, 0, levels, 0, layers };
		VkImageViewASTCDecodeModeEXT plain = { VK_STRUCTURE_TYPE_IMAGE_VIEW_ASTC_DECODE_MODE_EXT, nullptr, VK_FORMAT_R8G8B8A8_UNORM };
		if (d.format == FORMAT_ASTC && astcPlain) vi.pNext = &plain;
		if (t->depth) {
			vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
			vkCreateImageView(device, &vi, nullptr, &t->attachment);
			vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
			if (d.readDepth) vkCreateImageView(device, &vi, nullptr, &t->view);
		} else {
			vi.viewType = d.kind == KIND_3D ? VK_IMAGE_VIEW_TYPE_3D : d.kind == KIND_CUBE ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
			vkCreateImageView(device, &vi, nullptr, &t->view);
			if (d.target && samples > 1) {
				VkImageCreateInfo mi = info;
				mi.mipLevels = 1;
				mi.samples = (VkSampleCountFlagBits)samples;
				mi.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
				VkMemoryRequirements more;
				if (vkCreateImage(device, &mi, nullptr, &t->msaa) == VK_SUCCESS) {
					vkGetImageMemoryRequirements(device, t->msaa, &more);
					if (Allocate(more, t->msaaMemory)) {
						vkBindImageMemory(device, t->msaa, t->msaaMemory.block->memory, t->msaaMemory.offset);
					} else {
						vkDestroyImage(device, t->msaa, nullptr);
						t->msaa = VK_NULL_HANDLE;
					}
				}
				if (!t->msaa) t->samples = 1;
			}
			if (d.target) {
				vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
				vi.subresourceRange.levelCount = 1;
				if (t->msaa) vi.image = t->msaa;
				vkCreateImageView(device, &vi, nullptr, &t->attachment);
			}
		}

		// fill it in the uploads, before the frame's commands
		VkCommandBuffer up = Uploads();
		VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
		b.srcAccessMask = 0;
		b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		b.newLayout = t->layout;
		b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image = t->image;
		b.subresourceRange = { t->aspect, 0, levels, 0, layers };
		vkCmdPipelineBarrier(up, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
		if (t->msaa) {
			VkImageMemoryBarrier m = b;
			m.image = t->msaa;
			m.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
			vkCmdPipelineBarrier(up, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &m);
		}
		if (initial) {
			bool compressed = (d.format >= FORMAT_BC1 && d.format <= FORMAT_BC3) || d.format == FORMAT_ASTC;
			UINT blockBytes = d.format == FORMAT_BC1 ? 8 : 16;
			uint32_t dataLevels = d.generateMips ? 1 : levels;
			std::vector<VkBufferImageCopy> copies;
			for (uint32_t face = 0; face < layers; face++)
				for (uint32_t level = 0; level < dataLevels; level++) {
					const SubData & s = initial[face * dataLevels + level];
					UINT w = std::max(d.width >> level, 1u), h = std::max(d.height >> level, 1u);
					UINT z = d.kind == KIND_3D ? std::max(d.depth >> level, 1u) : 1;
					UINT rowBytes = compressed ? (w + 3) / 4 * blockBytes : w * 4;
					UINT rows = compressed ? (h + 3) / 4 : h;
					Slice slice = Stream((VkDeviceSize)rowBytes * rows * z, 16);
					for (UINT k = 0; k < z; k++)
						for (UINT y = 0; y < rows; y++)
							memcpy(slice.data + ((size_t)k * rows + y) * rowBytes,
							       (const BYTE *)s.data + (size_t)k * s.slicePitch + (size_t)y * s.rowPitch, rowBytes);
					VkBufferImageCopy c = {};
					c.bufferOffset = slice.offset;
					c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, face, 1 };
					c.imageExtent = { w, h, z };
					vkCmdCopyBufferToImage(up, slice.buffer, t->image, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
				}
			if (d.generateMips) {
				for (uint32_t level = 1; level < levels; level++) {
					VkImageMemoryBarrier m = b;
					m.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
					m.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
					m.oldLayout = m.newLayout = VK_IMAGE_LAYOUT_GENERAL;
					m.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 1, 0, 1 };
					vkCmdPipelineBarrier(up, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &m);
					VkImageBlit blit = {};
					blit.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1 };
					blit.srcOffsets[1] = { (int32_t)std::max(d.width >> (level - 1), 1u), (int32_t)std::max(d.height >> (level - 1), 1u), 1 };
					blit.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1 };
					blit.dstOffsets[1] = { (int32_t)std::max(d.width >> level, 1u), (int32_t)std::max(d.height >> level, 1u), 1 };
					vkCmdBlitImage(up, t->image, VK_IMAGE_LAYOUT_GENERAL, t->image, VK_IMAGE_LAYOUT_GENERAL, 1, &blit, VK_FILTER_LINEAR);
				}
			}
		}
		return t;
	}

	void Release(Texture * t) override {
		if (t) frame().released.push_back(t);
	}

	void ClearColour(Texture * target, const float rgba[4], const RECT * rects, UINT count) override {
		if (!rects && renderColour != target) {
			target->clear = 1;
			target->dirty = true;
			memcpy(target->clearTo.color.float32, rgba, 16);
			return;
		}
		if (renderColour != target) Render(target, nullptr);
		VkClearAttachment a = { VK_IMAGE_ASPECT_COLOR_BIT, 0 };
		memcpy(a.clearValue.color.float32, rgba, 16);
		RECT all = { 0, 0, (LONG)target->width, (LONG)target->height };
		for (UINT i = 0; i < (rects ? count : 1); i++) {
			RECT r = rects ? rects[i] : all;
			r.left = std::max(r.left, (LONG)0);
			r.top = std::max(r.top, (LONG)0);
			r.right = std::min(r.right, (LONG)target->width);
			r.bottom = std::min(r.bottom, (LONG)target->height);
			if (r.right > r.left && r.bottom > r.top) ClearWithin(a, r);
		}
	}

	void Cover(const RECT & r) {
		covered = { std::min(covered.left, r.left), std::min(covered.top, r.top), std::max(covered.right, r.right), std::max(covered.bottom, r.bottom) };
	}

	void ClearWithin(const VkClearAttachment & what, const RECT & r) {
		Cover(r);
		VkClearRect where = { { { r.left, r.top }, { (uint32_t)(r.right - r.left), (uint32_t)(r.bottom - r.top) } }, 0, 1 };
		vkCmdClearAttachments(pass, 1, &what, 1, &where);
	}

	void ClearDepth(Texture * target, bool depth, bool stencil, float z, uint8_t s) override {
		VkImageAspectFlags aspect = (depth ? VK_IMAGE_ASPECT_DEPTH_BIT : 0) | (stencil ? VK_IMAGE_ASPECT_STENCIL_BIT : 0);
		if (!aspect) return;
		if (renderDepth == target) {
			VkClearAttachment a = { aspect, 0 };
			a.clearValue.depthStencil = { z, s };
			ClearWithin(a, { 0, 0, (LONG)target->width, (LONG)target->height });
			return;
		}
		if (depth) target->clear |= 2, target->clearTo.depthStencil.depth = z;
		if (stencil) target->clear |= 4, target->clearTo.depthStencil.stencil = s;
		target->dirty = true;
	}

	void Copy(Texture * to, Texture * from) override {
		bool samples = to->msaa && from->msaa && to->samples == from->samples && !from->spent;
		if (!samples || from->clear) Resolve(from);
		if (to->clear && (to->width > from->width || to->height > from->height)) Resolve(to);
		Outside();
		VkImageCopy c = {};
		c.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		c.dstSubresource = c.srcSubresource;
		c.extent = { std::min(to->width, from->width), std::min(to->height, from->height), 1 };
		to->clear = 0;
		to->dirty = samples;
		to->spent = to->msaa && !samples;
		vkCmdCopyImage(cb, samples ? from->msaa : from->image, VK_IMAGE_LAYOUT_GENERAL, samples ? to->msaa : to->image, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
		written = true;
	}

	UINT Samples(UINT wanted) override {
		VkSampleCountFlags can = properties.limits.framebufferColorSampleCounts & properties.limits.framebufferDepthSampleCounts &
		                         properties.limits.framebufferStencilSampleCounts;
		UINT samples = 1;
		for (UINT n = 2; n <= wanted && n <= 8; n *= 2)
			if (can & n) samples = n;
		return samples;
	}

	bool Read(Texture * texture, std::vector<uint8_t> & pixels, UINT & width, UINT & height) override {
		Resolve(texture);
		Outside();
		width = texture->width;
		height = texture->height;
		UINT bytes = texture->format == FLOAT_FORMAT ? 8 : 4;
		Slice slice = Stream((VkDeviceSize)width * height * bytes, 16);
		VkBufferImageCopy c = {};
		c.bufferOffset = slice.offset;
		c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		c.imageExtent = { width, height, 1 };
		vkCmdCopyImageToBuffer(cb, texture->image, VK_IMAGE_LAYOUT_GENERAL, slice.buffer, 1, &c);
		VkMemoryBarrier host = { VK_STRUCTURE_TYPE_MEMORY_BARRIER };
		host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		host.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
		vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &host, 0, nullptr, 0, nullptr);
		SubmitCommands();
		vkWaitForFences(device, 1, &frame().fence, VK_TRUE, UINT64_MAX);
		if (bytes == 8) FloatToBgra(slice.data, width * 8, width, height, pixels);
		else pixels.assign(slice.data, slice.data + (size_t)width * height * 4);
		Restart(false);
		return true;
	}

	bool ShaderCached(Stage stage, const std::string & source) override {
		return GetFileAttributesW(ShaderCachePath(source, stage == STAGE_VERTEX ? "spirv_vs" : "spirv_ps", 1).c_str()) !=
		       INVALID_FILE_ATTRIBUTES;
	}

	// Drivers hang or crash on a damaged cache file
	static bool Whole(const std::vector<uint32_t> & code) {
		if (code.size() < 5 || code[0] != 0x07230203 || code.back() != 0x00010038) return false;  // OpFunctionEnd
		size_t at = 5;
		while (at < code.size() && code[at] >> 16) at += code[at] >> 16;
		return at == code.size();
	}

	Shader * CreateShader(Stage stage, const std::string & source, uint16_t attributes) override {
		std::wstring cached = ShaderCachePath(source, stage == STAGE_VERTEX ? "spirv_vs" : "spirv_ps", 1);
		std::vector<uint32_t> code;
		if (FILE * f = _wfopen(cached.c_str(), L"rb")) {
			fseek(f, 0, SEEK_END);
			long bytes = ftell(f);
			fseek(f, 0, SEEK_SET);
			if (bytes > 0 && bytes % 4 == 0) code.resize(bytes / 4);
			if (fread(code.data(), 4, code.size(), f) != code.size() || !Whole(code)) code.clear();
			fclose(f);
		}
		if (code.empty()) {
			code = dxc::Spirv(stage, source, true);   // flip y to match D3D's clip space
			if (code.empty()) return nullptr;
			if (FILE * f = _wfopen(cached.c_str(), L"wb")) {
				fwrite(code.data(), 4, code.size(), f);
				fclose(f);
			}
		}
		VkShaderModuleCreateInfo info = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
		info.codeSize = code.size() * 4;
		info.pCode = code.data();
		Shader * shader = new Shader;
		shader->attributes = stage == STAGE_VERTEX ? attributes : 0;
		shader->reads = stage == STAGE_VERTEX && source.find("Texture2D") != std::string::npos;
		if (vkCreateShaderModule(device, &info, nullptr, &shader->module) != VK_SUCCESS) {
			delete shader;
			return nullptr;
		}
		return shader;
	}

	Geometry * CreateGeometry(const float * vertices, UINT stride, UINT vertexCount, const uint32_t * indices,
	                          UINT indexCount) override {
		Geometry * g = new Geometry;
		g->indexCount = indexCount;
		bool wide = vertexCount > 0x10000;
		static std::vector<uint16_t> narrow;
		const void * indexData = indices;
		VkDeviceSize indexBytes = (VkDeviceSize)indexCount * 4;
		if (!wide) {
			narrow.resize(indexCount);
			for (UINT i = 0; i < indexCount; i++) narrow[i] = (uint16_t)indices[i];
			indexData = narrow.data();
			indexBytes = (VkDeviceSize)indexCount * 2;
		}
		g->indexType = wide ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
		if (!AllocateBlock(indexBytes, g->indices)) {
			delete g;
			return nullptr;
		}
		Upload(g->indices.buffer, g->indices.offset, indexData, indexBytes);
		g->firstIndex = (uint32_t)(g->indices.offset / (wide ? 4 : 2));
		VkDeviceSize vertexBytes = (VkDeviceSize)vertexCount * stride;
		if (vertexBytes) {
			// aligned to the stride, so draws can address vertices by number
			if (!AllocateBlock(vertexBytes + stride, g->vertices)) {
				FreeBlock(g->indices);
				delete g;
				return nullptr;
			}
			VkDeviceSize at = (g->vertices.offset + stride - 1) / stride * stride;
			Upload(g->vertices.buffer, at, vertices, vertexBytes);
			g->vertexOffset = (int32_t)(at / stride);
		}
		return g;
	}

	void Release(Geometry * g) override {
		if (g) frame().releasedGeometry.push_back(g);
	}

	// For devices without push descriptors
	VkDescriptorSet DescriptorSet(const Recorded & b) {
		Frame & f = frame();
		if (f.setsUsed == f.sets.size()) {   // out of sets: add another pool
			const uint32_t SETS = 512;
			VkDescriptorPoolSize sizes[] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, SETS * 2 }, { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, SETS * 6 },
			                                 { VK_DESCRIPTOR_TYPE_SAMPLER, SETS * 4 } };
			VkDescriptorPoolCreateInfo pi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
			pi.maxSets = SETS;
			pi.poolSizeCount = 3;
			pi.pPoolSizes = sizes;
			VkDescriptorPool pool;
			VkResult r = vkCreateDescriptorPool(device, &pi, nullptr, &pool);
			if (r != VK_SUCCESS) HostFatal("vulkan: descriptor pool (%d)", (int)r);
			std::vector<VkDescriptorSetLayout> layouts(SETS, setLayout);
			VkDescriptorSetAllocateInfo ai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
			ai.descriptorPool = pool;
			ai.descriptorSetCount = SETS;
			ai.pSetLayouts = layouts.data();
			f.sets.resize(f.sets.size() + SETS);
			r = vkAllocateDescriptorSets(device, &ai, &f.sets[f.setsUsed]);
			if (r != VK_SUCCESS) HostFatal("vulkan: descriptor sets (%d)", (int)r);
		}
		VkDescriptorSet set = f.sets[f.setsUsed++];
		VkWriteDescriptorSet writes[12];
		VkDescriptorImageInfo images[10];
		const uint32_t count = b.more[0] ? 12 : 10;
		for (uint32_t i = 0; i < count; i++) {
			VkWriteDescriptorSet & w = writes[i];
			w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
			w.dstSet = set;
			w.dstBinding = i;
			w.descriptorCount = 1;
			if (i < 2) {
				w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
				w.pBufferInfo = &b.constants[i];
				continue;
			}
			w.descriptorType = i < 6 || i > 9 ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLER;
			images[i - 2] = i < 6 || i > 9 ? VkDescriptorImageInfo{ VK_NULL_HANDLE, i < 6 ? b.views[i - 2] : b.more[i - 10], VK_IMAGE_LAYOUT_GENERAL }
			                      : VkDescriptorImageInfo{ b.samplers[i - 6], VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
			w.pImageInfo = &images[i - 2];
		}
		vkUpdateDescriptorSets(device, count, writes, 0, nullptr);
		return set;
	}

	void Prepare(const Draw * draws, int count) override {
		std::vector<std::pair<const Draw *, VkPipeline *>> wanted;
		for (const Draw * r = draws; r < draws + count; r++) {
			const PipelineKey k = KeyOf(*r);
			if (!dynamicRendering) RenderPassFor(k.targets);   // so that the threads only read them
			auto [at, fresh] = pipelines.try_emplace(k);
			if (fresh) wanted.push_back({ r, &at->second });
		}
		std::atomic<size_t> next{0};
		std::vector<std::thread> threads(std::min<size_t>(std::thread::hardware_concurrency(), wanted.size()));
		for (std::thread & t : threads) t = std::thread([&] {
			for (size_t i; (i = next++) < wanted.size();) *wanted[i].second = Build(*wanted[i].first, KeyOf(*wanted[i].first));
		});
		for (std::thread & t : threads) t.join();
		newPipelines += (unsigned)wanted.size();
	}

	void Submit(const Draw & r) override {
		RECT s = r.scissor;
		s.left = std::max(s.left, (LONG)0);
		s.top = std::max(s.top, (LONG)0);
		s.right = std::min(s.right, (LONG)r.colour->width);
		s.bottom = std::min(s.bottom, (LONG)r.colour->height);
		if (s.right <= s.left || s.bottom <= s.top || (!r.geometry && !r.indexCount)) return;
		VkPipeline pipeline = PipelineFor(r);
		if (!pipeline) return;
		for (Texture * t : r.textures)
			if (t && t->dirty) Resolve(t, r.spent);
		Render(r.colour, r.depth, r.whole);
		for (Texture * t : r.textures) readsOwn |= t == r.colour;
		Cover(s);
		vertexReads |= r.vertexShader->reads;
		Recorded & b = next;
		b.pipeline = pipeline;

		// only constants that changed
		VkDeviceSize alignment = properties.limits.minUniformBufferOffsetAlignment;
		bool vertexNew = !b.constants[0].buffer || (!(r.kept && r.vertexConstants == vertexAt) &&
		                 (r.vertexConstantBytes != vertexConstantBytes || memcmp(r.vertexConstants, lastVertexConstants, r.vertexConstantBytes)));
		bool pixelNew = !b.constants[1].buffer || (!(r.kept && r.pixelConstants == pixelAt) &&
		                (r.pixelConstantBytes != pixelConstantBytes || memcmp(r.pixelConstants, lastPixelConstants, r.pixelConstantBytes)));
		vertexAt = r.kept ? r.vertexConstants : nullptr;
		pixelAt = r.kept ? r.pixelConstants : nullptr;
		if (vertexNew) {
			Slice vc = Stream(r.vertexConstantBytes, alignment);
			memcpy(vc.data, r.vertexConstants, r.vertexConstantBytes);
			b.constants[0] = { vc.buffer, vc.offset, r.vertexConstantBytes };
			vertexConstantBytes = r.vertexConstantBytes <= sizeof lastVertexConstants ? r.vertexConstantBytes : 0;
			memcpy(lastVertexConstants, r.vertexConstants, vertexConstantBytes);
		}
		if (pixelNew) {
			Slice pc = Stream(r.pixelConstantBytes, alignment);
			memcpy(pc.data, r.pixelConstants, r.pixelConstantBytes);
			b.constants[1] = { pc.buffer, pc.offset, r.pixelConstantBytes };
			pixelConstantBytes = r.pixelConstantBytes <= sizeof lastPixelConstants ? r.pixelConstantBytes : 0;
			memcpy(lastPixelConstants, r.pixelConstants, pixelConstantBytes);
		}
		for (uint32_t i = 0; i < 4; i++) {
			b.views[i] = (r.textures[i] ? r.textures[i] : blank)->view;
			// a stage without a texture keeps its sampler
			if (r.textures[i]) {
				if (!samplerFor[i] || memcmp(&r.samplers[i], &samplerOf[i], sizeof(Sampler))) {
					samplerOf[i] = r.samplers[i];
					samplerFor[i] = SamplerFor(r.samplers[i]);
				}
				b.samplers[i] = samplerFor[i];
			} else if (!b.samplers[i]) {
				if (!anySampler) {
					Sampler plain;
					memset(&plain, 0, sizeof plain);
					anySampler = SamplerFor(plain);
				}
				b.samplers[i] = anySampler;
			}
		}
		for (int i = 0; i < 2; i++) b.more[i] = r.more[i] ? r.more[i]->view : VK_NULL_HANDLE;

		b.vertexBuffer = VK_NULL_HANDLE;
		b.vertexOffset = 0;
		if (const Geometry * g = r.geometry) {
			b.vertexBuffer = g->vertices.buffer;
			b.indexBuffer = g->indices.buffer;
			b.indexType = g->indexType;
			b.indexCount = g->indexCount;
			b.firstIndex = g->firstIndex;
			b.vertexOffset = g->vertexOffset;
		} else {
			Slice indices = Stream((VkDeviceSize)r.indexCount * 4, 4);
			memcpy(indices.data, r.indices, (size_t)r.indexCount * 4);
			b.indexBuffer = indices.buffer;
			b.indexType = VK_INDEX_TYPE_UINT32;
			b.indexCount = r.indexCount;
			b.firstIndex = (uint32_t)(indices.offset / 4);
			if (r.vertices && r.stride) {
				// aligned to the stride, to address them by number
				Slice vertices = Stream((VkDeviceSize)r.vertexCount * r.stride, r.stride);
				memcpy(vertices.data, r.vertices, (size_t)r.vertexCount * r.stride);
				b.vertexBuffer = vertices.buffer;
				b.vertexOffset = (int32_t)(vertices.offset / r.stride);
			}
		}
		b.viewport = { r.viewport[0], r.viewport[1], r.viewport[2], r.viewport[3], 0, 1 };
		b.scissor = { { s.left, s.top }, { (uint32_t)(s.right - s.left), (uint32_t)(s.bottom - s.top) } };
		memcpy(b.blendFactor, r.blendFactor, sizeof b.blendFactor);
		b.stencilRef = r.stencilRef;
		Record(b);
	}

	void EndFrame(Texture * back, UINT pictureWidth, UINT pictureHeight) override {
		Resolve(back, 2);
		EndPass();
		acquired = false;
#ifdef __ANDROID__
		if (g_surfaceNew && !HostSpecs()) {   // switch to the window's new surface first
			SubmitCommands();
			vkDeviceWaitIdle(device);
			CreateSwapchain();
			Restart(false);
		}
#endif
		if (swapchain) {
			VkResult r = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, frame().acquired, VK_NULL_HANDLE, &swapIndex);
			if (r == VK_ERROR_OUT_OF_DATE_KHR) {
				SubmitCommands();
				vkDeviceWaitIdle(device);
				CreateSwapchain();
				Restart(false);
				if (swapchain) r = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, frame().acquired, VK_NULL_HANDLE, &swapIndex);
			}
			acquired = swapchain && (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR);
			// recreate it after any failure (a lost surface), or the last picture stays up forever
			if (swapchain && !acquired) needSwapchain = true;
		}
		if (!acquired) {
			SubmitCommands();
			return;
		}
		EndCommands();
		BeginCommands(frame().shows);
		Texture & shown = swapImages[swapIndex];
		VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
		b.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
		b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image = shown.image;
		b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
		// centred in the output size, which the window's buffers are stretched over
		float sx = (float)swapExtent.width / outputWidth, sy = (float)swapExtent.height / outputHeight;
		// scale a supersampled picture down
		UINT width = std::min(pictureWidth, outputWidth), height = std::min(pictureHeight, outputHeight);
		UINT dstX = (outputWidth - width) / 2, dstY = (outputHeight - height) / 2;
		int x = (int)(dstX * sx + 0.5f), y = (int)(dstY * sy + 0.5f), right = (int)((dstX + width) * sx + 0.5f), bottom = (int)((dstY + height) * sy + 0.5f);
		if (x || y || right != (int)swapExtent.width || bottom != (int)swapExtent.height) {
			const float black[4] = { 0, 0, 0, 1 };
			ClearColour(&shown, black, nullptr, 0);
		}
		Picture(&shown, back, true, x, y, right - x, bottom - y);
		EndPass();
		b.srcAccessMask = b.dstAccessMask;
		b.dstAccessMask = 0;
		b.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
		b.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
		SubmitCommands(frame().acquired, rendered[swapIndex]);
	}

	void Present() override {
		if (acquired) {
			VkPresentInfoKHR info = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
			info.waitSemaphoreCount = 1;
			info.pWaitSemaphores = &rendered[swapIndex];
			info.swapchainCount = 1;
			info.pSwapchains = &swapchain;
			info.pImageIndices = &swapIndex;
			VkResult r = vkQueuePresentKHR(queue, &info);
			acquired = false;
#ifdef __ANDROID__
			// returned every frame unless the picture has the screen's rotation
			VkSurfaceCapabilitiesKHR caps;
			if (r == VK_SUBOPTIMAL_KHR && vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps) == VK_SUCCESS && caps.currentTransform == transform)
				r = VK_SUCCESS;
#endif
			if (r != VK_SUCCESS) {
				vkDeviceWaitIdle(device);
				CreateSwapchain();
			}
		} else if (!swapchain || needSwapchain) {
			needSwapchain = false;
			if (swapchain) vkDeviceWaitIdle(device);
			CreateSwapchain();   // after the window was minimised, or an acquire failed
		}
		// the window was resized, and we set the size (CreateSwapchain)
		int windowWidth = 0, windowHeight = 0;
#ifdef __ANDROID__
		const bool windowSized = true;   // unfolding or split screen only returns suboptimal, so compare sizes
#endif
		if (windowSized && swapchain && SDL_GetWindowSizeInPixels(window, &windowWidth, &windowHeight) &&
		    windowWidth > 0 && windowHeight > 0 && ((uint32_t)windowWidth != swapExtent.width || (uint32_t)windowHeight != swapExtent.height)) {
			vkDeviceWaitIdle(device);
			CreateSwapchain();
		}
		// save new pipelines at most every ten seconds
		if (newPipelines && HostSeconds() - cacheSaved > (HostSpecs() ? 1 : 10)) {
			SavePipelineCache();
			newPipelines = 0;
			cacheSaved = HostSeconds();
		}
		frameIndex = (frameIndex + 1) % FRAMES;
		Restart(true);
	}

	void SetVSync(bool on) override {
		if (on == vsync) return;
		vsync = on;
		if (!cb) return;
		SubmitCommands();
		vkDeviceWaitIdle(device);
		CreateSwapchain();
		Restart(false);
	}

	void Resize(UINT width, UINT height) override {
		outputWidth = width;
		outputHeight = height;
		SubmitCommands();
		vkDeviceWaitIdle(device);
		CreateSwapchain();
		Restart(false);
	}

	void SetHdrMetadata(float maxNits, float maxAverageNits) override {
		metaPeak = maxNits;
		metaAverage = maxAverageNits;
		SendHdrMetadata();
	}

	bool SetHdr(bool on) override {
		// in SteamOS's Game Mode SDL never reports HDR, but the surface lists HDR10 only while it is on
		static const bool gamescope = getenv("GAMESCOPE_WAYLAND_DISPLAY");
		bool want = on && colourSpaces && (gamescope || DisplayHdr(window, nullptr, nullptr));
		if (want != hdrWanted) {
			hdrWanted = want;
			Resize(outputWidth, outputHeight);
		}
		return hdr;
	}
};

}  // namespace

Device * CreateVulkan(SDL_Window * window, UINT width, UINT height) {
	Vulkan * v = new Vulkan;
	if (!v->Init(window, width, height)) {
		HostLog("vulkan: not available");
		return nullptr;
	}
	return v;
}

}  // namespace gpu
