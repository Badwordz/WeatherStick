// WeatherStick - text table, see lang.h
#include "lang.h"
uint8_t lang = L_EN;
const char* const LANG_NAME[L_COUNT]  = {"English", "Nederlands", "Deutsch", "Français", "中文"};
const char* const LANG_CODE[L_COUNT]  = {"en", "nl", "de", "fr", "zh"};
const char* const LANG_VOICE[L_COUNT] = {"en", "nl", "de", "fr", "zh-CN"};
#define X(id, en, nl, de, fr, zh) {en, nl, de, fr, zh},
static const char* const TXT[T_COUNT][L_COUNT] = {TEXTS};
#undef X
const char* T(int id) { return TXT[id][lang < L_COUNT ? lang : 0]; }
