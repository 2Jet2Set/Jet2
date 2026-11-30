/* The sun lens flare CEventCamera makes (vtable 0x001CA7D8, CLensFlare) for the stages that have one. */
#ifndef EVENTCHILD1CHILD_HPP
#define EVENTCHILD1CHILD_HPP

#include "Action.hpp"

// Event child that creates the sun flare for the stages that have one;
// vtable 0x001CA7D8
struct CSunFlareSpawner : CActBase {
	CSunFlareSpawner(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD unused);
	virtual ~CSunFlareSpawner();
};

#endif
