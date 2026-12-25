#pragma once
#include <stdint.h>

bool displayBegin();
uint16_t* displayBackBuffer();   // desenam aici...
void displayFlip();              // ...apoi il afisam

void backlightOff();             // prima, cat timp ecranul nu are imagine
void backlightOn(uint8_t percent);
void backlight(uint8_t percent);
