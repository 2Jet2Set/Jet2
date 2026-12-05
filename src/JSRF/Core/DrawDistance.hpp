/* JSRF PC port: JSRF/Core/DrawDistance.hpp
The draw distance (jsrf.ini "drawdistance", the launcher's slider; host/window.cpp HostDrawDistance). The distances past
which the game leaves things out or fades them (the stage objects' 400 and 500, the walkers' and enemies' fades, the
pickups', the effects', the particles', the tag marks') are multiplied by DrawScale(), 1 as on the Xbox; the far plane and
fog by DrawFarScale(), the same up to 5.

Unlimited is 128: the smallest of those distances is 200 (the tag marks) and the largest stage is 21427 units across
(stg38, an event stage; the largest played, the skyscraper district, 16432), so nothing anywhere is beyond 200 times 128.
The far plane needs less: 5000 times 5 reaches across every stage, and further would only cost depth precision.

The stage's visibility regions are the stage file's lists of what can be seen from where, made for the original's reach:
they leave out buildings that a longer draw distance would show (in the skyscraper district, a tower and the lights
beyond Gum at the start), whatever the distance. From 10x up (DrawAll) they all count as visible, so 10x shows nearly
everything Unlimited does (2030 draws to 2107 at the district's start; 1205 at 128x with the regions kept).

Hooked into Jet2's culling by x64/edits.py, for the x64 build alone: the Authentic mode (tools/build_x86.py) is the
original's.
*/
#pragma once

extern "C" float HostDrawDistance(void);

// 0 unlimited, else the factor
inline float DrawSetting() {
	static float setting = -1.0f;
	if (setting < 0.0f) setting = HostDrawDistance();
	return setting;
}

// 10x and Unlimited
inline bool DrawAll() {
	return DrawSetting() == 0.0f || DrawSetting() >= 10.0f;
}

inline float DrawScale() {
	float f = DrawSetting();
	return f == 0.0f ? 128.0f : f < 1.0f ? 1.0f : f;
}

inline float DrawFarScale() {
	float f = DrawScale();
	return f > 5.0f ? 5.0f : f;
}
