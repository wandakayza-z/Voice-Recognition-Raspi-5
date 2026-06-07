# Voice Control System

A Raspberry Pi-based access control system that uses PIR motion detection and voice recognition to grant or deny entry. Built with Python and CustomTkinter.

## How It Works
1. PIR sensor detects motion and triggers the system
2. A random passphrase keyword appears on screen
3. User speaks the keyword
4. System verifies the speaker's voice identity
5. Access is granted or denied based on voice match
6. Result is logged with timestamp

## Features
- PIR auto-trigger — no button needed
- Random keyword passphrase display
- Speaker identity verification
- Flicker animation on access granted
- Activity history log by date
- Real-time clock and date display
- Fullscreen 480×320 UI optimized for Raspberry Pi touchscreen

## Hardware Requirements
- Raspberry Pi (any model with USB)
- PIR motion sensor
- ESP32 (connected via USB/serial)
- Microphone
- 480×320 display

## Software Requirements
- Python 3.x
- customtkinter
- Pillow
- voice_engine (included)

## Installation & Running on Raspberry Pi
DISPLAY=:0 python3 main_ui.py
