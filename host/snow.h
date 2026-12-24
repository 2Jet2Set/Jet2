// Snow on the stage and falling snow (snow.cpp). jsrf.ini "snow": 1 is low, 2 is high, with depth and trails.
// Low adds nothing to a pixel: the triangles snow lies on are drawn with a snow texture instead of their own.
#pragma once
#include <string>
#include <vector>
#include "gpu.h"

enum { SNOW_OFF, SNOW_LOW, SNOW_HIGH };

// The snow word of a pixel key
enum : uint32_t {
	SNOW_COVER = 1,    // snow lies on it
	SNOW_RAISE = 2,    // drawn as high as the snow is deep. Its depth stays the ground's: what stands in it is cut off (SNOW_DUST).
	SNOW_SKY = 4,
	SNOW_HAZE = 8,     // falling snow in front of it
	SNOW_ADDED = 16,   // same, for additive draws
	SNOW_TIMES = 32,   // same, for multiplied draws
	SNOW_DUST = 64,    // a moving thing: a light dusting with SNOW_COVER, and cut off below the snow it stands in
	SNOW_SHADE = 128,  // the full-screen shadow quad, which keeps the sky's light. From here on nothing of snow.cpp's is read.
	SNOW_LOW_COVER = 256,   // low: white, whatever the stage's light
	SNOW_LOW_SKY = 512      // low: overcast
};

constexpr int SNOW_CONSTANTS = 16;
constexpr float SNOW_NEAR = 200;   // snow is raised up to this far from the camera

// Converts a pixel to a world position
struct SnowScreen {
	float viewport[4], target[2], host[2];   // the game's viewport, the target's size, and that in pixels
	float wide, shift;
	float x, y, w;                           // from the projection
	float farDepth, nearDepth;               // depth = farDepth + nearDepth / w
	bool operator==(const SnowScreen &) const = default;
};

extern "C" int HostSnow(void);   // SNOW_OFF, SNOW_LOW or SNOW_HIGH
void SnowFrame();       // before a frame's first draw
void SnowDrawn();       // after its last
bool SnowReady();       // on, with the stage and view known
float SnowShadows();   // moves the shadows' volumes away so they meet the ground where its snow is drawn: what to scale their depth by
unsigned SnowKept();    // how kept geometry is sorted: 0 as it is, 1 walls first (SnowSort), above a map of low's (SnowLies)
gpu::Texture * SnowCover();   // low's texture
const float * SnowEye();
const float * SnowConstants(const SnowScreen & screen);
void SnowTextures(gpu::Draw & draw, bool more);   // more: in t4 and t5, for a draw with textures of its own in t2 and t3
UINT SnowSort(const float * vertices, UINT width, std::vector<uint32_t> & triangles);   // puts walls first and returns how
																						// many indices they use
// low: puts the triangles snow lies on last, cut finer at roofs' edges, and returns how many indices the others use
// moves: it isn't part of the stage, so roofs aren't looked at here but in SnowOpen
UINT SnowLies(const float * worldView, std::vector<float> & vertices, UINT width, std::vector<uint32_t> & triangles, bool & moves);
bool SnowOpen(const float * worldView);   // no roof is over where it stands
void SnowFall(gpu::Texture * colour, gpu::Texture * depth, const SnowScreen & screen);

extern const char * const SNOW_CONSTANTS_SOURCE;
std::string SnowFunctionsSource(bool more);
std::string SnowStartSource(uint32_t word);
std::string SnowToneSource(const char * colour, bool sky);
std::string SnowTexelSource(uint32_t word);
std::string SnowEndSource(uint32_t word);
