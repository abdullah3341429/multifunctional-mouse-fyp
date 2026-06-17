# System Architecture Details: Multi-Functional Space Mouse

*This document serves as the master reference for the System Architecture chapter of the FYP report. It comprehensively details the engineering logic, physical layout, and data pipelines of the project.*

---

## 1. Introduction to the Distributed Microcontroller Paradigm
The core computational framework of the Multi-Functional Space Mouse departs from traditional single-MCU embedded systems. Instead, it employs a **Distributed Microcontroller Architecture**, utilizing two physically separate ESP32 (ESP-WROOM-32) development modules. 

This separation organizes the system into two specialized domains:
1. **ESP32-A (The "Brain"):** Dedicated exclusively to high-frequency sensor acquisition (PMW3610, MPU6050), mathematical processing (quaternions), machine learning inference (Edge Impulse), and the Bluetooth Low Energy (BLE) Human Interface Device (HID) stack.
2. **ESP32-B (The "Relay"):** Dedicated entirely to heavy networking tasks (Wi-Fi UDP telemetry transmission) and User Interface management (OLED display rendering, MAX1704x fuel gauge I2C polling).

## 2. Engineering Constraints & The Necessity of Partitioning
The decision to utilize two microcontrollers was not arbitrary; it was an engineering necessity driven by three absolute hardware constraints inherent to the ESP32 silicon:

### 2.1. Internal DRAM Exhaustion and Heap Fragmentation
While the ESP32 possesses 520 KB of total SRAM, only **320 KB of DRAM** is available for dynamic memory allocation. Following the initialization of the underlying framework and RTOS, the maximum contiguous free heap size shrinks to roughly **110 KB to 160 KB**. 
The simultaneous initialization of the Wi-Fi stack (~50-80 KB), the Bluetooth stack (~60-100 KB), and the Edge Impulse Tensor Arena (~3 KB) mathematically exceeds this contiguous block limit. Attempting to force all three onto a single chip results in severe heap fragmentation and inevitable `ESP_ERR_NO_MEM` crashes.

### 2.2. Radio Transceiver (PHY) Timeslicing Contention
The ESP32 module is equipped with only **one physical 2.4 GHz radio transceiver (PHY)**. If Wi-Fi and Bluetooth operate concurrently on the same chip, the silicon must employ Time-Division Multiplexing (TDM) to rapidly switch the antenna between the two protocols. For a device requiring instantaneous, zero-latency motion tracking (like a computer mouse), this timeslicing introduces unacceptable radio jitter, packet loss, and polling inconsistencies. 

### 2.3. The Single-Threaded Execution Model
To maintain firmware stability and avoid unpredictable race conditions, the core application logic was written within the sequential, single-threaded Arduino `loop()`. Because executing a neural network inference is a computationally **blocking operation**, running it on the same thread as the Wi-Fi and BLE background handlers would cause the CPU to freeze during tensor calculations. This starvation of CPU time would drop network connections. By physically offloading Wi-Fi and UI to ESP32-B, ESP32-A is free to devote 100% of its loop cycles to sensor polling and AI math without interruption.

---

## 3. Inter-Node Communication Protocol (The UART Bridge)
To synchronize the two domains, a unidirectional, hardwired UART bridge was established.
*   **Physical Layer:** A standard TX-to-RX serial connection operating at a fast `115200` baud rate ensures negligible transmission latency between the boards.
*   **Application Layer:** ESP32-A acts as the master transmitter, formatting all telemetry and state changes into serialized string packets. 
*   **Packet Parsing:** ESP32-B acts as the listener and parser. It intercepts packets prefixed with `UI:` (e.g., `"UI:MODE:Space Mouse"`) to update the local OLED display state. Conversely, it treats high-frequency motion packets (e.g., `"Q,w,x,y,z"`) as payloads to be instantly relayed across the Wi-Fi network.

---

## 4. Power Management and Stability Subsystem
Because the device is a portable, battery-operated embedded system, a robust power management architecture was designed to prevent brownouts and maximize battery life.

*   **MT3608 Voltage Regulation:** The system is powered by a standard 3.7V Lithium-Polymer (LiPo) battery. Standard ESP-WROOM-32 development boards regulate input voltage using an onboard AMS1117-3.3 linear drop-out (LDO) regulator. Feeding a draining 3.7V LiPo directly into this regulator causes fatal brownout resets due to the regulator's ~1.2V dropout threshold. To guarantee a stable 3.3V at the MCU, an **MT3608 DC-DC Boost Converter** was introduced to the power plane, stepping the battery voltage up to a clean, stable 5.0V before it enters the microcontrollers.
*   **MAX1704x Algorithmic Fuel Gauge:** Relying on simple ADC voltage-divider readings for battery percentage is notoriously inaccurate for LiPo discharge curves. Instead, a dedicated MAX1704x Fuel Gauge IC was integrated via the I2C bus on ESP32-B. This chip uses the ModelGauge algorithm to continuously track State of Charge (SOC) independently of the CPU.
*   **Hardware Deep Sleep (Ext0):** Both ESP32 modules implement an identical deep sleep strategy. A physical tactile "Wake" button is wired to a specific GPIO pin on both boards, tied to the `Ext0` hardware interrupt. This ensures the entire system enters a micro-amp low-power state simultaneously, and can be instantly woken with a single user action.

---

## 5. End-to-End Data Pipelines
The architecture facilitates two distinct, non-interfering data pipelines depending on the active user mode.

### 5.1. The 2D Pipeline (Air Mouse / Pen Mouse)
1. **Physical Actuation:** The user moves the device across a surface or through the air.
2. **Sensor Acquisition:** The PMW3610 Optical Sensor captures $\Delta X$ and $\Delta Y$ translation via the SPI bus. (During AI gestures, the MPU6050 captures accelerometer data).
3. **Processing (ESP32-A):** Raw data is mapped to display resolutions. If a gesture is being recorded, Edge Impulse classifies the tensor array.
4. **Transmission:** ESP32-A transmits standard HID reports directly via the onboard BLE radio to the Host OS, mimicking a standard Bluetooth peripheral.

### 5.2. The 3D Pipeline (Space Mouse)
1. **Physical Actuation:** The user rotates the device in 3D space.
2. **Sensor Acquisition:** The MPU6050 IMU captures 6-DOF gyroscope and accelerometer data via the I2C bus.
3. **Processing (ESP32-A):** The onboard Digital Motion Processor (DMP) or sensor fusion algorithms calculate orientation as Quaternions (W, X, Y, Z).
4. **Internal Relay:** The quaternion string is transmitted across the PCB trace via UART to ESP32-B.
5. **Transmission:** ESP32-B encapsulates the string in a UDP packet and broadcasts it over the 2.4 GHz Wi-Fi network.
6. **Host Reception:** A custom Python daemon running on the Host PC listens on UDP Port `12345`.
7. **Application Integration:** The Python script applies Spherical Linear Interpolation (SLERP) to the received quaternions and applies the rotation matrix directly to the virtual camera/object inside Blender 3D.
