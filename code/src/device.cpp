#include "device.h"

WindSensor::WindSensor(HardwareSerial &RS485, uint8_t rs485_ro_pin, uint8_t rs485_di_pin, uint8_t rs485_de_re_pin, uint64_t baudrate, uint8_t address, uint32_t timeout, Mycila::Logger *logger)
    : RS485(RS485), rs485_ro_pin(rs485_ro_pin), rs485_di_pin(rs485_di_pin), rs485_de_re_pin(rs485_de_re_pin), baudrate(baudrate), address(address), timeout(timeout), logger(logger) {}

void WindSensor::init()
{
  digitalWrite(rs485_de_re_pin, );
  pinMode(rs485_de_re_pin, OUTPUT);

  pinMode(rs485_ro_pin, INPUT_PULLUP);
  pinMode(rs485_di_pin, OUTPUT);

  RS485.begin(baudrate, SERIAL_8N1, rs485_ro_pin, rs485_di_pin);
  rs485ReceiveMode();

  logInfo("WindSensor initialized with address: " + String(address, HEX) + ", baudrate: " + String(baudrate) + ", timeout: " + String(timeout) + " ms");
}

void WindSensor::waitBeforeTransmit()
{
  rs485ReceiveMode();
  RS485.flush(false);
  uint32_t lastActivity = micros();

  while ((uint32_t)(micros() - lastActivity) < MODBUS_SILENCE_US)
  {
    bool received = false;

    while (RS485.available() > 0)
    {
      RS485.read();
      received = true;
    }

    if (received)
    {
      lastActivity = micros();
    }

    delayMicroseconds(MODBUS_SILENCE_US / 50);
  }
}
void WindSensor::rs485TransmitMode()
{
  digitalWrite(rs485_de_re_pin, HIGH);
}
void WindSensor::rs485ReceiveMode()
{
  digitalWrite(rs485_de_re_pin, LOW);
}

uint16_t WindSensor::modbusCRC(const uint8_t *data, size_t len)
{
  uint16_t crc = 0xFFFF;

  for (size_t i = 0; i < len; i++)
  {
    crc ^= data[i];

    for (int bit = 0; bit < 8; bit++)
    {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
    }
  }

  return crc;
}
bool WindSensor::readExact(uint8_t *buf, size_t len)
{
  size_t pos = 0;
  const uint32_t start = millis();

  while (pos < len)
  {
    while (RS485.available() > 0 && pos < len)
    {
      const int value = RS485.read();

      if (value >= 0)
      {
        buf[pos++] = static_cast<uint8_t>(value);
      }
    }

    if ((uint32_t)(millis() - start) >= timeout)
    {
      break;
    }

    delay(1);
  }

  return pos == len;
}

