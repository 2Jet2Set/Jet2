/* The versus menu CVersusMenu (action 0x1DEB, VersusMenu): the page it shows and the page asked
for (3 once the pads are set up). */
#ifndef VSMENU_MAYBE_HPP
#define VSMENU_MAYBE_HPP

#include "../Event/Action.hpp"

struct CVersusMenu : CActBase {
	int  shownPage;   // 0x44, the page that is shown
	int  previousPage;   // 0x48, the page before it
	int  requestedPage;   // 0x4C, the page asked for (0 none, 4 start the mission, 5 leave)
	DWORD unused_0x50;  // ActSequence allocates 0x54 bytes

	CVersusMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00137570
	virtual ~CVersusMenu();                                             // 0x001377C0, scalar deleting destructor 0x00137930
	virtual void Exec0Default();                                         // 0x00137950
	void SetVsMission();                                                 // 0x00137890, does not use this
	void RequestPage(int page);
	int  ShownPage();
};

#endif
