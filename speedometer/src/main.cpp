// Vitezometru digital pentru Dnepr MT-10.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include "board.h"
#include "dial.h"
#include "display.h"
#include "speed.h"

static WheelConfig wheel;
static PulseCounter counter;
static Odometer odo;
static Preferences prefs;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t countedPulses = 0;
static uint8_t lampInvert = 0;   // bitii inversati, din consola: "inv <n>"
static bool lampsPresent = false, showTrip = false, demo = false;
static bool screen = false;
static uint16_t* background = nullptr;

static void IRAM_ATTR onHall() {
  portENTER_CRITICAL_ISR(&mux);
  counter.onPulse(micros());
  portEXIT_CRITICAL_ISR(&mux);
}

static void loadSettings() {
  prefs.begin("vitezometru", false);
  wheel.circumferenceMm = prefs.getUInt("circ", wheel.circumferenceMm);
  wheel.magnets = prefs.getUChar("magneti", wheel.magnets);
  lampInvert = prefs.getUChar("inv", 0);
  odo.load(prefs.getULong64("total", 0), prefs.getULong64("partial", 0));
}
static void saveOdometer() {
  if (prefs.putULong64("total", odo.totalMm()) && prefs.putULong64("partial", odo.tripMm())) odo.markSaved();
}

static void collectPulses() {
  portENTER_CRITICAL(&mux);
  uint32_t p = counter.snapshot().pulses;
  portEXIT_CRITICAL(&mux);
  odo.addPulses(p - countedPulses, wheel);
  countedPulses = p;
}
static void applyWheel() {
  portENTER_CRITICAL(&mux);
  counter.configure(wheel);
  portEXIT_CRITICAL(&mux);
}

// Consola USB: circ <mm> | magneti <n> | total <km> | inv <n> | demo | info
static void command(const String& line, bool moving) {
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp);
  long v = sp < 0 ? -1 : line.substring(sp + 1).toInt();
  if (cmd == "demo") { demo = !demo; return; }
  if (cmd != "info" && moving) { Serial.println("Doar cu motocicleta oprita."); return; }
  collectPulses();
  if (cmd == "circ" && v >= 1000 && v <= 3000) { wheel.circumferenceMm = v; prefs.putUInt("circ", v); applyWheel(); }
  else if (cmd == "magneti" && v >= 1 && v <= MAX_MAGNETS) { wheel.magnets = v; prefs.putUChar("magneti", v); applyWheel(); }
  else if (cmd == "total" && v >= 0 && v <= 999999) { odo.load((uint64_t)v * 1000000, odo.tripMm()); saveOdometer(); }
  else if (cmd == "inv" && v >= 0 && v <= 31) { lampInvert = v; prefs.putUChar("inv", v); }
  else if (cmd != "info") { Serial.println("circ <1000-3000 mm> | magneti <1-8> | total <km> | inv <0-31> | demo | info"); return; }
  Serial.printf("circ=%lu mm magneti=%u inv=%u total=%llu m impulsuri=%lu martori=%s\n",
                (unsigned long)wheel.circumferenceMm, wheel.magnets, lampInvert,
                odo.totalMm() / 1000, (unsigned long)countedPulses, lampsPresent ? "da" : "NU");
}
static void pollConsole(bool moving) {
  static String buf;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { if (buf.length()) command(buf, moving); buf = ""; }
    else if (buf.length() < 40) buf += c;
  }
}

static uint8_t readLamps(bool& button) {
  button = false;
  lampsPresent = Wire.requestFrom(ADDR_LAMPS_EXP, (uint8_t)1) == 1;
  if (!lampsPresent) return LAMP_OIL | LAMP_CHARGE;  // defect: mai bine alarma falsa decat becuri stinse
  uint8_t in = ~Wire.read();  // activ = 0
  button = in & IN_BUTTON;
  in ^= lampInvert;
  uint8_t l = 0;
  if (in & IN_OIL) l |= LAMP_OIL;
  if (in & IN_CHARGE) l |= LAMP_CHARGE;
  if (in & IN_NEUTRAL) l |= LAMP_NEUTRAL;
  if (in & IN_TURN) l |= LAMP_TURN;
  if (in & IN_HIGHBEAM) l |= LAMP_HIGHBEAM;
  return l;
}
// Scurt: total/partial. Lung (2 s), pe partial: reset partial.
static void handleButton(bool down) {
  static uint32_t since = 0;
  static bool was = false, longDone = false;
  uint32_t now = millis();
  if (down && !was) { since = now; longDone = false; }
  if (down && !longDone && showTrip && now - since > 2000) { odo.resetTrip(); longDone = true; }
  if (!down && was && !longDone && now - since > 30) showTrip = !showTrip;
  was = down;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BACKLIGHT, OUTPUT);
  digitalWrite(PIN_BACKLIGHT, LOW);
  loadSettings();
  counter.configure(wheel);
  pinMode(PIN_HALL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_HALL), onHall, FALLING);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.beginTransmission(ADDR_LAMPS_EXP);
  Wire.write(0xFF);  // PCF8574: toti pinii ca intrari
  Wire.endTransmission();

  background = (uint16_t*)ps_malloc(DIAL * DIAL * 2);
  // Fara ecran, kilometrajul si consola functioneaza in continuare.
  screen = background && displayBegin();
  if (!screen) { Serial.println("EROARE: ecran sau PSRAM"); return; }
  drawBackground(background);
  memcpy(displayBackBuffer(), background, DIAL * DIAL * 2);
  displayFlip();
  digitalWrite(PIN_BACKLIGHT, HIGH);
}

void loop() {
  static float shown = 0;
  portENTER_CRITICAL(&mux);
  PulseSnapshot snap = counter.snapshot();
  uint32_t now = micros();
  portEXIT_CRITICAL(&mux);
  float real = speedKmh(snap, wheel, now);
  collectPulses();
  if (odo.shouldSave(real == 0)) saveOdometer();

  bool button;
  DialState s;
  s.lamps = readLamps(button);
  handleButton(button);
  pollConsole(real > 0);

  float target = real;
  if (demo && real == 0) target = 60 - 60 * cosf(millis() / 2000.0f);  // doar pe loc
  shown = target == 0 && shown < 1 ? 0 : shown + (target - shown) * 0.35f;
  if (screen) {
    s.kmh = shown;
    s.totalMm = odo.totalMm();
    s.tripMm = odo.tripMm();
    s.showTrip = showTrip;
    uint16_t* frame = displayBackBuffer();
    memcpy(frame, background, DIAL * DIAL * 2);
    drawDynamic(frame, s);
    displayFlip();
  } else {
    delay(20);
  }
}
