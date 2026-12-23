// Snow on the stage, trails through it and falling snow (snow.cpp). jsrf.ini "snow=1".
#pragma once
#include <string>
#include <vector>
#include "gpu.h"

// The snow word of a pixel key
enum : uint32_t {
	SNOW_COVER = 1,    // snow lies on it
	SNOW_RAISE = 2,    // raised by the snow's depth
	SNOW_SKY = 4,
	SNOW_HAZE = 8,     // falling snow in front of it
	SNOW_ADDED = 16,   // same, for additive draws
	SNOW_TIMES = 32,   // same, for multiplied draws
	SNOW_DUST = 64,    // a light dusting, on moving things
	SNOW_SHADE = 128   // the full-screen shadow quad, which keeps the sky's light
};

constexpr int SNOW_CONSTANTS = 17;
constexpr float SNOW_NEAR = 200;   // snow is raised up to this far from the camera

// Converts a pixel to a world position
struct SnowScreen {
	float viewport[4], target[2], host[2];   // the game's viewport, the target's size, and that in pixels
	float wide, shift;
	float x, y, w;                           // from the projection
	float farDepth, nearDepth;               // depth = farDepth + nearDepth / w
	bool operator==(const SnowScreen &) const = default;
};

extern "C" int HostSnow(void);   // whether it's on
void SnowFrame();       // before a frame's first draw
void SnowDrawn();       // after its last
bool SnowReady();       // on, with the stage and view known
const float * SnowEye();
const float * SnowConstants(const SnowScreen & screen);
void SnowTextures(gpu::Draw & draw);
UINT SnowSort(const float * vertices, UINT width, std::vector<uint32_t> & triangles);   // puts walls first and returns how
																						// many indices they use
void SnowFall(gpu::Texture * colour, gpu::Texture * depth, const SnowScreen & screen);

extern const char * const SNOW_CONSTANTS_SOURCE;
extern const char * const SNOW_FUNCTIONS_SOURCE;
std::string SnowStartSource(uint32_t word);
std::string SnowTexelSource(uint32_t word);
std::string SnowEndSource(uint32_t word);
