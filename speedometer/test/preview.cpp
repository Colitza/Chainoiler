// Scrie bordul ca imagine PPM: preview <kmh> <rpm> <fisier.ppm>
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
  dialDraw(fb.data(), l, s);
  FILE* f = fopen(a[3], "wb"); if (!f) return 1;
  fprintf(f, "P6 %d %d 255\n", DIAL, DIAL);
  for (uint16_t p : fb) { fputc((p >> 11) * 255 / 31, f); fputc(((p >> 5) & 63) * 255 / 63, f); fputc((p & 31) * 255 / 31, f); }
  fclose(f);
}
