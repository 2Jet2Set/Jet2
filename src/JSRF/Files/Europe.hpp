/* Menu texts from a European disc (Europe.cpp) */
#ifndef EUROPE_HPP
#define EUROPE_HPP

// Tables of EuropeTables.inc that are statics of a function, so the game passes them in
enum eEUROPE {
#define EUROPE_BUILD(...)
#define EUROPE_ROWS(name, ...)
#define EUROPE_PAUSE(name, ...)
#define EUROPE_FLAT(name, ...)
#define EUROPE_RADIO(name, ...)
#define EUROPE_LOCAL(name, ...) EUROPE_##name,
#define EUROPE_LABELS(name, ...) EUROPE_##name,
#include "EuropeTables.inc"
#undef EUROPE_BUILD
#undef EUROPE_ROWS
#undef EUROPE_PAUSE
#undef EUROPE_FLAT
#undef EUROPE_RADIO
#undef EUROPE_LOCAL
#undef EUROPE_LABELS
	EUROPE_COUNT
};

// Fills the game's global tables with the chosen language's texts. Call once, before the game starts.
void EuropeTexts();
// Fills a function's flat table on the first call and returns it
char ** EuropeFlat(eEUROPE table, char ** texts);
// Returns the label list to draw: the game's, or one made from the European executable for the chosen language
void * EuropeLabels(eEUROPE table, void * labels);

#endif
