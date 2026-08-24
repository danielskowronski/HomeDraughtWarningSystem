# Protocol

Device uses standard ModBus RTU with CRC. Factory default baudrate is usually 9600 8N1, but may be different as stated on sticker. 

Default address may be on sticker or in shipped manual. It's usually `0x03`, `0x02` or `0x01`. If in doubt - some devices will respond to broadcast reading.

Most commonly, only functions `0x03` (read multiple holding registers) and `0x06` (write single register) are supported.

## Sensor data

**Main device reading is in register `0x0000`.** Wind sensor has speed in m/s multiplied by 10. Wind direction sensor has angle in degrees ultiplied by 10.

Derived readings like converted units are in register `0x0001`. Wind sensor has Beaufort as integers, wind direction in 8 steps.

Some sensors like wind direction may use `0x0002` to hold further derived values like wind direction in 16 steps.

## Settings

Device is supposed to have address and baudrate configurable. Various models have different registers.

Additionaly, device may expose way to change other reading methods like analog output to change scale (0-30m/ss or 0-60m/s), but usually boards configured for RS485 don't have chips enabling such output.

Setting address should be safe (although setting it above 256 may break device), baudrate is known to be problematic. 

### "Carbonization Wind speed transmitter (485Type)"

Device described in [reverse_engineering.md](./reverse_engineering.md).

- Device address: `0x0010`, factory default `0x0003`
- Baudrate: `0x0011`, kept as enum indexes, factory default `0x0002` = `9600`
  - confirmed to be safe in range 0-4

