/* CProgress (vtable 0x001CB0A8, 0xC0 bytes, CProgressObject), the "now loading" screen: a looping
animation drawn over the game while data loads (Show/Hide), also shown while the disc is unreadable. */
#ifndef CPROGRESS_HPP
#define CPROGRESS_HPP

#include "../Event/Action.hpp"
#include "../Player/Motion.hpp"

struct ProgressFile;

struct CProgress : CDrawBase {
	int                 active;      // 0x98
	UINT                unused_0x9C;
	UINT                fiveFrameTimer; // 0xA0
	UINT                flags;       // 0xA4
	LARGE_INTEGER       startTime;   // 0xA8
	int                 sound;       // 0xB0, handle of the sound Show plays
	ProgressFile *  file;        // 0xB4
	Motion *             frames;      // 0xB8
	float               frame;       // 0xBC

	virtual ~CProgress();
	void Exec0Default();
	void DrawListDefault(unsigned phase);
	void Exec0UncoveredPause();
	void DrawListUncoveredPause(UINT phase);
	void Show(BOOL noDraw, BOOL pauseMusic);
	void Hide();

	CProgress(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

extern CProgress * g_lpProgress;

#endif
