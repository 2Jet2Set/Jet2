/* JSRF Decompilation: JSRF/SetActionDelete.cpp
SetActionDelete. It is not in the ActMan object: its
only callee, GetAction, is compiled early in that object, so it would come out in place, before
the functions that the original has ahead of it (docs/layout.md). Which object
owns it is open; it may be the first function of the object at 0x00013FF0.
*/


#include <stddef.h>
#include "Action.hpp"


// Removes the action with this ID from the tree, with its children.
// Address: 0x00013FC0
// Status: matching
void SetActionDelete(eACTID ActID) {
	CActBase * lpAct = g_lpActMan->GetAction(ActID);
	if (lpAct != NULL) {
		lpAct->SetDelete(lpAct);
		lpAct->SetDeleteChild(lpAct->m_lpChild);
	}
}
