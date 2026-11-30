/* JSRF Decompilation: JSRF/Menu/CCharacterGridTypes.hpp
Additional types of CharacterGridMenu.cpp: the rest of the sprite class
CSprite (destructor, Exec0Default, DrawListDefault) and the
constructor, destructor, draw method and cursor search of the
CCharacterGrid menu, whose class is declared in CharacterGridMenu.hpp.
*/

#ifndef CCHARACTERGRIDTYPES_HPP
#define CCHARACTERGRIDTYPES_HPP

#include <string.h>
#include "CharacterGridMenu.hpp"
#include "../../MUSASHI/MMatrix.hpp"

#include "CVersusMenu.hpp"

// The sprite draw passes edx = 0 as a second argument, which RotateCoord ignores
void __fastcall RotateCoord(int * angles, int unused);

// XAPI

#endif
