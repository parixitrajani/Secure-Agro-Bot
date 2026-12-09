# 🚜🔒 Secure Agro-Bot — An OT-Secured Precision Seeding System

A simulated **Smart Seed Dispensing System** bridging Precision Agriculture with **Operational Technology (OT) Cybersecurity**. Built using **ESP32 (Wokwi)**, **MQTT (HiveMQ)**, and a real-time **Python/Streamlit HMI Dashboard**.

## 🔧 Key Features
- **Automated Precision Seeding:** Dynamically adjusts the servo motor valve angle based on real-time tractor speed and target seed rate (grams/vigha).
- **Real-Time 2-Way Telemetry:** Live monitoring of Tractor Speed, Valve Angle, Target Rate, and Seed Tank Level with a Last 20 Records history log.
- **Parameter Tampering Defense:** Firmware-level sanity checks accept only safe operational bounds (200g–1000g/vigha). Out-of-bounds commands trigger an `ATTACK BLOCKED` alert, activate the Red LED & Buzzer, and lock the valve.
- **Fail-Safe Speed Interlock:** Keeps the seed valve strictly locked at `0°` whenever the tractor is stationary (`0 km/h`).
- **Hardware Emergency Stop (E-Stop):** Instant remote override from the HMI to halt operations and lock the actuator.

## 🛠️ Tech Stack
- **Hardware / Simulation:** ESP32, C++ (Arduino), Wokwi Simulator
- **Communication:** MQTT (HiveMQ)
- **HMI Dashboard:** Python, Streamlit

## 📂 Repository Structure
- `sketch.ino` — ESP32 firmware with OT security guardrails
- `diagram.json` — Wokwi circuit configuration
- `libraries.txt` — Required Arduino/ESP32 libraries
- `dashboard.py` — Real-time Python/Streamlit HMI Dashboard

## ▶️ How to Run
1. Open `sketch.ino` and `diagram.json` in **Wokwi** and start the simulation.
2. Install required Python packages and run the HMI dashboard:
   ```bash
   pip install streamlit paho-mqtt
   streamlit run dashboard.py
