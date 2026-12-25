#include "dial.h"
#include <math.h>
#include <stdio.h>

namespace {
constexpr uint16_t rgb(int r, int g, int b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
constexpr uint16_t BLACK = rgb(8, 8, 8), CREAM = rgb(240, 228, 196), DIM = rgb(120, 112, 92),
                   RED = rgb(230, 40, 24), GREEN = rgb(40, 210, 80), BLUE = rgb(50, 120, 255),
                   AMBER = rgb(255, 170, 0), OFF = rgb(38, 36, 32), CHROME = rgb(150, 150, 155);
constexpr float C = DIAL / 2.0f, PI_F = 3.14159265f;

inline void blend(uint16_t& d, uint16_t s, float a) {
  if (a >= 1) { d = s; return; }
  int k = (int)(a * 32);
  int r = d >> 11, g = (d >> 5) & 63, b = d & 31;
  r += (((s >> 11) - r) * k) / 32;
  g += ((((s >> 5) & 63) - g) * k) / 32;
  b += (((s & 31) - b) * k) / 32;
  d = (uint16_t)((r << 11) | (g << 5) | b);
}

// Singura primitiva: linie groasa, capete rotunde, margini netede.
void line(uint16_t* fb, float x0, float y0, float x1, float y1, float w, uint16_t col) {
  float r = w / 2, dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
  int ax = (int)floorf(fminf(x0, x1) - r - 1), bx = (int)ceilf(fmaxf(x0, x1) + r + 1);
  int ay = (int)floorf(fminf(y0, y1) - r - 1), by = (int)ceilf(fmaxf(y0, y1) + r + 1);
  if (ax < 0) ax = 0;
  if (ay < 0) ay = 0;
  if (bx > DIAL - 1) bx = DIAL - 1;
  if (by > DIAL - 1) by = DIAL - 1;
  float out2 = (r + 0.5f) * (r + 0.5f);
  for (int y = ay; y <= by; y++)
    for (int x = ax; x <= bx; x++) {
      float px = x - x0, py = y - y0;
      float t = len2 > 0 ? (px * dx + py * dy) / len2 : 0;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      float ex = px - t * dx, ey = py - t * dy, d2 = ex * ex + ey * ey;
      if (d2 >= out2) continue;
      blend(fb[y * DIAL + x], col, r + 0.5f - sqrtf(d2));
    }
}
void disc(uint16_t* fb, float x, float y, float r, uint16_t c) { line(fb, x, y, x, y, 2 * r, c); }
void ring(uint16_t* fb, float r, float w, uint16_t c) {
  for (int i = 0; i < 180; i++) {
    float a = i * PI_F / 90, b = (i + 1) * PI_F / 90;
    line(fb, C + r * cosf(a), C + r * sinf(a), C + r * cosf(b), C + r * sinf(b), w, c);
  }
}

// Font din linii pe o grila 4x6: perechi de puncte "xyxy".
const char* glyph(char c) {
  switch (c) {
    case '0': return "10303041414545363616160505010110";
    case '1': return "0220202020262026";
    case '2': return "01101030304141424206064606464646";
    case '3': return "0110103030414142423333131333334444454536361616050505";
    case '4': return "3036300404444444";
    case '5': return "4000000303333344444545363606";
    case '6': return "30101001010505161636364545444433330303030303";
    case '7': return "0040401616161616";
    case '8': return "10303041414242333313130202010110133333444445453636161605050404131313";
    case '9': return "4313130202010110103030414145453636161616";
    case '.': return "0606";
    case '/': return "0640";
    case 'k': return "00060442244646462446";
    case 'm': return "0602020303121223232623323243434646";
    case 'h': return "000603121232324343464646";
    case 'A': return "0620204614341434";
    case 'B': return "000600303041414242333303333344444545360636";
    case 'E': return "40000006064603330333";
    case 'F': return "4000000603330333";
    case 'I': return "2026";
    case 'L': return "00060646";
    case 'N': return "0600004646404640";
    case 'O': return "10303041414545363616160505010110";
    case 'P': return "0600003030414142423333030333";
    case 'R': return "060000303041414242333303334633463346";
    case 'T': return "004020262026";
    case 'U': return "0005051616363645454045404540";
    case 'D': return "000600303041414545360636";
    default: return "";
  }
}
void text(uint16_t* fb, const char* s, float cx, float cy, float u, float w, uint16_t col) {
  int n = 0;
  for (const char* p = s; *p; p++) n++;
  float adv = 5.6f * u, x = cx - (n * adv - 1.6f * u) / 2, y = cy - 3 * u;
  for (; *s; s++, x += adv) {
    const char* g = glyph(*s);
    if (*s == '.') { disc(fb, x + 2 * u, y + 6 * u, w * 0.7f, col); continue; }
    for (; g[0] && g[1] && g[2] && g[3]; g += 4)
      line(fb, x + (g[0] - '0') * u, y + (g[1] - '0') * u, x + (g[2] - '0') * u, y + (g[3] - '0') * u, w, col);
  }
}

// 0 km/h la 225 grade (stanga jos), cursa de 270 grade in sensul acelor de ceas.
float angleFor(float kmh) { return (135.0f + 270.0f * kmh / DIAL_MAX_KMH) * PI_F / 180; }

struct LampPos { uint8_t mask; float x, y; uint16_t on; const char* label; };
// In sectorul de jos, unde acul nu ajunge niciodata.
const LampPos LAMPS[] = {
  {LAMP_OIL, 170, 394, RED, "U"}, {LAMP_CHARGE, 203, 417, RED, "B"},
  {LAMP_NEUTRAL, 240, 425, GREEN, "N"}, {LAMP_TURN, 277, 417, AMBER, "T"},
  {LAMP_HIGHBEAM, 310, 394, BLUE, "F"},
};
void lamp(uint16_t* fb, const LampPos& l, bool on) {
  disc(fb, l.x, l.y, 15, on ? l.on : OFF);
  text(fb, l.label, l.x, l.y, 2.2f, 2.6f, on ? BLACK : DIM);
}
}  // namespace

void drawBackground(uint16_t* fb) {
  for (int i = 0; i < DIAL * DIAL; i++) fb[i] = 0;
  disc(fb, C, C, 239, BLACK);
  ring(fb, 235, 7, CHROME);
  for (int v = 0; v <= DIAL_MAX_KMH; v += 5) {
    float a = angleFor(v), c = cosf(a), s = sinf(a);
    bool major = v % 20 == 0, mid = v % 10 == 0;
    float in = major ? 194 : (mid ? 203 : 211);
    line(fb, C + in * c, C + in * s, C + 222 * c, C + 222 * s, major ? 7 : (mid ? 4 : 2.5f), CREAM);
    if (major) {
      char b[8];
      snprintf(b, sizeof b, "%d", v);
      text(fb, b, C + 154 * c, C + 154 * s, 4.6f, 4.6f, CREAM);
    }
  }
  text(fb, "km/h", C, 158, 2.8f, 2.8f, DIM);
  for (const LampPos& l : LAMPS) lamp(fb, l, false);
}

void drawDynamic(uint16_t* fb, const DialState& s) {
  for (const LampPos& l : LAMPS) if (s.lamps & l.mask) lamp(fb, l, true);

  char b[16];
  if (s.showTrip) {
    unsigned long t = (unsigned long)(s.tripMm / 100000 % 100000);
    snprintf(b, sizeof b, "%lu.%lu", t / 10, t % 10);
  } else {
    snprintf(b, sizeof b, "%06lu", (unsigned long)(s.totalMm / 1000000 % 1000000));
  }
  text(fb, s.showTrip ? "PAR" : "TOTAL", C, 341, 1.8f, 2.2f, DIM);
  text(fb, b, C, 366, 3.2f, 3.4f, CREAM);

  float v = s.kmh < 0 ? 0 : s.kmh;
  float a = angleFor(v > DIAL_MAX_KMH ? DIAL_MAX_KMH : v), c = cosf(a), n = sinf(a);
  line(fb, C - 28 * c, C - 28 * n, C + 128 * c, C + 128 * n, 9, RED);
  line(fb, C + 128 * c, C + 128 * n, C + 200 * c, C + 200 * n, 5, RED);
  disc(fb, C, C, 20, CHROME);
  disc(fb, C, C, 14, BLACK);

  snprintf(b, sizeof b, "%d", (int)(v + 0.5f));
  text(fb, b, C, 300, 7.5f, 8, CREAM);
}
