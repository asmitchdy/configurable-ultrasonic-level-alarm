# Wiring Guide

Disconnect ESP32 power before changing wiring. All components share a common GND.

## Pin map

| Component pin | Connect to |
|---|---|
| HC-SR04 VCC | ESP32 5V / VIN |
| HC-SR04 TRIG | GPIO25 |
| HC-SR04 ECHO | Divider tap, then GPIO26 |
| HC-SR04 GND | GND |
| OLED VCC | 3V3 |
| OLED GND | GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| UP button | GPIO32 and GND; the button joins them when pressed |
| DOWN button | GPIO33 and GND; the button joins them when pressed |
| LED | GPIO27 through a 220 Ω resistor, then to GND |
| Buzzer S | GPIO18 |
| Buzzer − | GND |
| Buzzer middle pin | Leave unconnected on this module |

## HC-SR04 Echo divider

The sensor's Echo output can be 5 V, so do not connect it directly to the ESP32. Use three 1 kΩ resistors:

```text
                         ┌──────────── GPIO26
HC-SR04 ECHO ──[1 kΩ]────●
                         └──[1 kΩ]──[1 kΩ]── GND

```
The GPIO26 wire connects at the junction after the first resistor. The remaining two resistors continue from that junction to GND.

## Notes
- The HC-SR04 drums face into the box, with a clear path to the contents.
- Button inputs use the ESP32's internal pull-up resistors, so each button connects its GPIO pin to GND when pressed.
- Keep the buzzer's middle pin disconnected, as confirmed for the module used in this build.
