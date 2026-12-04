/* JSRF Decompilation: JSRF/Files/Language.hpp
The text language (g_Language) and the video mode chosen with it.
*/

#ifndef LANGUAGE_HPP
#define LANGUAGE_HPP

#include <xtl.h>

enum eLANGUAGE {
	eLANGUAGE_JA = 0,
	eLANGUAGE_EN = 1,
	eLANGUAGE_FR = 2,
	eLANGUAGE_DE = 3,
	eLANGUAGE_ES = 4
};

extern const int g_videoModeByStandard[4]; // by video standard: 2 for PAL, else 0
struct Language {
	eLANGUAGE id;   // 0x0: what Get returns
	int videoMode;   // 0x4: 2 on PAL at 50Hz, else 0
	int reserved_MAYBE;   // 0x8, only zeroed
	// Quality: stand-in (the English language is written as (eLANGUAGE)1 and the PAL 60Hz flag as 0x40)
	Language() : id((eLANGUAGE)1), reserved_MAYBE(0) {
		this->videoMode = g_videoModeByStandard[XGetVideoStandard()];
		if (this->videoMode == 2 && (XGetVideoFlags() & 0x40)) {
			this->videoMode = 0;
		}
	}
	~Language();
	eLANGUAGE Get(); // 0x00043700 (a folded getter, see CPlayer)
};
extern Language g_Language;

#endif
