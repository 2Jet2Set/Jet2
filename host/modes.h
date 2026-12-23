// The resolutions offered in the launcher and the pause screen: common sizes that fit the desktop, plus the desktop's
// own. The display's own modes don't matter, since the game draws at any size.
#pragma once
#include <algorithm>
#include <utility>
#include <vector>

namespace modes {

inline const struct Shape { const char * name; double ratio; std::vector<std::pair<int, int>> sizes; } SHAPES[] = {
	{ "4:3", 4.0 / 3, { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 }, { 1920, 1440 }, { 2048, 1536 } } },
	{ "3:2", 3.0 / 2, { { 1440, 960 }, { 1920, 1280 }, { 2160, 1440 }, { 2256, 1504 }, { 2880, 1920 }, { 3000, 2000 } } },
	{ "16:10", 16.0 / 10, { { 1280, 800 }, { 1440, 900 }, { 1680, 1050 }, { 1920, 1200 }, { 2560, 1600 }, { 2880, 1800 }, { 3840, 2400 } } },
	{ "16:9", 16.0 / 9, { { 1280, 720 }, { 1366, 768 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3200, 1800 }, { 3840, 2160 }, { 5120, 2880 }, { 7680, 4320 } } },
	{ "21:9", 21.0 / 9, { { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 } } },
	{ "32:9", 32.0 / 9, { { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 } } },
};

// The sizes for a desktop, smallest first
inline std::vector<std::pair<int, int>> List(int desktopWidth, int desktopHeight) {
	std::vector<std::pair<int, int>> list;
	for (const Shape & shape : SHAPES)
		for (const auto & size : shape.sizes)
			if (size.first <= desktopWidth && size.second <= desktopHeight) list.push_back(size);
	if (desktopWidth > 0 && desktopHeight > 0) list.push_back({ desktopWidth, desktopHeight });
	list.push_back({ 640, 480 });   // the Xbox's
	std::sort(list.begin(), list.end());
	list.erase(std::unique(list.begin(), list.end()), list.end());
	return list;
}

// A size's shape such as "16:9", or null. "21:9" covers 2.37 to 2.4, and 1366 x 768 counts as 16:9.
inline const char * ShapeOf(int width, int height) {
	if (width <= 0 || height <= 0) return nullptr;
	double ratio = (double)width / height;
	for (const Shape & shape : SHAPES)
		if (ratio > shape.ratio * 0.975 && ratio < shape.ratio * 1.035) return shape.name;
	return nullptr;
}

}
