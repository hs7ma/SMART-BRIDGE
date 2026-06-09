#include <WiFi.h>
#include <ESP32Servo.h>
#include <HTTPClient.h>

// --- WiFi ---
const char* WIFI_SSID = "MSR3";
const char* WIFI_PASS = "60006000";
const char* SERVER_URL = "https://smart-bridge-production.up.railway.app";

// --- Pin Definitions (ESP32) ---
const int LDR_PIN    = 34;
const int SERVO_PIN  = 13;
const int VIB_PIN    = 27;
const int IR_ENTRY   = 14;
const int IR_EXIT    = 26;
const int BUZZER_PIN = 25;
const int LAMP_PIN   = 33;

Servo bridgeGate;

// --- State ---
bool remoteOverride = false;
int  remoteGateAngle = 90;
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 2000;

// --- Vibration (interrupt-based) ---
volatile bool vibrationDetected = false;

void IRAM_ATTR handleVibration() {
  vibrationDetected = true;
}

// --- Buzzer (3-second alarm, non-blocking) ---
bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
unsigned long buzzerToggle = 0;
bool buzzerOn = false;
const unsigned long BUZZER_DURATION = 3000;
const unsigned long BUZZER_HALF_CYCLE = 300;
bool vibLatch = false;

void setup() {
  pinMode(LAMP_PIN, OUTPUT);
  pinMode(VIB_PIN, INPUT_PULLUP);
  pinMode(IR_ENTRY, INPUT);
  pinMode(IR_EXIT, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(VIB_PIN), handleVibration, CHANGE);

  bridgeGate.attach(SERVO_PIN);
  bridgeGate.write(90);

  Serial.begin(115200);
  Serial.println("ESP32 Smart Bridge Starting...");

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
}

void loop() {
  unsigned long now = millis();

  int lightLevel = analogRead(LDR_PIN);

  if (lightLevel > 500) {
    digitalWrite(LAMP_PIN, HIGH);
  } else {
    digitalWrite(LAMP_PIN, LOW);
  }

  if (vibrationDetected) {
    vibrationDetected = false;
    vibLatch = true;
    Serial.println("Warning: Vibration Alert!");
    buzzerActive = true;
    buzzerStartTime = now;
    buzzerToggle = now;
    buzzerOn = true;
    digitalWrite(BUZZER_PIN, HIGH);
  }

  if (buzzerActive) {
    if (now - buzzerStartTime >= BUZZER_DURATION) {
      buzzerActive = false;
      buzzerOn = false;
      digitalWrite(BUZZER_PIN, LOW);
    } else {
      if (now - buzzerToggle >= BUZZER_HALF_CYCLE) {
        buzzerToggle = now;
        buzzerOn = !buzzerOn;
        digitalWrite(BUZZER_PIN, buzzerOn ? HIGH : LOW);
      }
    }
  }

  bool irEntry = digitalRead(IR_ENTRY) == LOW;
  bool irExit  = digitalRead(IR_EXIT) == LOW;
  bool crowded = irEntry && irExit;

  String bridgeStatus = "open";
  if (remoteOverride) {
    bridgeGate.write(remoteGateAngle);
    bridgeStatus = (remoteGateAngle == 0) ? "closed" : "open";
  } else {
    if (crowded) {
      bridgeGate.write(0);
      bridgeStatus = "closed";
    } else {
      bridgeGate.write(90);
    }
  }

  if (now - lastSend >= SEND_INTERVAL) {
    lastSend = now;
    sendData(lightLevel, bridgeStatus, crowded, vibLatch, irEntry, irExit);
    vibLatch = false;
    checkCommands();
  }

  delay(10);
}

void sendData(int light, String bridgeStatus, bool crowded, bool vibration, bool irEntry, bool irExit) {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(String(SERVER_URL) + "/api/data");
  http.addHeader("Content-Type", "application/json");

  String json = "{";
  json += "\"light\":" + String(light) + ",";
  json += "\"bridgeStatus\":\"" + bridgeStatus + "\",";
  json += "\"crowded\":" + String(crowded ? "true" : "false") + ",";
  json += "\"vibration\":" + String(vibration ? "true" : "false") + ",";
  json += "\"irEntry\":" + String(irEntry ? "true" : "false") + ",";
  json += "\"irExit\":" + String(irExit ? "true" : "false");
  json += "}";

  int code = http.POST(json);
  if (code > 0) {
    Serial.println("Data sent: " + String(code));
  }
  http.end();
}

void checkCommands() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(String(SERVER_URL) + "/api/command");

  int code = http.GET();
  if (code == 200) {
    String response = http.getString();
    Serial.println("Command: " + response);

    if (response.indexOf("\"override\":true") >= 0) {
      remoteOverride = true;
      int angleIdx = response.indexOf("\"angle\":");
      if (angleIdx >= 0) {
        String angleStr = response.substring(angleIdx + 8);
        remoteGateAngle = angleStr.toInt();
      }
    } else if (response.indexOf("\"override\":false") >= 0) {
      remoteOverride = false;
    }
  }
  http.end();
}