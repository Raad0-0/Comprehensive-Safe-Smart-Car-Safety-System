# 🚗 Comprehensive & Safe Smart Car Safety System

An advanced, multi-tiered automotive safety, driver monitoring, and collision-mitigation platform designed to combat road accidents caused by driver fatigue, distraction, delayed emergency response, and sudden obstacle impacts.

> **Based on the Project Proposal & Technical Report:** *Comprehensive & Safe Smart Car Safety System*  
> Integrates **Edge Multi-Sensor Driver Monitoring**, **Automated Multi-Stage Speed Deceleration**, **Rollover/Crash Detection**, **Cellular Emergency GSM Telemetry**, and **AI Vision-Based Object Recognition**.

---

## 📌 1. Project Abstract & Objectives

Road accidents caused by driver drowsiness, inattentiveness, collisions, and delayed emergency response are major global concerns, particularly during long-distance haulage and night driving. Traditional anti-sleep alert gadgets rely on a single isolated sensor, which frequently leads to false triggers or fails to physically protect the vehicle once the driver becomes unresponsive.

This system provides a holistic, multi-modal vehicle protection architecture:
1. **Multi-Modal Driver Vigilance Monitoring**: Combines **IR Eyelid Closure Detection** with **Steering Wheel Grip Inactivity (FSR)** to eliminate false alarms and accurately identify microsleep.
2. **Crash & Rollover Telemetry**: Continuously evaluates vehicle tilt ($>45^\circ$) and severe impact ($>3g$) via a 6-DoF **MPU6050** sensor.
3. **Collision Avoidance**: Uses time-of-flight **HC-SR04 ultrasonic sensing** to warn the driver of approaching obstacles ($<50\text{ cm}$).
4. **Progressive Multi-Stage Alert & Controlled Deceleration**: Escalates alerts through audio, visual, and vibrational cues, concluding in **smooth, gradual PWM speed reduction** via an **L298N motor driver** to avoid sudden braking jerks or mechanical backlash.
5. **Autonomous GSM Emergency Notification**: Automatically transmits emergency SMS alerts containing precise GPS coordinates and a clickable Google Maps link via an onboard **SIM800L GSM module**.
6. **Vision-Based Object Detection (ESP32-CAM)**: Streams live forward-facing video and leverages edge AI deep learning (SSD MobileNet V2 / YOLOv3) to recognize pedestrians, vehicles, and obstacles in the path.

---

## 🏗️ 2. High-Level System Architecture

```
+-----------------------------------------------------------------------------------------------+
|                                  SMART CAR HARDWARE PLATFORM                                  |
+-----------------------------------------------------------------------------------------------+
|                                                                                               |
|  +---------------------------+                                                                |
|  |   DRIVER MONITORING UNIT  |                                                                |
|  |  [IR Eye Blink Sensor]    | ---> (GPIO 34)                                                 |
|  |  [Steering Wheel FSR]     | ---> (GPIO 35)      +---------------+                          |
|  |  [MPU6050 6-DoF IMU]      | ---> (I2C 21, 22) ->|     ESP32     |-- Stage LEDs (18, 19, 23)|
|  |  [Manual Override Button] | ---> (Reset)        |  (Monitoring) |                          |
|  +---------------------------+                     +---------------+                          |
|                                                            |                                  |
|                                                            | UART Link (9600 baud)            |
|                                                            | ST=x, MOTOR=x, BUZ=x, VIB=x      |
|                                                            v                                  |
|  +---------------------------+                     +---------------+                          |
|  |   ACTUATOR & ALERT UNIT   |                     |  ARDUINO UNO  | ---> [L298N DC Motor]    |
|  |  [HC-SR04 Ultrasonic]     | ---> (Pins A0, A1)  | (Actuation &  | ---> [Piezo Buzzer]      |
|  |  [Obstacle LED Indicator] | <--- (Pin A2)       |  Emergency)   | ---> [Vibration Motor]   |
|  |  [SIM800L GSM Module]     | <--> (Pins 12, 4) --+---------------+                          |
|  +---------------------------+      (Auto SMS with Google Maps Link)                          |
|                                                                                               |
|  +---------------------------+                                                                |
|  |   VISION & AI UNIT        |                                                                |
|  |  [OV2640 Camera Module]   | ---> +---------------+                                         |
|  |  [Onboard Flash LED]      | <--- |   ESP32-CAM   | (AI-Thinker)                            |
|  +---------------------------+      +---------------+                                         |
|                                             |                                                 |
+---------------------------------------------|-------------------------------------------------+
                                              | Wi-Fi (UDP :6868 Discovery & WS :86 Stream)
                                              v
+-----------------------------------------------------------------------------------------------+
|                            REMOTE PC AI DASHBOARD (Python PyQt5)                              |
+-----------------------------------------------------------------------------------------------+
|  * Real-Time Low-Latency Video Stream Display                                                 |
|  * Object Detection: SSD MobileNet V2 (TFLite Quantized) / YOLOv3 (Keras)                     |
|  * Real-time Detection of: Pedestrians, Bicycles, Cars, Motorbikes, Traffic Signs, Obstacles   |
|  * Bidirectional Remote Driving Control: Forward (W), Backward (S), Left (A), Right (D)       |
+-----------------------------------------------------------------------------------------------+
```

