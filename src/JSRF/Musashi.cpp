/* JSRF Decompilation: JSRF/Musashi.cpp
Object 0x0005F180-0x0005F6AF (provisional name): CMusashi, the host of the
MUSASHI graphics library and of the input manager.

Init and ReadControllers are defined ahead of the two helpers they call
(CreateControllerManager and MGameGL_Initialize), so they come out last,
behind the scalar deleting destructor.

Object edges. 0x0005F0F0 (floor/rint helper, called from Progress code at
0x47988) ends at 0x0005F17C with nothing between it and the CMusashi
constructor; it belongs with the keyframe system before it (0x0005D3B0-), not to
this object. The CMusashi vtable (0x001CAF70, one slot: the scalar deleting
destructor 0x0005F330) is followed in .rdata by the font path string 0x001CAF74
that Init uses. The effects (CParticleSystem.cpp) follow: their first functions
call nothing and come out at once, which this object's waiting functions
would not allow in one object.

Init writes the mapped buffer pointer into a stack slot that the compiler
shares with the dead parameter window (VC7 reuses dead parameter slots for
spilled locals), so the source has an ordinary local `float * data`.
*/

#include "Musashi.hpp"
#include "CMusashi.hpp"

extern CMGameGL * g_pMGameGLInterface;
extern CDrawFactory * g_drawFactory;
extern CQuadBatch * g_quadBatch;

// Address: 0x0005F180
// Status: matching
CMusashi::CMusashi() {
	g_pMGameGLInterface = NULL;
	g_drawFactory = NULL;
	g_quadBatch = NULL;
	g_lpTimesNewRoman = NULL;
	g_inputManager = NULL;
	g_graphicsCOMChild = NULL;
	g_soundCOM_MAYBE = NULL;
	this->deviceCount = 0;
	this->objectCount = 0;
	this->connectedMask = 0;
}

// Address: 0x0005F1D0
// Status: matching
CMusashi::~CMusashi() {
	ShutdownAdx();
	if (g_soundCOM_MAYBE) {
		while (g_soundCOM_MAYBE->Release()) {}
		g_soundCOM_MAYBE = NULL;
	}
	if (g_drawFactory) {
		while (g_drawFactory->Release()) {}
		g_drawFactory = NULL;
	}
	if (g_pMGameGLInterface) {
		while (g_pMGameGLInterface->Release()) {}
		g_pMGameGLInterface = NULL;
	}
	MMatrix_Uninitialize();
	UninitializeSinCos();
}

// Address: 0x0005F350
// Status: matching
int CMusashi::Init(UINT * instance, UINT window) {
	this->window = window;
	this->instance = instance;
	HRESULT res;
	float * data;
	int ret = MMath_Initialize();
	if (ret >= 0 && (res = MMatrix_Initialize(0x10)) >= 0) {
		MGLCLASS settings;
		memset(&settings, 0, sizeof(settings));
		settings.multiSampleType = 0;
		settings.size = 0x38;
		settings.window = window;
		settings.width = 640;
		settings.height = 480;
		settings.colorBits = 16;
		settings.backBufferCount = 2;
		settings.depthEnabled = 1;
		settings.stencilBuffer = 1;
		settings.vsync = 1;
		settings.textureSlots = 500;
		settings.materialCount = 0x1000;
		settings.m_MMath = MMath_ExportLibrary();
		settings.m_MMatrix = MMatrix_ExportLibrary();
		res = MGameGL_Initialize(&settings, &g_pMGameGLInterface);
		if (res >= 0 && (ret = this->CreateControllerManager()) >= 0) {
			res = g_pMGameGLInterface->CreateFont(-1, "D:\\Media\\Font\\TNRoman.bin", 2, &g_lpTimesNewRoman);
			g_lpTimesNewRoman->setSomeThings(0x10, -1);
			if (res >= 0
				&& (res = CreateDrawFactory(g_pMGameGLInterface, &g_drawFactory)) >= 0
				&& (res = g_drawFactory->createChild(0x10, 0, &g_quadBatch)) >= 0) {
				this->CreateShaders();
				for (UINT stage = 0; stage < 4; stage++) {
					g_textureOps[stage] = 2;
					g_pMGameGLInterface->setTextureOps(stage, 2);
					g_texIndexPerStage[stage] = -1;
				}
				g_pMGameGLInterface->setFogEnable(FALSE);
				g_fogEnable = FALSE;
				g_pMGameGLInterface->SetAlphaTestEnable(TRUE);
				g_pMGameGLInterface->SetMipFilterLinear(0, 1);
			}
		}
	}
	res = g_pMGameGLInterface->createChild(&g_graphicsCOMChild);
	if (res >= 0) {
		g_graphicsCOMChild->setFirstToSecond();
		res = CreateSoundSystem(0, (IUnknown * *)&g_soundCOM_MAYBE, NULL);
		if (res >= 0 && (res = StartADX()) >= 0
			&& (res = g_pMGameGLInterface->CreateBuffers(2, 1, 0, 0, (CVertexBuffer **)&this->buffer)) >= 0
			&& (ret = this->buffer->LockVertices((BYTE * *)&data, 0)) >= 0) {
			data[2] = -1.0f;
			data[1] = -1.0f;
			data[0] = -1.0f;
			this->buffer->UnlockVertices();
		}
	}
	return res;
}

