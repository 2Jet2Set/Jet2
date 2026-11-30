/* JSRF Decompilation: MUSASHI/CControllerItem.hpp
Declarations for CControllerItem.cpp (MUSASHI, 0x00165E90-0x001664CA): the objects CControllerItem
(vtable 0x001E202C) that the controller object of the input wrapper (CController) keeps in its
list at +0x128. An item describes one input of a controller (a button or a trigger/axis made
from one to eight device objects): it reads the raw values of its objects from the device on
every update, scales them between a dead zone and a limit, and counts how many frames the input
has been held (the same counting as the tracker CInputTracker has) to give a signal for a press, a
release and the auto repeat.

The class (ControllerItemTypes.hpp) derives from its interface. The constructor is the first user of the interface's
constructor, which the compiler writes, and waits a pass with the scalar deleting destructor
behind it; slot 9, which makes an item, waits for the constructor and comes out last.
*/

#ifndef CCONTROLLERITEM_HPP
#define CCONTROLLERITEM_HPP

#include "ClassFactory.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

extern const IID IID_IControllerItem;     // the interface id of CControllerItem
extern LONG g_inputObjectCount;          // the number of device objects alive

#include "ControllerItemTypes.hpp"

#endif
