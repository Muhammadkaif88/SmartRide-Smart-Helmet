# SmartRide – IoT Smart Helmet

**Project Category:** IoT | Embedded Systems | Smart Safety | Wireless Communication  
**Microcontrollers:** ESP8266 D1 Mini × 2  
**Communication:** ESP-NOW  
**Development Platform:** Arduino IDE

---

## 1. Project Overview

SmartRide is an IoT-based Smart Helmet system designed to improve rider safety through wireless communication, gas detection, and automated helmet operations.

The system consists of two ESP8266 D1 Mini microcontrollers. One is installed inside the helmet, and the other is installed on the vehicle handle/control unit.

The helmet unit monitors the MQ-2 gas sensor and controls the automatic visor and wiper mechanisms. The handle unit receives sensor status wirelessly and controls the ignition-enable relay based on the received safety status.

Both units communicate using ESP-NOW wireless communication, allowing fast communication without requiring an internet connection.

### Main Features

- Wireless communication between helmet and handle unit.
- MQ-2 digital gas detection.
- Automatic visor opening and closing.
- Servo-based automatic helmet wiper.
- Button-based manual control.
- Relay-based ignition-enable control.
- Fail-safe relay control during communication loss.
- Wi-Fi-based monitoring dashboard (`SmartHelmet` SoftAP with `/` HTML UI and `/status` JSON endpoint).
- Real-time sensor status monitoring.

---

## 2. System Architecture

The project is divided into two main sections.

### A. Helmet Unit

The helmet unit is responsible for sensor monitoring and mechanical operations.

Functions:
- Reads the MQ-2 digital output.
- Detects gas/smoke conditions (with 60s startup warm-up and 5s clear stability period).
- Sends sensor status to the handle unit through ESP-NOW every 500 ms.
- Controls the helmet visor using a servo motor.
- Controls the helmet wiper using another servo motor.
- Responds to wireless commands from the handle unit and acknowledges heartbeats.

### B. Handle Control Unit

The handle unit manages user controls, wireless communication, and relay operation.

Functions:
- Sends wireless heartbeat and user commands to the helmet.
- Receives sensor status and acknowledgements from the helmet.
- Reads UP, DOWN, and Wiper push buttons with debounce and long-press detection.
- Monitors helmet communication freshness (`3000 ms` link timeout, `2500 ms` sensor status timeout).
- Controls the ignition-enable relay (starts `DISABLED` at boot).
- Provides a Wi-Fi monitoring dashboard (SoftAP SSID: `SmartHelmet`, auto-refreshing status page and `/status` JSON endpoint).

---

## 3. System Working Principle

1. Both ESP8266 boards initialize and establish ESP-NOW communication on Channel 1.
2. The handle unit periodically sends heartbeat messages (`CMD_HEARTBEAT`) to the helmet every 1000 ms.
3. The helmet reads the MQ-2 digital output (`DO` on `D7`).
4. The helmet sends one of three statuses:
   - `CLEAR` (`GAS_CLEAR`)
   - `GAS DETECTED` (`GAS_DETECTED`)
   - `WARMING / NOT CLEARED` (`SENSOR_WARMING`)
5. The handle unit receives the sensor status and checks communication availability.
6. The relay is enabled only when the sensor reports `CLEAR` and communication/status are fresh.
7. If gas is detected, sensor status becomes invalid/stale, or communication is lost, the relay is disabled.
8. Short presses on the UP and DOWN buttons move the visor in 15° steps.
9. A long press (≥ 1000 ms) opens (90°) or closes (0°) the visor completely.
10. The wiper button toggles continuous automatic wiper movement.

---

## 4. Hardware Components

| No. | Component | Quantity | Purpose |
|---|---|---:|---|
| 1 | ESP8266 D1 Mini | 2 | Main controllers |
| 2 | MQ-2 Gas Sensor Module | 1 | Digital gas detection |
| 3 | Servo Motor | 2 | Visor and wiper movement |
| 4 | 1-Channel Relay Module | 1 | Ignition-enable control |
| 5 | Push Buttons | 3 | Manual user control |
| 6 | 5V Regulated Power Supply | As required | Sensor and servo power |
| 7 | Connecting Wires | As required | Circuit connections |
| 8 | Helmet | 1 | Project installation platform |

See [Hardware/Components_List.md](Hardware/Components_List.md) for additional notes.

---

## 5. Circuit Connections

### A. Helmet Unit – ESP8266 D1 Mini

| Component | Pin | ESP8266 Pin |
|---|---|---|
| MQ-2 Sensor | DO | D7 |
| MQ-2 Sensor | VCC | 5V regulated supply |
| MQ-2 Sensor | GND | GND |
| Visor Servo | Signal | D5 |
| Wiper Servo | Signal | D6 |
| Servo Power | VCC | External regulated 5V |
| Servo Ground | GND | Common GND |

