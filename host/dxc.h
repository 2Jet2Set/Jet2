// Compiles device.cpp's HLSL shaders to SPIR-V with Microsoft's DirectX Shader Compiler
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "gpu.h"

namespace dxc {

bool Load();   // false (logged) if the library isn't next to the program
// Bindings: b0-b1 at 0-1, t0-t3 at 2-5, s0-s3 at 6-9. flip inverts a vertex shader's y for Vulkan. Empty on failure
// (logged).
std::vector<uint32_t> Spirv(gpu::Stage stage, const std::string & source, bool flip);

}