bool WindSensor::sendCommand(uint8_t func, uint16_t param1, uint16_t param2)
{
  uint8_t req[8] = {
      address,
      func,
      static_cast<uint8_t>(param1 >> 8),
      static_cast<uint8_t>(param1),
      static_cast<uint8_t>(param2 >> 8),
      static_cast<uint8_t>(param2),
      0x00, // CRC low byte
      0x00  // CRC high byte
  };

  uint16_t crc = modbusCRC(req, 6);
  req[6] = static_cast<uint8_t>(crc);
  req[7] = static_cast<uint8_t>(crc >> 8 & 0xFF);

  waitBeforeTransmit();

  rs485TransmitMode();
  const size_t written = RS485.write(req, sizeof(req));
  RS485.flush(false);
  rs485ReceiveMode();

  logVerbose(formatRequest(req));
  if (written != sizeof(req))
  {
    logError("sendCommand: Failed to write all bytes, written: " + String(written) + " expected: " + String(sizeof(req)));
  }

  return written == sizeof(req);
}
bool WindSensor::receiveResponseAfterRead(
    uint8_t func,
    uint8_t length,
    uint8_t *data)
{
  if (data == nullptr && length > 0)
  {
    return false;
  }

  // Maximum frame
  uint8_t resp[256];

  // Address
  if (!readExact(resp, 1))
  {
    logError("receiveResponseAfterRead: Timed out trying to read address");
    return false;
  }

  if (resp[0] != address)
  {
    logError("receiveResponseAfterRead: Received bad address: " + String(resp[0], HEX) + " expected: " + String(address, HEX));
    return false;
  }

  // Function
  if (!readExact(resp + 1, 1))
  {
    logError("receiveResponseAfterRead: Timed out trying to read function");
    return false;
  }

  if (resp[1] != func)
  {
    logError("receiveResponseAfterRead: Received bad function: " + String(resp[1], HEX) + " expected: " + String(func, HEX));
    return false;
  }

  // Byte count
  if (!readExact(resp + 2, 1))
  {
    logError("receiveResponseAfterRead: Timed out trying to read byte count");
    return false;
  }

  if (resp[2] == 0)
  {
    logError("receiveResponseAfterRead: Received zero byte count, message terminated");
    return false;
  }
  if (resp[2] != length)
  {
    logError(
        "receiveResponseAfterRead: Received bad data length: " + String(resp[2]) +
        " expected: " + String(length));
    return false;
  }

  // Data
  if (!readExact(resp + 3, length))
  {
    logError("receiveResponseAfterRead: Timed out trying to read data");
    return false;
  }

  // CRC: low byte followed by high byte
  if (!readExact(resp + 3 + length, 2))
  {
    logError("receiveResponseAfterRead: Timed out trying to read CRC");
    return false;
  }

  const uint16_t receivedCRC =
      static_cast<uint16_t>(resp[3 + length]) |
      (static_cast<uint16_t>(resp[4 + length]) << 8);

  const uint16_t calculatedCRC = modbusCRC(resp, 3 + length);

  logVerbose(formatResponse(length, resp));

  if (receivedCRC != calculatedCRC)
  {
    logError(
        "receiveResponseAfterRead: Received bad CRC: " + String(receivedCRC, HEX) +
        " expected: " + String(calculatedCRC, HEX));
    return false;
  }

  // Only return data after validating its CRC.
  memcpy(data, resp + 3, length);

  return true;
}
bool WindSensor::receiveResponseAfterWrite(
    uint8_t func,
    uint16_t addr,
    uint8_t length,
    uint8_t *respAddr,
    uint8_t *respData)
{
  if (respAddr == nullptr || respData == nullptr)
  {
    return false;
  }

  // Maximum frame
  uint8_t resp[256];

  // Address
  if (!readExact(resp, 1))
  {
    logError("receiveResponseAfterWrite: Timed out trying to read address after write");
    return false;
  }

  if (resp[0] != address)
  {
    logError(
        "receiveResponseAfterWrite: Received bad address: " + String(resp[0], HEX) +
        " expected: " + String(address, HEX));
    return false;
  }

  // Function
  if (!readExact(resp + 1, 1))
  {
    logError("receiveResponseAfterWrite: Timed out trying to read function after write");
    return false;
  }

  if (resp[1] != func)
  {
    logError(
        "receiveResponseAfterWrite: Received bad function: " + String(resp[1], HEX) +
        " expected: " + String(func, HEX));
    return false;
  }

  // Address
  if (!readExact(resp + 2, 2))
  {
    logError("receiveResponseAfterWrite: Timed out trying to read address after write");
    return false;
  }

  uint16_t receivedAddr = (static_cast<uint16_t>(resp[2]) << 8) | resp[3];
  if (receivedAddr != addr)
  {
    logError(
        "receiveResponseAfterWrite: Received bad address: " + String(receivedAddr, HEX) +
        " expected: " + String(addr, HEX));
    return false;
  }

  // Data
  if (!readExact(resp + 4, length))
  {
    logError("receiveResponseAfterWrite: Timed out trying to read data after write");
    return false;
  }

  // CRC: low byte followed by high byte
  if (!readExact(resp + 4 + length, 2))
  {
    logError("receiveResponseAfterWrite: Timed out trying to read CRC after write");
    return false;
  }

  const uint16_t receivedCRC =
      static_cast<uint16_t>(resp[4 + length]) |
      (static_cast<uint16_t>(resp[5 + length]) << 8);

  const uint16_t calculatedCRC = modbusCRC(resp, 4 + length);

  logVerbose(formatResponse(length, resp, true));

  if (receivedCRC != calculatedCRC)
  {
    logError(
        "receiveResponseAfterWrite: Received bad CRC: " + String(receivedCRC, HEX) +
        " expected: " + String(calculatedCRC, HEX) +
        " after write");
    return false;
  }

  // Only return data after validating its CRC.
  memcpy(respAddr, resp + 2, 2);
  memcpy(respData, resp + 4, length);

  return true;
}

