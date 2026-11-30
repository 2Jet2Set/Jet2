/* JSRF Decompilation: JSRF/VersusMenu.cpp
Object 0x00137570-0x001379DF: the versus menu CVersusMenu (action 0x1DEB, vtable 0x001DEA20;
the exception handlers 0x0018A330 and 0x0018A348 serve its constructor and destructor).

Evidence for the edges. 0x00137570 is the constructor (it stores the vtable 0x001DEA20 after the
base constructor), followed by the destructor, the free function SetVsMission (called by
Exec0Default), two small members, the scalar deleting destructor (slot 0) and Exec0Default
(slot 1). The function after (0x001379E0) is the destructor of the class with the vtable
0x001DEA60, which the constructor makes as a child.

The menu makes four children: CVersusCamera (the camera), CVersusModeSelect, the roboy menu and
CVersusTagSelect (the tags), resets the lighting and sets the default tags of the four players.
*/

#include "VersusMenu.hpp"
#include "LightStack.hpp"

// Address: 0x00137570
// Status: matching
CVersusMenu::CVersusMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x200);
	g_lpActMan->SetGlobal((eGLOBAL)0x1BB, 1);
	new CVersusCamera(this, (eACTID)0x1DEC, (eACTFLAG)1);
	new CVersusModeSelect(this, (eACTID)0x1DE9, (eACTFLAG)0x200);
	new CCharacterGrid(this, (eACTID)0x128A, (eACTFLAG)0x200, 1);
	new CVersusTagSelect(this, (eACTID)0x1DE7, (eACTFLAG)0x200);
	LightSettings part;
	g_lightStack.CopyDefaultPart(&part);
	part.diffuseVertexData2 = 0xFFFFFF;
	part.diffuseVertexData1 = 0xFFFFFF;
	part.lightDirection1.x = 0.0f;
	part.lightDirection1.y = 0.0f;
	part.lightDirection1.z = 1.0f;
	part.fogEnable = 0;
	part.lightColour = 0xFFFFFF;
	part.ambient = 0;
	g_lightStack.SetPart(&part);
	g_lightStack.ApplyPartLights(0);
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	this->shownPage = 0;
	this->previousPage = 0;
	this->requestedPage = 0;
	DWORD player = 0;
	DWORD * tag = g_dwDefaultVsTagIDs;
	int remaining = 4;
	do {
		UINT type = 0;
		do {
			g_SaveData.SetSelectedTag(player, (eTAGTYPE)type, *tag, 1);
			type++;
			tag++;
		} while (type < 5);
		player++;
		remaining--;
	} while (remaining != 0);
}

// Address: 0x00137930
// Status: matching
// CVersusMenu::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00137950
// Status: matching
// Moves to the page asked for: 4 sets the mission and ends the menu with the flag 0x1BB cleared, 5 ends it with
// the flag set; any other page becomes the shown one. Page 0 asks for page 1.
void CVersusMenu::Exec0Default() {
	UINT request = this->requestedPage;
	if (request > 0) {
		switch (request) {
		case 4:
			this->SetVsMission();
			g_lpActMan->SetGlobal((eGLOBAL)0x1BB, 0);
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			return;
		case 5:
			g_lpActMan->SetGlobal((eGLOBAL)0x1BB, 1);
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			return;
		}
		this->previousPage = this->shownPage;
		this->shownPage = request;
		this->requestedPage = 0;
	}
	if (this->shownPage == 0) {
		this->requestedPage = 1;
	}
}

// Address: 0x001377C0
// Status: matching
// When the menu is left from the pages 5 and 6 (global 0x1BA), puts the characters of the players that picked
// one (non-negative) in the first places of the character globals 13-16 and clears the others.
CVersusMenu::~CVersusMenu() {
	DWORD page = g_lpActMan->GetGlobal((eGLOBAL)0x1BA);
	if (page >= 5 && page <= 6) {
		DWORD characters[4];
		eGLOBAL global = eGLOBAL_CHARID_P1;
		DWORD * character = characters;
		for (int i = 0; i < 4; i++) {
			*character = g_lpActMan->GetGlobal(global);
			g_lpActMan->SetGlobal(global, 0xFFFFFFFF);
			character++;
			global = (eGLOBAL)(global + 1);
		}
		int j = 0;
		global = eGLOBAL_CHARID_P1;
		do {
			if ((int)characters[j] >= 0) {
				g_lpActMan->SetGlobal(global, characters[j]);
				global = (eGLOBAL)(global + 1);
			}
			j++;
		} while (j < 4);
	}
}

// Address: 0x00137890
// Status: matching
// Sets the chapter and the mission of the selection of the menu (global 0x1B7, 1 to 111; 0 on a bad one).
void CVersusMenu::SetVsMission() {
	UINT index = g_lpActMan->GetGlobal((eGLOBAL)0x1B7) - 1;
	if (index >= 0x6F) {
		index = 0;
	}
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_VsMissionIDs[index].m_dwChapter);
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, g_VsMissionIDs[index].m_dwMissionDigits34);
	g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDCHAPTER, g_VsMissionIDs[index].m_dwChapter);
	g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34, g_VsMissionIDs[index].m_dwMissionDigits34);
}

