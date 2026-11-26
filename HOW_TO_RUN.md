# 📖 How to Run the Code — Complete Practical Guide

This guide provides end-to-end instructions for assembling, flashing, testing, and operating the **Comprehensive & Safe Smart Car Safety System** using the **Arduino IDE** and the **Python AI Vision Dashboard**.

---

## 📋 Table of Contents
1. [Required Hardware & Tools](#1-required-hardware--tools)
2. [Software Environment Setup](#2-software-environment-setup)
3. [Flashing Guide — Unit by Unit](#3-flashing-guide--unit-by-unit)
   - [Unit 1: ESP32 (Driver Monitoring & IMU Safety Unit)](#unit-1-esp32-driver-monitoring--imu-safety-unit)
   - [Unit 2: Arduino Uno (Actuators, Collision Avoidance & GSM)](#unit-2-arduino-uno-actuators-collision-avoidance--gsm)
   - [Unit 3: ESP32-CAM (Vision Streaming & Object Detection)](#unit-3-esp32-cam-vision-streaming--object-detection)
4. [Running the Python AI Object Detection Dashboard](#4-running-the-python-ai-object-detection-dashboard)
5. [Step-by-Step Scenario Verification & Testing](#5-step-by-step-scenario-verification--testing)
6. [Sensor Calibration & Threshold Adjustments](#6-sensor-calibration--threshold-adjustments)
7. [Comprehensive Troubleshooting Guide](#7-comprehensive-troubleshooting-guide)

---

## 1. Required Hardware & Tools

* **Microcontrollers**:
  * 1x ESP32 Dev Module (30-pin or 38-pin)
  * 1x Arduino Uno R3 (with USB-B cable)
  * 1x AI-Thinker ESP32-CAM Module with OV2640 camera
* **Programmer & Power**:
  * 1x FTDI USB-to-TTL Serial Adapter (with 3.3V/5V selector jumper)
  * 1x 5V / 2A stabilized power source (USB car adapter, power bank, or 5V DC buck converter)
  * 1x 3.7V–4.2V power source for SIM800L (e.g. 18650 Li-ion battery or dedicated step-down converter)
* **Sensors & Actuators**:
  * 1x IR Eye Blink / Eyelid Closure Sensor
  * 1x Force Sensitive Resistor (FSR) with $10\text{ k}\Omega$ pull-down resistor
  * 1x MPU6050 6-Axis Accelerometer & Gyroscope module
  * 1x HC-SR04 Ultrasonic Distance Sensor
  * 1x L298N Dual H-Bridge DC Motor Driver & DC Gear Motor
  * 1x SIM800L GSM Module (with registered 2G micro-SIM card)
  * 1x 5V Active Piezo Buzzer
  * 1x Vibration Motor (Coin / ERM type with driving transistor)
  * 4x LEDs (Stage 1, Stage 2, Stage 3, Obstacle) with $220\Omega$ resistors
  * Breadboard, jumper wires, common ground wiring

---

## 2. Software Environment Setup

### A. Arduino IDE Setup
1. Download and install **Arduino IDE** (v1.8.19 or v2.x).
2. Install the **ESP32 Board Core**:
   * In Arduino IDE, navigate to **File -> Preferences**.
   * In *Additional Boards Manager URLs*, add:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   * Open **Tools -> Board -> Boards Manager...**, search for `esp32` by **Espressif Systems**, and click **Install**.
3. Install Required Libraries via **Tools -> Manage Libraries...**:
   * 🔍 **`MPU6050`** (by Electronic Cats or Jeff Rowberg) — used in `esp/esp.ino`.
   * 🔍 **`WebSockets`** (by Markus Sattler / Links2004) — used in `ESP32CamObjectDetection/`.

### B. Python Environment Setup (Host PC)
Ensure Python 3.8 to 3.11 is installed. Open PowerShell or Terminal:
```powershell
pip install opencv-python PyQt5 numpy websocket-client tflite-runtime
```
*(If `tflite-runtime` is unavailable on your system architecture, run: `pip install tensorflow`).*

---

## 3. Flashing Guide — Unit by Unit

### Unit 1: ESP32 (Driver Monitoring & IMU Safety Unit)
* **Sketch Path**: [esp/esp.ino](file:///c:/Users/raada/Downloads/Comprehensive%20&%20Safe%20Smart%20Car%20Safety%20System/esp/esp.ino)
* **Board Settings**:
  * **Board**: `ESP32 Dev Module`
  * **Upload Speed**: `921600` (or `115200` if upload fails)
  * **Flash Frequency**: `80MHz`
  * **Port**: Select the COM port corresponding to your ESP32.
* **Upload Steps**:
  1. Plug ESP32 into PC via Micro-USB.
  2. Open `esp/esp.ino`.
  3. Click **Upload**. (If `Connecting........_____` appears, press and hold the **BOOT** button on the ESP32 until flashing starts).
  4. Open **Serial Monitor** at **115200 baud**.
  5. Verification output:
     ```
     ESP32 stage sender started
     Stage=0 Eye=0 FSR=0 Roll=0
     ```

---

### Unit 2: Arduino Uno (Actuators, Collision Avoidance & GSM)
* **Sketch Path**: [uno/uno.ino](file:///c:/Users/raada/Downloads/Comprehensive%20&%20Safe%20Smart%20Car%20Safety%20System/uno/uno.ino)
* **Pre-Upload Configuration**:
  * Open `uno.ino` and locate line 18:
    ```cpp
    const char PHONE_NUMBER[] = "+8801770155621";   // Set to your mobile phone number
    ```
  * Replace this with your destination mobile number including international country code.
* **Board Settings**:
  * **Board**: `Arduino Uno`
  * **Port**: Select the COM port of your Arduino Uno.
* **Upload Steps**:
  1. Connect Arduino Uno to PC via USB-B cable.
  2. Click **Upload**.
  3. Open **Serial Monitor** at **9600 baud**.
  4. Verification output:
     ```
     Arduino final actuator receiver started
     AT+CMGF=1
     Ultrasonic distance: xx cm
     ```

> [!IMPORTANT]
> **Inter-Board Wiring**:
> * ESP32 `TX2 (GPIO 17)` connects to Arduino Uno `Pin 2 (RX)`.
> * ESP32 `RX2 (GPIO 16)` connects to Arduino Uno `Pin 3 (TX)`.
> * Connect a **Common Ground (GND)** wire between ESP32 and Arduino Uno.

---

### Unit 3: ESP32-CAM (Vision Streaming & Object Detection)
* **Sketch Path**: [ESP32CamObjectDetection/ESP32CamObjectDetection.ino](file:///c:/Users/raada/Downloads/Comprehensive%20&%20Safe%20Smart%20Car%20Safety%20System/ESP32CamObjectDetection/ESP32CamObjectDetection.ino)
* **Pre-Upload Configuration**:
  * Open `ESP32CamObjectDetection.ino` and edit lines 24–25:
    ```cpp
    const char* WIFI_SSID     = "YOUR_WIFI_SSID";
    const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
    ```
  * Note: The PC running the Python dashboard must be connected to this same Wi-Fi router or hotspot. If no router is available, the ESP32-CAM will automatically start a fallback SoftAP (`ESP32CAM_SMART_CAR`, password `12345678`).
* **Wiring with FTDI USB-to-TTL Adapter**:
  | FTDI Adapter | ESP32-CAM Pin | Note |
  | :--- | :--- | :--- |
  | **VCC (5V)** | **5V** | Must be 5V (3.3V causes camera brownout crash) |
  | **GND** | **GND** | Common ground |
  | **TX** | **U0R (GPIO 3)** | Serial RX |
  | **RX** | **U0T (GPIO 1)** | Serial TX |
  | **GND** | **GPIO 0** | **Connect to GND during flashing! Disconnect to run.** |

* **Board Settings in Arduino IDE**:
  * **Board**: `AI Thinker ESP32-CAM`
  * **CPU Frequency**: `240MHz (WiFi/BT)`
  * **Flash Frequency**: `80MHz`
  * **Flash Mode**: `QIO`
  * **Partition Scheme**: `Huge APP (3MB No OTA/1MB SPIFFS)`
  * **Port**: Select the FTDI adapter's COM port.
* **Upload Steps**:
  1. With `GPIO 0` connected to `GND`, press the **RST** button on the back of the ESP32-CAM once.
  2. Click **Upload** in Arduino IDE.
  3. Wait until `Leaving... Hard resetting via RTS pin...` is printed.
  4. **Remove the wire connecting `GPIO 0` to `GND`!**
  5. Press the **RST** button once to reboot the ESP32-CAM in operational mode.
  6. Open **Serial Monitor** at **115200 baud** to see:
     ```
     [CAM] Camera initialized successfully.
     [WIFI] Connected successfully!
     [WIFI] IP Address: 192.168.1.xxx
     [UDP] Listening on Port 6868
     [WS] Server started on Port 86
     ```

---

## 4. Running the Python AI Object Detection Dashboard

1. Open PowerShell or Command Prompt.
2. Navigate to the `remote/` folder:
   ```powershell
   cd "c:\Users\raada\Downloads\Comprehensive & Safe Smart Car Safety System\ESP32CamObjectDetection\remote"
   ```
3. *(Optional check)*: In `imageThread.py`, verify `udpServerAddr`:
   ```python
   udpServerAddr = ('255.255.255.255', 6868)
   ```
   * On most home routers, `255.255.255.255` broadcasts across the entire subnet to discover the ESP32-CAM automatically.
   * If your router blocks subnet broadcasting, enter the exact IP printed in the ESP32-CAM Serial Monitor (e.g., `('192.168.1.150', 6868)`).
4. Run the application:
   ```powershell
   python main.py
   ```
5. **Operation**:
   * Click **STREAM** (or press keyboard key `Q`) to connect to the video feed.
   * Real-time bounding boxes will appear around detected pedestrians, cars, chairs, etc., along with FPS telemetry.
   * Press directional keys:
     * `W` : Forward
     * `S` : Backward
     * `A` : Steer Left
     * `D` : Steer Right

---

## 5. Step-by-Step Scenario Verification & Testing

Verify that all safety scenarios described in the Project Proposal operate as expected:

| Test Scenario | Action to Perform | Expected System Response |
| :--- | :--- | :--- |
| **Normal Driving (Stage 0)** | Keep eyes open, place fingers on FSR, keep MPU6050 level. | Stage LEDs are OFF. Motor runs at 85% PWM (`MOTOR=85`). Buzzer and vibration remain OFF. |
| **Stage 1 (Early Warning)** | Close IR eye blink sensor for **> 2 seconds** while removing fingers from FSR. | **LED Stage 1 (GPIO 18) blinks**. Motor maintained at 85%. Serial logs `Stage=1`. |
| **Stage 2 (Confirmed Risk)** | Continue holding eyes closed for **> 4 seconds**. | **LED Stage 2 (GPIO 19) blinks**. Car slows down to **60% PWM**. Vibration motor activates (**PWM 128**). |
| **Stage 3 (Emergency Stop)** | Continue holding eyes closed for **> 6 seconds**. | **LED Stage 3 (GPIO 23) blinks**. Motor speed drops to **0% PWM** (safe stop). Piezo buzzer sounds continuous alarm. |
| **Stage 4 (Rollover / Crash)** | Tilt MPU6050 upside down or past horizontal tilt ($az < 13000$). | **All 3 Stage LEDs blink**. Motor instantly cuts to 0%. Buzzer alarms. **SIM800L sends emergency SMS with Google Maps location**. |
| **Obstacle Collision Avoidance** | Place an object within **50 cm** and **< 10 cm** of HC-SR04. | At $<10\text{ cm}$, the **Obstacle LED (Pin A2)** turns ON and Arduino prints `OBSTACLE < 10 cm`. |
| **Vision Object Detection** | Point ESP32-CAM at a person, toy car, or obstacle. | Python dashboard displays bounding box labeled `person`, `car`, or obstacle with confidence score. |

---

## 6. Sensor Calibration & Threshold Adjustments

If your physical hardware readings differ due to ambient lighting or component variances:

* **Eye Blink Sensor Sensitivity**:
  * Adjust the onboard potentiometer on the IR sensor module until the indicator LED triggers strictly when eyes close.
  * In `esp.ino`: `eyeActive = (eyeRaw == LOW);`
* **Steering Wheel FSR Threshold**:
  * In `esp.ino` (line 24):
    ```cpp
    const int FSR_THRESHOLD = 500; // Increase if light touch falsely triggers, decrease if grip is not registered
    ```
* **Rollover Tilt Threshold**:
  * In `esp.ino` (line 25):
    ```cpp
    const int AZ_ROLLOVER_THRESHOLD = 13000; // Normal level car Z-axis is ~16384 (1g). <13000 indicates >37° tilt.
    ```
* **Ultrasonic Distance Threshold**:
  * In `uno.ino` (line 127):
    ```cpp
    obstacleClose = (lastDistanceCm < 10); // Change to 20 or 50 cm depending on demonstration space
    ```

---

## 7. Comprehensive Troubleshooting Guide

1. **ESP32-CAM displays `Brownout detector was triggered`:**
   * **Cause**: Camera initialization draws heavy peak current ($>350\text{ mA}$).
   * **Fix**: Power ESP32-CAM from an external 5V / 2A supply rather than a low-current USB port. Solder a $100\mu\text{F}$ capacitor across 5V and GND on the ESP32-CAM header.
2. **ESP32 Inter-Link packets not reaching Arduino Uno:**
   * Verify baud rate is set to `9600` on both `LinkSerial` instances.
   * Verify ESP32 `GPIO 17 (TX)` connects to Arduino `Pin 2 (RX)`, and ESP32 `GPIO 16 (RX)` connects to Arduino `Pin 3 (TX)`.
   * **Crucial**: Ensure ESP32 and Arduino Uno share a common Ground connection.
3. **SIM800L does not send SMS:**
   * Observe the NET LED on SIM800L:
     * Fast blink ($1\text{ per second}$): Searching for cellular network.
     * Slow blink ($1\text{ every 3 seconds}$): Successfully registered on cellular network.
   * Provide separate 3.7V–4.2V 2A power (SIM800L will reset during network burst if powered by Arduino 5V).
   * Ensure the SIM card has cellular credit and PIN lock is disabled.
4. **Python Dashboard displays `REQUEST TIMED OUT`:**
   * Confirm PC and ESP32-CAM are on the exact same Wi-Fi SSID and subnet.
   * If using Windows Defender / third-party firewall, allow UDP port `6868` and `12345`.
   * In `imageThread.py`, set `udpServerAddr = ('<ESP32_IP_ADDRESS>', 6868)`.

---

## 📬 Contact & Support

Feel free to mail me if you have any queries or need assistance:
* **Email**: [raadalahnaf@gmail.com](mailto:raadalahnaf@gmail.com)

