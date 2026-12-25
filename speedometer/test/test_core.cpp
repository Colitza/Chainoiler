#include <math.h>
#include <stdio.h>
#include <vector>
#include "../lib/core/speed.h"
#include "../lib/core/dial.h"
static int fails = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); fails++; } } while (0)

int main() {
  WheelConfig c; c.circumferenceMm = 2000; c.magnets = 4;
  { // 500 mm / 30 ms = 60 km/h
    PulseCounter p; p.configure(c); uint32_t t = 1000;
    for (int i = 0; i < 9; i++, t += 30000) CHECK(p.onPulse(t));
    CHECK(fabsf(speedKmh(p.snapshot(), c, t - 30000) - 60) < 0.01f);
    CHECK(p.snapshot().pulses == 9);
    CHECK(!p.onPulse(t - 29000));                                   // parazit
    CHECK(p.snapshot().pulses == 9);
    CHECK(fabsf(speedKmh(p.snapshot(), c, t + 30000) - 30) < 0.01f); // franare
    CHECK(speedKmh(p.snapshot(), c, t + 3000000) == 0);
  }
  { // magneti montati neuniform: afisaj stabil
    PulseCounter p; p.configure(c); uint32_t t = 0; const uint32_t d[] = {25000, 35000, 28000, 32000};
    p.onPulse(t);
    for (int i = 0; i < 20; i++) { t += d[i % 4]; p.onPulse(t);
      if (i >= 4) CHECK(fabsf(speedKmh(p.snapshot(), c, t) - 60) < 0.01f); }
  }
  { // micros() trece prin zero
    PulseCounter p; p.configure(c); uint32_t t = 0xFFFFFFFFu - 45000;
    for (int i = 0; i < 6; i++, t += 30000) p.onPulse(t);
    CHECK(fabsf(speedKmh(p.snapshot(), c, t - 30000) - 60) < 0.01f);
  }
  { // un singur impuls nu inseamna viteza
    PulseCounter p; p.configure(c); p.onPulse(5); CHECK(speedKmh(p.snapshot(), c, 6) == 0);
  }
  { // rest pastrat: 2110/4 nu e intreg
    WheelConfig w; w.circumferenceMm = 2110; w.magnets = 4; Odometer o; o.load(1000, 0);
    for (int i = 0; i < 4000; i++) o.addPulses(1, w);
    CHECK(o.totalMm() == 1000 + 2110000ull); CHECK(o.tripMm() == 2110000ull);
    CHECK(o.shouldSave(false)); o.markSaved(); CHECK(!o.shouldSave(true));
    o.resetTrip(); CHECK(o.tripMm() == 0); CHECK(o.shouldSave(false)); CHECK(o.totalMm() == 2111000ull);
  }
  { // valori extreme: fara scriere in afara framebufferului (rulat cu ASan)
    std::vector<uint16_t> fb(DIAL * DIAL); drawBackground(fb.data());
    for (float v : {-5.f, 0.f, 120.f, 159.f}) { DialState s; s.kmh = v; s.totalMm = ~0ull; s.tripMm = ~0ull; s.lamps = 31; drawDynamic(fb.data(), s); s.showTrip = true; drawDynamic(fb.data(), s); }
  }
  puts(fails ? "ESEC" : "OK"); return fails != 0;
}
