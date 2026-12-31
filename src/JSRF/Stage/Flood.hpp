/* Online, the skyscraper district is under water: wading depth in Pharaoh Park, a sea between the towers */
#ifndef FLOOD_HPP
#define FLOOD_HPP

#include "CWaterStageObject.hpp"

static const float FLOOD_SURFACE = 482.0f;   // the park's paths are at 471, the pyramid's lift at 467, the floor round it at 465, the park's lower level at 324
static const float FLOOD_DISTANCE = 10000;   // drawn before what is over it

bool Flooded();
bool FloodedTag(UINT index);   // the one graffiti spot below the surface, left out for now
bool FloodWading(const D3DVECTOR & at);                         // for the wake and the sound of the skates
bool FloodDrowns(const D3DVECTOR & at);
void MakeFlood(CWaterStageObject * waterfall);
void DrawWater(const D3DMATRIX * at, UINT bumpKey, UINT colourKey, const float * bump, float * transform, CBufferEntryList * list, BufferEntry * entry);   // CWaterStageObject.cpp

#endif
