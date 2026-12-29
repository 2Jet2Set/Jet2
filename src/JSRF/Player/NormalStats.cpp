// The stats that differ between characters, as in their .bin. The rest are defaultStats_MAYBE's, but for
// the speed while invincible.
#include "CPlayer.hpp"

static const struct {
	int stamina, cans;
	float sprayDelay;
	int damage[8];
	float accel, uphillLoss, turnSpread;
	int cornering;
	float railRadius, graffiti;
} STATS[24] = {
	{ 110, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.11574074f, 0.6944444f, 0.6f, 91, 7.5f, 6.0f },   // Beat
	{ 110, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.11574074f, 0.6944444f, 0.6f, 91, 7.5f, 6.0f },   // Corn
	{ 90, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.12962963f, 0.8796296f, 0.8f, 109, 7.5f, 4.5f },   // Gum
	{ 140, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.5092592f, 0.45000002f, 72, 7.5f, 8.0f },   // Combo
	{ 110, 30, 0.26000002f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.8796296f, 0.6f, 72, 10.0f, 4.5f },   // Rhyth
	{ 140, 25, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.12962963f, 0.5092592f, 0.45000002f, 72, 6.0f, 6.0f },   // Soda
	{ 110, 30, 0.26000002f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.8796296f, 0.6f, 72, 10.0f, 4.5f },   // Yoyo
	{ 110, 30, 0.26000002f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.8796296f, 0.6f, 72, 10.0f, 4.5f },   // NT-3000
	{ 140, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.8796296f, 0.6f, 72, 10.0f, 6.0f },   // Garam
	{ 140, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.8796296f, 0.6f, 72, 10.0f, 6.0f },   // Boogie
	{ 140, 25, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.12962963f, 0.5092592f, 0.45000002f, 72, 6.0f, 6.0f },   // Cube
	{ 70, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.13888888f, 1.0648148f, 0.95f, 127, 7.5f, 3.0f },   // Love Shockers
	{ 140, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.5092592f, 0.45000002f, 72, 7.5f, 8.0f },   // Poison Jam
	{ 180, 20, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.13888888f, 0.32407406f, 0.3f, 54, 4.5f, 6.0f },   // Noise Tank
	{ 70, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.13888888f, 1.0648148f, 0.95f, 127, 7.5f, 3.0f },   // Immortals
	{ 140, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.10185185f, 0.8796296f, 0.6f, 72, 10.0f, 6.0f },   // Doom Riders
	{ 90, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.12962963f, 0.8796296f, 0.8f, 109, 7.5f, 4.5f },   // Rapid 99
	{ 90, 30, 0.26000002f, { 9, 9, 18, 14, 30, 9, 5, 5 }, 0.11574074f, 0.6944444f, 0.6f, 91, 6.0f, 4.5f },   // Pots
	{ 180, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.09259259f, 0.32407406f, 0.3f, 54, 7.5f, 10.0f },   // Gouji
	{ 180, 20, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.13888888f, 0.32407406f, 0.3f, 54, 4.5f, 6.0f },   // Roboy
	{ 90, 35, 0.3f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.11574074f, 0.6944444f, 0.6f, 91, 7.5f, 6.0f },   // Clutch
	{ 90, 35, 0.3f, { 10, 10, 25, 10, 25, 15, 10, 10 }, 0.11574074f, 0.6944444f, 0.6f, 91, 7.5f, 6.0f },   // Jazz
	{ 220, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.09259259f, 0.32407406f, 0.3f, 54, 7.5f, 10.0f },   // A.KU.MU
	{ 110, 30, 0.27f, { 10, 10, 25, 10, 25, 15, 10, 15 }, 0.11574074f, 0.6944444f, 0.6f, 91, 7.5f, 6.0f },   // Zero Beat
};

// Online a mod's .bin doesn't change the stats
PlayerStats * NormalStats(UINT character, PlayerStats * file, BOOL mapped) {
	static PlayerStats stats[24], localMappedStats;
	if (character >= 24) return file;
	PlayerStats * s = mapped ? &localMappedStats : &stats[character];
	float voiceSeconds = file->voiceSeconds_MAYBE;
	*s = defaultStats_MAYBE;
	s->maxStamina = STATS[character].stamina;
	s->voiceSeconds_MAYBE = voiceSeconds;
	s->maxCans = STATS[character].cans;
	s->sprayDelay = STATS[character].sprayDelay;
	memcpy(&s->damageMisc, STATS[character].damage, sizeof STATS[character].damage);
	s->move[0].skateAccel = STATS[character].accel;
	s->move[0].uphillSpeedLoss = STATS[character].uphillLoss;
	s->move[0].turnSpread = STATS[character].turnSpread;
	s->move[0].cornering = STATS[character].cornering;
	s->move[0].railSearchRadius = s->move[1].railSearchRadius = STATS[character].railRadius;
	s->move[1].flatSkateSpeed = 2.3148148f;
	s->gStamina = STATS[character].graffiti;
	return s;
}
