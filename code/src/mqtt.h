#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "CONFIG.h"
#include "SECRETS.h"
#include "uart_log.h"

void wifiInit();
void mqttInit();

extern volatile float lastWindSpeedMs, lastPublishedWindSpeedMs;
extern volatile bool lastWindSpeedValid, lastWindAvailable, lastPublishedStatus;
