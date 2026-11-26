/**
 * ============================================================================
 * ESP32-CAM Object Detection & Remote Streaming Firmware
 * Part of: Comprehensive & Safe Smart Car Safety System
 * ============================================================================
 * Hardware: AI-Thinker ESP32-CAM
 *
 * Functions:
 *  1. Connects to Wi-Fi network (or starts Access Point if connection fails).
 *  2. Initializes OV2640 camera using camera_wrap (camera_wrap.cpp / camera_pins.h).
 *  3. Starts UDP listener on Port 6868:
 *     - Responds to 'whoami' discovery broadcast from remote/main.py.
 *     - Handles movement/streaming control commands (stream, stop, fwon, bwon, leon, rion).
 *  4. Starts WebSocket server on Port 86:
 *     - Streams real-time JPEG binary frames to Python Client (remote/main.py).
 * ============================================================================
 */

#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebSocketsServer.h>
#include "camera_wrap.h"

// ---------------- WI-FI CREDENTIALS ----------------
// Replace with your Wi-Fi router / mobile hotspot SSID & Password
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Fallback SoftAP if Wi-Fi router is not connected within 15 seconds
const char* AP_SSID       = "ESP32CAM_SMART_CAR";
const char* AP_PASSWORD   = "12345678";

// ---------------- PORTS & PINS ----------------
const unsigned int UDP_PORT = 6868;
const unsigned int WS_PORT  = 86;

const int FLASH_LED_PIN = 4;   // On-board flash LED (active HIGH)

// ---------------- SERVERS & STATE ----------------
WiFiUDP udpServer;
WebSocketsServer webSocket = WebSocketsServer(WS_PORT);

int8_t activeWsClient = -1;
bool isStreaming = true;

// Pre-allocate buffer for JPEG image (64KB is sufficient for VGA/SVGA JPEG)
const size_t JPG_BUFFER_SIZE = 64 * 1024;
uint8_t* jpg_buf = nullptr;

unsigned long lastFrameTime = 0;
const unsigned long FRAME_INTERVAL_MS = 65; // ~15 FPS max rate for stable streaming

// ---------------- WEBSOCKET CALLBACK ----------------
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u Disconnected\n", num);
      if (activeWsClient == num) {
        activeWsClient = -1;
      }
      break;

    case WStype_CONNECTED: {
        IPAddress ip = webSocket.remoteIP(num);
        Serial.printf("[WS] Client #%u Connected from %s\n", num, ip.toString().c_str());
        activeWsClient = num;
        isStreaming = true;
      }
      break;

    case WStype_TEXT:
      Serial.printf("[WS] Client #%u Text: %s\n", num, payload);
      break;

    case WStype_BIN:
      // Binary data received from client if any
      break;

    default:
      break;
  }
}

