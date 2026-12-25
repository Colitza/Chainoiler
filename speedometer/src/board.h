// Pinii placii Waveshare ESP32-S3-LCD-2.8C.
// Sursa: https://www.waveshare.com/wiki/ESP32-S3-LCD-2.8C
#pragma once
#include <stdint.h>

// I2C: expanderul de pe placa (CS/reset ecran) + PCF8574 pentru martori
constexpr int PIN_SDA = 15, PIN_SCL = 7;
constexpr uint8_t ADDR_BOARD_EXP = 0x20;   // TCA9554 de pe placa
constexpr uint8_t ADDR_LAMPS_EXP = 0x38;   // PCF8574A (nu PCF8574, care ar fi tot la 0x20)
constexpr uint8_t EXP_LCD_RST = 1 << 0, EXP_LCD_CS = 1 << 2, EXP_BUZZER = 1 << 7;

// ST7701
constexpr int PIN_LCD_SCK = 2, PIN_LCD_MOSI = 1, PIN_BACKLIGHT = 6;
constexpr int PIN_DE = 40, PIN_VSYNC = 39, PIN_HSYNC = 38, PIN_PCLK = 41;
constexpr int PIN_R[5] = {46, 3, 8, 18, 17};
constexpr int PIN_G[6] = {14, 13, 12, 11, 10, 9};
constexpr int PIN_B[5] = {5, 45, 48, 47, 21};

// Senzor Hall: iesire open-collector, rezistenta de 4.7k la 3.3V
constexpr int PIN_HALL = 44;  // RXD; consola merge pe USB

// Intrarile expanderului de martori (optocuploare: activ = 0)
constexpr uint8_t IN_OIL = 1 << 0, IN_CHARGE = 1 << 1, IN_NEUTRAL = 1 << 2,
                  IN_TURN = 1 << 3, IN_HIGHBEAM = 1 << 4, IN_BUTTON = 1 << 5;
