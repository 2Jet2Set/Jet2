/* JSRF Decompilation: JSRF/Graffiti/GraffitiMenu.hpp
Declarations for the object at 0x00126AC0 (see GraffitiMenu.cpp): the graffiti menu
CGraffitiMenu (the action eACTID_GRAFFITIMENU, vtable 0x001DA300), its constructor,
destructor, Exec0Default, DrawListDefault and the input helpers. Members of the class are
also defined in other objects (0x120420, 0x122240, 0x12CC40, 0x132550, 0x134490 among them):
those are declared here as far as these objects call them.

This is the shared declaration of CGraffitiMenu for the objects 0x00122240 (GraffitiTagEdit,
which also holds the graffiti editor CGraffitiEditor, declared here too) and 0x00126AC0.
FileManager.hpp and GraffitiMenuPictures.hpp have partial views of it; this header includes none of them. The members are spelled out by offset
(0x4180 bytes in all, the size ActSequence allocates).
*/

#ifndef GRAFFITIMENU_HPP
#define GRAFFITIMENU_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"
#include "../Event/ActSequence.hpp"
#include "../Mission/RacePathManager.hpp"   // Progress (CLensFlare.hpp), g_texIndexPerStage, rint, getSomeUnknownAllocated_0x6Field
#include "../Core/CBatchBuffer.hpp"   // g_textureOps
#include "../Menu/CharacterGridMenu.hpp"   // CCharacterGrid::PlayMenuSound, CTrtSoundXbox::PlaySound, drawTextEx
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "Graffiti.hpp"   // the surfaces, quads and tags of the graffiti code


// Names of the pages by language (char **[6]; 0x00227B18)
extern char ** graffitiMenuStrings[6];

// The other pages of the menu, made by Exec0Default (constructors only)
#include "CGraffitiTagBoard.hpp"
#include "CGraffitiTagSelect.hpp"
#include "CGraffitiCamera.hpp"

#include "CGraffitiMenu.hpp"

#include "CGraffitiEditor.hpp"

#endif
