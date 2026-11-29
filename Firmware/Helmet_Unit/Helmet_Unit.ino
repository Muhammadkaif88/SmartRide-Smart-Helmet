/*
  SmartRide Helmet - HELMET SIDE
  Board: ESP8266 D1 Mini
  ESP8266 core: 3.1.2

  MQ-2 DO     -> D7
  Visor servo -> D5
  Wiper servo -> D6
  ESP-NOW channel 1
*/

#include <ESP8266WiFi.h>
#include <espnow.h>
#include <Servo.h>

#define MQ2_DO_PIN D7
#define VISOR_PIN  D5
#define WIPER_PIN  D6

// Most MQ-2 modules pull DO LOW when gas is detected.
// If your module behaves oppositely, change LOW to HIGH.
#define GAS_DETECTED_LEVEL LOW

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

const unsigned long WARMUP_MS = 60000UL;
const unsigned long CLEAR_STABLE_MS = 5000UL;
const unsigned long STATUS_INTERVAL_MS = 500UL;

const int VISOR_MIN = 0;
const int VISOR_MAX = 90;
const int VISOR_STEP = 15;

const int WIPER_MIN = 35;
const int WIPER_MAX = 160;
const unsigned long WIPER_STEP_MS = 8;

Servo visorServo;
Servo wiperServo;

uint8_t handleMac[6];
bool handleKnown = false;

int visorAngle = VISOR_MIN;
int wiperAngle = WIPER_MIN;
int wiperDirection = 1;

bool wiperEnabled = false;

unsigned long bootTime = 0;
unsigned long clearStart = 0;
unsigned long lastStatusSend = 0;
unsigned long lastWiperStep = 0;

uint8_t gasStatus = SENSOR_WARMING;

void onDataReceive(uint8_t *mac, uint8_t *data, uint8_t len) {
  if (len < 1) return;

  uint8_t cmd = data[0];

  // Register the handle board when its heartbeat arrives.
  if (cmd == CMD_HEARTBEAT) {
    if (!handleKnown) {
      memcpy(handleMac, mac, 6);

      if (esp_now_add_peer(handleMac, ESP_NOW_ROLE_COMBO,
                           1, NULL, 0) == 0) {
        handleKnown = true;
        Serial.println("Handle peer registered");
      }
    }

    if (handleKnown) {
      uint8_t ack = CMD_ACK;
      esp_now_send(handleMac, &ack, sizeof(ack));
    }
    return;
  }

  if (!handleKnown || memcmp(mac, handleMac, 6) != 0) return;

  switch (cmd) {
    case CMD_UP:
      visorAngle = min(visorAngle + VISOR_STEP, VISOR_MAX);
      visorServo.write(visorAngle);
      Serial.printf("Visor UP: %d\n", visorAngle);
      break;

    case CMD_DOWN:
      visorAngle = max(visorAngle - VISOR_STEP, VISOR_MIN);
      visorServo.write(visorAngle);
      Serial.printf("Visor DOWN: %d\n", visorAngle);
      break;

    case CMD_FULL_OPEN:
      visorAngle = VISOR_MAX;
      visorServo.write(visorAngle);
      Serial.println("Visor FULL OPEN");
      break;

    case CMD_FULL_CLOSE:
      visorAngle = VISOR_MIN;
      visorServo.write(visorAngle);
      Serial.println("Visor FULL CLOSE");
      break;

    case CMD_WIPER:
      wiperEnabled = !wiperEnabled;
      Serial.println(wiperEnabled ? "Wiper ON" : "Wiper OFF");
      break;
  }
}

void updateGasStatus() {
  unsigned long now = millis();
  int sensorState = digitalRead(MQ2_DO_PIN);

  // Startup delay; this is not full sensor calibration.
  if (now - bootTime < WARMUP_MS) {
    gasStatus = SENSOR_WARMING;
    clearStart = 0;
    return;
  }

  if (sensorState == GAS_DETECTED_LEVEL) {
    gasStatus = GAS_DETECTED;
    clearStart = 0;
  } else {
    if (clearStart == 0) clearStart = now;

    if (now - clearStart >= CLEAR_STABLE_MS) {
      gasStatus = GAS_CLEAR;
    } else {
      gasStatus = SENSOR_WARMING;
    }
  }
}

void sendGasStatus() {
  unsigned long now = millis();
  if (now - lastStatusSend < STATUS_INTERVAL_MS) return;

  lastStatusSend = now;

  Serial.print("MQ-2 DO = ");
  Serial.print(digitalRead(MQ2_DO_PIN));
  Serial.print(" | Status = ");

  if (gasStatus == GAS_CLEAR) {
    Serial.println("CLEAR");
  } else if (gasStatus == GAS_DETECTED) {
    Serial.println("GAS DETECTED");
  } else {
    Serial.println("WARMING / NOT CLEARED");
  }

  if (handleKnown) {
    esp_now_send(handleMac, &gasStatus, sizeof(gasStatus));
  }
}

void updateWiper() {
  if (!wiperEnabled) return;

  unsigned long now = millis();
  if (now - lastWiperStep < WIPER_STEP_MS) return;

  lastWiperStep = now;
  wiperAngle += wiperDirection;

  if (wiperAngle >= WIPER_MAX) {
    wiperAngle = WIPER_MAX;
    wiperDirection = -1;
  } else if (wiperAngle <= WIPER_MIN) {
    wiperAngle = WIPER_MIN;
    wiperDirection = 1;
  }

  wiperServo.write(wiperAngle);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(MQ2_DO_PIN, INPUT);

  bootTime = millis();

  visorServo.attach(VISOR_PIN);
  wiperServo.attach(WIPER_PIN);

  visorServo.write(visorAngle);
  wiperServo.write(wiperAngle);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  wifi_promiscuous_enable(1);
  wifi_set_channel(1);
  wifi_promiscuous_enable(0);

  if (esp_now_init() != 0) {
    Serial.println("ERROR: ESP-NOW init failed");
    while (true) delay(1000);
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_register_recv_cb(onDataReceive);

  Serial.print("Helmet MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.println("Helmet ready; MQ-2 warm-up started");
}

void loop() {
  updateGasStatus();
  sendGasStatus();
  updateWiper();
  delay(1);
}