# Reverse Engineering

## Device

### Device Indetification

- Manual link: https://drive.google.com/drive/folders/1UtHux2FOm86T6XeMavoml8_Je3VxJqu5
- Manual title: `Carbonization Wind speed transmitter (485Type)`
- External label: `Wind Speed Sensor`, multiple output options 0 RS485, pules 4-20mA, analog 0-5V, analog 0-10V
- Board marking: `WDS01 V2.1`

### Device family

It appears to be clone of Renke [`RS-FSJT-N01`](https://www.renkeer.com/product/polycarbon-wind-speed-sensor/). Instruction manual suggest or outright claims many things, which are not implemented properly.

### Components

- MCU: `HC32F005C6PA`
- RS485 transceiver: `3PEAK TP8485E B0PY`

### MCU

PCB has unpopulated connector `H3` with pins `V-D-C-G-R`, which are connected to debugging interface on MCU - serving SWD and UART. Unfortunately, flash is locked and cannot be read. Moreover, firmware doesn't emit any data during runtime.

For reference, you need HDSC ISP and USB-TTL dongle with RST pin, baudrate is `691200`. Tools can be found in many places, e.g. [here](https://github.com/Xinyuan-LilyGO/T-HC32).

## ModBus

### Protocol

It's supposed to be ModBus RTU, supports only functions `0x03` and `0x06`. Some crude exception handling exists.

Device address can be set to anything in range of one byte, inluding broadcast `0x00`. It also responds to read requests sent to broadcast address.

### ModBus register analysis

I scanned all valid ModBus registers (`0x0000`-`0xFFFF`) and only the following responded to `0x03` command. Moreover, it appears that implementation of ModBus is very poor and registers which should be read only appear to "accept" writes if value requested is the same as current.

#### Sensor readings

- `0x0000`
  - officially known to contain wind speed in 0.1 m/s increments
  - wind direction sensor contains angle here
  - all variants I've seen us the same register
- `0x0001`
  - in my device, it's undocumented but contains wind speed in Beaufort
  - other devices mention "conductivity"
  - wind direction uses it to map angle to 0-7 values
- `0x0002`
  - wind direction uses it to map angle to 0-15 values
  - in my device it's always 0
- `0x002A`
  - undocumented, copy of `0x0000`

#### Unknown all zero

Those registers always `0x0000`, part of them very likely is used in more complex devices.

- `0x0003`
- `0x0004`
- `0x0005`
- `0x0006`
- `0x0007`
- `0x0009`
- `0x000A`
- `0x000B`
- `0x000C`
- `0x000D`
- `0x000E`
- `0x0015`
- `0x0016`
- `0x0017`

#### Unknown variable

Thos registers apperato hold some status value. Purpose is unknown.

- `0x0008` - `0x0000` or `0x0001`
- `0x0013` - `0x0000` or `0x000F`
- `0x0014` - `0x0000` or `0x0001`
- `0x0015` - `0x0000` or `0x0001`

#### Settings

There's set of registers for holding protocol settings.

Some other device appears to have following sequence:

1. R/W model code, should be `0x0000`-0xFFFF`
2. R/W number of measuring points
3. ModBus device address, theoretically should be `0x01`-`0xF7`, some device spec says `0xF9` as max, firmware may accept `0x00` (broadcast)
4. RS485 Baudrate, index from list of baudrates, not actual value
5. Communication mode, undocumented and dangerous!
6. Protocol type, undocumented and dangerous!

In my device, I suspect this range to contain settings:

- `0x000F` = `0x0100` - value of 256, it can be number of measuring points or some divider for configuring analog outputs (changing range from 30 to 60m/s in those outputs)
- `0x0010` = `0x0003` - matches expected factory address, immediately reacts to change
- `0x0011` = `0x0002` - matches 3rd baudrate from manual = 9600, matches factory default, reacts to change
- `0x0012` = `0x003F` - value of 63, unknown

## Configuring device

This device does not validate settings and may accept completely invalid ones. 

**CAUTION**: Settings are stored in same flash and firmware, which is locked (and obviously persists power cycles). There's no pin to perform factory reset. There's no known magic packet over RS485 to recover device. HC32F005 platform has no known vulnerabilities for bypassing flash read lock. If you set incorrectly, device is dead and you can only recretae original firmware by writing it from scratch.

### ModBus address

Register `0x0010` accepts writes. Change is immediate.

It was tested within range of 0-9 and those worked correctly.

Setting address to value of broadcast (`0x00`) and device kept responding to read requests, which is invalid behaviour. 

Some documentation versions specify range up to 255, but valid ModBus should be 1-247. In one instance, there was magic variant of broadcast address (`0xFE`) which was supposed to get device to respond to broadcast read request (e.g. when address is unknown).

### Baudrate

Based on many variants of the documentation, this is simple enum mapping:

- `0` - `2400`
- `1` - `4800`
- `2` - `9600` (default)
- `3` - `19200`
- `4` - `38400`
- `5` - `57600`
- `6` - `115200` 

To confirm for your device, take list of baudrates, check factory one, find index and deduce order. Keep in mind that Renke has device variant where `7` is actually `1200`.

**CAUTION**: one of my devices bricked after setting baudrate 115200. I only confirmed 2400, 4800, 9600 and 19200.
