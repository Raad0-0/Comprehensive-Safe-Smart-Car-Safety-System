#include <Wire.h>
#include <MPU6050.h>
#include <HardwareSerial.h>

MPU6050 mpu;
HardwareSerial LinkSerial(2);

// ---------------- PINS ----------------
const int EYE_PIN = 34;
const int FSR_PIN = 35;
const int SDA_PIN = 21;
const int SCL_PIN = 22;

// LEDs handled by ESP32
const int LED_STAGE1 = 18;
const int LED_STAGE2 = 19;
const int LED_STAGE3 = 23;

// UART to Arduino
const int UART_RX_PIN = 16;   // ESP32 RX <- Arduino TX
const int UART_TX_PIN = 17;   // ESP32 TX -> Arduino RX

// ---------------- SETTINGS ----------------
const int FSR_THRESHOLD = 500;
const int AZ_ROLLOVER_THRESHOLD = 13000;

const unsigned long SENSOR_INTERVAL = 100;
const unsigned long LED_BLINK_INTERVAL = 300;
const unsigned long UART_RESEND_INTERVAL = 500;

const unsigned long STAGE1_MS = 2000;
const unsigned long STAGE2_MS = 4000;
const unsigned long STAGE3_MS = 6000;
const unsigned long STAGE4_MS = 1000;

// ---------------- STATE ----------------
unsigned long lastSensorTime = 0;
unsigned long lastLedBlinkTime = 0;
unsigned long lastPacketTime = 0;

unsigned long drowsyStartTime = 0;
unsigned long rolloverStartTime = 0;

bool ledBlinkState = false;
bool eyeActive = false;
bool fsrActive = false;
bool drowsyInputActive = false;
bool rolloverAlarm = false;

int stage = 0;
int previousStage = -1;

void readSensorsAndUpdateStage() {
  int eyeRaw = digitalRead(EYE_PIN);
  int fsrRaw = analogRead(FSR_PIN);

  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);

  unsigned long now = millis();

  eyeActive = (eyeRaw == LOW);
  fsrActive = (fsrRaw > FSR_THRESHOLD);

  drowsyInputActive = eyeActive && !fsrActive;

  if (drowsyInputActive) {
    if (drowsyStartTime == 0) drowsyStartTime = now;
  } else {
    drowsyStartTime = 0;
  }

  if (az < AZ_ROLLOVER_THRESHOLD) {
    if (rolloverStartTime == 0) rolloverStartTime = now;
    rolloverAlarm = ((now - rolloverStartTime) >= STAGE4_MS);
  } else {
    rolloverStartTime = 0;
    rolloverAlarm = false;
  }

  if (rolloverAlarm) {
    stage = 4;
  } else if (drowsyStartTime > 0) {
    unsigned long drowsyDuration = now - drowsyStartTime;

    if (drowsyDuration >= STAGE3_MS) {
      stage = 3;
    } else if (drowsyDuration >= STAGE2_MS) {
      stage = 2;
    } else if (drowsyDuration >= STAGE1_MS) {
      stage = 1;
    } else {
      stage = 0;
    }
  } else {
    stage = 0;
  }

  Serial.print("Stage=");
  Serial.print(stage);
  Serial.print(" Eye=");
  Serial.print(eyeActive ? 1 : 0);
  Serial.print(" FSR=");
  Serial.print(fsrActive ? 1 : 0);
  Serial.print(" Roll=");
  Serial.println(rolloverAlarm ? 1 : 0);
}

void updateLeds() {
  unsigned long now = millis();

  if (now - lastLedBlinkTime >= LED_BLINK_INTERVAL) {
    lastLedBlinkTime = now;
    ledBlinkState = !ledBlinkState;
  }

  // default off
  digitalWrite(LED_STAGE1, LOW);
  digitalWrite(LED_STAGE2, LOW);
  digitalWrite(LED_STAGE3, LOW);

  switch (stage) {
    case 0:
      break;

    case 1:
      digitalWrite(LED_STAGE1, ledBlinkState);
      break;

    case 2:
      digitalWrite(LED_STAGE2, ledBlinkState);
      break;

    case 3:
      digitalWrite(LED_STAGE3, ledBlinkState);
      break;

    case 4:
      digitalWrite(LED_STAGE1, ledBlinkState);
      digitalWrite(LED_STAGE2, ledBlinkState);
      digitalWrite(LED_STAGE3, ledBlinkState);
      break;
  }
}

void sendPacketIfNeeded() {
  unsigned long now = millis();

  int motorCmd = 0;
  int buzzerCmd = 0;
  int vibrationCmd = 0;

  switch (stage) {
    case 0:
      motorCmd = 85;
      buzzerCmd = 0;
      vibrationCmd = 0;
      break;

    case 1:
      motorCmd = 85;
      buzzerCmd = 0;
      vibrationCmd = 0;
      break;

    case 2:
      motorCmd = 60;
      buzzerCmd = 0;
      vibrationCmd = 128;
      break;

    case 3:
      motorCmd = 0;
      buzzerCmd = 1;
      vibrationCmd = 128;
      break;

    case 4:
      motorCmd = 0;
      buzzerCmd = 1;
      vibrationCmd = 0;
      break;
  }

  if (stage != previousStage || (now - lastPacketTime >= UART_RESEND_INTERVAL)) {
    LinkSerial.print("ST=");
    LinkSerial.print(stage);
    LinkSerial.print(",MOTOR=");
    LinkSerial.print(motorCmd);
    LinkSerial.print(",BUZ=");
    LinkSerial.print(buzzerCmd);
    LinkSerial.print(",VIB=");
    LinkSerial.println(vibrationCmd);

    Serial.print("Sent: ST=");
    Serial.print(stage);
    Serial.print(",MOTOR=");
    Serial.print(motorCmd);
    Serial.print(",BUZ=");
    Serial.print(buzzerCmd);
    Serial.print(",VIB=");
    Serial.println(vibrationCmd);

    previousStage = stage;
    lastPacketTime = now;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(EYE_PIN, INPUT);
  pinMode(FSR_PIN, INPUT);

  pinMode(LED_STAGE1, OUTPUT);
  pinMode(LED_STAGE2, OUTPUT);
  pinMode(LED_STAGE3, OUTPUT);

  digitalWrite(LED_STAGE1, LOW);
  digitalWrite(LED_STAGE2, LOW);
  digitalWrite(LED_STAGE3, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  analogReadResolution(12);

  mpu.initialize();

  LinkSerial.begin(9600, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

  Serial.println("ESP32 stage sender started");
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorTime >= SENSOR_INTERVAL) {
    lastSensorTime = now;
    readSensorsAndUpdateStage();
    sendPacketIfNeeded();
  }

  updateLeds();
}