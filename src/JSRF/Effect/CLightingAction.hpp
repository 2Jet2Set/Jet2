/* The lighting action (0x68 bytes, CGizaProgress_MAYBE): the colour and the direction of the light. */
#ifndef MISSIONMANAGERCHILD_0XE7_HPP
#define MISSIONMANAGERCHILD_0XE7_HPP

#include "../Event/Action.hpp"

// The lighting action (0x68 bytes)
struct CLightingAction : CActBase {
	D3DCOLOR  colour;                      // 0x44
	D3DCOLOR  ambientColour;               // 0x48
	D3DVECTOR lightDirectionRaw;           // 0x4C
	D3DVECTOR lightDirectionTransformed;   // 0x58
	DWORD     unused_0x64;

	CLightingAction(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CLightingAction();

	virtual void DrawListDefault(unsigned phase);

	void setColour(D3DCOLOR col);
	void setAmbientColour(D3DCOLOR col);
	void SetLightVectors();
};

#endif