---

## 📊 3. Bill of Materials (BOM) & Hardware Specifications

| Component | Quantity | Specification / Purpose in Proposal | Est. Cost |
| :--- | :---: | :--- | :---: |
| **ESP32 Dev Module** | 1 | Dual-core Tensilica LX6, 240MHz. Master Driver Monitoring & IMU processing unit | \$5–8 |
| **Arduino Uno R3** | 1 | ATmega328P. Central Actuator, Collision Detection, and GSM controller | \$8 |
| **ESP32-CAM (AI-Thinker)** | 1 | OV2640 Camera, onboard Wi-Fi & WebSockets server for vision streaming | \$8–9 |
| **IR Eye Blink Sensor** | 1 | Active infrared emitter & receiver phototransistor (detects eyelid closure) | \$2–3 |
| **Force Sensitive Resistor (FSR)**| 1 | Interlink 402/equivalent on steering wheel (detects hand presence & micro-adjustments) | <\$1 |
| **MPU6050 (6-DoF)** | 1 | 3-axis accelerometer + 3-axis gyroscope. Detects vehicle tilt ($>45^\circ$) & crash ($>3g$) | <\$5 |
| **SIM800L GSM Module** | 1 | Micro-SIM cellular modem for automatic SMS dispatch with Google Maps link | <\$5 |
| **L298N Dual H-Bridge Driver** | 1 | High-power motor driver for smooth PWM deceleration and speed regulation | <\$2 |
| **HC-SR04 Ultrasonic Sensor** | 1 | Time-of-flight obstacle distance measurement ($<50\text{ cm}$ warning / $<10\text{ cm}$ stop) | \$2 |
| **5V Active Buzzer** | 1 | High-decibel audible alarm for progressive driver alert | \$1 |
| **Vibration Motor (Coin/ERM)** | 1 | Physical haptic feedback installed in steering wheel / driver seat | \$2 |
| **Momentary Push Button** | 1 | Manual alert reset / driver acknowledgment override switch | <\$1 |
| **Status LEDs (Red/Yellow/Green)**| 4 | Visual stage warnings (Stage 1, Stage 2, Stage 3, and Obstacle Alert) | <\$1 |
| **Power Supply / Buck Converter** | 1 | 5V / 2A stabilized supply (USB car lighter adapter / 18650 Li-ion battery pack) | \$2–5 |

---

## ⚡ 4. Multi-Stage Progressive Alert & Deceleration Logic

The system follows a strict, safety-tested escalation ladder designed to avoid false alarms while ensuring gradual, non-skid vehicle stoppage:

```
[Normal Driving: Stage 0]
       |
       | Driver closes eyes > 2s AND hands off steering wheel
       v
[Stage 1: Early Warning]
       * LED Stage 1 blinks
       * Motor maintained at 85% PWM
       |
       | Inattention persists > 4s
       v
[Stage 2: Confirmed Risk]
       * LED Stage 2 blinks
       * Vibration motor activated (PWM 128)
       * Vehicle speed gently reduced to 60% PWM
       |
       | Inattention persists > 6s
       v
[Stage 3: Critical Emergency]
       * LED Stage 3 blinks
       * Continuous loud Piezo Buzzer alarm
       * Motor speed progressively tapered to 0% PWM (Safe gradual stop)
       |
       +---> [If Rollover/Crash detected: Tilt > 45° or az < 13000 for > 1s]
             v
      [Stage 4: Severe Rollover / Crash Alert]
             * All Warning LEDs blink
             * Immediate motor cut-off (0% PWM)
             * Continuous alarm buzzer
             * SIM800L automatically dispatches emergency SMS with GPS location
```

