#include <SoftwareSerial.h>

SoftwareSerial LinkSerial(2, 3);   // ESP32 link: RX=2, TX=3
SoftwareSerial SimSerial(12, 4);   // SIM800L: Arduino RX=12, TX=4

// ---------------- PINS ----------------
const int BUZZER_PIN = 7;
const int VIBRATION_PIN = 5;   // PWM
const int ENA = 9;             // motor PWM
const int IN1 = 10;
const int IN2 = 11;

const int TRIG_PIN = A0;
const int ECHO_PIN = A1;
const int OBSTACLE_LED_PIN = A2;   // LED on analog pin

// ---------------- SMS ----------------
const char PHONE_NUMBER[] = "+8801770155621";   // CHANGE THIS
const char SMS_TEXT[] =
  "Alert: rollover detected.\n"
  "Location: lat 23.797744, lon 90.449908\n"
  "Map: https://www.google.com/maps/search/?api=1&query=23.797744,90.449908";

// ---------------- STATE ----------------
String rxLine = "";

int lastStage = -1;
bool smsSentForStage4 = false;

unsigned long lastUltrasonicTime = 0;
const unsigned long ULTRASONIC_INTERVAL = 200;

long lastDistanceCm = -1;
bool obstacleClose = false;

// ---------------- HELPERS ----------------
int parseValue(String data, String key) {
  int start = data.indexOf(key);
  if (start == -1) return 0;

  start += key.length();
  int endPos = data.indexOf(',', start);
  if (endPos == -1) endPos = data.length();

  return data.substring(start, endPos).toInt();
}

void applyMotor(int motorPwm) {
  if (motorPwm > 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, motorPwm);
  } else {
    analogWrite(ENA, 0);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
}

void showSimResponse(unsigned long timeoutMs) {
  unsigned long start = millis();
  while (millis() - start < timeoutMs) {
    while (SimSerial.available()) {
      Serial.write(SimSerial.read());
    }
  }
}

bool sendSMS(const char* number, const char* text) {
  Serial.println("Sending SMS...");

  SimSerial.listen();
  delay(50);

  SimSerial.println("AT");
  showSimResponse(1000);

  SimSerial.println("AT+CMGF=1");
  showSimResponse(1000);

  SimSerial.print("AT+CMGS=\"");
  SimSerial.print(number);
  SimSerial.println("\"");
  delay(1000);

  SimSerial.print(text);
  delay(300);

  SimSerial.write(26);   // Ctrl+Z
  showSimResponse(8000);

  LinkSerial.listen();
  delay(50);

  return true;
}

long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;   // no echo
  }

  long distanceCm = duration / 58;
  return distanceCm;
}

void updateUltrasonic() {
  if (millis() - lastUltrasonicTime >= ULTRASONIC_INTERVAL) {
    lastUltrasonicTime = millis();

    lastDistanceCm = readDistanceCm();

    if (lastDistanceCm > 0) {
      Serial.print("Ultrasonic distance: ");
      Serial.print(lastDistanceCm);
      Serial.println(" cm");

      obstacleClose = (lastDistanceCm < 10);
    } else {
      Serial.println("Ultrasonic: no echo");
      obstacleClose = false;
    }

    digitalWrite(OBSTACLE_LED_PIN, obstacleClose ? HIGH : LOW);

    if (obstacleClose) {
      Serial.println("OBSTACLE < 10 cm");
    }
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(9600);
  LinkSerial.begin(9600);
  SimSerial.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(VIBRATION_PIN, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(OBSTACLE_LED_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  analogWrite(VIBRATION_PIN, 0);
  analogWrite(ENA, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(OBSTACLE_LED_PIN, LOW);

  Serial.println("Arduino final actuator receiver started");

  SimSerial.listen();
  delay(5000);   // allow SIM800L to boot
  SimSerial.println("AT");
  showSimResponse(1000);
  SimSerial.println("AT+CMGF=1");
  showSimResponse(1000);

  LinkSerial.listen();
}

// ---------------- LOOP ----------------
void loop() {
  updateUltrasonic();

  LinkSerial.listen();

  while (LinkSerial.available() > 0) {
    char c = LinkSerial.read();

    if (c == '\n' || c == '\r') {
      if (rxLine.length() > 0) {
        Serial.print("Received: ");
        Serial.println(rxLine);

        int stage = parseValue(rxLine, "ST=");
        int motorCmd = parseValue(rxLine, "MOTOR=");
        int buzzerCmd = parseValue(rxLine, "BUZ=");
        int vibrationCmd = parseValue(rxLine, "VIB=");

        Serial.print("Stage=");
        Serial.print(stage);
        Serial.print(" MOTOR=");
        Serial.print(motorCmd);
        Serial.print(" BUZ=");
        Serial.print(buzzerCmd);
        Serial.print(" VIB=");
        Serial.println(vibrationCmd);

        applyMotor(motorCmd);
        digitalWrite(BUZZER_PIN, buzzerCmd ? HIGH : LOW);
        analogWrite(VIBRATION_PIN, vibrationCmd);

        if (stage == 4 && lastStage != 4 && !smsSentForStage4) {
          sendSMS(PHONE_NUMBER, SMS_TEXT);
          smsSentForStage4 = true;
        }

        if (stage != 4) {
          smsSentForStage4 = false;
        }

        lastStage = stage;
        rxLine = "";
      }
    } else {
      rxLine += c;
    }
  }
}