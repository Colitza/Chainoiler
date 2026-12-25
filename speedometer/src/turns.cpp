// Indicatii de navigatie prin Bluetooth LE. Scrierea cere telefon asociat cu PIN-ul de pe bord.
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <BLEServer.h>
#include "navlink.h"

static const char SERVICE[] = "6d743130-0001-4b6e-8f70-646e65707200";
static const char TURNS[] = "6d743130-0002-4b6e-8f70-646e65707200";
static constexpr uint32_t STALE_MS = 15000, PIN_MS = 60000;

static SemaphoreHandle_t lock = nullptr;
static CardReceiver* receiver = nullptr;
static NavCards *incoming = nullptr, *shown = nullptr;
static uint32_t aliveMs = 0, version = 0, pinMs = 0;
static bool active = false;
static volatile int32_t pin = -1;

class Writes : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c, ble_gap_conn_desc*) override {
    xSemaphoreTake(lock, portMAX_DELAY);
    auto r = receiver->packet(c->getData(), c->getLength(), *incoming);
    if (r != CardReceiver::NOTHING) aliveMs = millis();
    if (r == CardReceiver::UPDATED) { active = true; version++; }
    if (r == CardReceiver::CLEARED) active = false;
    xSemaphoreGive(lock);
  }
};
class Connections : public BLEServerCallbacks {
  void onDisconnect(BLEServer*) override {
    pin = -1;
    xSemaphoreTake(lock, portMAX_DELAY);
    active = false;
    xSemaphoreGive(lock);
    BLEDevice::startAdvertising();
  }
};
class Security : public BLESecurityCallbacks {
  void onPassKeyNotify(uint32_t key) override { pinMs = millis(); pin = (int32_t)key; }
  void onAuthenticationComplete(ble_gap_conn_desc*) override { pin = -1; }
};

bool turnsBegin() {
  lock = xSemaphoreCreateMutex();
  void* a = ps_malloc(sizeof(CardReceiver));
  void* b = ps_malloc(sizeof(NavCards));
  void* c = ps_malloc(sizeof(NavCards));
  if (!lock || !a || !b || !c) return false;
  receiver = new (a) CardReceiver();
  incoming = new (b) NavCards();
  shown = new (c) NavCards();
  if (!BLEDevice::init("Dnepr-MT10")) return false;
  BLEDevice::setMTU(517);
  BLEDevice::setSecurityCallbacks(new Security());
  BLESecurity::setPassKey(false);            // PIN aleator, altul la fiecare asociere
  BLESecurity::regenPassKeyOnConnect(true);
  BLESecurity::setCapability(ESP_IO_CAP_OUT);
  BLESecurity::setAuthenticationMode(true, true, true);
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new Connections());
  BLEService* service = server->createService(SERVICE);
  auto* ch = service->createCharacteristic(
      TURNS, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_ENC | BLECharacteristic::PROPERTY_WRITE_AUTHEN);
  ch->setCallbacks(new Writes());
  service->start();
  BLEDevice::getAdvertising()->addServiceUUID(SERVICE);
  BLEDevice::startAdvertising();
  return true;
}

const NavCards* turnsLatest() {
  static uint32_t copied = 0;
  static bool valid = false;
  if (!shown || xSemaphoreTake(lock, 0) != pdTRUE) return valid ? shown : nullptr;
  valid = active && millis() - aliveMs < STALE_MS;
  if (valid && copied != version) { memcpy(shown, incoming, sizeof(NavCards)); copied = version; }
  xSemaphoreGive(lock);
  return valid ? shown : nullptr;
}

int32_t turnsPin() {
  if (pin >= 0 && millis() - pinMs > PIN_MS) pin = -1;
  return pin;
}
