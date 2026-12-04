/* JSRF Decompilation: JSRF/CMusashi.hpp
The game's holder of MUSASHI's objects (g_lpMusashi, 0x59C bytes): the pads, the shaders the model drawing code
creates (CreateShaders, SkinShaders), the two vectors of the light the model code projects, and a vertex buffer. */

#ifndef CMUSASHI_HPP
#define CMUSASHI_HPP

#include <xtl.h>
#include "Input/PadState.hpp"
#include "../MUSASHI/MMatrix.hpp"

struct CVertexShader;
struct CPixelShader;
struct CVertexBuffer;

struct CMusashi {
	UINT           window;                // Init's second argument, the window
	UINT *         instance;              // Init's first argument, passed to CreateInputManager
	UINT           deviceCount;           // the number of devices, from the manager's slot 5
	UINT           objectCount;           // the number of its objects
	PadState   controllers[4];        // 0x14, 0xB0 bytes each
	DWORD          connectedMask;         // 0x2D4, XGetDevices(gamepad)
	// The vertex shaders; rows are indexed by Progress::+0x18, columns by pass
	CVertexShader * progressShaders[4][9];       // Progress
	CVertexShader * progressScaledShaders[4];          // for Progress::DrawSecondBufferScaled
	CVertexShader * bigShaders[2][9];       // CGizaProgress_MAYBE, two rows
	CVertexShader * secondTextureShaders[4][9];       // CLayeredProgress_MAYBE
	CVertexShader * secondTextureScaledShaders[4];          // for Progress::DrawSecondBufferScaled of CLayeredProgress_MAYBE's mode 5 passes
	CVertexShader * weightedShaders[4][9];       // CWeightedProgress_MAYBE
	CVertexShader * weightedScaledShaders[4];          // for Progress::DrawSecondBufferScaled of the other passes
	CVertexShader * skinShaders[4];          // RacePathManager
	// Layout: stand-in (16 bytes of the object held as a byte array named by offset; what they are is not known)
	BYTE           pad_0x510[0x520 - 0x510];
	CVertexShader * plainShaders_MAYBE[9];
	CVertexShader * batchShader;
	CVertexShader * listShader_MAYBE;
	CPixelShader * pixelShaders[11];                // 0-3 of CLayeredProgress_MAYBE, 4-7 of CWeightedProgress_MAYBE, 9 the boost, 10 the stage glow
	D3DVECTOR4     billboardAxisA_MAYBE;            // the axes of draw table 5, pass 6
	D3DVECTOR4     billboardAxisB_MAYBE;
	CVertexBuffer * buffer;                         // 0x598

	CMusashi();
	virtual ~CMusashi();

	int CreateControllerManager();
	void ReadControllers();
	int Init(UINT * instance, UINT window);
	// Creates the shaders of the model drawing code (JSRF/RacePathManager)
	void CreateShaders();
};
extern CMusashi * g_lpMusashi;

#endif
