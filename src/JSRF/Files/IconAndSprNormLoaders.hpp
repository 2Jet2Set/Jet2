/* JSRF Decompilation: JSRF/Files/IconAndSprNormLoaders.hpp
Types of the object at 0x00033B40-0x000352CF: the loaders for the character
icon files (eFILETYPE 13 and 16: the icons D:\Media\Disp\charicon\charNN.dat of
a chosen character and of the current players) and the loader for the SprNorm
sprite files (eFILETYPE 10) of FileManager.

FileManager (FileManager.hpp) declares the methods and members.
*/

#ifndef ICONANDSPRNORMLOADERS_HPP
#define ICONANDSPRNORMLOADERS_HPP

#include "FileManager.hpp"
#include "../Mission/CWeightedProgress_MAYBE.hpp" // CLayeredProgress_MAYBE

// Relocates a section of a loaded file (FileTypeReaders.cpp)
void RelocateSection(FileSection * file);

// Updates the first message window of a speaker icon (CMessageWindowManager.cpp)
void ReleaseSpeakerWindow(int iconCharacter);

// A loaded character icon (0x30 bytes, a list node of FileManager::icons): the
// three models and the data they draw with, and the two textures
struct CharIconRecord {
	UINT                  id;               // 0x00, the number of the file charNN.dat
	BOOL                  current;          // 0x04, loaded for the current players (freed with them)
	DWORD                 textureKeys[2];   // 0x08
	void *                data[3];          // 0x10, copies of the contents of the second section
	Progress *            models[3];        // 0x1C, built from the third section
	CharIconRecord ** ptrToNextOfPrev;  // 0x28
	CharIconRecord *  next;             // 0x2C
};

// The sprite files loaded by readSprNorm (0x28 bytes, FileManager + 0x15FC): the
// textures, the sprite data, the models and the sprite tables of the language's
// SprNorm file and of the common one
struct SprNormFiles {
	DWORD *        textures;      // 0x00, texture handles
	UINT           textureCount;  // 0x04
	void **        data;          // 0x08, one entry per entry of the section (null if empty)
	UINT           dataCount;     // 0x0C
	Progress **    models;        // 0x10
	UINT           modelCount;    // 0x14
	void **        sprites;       // 0x18, relocated with RelocateEntries
	UINT           spriteCount;   // 0x1C
	void *         common;        // 0x20, the common file (kept loaded)
	DWORD          device;        // 0x24, made by the model interface for the models
};

#endif
