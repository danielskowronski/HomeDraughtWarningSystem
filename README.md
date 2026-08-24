# Home Draught Warning System

Use cheap Chinese wind speed sensor as early warning system for draughts (drafts) in houses / apartments which have very good wind path.

Project components:

1. actual wind sensor (RS485 output)
2. 3D printed mounting plate for wind sensor
3. main unit hardware soldered on perf-board, esp32 based
4. platform.io code supporting local OLED display and MQTT publisher
5. 3D printed case for main unit
6. Home Assistant automations etc.

## Architecture

It's assumed that environment already has reliable MQTT broker and some data consumer, capable of displaying live data, timeseries logging and alerting; there's built-in support for HomeAssistant MQTT auto-discovery.

Main unit contains ESP32 devboard (NodeMCU-32S), MAX3485CPA+ RS485 transceiver connected to external terminal for ModBus, OLED display and buzzer. It's powered directly from USB-C port on devboard. Sensor is connected via 4-wire cable: A/B pair for ModBus, common ground and 5V supply. Power is drawn from VCC pin of devboard (directly from USB) via PPTC for safety. Sensor should not draw more than 100mA, so even with ESP32 it should be OK to use common USB power supply or PC.

Currently firmware receives WiFi and MQTT credentials from set of `#define` macros in [`./code/src/SECRETS.h`](./code/src/SECRETS.md). Configuration options are also passed from consts in source code, thus requiring recompilation to change.

Firmware scope:

1. WiFi + MQTT init and connection management
2. logging to USB serial port with fork of [MycilaLogger](https://github.com/mathieucarbou/MycilaLogger) with configurable levels, allowing detailed debugging of ModBus
3. `WindSensor` class, which handles ModBus over MAX3485CPA+, exposes registries read/write and abstracts device-specific functions (wind speed reading, configuration reading); this could use existing library for ModBus, but I failed to realize instruction manual describes well established comms standard
4. main loop which polls wind speed sensor, stores value in global variable and immediately updates OLED with live reading
5. second loop running on other core, which maintains MQTT connection and checks if new speed value should be published; it also handles offline/online status for availability topic

## Repository structure

### Base unit case - 3D print

[`base_case`](./base_case/) contains OpenSCAD code depending on BOSL2. `common.scad` has dimensions, `bottom.scad` and `top.scad` contain renderable parts.

Bottom is to be printed directly, top can be printed directly with supports *or* can be split in half along longer edge since screws will hold it together.

### Mounting plate - 3D print

[`mounting_kit`](./mounting_kit/) contains OpenSCAD code depending on BOSL2. Sinlge `mounting_kit.scad` has dimensions and object to render.

### Electrical

[`electrical`](./electrical/) contains PDF with perf board layout and source JSON for unreleased prototype tool, whioch generated this PDF.

### Code

[`code`](./code/) contains Platform.io code. 

### Documentation

1. [Demo](./docs/demo.md) containing photos
1. [BOM](./docs/bom.md)
2. [reverse engineering notes from my device](./docs/reverse_engineering.md)
3. [protocol for wind sensor](./docs/protocol.md)
