// Bitki ayarlari. Sicakliklar yetistirme kilavuzlarindan alindi (docs/watering.md, docs/tr/sulama.md).
// Nem ve sulama suresi baslangic degerleridir; kendi saksina gore degistir.
#pragma once
#include <Arduino.h>

struct Bitki {
  const char* ad;
  const char* kisa;       // TFT icin
  const char* ideal;      // panelde gosterilir
  float   fanAc, fanKapat;  // C
  uint8_t nemAlt, nemUst;   // %: altina inince sula, ustune cikinca dur
  uint8_t sure;             // bir sulamada pompa kac saniye calissin
};

constexpr uint8_t BITKI_SAYISI = 4;
constexpr uint8_t OZEL_BITKI = 3;  // panelden degistirilebilir

const Bitki BITKILER[BITKI_SAYISI] = {
  // ad                       kisa        ideal      fan ac/kapat  nem alt/ust  sure
  {"Arabidopsis",             "ARABIDOP", "21-24",   25.0, 23.0,   30, 60,      1},
  {"Setaria (yeşil kirpi darı)", "SETARIA",  "28-31",   32.0, 30.0,   40, 70,      2},
  {"Sorgum",                  "SORGUM",   "26-34",   34.0, 32.0,   30, 60,      3},
  {"Kendi bitkim",            "BITKIM",   "",        30.0, 28.0,   35, 65,      2},
};
