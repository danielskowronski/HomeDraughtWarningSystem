#pragma once
#include <Arduino.h>
#include <MycilaLogger.h>

#define MODBUS_FUNC_READ 0x03
#define MODBUS_FUNC_WRITE 0x06

#ifndef WIND_REG_SPEED
#define WIND_REG_SPEED 0x0000
#endif

#ifndef WIND_REG_BAUFORT
#define WIND_REG_BAUFORT 0x0001
#endif

#ifndef WIND_REG_ADDRESS
#define WIND_REG_ADDRESS 0x0010
#endif

#ifndef WIND_REG_BAUDRATE
#define WIND_REG_BAUDRATE 0x0011
#endif

#define MODBUS_SILENCE_US 5000 // should be at least 3.5 character times, safe at 9600 or faster

class WindSensor
{
public:
  WindSensor(HardwareSerial &RS485, uint8_t rs485_ro_pin, uint8_t rs485_di_pin, uint8_t rs485_de_re_pin, uint64_t baudrate = 9600, uint8_t address = 0x03, uint32_t timeout = 1000, Mycila::Logger *logger = nullptr);
  void init();

  bool readWindSpeed(float &speed, int retries = 3, int retryDelayMs = 20);
  bool readBaufort(uint16_t &baufort);

  bool readDeviceAddress(uint8_t &deviceAddress);
  bool readBaudrate(uint64_t &baudrate);
  bool writeDeviceAddress(uint8_t deviceAddress);
  bool writeBaudrate(uint64_t baudrate);

  bool readAnyRegister(uint16_t reg, uint16_t &value);
  bool writeAnyRegister(uint16_t reg, uint16_t value);

private:
  HardwareSerial &RS485;
  uint8_t address;
  uint8_t rs485_ro_pin;
  uint8_t rs485_di_pin;
  uint8_t rs485_de_re_pin;
  uint64_t baudrate;
  uint32_t timeout;

  void rs485TransmitMode();
  void rs485ReceiveMode();
  void waitBeforeTransmit();

  uint16_t modbusCRC(const uint8_t *data, size_t len);
  bool readExact(uint8_t *buf, size_t len);

  bool sendCommand(uint8_t func, uint16_t param1, uint16_t param2);
  bool receiveResponseAfterRead(uint8_t func, uint8_t length, uint8_t *data);
  bool receiveResponseAfterWrite(uint8_t func, uint16_t addr, uint8_t length, uint8_t *respAddr, uint8_t *respData);

  bool requestRegisterRead(uint16_t start, uint16_t length);
  bool receiveRegisterRead(uint8_t length, uint8_t *data);

  bool requestWindSpeed();
  bool receiveWindSpeed(float &speed);

  void appendHexByte(String &output, uint8_t value);
  String formatRequest(const uint8_t *request);
  String formatResponse(uint8_t length, const uint8_t *response, bool afterWrite = false);

  const char *loggerTag = "ModBusWind";
  Mycila::Logger *logger;
  void logError(String message)
  {
    if (logger)
    {
      logger->error(loggerTag, message.c_str());
    }
  }
  void logWarning(String message)
  {
    if (logger)
    {
      logger->warn(loggerTag, message.c_str());
    }
  }
  void logInfo(String message)
  {
    if (logger)
    {
      logger->info(loggerTag, message.c_str());
    }
  }
  void logVerbose(String message)
  {
    if (logger)
    {
      logger->verbose(loggerTag, message.c_str());
    }
  }
  void logDebug(String message)
  {
    if (logger)
    {
      logger->debug(loggerTag, message.c_str());
    }
  }

  // TODO: replace bool with custom enum for errors
};
