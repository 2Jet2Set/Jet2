/* JSRF Decompilation: JSRF/Menu/CCharacterGridSearch.hpp
Additional types of CharacterGridMenu.cpp: the cursor search and Exec0Default of the
CCharacterGrid menu (the class is declared in CharacterGridMenu.hpp),
and the ending-picture object CEndingPictures (vtable 0x001CCAE0), whose
DrawListDefault is in the next object (0x00072760).

The classes named unk_<address> take the address of their vtable.
*/

#ifndef CCHARACTERGRIDSEARCH_HPP
#define CCHARACTERGRIDSEARCH_HPP

#include "CCharacterGridTypes.hpp"

#include "CGridCursor.hpp"

#include "CGridLabel.hpp"

// Global::getSomeUnknownAllocated_0x6Field: nonzero when the fade is over
int getSomeUnknownAllocated_0x6Field();

#include "../Mission/CProgress.hpp"
extern CProgress * g_lpProgress;

// Quad objects and vertices of the ending pictures (0x00072760 draws them)
extern MenuVertex g_endingPictureVertices[10][4]; // one quad per picture
extern MenuVertex g_endingFadeVertices[2];     // the full screen fade
extern CQuadBatch * g_endingPictureQuads[10];    // the ten pictures
extern CQuadBatch * g_endingFadeQuad;        // the fade

// Global ids the menu asks for the pads of the four players
extern UINT g_playerPadGlobalIds[4];

// The ending pictures: ten halves of five textures, faded in one after the
// other (vtable 0x001CCAE0, 0x8C bytes). Exec0Default is a timeline over
// time; the states are 0 setup, 1 scroll, 2 fade in, 3 fade out, 4 wait.
struct CEndingPictures : CActBase {
	int   state;      // state
	float time;      // time
	float pictureY[10];  // vertical position of each picture
	float pictureAlpha;
	float fadeAlpha;
	float scrollSpeed;
	DWORD minuteTick;
	DWORD secondTick;
	DWORD frameTick;

	CEndingPictures(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CEndingPictures();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);

	void CreateQuads();
	void ReleaseQuads();
	void DrawImageHalf(UINT index, float x, float y, D3DCOLOR colour);
	void FillScreen(D3DCOLOR colour);
};

#endif