**Note:** MQ-2 Analog Output (AO) is not used. Only Digital Output (DO) is connected. Ensure MQ-2 DO logic voltage is safe for the ESP8266 GPIO (3.3V logic).

See [Hardware/Helmet_Connections.md](Hardware/Helmet_Connections.md).

### B. Handle Unit – ESP8266 D1 Mini

| Component | Connection | ESP8266 Pin |
|---|---|---|
| UP Button | Button to GND | D5 |
| DOWN Button | Button to GND | D6 |
| Wiper Button | Button to GND | D7 |
| Relay Module | IN | D1 |
| Relay Module | VCC | According to module rating |
| Relay Module | GND | GND |

The buttons use the internal `INPUT_PULLUP` configuration.

See [Hardware/Handle_Connections.md](Hardware/Handle_Connections.md).

---

## 6. Communication Details

**Communication Protocol:** ESP-NOW  
**Wireless Channel:** Channel 1  
**Helmet MAC Address:** `CC:50:E3:D6:A9:F2`

### Command Structure

| Command | Value | Function |
|---|---:|---|
| `CMD_UP` | 1 | Visor up (+15°) |
| `CMD_DOWN` | 2 | Visor down (-15°) |
| `CMD_FULL_OPEN` | 3 | Fully open visor (90°) |
| `CMD_FULL_CLOSE` | 4 | Fully close visor (0°) |
| `CMD_WIPER` | 5 | Toggle wiper |
| `CMD_HEARTBEAT` | 10 | Connection monitoring |
| `CMD_ACK` | 20 | Acknowledgement |
| `GAS_CLEAR` | 30 | Sensor clear |
| `GAS_DETECTED` | 31 | Gas detected |
| `SENSOR_WARMING` | 32 | Sensor not cleared / warming |

---

## 7. Mechanical Operations

### Automatic Visor

- Controlled using a servo motor on `D5`.
- Short UP press: +15° movement (up to 90°).
- Short DOWN press: -15° movement (down to 0°).
- Long UP press (≥ 1000 ms): Fully open (90°).
- Long DOWN press (≥ 1000 ms): Fully close (0°).

### Automatic Wiper

- Controlled using a servo motor on `D6`.
- Activated and deactivated using the handle wiper button (`D7`).
- Movement range: 35° to 160°.
- Continuous back-and-forth movement while enabled (8 ms per degree step).

---

## 8. Relay Control Logic

The handle unit controls the relay (`D1`) based on sensor status and wireless communication.

| Condition | Relay State |
|---|---|
| Sensor `CLEAR` and communication active | ENABLED |
| Gas detected | DISABLED |
| Sensor warming / not cleared | DISABLED |
| Helmet disconnected (`> 3000 ms` timeout) | DISABLED |
| Sensor status timeout (`> 2500 ms` timeout) | DISABLED |

The relay is configured as an ignition-enable interlock. It must be tested with a low-voltage test load before any vehicle integration.

---

## 9. Software and Development Tools

| Software / Platform | Purpose |
|---|---|
| Arduino IDE | Firmware development |
| ESP8266 Arduino Core 3.1.2 | Board support |
| ESP-NOW | Wireless communication |
| Servo Library | Servo motor control |
| ESP8266WiFi | Wi-Fi configuration |
| ESP8266WebServer | Monitoring dashboard |

---

## 10. Project Folder Structure

```text
SmartRide-Smart-Helmet/
│
├── README.md
│
├── Firmware/
│   ├── Helmet_Unit/
│   │   └── Helmet_Unit.ino
│   │
│   └── Handle_Unit/
│       └── Handle_Unit.ino
│
├── Hardware/
│   ├── Helmet_Connections.md
│   ├── Handle_Connections.md
│   └── Components_List.md
│
├── Images/
│   ├── Project_Overview.jpg
│   ├── Helmet_Unit.jpg
│   ├── Handle_Unit.jpg
│   └── Circuit_Diagram.png
│
└── LICENSE
```

---

## 11. Safety and Limitations

- MQ-2 is a general-purpose gas/smoke sensor and is not a calibrated alcohol breathalyser.
- Digital output sensitivity depends on the sensor module's potentiometer setting.
- The sensor requires proper initial conditioning and testing.
- MQ-2 DO voltage must be compatible with the ESP8266 input voltage (3.3V).
- Servo motors require a suitable external power supply.
- All power supply grounds must be connected appropriately.
- The relay system is a prototype ignition-enable interlock and must not interrupt an engine while the vehicle is moving.
- Vehicle integration must be performed by a qualified technician.
- This prototype is not a certified road-safety or vehicle-control device.

---

## 12. Future Improvements

- GPS tracking integration.
- Mobile application integration.
- Emergency SOS functionality.
- Helmet wearing detection.
- Advanced rider safety monitoring.
- Improved gas sensing and calibration.
- Battery monitoring system.
- Cloud-based safety event logging.

---

**Project Name:** SmartRide – IoT Smart Helmet  
**Platform:** ESP8266  
**Project Type:** IoT-Based Smart Safety System
