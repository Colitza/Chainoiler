#pragma once
#include <stdint.h>

bool displayBegin();             // dupa Wire.begin()
uint16_t* displayBackBuffer();   // desenam aici...
void displayFlip();              // ...apoi il afisam
