# Configurable Ultrasonic Level Alarm

An ESP32 prototype that estimates the level of material in a container by measuring the distance from an HC-SR04 ultrasonic sensor to the material surface. It provides an adjustable alarm limit, OLED readout, LED and buzzer alerts, persistent settings, and basic sensor fault reporting.

> **Status:** Working bench prototype. It demonstrates embedded sensing, signal filtering, button input, persistent settings, enclosure integration, and fault reporting. It has not been validated for industrial or safety-critical use.

## Features

- HC-SR04 distance measurement with a five-sample median filter.
- 128 × 64 I2C OLED shows distance, setpoint, and status.
- UP and DOWN buttons adjust the alarm limit from 5.0 cm to 20.0 cm in 0.5 cm steps.
- ESP32 Preferences saves the selected limit across restart and power loss.
- LED and buzzer activate when filtered distance reaches or falls below the limit.
- 1.0 cm hysteresis keeps the alarm active until distance rises at least 1.0 cm above the limit.
- Three consecutive missed echoes produce a sensor-fault warning; valid readings clear the fault.
- Serial Monitor outputs comma-separated time, distance, setpoint, and status.

## System overview

Target surface → HC-SR04 → ESP32 → OLED, LED, buzzer, and Serial Monitor. UP/DOWN buttons set the alarm limit; ESP32 Preferences stores it.

## Hardware

- ESP32 development board with expansion board
- HC-SR04 ultrasonic sensor
- SSD1306-compatible I2C OLED
- Two momentary push buttons
- LED and 220 Ω resistor
- Buzzer module
- Three 1 kΩ resistors for the Echo divider
- Breadboard, jumper wires, and a cardboard test container

## Wiring

All grounds share a common ground. The HC-SR04 Echo output passes through a resistor divider before reaching the ESP32.

| Signal | Connection |
|---|---|
| HC-SR04 VCC | ESP32 5 V / VIN |
| HC-SR04 TRIG | GPIO25 |
| HC-SR04 ECHO | Divider tap to GPIO26 |
| HC-SR04 GND | GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| OLED VCC | 3.3 V |
| OLED GND | GND |
| UP button | GPIO32 to GND while pressed |
| DOWN button | GPIO33 to GND while pressed |
| LED | GPIO27 through 220 Ω resistor to GND |
| Buzzer S | GPIO18 |
| Buzzer − | GND |
| Buzzer middle pin | Unconnected on the module used |

### Echo divider

Three 1 kΩ resistors form a 1 kΩ / 2 kΩ divider. GPIO26 connects at the junction after the first resistor:

HC-SR04 ECHO — [1 kΩ] — GPIO26 tap — [1 kΩ] — [1 kΩ] — GND

Do not connect HC-SR04 Echo directly to an ESP32 GPIO.

## Alarm behavior

With the alarm limit set to 10.0 cm:

- Filtered distance at or below 10.0 cm: HIGH LEVEL, LED and buzzer on.
- Filtered distance at or above 11.0 cm: NORMAL, LED and buzzer off.
- Between 10.0 cm and 11.0 cm: previous alarm state is retained.

The hysteresis gap reduces rapid switching when readings fluctuate near the limit.

## Prototype validation

Verified on the assembled cardboard box prototype:

- Both buttons changed the setpoint in 0.5 cm steps. The 5.0 cm and 20.0 cm limits held at their boundaries and persisted after restart.
- OLED, LED, and buzzer responded to the distance alarm.
- Disconnecting Echo produced CHECK SENSOR on the OLED and SENSOR_FAULT in Serial Monitor, with LED and buzzer warning. Reconnecting Echo restored normal readings and cleared the fault.
- At a 10.0 cm setpoint, the alarm activated around a 9.6 cm filtered reading. It stayed active near the threshold and cleared as the target moved farther away.

### Distance spot checks

Three filtered readings were collected at each ruler distance during bench checks:

| Ruler distance | Readings | Mean reading | Mean error |
|---:|---|---:|---:|
| 10 cm | 9.6, 9.2, 9.9 cm | 9.57 cm | −0.43 cm |
| 15 cm | 15.0, 14.7, 14.8 cm | 14.83 cm | −0.17 cm |
| 20 cm | 19.9, 20.2, 19.9 cm | 20.00 cm | 0.00 cm |

With the final box mounting and a flat cardboard target:

| Target distance | Filtered readings | Status |
|---:|---|---|
| 15 cm | 15.3, 15.7, 15.7 cm | NORMAL |
| 9 cm | 9.6, 9.9, 9.3 cm | HIGH LEVEL |

The empty-box reading was about 27.5 cm. After cutting a loading opening, readings varied roughly from 26.9 cm to 27.8 cm. The sensor was fixed horizontally with both drum openings facing into the box.

A flat cardboard target gave steadier readings than crumpled paper alone. Crumpled paper has a soft, uneven surface that can scatter or weaken ultrasonic echoes. A flat card placed on top of the contents is a more repeatable test surface.

Measure from the front rim of a sonar drum along its line of sight to the target. Breadboard rails are not distance references.

## Firmware

The project is programmed in the Arduino IDE for ESP32. The sketch uses Wire, Adafruit GFX, Adafruit SSD1306, and the ESP32 Preferences library. The current working sketch should be added to this repository as an Arduino .ino file so others can reproduce the build.

## Limitations and next improvements

- This is a cardboard bench prototype, not a deployed industrial level instrument.
- HC-SR04 readings depend on target angle, surface texture, sensor mounting, and enclosure geometry.
- The spot checks used three repetitions per point; a rigid fixture and more repetitions would strengthen the accuracy estimate.
- The fault response is a prototype feature and has not been evaluated for safety-critical use.
- A future revision could add a rigid sensor mount, a repeatable loading flap, a documented calibration procedure, and longer-duration tests.

## License

No license has been selected yet.
