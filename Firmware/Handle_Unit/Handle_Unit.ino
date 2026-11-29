/*
  SmartRide Helmet - HANDLE SIDE
  Board: ESP8266 D1 Mini
  ESP8266 core: 3.1.2

  UP button    -> D5 to GND
  DOWN button  -> D6 to GND
  Wiper button -> D7 to GND
  Relay IN     -> D1

  Helmet MAC: CC:50:E3:D6:A9:F2
  ESP-NOW channel 1
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <espnow.h>

#define BTN_UP     D5
#define BTN_DOWN   D6
#define BTN_WIPER  D7
#define RELAY_PIN  D1

// Default assumes your relay turns ON when GPIO is LOW.
// If your relay-only test showed HIGH = ON, swap these values.
#define RELAY_ON_LEVEL  LOW
#define RELAY_OFF_LEVEL HIGH

#define CMD_UP          1
#define CMD_DOWN        2
#define CMD_FULL_OPEN   3
#define CMD_FULL_CLOSE  4
#define CMD_WIPER       5
#define CMD_HEARTBEAT  10
#define CMD_ACK        20

#define GAS_CLEAR       30
#define GAS_DETECTED    31
#define SENSOR_WARMING  32

const unsigned long HEARTBEAT_INTERVAL_MS = 1000UL;
const unsigned long LINK_TIMEOUT_MS = 3000UL;
const unsigned long STATUS_TIMEOUT_MS = 2500UL;
const unsigned long LONG_PRESS_MS = 1000UL;
const unsigned long DEBOUNCE_MS = 35UL;

uint8_t helmetMac[6] = {
  0xCC, 0x50, 0xE3, 0xD6, 0xA9, 0xF2
};

ESP8266WebServer server(80);

unsigned long lastHeartbeatSent = 0;
unsigned long lastHelmetMessage = 0;
unsigned long lastGasStatus = 0;

uint8_t gasStatus = SENSOR_WARMING;
bool gotHelmetMessage = false;
bool gotGasStatus = false;
bool relayEnabled = false;

struct Button {
  uint8_t pin;
  bool stable;
  bool rawLast;
  bool longDone;
  unsigned long changedAt;
  unsigned long pressedAt;
};

Button upBtn    = {D5, HIGH, HIGH, false, 0, 0};
Button downBtn  = {D6, HIGH, HIGH, false, 0, 0};
Button wiperBtn = {D7, HIGH, HIGH, false, 0, 0};

void onDataReceive(uint8_t *mac, uint8_t *data, uint8_t len) {
  if (len < 1 || memcmp(mac, helmetMac, 6) != 0) return;

  uint8_t msg = data[0];
  unsigned long now = millis();

  if (msg == CMD_ACK) {
    gotHelmetMessage = true;
    lastHelmetMessage = now;
    return;
  }

  if (msg == GAS_CLEAR ||
      msg == GAS_DETECTED ||
      msg == SENSOR_WARMING) {

    gasStatus = msg;
    gotGasStatus = true;
    gotHelmetMessage = true;
    lastGasStatus = now;
    lastHelmetMessage = now;

    Serial.print("MQ-2 status received: ");

    if (msg == GAS_CLEAR) Serial.println("CLEAR");
    else if (msg == GAS_DETECTED) Serial.println("GAS DETECTED");
    else Serial.println("WARMING / NOT CLEARED");
  }
}

void sendCommand(uint8_t cmd) {
  uint8_t result = esp_now_send(helmetMac, &cmd, sizeof(cmd));

  Serial.printf("Command %u send: %s\n",
                cmd, result == 0 ? "queued" : "failed");
}

bool linkOK() {
  return gotHelmetMessage &&
         millis() - lastHelmetMessage <= LINK_TIMEOUT_MS;
}

bool statusFresh() {
  return gotGasStatus &&
         millis() - lastGasStatus <= STATUS_TIMEOUT_MS;
}

bool safeToEnableRelay() {
  return linkOK() &&
         statusFresh() &&
         gasStatus == GAS_CLEAR;
}

void updateRelay() {
  bool safe = safeToEnableRelay();

  digitalWrite(RELAY_PIN,
               safe ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);

  relayEnabled = safe;
}

void processButton(Button &b, uint8_t shortCmd,
                   uint8_t longCmd, bool hasLongPress) {
  unsigned long now = millis();
  bool raw = digitalRead(b.pin);

  if (raw != b.rawLast) {
    b.rawLast = raw;
    b.changedAt = now;
  }

  if (now - b.changedAt < DEBOUNCE_MS) return;

  if (raw != b.stable) {
    b.stable = raw;

    if (b.stable == LOW) {
      b.pressedAt = now;
      b.longDone = false;
    } else if (!b.longDone) {
      sendCommand(shortCmd);
    }
  }

  if (b.stable == LOW && hasLongPress &&
      !b.longDone &&
      now - b.pressedAt >= LONG_PRESS_MS) {

    sendCommand(longCmd);
    b.longDone = true;
  }
}

String gasText() {
  if (!linkOK()) return "HELMET DISCONNECTED";
  if (!statusFresh()) return "NO FRESH SENSOR STATUS";

  if (gasStatus == GAS_CLEAR) return "CLEAR";
  if (gasStatus == GAS_DETECTED) return "GAS DETECTED";

  return "WARMING / NOT CLEARED";
}

void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="refresh" content="2">
<title>SmartRide Helmet</title>
<style>
body{font-family:Arial;background:#101820;color:#fff;padding:20px}
.card{background:#263542;padding:18px;border-radius:12px;margin:12px 0}
h2{color:#67d5ff}
</style>
</head>
<body>
<h2>SmartRide Smart Helmet</h2>
<div class="card">
<h3>MQ-2 Digital Status</h3>
<b>GAS_STATUS</b>
</div>
<div class="card">
<h3>Relay Status</h3>
<b>RELAY_STATUS</b>
</div>
<p>Relay enables only when sensor status is CLEAR and communication is fresh.</p>
</body>
</html>
)rawliteral";

  page.replace("GAS_STATUS", gasText());
  page.replace("RELAY_STATUS",
               relayEnabled ? "ENABLED" : "DISABLED");

  server.send(200, "text/html", page);
}

void handleStatus() {
  String json = "{\"link_ok\":";
  json += linkOK() ? "true" : "false";
  json += ",\"sensor_status\":\"" + gasText() + "\"";
  json += ",\"relay_enabled\":";
  json += relayEnabled ? "true" : "false";
  json += "}";

  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_WIPER, INPUT_PULLUP);

  // Put relay in its OFF state immediately at startup.
  digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL);

  WiFi.mode(WIFI_AP_STA);
  bool apOK = WiFi.softAP("SmartHelmet", "Helmet123", 1);

  Serial.print("Wi-Fi AP: ");
  Serial.println(apOK ? "started" : "failed");

  Serial.print("Dashboard IP: ");
  Serial.println(WiFi.softAPIP());

  wifi_promiscuous_enable(1);
  wifi_set_channel(1);
  wifi_promiscuous_enable(0);

  if (esp_now_init() != 0) {
    Serial.println("ERROR: ESP-NOW init failed");

    while (true) {
      digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL);
      delay(1000);
    }
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);

  if (esp_now_add_peer(helmetMac, ESP_NOW_ROLE_COMBO,
                       1, NULL, 0) != 0) {
    Serial.println("WARNING: Helmet peer registration failed");
  }

  esp_now_register_recv_cb(onDataReceive);

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.begin();

  Serial.print("Handle MAC: ");
  Serial.println(WiFi.macAddress());

  Serial.println("Handle ready; relay starts DISABLED");
}

void loop() {
  server.handleClient();

  unsigned long now = millis();

  if (now - lastHeartbeatSent >= HEARTBEAT_INTERVAL_MS) {
    lastHeartbeatSent = now;
    sendCommand(CMD_HEARTBEAT);
  }

  processButton(upBtn, CMD_UP, CMD_FULL_OPEN, true);
  processButton(downBtn, CMD_DOWN, CMD_FULL_CLOSE, true);
  processButton(wiperBtn, CMD_WIPER, CMD_WIPER, false);

  updateRelay();

  static unsigned long lastLog = 0;

  if (now - lastLog >= 1000UL) {
    lastLog = now;

    Serial.print("Link=");
    Serial.print(linkOK() ? "OK" : "LOST");

    Serial.print(" | Sensor=");
    Serial.print(gasText());

    Serial.print(" | Relay=");
    Serial.println(relayEnabled ? "ENABLED" : "DISABLED");
  }

  delay(1);
}