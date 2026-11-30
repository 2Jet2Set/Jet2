/* JSRF Decompilation: MUSASHI/PaddedVector.hpp
A vector with a word after it: the locals that hold vectors in the mesh code of MUSASHI and the effect functions of
the game take 16 bytes (the last word is never used). */

#ifndef PADDEDVECTOR_HPP
#define PADDEDVECTOR_HPP

struct PaddedVector : D3DVECTOR {
	float unused_0x0C;
};

#endif
