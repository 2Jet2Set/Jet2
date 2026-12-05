/* JSRF Decompilation: JSRF/Effect/LightStack.hpp
Light settings (LightSettings) and LightStack, a stack of five of them (g_lightStack).
*/

#ifndef LIGHTSTACK_HPP
#define LIGHTSTACK_HPP

#include <xtl.h>

struct LightSettings {
	BOOL      partLights;        // set by LightStack::ApplyPartLights
	D3DCOLOR  lightColour;     // 0x04
	D3DCOLOR  ambient;         // 0x08
	float     regionValue_MAYBE;
	D3DVECTOR lightDirection1; // 0x10
	DWORD     unused_0x1C;
	D3DVECTOR rotationDirection;        // direction the light rotation is built from
	DWORD     unused_0x2C;
	D3DVECTOR lightDirection2; // 0x30
	DWORD     unused_0x3C;
	UINT      diffuseVertexData1; // 0x40
	UINT      specular1_MAYBE;
	UINT      diffuseVertexData2; // 0x48
	UINT      specular2_MAYBE;
	BOOL      fogEnable;       // 0x50
	DWORD     fog[3];          // 0x54, the colour and the two words of the fog
	float     fogDensity;      // 0x60
	DWORD     key100Index;        // passed to CTextureSlots::SetKey100Index
	DWORD     key101Index;        // passed to CTextureSlots::SetKey101Index
	DWORD     missionValue_MAYBE;        // passed to getSmthFromInactiveMssnStg
};
struct LightStack {
	LightSettings   parts[5];
	UINT                  someOffsetInArray; // 0x230, index of the current part
	float savedMatrix[16];      // matrix stored by LoadLightSettings
	LightSettings * ptrIntoArray1;     // 0x274
	LightSettings * ptrIntoArray2;     // 0x278

	LightStack();
	~LightStack() { }

	void  LoadLightSettings(D3DVECTOR * position);
	// Called by PickupList (CPlayer) with a position and -1
	float LightValue(D3DVECTOR * position, int region);
	void  PushPart();
	// Copies the default part (0x001F9358) to out; this is not used, but
	// every caller passes g_lightStack in ecx
	void  CopyDefaultPart(LightSettings * out);
	void  SetBasePart(LightSettings * settings);
	void  SetPart(LightSettings * settings);
	void  RotateLightVectors();
	void  ApplyPartLights(BOOL secondDirection);
	void  PopPart();
};
extern LightStack g_lightStack;
#define g_lightBasePtr (g_lightStack.ptrIntoArray2)

#endif
