/* JSRF Decompilation: JSRF/data_001EB86C.cpp
Data only: tables used from several objects, between the data of two others. It opens .data proper, behind the
runtime's initializer tables that /merge:.CRT=.data puts ahead of it (their words are xapi0dat.c's).
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)

#include "Event/Action.hpp"

// Address: 0x001EB880
// Layout: stand-in (the flags written as numbers cast to eACTFLAG where the enumerators would stand)
SDrawFuncArgs drawFuncArgs[14] = {
	{ (eACTFLAG)4, 0, -1 },
	{ (eACTFLAG)8, 1, -1 },
	{ (eACTFLAG)0x10, 2, 3 },
	{ (eACTFLAG)0x20, 4, -1 },
	{ (eACTFLAG)0x4000, 0xf, 0x10 },
	{ (eACTFLAG)0x40, 5, -1 },
	{ (eACTFLAG)0x80, 6, -1 },
	{ (eACTFLAG)0x100, 7, 8 },
	{ (eACTFLAG)0x200, 9, -1 },
	{ (eACTFLAG)0x8000, 0x11, 0x12 },
	{ (eACTFLAG)0x400, 0xa, -1 },
	{ (eACTFLAG)0x800, 0xb, -1 },
	{ (eACTFLAG)0x1000, 0xc, 0xd },
	{ (eACTFLAG)0x2000, 0xe, -1 }
};

// Address: 0x001EB928
// The kinds of throw CCarriedBall::ThrowBall passes to CBall::Throw: to a team mate, then by mode
int g_ballThrowKinds_MAYBE[3] = {
	1, 2, 3
};

// Address: 0x001EB934
// Layout: stand-in (one word held as an array of one DWORD)
DWORD g_defaultActFlag_MAYBE[1] = {
	4
};