// ---------------- UDP PACKET HANDLER ----------------
void handleUdp() {
  int packetSize = udpServer.parsePacket();
  if (packetSize <= 0) return;

  char packetBuffer[256];
  int len = udpServer.read(packetBuffer, sizeof(packetBuffer) - 1);
  if (len > 0) {
    packetBuffer[len] = '\0';
  }

  String cmd = String(packetBuffer);
  cmd.trim();

  IPAddress remoteIp = udpServer.remoteIP();
  uint16_t remotePort = udpServer.remotePort();

  Serial.printf("[UDP] From %s:%u -> %s\n", remoteIp.toString().c_str(), remotePort, cmd.c_str());

  // Discovery response to Python client
  if (cmd.equalsIgnoreCase("whoami")) {
    udpServer.beginPacket(remoteIp, remotePort);
    udpServer.print("ESP32-CAM");
    udpServer.endPacket();
    Serial.printf("[UDP] Discovery acknowledged to %s\n", remoteIp.toString().c_str());
  } else if (cmd.equalsIgnoreCase("stream")) {
    isStreaming = true;
    Serial.println("[STREAM] Streaming RESUMED");
  } else if (cmd.equalsIgnoreCase("stop")) {
    isStreaming = false;
    Serial.println("[STREAM] Streaming PAUSED/STOPPED");
  } else if (cmd.equalsIgnoreCase("leon")) {
    Serial.println("[CAR] Steer LEFT: ON");
  } else if (cmd.equalsIgnoreCase("leoff")) {
    Serial.println("[CAR] Steer LEFT: OFF");
  } else if (cmd.equalsIgnoreCase("rion")) {
    Serial.println("[CAR] Steer RIGHT: ON");
  } else if (cmd.equalsIgnoreCase("rioff")) {
    Serial.println("[CAR] Steer RIGHT: OFF");
  } else if (cmd.equalsIgnoreCase("fwon")) {
    Serial.println("[CAR] Move FORWARD: ON");
  } else if (cmd.equalsIgnoreCase("fwoff")) {
    Serial.println("[CAR] Move FORWARD: OFF");
  } else if (cmd.equalsIgnoreCase("bwon")) {
    Serial.println("[CAR] Move BACKWARD: ON");
  } else if (cmd.equalsIgnoreCase("bwoff")) {
    Serial.println("[CAR] Move BACKWARD: OFF");
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- ESP32-CAM Object Detection Firmware Starting ---");

  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  // Allocate JPEG frame buffer in PSRAM if available, or internal SRAM
  if (psramFound()) {
    jpg_buf = (uint8_t*)ps_malloc(JPG_BUFFER_SIZE);
    Serial.println("[MEM] Frame buffer allocated in PSRAM");
  } else {
    jpg_buf = (uint8_t*)malloc(JPG_BUFFER_SIZE);
    Serial.println("[MEM] Frame buffer allocated in Internal RAM");
  }

  if (jpg_buf == nullptr) {
    Serial.println("[ERROR] Failed to allocate JPEG buffer! Halting.");
    while (true) delay(1000);
  }

  // 1. Initialize Camera
  Serial.println("[CAM] Initializing OV2640 camera...");
  if (initCamera() != 0) {
    Serial.println("[ERROR] Camera initialization failed!");
    // Flash LED warning
    for (int i = 0; i < 5; i++) {
      digitalWrite(FLASH_LED_PIN, HIGH);
      delay(100);
      digitalWrite(FLASH_LED_PIN, LOW);
      delay(100);
    }
  } else {
    Serial.println("[CAM] Camera initialized successfully.");
  }

  // 2. Connect Wi-Fi (Router mode with AP Fallback)
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("[WIFI] Connecting to SSID: %s", WIFI_SSID);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 12000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WIFI] Connected successfully!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[WIFI] Station connection timed out. Starting SoftAP fallback...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.printf("[WIFI AP] SSID: %s | Pass: %s\n", AP_SSID, AP_PASSWORD);
    Serial.print("[WIFI AP] IP Address: ");
    Serial.println(WiFi.softAPIP());
  }

  // 3. Start UDP Server for Discovery and Commands
  udpServer.begin(UDP_PORT);
  Serial.printf("[UDP] Listening on Port %u\n", UDP_PORT);

  // 4. Start WebSocket Server for Video Streaming
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.printf("[WS] Server started on Port %u (ws://<ip>:%u/websocket)\n", WS_PORT, WS_PORT);

  Serial.println("--- Setup Complete. Ready for Remote Connection ---");
}

// ---------------- MAIN LOOP ----------------
void loop() {
  // Service WebSocket
  webSocket.loop();

  // Service UDP commands
  handleUdp();

  // Capture & Stream Camera Frame
  unsigned long now = millis();
  if (isStreaming && activeWsClient >= 0 && (now - lastFrameTime >= FRAME_INTERVAL_MS)) {
    lastFrameTime = now;

    size_t jpg_len = 0;
    esp_err_t res = grabImage(jpg_len, jpg_buf);

    if (res == ESP_OK && jpg_len > 0) {
      // Send binary JPEG payload to connected client
      webSocket.sendBIN(activeWsClient, jpg_buf, jpg_len);
    } else {
      // Small pause if frame capture failed
      delay(10);
    }
  }

  yield();
}
