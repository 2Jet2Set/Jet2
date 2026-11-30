/* The callers of the folded getter bodies LTCG::GetFirstDWORDMember (0x000149D0, mov eax, [ecx+4]) and
LTCG::GetSecondDWORDMember (0x000149E0, mov eax, [ecx+8]), called on objects whose own getters the link folded
into them (a StageBin's collisions pointer, a soul record). */
#ifndef DWORDGETTERS_HPP
#define DWORDGETTERS_HPP

#include <xtl.h>

struct DWORDGetters {
	DWORD GetFirstDWORDMember();
	DWORD GetSecondDWORDMember();
};

#endif
