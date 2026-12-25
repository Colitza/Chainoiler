// Bord digital pentru Dnepr MT-10: viteza, turatie, kilometraj, martori.
#include <Arduino.h>
#include <Preferences.h>
#include <sys/time.h>
#include <time.h>
#include "board.h"
#include "dial.h"
#include "display.h"
#include "navlink.h"
#include "speed.h"

static WheelConfig wheel;
static PulseCounter wheelPulses, sparkPulses;
static Odometer odo;
static Preferences prefs;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t countedPulses = 0;
static uint8_t sparksPerRev = 1, lampInvert = 0, brightness = 100;
static float voltScale = 7.8f;  // (68k + 10k) / 10k
static bool screen = false, demo = false;
static DialLayers layers;
static uint16_t* navImage = nullptr;
static String wifiName, wifiPass;

static const struct { int pin; uint8_t lamp; } LAMP_PINS[] = {
    {PIN_OIL, LAMP_OIL}, {PIN_CHARGE, LAMP_CHARGE}, {PIN_NEUTRAL, LAMP_NEUTRAL},
    {PIN_LEFT, LAMP_LEFT}, {PIN_RIGHT, LAMP_RIGHT}, {PIN_HIGHBEAM, LAMP_HIGHBEAM},
    {PIN_POSITION, LAMP_POSITION}};

static void IRAM_ATTR onWheel() {
  portENTER_CRITICAL_ISR(&mux);
  wheelPulses.onPulse(micros());
  portEXIT_CRITICAL_ISR(&mux);
}
static void IRAM_ATTR onSpark() {
  portENTER_CRITICAL_ISR(&mux);
  sparkPulses.onPulse(micros());
  portEXIT_CRITICAL_ISR(&mux);
}

static void applyConfig() {
  portENTER_CRITICAL(&mux);
  wheelPulses.configure(wheel);
  sparkPulses.configure(4, rpmMinUs(sparksPerRev));
  portEXIT_CRITICAL(&mux);
}
static void loadSettings() {
  prefs.begin("vitezometru", false);
  wheel.circumferenceMm = prefs.getUInt("circ", wheel.circumferenceMm);
  wheel.magnets = prefs.getUChar("magneti", wheel.magnets);
  sparksPerRev = prefs.getUChar("scantei", sparksPerRev);
  lampInvert = prefs.getUChar("inv", 0);
  brightness = prefs.getUChar("lumina", brightness);
  voltScale = prefs.getFloat("volt", voltScale);
  odo.load(prefs.getULong64("total", 0), prefs.getULong64("partial", 0));
}
static void saveOdometer() {
  if (prefs.putULong64("total", odo.totalMm()) && prefs.putULong64("partial", odo.tripMm())) odo.markSaved();
}
static void collectPulses() {
  portENTER_CRITICAL(&mux);
  uint32_t p = wheelPulses.snapshot().pulses;
  portEXIT_CRITICAL(&mux);
  odo.addPulses(p - countedPulses, wheel);
  countedPulses = p;
}
static float readVolts() { return analogReadMilliVolts(PIN_VOLTS) * voltScale / 1000; }

static void command(const String& line, bool moving) {
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp), arg = sp < 0 ? "" : line.substring(sp + 1);
  long v = arg.length() ? arg.toInt() : -1;
  if (cmd == "demo") { demo = !demo; return; }
  if (cmd == "wifi") { Serial.printf("retea=%s parola=%s\n", wifiName.c_str(), wifiPass.c_str()); return; }
  if (cmd != "info" && moving) { Serial.println("Doar cu motocicleta oprita."); return; }
  collectPulses();
  int h, m;
  if (cmd == "circ" && v >= 1000 && v <= 3000) { wheel.circumferenceMm = v; prefs.putUInt("circ", v); applyConfig(); }
  else if (cmd == "magneti" && v >= 1 && v <= MAX_MAGNETS) { wheel.magnets = v; prefs.putUChar("magneti", v); applyConfig(); }
  else if (cmd == "scantei" && v >= 1 && v <= 4) { sparksPerRev = v; prefs.putUChar("scantei", v); applyConfig(); }
  else if (cmd == "total" && v >= 0 && v <= 999999) { odo.load((uint64_t)v * 1000000, odo.tripMm()); saveOdometer(); }
  else if (cmd == "inv" && v >= 0 && v <= 127) { lampInvert = v; prefs.putUChar("inv", v); }
  else if (cmd == "volt" && arg.toFloat() > 5 && arg.toFloat() < 20 && readVolts() > 5) {
    voltScale *= arg.toFloat() / readVolts(); prefs.putFloat("volt", voltScale);
  } else if (cmd == "ora" && sscanf(arg.c_str(), "%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) {
    timeval tv = {1767225600 + h * 3600 + m * 60, 0};  // data nu conteaza, doar ora
    settimeofday(&tv, nullptr);
  } else if (cmd != "info") {
    Serial.println("circ <mm> | magneti <1-8> | scantei <1-4> | total <km> | volt <masurat> | ora <HH:MM> | inv <0-127> | wifi | demo | info");
    return;
  }
  Serial.printf("circ=%lu magneti=%u scantei=%u inv=%u total=%llu m impulsuri roata=%lu bobina=%lu volt=%.2f\n",
                (unsigned long)wheel.circumferenceMm, wheel.magnets, sparksPerRev, lampInvert, odo.totalMm() / 1000,
                (unsigned long)countedPulses, (unsigned long)sparkPulses.snapshot().pulses, (double)readVolts());
}
static void pollConsole(bool moving) {
  static String buf;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { if (buf.length()) command(buf, moving); buf = ""; }
    else if (buf.length() < 40) buf += c;
  }
}

