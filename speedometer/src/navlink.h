#pragma once
#include <Arduino.h>
#include "dial.h"

bool navBegin(const String& ssid, const String& password);  // porneste WiFi si receptia
// Copiaza ultima harta in `out` (NAV_PIXELS). false = telefonul nu trimite.
bool navLatest(uint16_t* out);
