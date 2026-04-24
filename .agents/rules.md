# IoT Project Development Guidelines (Arduino & ESP)

This document outlines the standard operating procedures, coding standards, and AI agent memory management for IoT projects using Arduino and ESP32 microcontrollers.

## 1. Agent Memory & Context Management

To maintain context across development sessions, the AI agent must read and update the following files located in the `.agents/` directory:

### 1.1 Project Summary (`.agents/summary.md`)
* **Purpose:** Stores the current state, core objectives, and architecture of the project.
* **Action:** The agent must update this file whenever a major milestone is reached, hardware is added/removed, or the core logic changes.
* **Structure:**
    * **Project Name & Goal:** Brief description.
    * **Hardware Stack:** List of MCUs, sensors, and actuators used.
    * **Pin Mapping:** Current GPIO assignments (Crucial to prevent conflicts).
    * **Current Status:** What works, what is pending.

### 1.2 Long-Term Memories (`.agents/memories.md`)
* **Purpose:** Acts as a knowledge base for bug fixes, specific library quirks, and optimized configurations discovered during development.
* **Action:** The agent must append new learnings here. Before suggesting a solution to a new bug, the agent must check this file to avoid repeating past mistakes.
* **Structure:**
    * **Date:** `[YYYY-MM-DD]`
    * **Issue/Task:** Brief description.
    * **Solution/Takeaway:** The exact fix, optimal parameter, or architectural decision made.

---

## 2. General Coding Standards

### 2.1 Non-Blocking Code
* **Rule:** **NEVER** use `delay()` in the main `loop()` unless absolutely necessary for microsecond-level hardware timing (e.g., `delayMicroseconds()`).
* **Solution:** Always use `millis()` for timing, state machines, and task scheduling to ensure the MCU can handle background tasks (like WiFi or MQTT) continuously.

### 2.2 Pin Definitions & Magic Numbers
* **Rule:** Do not hardcode pin numbers or magic numbers directly into functions.
* **Solution:** Define hardware pins and constants at the top of the file or in a separate `config.h` file.
    * *Example:* `#define RELAY_PIN 12` or `const int SENSOR_PIN = A0;`

### 2.3 Memory Management
* **Rule:** Be mindful of SRAM usage, especially on standard Arduino boards (like Uno/Nano).
* **Solution:** Use the `F()` macro for static strings in `Serial.print()` to store them in Flash memory instead of SRAM.
    * *Example:* `Serial.println(F("Initialization complete"));`

---

## 3. ESP-Specific Guidelines (ESP8266 & ESP32)

### 3.1 Network Connectivity
* **WiFi Management:** Always implement a non-blocking reconnection strategy. Do not let the ESP get stuck in a `while (WiFi.status() != WL_CONNECTED)` loop forever. Use hardware watchdogs or timed resets if connection fails repeatedly.
* **Credentials:** Never hardcode WiFi credentials or API keys in the main logic. Use a `secrets.h` file (added to `.gitignore`) or use WiFiManager for dynamic provisioning.

### 3.2 Asynchronous Operations
* **Web Servers:** Prefer asynchronous web servers (e.g., `ESPAsyncWebServer`) over synchronous ones to prevent the UI from freezing the main control loop.
* **MQTT:** Handle MQTT payloads efficiently and process heavy logic outside the callback function using flags.

### 3.3 Power Management & OTA
* **Deep Sleep:** For battery-powered ESP projects, utilize `ESP.deepSleep()` to conserve energy between sensor readings.
* **OTA (Over-The-Air):** Implement ArduinoOTA whenever feasible to allow wireless firmware updates, reducing physical wear on the USB port and speeding up debugging.

---

## 4. Hardware Safety & Wiring
* Ensure logic level shifting is used when interfacing 5V Arduino components with 3.3V ESP components.
* Always document the power requirements; do not power high-current modules (like motors or large relays) directly from the MCU's voltage pins.