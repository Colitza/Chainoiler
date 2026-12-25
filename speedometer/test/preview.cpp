// Scrie bordul ca imagine PPM: preview <kmh> <rpm> <fisier.ppm> [harta560.ppm]
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../lib/core/dial.h"
int main(int n, char** a) {
  if (n < 4) return 1;
  std::vector<uint16_t> bg(DIAL_PIXELS), fb(DIAL_PIXELS), col(ARC_CAPACITY); std::vector<uint32_t> pix(ARC_CAPACITY);
  DialLayers l; l.background = bg.data(); l.arcPix = pix.data(); l.arcCol = col.data();
  dialPrepare(l);
  DialState s; s.kmh = atof(a[1]); s.rpm = atof(a[2]);
  s.totalMm = 48213ull * 1000000; s.tripMm = 127400000; s.minutes = 740;
  bool run = s.rpm > 0;
  s.volts = run ? 14.1f : 12.4f; s.tempC = run ? 92 : 18;
  s.lamps = run ? LAMP_HIGHBEAM | LAMP_LEFT | LAMP_POSITION : LAMP_OIL | LAMP_CHARGE | LAMP_NEUTRAL;
  std::vector<uint16_t> nav(NAV_PIXELS);
  if (n > 4) {
    FILE* m = fopen(a[4], "rb"); int w = 0, h = 0;
    if (!m || fscanf(m, "P6 %d %d 255", &w, &h) != 2 || w != NAV_SIZE || h != NAV_SIZE) return 1;
    fgetc(m);
    for (uint16_t& p : nav) { int r = fgetc(m), g = fgetc(m), b = fgetc(m); p = (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
    fclose(m); s.nav = nav.data();
  }
  dialDraw(fb.data(), l, s);
  FILE* f = fopen(a[3], "wb"); if (!f) return 1;
  fprintf(f, "P6 %d %d 255\n", DIAL, DIAL);
  for (uint16_t p : fb) { fputc((p >> 11) * 255 / 31, f); fputc(((p >> 5) & 63) * 255 / 63, f); fputc((p & 31) * 255 / 31, f); }
  fclose(f);
}
