// Ecranul ST7701 al placii Waveshare ESP32-S3-LCD-2.8C.
// Secventa de initializare si timpii sunt cei din exemplul oficial Waveshare.
#include "display.h"
#include <Arduino.h>
#include <Wire.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include "board.h"
#include "dial.h"

static esp_lcd_panel_handle_t panel = nullptr;
static uint16_t* fbs[2] = {};
static uint8_t back = 1;

// comanda, numar de octeti, octeti...
static const uint8_t INIT[] = {
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,
    0xEF, 1, 0x08,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x10,
    0xC0, 2, 0x3B, 0x00,
    0xC1, 2, 0x10, 0x0C,
    0xC2, 2, 0x07, 0x0A,
    0xC7, 1, 0x00,
    0xCC, 1, 0x10,
    0xCD, 1, 0x08,
    0xB0, 16, 0x05, 0x12, 0x98, 0x0E, 0x0F, 0x07, 0x07, 0x09, 0x09, 0x23, 0x05, 0x52, 0x0F, 0x67, 0x2C, 0x11,
    0xB1, 16, 0x0B, 0x11, 0x97, 0x0C, 0x12, 0x06, 0x06, 0x08, 0x08, 0x22, 0x03, 0x51, 0x11, 0x66, 0x2B, 0x0F,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x11,
    0xB0, 1, 0x5D,
    0xB1, 1, 0x3E,
    0xB2, 1, 0x81,
    0xB3, 1, 0x80,
    0xB5, 1, 0x4E,
    0xB7, 1, 0x85,
    0xB8, 1, 0x20,
    0xC1, 1, 0x78,
    0xC2, 1, 0x78,
    0xD0, 1, 0x88,
    0xE0, 3, 0x00, 0x00, 0x02,
    0xE1, 11, 0x06, 0x30, 0x08, 0x30, 0x05, 0x30, 0x07, 0x30, 0x00, 0x33, 0x33,
    0xE2, 12, 0x11, 0x11, 0x33, 0x33, 0xF4, 0x00, 0x00, 0x00, 0xF4, 0x00, 0x00, 0x00,
    0xE3, 4, 0x00, 0x00, 0x11, 0x11,
    0xE4, 2, 0x44, 0x44,
    0xE5, 16, 0x0D, 0xF5, 0x30, 0xF0, 0x0F, 0xF7, 0x30, 0xF0, 0x09, 0xF1, 0x30, 0xF0, 0x0B, 0xF3, 0x30, 0xF0,
    0xE6, 4, 0x00, 0x00, 0x11, 0x11,
    0xE7, 2, 0x44, 0x44,
    0xE8, 16, 0x0C, 0xF4, 0x30, 0xF0, 0x0E, 0xF6, 0x30, 0xF0, 0x08, 0xF0, 0x30, 0xF0, 0x0A, 0xF2, 0x30, 0xF0,
    0xE9, 2, 0x36, 0x01,
    0xEB, 7, 0x00, 0x01, 0xE4, 0xE4, 0x44, 0x88, 0x40,
    0xED, 16, 0xFF, 0x10, 0xAF, 0x76, 0x54, 0x2B, 0xCF, 0xFF, 0xFF, 0xFC, 0xB2, 0x45, 0x67, 0xFA, 0x01, 0xFF,
    0xEF, 6, 0x08, 0x08, 0x08, 0x45, 0x3F, 0x54,
    0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,
    0x11, 0,
    0x3A, 1, 0x66,
    0x36, 1, 0x00,
    0x35, 1, 0x00,
    0x29, 0,
};

static bool boardExp(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADDR_BOARD_EXP);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// SPI pe 9 biti: primul bit alege comanda (0) sau date (1).
static void send9(bool data, uint8_t v) {
  uint16_t w = (data ? 0x100 : 0) | v;
  for (int i = 8; i >= 0; i--) {
    digitalWrite(PIN_LCD_SCK, LOW);
    digitalWrite(PIN_LCD_MOSI, (w >> i) & 1);
    delayMicroseconds(1);
    digitalWrite(PIN_LCD_SCK, HIGH);
    delayMicroseconds(1);
  }
  digitalWrite(PIN_LCD_SCK, LOW);
}

bool displayBegin() {
  // CS, reset si buzzer sunt pe TCA9554 (registrul 1 = iesiri, 3 = directii).
  const uint8_t idle = 0xFF & ~EXP_BUZZER;
  if (!boardExp(1, idle & ~EXP_LCD_RST)) return false;
  if (!boardExp(3, (uint8_t)~(EXP_LCD_RST | EXP_LCD_CS | EXP_BUZZER))) return false;
  delay(20);
  boardExp(1, idle);
  delay(120);
  pinMode(PIN_LCD_SCK, OUTPUT);
  pinMode(PIN_LCD_MOSI, OUTPUT);
  digitalWrite(PIN_LCD_SCK, LOW);
  boardExp(1, idle & ~EXP_LCD_CS);
  for (size_t i = 0; i < sizeof INIT;) {
    uint8_t cmd = INIT[i++], n = INIT[i++];
    send9(false, cmd);
    while (n--) send9(true, INIT[i++]);
    if (cmd == 0x11) delay(120);  // iesire din sleep
  }
  boardExp(1, idle);

  esp_lcd_rgb_panel_config_t c = {};
  c.clk_src = LCD_CLK_SRC_PLL240M;
  c.timings.pclk_hz = 30 * 1000 * 1000;
  c.timings.h_res = DIAL;
  c.timings.v_res = DIAL;
  c.timings.hsync_pulse_width = 8;
  c.timings.hsync_back_porch = 10;
  c.timings.hsync_front_porch = 50;
  c.timings.vsync_pulse_width = 2;
  c.timings.vsync_back_porch = 18;
  c.timings.vsync_front_porch = 8;
  c.data_width = 16;
  c.bits_per_pixel = 16;
  c.num_fbs = 2;
  c.bounce_buffer_size_px = 10 * DIAL;  // previne deplasarea imaginii
  c.psram_trans_align = 64;
  c.hsync_gpio_num = PIN_HSYNC;
  c.vsync_gpio_num = PIN_VSYNC;
  c.de_gpio_num = PIN_DE;
  c.pclk_gpio_num = PIN_PCLK;
  c.disp_gpio_num = -1;
  for (int i = 0; i < 5; i++) c.data_gpio_nums[i] = PIN_B[i];
  for (int i = 0; i < 6; i++) c.data_gpio_nums[5 + i] = PIN_G[i];
  for (int i = 0; i < 5; i++) c.data_gpio_nums[11 + i] = PIN_R[i];
  c.flags.fb_in_psram = true;
  return esp_lcd_new_rgb_panel(&c, &panel) == ESP_OK && esp_lcd_panel_reset(panel) == ESP_OK &&
         esp_lcd_panel_init(panel) == ESP_OK &&
         esp_lcd_rgb_panel_get_frame_buffer(panel, 2, (void**)&fbs[0], (void**)&fbs[1]) == ESP_OK;
}

uint16_t* displayBackBuffer() { return fbs[back]; }

void displayFlip() {
  esp_lcd_panel_draw_bitmap(panel, 0, 0, DIAL, DIAL, fbs[back]);  // schimba bufferul, nu copiaza
  back ^= 1;
  delay(20);  // peste doua cadre (~9 ms): bufferul vechi nu mai e pe ecran
}
