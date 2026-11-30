/* JSRF Decompilation: JSRF/CVersusTagCamera.cpp
Object 0x00135130-0x001362FF: the camera CVersusTagCamera (vtable 0x001DE938, action 0x1DE6, made by the
constructor of CVersusTagSelect) and the middle part of CVersusTagSelect (VersusTagSelectStart.hpp): the rows of
the tag lists, the input of the players, the name of the save of a tag and the reading of the tags
from the memory units and the hard disk.

Evidence for the edges. The start is argued in VersusTagSelectStart.cpp (forward calls from 0x001346F0,
0x00134B30 and 0x00134F00). The end: 0x001358B0 calls 0x00136350 and 0x00136270 calls 0x00136550 and
0x00136580 (plain call instructions in the XBE, plain member calls in the source), so an edge lies
in 0x00136270-0x00136350. The edge is put at 0x00136300 (as tools/objects.py does): 0x00136300
(called from 0x00134970, it calls 0x00136070) matches in either object, so the bytes do not decide
between 0x00136300 and 0x00136350.
The handler of the constructor of CVersusCamera (0x001374F0) has a copy of the ~CDrawBase block of
the camera's constructor 0x00135290, so they are in different objects: the same edge satisfies it
(tools/objects.py puts that cut at 0x00135310 only because it places EH-block cuts before
forward-call cuts). The order of the private .data/.bss globals resets at 0x00135DF0, 0x00136C30
and 0x00136E90 (a weak signal: the order of definitions, not of functions); no call needs an edge
there.
*/

#include <string.h>
#include "CVersusTagCamera.hpp"

#define SOUND(menu) ((CCharacterGrid *)(menu))

// Address: 0x00135290
// Status: matching
CVersusTagCamera::CVersusTagCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->InitView();
}

// Address: 0x00135130
// Status: matching
CVersusTagCamera::~CVersusTagCamera() {
}

// Address: 0x00135140
// Status: matching
// Slot 3. Draws the children of the action with the camera fixed on the tags: a light from the
// right (1, -0.6, 0.6) and a grey ambient.
void CVersusTagCamera::DrawListDefault(unsigned phase) {
	g_pMGameGLInterface->setViewport(&g_versusViewport);
	g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
	LookAt(this->eye, this->target, 0);
	g_lightStack.LoadLightSettings((D3DVECTOR *)this->target);
	LightSettings part;
	g_lightStack.CopyDefaultPart(&part);
	part.fogEnable = 0;
	part.diffuseVertexData2 = 0xFFFFFF;
	part.diffuseVertexData1 = 0xFFFFFF;
	part.lightDirection1.x = 1.0f;
	part.lightDirection1.y = -0.6f;
	part.lightDirection1.z = 0.6f;
	part.lightColour = 0xFFFFFF;
	part.ambient = 0x8C8C8C;
	g_lightStack.SetPart(&part);
	g_lightStack.ApplyPartLights(0);
	g_lpActMan->DrawChildren();
}

// Address: 0x00135210
// Status: matching
// Puts the camera at the origin looking along z (target 3000 away), sets the viewport and the
// projection (0x18E3, 1.0, 20000.0) and builds the view.
void CVersusTagCamera::InitView() {
	this->eye[0] = 0.0f;
	this->eye[1] = 0.0f;
	this->eye[2] = 0.0f;
	this->target[0] = 0.0f;
	this->target[1] = 0.0f;
	this->target[2] = 3000.0f;
	g_pMGameGLInterface->setViewport(&g_versusViewport);
	g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
	LookAt(this->eye, this->target, 0);
}

// Address: 0x001352F0
// Status: matching
// CVersusTagCamera::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0022C6F4
D3DRECT g_versusViewport = { 0, 0, 0x280, 0x1e0 };

// Address: 0x0022C704
DWORD g_screenRect_MAYBE[5] = {
	0, 0, 0x280, 0x1e0, 0
};
