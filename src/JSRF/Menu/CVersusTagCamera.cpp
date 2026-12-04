/* JSRF Decompilation: JSRF/Menu/CVersusTagCamera.cpp
Object 0x00135130-0x001362FF: the camera CVersusTagCamera (vtable 0x001DE938, action 0x1DE6, made by the
constructor of CVersusTagSelect) and the middle part of CVersusTagSelect (VersusTagSelectStart.hpp): the rows of
the tag lists, the input of the players, the name of the save of a tag and the reading of the tags
from the memory units and the hard disk.
*/

#include <string.h>
#include "CVersusTagCamera.hpp"

// Layout: stand-in (a macro nothing uses)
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
// Layout: stand-in (five words: a rectangle and one more word, typed as neither)
DWORD g_screenRect_MAYBE[5] = {
	0, 0, 0x280, 0x1e0, 0
};
