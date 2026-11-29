# Helmet Unit – Hardware Connections

**Controller:** ESP8266 D1 Mini  
**Firmware:** `Firmware/Helmet_Unit/Helmet_Unit.ino`

## Pin Mapping

| Component | Component Pin | ESP8266 D1 Mini Pin | Notes |
|---|---|---|---|
| MQ-2 Gas Sensor Module | DO | `D7` | Digital output only (`LOW` = gas detected by default) |
| MQ-2 Gas Sensor Module | VCC | 5V regulated supply | Required by MQ-2 heater coil |
| MQ-2 Gas Sensor Module | GND | `GND` | Common ground with ESP8266 |
| Visor Servo Motor | Signal | `D5` | Range: `0°` (closed) to `90°` (open) |
| Wiper Servo Motor | Signal | `D6` | Sweep range: `35°` to `160°` |
| Servo Power | VCC | External regulated 5V | Do not power servos from the ESP8266 3.3V pin |
| Servo Ground | GND | Common `GND` | Tie external 5V supply GND to ESP8266 GND |

## Wiring Notes

- **MQ-2 Analog Output (AO):** Not connected. Only the Digital Output (`DO`) pin is read by the firmware.
- **Logic Level Compatibility:** Verify that the MQ-2 module's `DO` pin outputs a 3.3V-safe signal or use a voltage divider/level shifter before connecting to `D7`.
- **Servo Power:** Both servos should be powered from an external regulated 5V supply capable of handling peak stall currents, sharing a common ground with the ESP8266.
- **Sensor Logic Inversion:** If your MQ-2 module outputs `HIGH` on gas detection instead of `LOW`, update `GAS_DETECTED_LEVEL` in `Helmet_Unit.ino`.