// Address: 0x00137910
// Status: matching
void CVersusMenu::RequestPage(int page) {
	this->requestedPage = page;
}

// Address: 0x00137920
// Status: matching
int CVersusMenu::ShownPage() {
	return this->shownPage;
}

// 0x00137930 is the scalar deleting destructor (slot 0), generated here.

// Address: 0x0022CB18
SVsMissionId g_VsMissionIDs[111] = {
	{ 0x14, 0 },
	{ 0x14, 1 },
	{ 0x14, 2 },
	{ 0x14, 0xa },
	{ 0x14, 0xb },
	{ 0x14, 0xc },
	{ 0x14, 0x14 },
	{ 0x14, 0x15 },
	{ 0x14, 0x16 },
	{ 0x14, 0x1e },
	{ 0x14, 0x28 },
	{ 0x14, 0x32 },
	{ 0x15, 0 },
	{ 0x15, 0xa },
	{ 0x15, 0x14 },
	{ 0x15, 0x1e },
	{ 0x15, 0x28 },
	{ 0x15, 0x32 },
	{ 0x16, 0 },
	{ 0x16, 0 },
	{ 0x16, 0 },
	{ 0x16, 0 },
	{ 0x16, 0 },
	{ 0x16, 0xa },
	{ 0x16, 0xa },
	{ 0x16, 0xa },
	{ 0x16, 0xa },
	{ 0x16, 0xa },
	{ 0x16, 0x14 },
	{ 0x16, 0x14 },
	{ 0x16, 0x14 },
	{ 0x16, 0x14 },
	{ 0x16, 0x14 },
	{ 0x17, 0 },
	{ 0x17, 1 },
	{ 0x17, 0xa },
	{ 0x17, 0xb },
	{ 0x17, 0x14 },
	{ 0x17, 0x15 },
	{ 0x18, 0 },
	{ 0x18, 0 },
	{ 0x18, 0 },
	{ 0x18, 0 },
	{ 0x18, 0 },
	{ 0x18, 0xa },
	{ 0x18, 0xa },
	{ 0x18, 0xa },
	{ 0x18, 0xa },
	{ 0x18, 0xa },
	{ 0x18, 0x14 },
	{ 0x18, 0x14 },
	{ 0x18, 0x14 },
	{ 0x18, 0x14 },
	{ 0x18, 0x14 },
	{ 0x19, 0 },
	{ 0x19, 0xa },
	{ 0x19, 0x14 },
	{ 0x1a, 0 },
	{ 0x1a, 0 },
	{ 0x1a, 0 },
	{ 0x1a, 0 },
	{ 0x1a, 0 },
	{ 0x1a, 0xa },
	{ 0x1a, 0xa },
	{ 0x1a, 0xa },
	{ 0x1a, 0xa },
	{ 0x1a, 0xa },
	{ 0x1a, 0x14 },
	{ 0x1a, 0x14 },
	{ 0x1a, 0x14 },
	{ 0x1a, 0x14 },
	{ 0x1a, 0x14 },
	{ 0x1b, 0 },
	{ 0x1b, 0xa },
	{ 0x1b, 0x14 },
	{ 0x1c, 0 },
	{ 0x1c, 0 },
	{ 0x1c, 0 },
	{ 0x1c, 0 },
	{ 0x1c, 0 },
	{ 0x1c, 0xa },
	{ 0x1c, 0xa },
	{ 0x1c, 0xa },
	{ 0x1c, 0xa },
	{ 0x1c, 0xa },
	{ 0x1c, 0x14 },
	{ 0x1c, 0x14 },
	{ 0x1c, 0x14 },
	{ 0x1c, 0x14 },
	{ 0x1c, 0x14 },
	{ 0x1c, 0x1e },
	{ 0x1c, 0x1e },
	{ 0x1c, 0x1e },
	{ 0x1c, 0x1e },
	{ 0x1c, 0x1e },
	{ 0x1c, 0x28 },
	{ 0x1c, 0x28 },
	{ 0x1c, 0x28 },
	{ 0x1c, 0x28 },
	{ 0x1c, 0x28 },
	{ 0x1c, 0x32 },
	{ 0x1c, 0x32 },
	{ 0x1c, 0x32 },
	{ 0x1c, 0x32 },
	{ 0x1c, 0x32 },
	{ 0x1d, 0 },
	{ 0x1d, 0xa },
	{ 0x1d, 0x14 },
	{ 0x1d, 0x1e },
	{ 0x1d, 0x28 },
	{ 0x1d, 0x32 }
};

// Address: 0x0022CE90
DWORD g_dwDefaultVsTagIDs[20] = { 0, 0x1c, 0x38, 0x54, 0x70, 1, 0x1d, 0x39, 0x55, 0x71, 2, 0x1e, 0x3a, 0x56, 0x72, 3, 0x1f, 0x3b, 0x57, 0x73 };



