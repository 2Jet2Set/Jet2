// Textures that give off light in HDR, by hash (textures.cpp)
#pragma once
#include <stdint.h>

struct Glow {
	uint64_t hash;
	float nits;                   // of a full white texel
	float bright, colour, warm;   // minimums for a texel to be lit: largest channel, largest - smallest, yellow. -1 for
								  // any.
};
constexpr Glow GLOWS[] = {
	// 99th Street: neon on black sheets
	{ 0x034d2bda4e216476, 1400, 0.35, -1, -1 },   // neon: AM7, R, SELECT, SPA rainbow
	{ 0x1e6cd98103dce909, 1400, 0.35, -1, -1 },   // neon: the beer geisha
	{ 0xa4ed9fd58575c52d, 1400, 0.35, -1, -1 },   // neon: the sake samurai
	{ 0x524cdd4af1acd437, 1400, 0.35, -1, -1 },   // neon: the car
	{ 0xbd848632b1116c11, 1400, 0.35, 0.15, -1 },   // neon: blue restaurant letters
	{ 0xef68bcc9d7bbe89e, 1400, 0.35, 0.15, -1 },   // neon: blue restaurant letters
	{ 0xd30da1b87250890d, 1000, 0.4, 0.3, -1 },   // neon: the wave and fans
	{ 0x34debdc443482042, 1000, 0.4, 0.3, -1 },   // neon: the wave and fans
	{ 0xbb15d76291bc1562, 1000, 0.4, 0.2, -1 },   // neon: signs
	{ 0x1fba22c9b3302caf, 1000, 0.4, 0.2, -1 },   // neon: signs
	{ 0x3aa77471e25e2887, 1000, 0.4, 0.2, -1 },   // neon: signs
	{ 0x5f8a682ed95b2350, 800, 0.45, 0.3, -1 },   // neon: the red and blue frames
	{ 0xe55eb57de9c49233, 800, 0.45, 0.3, -1 },   // neon: the red and blue frames
	{ 0xc0708f6ff5e795b1, 800, 0.45, 0.3, -1 },   // neon: karaoke
	{ 0x002a507ac8a3d62f, 800, 0.35, 0.3, -1 },   // neon: shops
	{ 0x25c315122e94e11d, 800, 0.35, 0.3, -1 },   // neon: shops
	{ 0x5e7f5a5eb89ddc65, 1000, 0.45, 0.35, -1 },   // neon: 7
	{ 0xe91af839d64946bb, 1000, 0.45, 0.35, -1 },   // neon: 7
	{ 0x4895aac33b4b2afd, 800, 0.4, 0.3, -1 },   // neon: burgers
	{ 0x1a297fe858bf3707, 800, 0.4, 0.3, -1 },   // neon: sushi
	{ 0x587cab11845c234a, 800, 0.4, 0.3, -1 },   // neon: ramen
	{ 0x5fae52a65623bad7, 600, 0.5, 0.35, -1 },   // neon: small signs
	{ 0xddef558f8bc6266e, 1000, 0.45, 0.3, -1 },   // neon: the eikaiwa column
	{ 0xf7f268fb111a414f, 1200, 0.5, 0.25, -1 },   // neon: the pink diamonds
	{ 0x0a793b07e8ecaa72, 800, 0.5, 0.3, -1 },   // neon: the vending front
	{ 0x3309148d3f420f6c, 800, 0.5, 0.4, -1 },   // neon: karaoke van
	{ 0x300ea1dad374a4cd, 600, 0.55, 0.4, -1 },   // signs: Taiwan yakiniku
	{ 0xf7e822c60409dea9, 600, 0.55, 0.4, -1 },   // signs: Taiwan yakiniku
	{ 0x690fbe12d66868bd, 800, 0.5, 0.45, -1 },   // neon: the purple sign
	{ 0x578024074eeb55ae, 600, 0.55, -1, 0.1 },   // windows: the bar
	// 99th Street: bulbs, lanterns, lit windows
	{ 0x54cecc1026789f31, 1600, 0.6, -1, -1 },   // bulbs: pink and green
	{ 0xef466d36725ea576, 1600, 0.6, -1, -1 },   // bulbs: warm
	{ 0xf8c9b0347bcb989b, 1600, 0.6, -1, -1 },   // bulbs: orange and blue
	{ 0xe5249ec19202be22, 1000, 0.75, -1, 0.1 },   // bulbs: the marquee
	{ 0xfb6f277f1adf3bb1, 800, 0.7, -1, 0.1 },   // bulbs: the arches
	{ 0x9889bda1e8167530, 800, 0.75, -1, -1 },   // lanterns
	{ 0x7dbe961a6a2ec06a, 600, 0.55, -1, 0.2 },   // windows
	{ 0xb58b3264dbabea91, 600, 0.55, -1, 0.2 },   // windows
	{ 0x77eeac6c8711b9bd, 500, 0.6, -1, 0.2 },   // windows
	{ 0x434d80c917dec4ed, 500, 0.6, -1, 0.2 },   // windows
	{ 0xa3c6974d5feeff0b, 600, 0.55, -1, 0.2 },   // windows
	{ 0x287b267d54dbbd4f, 500, 0.6, -1, 0.2 },   // windows
	{ 0x920b27dfd07bd4da, 500, 0.6, -1, 0.2 },   // windows
	{ 0x5ea6203595185953, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0x636285e1fed5439e, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0x9e4dc7008b32b178, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0x90dc91b6347aa39b, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0x192c0458e705d691, 500, 0.4, -1, -1 },   // windows: the towers
	{ 0xa0ac2735768c373b, 600, 0.55, -1, -1 },   // windows: the towers
	{ 0xa2438d045cd53334, 500, 0.3, -1, -1 },   // windows: the towers
	{ 0xb651850648c97690, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0xc39f18e2a04ae404, 500, 0.4, -1, -1 },   // windows: the towers
	{ 0x85d266223fca4cee, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0x2631985eea206c48, 500, 0.3, -1, -1 },   // windows: the skyline
	{ 0xa7bc0ff0e4b5ec34, 400, 0.25, -1, -1 },   // windows: the skyline
	{ 0x806231f4ca264af7, 600, 0.2, -1, -1 },   // the stars
	{ 0xd50a658048cc15e7, 600, 0.7, -1, -1 },   // lanterns: paper
	{ 0x0d5ac17a17f5e806, 400, 0.75, -1, -1 },   // the shops, inside
	{ 0x1d0991e77f8a9f42, 600, 0.6, 0.4, -1 },   // signs: fruit
	{ 0x2f7000fffb8dd552, 600, 0.5, 0.45, -1 },   // signs: rental
	{ 0x48bf1f14dfd8eb96, 600, 0.6, 0.4, 0.2 },   // signs: Toy Boo
	{ 0x6733911f1bb4248e, 1000, 0.55, 0.35, -1 },   // the ticker
	{ 0x3bbaeb31c3879665, 700, 0.6, 0.35, -1 },   // the blue screens
	{ 0x3bb5e11500dc77ab, 1000, 0.8, 0.05, -1 },   // bulbs: the noodle shop
	{ 0xd4cd20b6aa0909b5, 500, 0.6, 0.4, -1 },   // vending machines
	{ 0x6bef4d5eb91b9936, 500, 0.6, 0.4, -1 },   // vending machines
	{ 0xa9de33fbf28afc0c, 500, 0.6, 0.45, -1 },   // the convenience store
	{ 0x2cde58c28bd47fd5, 2000, 0.15, -1, -1 },   // the stop lights and turn signals
	// Sky Dinosaurian Square
	{ 0x44f765acd401cca7, 600, 0.6, -1, -1 },   // windows: the towers
	{ 0x46d865edae66efa8, 1200, 0.6, -1, -1 },   // bulbs: round the signs
	{ 0xee801fedbc721bd3, 1200, 0.8, -1, 0.1 },   // bulbs: the ticket stand
	{ 0x4ef94a20081b1ecc, 1200, 0.6, 0.5, -1 },   // the green tubes
	{ 0xf8f779c8c5f69cec, 1200, 0.6, 0.5, 0.3 },   // the yellow tubes
	{ 0x819cd2cc3cb79c2e, 800, 0.5, 0.5, -1 },   // signs: Rocket, Fire
	{ 0xa905a410499c89b3, 1200, 0.5, 0.5, -1 },   // fire
	{ 0xc341f9cccf5ebfd4, 1000, 0.5, 0.5, -1 },   // lava
	// the Skyscraper district, the Expo site
	{ 0x237f62292e3c8122, 600, 0.7, -1, -1 },   // windows
	{ 0x386a7a772cbf7bb0, 1600, 0.5, 0.3, -1 },   // the pink tube
	{ 0xf818f2639abb2597, 800, 0.5, 0.3, -1 },   // the blue screens
	{ 0x9389f339db9825b0, 800, 0.6, 0.35, -1 },   // the blue strip
	{ 0x9f96901b99cb8a47, 1200, 0.6, -1, -1 },   // lights: the ceiling
	{ 0x0dbce463f07f90b9, 1000, 0.75, -1, -1 },   // lights: the corridor
	{ 0x21f72f59a0fd8130, 1000, 0.5, 0.3, -1 },   // the equalizer
	// effects from characters and enemies
	{ 0x736d05a1ed7f7144, 2400, 0.1, -1, -1 },   // sparks
	{ 0x29c878fcc8482ada, 2400, 0.1, -1, -1 },   // sparks
	{ 0x28430bbadcfee9a0, 2000, 0.1, -1, -1 },   // sparks
	{ 0xea50855976a65f67, 2000, 0.1, -1, -1 },   // sparks
	{ 0xab7d329a23a9ee89, 2400, 0.1, -1, -1 },   // a glint
	{ 0x338e65e71acbfc59, 2400, 0.1, -1, -1 },   // a flare
	{ 0xf895bf8c54b5e2b7, 2400, 0.1, -1, -1 },   // a flare
	{ 0x27a33313565ba578, 2000, 0.1, -1, -1 },   // a flare
	{ 0x813588b2ed530dbe, 2000, 0.1, -1, -1 },   // a flare
	{ 0xf4b481cdac6c59ff, 2400, 0.1, -1, -1 },   // a flare
	{ 0x1c8cf04082e22e19, 1600, 0.2, -1, -1 },   // a blast
	{ 0x09b22da1299c21d2, 1600, 0.2, -1, -1 },   // fire
	{ 0xc1552463fc7ff746, 1600, 0.3, 0.2, -1 },   // fire
	{ 0x5275fd666ed922b7, 2400, 0.2, -1, -1 },   // lightning
	{ 0x7658bb78ca26f5f9, 2400, 0.2, -1, -1 },   // lightning
	{ 0xc609cb0e3fa2b0ed, 2400, 0.2, -1, -1 },   // lightning
	{ 0x1c8a4d2237e70b17, 2400, 0.2, -1, -1 },   // lightning
	{ 0x8639cbbfbd149f9a, 1600, 0.3, -1, -1 },   // a plasma
	{ 0xc10aedbfda36a8ec, 1000, 0.4, 0.2, -1 },   // the four lights
	{ 0xde4affc9127afdb2, 1600, 0.4, -1, -1 },   // a beam
	{ 0xe88d472da71504fc, 1600, 0.4, -1, -1 },   // a beam
	{ 0x13d9cbfcbcd9359f, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0xa1be25f2e3a73902, 500, 0.35, -1, -1 },   // windows: the towers
	{ 0xaaff855fe07653b5, 600, 0.8, -1, -1 },   // lights: the rooms
	{ 0xcead5f603c35aec2, 800, 0.8, -1, -1 },   // lights: the rooms
	{ 0xe2dbe29fa74c66c1, 800, 0.8, -1, -1 },   // lights: the rooms
	{ 0xe47e0a236f435c4d, 800, 0.8, -1, -1 },   // lights: the rooms
	{ 0xf61ad5dba8189408, 800, 0.8, -1, -1 },   // lights: the rooms
	{ 0xf6b155744b280094, 800, 0.8, -1, -1 },   // lights: the rooms
};
constexpr float GLOW_MOST = [] { float most = 0; for (const Glow & g : GLOWS) if (g.nits > most) most = g.nits; return most; }();

struct GlowMap {   // average light of each part of a texture, in nits
	static constexpr int SIDE = 64;
	float light[SIDE][SIDE][3];
};

inline const Glow * GlowOf(uint64_t hash) {
	for (const Glow & g : GLOWS) if (g.hash == hash) return &g;
	return nullptr;
}
