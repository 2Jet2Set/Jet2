/* JSRF Decompilation: JSRF/data_00215CF0.cpp
Data only: tables used from several objects, between the data of two others.
*/
#include "Player/PlayerHelpers.hpp"
#include "Player/PlayerAirState.hpp"



extern ColliderCylinderPart g_playerCylinderParts[1];
extern ColliderCylinderPart g_playerCylinderParts[1];
// Address: 0x00215CC0
ColliderCylinderPart g_playerCylinderParts[1] = {
	{ { 0.0f, 10.0f, -60.0f }, { 0.0f, 10.0f, 10.0f }, 10.0f, { 0.0f, 0.0f, 0.0f }, 0xb, 0 }
};


// Address: 0x00215CF0
ColliderCylinder g_PlayerColliderCylinderTemplate = { g_playerCylinderParts, 1, { { 0.0f, 0.0f, 0.0f, 0.0f } } };

extern int g_comboValues2[2];
extern int g_comboValues4[3];
extern int g_comboValues0[1];
extern int g_comboValues1[2];
extern int g_comboValues3[3];
extern int g_comboValues2[2];
// Address: 0x00215D08
int g_comboValues2[2] = {
	1, 1
};

extern int g_comboValues4[3];
// Address: 0x00215D10
int g_comboValues4[3] = {
	1, 0, 1
};


// Address: 0x00215D1C
ComboList g_comboLists[5] = {
	{ g_comboValues0, 1 },
	{ g_comboValues1, 2 },
	{ g_comboValues2, 2 },
	{ g_comboValues3, 3 },
	{ g_comboValues4, 3 }
};
