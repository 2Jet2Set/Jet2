/* JSRF Decompilation: JSRF/CStage.hpp
Types of the object at 0x00074BD0-0x00074D5D (provisional name until evidence
names the object): CStage, a stage object that holds a pointer to a
loaded stage file (+0x44), hands its collisions and grind paths to the
collision manager and draws the stage through the methods of the file object.

The classes named unk_<address> take the address of their vtable.
*/

#ifndef CSTAGE_HPP
#define CSTAGE_HPP

#include "Action.hpp"
#include "SaveData.hpp"
#include "RacePathManager.hpp" // StageBin

#include "DWORDGetters.hpp"

// The stage object (vtable 0x001CCC98)
struct CStage : CActBase {
	StageBin *      stageFile;  // the stage, from the constructor argument
	CollisionsEntry collisions;
	GrindPathEntry  grindPaths;

	CStage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, StageBin * stageBin);
	virtual ~CStage();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	virtual void DrawListEvent(unsigned);           // inline, folded into 0x000B3DE0
	virtual void DrawListFreezeCam(unsigned);       // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned);  // inline, folded into 0x000B3DE0
};

#endif
