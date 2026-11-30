/* JSRF Decompilation: JSRF/Player/Motion.hpp
An animation of a model (a motion: FileGet kind 3); KeyframeAnimation poses and draws the mesh trees of Progress with it. */

#ifndef MOTION_HPP
#define MOTION_HPP

#include <xtl.h>

// Three 16-bit angles (0x10000 is a turn)
struct AngleTriple {
	short x;
	short y;
	short z;
};

// The keys of one bone (0x10 bytes): the channels that are present and
// one array per channel with an element per frame
struct BoneKeys {
	DWORD       channels;    // 0x00, eANIMCHANNEL bits
	D3DVECTOR * translation; // 0x04
	AngleTriple * rotation;  // 0x08
	D3DVECTOR * scale;       // 0x0C
};

// An animation (made by AllocAnimation): the keys of every bone
struct Motion {
	BYTE          channels; // 0x00, all channels in use (0x15)
	BYTE          bones;    // 0x01
	short         frames;   // 0x02
	BoneKeys * keys;    // 0x04, one per bone, then the arrays
};

#endif
