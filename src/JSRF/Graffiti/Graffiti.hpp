/* JSRF Decompilation: JSRF/Graffiti/Graffiti.hpp
What the graffiti code shares between its objects. The COM style interfaces it draws with: the surface of a texture
that CMGameGL makes (lock, unlock, fill), the vertex buffers of quads that g_drawFactory makes with its slot at 0x24
(CQuadBatch in CLensFlare.hpp has the other slots), and the vertex of those quads; the interface is the first
argument and only the slots used are named, by offset. And the data of the tags being edited: the selected tags, the
parts of a tag, the pen, the menu's motions. Included by the graffiti menu (GraffitiMenuPictures, GraffitiMenu,
GraffitiMenuTypes) and the versus menu's preview (CVersusTagCamera). */
#ifndef GRAFFITI_HPP
#define GRAFFITI_HPP

#include <xtl.h>

struct CDrawFactory;

// The surfaces the graffiti is drawn into
#include "../../MUSASHI/CSurface.hpp"

#include "../../MUSASHI/CQuadBatch.hpp"

// A vertex of the quads (0x18 bytes)
struct GraffitiVertex {
	float    x;
	float    y;
	D3DCOLOR colour;
	DWORD    specular_MAYBE; // 0x0C, the layout of TextVertex; 0, or -1 on some colour picker quads
	float    u;
	float    v;
};

struct GraffitiPos { float x; float y; };

// The tags a player has selected (0x28 bytes): GetCustomTagSelected and GetSelectedTag of the
// five sizes
struct GraffitiTags {
	BOOL  custom[5];
	int   selected[5];
};

#include "../Player/Motion.hpp"
#include "../../MUSASHI/CDrawFactory.hpp"
// One part of a tag being edited (0x30 bytes)
struct GraffitiPart {
	int   id;        // 0x00, the glyph, -1 none: 0x00-0x23, 0x24-0x5D and 0x5E-0x83 are three kinds
	BYTE  style;     // 0x04, 0 plain, 1 or 2 with the outline glyph (SetStyle)
	BYTE  unused_0x05;
	WORD  colour;    // 0x06, the colour of a part of the first two kinds
	WORD  textureIndex; // 0x08, 0 to 0x4F: the pair of textures textures2 and textures1 the glyph is drawn with
	WORD  unused_0x0A;
	float x;         // 0x0C, g_partPositions[variant][part][0], scaled with scaleX
	float y;         // 0x10, g_partPositions[variant][part][1], scaled with scaleY
	float depth;     // 0x14, 9.0 to 14.0, 10.0 on the plane of the layer
	int   angleX;    // 0x18, turned by the stick
	int   angleY;    // 0x1C, turned by the stick
	int   angleZ;    // 0x20, +-0x16C a frame
	float scaleX;    // 0x24, 0.1 to 5.0, g_partScales[variant]
	float scaleY;    // 0x28, 0.1 to 5.0
	float scaleZ;    // 0x2C, 0.5 to 5.0
};

// How a layer is turned and seen (16 bytes): its three angles in degrees and the size
struct GraffitiPen {
	int angleX;      // 0x00, 0 to 0x167
	int angleY;      // 0x04, 0 to 0x167
	int angleZ;      // 0x08, 0 to 0x167
	int size;        // 0x0C, 1 to 7, 3 after a reset: the index of the projection angle and depth of DrawPart
};

// The camera that SampleCameraAnim reads from a path at a frame (0x40 bytes)
// Layout: stand-in (a second layout of CameraBlock, cast to it where it is filled)
struct GraffitiCameraBlock {
	float from[3];
	float to[3];
	int   angle;     // 0x18, the roll of LookAt
	UINT  fov;       // 0x1C, the angle of SetProjection (graphics slot 0x7C)
	float nearZ;     // 0x20
	float farZ;      // 0x24
	DWORD pad_0x28[6];
};

#endif
