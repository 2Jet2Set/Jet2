// PNGs through SDL, for hd textures, texture dumps, reports and the launcher. Pixels are BGRA, not premultiplied.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <vector>

bool HostPngLoad(const wchar_t * path, std::vector<uint32_t> & pixels, UINT & width, UINT & height);
bool HostPngLoad(const void * file, size_t size, std::vector<uint32_t> & pixels, UINT & width, UINT & height);
bool HostPngSave(const wchar_t * path, const void * pixels, UINT width, UINT height, bool alpha);   // no alpha: BGR, 3 bytes a pixel
