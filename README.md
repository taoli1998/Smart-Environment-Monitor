🌱 Smart Environment Monitoring System
STM32F446RE + ESP32 (Wi-Fi Dashboard) + Multi-Sensor + DMA + UART + OLED Display

This project implements a complete IoT environment monitoring system using an STM32F446RE microcontroller for real-time sensor acquisition and an ESP32 for Wi-Fi visualization.
The STM32 performs high-speed ADC + DMA sampling across multiple sensors, drives an SSD1306 OLED display, and streams processed data to the ESP32 through UART.
The ESP32 then hosts a clean Wi-Fi dashboard so users can view live sensor values from any browser.

📸 System Overview

The system monitors:

🌞 Light intensity (HW486)

🌱 Soil moisture (HW103)

🗣️ Sound level (HW485)

👁️ IR proximity (HW488)

🌡️ DHT11 humidity/temperature

And displays data:

Locally on a 128×64 OLED

Wirelessly on a Wi-Fi dashboard (ESP32 Web Server)