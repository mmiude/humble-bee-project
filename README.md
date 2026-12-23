# 🐝 HumbleBee: Smart Pollen Collector 🐝
> Because bees need to keep buzzing!

Welcome to the **HumbleBee** project repository! This repository contains the source code and documentation for our **first completed prototype** of a remotely controllable, traffic-monitoring bumblebee pollen collector, built for our school innovation project course. 

> ✅ **Status: Prototype v1 Completed**  
> The first prototype has been successfully completed for the innovation project course.

<img width="1440" height="1920" alt="HumbleBee_first_prototype" src="https://github.com/user-attachments/assets/4b7486f0-b29a-4c08-88a9-298cec06b50d" />
*Figure 1: First prototype.*

---

## 🚀 What It Does

* **🕹️ Remote Control:** Toggle between *Pollen Collection* and *Free Passage* modes on the fly via scheduled events.
* **🚦 Bee Traffic Monitoring:** Counts bumblebee activity moving through the entrance tubes.
* **💨 Air Quality (CO₂) Monitoring:** Keeps an eye on indoor hive CO₂ levels for happy, healthy bees.
* **📅 Automated scheduling events:** Scheduling events sent via a calendar-based web interface.
* **💻 Built-in Debug Shell:** Manually trigger data uploads, sensor calibration, and inspect system queues directly over serial.

---

## 🖥️ Web Interface

Simple web dashboard where users can manage the collector remotely:
* Set and schedule mode-switching events via a calendar.
* Configure the sensor data sending interval.
* Check sensor calibration status and send remote calibration commands.
* Monitor device health (last boot timestamp and recently received scheduling events) as well as in-hive CO2 level and traffic count.

<img width="2106" height="1494" alt="Näyttökuva 2026-12-17 111656" src="https://github.com/user-attachments/assets/62153f47-b8fc-4629-9486-e96fe89d953b" />
*Figure 2: The HumbleBee control dashboard.*

---

## 🛠️ Hardware Stack (Prototype v1)

| Component | Part / Model | Purpose |
| :--- | :--- | :--- |
| **Microcontroller** | Raspberry Pi Pico WH (RP2040) | Main processing unit |
| **Actuators & Drivers** | 28BYJ-48 Stepper Motors + ULN2003A Drivers | Driving the entrance disk to switch modes |
| **Positioning Sensor** | TCST1103 Optofork | Homing and positioning the entrance disk |
| **Traffic Sensor** | OPB814WZ Optofork (larger slot) | Bee traffic counting inside the entrance tubes |
| **Air Quality Sensor** | SCD30 | In-hive CO₂, temperature, and humidity monitoring |
| **Connectivity** | A7470G 4G Module (+ onboard Wi-Fi) | Remote cellular data transfer (4G primary, Wi-Fi supported) |

---

## ⚙️ System Architecture & Firmware

The firmware is built using **C and C++** with an **Object-Oriented Programming (OOP)** approach to keep the system modular, extensible, and easy to maintain.

### Communication Protocols
* **MQTT over TLS (4G) / TCP/IP (Wi-Fi):** Primary protocol for publishing sensor data and receiving commands/schedules from the cloud broker (HiveMQ), with TLS encryption enabled when communicating over the 4G module.
* **SNTP:** Used over Wi-Fi to synchronize the Pico's RTC.
* **I2C:** Interface for communicating with the SCD30 CO₂ sensor.
* **UART (AT Commands):** Serial interface to control the A7470G 4G module (including `+CLKK` for time sync).
* **GPIO / Digital Interrupts:** Reading pulses from the optoforks (TCST1103 and OPB814WZ) and driving the ULN2003A stepper drivers.

### Event-Driven Workflow
The system uses a task-based, event-driven architecture centered around a **Main System Controller**:
1. **Dedicated Timers:** Separate timers track *pending scheduling events*, *sensor reading intervals*, and *data sending intervals*.
2. **Low-Overhead Waiting:** The Main System Controller blocks on its event queue until a timer fires an event.
3. **Cloud Synchronization:** When it is time to sync, the controller sends an event to the **Cloud Task**. The task wakes up, connects to the MQTT broker, publishes the latest sensor data, pulls all pending commands/schedules from the server, disconnects, and returns to blocking on its queue.

### Time Synchronization (RTC)
To react accurately to scheduled events, the Raspberry Pi Pico's Real-Time Clock (RTC) is synchronized automatically depending on the active transport method:
* **4G Module:** Synchronized using the **`AT+CCLK`** AT command.
* **Wi-Fi:** Synchronized using the **SNTP** library.

The Pico operates strictly in **UTC** and uses **Unix epoch seconds** internally for scheduling comparisons.

### Modular Interfaces
To make future hardware and network upgrades seamless, the firmware relies on two core interfaces:
* **`ISensors`:** Abstracts sensor operations so new environmental or physical sensors can be plugged in with minimal changes to the controller logic.
* **`ITransport`:** Works alongside the **Paho MQTT** library to abstract network layers. Currently supports **4G with TLS (primary)** and **Wi-Fi**, allowing new transport methods to be added easily.

### Local Testing Environment
For Prototype v1 development and testing:
* **Backend:** Hosted on `localhost`.
* **MQTT Broker:** HiveMQ.

---

## 💻 Built-in Shell Commands

For on-site debugging and testing, Prototype v1 includes an interactive serial shell. From the shell, users can:
* Trigger manual data transmissions to the cloud.
* Run sensor calibration routines.
* Inspect pending scheduling events in the queue.
* View scheduling events that have been sent to the device.

---

## 🗺️ Potential Future Improvements (v2+)

While the first prototype is wrapped up for the course, these are the planned next steps for future development:

* [ ] **Non-Volatile Storage (NVS) Persistence:** Save and restore system states across resets for reliable power-loss recovery.
* [ ] **Battery Integration & Power Optimization:** Move away from USB power by integrating a battery pack and optimizing sleep/idle states to minimize power draw.
* [ ] **Sampling Compartment Rotation:** Add an additional stepper motor, driver, and optofork pair to rotate pollen sampling compartments automatically.
* [ ] **Hive Mounting Mechanism:** Design and prototype a secure, bee-friendly enclosure and mounting system to attach the device directly to a hive.

---

*Built with caffeine and respect for nature by our student team.* 🌻


