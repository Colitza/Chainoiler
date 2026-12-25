// Desenarea bordului rotund 800x800 in RGB565.
// Acelasi cod ruleaza pe ESP32 si in previzualizarea de pe PC.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include "cards.h"

constexpr int DIAL = 800;
constexpr size_t DIAL_PIXELS = (size_t)DIAL * DIAL;
// Harta de la telefon: patrat din care se vede cercul central.
constexpr int NAV_SIZE = 560;
constexpr size_t NAV_PIXELS = (size_t)NAV_SIZE * NAV_SIZE;
constexpr int DIAL_MAX_RPM = 7000;
constexpr int DIAL_RED_RPM = 6000;   // estimare: pune turatia maxima din manualul tau

enum Lamp : uint8_t {
  LAMP_OIL = 1, LAMP_NEUTRAL = 2, LAMP_CHARGE = 4, LAMP_HIGHBEAM = 8,
  LAMP_LEFT = 16, LAMP_RIGHT = 32, LAMP_POSITION = 64
};

struct DialState {
  float kmh = 0;
  float rpm = 0;
  float volts = NAN;     // NAN = nemasurat
  float tempC = NAN;     // NAN = senzor neconectat
  int minutes = -1;      // minute de la miezul noptii; -1 = ceas nesetat
  uint64_t totalMm = 0;
  uint64_t tripMm = 0;
  uint8_t lamps = 0;     // masti Lamp, 1 = aprins
  const uint16_t* nav = nullptr;  // NAV_PIXELS, sau nullptr = bordul normal
  const NavCards* cards = nullptr;  // indicatii de viraj, daca nu e harta
  int32_t pin = -1;                 // codul de asociere Bluetooth, cat e cerut
};

// Memoria e data din afara (PSRAM pe ESP32). Fiecare camp: DIAL_PIXELS elemente,
// iar arcPix/arcCol: ARC_CAPACITY.
constexpr size_t ARC_CAPACITY = 130000;
struct DialLayers {
  uint16_t* background = nullptr;
  uint32_t* arcPix = nullptr;   // unghi << 20 | pozitie, sortat dupa unghi
  uint16_t* arcCol = nullptr;   // culoarea aprinsa
  size_t arcCount = 0;
};

void dialPrepare(DialLayers& l);  // o singura data, la pornire
void dialDraw(uint16_t* fb, const DialLayers& l, const DialState& s);
