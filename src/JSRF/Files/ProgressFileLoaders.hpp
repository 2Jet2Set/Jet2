/* JSRF Decompilation: JSRF/Files/ProgressFileLoaders.hpp
Types of the object at 0x00033800-0x00033B3F: the folded init function that
FileManager shares between two empty file types (27 and 28), their check and get
functions, and the loaders for the Progress file (eFILETYPE_PROGRESS_MAYBE, the
three Progress objects and a data table that Progress.dat holds).

FileManager (FileManager.hpp) declares the methods of this object. The members
the Progress loaders use are viewed through FileManagerProgress (a cast of
this, no code).
*/

#ifndef PROGRESSFILELOADERS_HPP
#define PROGRESSFILELOADERS_HPP

#include "FileManager.hpp"

// The part of FileManager that the Progress loaders use (a view of this)
// Layout: stand-in (a second view of FileManager, padded up to the Progress loaders' members, which are FileManager's own)
struct FileManagerProgress : CActBase {
	BYTE        pad_0x44[0x17F4 - 0x44];
	Progress *  progressObjects[3]; // 0x17F4, built from the first three sections of Progress.dat
	void *      progressTable;      // 0x1800, copy of the fourth section
	BOOL        progressRead;       // 0x1804
	UINT        progressReadStatus; // 0x1808
	void *      progressBuf;        // 0x180C, A:\Media\Progress\Progress.dat
};

#endif