bool WindSensor::requestRegisterRead(uint16_t start, uint16_t length)
{
  return sendCommand(MODBUS_FUNC_READ, start, length);
}
bool WindSensor::receiveRegisterRead(uint8_t length, uint8_t *data)
{
  return receiveResponseAfterRead(MODBUS_FUNC_READ, 2 * length, data);
}

bool WindSensor::requestWindSpeed()
{
  return requestRegisterRead(WIND_REG_SPEED, 1);
}
bool WindSensor::receiveWindSpeed(float &speed)
{
  uint8_t data[2];
  if (!receiveRegisterRead(1, data))
  {
    return false;
  }
  uint16_t speedRaw = (data[0] << 8) | data[1];
  speed = static_cast<float>(speedRaw / 10.0f);
  if (speedRaw > 1000)
  {
    return false; // invalid speed
  }
  return true;
}

bool WindSensor::readWindSpeed(float &speed, int retries, int retryDelayMs)
{
  for (int i = 0; i < retries; ++i)
  {
    if (!requestWindSpeed())
    {
      delay(retryDelayMs);
      continue;
    }
    if (!receiveWindSpeed(speed))
    {
      delay(retryDelayMs);
      continue;
    }
    return true;
  }
  return false;
}
bool WindSensor::readBaufort(uint16_t &baufort)
{
  if (!requestRegisterRead(0x0001, 1))
  {
    return false;
  }
  uint8_t data[2];
  if (!receiveRegisterRead(1, data))
  {
    return false;
  }
  baufort = (data[0] << 8) | data[1];
  return true;
}
bool WindSensor::readDeviceAddress(uint8_t &deviceAddress)
{
  if (!requestRegisterRead(WIND_REG_ADDRESS, 1))
  {
    return false;
  }
  uint8_t data[2];
  if (!receiveRegisterRead(1, data))
  {
    return false;
  }
  deviceAddress = data[1]; // The device address is in the second byte
  return true;
}
bool WindSensor::readBaudrate(uint64_t &baudrate)
{
  if (!requestRegisterRead(WIND_REG_BAUDRATE, 1))
  {
    return false;
  }
  uint8_t data[2];
  if (!receiveRegisterRead(1, data))
  {
    return false;
  }
  uint16_t baudrateCode = (data[0] << 8) | data[1];
  switch (baudrateCode)
  {
  case 0x0000:
    baudrate = 2400;
    break;
  case 0x0001:
    baudrate = 4800;
    break;
  case 0x0002:
    baudrate = 9600;
    break;
  case 0x0003:
    baudrate = 19200;
    break;
  case 0x0004:
    baudrate = 38400;
    break;
  case 0x0005:
    baudrate = 57600;
    break;
  case 0x0006:
    baudrate = 115200;
    break;
  default:
    baudrate = 0;
    return false;
  }
  return true;
}
bool WindSensor::writeDeviceAddress(uint8_t deviceAddress)
{
  return sendCommand(MODBUS_FUNC_WRITE, WIND_REG_ADDRESS, deviceAddress);
}
bool WindSensor::writeBaudrate(uint64_t baudrate)
{
  uint16_t baudrateCode;
  switch (baudrate)
  {
  case 2400:
    baudrateCode = 0x0000;
    break;
  case 4800:
    baudrateCode = 0x0001;
    break;
  case 9600:
    baudrateCode = 0x0002;
    break;
  case 19200:
    baudrateCode = 0x0003;
    break;
  case 38400:
    baudrateCode = 0x0004;
    break;
  case 57600:
    baudrateCode = 0x0005;
    break;
  case 115200:
    baudrateCode = 0x0006;
    break;
  default:
    return false; // unsupported baudrate
  }
  return sendCommand(MODBUS_FUNC_WRITE, WIND_REG_BAUDRATE, baudrateCode);
}

