#pragma once
#include <Arduino.h>
#include "dial.h"

bool navBegin(const String& ssid, const String& password);  // porneste WiFi si receptia
// Indicatii prin Bluetooth. nullptr = nu exista indicatii recente.
bool turnsBegin();
const NavCards* turnsLatest();
int32_t turnsPin();  // PIN-ul de aratat pe bord, sau -1

// Copiaza ultima harta in `out` (NAV_PIXELS). false = telefonul nu trimite.
bool navLatest(uint16_t* out);
