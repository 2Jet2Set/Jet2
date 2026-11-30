/* JSRF Decompilation: JSRF/GraffitiCamera.cpp
Object 0x00120170-0x00120417: the action CGraffitiCamera (vtable 0x001D90D0; the exception handler
0x0018A198 serves its constructor), in original address order: the destructor (a store of the vtable
and a jump to the base destructor), the draw method DrawListDefault (slot 3), SetFarViewCamera (puts the
camera on the z axis), the constructor and the scalar deleting destructor (slot 0).

Edge evidence. The unit before is the menu page CSaveSettingsPage_MAYBE (its draw method ends at 0x0012016E);
this one opens with the destructor (it stores the vtable 0x001D90D0, as the constructor does at
0x001203AC). The constructor comes after the methods in the original, and the scalar deleting
destructor (0x00120400, in the vtable) after the constructor. The next unit starts at 0x00120420
with a function of CGraffitiTagBoard (its constructor is 0x001216F0), which none of these call.
*/

#include "GraffitiCamera.hpp"
#include "LightStack.hpp"
#include "../MUSASHI/CMGameGL.hpp"

extern D3DRECT g_graffitiViewport;

// Address: 0x00120370
// Status: matching
CGraffitiCamera::CGraffitiCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->SetFarViewCamera();
	this->farEye_MAYBE.x = 0.0f;
	this->farEye_MAYBE.y = 0.0f;
	this->farEye_MAYBE.z = 3001.0f;
	this->farTarget_MAYBE.x = 0.0f;
	this->farTarget_MAYBE.y = 0.0f;
	this->farTarget_MAYBE.z = 3000.0f;
}

// Address: 0x00120170
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CGraffitiCamera::~CGraffitiCamera() {
}

// Address: 0x00120180
// Status: matching
// LookAt is written in each projection arm: VC7 assigns this/target/menu to
// esi/edi/ebx before merging the common calls. One source call after the
// if/else instead rotates these registers despite the same final call order.
// Sets the lights and the projection for the view of the graffiti menu (the nearer one in its states 4 and
// 8), puts the camera on its eye and draws the children.
void CGraffitiCamera::DrawListDefault(unsigned phase) {
	CGraffitiMenuView * menu = (CGraffitiMenuView *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	D3DVECTOR * target = &this->target;
	g_lightStack.LoadLightSettings(target);
	LightSettings light;
	g_lightStack.CopyDefaultPart(&light);
	light.fogEnable = FALSE;
	light.diffuseVertexData2 = 0xFFFFFF;
	light.diffuseVertexData1 = 0xFFFFFF;
	if (menu->state == 4 || menu->state == 8) {
		light.lightColour = 0xFFFFFF;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.ambient = 0x644600;
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		g_pMGameGLInterface->setViewport(&g_graffitiViewport);
		g_pMGameGLInterface->SetProjection(0x2D8, 1.0f, 4000.0f);
		LookAt(&this->eye.x, &target->x, 0);
	} else {
		light.lightColour = 0xFFFFFF;
		light.lightDirection1.x = 1.0f;
		light.lightDirection1.y = -0.75f;
		light.lightDirection1.z = 0.3f;
		light.ambient = 0x4D5E89;
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		g_pMGameGLInterface->setViewport(&g_graffitiViewport);
		g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
		LookAt(&this->eye.x, &target->x, 0);
	}
	g_lpActMan->DrawChildren();
}

// Address: 0x001202E0
// Status: matching
// Puts the camera at the origin looking along the z axis, and sets the projection of the far view.
void CGraffitiCamera::SetFarViewCamera() {
	g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	this->eye.x = 0.0f;
	this->eye.y = 0.0f;
	this->eye.z = 0.0f;
	this->target.x = 0.0f;
	this->target.y = 0.0f;
	this->target.z = 3000.0f;
	g_pMGameGLInterface->setViewport(&g_graffitiViewport);
	g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
	LookAt(&this->eye.x, &this->target.x, 0);
}

// Address: 0x00120400
// Status: matching
// CGraffitiCamera::`scalar_deleting_destructor', generated with the vtable.

extern D3DRECT g_graffitiViewport;


extern DWORD g_viewportTable_MAYBE[9];
