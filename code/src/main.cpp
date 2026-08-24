#include <Arduino.h>
#include "SECRETS.h"
#include "CONFIG.h"
#include "buzzer.h"
#include "display.h"
#include "mqtt.h"
#include "device.h"
#include "uart_log.h"

volatile float lastWindSpeedMs = 0.0f;
volatile float lastPublishedWindSpeedMs = 0.0f;
volatile bool lastWindSpeedValid = false, lastWindAvailable = false, lastPublishedStatus = false;

HardwareSerial RS485(2);
WindSensor windSensor(RS485, RS485_RO_PIN, RS485_DI_PIN, RS485_DE_RE_PIN, RS485_BAUD, MODBUS_ADDR, 200, &logger);

void setup()
{
  Serial.begin(SERIAL_BAUD);
  while (!Serial)
    ;
  logger.forwardTo(&Serial);
  logger.setLevel(UART_LOG_LEVEL);
  delay(500);

  displayInit();
  windSensor.init();
  buzzerInit();
  wifiInit();
  mqttInit();
}

void loop()
{
  float speed = 0.0f;
  String err;
  String debugMsg;

  if (windSensor.readWindSpeed(speed))
  {
    lastWindSpeedMs = speed;
    lastWindSpeedValid = true;
    logger.verbose("WIND", ("Wind speed: " + String(speed) + " m/s").c_str());
    displayShowWindSpeed(speed, true);

    if (speed > WIND_SPEED_THRESHOLD)
    {
      buzzerOn();
    }
    else
    {
      buzzerOff();
    }
  }
  else
  {
    logger.error("WIND", ("Failed to read wind speed, current volatile value: " + String(speed) + " m/s").c_str());
    buzzerOff();
    lastWindSpeedValid = false;
    displayShowError("error");
  }
  delay(READ_LOOP_DELAY_MS);
}
