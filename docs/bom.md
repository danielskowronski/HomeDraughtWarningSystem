# BOM

## Sensor

1. wind speed sensor with RS485 output, sample one from AliExpress: `30m/s Polycarbon Wind Speed Direction Sensor Weather Station Outdoor 3 Cup Anemometer Sensor Output RS485 4-20MA 0-5V 0-10V`
2. optional extension cable for wind sensor: 4 wire, likely Aohua M10
3. mounting kit:
   1. [3D printed object](../mounting_kit/mounting_kit.scad)
   2. 4x M4x6 screw - flat head
   3. 4x M4 nut
   4. advesives, e.g. 3M Command medium sized strips

## Main unit

### Electrical

1. perf board 40x60mm
2. 2x goldpin sockets 1x20 pins
3. ESP32 dev board
4. piezo buzzer
5. 4-pin internal connector for OLED (pair) - JST XH 2.54mm
6. 128x32 I2C OLED 0.91"
7. 4-pin external connector for Modbus (pair) - 12EDG screw terminal block
8. MAX3485CPA+
9. PPTC at least 5V 500mA

### Case

1. [3D printed bottom](../base_case/bottom.scad)
2. [3D printed top](../base_case/top.scad) - in 2 pieces
3. 4x M2 standoff 20mm (F-F)
4. 4x M2 standoff 5+4mm (F-M)
5. 8x M2x6 screw - flat head
