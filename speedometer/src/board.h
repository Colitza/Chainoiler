// Pinii placii Waveshare ESP32-P4-WIFI6-Touch-LCD-3.4C.
// Sursa: schema ESP32-P4-WIFI6-Touch-LCD-XC si xc_pins.h din exemplele Waveshare.
#pragma once

// Legati intern pe placa
constexpr int PIN_LCD_RST = 27, PIN_BL_PWM = 26, PIN_BL_EN = 33;

// Conectorul de 40 de pini. Toti acestia sunt alimentati la 3,3 V.
// De evitat: 34-38 (pornire/UART), 46-48 (alimentare separata), 24-25 (USB), 2-5 (JTAG).
constexpr int PIN_HALL = 28;      // senzorul de pe roata
constexpr int PIN_IGNITION = 29;  // turatia, prin optocuplor
constexpr int PIN_VOLTS = 20;     // divizor 68k / 10k
constexpr int PIN_TEMP = 21;      // NTC 10k
constexpr int PIN_BUTTON = 22;    // spre masa

// Martori prin optocuploare: 0 = aprins
constexpr int PIN_OIL = 30, PIN_CHARGE = 31, PIN_NEUTRAL = 32,
              PIN_LEFT = 49, PIN_RIGHT = 50, PIN_HIGHBEAM = 51, PIN_POSITION = 52;
