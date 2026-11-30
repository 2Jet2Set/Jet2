/* JSRF Decompilation: JSRF/CFullScreenView.cpp
Object 0x0001DA20-0x0001DC1D: the action CFullScreenView (vtable
0x001C4580), the full screen drawing parent of the
text renderer that ActSequence::Init makes. The functions are the destructor,
DrawListDefault, the constructor and the scalar deleting destructor.

Edges. In front is CSysColiManager (CSysColiManager.cpp), a class without a
vtable that ends with MakeObject at 0x1DA1B; its functions have no EH
handler, while the three here have (0x00186C68 for the destructor, 0x00186C88
for the constructor). The vtable 0x001C4580 is stored by the destructor, the
constructor and the scalar deleting destructor at 0x1DC00, which is the last
function: 0x1DC20 is CSysExitNameRegionManager::AddRegion, whose own
vtable (0x001C45C0) is stored only by the scalar deleting destructor at
0x1DDE0 (ExitNameRegionManager.cpp).

The constructor comes after DrawListDefault in the image although it is the
first function that stores the vtable: VC7 emits it behind the rest of the
object, so it is defined first here (as in MissionOverlay.cpp). The slots
other than the destructor and DrawListDefault are shared bodies.
*/

#include <string.h>
#include "Action.hpp"
#include "LightStack.hpp"
#include "CFullScreenView.hpp"
#include "CLensFlare.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// Address: 0x0001DAF0
// Status: matching
// Defined first, see the unit header. Sets the camera (eye at the origin,
// looking at (0, 0, 3000)) and the full screen, and the default light (white,
// pointing along z, no fog) that the object's children are drawn with.
CFullScreenView::CFullScreenView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	LightSettings light;
	memset(&light, 0, sizeof(light));
	this->unknown0x44[0] = 0.0f;
	this->unknown0x44[1] = 0.0f;
	this->unknown0x44[2] = 0.0f;
	this->unknown0x5C[0] = 0.0f;
	this->unknown0x5C[1] = 0.0f;
	this->unknown0x5C[2] = 3000.0f;
	this->m_Viewport.x1 = 0;
	this->m_Viewport.y1 = 0;
	this->m_Viewport.x2 = 640;
	this->m_Viewport.y2 = 480;
	this->m_dwZSort = 0xF;
	this->unknown = 0;
	light.lightDirection1.x = 0.0f;
	light.lightDirection1.y = 0.0f;
	light.lightDirection1.z = 1.0f;
	light.fogEnable = FALSE;
	light.lightColour = 0xFFFFFF;
	light.ambient = 0;
	g_lightStack.SetBasePart(&light);
	g_lightStack.SetPart(&light);
	g_lightStack.ApplyPartLights(FALSE);
}

// Address: 0x0001DA20
// Status: matching
// Deletes the child it made, if any (its id is kept at 0x98).
CFullScreenView::~CFullScreenView() {
	if (this->unknown != eACTID_ACTSEQUENCE) {
		CActBase * action = g_lpActMan->GetAction((eACTID)this->unknown);
		if (action != NULL) {
			action->SetDelete(action);
			action->SetDeleteChild(action->m_lpChild);
		}
	}
}

// Address: 0x0001DAA0
// Status: matching
// The viewport of the object, the projection, the camera, then the children.
void CFullScreenView::DrawListDefault(unsigned phase) {
	g_pMGameGLInterface->setViewport(&this->m_Viewport);
	g_pMGameGLInterface->SetProjection(0x3555, 1.0f, 4000.0f);
	LookAt(this->unknown0x44, this->unknown0x5C, 0);
	g_lpActMan->DrawChildren();
}

// Address: 0x0001DC00
// Status: matching
// CFullScreenView::`scalar_deleting_destructor', generated with the
// constructor.
