/* JSRF Decompilation: JSRF/CFileLoader.hpp
Types of the object at 0x0007E0E0-0x0007E2ED (provisional name until evidence
names the object): CFileLoader, an action that queues twelve files one
after the other, and the functions that make it, stop it and ask for it.
*/

#ifndef CFILELOADER_HPP
#define CFILELOADER_HPP

#include "Action.hpp"

// The action with the id 0x1DF3 (size 0x50): queues the files in the tables at
// g_fileLoaderTypes and g_fileLoaderIds one after the other (fileIndex is the index, loadState the
// state) and deletes itself when it has queued all twelve or when cancelRequested is set
// to 1 from outside.
struct CFileLoader : CActBase {
	UINT loadState; // state: 0 start the file, 1 wait for it, 2 next file
	UINT cancelRequested; // set to 1 by CancelFileLoader to stop
	UINT fileIndex; // index of the file

	CFileLoader(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
		this->loadState = 0;
		this->cancelRequested = 0;
		this->fileIndex = 0;
	}
	virtual ~CFileLoader();
	virtual void Exec0Default();
	virtual void Exec0Event()          { this->Exec0Default(); } // folded into 0x000AECC0
	virtual void Exec0CoveredPause()   { this->Exec0Default(); }
	virtual void Exec0FreezeCam()      { this->Exec0Default(); }
	virtual void Exec0UncoveredPause() { this->Exec0Default(); }
};

// Sets cancelRequested of the action 0x1DF3 when it exists
void CancelFileLoader();
// TRUE when the action 0x1DF3 does not exist
BOOL IsFileLoaderNotAllocated();
// Makes the action 0x1DF3
void AllocFileLoader(CActBase * parent);

#endif