bool WindSensor::readAnyRegister(uint16_t reg, uint16_t &value)
{
  if (!requestRegisterRead(reg, 1))
  {
    return false;
  }
  uint8_t data[2];
  if (!receiveRegisterRead(1, data))
  {
    return false;
  }
  value = (data[0] << 8) | data[1];
  return true;
}
bool WindSensor::writeAnyRegister(uint16_t reg, uint16_t value)
{
  if (!sendCommand(MODBUS_FUNC_WRITE, reg, value))
  {
    return false;
  }
  uint8_t receivedAddr[2];
  uint8_t receivedData[2];
  if (!receiveResponseAfterWrite(MODBUS_FUNC_WRITE, reg, 2, receivedAddr, receivedData))
  {
    return false;
  }
  return true; // checks done in receiveResponseAfterWrite
}

void WindSensor::appendHexByte(String &output, uint8_t value)
{
  static constexpr char kHexDigits[] = "0123456789ABCDEF";

  output += kHexDigits[value >> 4];
  output += kHexDigits[value & 0x0F];
}
String WindSensor::formatRequest(const uint8_t *request)
{
  if (request == nullptr)
  {
    return "[MBTX] invalid request";
  }

  String reqStr;
  reqStr.reserve(70);

  reqStr += "[MBTX] addr=";
  appendHexByte(reqStr, request[0]);

  reqStr += " func=";
  appendHexByte(reqStr, request[1]);

  reqStr += " param1=";
  appendHexByte(reqStr, request[2]);
  appendHexByte(reqStr, request[3]);

  reqStr += " param2=";
  appendHexByte(reqStr, request[4]);
  appendHexByte(reqStr, request[5]);

  reqStr += " crc=";
  appendHexByte(reqStr, request[6]);
  appendHexByte(reqStr, request[7]);

  return reqStr;
}
String WindSensor::formatResponse(
    uint8_t length,
    const uint8_t *response,
    bool afterWrite)
{
  if (response == nullptr)
  {
    return "[MBRX] invalid response";
  }

  String respStr;
  respStr.reserve(42 + static_cast<size_t>(length) * 2);

  respStr += "[MBRX] addr=";
  appendHexByte(respStr, response[0]);

  respStr += " func=";
  appendHexByte(respStr, response[1]);

  size_t crcOffset;

  if (afterWrite)
  {
    respStr += " addr=";
    appendHexByte(respStr, response[2]);
    appendHexByte(respStr, response[3]);

    respStr += " data=";
    for (uint8_t i = 0; i < length; ++i)
    {
      appendHexByte(respStr, response[4 + i]);
    }

    crcOffset = 4U + length;
  }
  else
  {
    respStr += " len=";
    appendHexByte(respStr, response[2]);

    respStr += " data=";
    for (uint8_t i = 0; i < length; ++i)
    {
      appendHexByte(respStr, response[3 + i]);
    }

    crcOffset = 3U + length;
  }

  respStr += " crc=";
  appendHexByte(respStr, response[crcOffset]);     // CRC low
  appendHexByte(respStr, response[crcOffset + 1]); // CRC high

  return respStr;
}