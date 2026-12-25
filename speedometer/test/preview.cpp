// Scrie bordul ca imagine PPM: preview <kmh> <rpm> <fisier.ppm> [harta560.ppm | indicatii.cards]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
  static CardReceiver receiver; static NavCards cards;
  if (n > 4 && strstr(a[4], ".cards")) {  // [id][lungime u32][date], trimise in bucati ca prin Bluetooth
    FILE* m = fopen(a[4], "rb"); if (!m) return 1;
    for (int id; (id = fgetc(m)) != EOF;) {
      size_t len = 0; for (int i = 0; i < 4; i++) len = len << 8 | fgetc(m);
      std::vector<uint8_t> d(len); if (fread(d.data(), 1, len, m) != len) return 1;
      CardReceiver::Result r = CardReceiver::NOTHING;
      for (size_t o = 0; o < len;) {
        size_t k = len - o < 500 ? len - o : 500;
        std::vector<uint8_t> p = {(uint8_t)id, (uint8_t)((o == 0) | (o + k == len) * 2)};
        p.insert(p.end(), d.begin() + o, d.begin() + o + k);
        r = receiver.packet(p.data(), p.size(), cards); o += k;
      }
      if (r != CardReceiver::UPDATED) { puts("imagine respinsa"); return 1; }
    }
    fclose(m); s.cards = &cards;
  } else if (n > 4) {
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
