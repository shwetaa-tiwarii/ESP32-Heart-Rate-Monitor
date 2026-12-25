# ESP32-Heart-Rate-Monitor
An ESP32-based simulated heart-rate monitor with OLED display, BPM simulation, ECG-style waveform, LED and buzzer alerts project built using Wokwi.

## Project Overview

This project demonstrates a heart-rate monitoring dashboard using an ESP32, OLED display, potentiometer, LEDs and buzzer.

The potentiometer simulates BPM readings, while the OLED displays the BPM value, heart animation, system status and an illustrative ECG-style waveform.

## Features

- OLED-based monitoring dashboard
- Simulated BPM readings using a potentiometer
- Animated heart symbol
- Software-generated ECG-style waveform
- Green LED for normal status
- Red LED and buzzer for alert status
- Pushbutton to pause and resume monitoring

## Components Used

- ESP32 DevKit V1
- SSD1306 OLED Display (128×64)
- Potentiometer
- Red LED
- Green LED
- Buzzer
- Pushbutton
- 220Ω resistors

## Software and Technologies

- Arduino C++
- Wokwi Simulator
- Adafruit GFX Library
- Adafruit SSD1306 Library

## Circuit Diagram

See diagram.json for the Wokwi circuit configuration.

## Simulation

Wokwi Project Link: https://wokwi.com/projects/484314145566711809

## Working Principle

The potentiometer provides an analog input to the ESP32. The ESP32 converts this input into a simulated BPM value and displays it on the OLED dashboard.

LEDs and the buzzer provide visual and audio status indications. A pushbutton controls pause and resume functionality.

## Important Note

This is an educational simulation. BPM values are generated using a potentiometer, and the ECG-style waveform is software-generated. It does not measure actual heart rate or provide medical monitoring.

## Author

Electronics and Communication Engineering Student
