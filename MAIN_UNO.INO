#include <Servo.h>

const int LDR_PIN = A0;
const int SERVO_PIN = A1;
const int VIB_PIN = 6;
const int IR_ENTRY = 3;
const int IR_EXIT = 7;
const int BUZZER_PIN = 11;
const int LAMP = 13;

Servo bridgeGate;

// --- Vibration Debounce ---
int vibConsecutiveHigh = 0;
const int VIB_DEBOUNCE_COUNT = 3;

// --- Buzzer (3-second alarm, non-blocking) ---
bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
unsigned long buzzerToggle = 0;
bool buzzerOn = false;
const unsigned long BUZZER_DURATION = 3000;
const unsigned long BUZZER_HALF_CYCLE = 300;

void setup() {
  pinMode(LAMP, OUTPUT);
  pinMode(VIB_PIN, INPUT);
  pinMode(IR_ENTRY, INPUT);
  pinMode(IR_EXIT, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  bridgeGate.attach(SERVO_PIN);
  bridgeGate.write(90);

  Serial.begin(9600);
  Serial.println("System Ready - Servo Inverted");
}

void loop() {
  unsigned long now = millis();

  int lightLevel = analogRead(LDR_PIN);
  if (lightLevel > 500) {
    digitalWrite(LAMP, HIGH);
  } else {
    digitalWrite(LAMP, LOW);
  }

  if (digitalRead(IR_ENTRY) == LOW && digitalRead(IR_EXIT) == LOW) {
    bridgeGate.write(0);
    Serial.println("Status: Bridge Crowded - Gate Closed");
  } else {
    bridgeGate.write(90);
  }

  if (digitalRead(VIB_PIN) == HIGH) {
    vibConsecutiveHigh++;
    if (vibConsecutiveHigh >= VIB_DEBOUNCE_COUNT && !buzzerActive) {
      Serial.println("Warning: Vibration Alert!");
      vibConsecutiveHigh = 0;
      buzzerActive = true;
      buzzerStartTime = now;
      buzzerToggle = now;
      buzzerOn = true;
      digitalWrite(BUZZER_PIN, HIGH);
    }
  } else {
    vibConsecutiveHigh = 0;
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

  delay(10);
}