/* The launcher's draw distances (host/window.cpp), hooked in by x64/edits.py.

- jsrf.ini "farplane": the far plane, 5000 (Xbox) to 10000. DrawFarScale, used by SetProjection in
  MUSASHI/DeviceLights.cpp.
- jsrf.ini "objectdistance": scales the distances where stage objects, walkers, enemies, pickups, effects,
  particles and tag marks fade or disappear. DrawScale, the setting over 500, up to 20.

They don't change which regions of a stage are drawn (JSRF/Files/StageBin.cpp, tools/seen.cpp) or the fog
(host/device.cpp). */
#pragma once

extern "C" float HostDrawDistance(void);

// 1 to 20. Read each time because the pause screen can change it.
inline float DrawSetting() {
	return HostDrawDistance();
}

inline float DrawScale() {
	float f = DrawSetting();
	return f < 1.0f ? 1.0f : f;
}

// The far plane setting over 5000 (host/window.cpp)
float HostFarScale();
inline float DrawFarScale() { return HostFarScale(); }
