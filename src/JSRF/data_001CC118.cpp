/* JSRF Decompilation: JSRF/data_001CC118.cpp
The settings: the source of the graphics settings (read by SkinShaders's GraphicsSettings), g_Language and
the table its constructor reads by video standard. The settings' strings and the table lie behind all of
CSaveMenu's constants in the image, where only another object's data can lie, and the settings run in
.data right up to g_Language; the constructor is this object's initializer.
*/

#include "Mission/RacePathManager.hpp"
#include "Files/Language.hpp"

// Address: 0x001CC118
extern const int g_videoModeByStandard[4] = { 0, 0, 0, 2 };

// Address: 0x001FBCC0
SGraphicsSetting g_graphicsSettingsSource[19][5] = { { { 0, "Warp", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "X ", { -5000.0f, 5000.0f, 10.0f }, 0.0f, 0 }, { 2, "Y ", { -5000.0f, 5000.0f, 10.0f }, 0.0f, 0 }, { 2, "Z ", { -5000.0f, 5000.0f, 10.0f }, 0.0f, 0 }, { 2, "Go ", { 0.0f, 1.0f, 1.0f }, 0.0f, 0 } }, { { 0, "Memory", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "Draw ", { 0.0f, 1.0f, 1.0f }, 1.0f, 0 }, { 0, "Color", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "R ", { 0.0f, 255.0f, 1.0f }, 255.0f, 0 }, { 2, "G ", { 0.0f, 255.0f, 1.0f }, 255.0f, 0 } }, { { 2, "B ", { 0.0f, 255.0f, 1.0f }, 43.0f, 0 }, { 0, "Ambient", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "R ", { 0.0f, 255.0f, 1.0f }, 42.0f, 0 }, { 2, "G ", { 0.0f, 255.0f, 1.0f }, 51.0f, 0 }, { 2, "B ", { 0.0f, 255.0f, 1.0f }, 110.0f, 0 } }, { { 0, "ShadowColor", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "A ", { 0.0f, 255.0f, 1.0f }, 128.0f, 0 }, { 2, "R ", { 0.0f, 255.0f, 1.0f }, 0.0f, 0 }, { 2, "G ", { 0.0f, 255.0f, 1.0f }, 0.0f, 0 }, { 2, "B ", { 0.0f, 255.0f, 1.0f }, 0.0f, 0 } }, { { 0, "BGColor", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "R ", { 0.0f, 255.0f, 1.0f }, 0.0f, 0 }, { 2, "G ", { 0.0f, 255.0f, 1.0f }, 0.0f, 0 }, { 2, "B ", { 0.0f, 255.0f, 1.0f }, 0.0f, 0 }, { 0, "MipMapLOD", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 } }, { { 2, "Bias ", { -1.0f, 1.0f, 0.01f }, -0.8f, 0 }, { 0, "G Contrast ", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 }, { 2, "R ", { -1.0f, 1.0f, 0.01f }, 0.0f, 0 }, { 2, "G ", { -1.0f, 1.0f, 0.01f }, 0.0f, 0 }, { 2, "B ", { -1.0f, 1.0f, 0.01f }, 0.0f, 0 } }, { { 0, "G Luminance ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "R ", { -1.0f, 1.0f, 0.01f }, 0.0f, 0 }, { 2, "G ", { -1.0f, 1.0f, 0.01f }, 0.0f, 0 }, { 2, "B ", { -1.0f, 1.0f, 0.01f }, 0.0f, 0 }, { 0, "Grind ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 } }, { { 2, "nS", { 0.0f, 60.0f, 0.1f }, 5.0f, 0 }, { 2, "xS", { 0.0f, 60.0f, 0.1f }, 60.0f, 0 }, { 2, "nR", { 0.0f, 1.0f, 0.01f }, 0.1f, 0 }, { 2, "xR", { 0.0f, 1.0f, 0.01f }, 1.0f, 0 }, { 0, "Giza No ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 } }, { { 2, "t", { 0.0f, 10.0f, 0.01f }, 1.6f, 0 }, { 0, "Giza Speed ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "r", { 0.0f, 100.0f, 0.01f }, 5.0f, 0 }, { 2, "t", { 0.0f, 10.0f, 0.01f }, 0.5f, 0 }, { 2, "s", { 0.0f, 10.0f, 0.01f }, 1.5f, 0 } }, { { 0, "Giza Grind ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "r", { 0.0f, 100.0f, 0.01f }, 12.0f, 0 }, { 2, "t", { 0.0f, 10.0f, 0.01f }, 0.2f, 0 }, { 2, "s", { 0.0f, 10.0f, 0.01f }, 1.5f, 0 }, { 0, "Giza Normal ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 } }, { { 2, "r", { 0.0f, 100.0f, 0.01f }, 10.0f, 0 }, { 2, "t", { 0.0f, 10.0f, 0.01f }, 1.7f, 0 }, { 2, "s", { 0.0f, 10.0f, 0.01f }, 1.5f, 0 }, { 0, "Giza SDash ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "r", { 0.0f, 100.0f, 0.01f }, 30.0f, 0 } }, { { 2, "t", { 0.0f, 10.0f, 0.01f }, 1.5f, 0 }, { 2, "s", { 0.0f, 10.0f, 0.01f }, 1.5f, 0 }, { 0, "Giza CamZ ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "nD", { 0.0f, 1000.0f, 1.0f }, 30.0f, 0 }, { 2, "xD", { 0.0f, 1000.0f, 1.0f }, 250.0f, 0 } }, { { 2, "nR", { 0.0f, 10.0f, 0.01f }, 0.2f, 0 }, { 2, "xR", { 0.0f, 10.0f, 0.01f }, 0.6f, 0 }, { 0, "Giza CamTrt ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "nD", { 0.0f, 10.0f, 0.01f }, 0.1f, 0 }, { 2, "xD", { 0.0f, 10.0f, 0.01f }, 0.143f, 0 } }, { { 2, "nR", { 0.0f, 10.0f, 0.01f }, 0.7f, 0 }, { 2, "xR", { 0.0f, 10.0f, 0.01f }, 1.0f, 0 }, { 0, "Giza CamAng ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "nA", { -1.0f, 1.0f, 0.01f }, 0.86f, 0 }, { 2, "xA", { -1.0f, 1.0f, 0.01f }, 0.43f, 0 } }, { { 2, "nR", { 0.0f, 10.0f, 0.01f }, 0.7f, 0 }, { 2, "xR", { 0.0f, 10.0f, 0.01f }, 1.0f, 0 }, { 0, "Giza Mesh ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "IP", { 0.0f, 1.0f, 0.01f }, 0.836f, 0 }, { 2, "AP", { 0.0f, 5.0f, 0.01f }, 1.0f, 0 } }, { { 2, "BA", { 0.0f, 1.0f, 0.01f }, 1.0f, 0 }, { 0, "Giza CamAlpha ", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "Enable", { 0.0f, 1.0f, 1.0f }, 1.0f, 0 }, { 2, "Dist", { 0.0f, 100.0f, 1.0f }, 30.0f, 0 }, { 0, "Fog", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 } }, { { 2, "Enable", { 0.0f, 1.0f, 1.0f }, 0.0f, 0 }, { 2, "R", { 0.0f, 255.0f, 1.0f }, 128.0f, 0 }, { 2, "G", { 0.0f, 255.0f, 1.0f }, 128.0f, 0 }, { 2, "B", { 0.0f, 255.0f, 1.0f }, 128.0f, 0 }, { 0, "Fog Range", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 } }, { { 2, "Near", { 0.0f, 10000.0f, 10.0f }, 500.0f, 0 }, { 2, "Far", { 0.0f, 10000.0f, 10.0f }, 1000.0f, 0 }, { 2, "Power", { 0.0f, 1.0f, 0.05f }, 0.5f, 0 }, { 0, "Wire Frame", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "Enable", { 0.0f, 1.0f, 1.0f }, 0.0f, 0 } }, { { 0, "Texture", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "No", { -1.0f, 499.0f, 0.1f }, -1.0f, 0 }, { 0, "ScreenGauge", { 0.0f, 0.0f, 0.0f }, 0.0f, 0 }, { 2, "Enable", { 0.0f, 1.0f, 1.0f }, 0.0f, 0 }, { 0, "Owari", { 0.0f, 0.0f, 1.0f }, 0.0f, 0 } } };

// Empty: the initializer registers a finalizer that is only `ret`. With its body in the class (Language.hpp),
// CTrtSoundXbox::PlaySound (0x1192E0) swaps its two loads, as it does with the count of what its headers declare.
// Layout: stand-in (the empty destructor defined inline outside the class, where it steers a function of another object)
inline Language::~Language() { }

// Address: 0x0018AEB0
// Status: matching
// Symbol: _$E1
// Address: 0x0018CA90
// Status: matching
// Symbol: _$E2
// Address: 0x001FC724
Language g_Language;

// Layout: stand-in (the image keeps 0.1f here, behind the table above and ahead of the next object's vtable, though
// the first function left that uses it is far behind: a function the link dropped used it first, and nothing shows
// its body)
#pragma code_seg(push, ".text$s")
float ScaleByTenth(float a) {
	return a * 0.1f;
}
#pragma code_seg(pop)
