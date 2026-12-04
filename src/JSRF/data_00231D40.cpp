/* JSRF Decompilation: JSRF/data_00231D40.cpp
Data only: globals of one object whose code is not known, in .bss between CPlayer's and CParticleSystem's
(docs/layout.md, "Data inside an object"). Written with explicit zeros, which keep definition order (docs/layout.md,
"`.bss` and commons"). The scratch pad is aligned to 32, and the linker starts the whole of .bss on the largest
alignment of any object's .bss in it: that puts the first of .bss, g_lpActMan, at 0x22FCE0.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)
#include "Files/SaveData.hpp"
#include "CMusashi.hpp"
#include "../MUSASHI/CDrawFactory.hpp"
#include "../MUSASHI/CMGameGL.hpp"

struct IInputManager;
struct CMGameGLFont;
struct CMGameGL;
struct GraphicsCOMChild;
struct CDrawFactory;
struct CQuadBatch;
struct CMusashi;
struct CQuadBuffer;

// Address: 0x00231D40
__declspec(align(32)) ScratchPad g_scratchPad = { 0 };

// Address: 0x00251D40
UINT g_objectCount = 0;

// Address: 0x00251D44
DWORD g_textureOps[4] = { 0 };

// Address: 0x00251D54
int g_texIndexPerStage[4] = { 0 };

// Address: 0x00251D64
IInputManager * g_inputManager = 0;

// Address: 0x00251D68
CMGameGLFont * g_lpTimesNewRoman = 0;

// Address: 0x00251D6C
CMGameGL * g_pMGameGLInterface = 0;

// Address: 0x00251D70
GraphicsCOMChild * g_graphicsCOMChild = 0;

// Address: 0x00251D74
CDrawFactory * g_drawFactory = 0;

// Address: 0x00251D78
CQuadBatch * g_quadBatch = 0;

// Address: 0x00251D7C
CMusashi * g_lpMusashi = 0;

// Address: 0x00251D80
DWORD g_specularEnable = 0;

// Address: 0x00251D84
BOOL g_fogEnable = 0;

// Address: 0x00251D88
int g_texIndex = 0;

// Address: 0x00251D8C
// Layout: stand-in (0x20 bytes of the original's .bss that no code reads, between g_texIndex and g_effectQuads)
BYTE g_spareBuffer_MAYBE[0x20] = { 0 };

// Address: 0x00251DAC
CQuadBuffer * g_effectQuads = 0;
