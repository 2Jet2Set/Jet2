/* JSRF Decompilation: JSRF/CVersusCamera.cpp
Object 0x00137390-0x0013756F: the action CVersusCamera (vtable 0x001DE9E0; the exception handler
0x0018A2D8 serves its constructor).

Evidence for the edges. 0x00137390 is the destructor of a class (a store of the vtable and a
jump to ~CActBase), followed by DrawListDefault (slot 3), the setup member 0x00137470, the
constructor 0x001374F0 (which calls it) and the scalar deleting destructor 0x00137550 (slot 0).
The function before (0x00137250) is a member of CVersusTagSelect and the one after (0x00137570) is
the constructor of CVersusMenu.
*/

#include "CVersusCamera.hpp"
#include "LightStack.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// Address: 0x001374F0
// Status: matching
CVersusCamera::CVersusCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->ResetView();
}

// 0x00137550 is the scalar deleting destructor (slot 0), generated here.

// Address: 0x00137390
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CVersusCamera::~CVersusCamera() {
}

// Address: 0x001373A0
// Status: matching
// Sets the viewport and the projection and the camera of the menu, resets the light, then draws the children.
void CVersusCamera::DrawListDefault(unsigned drawPass_MAYBE) {
	g_pMGameGLInterface->setViewport(&g_menuViewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	LookAt(this->from, this->to, 0);
	g_lightStack.LoadLightSettings((D3DVECTOR *)this->to);
	LightSettings part;
	g_lightStack.CopyDefaultPart(&part);
	part.diffuseVertexData2 = 0xFFFFFF;
	part.diffuseVertexData1 = 0xFFFFFF;
	part.lightDirection1.x = 1.0f;
	part.lightDirection1.y = -0.6f;
	part.lightDirection1.z = 0.6f;
	part.fogEnable = 0;
	part.lightColour = 0xFFFFFF;
	part.ambient = 0x8C8C8C;
	g_lightStack.SetPart(&part);
	g_lightStack.ApplyPartLights(0);
	g_lpActMan->DrawChildren();
}

// Address: 0x00137470
// Status: matching
// Puts the camera at the origin looking at (0, 0, 3000) and sets the viewport and the projection.
void CVersusCamera::ResetView() {
	this->from[0] = 0.0f;
	this->from[1] = 0.0f;
	this->from[2] = 0.0f;
	this->to[0] = 0.0f;
	this->to[1] = 0.0f;
	this->to[2] = 3000.0f;
	g_pMGameGLInterface->setViewport(&g_menuViewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	LookAt(this->from, this->to, 0);
}

// Address: 0x00137550
// Status: matching
// CVersusCamera::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0022CAF8
D3DRECT g_menuViewport = { 0, 0, 0x280, 0x1e0 };


// Address: 0x0022CB08
DWORD g_menuViewportCopy_MAYBE[4] = {
	0, 0, 0x280, 0x1e0
};
