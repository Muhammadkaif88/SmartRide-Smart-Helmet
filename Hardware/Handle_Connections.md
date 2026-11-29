# Handle Unit – Hardware Connections

**Controller:** ESP8266 D1 Mini  
**Firmware:** `Firmware/Handle_Unit/Handle_Unit.ino`

## Pin Mapping

| Component | Connection / Pin | ESP8266 D1 Mini Pin | Configuration / Notes |
|---|---|---|---|
| UP Push Button | One side to pin, other to `GND` | `D5` | Internal `INPUT_PULLUP` enabled |
| DOWN Push Button | One side to pin, other to `GND` | `D6` | Internal `INPUT_PULLUP` enabled |
| Wiper Push Button | One side to pin, other to `GND` | `D7` | Internal `INPUT_PULLUP` enabled |
| 1-Channel Relay Module | `IN` | `D1` | Default active-LOW (`RELAY_ON_LEVEL = LOW`) |
| 1-Channel Relay Module | `VCC` | According to module rating | Typically 5V (check module spec) |
| 1-Channel Relay Module | `GND` | `GND` | Common ground with ESP8266 |

## Wiring & Configuration Notes

- **Buttons:** All three buttons (`D5`, `D6`, `D7`) are wired between their respective GPIO pin and `GND`. No external pull-up resistors are required because `INPUT_PULLUP` is used in firmware.
- **Short vs. Long Press:**
  - `UP` / `DOWN`: Short press steps the visor by 15°. Holding for `>= 1000 ms` sends `CMD_FULL_OPEN` / `CMD_FULL_CLOSE`.
  - `Wiper`: Short press toggles continuous wiper sweep on/off.
- **Relay Polarity:** The firmware defaults to `RELAY_ON_LEVEL LOW` and `RELAY_OFF_LEVEL HIGH`. If your relay board triggers on `HIGH`, swap those two macro definitions in `Handle_Unit.ino`.
- **Fail-Safe Startup:** `RELAY_PIN` is initialized to `RELAY_OFF_LEVEL` immediately during `setup()` so the ignition-enable relay stays `DISABLED` on boot until valid `GAS_CLEAR` communication is received.
- **Target Helmet MAC:** Update `helmetMac[6]` in `Handle_Unit.ino` if using a different Helmet ESP8266 board (currently `CC:50:E3:D6:A9:F2`).
