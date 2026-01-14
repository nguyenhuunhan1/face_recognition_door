# Face Recognition Door System (ESP32-CAM)

# Overview
This project is a smart door access control system using ESP32-CAM and Python.
The ESP32-CAM streams video to a PC, where face recognition is performed.
If a face is recognized, a signal is sent via WiFi to an ESP32 to open the door.

# Technologies
- ESP32-CAM
- ESP32
- Python (OpenCV, face_recognition)
- WiFi / HTTP communication
- Servo motor
- LCD, LED, Buzzer

# Features
- Real-time video streaming from ESP32-CAM
- Face recognition using Python
- Automatic door control via servo  
- LCD displays system status
- Visual & sound feedback (LED, buzzer)

# Project Structure
- `esp32_cam.ino`        : ESP32-CAM source code
- `esp32_door.ino`       : ESP32 door controller
- `face_recognition.py`  : Python face recognition program

## 🎯 Purpose
Academic IoT & Computer Vision project for internship and portfolio.
