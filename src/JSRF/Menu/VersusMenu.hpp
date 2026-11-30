/* JSRF Decompilation: JSRF/Menu/VersusMenu.hpp
Declarations for the object at 0x00137570 (see VersusMenu.cpp): the versus menu CVersusMenu
(action 0x1DEB, vtable 0x001DEA20).
*/

#ifndef VERSUSMENU_HPP
#define VERSUSMENU_HPP

#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"
#include "../Core/CBatchBuffer.hpp"   // g_textureOps
#include "CharacterGridMenu.hpp"   // CCharacterGrid
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "CVersusCamera.hpp"

#include "CVersusModeSelect.hpp"
#include "CVersusTagSelect.hpp"

// The mission of the versus menu
struct SVsMissionId {
	DWORD m_dwChapter;
	DWORD m_dwMissionDigits34;
};
extern SVsMissionId g_VsMissionIDs[111];
extern DWORD g_dwDefaultVsTagIDs[20];

#include "CVersusMenu.hpp"

#endif