### Safety Rules:
1. **Microsleep vs. Normal Blink**: Regular eye blinks ($<0.4\text{ s}$) are ignored. Only continuous eyelid closures exceeding **2 seconds** increment the drowsiness timer.
2. **Steering Micro-adjustments**: Active driving produces subtle, continuous hand pressure adjustments. If no pressure change or complete hand release is detected alongside eye closure, the risk condition is validated.
3. **Gradual Deceleration**: When transitioning from normal speed to emergency stop, the L298N driver steps down the PWM duty cycle smoothly, preventing vehicle skidding, mechanical backlash, or passenger whiplash.
4. **Manual Driver Override**: If the driver regains alertness or presses the manual override push button, the safety escalation immediately resets to **Stage 0**.

---

## 🔌 5. Complete Hardware Wiring & Pinout Tables

### A. ESP32 (Driver Monitoring & IMU Controller)
| Peripheral | Pin Name | ESP32 GPIO | Operating Voltage | Function |
| :--- | :--- | :--- | :---: | :--- |
| **IR Eye Blink Sensor** | OUT | **GPIO 34** | 3.3V / 5V | Digital Input (Active `LOW` when eyes closed) |
| **FSR (Steering Wheel)** | Signal | **GPIO 35** | 3.3V | 12-bit ADC Analog Input ($10\text{ k}\Omega$ pull-down divider) |
| **MPU6050 IMU** | SDA | **GPIO 21** | 3.3V | I2C Serial Data (400 kHz fast mode) |
| **MPU6050 IMU** | SCL | **GPIO 22** | 3.3V | I2C Serial Clock |
| **Stage 1 Warning LED** | Anode (+) | **GPIO 18** | 3.3V (via $220\Omega$) | Early visual alert (Blinks on Stage 1) |
| **Stage 2 Warning LED** | Anode (+) | **GPIO 19** | 3.3V (via $220\Omega$) | Caution visual alert (Blinks on Stage 2) |
| **Stage 3 Warning LED** | Anode (+) | **GPIO 23** | 3.3V (via $220\Omega$) | Emergency visual alert (Blinks on Stage 3/4) |
| **UART Link to Uno** | TX2 | **GPIO 17** | 3.3V | Transmits `ST=x,MOTOR=x,BUZ=x,VIB=x` to Uno Pin 2 |
| **UART Link from Uno** | RX2 | **GPIO 16** | 3.3V | Receives status from Uno Pin 3 |
| **Power** | VIN / GND | **5V / GND** | 5V | Common power rail and system ground |

---

### B. Arduino Uno (Actuators, Collision & Emergency SMS)
| Peripheral | Module Pin | Arduino Uno Pin | Signal Type | Function |
| :--- | :--- | :--- | :---: | :--- |
| **ESP32 Inter-Link** | TX (ESP32 Pin 17) | **Pin 2** | SoftwareSerial RX | Receives stage & motor control packets |
| **ESP32 Inter-Link** | RX (ESP32 Pin 16) | **Pin 3** | SoftwareSerial TX | Transmits handshake data to ESP32 |
| **SIM800L GSM Modem**| TX | **Pin 12** | SoftwareSerial RX | Receives modem AT responses |
| **SIM800L GSM Modem**| RX | **Pin 4** | SoftwareSerial TX | Sends AT commands (voltage-divided to 3.3V) |
| **Active Buzzer** | (+) | **Pin 7** | Digital Output | Emits audible alarm during Stage 3 and Stage 4 |
| **Vibration Motor** | Base / Gate | **Pin 5** | Analog PWM | Haptic feedback pulse on steering/seat (PWM: 128) |
| **L298N Motor Driver**| ENA | **Pin 9** | Timer PWM Output | Vehicle drive motor speed regulation (0–255) |
| **L298N Motor Driver**| IN1 | **Pin 10** | Digital Output | Motor rotation direction forward |
| **L298N Motor Driver**| IN2 | **Pin 11** | Digital Output | Motor rotation direction reverse |
| **HC-SR04 Ultrasonic**| TRIG | **Pin A0** | Digital Output | Generates $10\,\mu\text{s}$ ultrasonic burst pulse |
| **HC-SR04 Ultrasonic**| ECHO | **Pin A1** | Digital Input | Measures pulse flight duration ($58\,\mu\text{s}/\text{cm}$) |
| **Obstacle LED** | Anode (+) | **Pin A2** | Digital Output | Lights up when forward obstacle is $< 10\text{ cm}$ |

