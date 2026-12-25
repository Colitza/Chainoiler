// Scrie cadranul ca imagine PPM: preview <kmh> <fisier.ppm> [trip]
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../lib/core/dial.h"
int main(int n, char** a) {
  if (n < 3) return 1;
  std::vector<uint16_t> fb(DIAL * DIAL); drawBackground(fb.data());
  DialState s; s.kmh = atof(a[1]); s.totalMm = 48213ull * 1000000; s.tripMm = 127400000; s.showTrip = n > 3;
  s.lamps = s.kmh < 1 ? (LAMP_OIL | LAMP_CHARGE | LAMP_NEUTRAL) : (LAMP_HIGHBEAM | LAMP_TURN);
  drawDynamic(fb.data(), s);
  FILE* f = fopen(a[2], "wb"); if (!f) return 1;
  fprintf(f, "P6 %d %d 255\n", DIAL, DIAL);
  for (uint16_t p : fb) { fputc((p >> 11) * 255 / 31, f); fputc(((p >> 5) & 63) * 255 / 63, f); fputc((p & 31) * 255 / 31, f); }
  fclose(f);
}
