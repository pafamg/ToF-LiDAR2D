#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "dati_condivisi.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define ADDRESS 0x3c

extern String IpAddress;

void screen_setup();

#endif