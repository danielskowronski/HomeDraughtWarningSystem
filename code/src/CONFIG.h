#pragma once
#include <Arduino.h>

// Options
static constexpr float WIND_SPEED_THRESHOLD = 2.7f;
static constexpr int READ_LOOP_DELAY_MS = 500;    // 50; //500;
static constexpr int PUBLISH_LOOP_DELAY_MS = 200; // 50; //500;
static constexpr int REPUBLISH_FREQ_MS = 5 * 60 * 1000;

// MAX3485CPA+
static constexpr int RS485_RO_PIN = 16;
static constexpr int RS485_DI_PIN = 17;
static constexpr int RS485_DE_RE_PIN = 18;

// Wind speed sensor
static constexpr uint8_t MODBUS_ADDR = 0x03;
static constexpr uint32_t RS485_BAUD = 9600;

// I2C bus
static constexpr int I2C_SDA_PIN = 21;
static constexpr int I2C_SCL_PIN = 22;

// OLED display
static constexpr int SCREEN_WIDTH = 128;
static constexpr int SCREEN_HEIGHT = 32;
static constexpr int OLED_RESET = -1;
static constexpr uint8_t OLED_ADDR = 0x3C;

// Buzzer
static constexpr int BUZZER_PIN = 27;
static constexpr int BUZZER_FREQ = 3000;
static constexpr int BUZZER_RESOLUTION = 12;

// Serial debug output
static constexpr int SERIAL_BAUD = 115200;

// WARN: ARDUHAL_LOG_LEVEL_INFO < ARDUHAL_LOG_LEVEL_DEBUG < ARDUHAL_LOG_LEVEL_VERBOSE
#define UART_LOG_LEVEL ARDUHAL_LOG_LEVEL_VERBOSE // UART_LOG_LEVEL ARDUHAL_LOG_LEVEL_INFO

// #define DEBUG_MODE false // change display mode to show raw messages
// #define DO_NOT_PUBLISH // do not publish MQTT payloads (but keep connection)
