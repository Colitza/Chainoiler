#include <math.h>
#include <stdio.h>
#include <vector>
#include "../lib/core/frames.h"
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
  { // turatie: 3000 rpm, 1 scanteie/rotatie, cu ricoseuri de la bobina
    PulseCounter p; p.configure(4, rpmMinUs(1)); uint32_t t = 7;
    for (int i = 0; i < 10; i++, t += 20000) { CHECK(p.onPulse(t)); CHECK(!p.onPulse(t + 300)); }
    CHECK(fabsf(engineRpm(p.snapshot(), 1, t - 20000) - 3000) < 0.1f);
    CHECK(fabsf(engineRpm(p.snapshot(), 2, t - 20000) - 1500) < 0.1f);
    CHECK(engineRpm(p.snapshot(), 1, t + 600000) == 0);
  }
  CHECK(fabsf(ntcCelsius(1650) - 25) < 0.1f);
  CHECK(fabsf(ntcCelsius(300) - 87.7f) < 0.2f);  // 1 kohm
  CHECK(isnan(ntcCelsius(3300)) && isnan(ntcCelsius(0)));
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
  { // protocol: doua imagini primite octet cu octet, apoi gunoi
    uint8_t buf[16]; FrameParser p(buf, sizeof buf); int frames = 0;
    const uint8_t in[] = {'M','T','N','1',0,0,0,3,7,8,9,'M','T','N','1',0,0,0,1,5};
    for (uint8_t b : in) { CHECK(p.wanted() > 0); *p.target() = b;
      if (p.received(1)) { frames++; CHECK(buf[0] == (frames == 1 ? 7 : 5)); p.next(); } }
    CHECK(frames == 2 && !p.bad());
    const uint8_t big[] = {'M','T','N','1',0,0,0,17}, junk[] = {'G','E','T',' ','/',' ','H','T'}, neg[] = {'M','T','N','1',255,255,255,255};
    for (const uint8_t* h : {big, junk, neg}) { p.reset(); memcpy(p.target(), h, 8); p.received(8); CHECK(p.bad() && p.wanted() == 0); }
  }
  { // indicatii: imagine 4x2 in doua pachete; pachetele gresite nu strica ce e afisat
    static CardReceiver r; static NavCards c; const Card& k = c.card[CARD_DISTANCE - 1];
    const uint8_t a[] = {2, 1, 0, 4, 0, 2, 0x02}, b[] = {2, 2, 0xC4};       // 3x0, 5x3
    CHECK(r.packet(a, 7, c) == CardReceiver::ALIVE && k.w == 0);
    CHECK(r.packet(b, 3, c) == CardReceiver::UPDATED);
    CHECK(k.w == 4 && k.h == 2 && k.px[2] == 0 && k.px[3] == 3 && k.px[7] == 3);
    CHECK(r.packet(b, 3, c) == CardReceiver::NOTHING);                      // fara inceput
    const uint8_t over[] = {2, 3, 0, 4, 0, 2, 0xFF}, small[] = {2, 3, 0, 4, 0, 2, 0xC0}, huge[] = {2, 3, 255, 255, 255, 255, 0xFF}, badId[] = {9, 3, 0, 1, 0, 1, 0};
    for (const uint8_t* p : {over, small, huge, badId}) CHECK(r.packet(p, 7, c) == CardReceiver::NOTHING);
    CHECK(k.w == 4 && k.px[0] == 0);
    for (size_t n = 0; n < 6; n++) CHECK(r.packet(a, n, c) == CardReceiver::NOTHING);
    const uint8_t clr[] = {255, 3}; CHECK(r.packet(clr, 2, c) == CardReceiver::CLEARED && k.w == 0);
  }
  { // valori extreme: fara scriere in afara memoriei (rulat cu ASan)
    std::vector<uint16_t> bg(DIAL_PIXELS), fb(DIAL_PIXELS), col(ARC_CAPACITY); std::vector<uint32_t> pix(ARC_CAPACITY);
    DialLayers l; l.background = bg.data(); l.arcPix = pix.data(); l.arcCol = col.data();
    dialPrepare(l);
    CHECK(l.arcCount > 0 && l.arcCount < ARC_CAPACITY);  // arcul incape intreg
    for (float v : {-5.f, 0.f, 9999.f}) {
      DialState s; s.kmh = s.rpm = s.volts = s.tempC = v; s.minutes = 1439; s.totalMm = s.tripMm = ~0ull; s.lamps = 255;
      dialDraw(fb.data(), l, s);
      std::vector<uint16_t> nav(NAV_PIXELS, 0x1234); s.nav = nav.data();
      dialDraw(fb.data(), l, s);
      CHECK(fb[400 * DIAL + 400] == 0x1234);       // harta e in centru
      static NavCards full; for (int i = 0; i < CARD_COUNT; i++) { full.card[i].w = CARD_MAX[i].w; full.card[i].h = CARD_MAX[i].h; memset(full.card[i].px, 3, CARD_CAPACITY); }
      s.nav = nullptr; s.cards = &full; dialDraw(fb.data(), l, s);
      s.pin = 123456; dialDraw(fb.data(), l, s);
    }
    dialDraw(fb.data(), l, DialState());
  }
  puts(fails ? "ESEC" : "OK"); return fails != 0;
}
