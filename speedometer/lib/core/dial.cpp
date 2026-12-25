#include "dial.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

namespace {
constexpr uint16_t rgb(int r, int g, int b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
constexpr uint16_t WHITE = rgb(250, 250, 250), GREY = rgb(165, 170, 178), DIM = rgb(46, 49, 54),
                   PANEL = rgb(12, 13, 16), RED = rgb(255, 40, 30), GREEN = rgb(40, 230, 70),
                   BLUE = rgb(50, 110, 255), AMBER = rgb(255, 170, 0), BLACK = 0;
constexpr float C = DIAL / 2.0f, PI_F = 3.14159265f;
// Unghiuri pe ecran: 180 = stanga, 270 = sus, 360 = dreapta.
constexpr float ARC_START = 172, ARC_SWEEP = 196, R_IN = 292, R_OUT = 384;
constexpr uint32_t OFF_MASK = 0xFFFFF, ANG_MAX = 4095;
struct P { float x, y; };

inline void blend(uint16_t& d, uint16_t s, float a) {
  if (a <= 0) return;
  if (a >= 1) { d = s; return; }
  int k = (int)(a * 32);
  int r = d >> 11, g = (d >> 5) & 63, b = d & 31;
  r += (((s >> 11) - r) * k) / 32;
  g += ((((s >> 5) & 63) - g) * k) / 32;
  b += (((s & 31) - b) * k) / 32;
  d = (uint16_t)((r << 11) | (g << 5) | b);
}
inline int clampPix(float v) { return v < 0 ? 0 : (v > DIAL - 1 ? DIAL - 1 : (int)v); }
P polar(float deg, float r) { float a = deg * PI_F / 180; return {C + r * cosf(a), C + r * sinf(a)}; }

// Linie groasa, capete rotunde, margini netede.
void line(uint16_t* fb, P p, P q, float w, uint16_t col) {
  float r = w / 2, dx = q.x - p.x, dy = q.y - p.y, len2 = dx * dx + dy * dy;
  int ax = clampPix(fminf(p.x, q.x) - r - 1), bx = clampPix(fmaxf(p.x, q.x) + r + 2);
  int ay = clampPix(fminf(p.y, q.y) - r - 1), by = clampPix(fmaxf(p.y, q.y) + r + 2);
  float out2 = (r + 0.5f) * (r + 0.5f);
  for (int y = ay; y <= by; y++)
    for (int x = ax; x <= bx; x++) {
      float px = x - p.x, py = y - p.y;
      float t = len2 > 0 ? (px * dx + py * dy) / len2 : 0;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      float ex = px - t * dx, ey = py - t * dy, d2 = ex * ex + ey * ey;
      if (d2 < out2) blend(fb[y * DIAL + x], col, r + 0.5f - sqrtf(d2));
    }
}
// Poligon convex plin, varfuri in sensul acelor de ceas pe ecran.
void poly(uint16_t* fb, const P* v, int n, uint16_t col) {
  float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (int i = 0; i < n; i++) { x0 = fminf(x0, v[i].x); x1 = fmaxf(x1, v[i].x); y0 = fminf(y0, v[i].y); y1 = fmaxf(y1, v[i].y); }
  for (int y = clampPix(y0 - 1); y <= clampPix(y1 + 1); y++)
    for (int x = clampPix(x0 - 1); x <= clampPix(x1 + 1); x++) {
      float d = 1e9f;
      for (int i = 0; i < n; i++) {
        P a = v[i], b = v[(i + 1) % n];
        float ex = b.x - a.x, ey = b.y - a.y;
        d = fminf(d, (ex * (y - a.y) - ey * (x - a.x)) / sqrtf(ex * ex + ey * ey));
      }
      blend(fb[y * DIAL + x], col, d + 0.5f);
    }
}
void arc(uint16_t* fb, float r, float a0, float a1, float w, uint16_t c) {
  int n = (int)((a1 - a0) / 2) + 1;
  for (int i = 0; i < n; i++)
    line(fb, polar(a0 + (a1 - a0) * i / n, r), polar(a0 + (a1 - a0) * (i + 1) / n, r), w, c);
}

// Font din linii pe o grila 4x6: grupuri "xyxy".
const char* glyph(char c) {
  switch (c) {
    case '0': case 'O': return "10303041414545363616160505010110";
    case '1': return "022020202026";
    case '2': return "011010303041414242060646";
    case '3': return "01101030304141424233331333444445453636161605";
    case '4': return "3036300404444444";
    case '5': return "4000000303333344444545363606";
    case '6': return "401010010105051616363645454444333303";
    case '7': return "0040401616161616";
    case '8': return "103030414142423333131302020101103344444545363616160505040413";
    case '9': return "431313020201011010303041414545363616";
    case '/': return "0640";
    case '-': return "0343";
    case 'k': return "000604422346";
    case 'm': return "0602021212232326233232434346";
    case 'h': return "00060312123232434346";
    case 'x': return "02464206";
    case 'r': return "020604121232";
    case 'o': return "12323243434545363616160505030312";
    case 't': return "2025253636460242";
    case 'i': return "2226";
    case 'n': return "02060312123232434346";
    case 'C': return "4130301010010105051616363645";
    case '*': return "2030303131212120";  // grad
    case 'D': return "000600303041414545360636";
    case 'E': return "40000006064603330333";
    case 'M': return "0600002323404046";
    case 'N': return "060000464640";
    case 'P': return "060000303041414242333303";
    case 'R': return "0600003030414142423333032346";
    case 'T': return "004020262026";
    case 'F': return "400000060333";
    case 'A': return "062020461434";
    case 'L': return "00060646";
    case 'I': return "2026";
    case 'V': return "00262640";
    default: return "";
  }
}
float advance(char c) { return c == '.' || c == ':' || c == 'i' ? 2.6f : 5.6f; }
float textWidth(const char* s, float u) {
  float w = -1.6f * u;
  for (; *s; s++) w += advance(*s) * u;
  return w;
}
// `slant` inclina literele, ca pe bordurile sport.
void text(uint16_t* fb, const char* s, float cx, float cy, float u, float w, uint16_t col, float slant = 0) {
  float x = cx - textWidth(s, u) / 2, y = cy - 3 * u;
  auto pt = [&](float gx, float gy) { return P{x + gx * u + (3 - gy) * u * slant, y + gy * u}; };
  for (; *s; x += advance(*s) * u, s++) {
    if (*s == '.') { line(fb, pt(0.5f, 6), pt(0.5f, 6), w * 1.3f, col); continue; }
    if (*s == ':') { line(fb, pt(0.5f, 2), pt(0.5f, 2), w * 1.3f, col); line(fb, pt(0.5f, 5), pt(0.5f, 5), w * 1.3f, col); continue; }
    float off = *s == 'i' ? -1.5f : 0;
    for (const char* g = glyph(*s); g[0] && g[1] && g[2] && g[3]; g += 4)
      line(fb, pt(g[0] - '0' + off, g[1] - '0'), pt(g[2] - '0' + off, g[3] - '0'), w, col);
  }
}

float rpmDeg(float rpm) { return ARC_START + ARC_SWEEP * rpm / DIAL_MAX_RPM; }

void turnArrow(uint16_t* fb, float x, float y, int dir, uint16_t c) {
  P head[3], tail[4];
  if (dir < 0) {
    head[0] = {x - 26, y}; head[1] = {x + 2, y - 24}; head[2] = {x + 2, y + 24};
  } else {
    head[0] = {x + 26, y}; head[1] = {x - 2, y + 24}; head[2] = {x - 2, y - 24};
  }
  float a = dir < 0 ? x : x - 24, b = dir < 0 ? x + 24 : x;
  tail[0] = {a, y - 11}; tail[1] = {b, y - 11}; tail[2] = {b, y + 11}; tail[3] = {a, y + 11};
  poly(fb, head, 3, c); poly(fb, tail, 4, c);
}
void iconBattery(uint16_t* fb, float x, float y, uint16_t c) {
  P v[4] = {{x - 24, y - 13}, {x + 24, y - 13}, {x + 24, y + 17}, {x - 24, y + 17}};
  for (int i = 0; i < 4; i++) line(fb, v[i], v[(i + 1) % 4], 4, c);
  line(fb, {x - 14, y - 18}, {x - 8, y - 18}, 6, c); line(fb, {x + 8, y - 18}, {x + 14, y - 18}, 6, c);
  line(fb, {x - 16, y + 2}, {x - 6, y + 2}, 3.5f, c);
  line(fb, {x + 6, y + 2}, {x + 16, y + 2}, 3.5f, c); line(fb, {x + 11, y - 3}, {x + 11, y + 7}, 3.5f, c);
}
void iconOil(uint16_t* fb, float x, float y, uint16_t c) {
  P body[4] = {{x - 18, y - 6}, {x + 12, y - 6}, {x + 6, y + 14}, {x - 18, y + 14}};
  poly(fb, body, 4, c);
  line(fb, {x + 6, y + 6}, {x + 30, y - 8}, 5, c);             // cioc
  line(fb, {x - 18, y - 2}, {x - 29, y - 7}, 4, c);            // maner
  line(fb, {x - 29, y - 7}, {x - 27, y + 3}, 4, c); line(fb, {x - 27, y + 3}, {x - 18, y + 7}, 4, c);
  line(fb, {x - 4, y - 8}, {x - 4, y - 15}, 4, c); line(fb, {x - 11, y - 16}, {x + 3, y - 16}, 4, c);
  line(fb, {x + 33, y + 4}, {x + 33, y + 8}, 5, c);            // picatura
}
// Far: jumatate de disc cu raze; `both` = lumini de pozitie (doua faruri).
void lampShape(uint16_t* fb, float x, float y, int dir, float s, uint16_t c) {
  P v[12];
  for (int i = 0; i < 12; i++) {
    float a = (-90 + 180.0f * i / 11) * PI_F / 180;
    v[i] = {x + 15 * s * cosf(a), y + 16 * s * sinf(a)};
  }
  if (dir < 0) for (int i = 0; i < 12; i++) {
    float a = (90 + 180.0f * i / 11) * PI_F / 180;
    v[i] = {x + 15 * s * cosf(a), y + 16 * s * sinf(a)};
  }
  poly(fb, v, 12, c);
}
void iconHighBeam(uint16_t* fb, float x, float y, uint16_t c) {
  lampShape(fb, x + 6, y, 1, 1.05f, c);
  for (int i = -2; i <= 2; i++) line(fb, {x - 24, y + i * 7.5f}, {x - 2, y + i * 7.5f}, 3.5f, c);
}
void iconPosition(uint16_t* fb, float x, float y, uint16_t c) {
  lampShape(fb, x - 5, y, -1, 0.75f, c); lampShape(fb, x + 5, y, 1, 0.75f, c);
  for (int i = -1; i <= 1; i++) {
    line(fb, {x - 23, y + i * 9.0f}, {x - 32, y + i * 13.0f}, 3.5f, c);
    line(fb, {x + 23, y + i * 9.0f}, {x + 32, y + i * 13.0f}, 3.5f, c);
  }
}
void neutralBox(uint16_t* fb, bool on) {
  P v[4] = {{338, 540}, {462, 540}, {438, 608}, {362, 608}};
  poly(fb, v, 4, on ? rgb(10, 60, 22) : rgb(22, 24, 28));
  for (int i = 0; i < 4; i++) line(fb, v[i], v[(i + 1) % 4], 3, on ? GREEN : DIM);
  text(fb, "N", C, 574, 7, 9, on ? GREEN : DIM);
}
void icons(uint16_t* fb, uint8_t m, bool on) {
  auto col = [&](uint16_t c) { return on ? c : DIM; };
  if (m & LAMP_LEFT) turnArrow(fb, 232, 238, -1, col(GREEN));
  if (m & LAMP_RIGHT) turnArrow(fb, 568, 238, 1, col(GREEN));
  if (m & LAMP_NEUTRAL) neutralBox(fb, on);
  if (m & LAMP_CHARGE) iconBattery(fb, 247, 701, col(RED));
  if (m & LAMP_OIL) iconOil(fb, 347, 733, col(RED));
  if (m & LAMP_POSITION) iconPosition(fb, 453, 733, col(GREEN));
  if (m & LAMP_HIGHBEAM) iconHighBeam(fb, 553, 701, col(BLUE));
}

// Bare laterale: 8 segmente sub capetele arcului. frac 0..1, de jos in sus.
void sideBar(uint16_t* fb, bool left, float frac, uint16_t on, bool background) {
  constexpr int N = 8;
  int lit = background ? N : (int)(frac * N + 0.5f);
  for (int i = 0; i < N && i < lit; i++) {
    float d = 132 + i * 4.6f;
    float a = left ? d : 180 - d;
    line(fb, polar(a, 306), polar(a, 372), 11, background ? rgb(26, 28, 32) : on);
  }
}
void drawCard(uint16_t* fb, const Card& c, int cx, int cy, uint16_t col) {
  int x0 = cx - c.w / 2, y0 = cy - c.h / 2;
  for (int y = 0; y < c.h; y++)
    for (int x = 0; x < c.w; x++) {
      uint8_t v = c.px[y * c.w + x];
      if (v) blend(fb[(y0 + y) * DIAL + x0 + x], col, v / 3.0f);
    }
}

// Harta sau indicatiile in cercul central, cu viteza pe o banda jos si semnalizarile deasupra.
void navView(uint16_t* fb, const DialState& s, const char* speed) {
  constexpr int R = NAV_SIZE / 2, BAND = 150;  // banda incepe la 150 px sub centru
  for (int y = -R; y < R; y++) {
    int h = (int)sqrtf((float)(R * R - y * y));
    if (h > R - 1) h = R - 1;
    uint16_t* d = fb + ((int)C + y) * DIAL + (int)C - h;
    if (y >= BAND) {
      uint16_t bg = y < BAND + 3 ? GREY : PANEL;
      for (int i = 0; i < 2 * h; i++) d[i] = bg;
    } else if (!s.nav) {
      for (int i = 0; i < 2 * h; i++) d[i] = rgb(20, 22, 27);
    } else {
      memcpy(d, s.nav + (y + R) * NAV_SIZE + R - h, 2 * h * sizeof(uint16_t));
    }
  }
  if (!s.nav) {
    drawCard(fb, s.cards->card[CARD_ICON - 1], 400, 222, GREEN);
    drawCard(fb, s.cards->card[CARD_DISTANCE - 1], 400, 350, WHITE);
    drawCard(fb, s.cards->card[CARD_STREET - 1], 400, 446, WHITE);
    drawCard(fb, s.cards->card[CARD_ETA - 1], 400, 524, GREY);
  }
  text(fb, speed, C, 603, 13, 13, WHITE, 0.08f);
  text(fb, "km/h", C, 664, 2.4f, 2.6f, GREY);
  if (s.lamps & LAMP_NEUTRAL) text(fb, "N", 262, 590, 6, 8, GREEN);
  for (int dir = -1; dir <= 1; dir += 2)
    if (s.lamps & (dir < 0 ? LAMP_LEFT : LAMP_RIGHT)) {
      float x = C + dir * 180;
      line(fb, {x, 260}, {x, 260}, 84, PANEL);
      turnArrow(fb, x, 260, dir, GREEN);
    }
}
float frac(float v, float lo, float hi) { v = (v - lo) / (hi - lo); return v < 0 ? 0 : (v > 1 ? 1 : v); }
uint16_t voltColor(float v) { return v >= 11.8f && v <= 15.0f ? GREEN : RED; }
uint16_t tempColor(float t) { return t < 110 ? GREEN : (t < 125 ? AMBER : RED); }
}  // namespace

void dialPrepare(DialLayers& l) {
  uint16_t* fb = l.background;
  l.arcCount = 0;
  for (int y = 0; y < DIAL; y++)
    for (int x = 0; x < DIAL; x++) {
      uint16_t& p = fb[y * DIAL + x];
      p = BLACK;
      float dx = x - C, dy = y - C, r = sqrtf(dx * dx + dy * dy);
      if (r > 399) continue;
      p = PANEL;
      if (r < R_IN - 8) p = rgb(20, 22, 27);
      if (r < R_IN || r > R_OUT) continue;
      float deg = atan2f(dy, dx) * 180 / PI_F;
      if (deg < 90) deg += 360;
      float t = (deg - ARC_START) / ARC_SWEEP;
      if (t < 0 || t > 1) continue;
      bool red = t * DIAL_MAX_RPM >= DIAL_RED_RPM;
      float k = (r - R_IN) / (R_OUT - R_IN);
      p = red ? rgb(70, 14, 14) : rgb(30 + (int)(16 * k), 32 + (int)(17 * k), 37 + (int)(18 * k));
      if (l.arcCount < ARC_CAPACITY) {
        l.arcPix[l.arcCount++] = (uint32_t)(t * ANG_MAX) << 20 | (uint32_t)(y * DIAL + x);
      }
    }
  std::sort(l.arcPix, l.arcPix + l.arcCount);
  for (size_t i = 0; i < l.arcCount; i++) {
    int off = l.arcPix[i] & OFF_MASK;
    float dx = off % DIAL - C, dy = off / DIAL - C;
    float k = (sqrtf(dx * dx + dy * dy) - R_IN) / (R_OUT - R_IN);
    bool red = (float)(l.arcPix[i] >> 20) / ANG_MAX * DIAL_MAX_RPM >= DIAL_RED_RPM;
    l.arcCol[i] = red ? rgb(150 + (int)(105 * k), 20 + (int)(30 * k), 20)
                      : rgb((int)(110 * k * k), 80 + (int)(130 * k), 185 + (int)(70 * k));
  }

  arc(fb, 396, 0, 360, 4, rgb(70, 74, 82));
  arc(fb, R_IN - 5, 0, 360, 4, rgb(90, 95, 104));
  arc(fb, R_OUT + 3, rpmDeg(DIAL_RED_RPM), ARC_START + ARC_SWEEP, 6, RED);
  text(fb, "x1000 rot/min", C, 148, 2.9f, 3, GREY);
  text(fb, "km/h", 612, 402, 4, 4, GREY);
  icons(fb, 0xFF, false);
  sideBar(fb, true, 1, 0, true);
  sideBar(fb, false, 1, 0, true);
  text(fb, "DNEPR MT-10", C, 645, 2.6f, 2.8f, GREY);
}

void dialDraw(uint16_t* fb, const DialLayers& l, const DialState& s) {
  memcpy(fb, l.background, DIAL_PIXELS * 2);

  // Arcul turometrului: copiem doar pixelii pana la unghiul curent.
  float t = frac(s.rpm, 0, DIAL_MAX_RPM);
  if (t > 0) {
    size_t n = std::upper_bound(l.arcPix, l.arcPix + l.arcCount, (uint32_t)(t * ANG_MAX) << 20 | OFF_MASK) - l.arcPix;
    for (size_t i = 0; i < n; i++) fb[l.arcPix[i] & OFF_MASK] = l.arcCol[i];
    float a = ARC_START + ARC_SWEEP * t;
    line(fb, polar(a, R_IN + 3), polar(a, R_OUT - 3), 6, WHITE);
  }
  char b[24];
  for (int k = 0; k <= DIAL_MAX_RPM / 1000; k++) {  // peste arc, mereu lizibile
    float a = rpmDeg(k * 1000);
    if (k > 0 && k * 1000 < DIAL_MAX_RPM) line(fb, polar(a, 366), polar(a, 381), 5, WHITE);
    float at = k == 0 ? a + 5 : (k * 1000 == DIAL_MAX_RPM ? a - 5 : a);
    P p = polar(at, 332);
    snprintf(b, sizeof b, "%d", k);
    text(fb, b, p.x, p.y, 7.5f, 8, WHITE);
  }
  for (int h = 500; h < DIAL_MAX_RPM; h += 1000) line(fb, polar(rpmDeg(h), 372), polar(rpmDeg(h), 381), 4, WHITE);

  float v = s.kmh < 0 ? 0 : (s.kmh > 199 ? 199 : s.kmh);
  snprintf(b, sizeof b, "%d", (int)(v + 0.5f));
  if (s.pin >= 0) {
    snprintf(b, sizeof b, "%06ld", (long)(s.pin % 1000000));
    text(fb, "PIN TELEFON", C, 250, 4.5f, 4.5f, GREY);
    text(fb, b, C, 360, 12, 12, WHITE);
    icons(fb, s.lamps, true);
    return;
  }
  if (s.nav || s.cards) {
    navView(fb, s, b);
    if (!isnan(s.volts)) sideBar(fb, true, frac(s.volts, 11, 15), voltColor(s.volts), false);
    if (!isnan(s.tempC)) sideBar(fb, false, frac(s.tempC, 20, 140), tempColor(s.tempC), false);
    icons(fb, s.lamps & ~(LAMP_LEFT | LAMP_RIGHT | LAMP_NEUTRAL), true);
    return;
  }
  text(fb, b, C - 8, 342, 25, 25, WHITE, 0.08f);

  if (s.minutes >= 0) {
    snprintf(b, sizeof b, "%d:%02d", s.minutes / 60 % 24, s.minutes % 60);
    text(fb, b, C, 205, 5, 5, WHITE);
  }
  unsigned long tr = (unsigned long)(s.tripMm / 100000 % 100000);
  snprintf(b, sizeof b, "TRIP  %lu.%lu km", tr / 10, tr % 10);
  text(fb, b, C, 462, 4.2f, 4.2f, WHITE);
  snprintf(b, sizeof b, "%06lu km", (unsigned long)(s.totalMm / 1000000 % 1000000));
  text(fb, b, C, 508, 3.4f, 3.4f, GREY);

  if (!isnan(s.volts)) {
    sideBar(fb, true, frac(s.volts, 11, 15), voltColor(s.volts), false);
    snprintf(b, sizeof b, "%.1fV", (double)(s.volts < 0 ? 0 : (s.volts > 99 ? 99 : s.volts)));
  } else snprintf(b, sizeof b, "--V");
  text(fb, b, 236, 578, 3.8f, 3.8f, WHITE);
  if (!isnan(s.tempC)) {
    int temp = s.tempC < -40 ? -40 : (s.tempC > 300 ? 300 : (int)s.tempC);
    sideBar(fb, false, frac(s.tempC, 20, 140), tempColor(s.tempC), false);
    snprintf(b, sizeof b, "%d*C", temp);
  } else snprintf(b, sizeof b, "--*C");
  text(fb, b, 564, 578, 3.8f, 3.8f, WHITE);

  icons(fb, s.lamps, true);
}
