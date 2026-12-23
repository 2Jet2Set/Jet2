// Places the mixer's 3D sounds and the game's six speaker channels for the current output (host/spatial.cpp)
#pragma once

namespace spatial {

constexpr int MAX_CHANNELS = 8, FRAME = 32;    // FRAME: samples in the mixer's frame
constexpr int TAPS = 48, LINE = 80;            // head filter taps (host/hrtf.h), and samples a source keeps for them

enum Output {
	STEREO,       // panned between two speakers
	HEADPHONES,   // a head filter per ear
	FIVE_ONE,     // panned between the two nearest speakers
	SEVEN_ONE
};
int Channels(Output output);
const char * Name(Output output);   // "Headphones", "5.1"

// Only for the mixer's thread
void Configure(Output output);
Output Current();

// What a sound keeps between frames. Set generation to 0 when a voice starts.
struct Source {
	unsigned generation = 0;
	float vector[3] = {};          // smoothed direction
	float gains[MAX_CHANNELS] = {};
	float line[LINE + FRAME] = {};
	float filters[2][TAPS] = {};
	int delays[2] = {};
};

// Adds a frame of a sound to out. where is its direction from the listener (right, up, ahead), of length 1 or shorter
// for a near sound.
void Render(Source & source, const float * in, const float where[3], float out[MAX_CHANNELS][FRAME]);

// Adds a frame of the game's six channels: front left and right, centre, LFE, surround left and right
void Bed(const float speakers[6][FRAME], float out[MAX_CHANNELS][FRAME]);

}
