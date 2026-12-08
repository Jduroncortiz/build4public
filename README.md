# Smart Hospital ICU Room — Distributed Embedded Monitoring & Control System

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Language: Embedded C / C++](https://img.shields.io/badge/Firmware-Embedded%20C%20%2F%20C%2B%2B-00599C.svg)](Code/)
[![Central Node: ESP32-S3](https://img.shields.io/badge/Central%20Node-ESP32--S3-E7352C.svg)](Code/ESP32/)
[![Peripheral MCUs: PIC18F57Q43](https://img.shields.io/badge/Peripheral%20Nodes-PIC18F57Q43-ED1C24.svg)](Code/)
[![Institution: KU Leuven](https://img.shields.io/badge/KU%20Leuven-EE3%20Engineering%20Design-00407A.svg)](https://iiw.kuleuven.be/)

Physical scale prototype and distributed embedded architecture of an automated **Hospital Intensive Care Unit (ICU) Room**, developed for **Engineering Experience 3 (EE3)** in the Electronics & ICT Engineering Technology program at **KU Leuven** (2025–2026).

The system coordinates real-time patient vital-sign monitoring, environmental room-comfort regulation, and RFID-authenticated access control across dedicated **PIC18F57Q43** peripheral nodes linked wirelessly to a central **ESP32-S3** supervisory gateway with a live WebSocket web interface.

> **Engineering Artifacts:**
> - **2D Fabrication & Enclosure CAD Drawings (PDF):** [`3D model/MainNode/Drawings.pdf`](3D%20model/MainNode/Drawings.pdf) *(SolidWorks `.SLDASM` / `.SLDPRT` assemblies in [`3D model/MainNode/`](3D%20model/MainNode/))*
> - **Technical Report & LaTeX Sources:** [`Research paper/`](Research%20paper/)
> - **Interactive Web Supervisory UI Prototype:** [`public/prototype.html`](public/prototype.html)

---

## System Architecture

![ICU Room Distributed Hardware Block Diagram](Research%20paper/images/blockschema.png)

```mermaid
flowchart LR
    subgraph Peripherals["Dedicated Peripheral Nodes (PIC18F57Q43)"]
        N1["Node 1: Patient Monitoring<br/>AD8232 ECG · ADXL345 Accel · Actuation"]
        N2["Node 2: Room Comfort<br/>DHT11 Temp/Humidity · LDR Lighting"]
        N3["Node 3: Access Control<br/>MFRC522 SPI RFID · Optical Sensor · PWM"]
    end

    N1 <-->|"nRF24L01 Wireless"| Master
    N2 <-->|"nRF24L01 Wireless"| Master
    N3 <-->|"nRF24L01 Wireless"| Master

    subgraph Gateway["Central Supervisory Node"]
        Master["ESP32-S3 Gateway<br/>SPIFFS HTTP + WebSocket Server<br/>16x2 I2C LCD · Local Keypad/Audio"]
    end

    Master <-->|"Wi-Fi (HTTP :80 / WS :81)"| UI["Web Supervision Dashboard<br/>Live Vitals, Room Controls & Admin Mode"]
```

### Node Breakdown

| Subsystem | Hardware Platform | Key Sensors & Interfaces | Firmware Location |
| :--- | :--- | :--- | :--- |
| **Central Node** | **ESP32-S3 DevKitC-1** | Wi-Fi HTTP (`:80`) & WebSocket (`:81`) server, SPIFFS web UI, `PCF8574` I²C 16×2 LCD, 4×4 keypad, `nRF24L01` transceiver | [`Code/ESP32/`](Code/ESP32/) |
| **Node 1 — Patient Monitoring** | **PIC18F57Q43** + Analog Front-End | `AD8232` ECG analog front-end, `INA104` / `LM741` signal conditioning, `ADXL345` accelerometer, resuscitation actuator | [`Code/Node 1 (patient)/`](Code/Node%201%20(patient)/) |
| **Node 2 — Room Comfort** | **PIC18F57Q43** | `DHT11` digital temperature & humidity sensor (`DTH11.X`), ADC photoresistor ambient lighting control (`PIC_LDR.X`) | [`Code/Node 2 (room comfort)/`](Code/Node%202%20(room%20comfort)/) |
| **Node 3 — Access Control** | **PIC18F57Q43** | Interrupt-driven SPI `MFRC522` 13.56 MHz RFID reader (`RFID_IRQ1.1.X` / `RFID.X`), optical door/presence sensor & 16-bit PWM actuation (`OPTIC_SENSOR.X`) | [`Code/Node 3 (access control)/`](Code/Node%203%20(access%20control)/) |

---

## Repository Structure

```text
build4public/
├── Code/
│   ├── ESP32/
│   │   ├── RTOS/EE3_2.2_sync/     # ESP32-S3 HTTP + WebSocket + I2C LCD firmware & SPIFFS data
│   │   └── web/                   # Standalone supervisory web dashboard prototype
│   ├── Node 1 (patient)/          # Patient monitoring subsystem
│   ├── Node 2 (room comfort)/     # MPLAB X / XC8 projects: DTH11.X & PIC_LDR.X
│   └── Node 3 (access control)/   # MPLAB X / XC8 projects: RFID_IRQ1.1.X, RFID.X & OPTIC_SENSOR.X
├── 3D model/
│   └── MainNode/                  # SolidWorks (.SLDPRT / .SLDASM / .SLDDRW) enclosure CAD & PDF drawings
├── PCB design/                    # Custom PCB hardware design directory
├── Documentation/
│   └── Datasheet/                 # Component datasheets (ESP32-S3, PIC18F57Q43, AD8232, MFRC522, nRF24L01, ...)
├── public/                        # Static project overview & interactive ICU dashboard prototype
└── Research paper/                # KU Leuven FIIW LaTeX technical report structure
```

---

## Building & Running

### 1. Peripheral Nodes (`PIC18F57Q43`)

- **Toolchain:** [Microchip MPLAB X IDE](https://www.microchip.com/mplab/mplab-x-ide) + **MPLAB XC8 C Compiler** + **MPLAB Code Configurator (MCC)**.
- Open any `.X` project directory under [`Code/Node 2 (room comfort)/`](Code/Node%202%20(room%20comfort)/) or [`Code/Node 3 (access control)/`](Code/Node%203%20(access%20control)/) in MPLAB X, select your hardware programmer/debugger (PICkit / Curiosity Nano), and click **Clean and Build Main Project**.

### 2. Central Gateway (`ESP32-S3`)

- **Toolchain:** Arduino IDE 2.x (or PlatformIO) with **esp32** board support package plus `WebSockets` (Markus Sattler) and `LiquidCrystal_I2C` libraries.
- Upload the SPIFFS web assets from [`Code/ESP32/RTOS/EE3_2.2_sync/data/`](Code/ESP32/RTOS/EE3_2.2_sync/data/), configure your local network `ssid` / `pass` in [`EE3_2.2_sync.ino`](Code/ESP32/RTOS/EE3_2.2_sync/EE3_2.2_sync.ino), and flash to the **ESP32-S3 DevKitC-1**.
- You can also preview the supervisory web UI offline by opening [`public/prototype.html`](public/prototype.html) directly in a browser.

### 3. Mechanical CAD

- Open [`3D model/MainNode/000 - Main.SLDASM`](3D%20model/MainNode/) in **SolidWorks**, or inspect the dimensioned 2D fabrication sheets in [`3D model/MainNode/Drawings.pdf`](3D%20model/MainNode/Drawings.pdf).

---

## Team & Context

Developed at **KU Leuven — Faculty of Engineering Technology (Group T Leuven Campus)** by the **BUILD4** engineering team (Javier Durón Cortiz, Joren, Parnia, Shuaiyu, and Thomas).

---

## License

Released under the [MIT License](LICENSE).
