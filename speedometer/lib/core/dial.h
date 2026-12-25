// Desenarea cadranului rotund 480x480 intr-un framebuffer RGB565.
// Acelasi cod ruleaza pe ESP32 si in previzualizarea de pe PC.
#pragma once
#include <stdint.h>

constexpr int DIAL = 480;
constexpr int DIAL_MAX_KMH = 120;

enum Lamp : uint8_t {
  LAMP_OIL = 1, LAMP_NEUTRAL = 2, LAMP_CHARGE = 4, LAMP_HIGHBEAM = 8, LAMP_TURN = 16
};

struct DialState {
  float kmh = 0;
  uint64_t totalMm = 0;
  uint64_t tripMm = 0;
  bool showTrip = false;
  uint8_t lamps = 0;          // masti Lamp, 1 = aprins
};

void drawBackground(uint16_t* fb);              // o singura data, la pornire
void drawDynamic(uint16_t* fb, const DialState& s);  // peste o copie a fundalului
