#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "CONFIG.h"
#include "uart_log.h"

extern Adafruit_SSD1306 display;
void displayInit();
void displayShowWindSpeed(float speedMs, bool useKph = true);
void displayShowError(const String &err);
void displayShowDebug(const String &debugMsg);
void displayShowMessage(const String &msg);