// Address: 0x0005F590
// Status: matching
// Reads the controllers again: the manager reports how many it sees (zero
// when it works); every connected controller of the mask has its state
// copied and its rumble updated. When the manager fails it is released and
// made anew (and g_controllerReconnected_MAYBE is left at 1).
// The result is a local that is E_FAIL without a manager: tested after the
// merge it is compared with the zero register (cmp eax, ebp), where a test of
// the call itself gives test eax, eax. The port argument of openDevice is a
// UINT taking (BYTE)connectedIndex (the original zero-extends it, movzx;
// a BYTE parameter is pushed without it).
void CMusashi::ReadControllers() {
	UINT i = 0;
	g_controllerReconnected_MAYBE = 0;
	HRESULT hr = E_FAIL;
	if (g_inputManager) {
		hr = g_inputManager->PollDevices(&this->deviceCount, &this->objectCount);
	}
	if (hr == S_OK) {
		memset(this->controllers, 0, sizeof(this->controllers));
		UINT connectedIndex = 0;
		PadState * controller = this->controllers;
		for (; i < 4; i++, controller++) {
			controller->hat = -1;
			if (this->connectedMask & (1 << i)) {
				IInputDevice * device;
				if (g_inputManager->FindDevice((void *)4, (BYTE)connectedIndex, &device) >= 0) {
					TrackerInfo info;
					if (device->GetTrackerInfo(&info) >= 0) {
						*controller = *(PadState *)info.state;
					}
					g_rumble.Update(i, connectedIndex, device);
					if (device) {
						device->Release();
						device = NULL;
					}
				}
				connectedIndex++;
			}
		}
		return;
	}
	if (g_inputManager) {
		g_inputManager->Release();
		g_inputManager = NULL;
	}
	this->CreateControllerManager();
	g_controllerReconnected_MAYBE = 1;
}

// Address: 0x0005F250
// Status: matching
int CMusashi::CreateControllerManager() {
	int ret = CreateInputManager((UINT)this->instance, this->window, 0, &g_inputManager, NULL);
	if (ret >= 0) {
		this->connectedMask = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	}
	memset(this->controllers, 0, sizeof(this->controllers));
	for (int i = 0; i < 4; i++) {
		this->controllers[i].hat = -1;
	}
	return ret;
}

// Address: 0x0005F2C0
// Status: matching
// Makes the graphics device and initializes it; on failure the device is
// released and *out is cleared.
HRESULT __stdcall MGameGL_Initialize(MGLCLASS * settings, CMGameGL * * out) {
	CMGameGL * gameGL = NULL;
	HRESULT created = MGameGLCreate(&gameGL);
	if (created >= 0) {
		HRESULT res = gameGL->Initialize(settings);
		if (res >= 0) {
			*out = gameGL;
			return 0;
		}
		while (gameGL->Release()) {}
		*out = NULL;
		return res;
	}
	*out = NULL;
	return created;
}

// Address: 0x0005F330
// Status: matching
// CMusashi::`scalar_deleting_destructor', generated with the vtable.

extern IInputManager * g_inputManager;

extern ISoundSystem * g_soundCOM_MAYBE;
