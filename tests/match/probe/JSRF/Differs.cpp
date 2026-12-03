/* Probe fixture: a nonmatching claim whose bytes differ (NULL, 1 instead of NULL, 0)
Main function.
*/

#pragma bss_seg(".data")

#include "../../../../src/XDK/CRT/stddef.h"
#include "../../../../src/JSRF/Event/Action.hpp"


// Address: 0x0022FCE0
CActMan * g_lpActMan;


// Address: 0x0006F9E0
// Status: nonmatching
void main(void) {
	g_lpActMan = new CActMan(NULL, 1);
	g_lpActMan->Init();
	g_lpActMan->Idle();
	delete g_lpActMan;
}
