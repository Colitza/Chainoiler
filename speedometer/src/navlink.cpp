// Receptia hartii de la telefon, pe un fir separat, ca bordul sa nu astepte dupa WiFi.
#include "navlink.h"
#include <WiFi.h>
#include <driver/jpeg_decode.h>
#include "frames.h"

static jpeg_decoder_handle_t decoder = nullptr;
static uint8_t *jpeg = nullptr, *decoded = nullptr;
static size_t decodedCap = 0;
static uint16_t* ready = nullptr;
static uint32_t readyMs = 0;
static bool haveFrame = false;
static SemaphoreHandle_t lock = nullptr;
static constexpr uint32_t STALE_MS = 3000;

static bool decodeFrame(size_t len) {
  jpeg_decode_picture_info_t info = {};
  if (jpeg_decoder_get_info(jpeg, len, &info) != ESP_OK || info.width != NAV_SIZE || info.height != NAV_SIZE) return false;
  jpeg_decode_cfg_t cfg = {};
  cfg.output_format = JPEG_DECODE_OUT_FORMAT_RGB565;
  cfg.rgb_order = JPEG_DEC_RGB_ELEMENT_ORDER_BGR;
  cfg.conv_std = JPEG_YUV_RGB_CONV_STD_BT601;
  uint32_t out = 0;
  if (jpeg_decoder_process(decoder, &cfg, jpeg, len, decoded, decodedCap, &out) != ESP_OK || out < NAV_PIXELS * 2) return false;
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(ready, decoded, NAV_PIXELS * 2);
  readyMs = millis();
  haveFrame = true;
  xSemaphoreGive(lock);
  return true;
}

static void serve(NetworkClient& c) {
  FrameParser parser(jpeg, NAV_MAX_JPEG);
  c.setNoDelay(true);
  uint32_t last = millis();
  while (c.connected() && millis() - last < STALE_MS * 2) {
    size_t avail = c.available();
    if (!avail) { delay(2); continue; }
    size_t want = parser.wanted();
    int n = c.read(parser.target(), avail < want ? avail : want);
    if (n <= 0) { delay(2); continue; }
    last = millis();
    bool full = parser.received(n);
    if (parser.bad()) return;
    if (full) {
      uint8_t ok = decodeFrame(parser.size()) ? 1 : 0;
      parser.next();
      if (c.write(&ok, 1) != 1) return;
    }
  }
}

static void task(void* arg) {
  String* cred = static_cast<String*>(arg);
  WiFi.mode(WIFI_AP);
  bool up = WiFi.softAP(cred[0].c_str(), cred[1].c_str(), 6, 0, 1);  // un singur telefon
  delete[] cred;
  if (!up) { Serial.println("EROARE: WiFi"); vTaskDelete(nullptr); return; }
  NetworkServer server(NAV_PORT, 1);
  server.begin();
  for (;;) {
    NetworkClient c = server.accept();
    if (c) { serve(c); c.stop(); }
    delay(50);
  }
}

bool navBegin(const String& ssid, const String& password) {
  jpeg_decode_engine_cfg_t eng = {};
  eng.timeout_ms = 100;
  jpeg_decode_memory_alloc_cfg_t in = {JPEG_DEC_ALLOC_INPUT_BUFFER}, out = {JPEG_DEC_ALLOC_OUTPUT_BUFFER};
  size_t inCap = 0;
  lock = xSemaphoreCreateMutex();
  ready = (uint16_t*)ps_malloc(NAV_PIXELS * 2);
  jpeg = (uint8_t*)jpeg_alloc_decoder_mem(NAV_MAX_JPEG, &in, &inCap);
  decoded = (uint8_t*)jpeg_alloc_decoder_mem(NAV_PIXELS * 2, &out, &decodedCap);
  if (!lock || !ready || !jpeg || !decoded || jpeg_new_decoder_engine(&eng, &decoder) != ESP_OK) return false;
  String* cred = new String[2]{ssid, password};
  return xTaskCreatePinnedToCore(task, "nav", 12288, cred, 1, nullptr, 0) == pdPASS;
}

bool navLatest(uint16_t* out) {
  if (!lock) return false;
  // Daca firul tocmai copiaza, folosim harta anterioara din `out`.
  static bool valid = false;
  if (xSemaphoreTake(lock, 0) != pdTRUE) return valid;
  static uint32_t shown = 0;
  valid = haveFrame && millis() - readyMs < STALE_MS;
  if (valid && shown != readyMs) { memcpy(out, ready, NAV_PIXELS * 2); shown = readyMs; }
  xSemaphoreGive(lock);
  return valid;
}