static uint8_t readLamps() {
  uint8_t l = 0;
  for (auto& p : LAMP_PINS) if (digitalRead(p.pin) == LOW) l |= p.lamp;
  return l ^ (lampInvert & 0x7F);
}
// Scurt: luminozitate 100/50/15 %. Lung (2 s): reset TRIP.
static void handleButton() {
  static uint32_t since = 0;
  static bool was = false, longDone = false;
  bool down = digitalRead(PIN_BUTTON) == LOW;
  uint32_t now = millis();
  if (down && !was) { since = now; longDone = false; }
  if (down && !longDone && now - since > 2000) { odo.resetTrip(); longDone = true; }
  if (!down && was && !longDone && now - since > 30) {
    brightness = brightness > 50 ? 50 : (brightness > 15 ? 15 : 100);
    backlight(brightness);
    prefs.putUChar("lumina", brightness);
  }
  was = down;
}

// Parola se genereaza o data, diferita pentru fiecare placa.
static void loadWifi() {
  wifiName = "Dnepr-MT10";
  wifiPass = prefs.getString("wifi", "");
  if (wifiPass.length() == 10) return;
  static const char ABC[] = "abcdefghjkmnpqrstuvwxyz23456789";
  wifiPass = "";
  for (int i = 0; i < 10; i++) wifiPass += ABC[esp_random() % (sizeof ABC - 1)];
  prefs.putString("wifi", wifiPass);
}

static bool startScreen() {
  layers.background = (uint16_t*)ps_malloc(DIAL_PIXELS * 2);
  layers.arcPix = (uint32_t*)ps_malloc(ARC_CAPACITY * 4);
  layers.arcCol = (uint16_t*)ps_malloc(ARC_CAPACITY * 2);
  if (!layers.background || !layers.arcPix || !layers.arcCol || !displayBegin()) return false;
  dialPrepare(layers);
  dialDraw(displayBackBuffer(), layers, DialState());
  displayFlip();
  backlightOn(brightness);
  return true;
}

void setup() {
  backlightOff();
  Serial.begin(115200);
  loadSettings();
  applyConfig();
  for (auto& p : LAMP_PINS) pinMode(p.pin, INPUT_PULLUP);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_HALL, INPUT_PULLUP);
  pinMode(PIN_IGNITION, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_HALL), onWheel, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_IGNITION), onSpark, FALLING);
  // Fara ecran, kilometrajul si consola functioneaza in continuare.
  screen = startScreen();
  if (!screen) { Serial.println("EROARE: ecran sau PSRAM"); return; }
  loadWifi();
  navImage = (uint16_t*)ps_malloc(NAV_PIXELS * 2);
  if (!turnsBegin()) Serial.println("EROARE: Bluetooth");
  if (!navImage || !navBegin(wifiName, wifiPass)) Serial.println("EROARE: navigatia nu porneste");
}

void loop() {
  static float kmh = 0, rpm = 0, volts = NAN;
  static const uint32_t started = millis();
  portENTER_CRITICAL(&mux);
  PulseSnapshot w = wheelPulses.snapshot(), e = sparkPulses.snapshot();
  uint32_t now = micros();
  portEXIT_CRITICAL(&mux);
  float realKmh = speedKmh(w, wheel, now), realRpm = engineRpm(e, sparksPerRev, now);
  collectPulses();
  if (odo.shouldSave(realKmh == 0)) saveOdometer();
  handleButton();
  pollConsole(realKmh > 0);

  DialState s;
  s.lamps = readLamps();
  uint32_t up = millis() - started;
  if (realKmh == 0 && realRpm == 0) {  // animatii doar cu motorul oprit
    if (up < 2000) {                   // la contact: proba becurilor si a arcului
      s.lamps = 0x7F;
      realRpm = DIAL_MAX_RPM * (up < 1000 ? up : 2000 - up) / 1000.0f;
    } else if (demo) {
      float k = 0.5f - 0.5f * cosf(up / 2000.0f);
      realKmh = 110 * k;
      realRpm = 900 + 5000 * k;
    }
  }
  kmh = realKmh == 0 && kmh < 1 ? 0 : kmh + (realKmh - kmh) * 0.35f;
  rpm = realRpm == 0 && rpm < 50 ? 0 : rpm + (realRpm - rpm) * 0.4f;
  float v = readVolts();
  volts = v < 3 ? NAN : (isnan(volts) ? v : volts + (v - volts) * 0.05f);

  if (!screen) { delay(20); return; }
  s.kmh = kmh;
  s.rpm = rpm;
  s.volts = volts;
  s.tempC = ntcCelsius(analogReadMilliVolts(PIN_TEMP));
  s.totalMm = odo.totalMm();
  s.tripMm = odo.tripMm();
  time_t t = time(nullptr);
  if (t > 1767000000) s.minutes = (t / 60) % 1440;
  // Presiunea uleiului cu motorul pornit are prioritate: revine bordul complet.
  bool oilAlarm = (s.lamps & LAMP_OIL) && realRpm > 0;
  if (!oilAlarm) {
    if (navImage && navLatest(navImage)) s.nav = navImage;  // harta ceruta explicit din telefon
    else s.cards = turnsLatest();
  }
  if (kmh == 0) s.pin = turnsPin();  // niciodata din mers
  dialDraw(displayBackBuffer(), layers, s);
  displayFlip();
}
