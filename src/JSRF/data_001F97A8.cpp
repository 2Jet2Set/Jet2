/* JSRF Decompilation: JSRF/data_001F97A8.cpp
Data only: the global of CXboxSaveManager, whose members are never read. The compiler puts a global that has
a destructor last in the .data of its object, and the image has Progress's draw tables (data_001F97B4.cpp)
behind it, so it is an object of its own, between Progress's data and theirs. Its initializer only registers
the destructor, which is empty.
*/

#include "Effect/CLensFlare.hpp"
#include "Files/CXboxSaveManager.hpp"

// Address: 0x0018AE00
// Status: matching
// Symbol: _$E1
// Address: 0x0018CA00
// Status: matching
// Symbol: _$E2
// Address: 0x001F97A8
CXboxSaveManager g_XboxSaveManager = { 0, 0xFFFFFFFF, 0 };
