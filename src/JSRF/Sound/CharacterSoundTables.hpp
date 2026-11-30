/* JSRF Decompilation: JSRF/Sound/CharacterSoundTables.hpp
Declarations for the object at 0x000FB280 (see CharacterSoundTables.cpp): four accessors
of two small tables.
*/

#ifndef CHARACTERSOUNDTABLES_HPP
#define CHARACTERSOUNDTABLES_HPP

#include <xtl.h>

// Fields 1-3 of the row of a sound (24 rows, 0x10 bytes each); an out of range
// index gives 0xB, 0x18 and 0x19
UINT CharacterSoundFile(UINT character);
UINT CharacterSoundIndex(UINT character);
UINT CharacterSecondSoundIndex(UINT character);
// The voice line of one of eight entries; out of range gives 0xB
UINT VoiceLineFor(UINT index);

#endif
