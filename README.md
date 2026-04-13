# CVM OS 1.0

A specialized, bare-metal operating system for the **ESP32-S3-Zero** designed to host and manage the **C-Virtual Machine (cvm)**. This project focuses on resource management and running stack-based binary applications directly from the hardware.

## The C-Virtual Machine (cvm)
The **cvm engine** is the core of the OS. It is a custom virtual machine meant for hardware-near execution:
* **Architecture:** Stack-based execution model with a custom instruction set.
* **Format:** Loads and runs `.cvm` binary cartridges from the SD card.
* **Capability:** Optimized for high-performance graphics polling and real-time hardware control.
* **Safety:** Includes hardware state restoration to avoid "zombie" pin states after a VM halt.

## OS Features
* **Graphical Shell:** Fast UI using LovyanGFX with a full-width selection bar.
* **Dynamic Loading:** Scans the SD card in real time and indexes .cvm applications.
* **Telemetry:** Monitors CPU Die Temperature and SD Storage capacity.
* **WiFi File Manager:** Wireless web-based dashboard for flashing and deleting .cvm binaries.
* **Procedural UI:** Generates randomized boot themes (header colors) on every power cycle.

## Hardware Mapping
| Peripheral | Pin (ESP32-S3-Zero) |
| :--- | :--- |
| **Display (ST7735)** | SPI Standard |
| **SD Card CS** | GPIO 5 |
| **OS Button** | GPIO 1 |
| **Joystick X** | GPIO 2 |
| **Select Button** | GPIO 7 |

## Installation & Setup
1. **Libraries:** Install `LovyanGFX` and make sure the ESP32 S3 board support is active in your environment.
2. **Network:** Create `wifi.cfg` on the root of the SD card. Format it as `YourSSID,YourPassword`.
3. **Deploy:** Flash the kernel to the ESP32-S3.
4. **Load:** Place your compiled `.cvm` files onto the SD card.

## Controls
* **Navigation:** Use the Joystick (X-Axis) to browse the shell.
* **Execution:** Press the Select Button (GPIO 7) to launch the C-Virtual Machine.
* **File Management:** Hold GPIO 1 to start the WiFi Server. Access the IP shown in the Serial Monitor.

---
*Developed by Sreeranj@2026*
