/* JSRF Decompilation: JSRF/CWeightedProgress_MAYBE.hpp
Types of the object at 0x00040540 (provisional name until evidence names the
object): two Progress classes that draw a model with the vertex and pixel
shader contexts of CMusashi, CWeightedProgress_MAYBE and CLayeredProgress_MAYBE. Both are created
by the file manager (ReadEnemyModels, FileManager::ParsePlayerDat,
parseEventDatModels).

The classes whose names are unk_<address> take the
address of the vtable. Their destructors are implicit: the scalar
deleting destructor 0x0003E210 is shared by both and lies in another object.
*/

#ifndef CWEIGHTEDPROGRESS_MAYBE_HPP
#define CWEIGHTEDPROGRESS_MAYBE_HPP

#include "RacePathManager.hpp" // Progress, g_lighting, g_texIndexPerStage and friends
#include <xtl.h>

extern UINT g_objectCount;
extern DWORD g_textureOps[4];

// A Progress with two sets of five values for the vertex shader (vtable
// 0x001CA5A8, 0xA0 bytes)
struct CWeightedProgress_MAYBE : Progress {
	float passScale_MAYBE[5]; // constant 0 of the vertex shader, per pass
	float passBias_MAYBE[5];  // constant 2 of the vertex shader, per pass
	DWORD stage2Key;     // texture key of stage 2

	CWeightedProgress_MAYBE();

	virtual void Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes);
	virtual void Draw(Motion * anim, float frame);
	virtual void DrawAt(Progress * other);

	void CreateMesh(CMGameGL * gl, ProgressNode * node, ProgressMesh * mesh);
	void DrawPartsWithMatrices(ProgressMatrix * matrices);
	void DrawPartsByMaterial(ProgressMatrix * matrices);
};

// A Progress with a second texture and two constants (vtable 0x001CA5CC, 0x8C
// bytes)
struct CLayeredProgress_MAYBE : Progress {
	DWORD constantW0_MAYBE; // w of pixel constant 0
	DWORD constantW1_MAYBE; // w of pixel constant 1
	DWORD extraY_MAYBE;
	DWORD extraW_MAYBE;
	DWORD stage23Key;    // texture key of stage 2 and 3
	DWORD stage3Mode_MAYBE; // 1 uses stage 3

	CLayeredProgress_MAYBE();

	virtual void Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes);
	virtual void Draw(Motion * anim, float frame);
	virtual void DrawAt(Progress * other);

	void DrawPartsWithMatrices(ProgressMatrix * matrices, Progress * other);
	void DrawPartsByMaterial(ProgressMatrix * matrices, Progress * other);
};

#endif
