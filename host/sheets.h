// The HD pictures in hd/, compiled in. Each is named after the hash of the texture it replaces.
#pragma once
#include <stdint.h>

static const uint8_t s_font0[] = {
#embed "../hd/6fd1bba934f5c9ee_font0.png"
};
static const uint8_t s_font1[] = {
#embed "../hd/ba8795473a6be39d_font1.png"
};
#ifndef SHEETS_FONT_ONLY   // the launcher
static const uint8_t s_font1Europe[] = {
#embed "../hd/9f22cbf97cb32e28_font1.png"
};
static const uint8_t s_font2[] = {
#embed "../hd/035d700dbaf4912a_font2.png"
};
static const uint8_t s_font3[] = {
#embed "../hd/dec548745d15a0cc_font3.png"
};
static const uint8_t s_font4[] = {
#embed "../hd/126f660752d74a52_font4.png"
};
static const uint8_t s_font5[] = {
#embed "../hd/3b19af53b889b390_font5.png"
};
static const uint8_t s_menuJapanese[] = {
#embed "../hd/471a6a264441a034.png"
};
static const uint8_t s_menu[] = {
#embed "../hd/e49049ae7d050019.png"
};
static const uint8_t s_menuPlayStation[] = {
#embed "../hd/ps_e49049ae7d050019.png"
};
static const uint8_t s_title[] = {
#embed "../hd/4a91a3a993ca8fd4.png"
};
static const uint8_t s_titleFrench[] = {
#embed "../hd/55b8fd2fa732d202.png"
};
static const uint8_t s_titleGerman[] = {
#embed "../hd/c852ce7ae0e8b384.png"
};
static const uint8_t s_titleSpanish[] = {
#embed "../hd/95f29a3ce9b35567.png"
};
static const uint8_t s_titleItalian[] = {
#embed "../hd/4dbb4cc425ef5ed9.png"
};
// The menu sheet's L and R in the languages that have their own
static const uint8_t s_lettersFrench[] = {
#embed "../hd/e56bbf90eafbd575_lr.png"
};
static const uint8_t s_lettersSpanish[] = {
#embed "../hd/2903604f609789db_lr.png"
};
static const uint8_t s_lettersItalian[] = {
#embed "../hd/5e3071b924ade730_lr.png"
};
static const uint8_t s_hud[] = {
#embed "../hd/59dbbffedf4c42fe.png"
};
static const uint8_t s_copyright[] = {
#embed "../hd/f56173a73cbd7111.png"
};
#endif
