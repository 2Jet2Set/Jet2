// Converts DXT1 blocks to ASTC, which every phone reads. Colours match, except that the two in-between ones sit at 21/64
// and 43/64 instead of thirds.
#pragma once
#include <stdint.h>
#include <string.h>

namespace astc {

// Five base-3 weights packed in eight bits, indexed by their number in base 3
inline const uint8_t * Trits() {
	static const struct Table {
		uint8_t of[243];
		Table() {
			for (int t = 255; t >= 0; t--) {   // downwards, to keep the lowest code for each
				int c = t & 31, w[5];
				if ((t >> 2 & 7) == 7) c = t >> 3 & 28 | t & 3, w[3] = w[4] = 2;
				else if ((t >> 5 & 3) == 3) w[4] = 2, w[3] = t >> 7;
				else w[4] = t >> 7, w[3] = t >> 5 & 3;
				if ((c & 3) == 3) w[2] = 2, w[1] = c >> 4, w[0] = (c >> 3 & 1) << 1 | (c >> 2 & 1 & ~(c >> 3));
				else if ((c >> 2 & 3) == 3) w[2] = w[1] = 2, w[0] = c & 3;
				else w[2] = c >> 4, w[1] = c >> 2 & 3, w[0] = (c >> 1 & 1) << 1 | (c & 1 & ~(c >> 1));
				of[w[0] + 3 * w[1] + 9 * w[2] + 27 * w[3] + 81 * w[4]] = (uint8_t)t;
			}
		}
	} table;
	return table.of;
}

// 8 bytes to 16. False if the block has transparent pixels.
inline bool FromDxt1(const uint8_t * from, uint8_t * to) {
	uint16_t c[2];
	uint32_t picks;
	memcpy(c, from, 4);
	memcpy(&picks, from + 4, 4);
	uint32_t v[2][3];
	for (int i = 0; i < 2; i++) {
		uint32_t r = c[i] >> 11, g = c[i] >> 5 & 63, b = c[i] & 31;
		v[i][0] = r << 3 | r >> 2, v[i][1] = g << 2 | g >> 4, v[i][2] = b << 3 | b >> 2;
	}
	const bool flip = v[1][0] + v[1][1] + v[1][2] < v[0][0] + v[0][1] + v[0][2];   // ASTC reads the ends differently unless the darker is first
	uint64_t ends = 0;
	for (int k = 0; k < 3; k++) ends |= (uint64_t)(v[flip][k] | v[!flip][k] << 8) << 16 * k;
	const uint32_t low = picks & 0x55555555, high = picks >> 1 & 0x55555555;
	uint32_t mode = 0x42, weights;   // four weight levels
	if (c[0] > c[1] || !high) {
		weights = low << 1 | (low ^ high);
		if (flip) weights = ~weights;
	} else {
		if (low & high) return false;
		mode = 0x51;   // three weight levels
		weights = 0;
		for (int n = 0; n < 16; n += 5) {
			int number = 0;
			for (int i = n + 4; i >= n; i--) {
				int w = i < 16 ? (low >> 2 * i & 1) << 1 | (high >> 2 * i & 1) : 0;
				number = number * 3 + (flip && i < 16 ? 2 - w : w);
			}
			weights |= (uint32_t)Trits()[number] << n / 5 * 8;
		}
	}
	const uint64_t out[2] = { mode | 8 << 13 | ends << 17, ends >> 47 | (uint64_t)__builtin_bitreverse32(weights) << 32 };
	memcpy(to, out, 16);
	return true;
}

}
