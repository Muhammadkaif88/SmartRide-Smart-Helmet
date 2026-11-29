# Hardware Components List

| No. | Component | Quantity | Purpose | Notes |
|---|---|---:|---|---|
| 1 | ESP8266 D1 Mini | 2 | Main microcontrollers | 1 × Helmet Unit, 1 × Handle Control Unit |
| 2 | MQ-2 Gas Sensor Module | 1 | Digital gas/smoke detection | Uses `DO` pin (`D7`), 5V supply |
| 3 | Servo Motor | 2 | Visor and wiper actuation | Standard 5V hobby servos (e.g., SG90/MG90S) |
| 4 | 1-Channel Relay Module | 1 | Ignition-enable interlock | Driven by `D1` on Handle Unit |
| 5 | Push Buttons (Momentary) | 3 | Manual visor UP/DOWN & wiper toggle | Connected to `D5`, `D6`, `D7` (`INPUT_PULLUP`) |
| 6 | 5V Regulated Power Supply | As required | Powers MQ-2 heater and servo motors | Common `GND` with ESP8266 |
| 7 | Connecting Wires / Jumpers | As required | Interconnections | Breadboard / soldered wiring |
| 8 | Helmet | 1 | Physical mounting platform | Houses Helmet Unit, MQ-2, visor & wiper servos |