> [!WARNING]
> **SIM800L Power Requirement**: The SIM800L module cannot be powered reliably from the Arduino Uno's 5V/3.3V pins. It requires **3.7V to 4.2V with up to 2A burst current capability** (use an external LM2596 buck converter or single-cell 18650 Li-ion battery with shared GND).

---

### C. ESP32-CAM (AI-Thinker Vision & Streaming Unit)
* **Onboard OV2640 Sensor**: Configured in VGA resolution ($640\times 480$) with JPEG compression quality 12.
* **Onboard Flash LED**: `GPIO 4` (High-power illuminator for night vision).
* **Flashing Pinout via USB-TTL / FTDI Programmer**:
  * FTDI `5V` $\rightarrow$ ESP32-CAM `5V` *(3.3V will trigger camera brownout crashes)*.
  * FTDI `GND` $\rightarrow$ ESP32-CAM `GND`.
  * FTDI `TX` $\rightarrow$ ESP32-CAM `U0R (GPIO 3)`.
  * FTDI `RX` $\rightarrow$ ESP32-CAM `U0T (GPIO 1)`.
  * **ESP32-CAM `GPIO 0` tied to `GND`** during flashing; open/disconnected during normal boot.

---

## 💻 6. Software Architecture & Python AI Dashboard

### 1. ESP32-CAM Firmware (`ESP32CamObjectDetection.ino`)
* Automatically initiates Wi-Fi station mode or falls back to an internal SoftAP (`ESP32CAM_SMART_CAR`).
* Runs a non-blocking **UDP Server on Port 6868**:
  * Broadcast handshake: responds to `whoami` with device identity.
  * Command receiver: handles movement (`fwon`, `bwon`, `leon`, `rion`) and stream toggles (`stream`, `stop`).
* Runs a high-throughput **WebSockets Server on Port 86**:
  * Continuously captures frame buffers via `grabImage(...)` and pushes binary JPEG payloads to the connected PC client.

### 2. PC Deep Learning Detection Engine (`remote/main.py`)
* Built with **PyQt5** for responsive, low-latency UI updates.
* **Multi-threaded Pipeline (`imageThread.py`)**:
  * Thread 1: Discovers ESP32-CAM via UDP and maintains the WebSocket binary stream.
  * Thread 2: Decodes JPEG frames with OpenCV and performs inference.
* **Model Support**:
  * **SSD MobileNet V2 (Quantized TFLite)**: Ultra-fast CPU/GPU inference for real-time mobile environments.
  * **YOLOv3 (Keras / Darknet)**: High-accuracy detection for complex traffic scenarios.
* **Classes Detected**: Pedestrians, Bicycles, Cars, Motorbikes, Buses, Trucks, Traffic Lights, Stop Signs, etc.

---

## 🚀 7. Step-by-Step Execution Guide

For comprehensive flashing and running instructions, see **[HOW_TO_RUN.md](file:///c:/Users/raada/Downloads/Comprehensive%20&%20Safe%20Smart%20Car%20Safety%20System/HOW_TO_RUN.md)**.

### Quick Command Reference:
```powershell
# 1. Install Python Dependencies
pip install opencv-python PyQt5 numpy websocket-client tflite-runtime

# 2. Navigate to Remote Vision Dashboard
cd "c:\Users\raada\Downloads\Comprehensive & Safe Smart Car Safety System\ESP32CamObjectDetection\remote"

# 3. Launch AI Control Panel
python main.py
```

---

## 🔮 8. Future Scalability & Enhancements

As outlined in Section 8 of the project proposal, the system is designed to be extensible:
* **Lane Departure Warning (LDW)**: Edge-based Hough transform / lightweight CNN algorithms to track road lane boundaries.
* **OBD-II CAN-Bus Integration**: Direct vehicle diagnostics reading (actual vehicle speed, steering angle, brake switch position).
* **Cloud Telemetry & Fleet Management**: MQTT / AWS IoT integration for remote fleet operator monitoring and accident black-box event logging.
* **Biometric Driver Authentication**: Facial recognition running via the ESP32-CAM to prevent vehicle theft.

---

## 📜 Academic References & Citations
* Espressif Systems ESP32 & ESP32-CAM Technical Reference Manual.
* InvenSense MPU-6050 Six-Axis (Gyro + Accelerometer) MEMS MotionTracking Device Specification.
* TensorFlow Lite Object Detection API & MobileNet SSD Quantized Models.
* SIMCom SIM800L AT Command Reference Manual.

---

## 📬 Contact & Support

Feel free to mail me if you have any queries or need assistance:
* **Email**: [raadalahnaf@gmail.com](mailto:raadalahnaf@gmail.com)

