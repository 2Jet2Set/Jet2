// Snow (snow.cpp): what lies on the stage, what was skated through it and what falls. jsrf.ini's snow=1.
#pragma once
#include <string>
#include <vector>
#include "gpu.h"

// A pixel key's snow word: what a draw's shader does
enum : uint32_t {
	SNOW_COVER = 1,    // it lies on it
	SNOW_RAISE = 2,    // as high as it is deep
	SNOW_SKY = 4,
	SNOW_HAZE = 8,     // the falling snow between it and the eye
	SNOW_ADDED = 16,   // that of what is added to the picture
	SNOW_TIMES = 32,   // or multiplied with it
	SNOW_DUST = 64,    // a little of it, on what moves
	SNOW_SHADE = 128   // the shadows' quad over the screen: the light of the sky is left in them
};

constexpr int SNOW_CONSTANTS = 17;
constexpr float SNOW_NEAR = 200;   // how far from the camera the snow is raised

// How the scene lies on its target: a pixel's place in the world is made from it
struct SnowScreen {
	float viewport[4], target[2], host[2];   // the guest's, its target's size, that in pixels
	float wide, shift;
	float x, y, w;                           // of the projection
	float farDepth, nearDepth;               // the depth is farDepth + nearDepth / w
	bool operator==(const SnowScreen &) const = default;
};

extern "C" int HostSnow(void);   // it is on
void SnowFrame();       // before a frame's first draw
void SnowDrawn();       // after its last
bool SnowReady();       // it is on, and the stage and the view are known
const float * SnowEye();
const float * SnowConstants(const SnowScreen & screen);
void SnowTextures(gpu::Draw & draw);
UINT SnowSort(const float * vertices, UINT width, std::vector<uint32_t> & triangles);   // walls first; how many of the indices are of those
void SnowFall(gpu::Texture * colour, gpu::Texture * depth, const SnowScreen & screen);

extern const char * const SNOW_CONSTANTS_SOURCE;
extern const char * const SNOW_FUNCTIONS_SOURCE;
std::string SnowStartSource(uint32_t word);
std::string SnowTexelSource(uint32_t word);
std::string SnowEndSource(uint32_t word);
