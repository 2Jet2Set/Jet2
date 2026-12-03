/* JSRF Decompilation: JSRF/Jet2.cpp
Main function.
*/

#pragma bss_seg(".data")

#include "../../../../src/XDK/CRT/stddef.h"
#include "../../../../src/JSRF/Event/Action.hpp"


// Address: 0x0022FCE0
CActMan * g_lpActMan;


// Address: 0x0006F9E0
// Status: matching
void main(void) {
	g_lpActMan = new CActMan(NULL, 0);
	g_lpActMan->Init();
	g_lpActMan->Idle();
	delete g_lpActMan;
}
