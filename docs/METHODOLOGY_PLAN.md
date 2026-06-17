# Multi-Functional Space Mouse - Methodology Plan

This document contains the drafted methodology structure and technical reasoning for the Multi-Functional Space Mouse project. It is designed to be given to an AI assistant or used as a direct outline for the Final Year Project (FYP) report.

## 1. System Architecture: The "Brain & Relay" Dual-Core Approach
*   **Concept:** The project utilizes two ESP32 microcontrollers to distribute the processing load. 
*   **ESP32-A (The "Brain"):** Handles all core logic, BLE Hidalgo profiling (keyboard/mouse emulation), PMW3610 optical tracking, MPU6050 reading, and AI gesture inference (Edge Impulse).
*   **ESP32-B (The "Relay/UI"):** Handles the OLED UI, battery state monitoring via I2C (MAX1704x), deep sleep wake-up (Ext0), and relays UI telemetry data received from ESP32-A via a `115200` baud UART serial connection.
*   **Justification 1 (Internal DRAM Exhaustion):** Empirical memory profiling confirmed severe constraints. Baseline testing showed a total free heap of **237.5 KB** with a **Max Contiguous Block of 107.9 KB**. Initializing the BLE stack consumed **122.5 KB**, reducing the contiguous block to just **91.9 KB**. Initiating the Wi-Fi stack consumes an additional **49.3 KB**. Attempting to initialize both wireless stacks simultaneously on a single chip, while allocating the contiguous memory required for the Edge Impulse Tensor Arena, mathematically guarantees an `ESP_ERR_NO_MEM` crash.
*   **Justification 2 (Radio Transceiver PHY Contention):** The ESP32 silicon contains only a single physical 2.4 GHz radio transceiver (PHY). When both Wi-Fi and Bluetooth are active, the ESP32 must utilize Time-Division Multiplexing (TDM) to rapidly timeslice the PHY between the two stacks. For a high-performance computer mouse, this timeslicing introduces severe radio jitter, inconsistent polling rates, and dropped packets. By isolating the BLE stack on ESP32-A and the Wi-Fi stack on ESP32-B, the single-PHY bottleneck was eradicated.
*   **Justification 3 (Software Complexity and Core Starvation):** By default, the ESP-IDF RTOS pins the Bluetooth and Wi-Fi stacks to Core 0. This restricts the heavy Edge Impulse neural network (matrix multiplication) and high-frequency sensor polling to Core 1. Preempting an active neural network inference to service strict IMU polling requires highly complex interrupt handling and risks CPU cache thrashing. Hardware partitioning eliminates this software complexity, allowing ESP32-A to run a highly reliable, deterministic polling loop without being starved by networking handlers.

### 1.1. Inter-Microcontroller Communication (UART Bridge)
ESP32-A and ESP32-B communicate via a hardwired UART serial connection operating at a `115200` baud rate. ESP32-A acts as the transmitter, streaming formatted telemetry strings. ESP32-B parses these strings; if a packet contains a UI command (e.g., `"UI:MODE:Pen Mode"`), ESP32-B intercepts it to update the OLED display. Standard quaternion and button telemetry (e.g., `"Q,..."`) are blindly relayed over Wi-Fi UDP to the host PC.

### 1.2. Power Management Subsystem
As a wireless, battery-operated device, power stability and management are critical architectural pillars:
*   **Voltage Regulation (MT3608):** The system is powered by a standard 3.7V Lithium-Polymer (LiPo) battery. However, standard ESP32 development boards rely on onboard AMS1117-3.3 linear drop-out (LDO) regulators. Feeding a draining 3.7V battery directly into this regulator results in brownout resets (due to the ~1.2V dropout voltage dropping the output below the ESP32's required 3.3V). To solve this, an **MT3608 DC-DC Boost Converter** was integrated into the architecture to step up the variable LiPo voltage to a stable 5.0V before feeding it to the microcontrollers.
*   **Global Deep Sleep:** Both ESP32 modules utilize hardware deep sleep to conserve battery. They are wired to a common physical wake button utilizing `Ext0` hardware interrupts to simultaneously wake the system.
*   **Fuel Gauge:** ESP32-B communicates with a MAX1704x Fuel Gauge IC via the I2C bus to accurately monitor the State of Charge (SOC) algorithmically, providing the user with battery telemetry on the OLED.

## 2. Electronic Hardware & Custom PCB Design
To ensure signal integrity, physical durability, and a compact form factor suitable for a handheld mouse, the hardware architecture was transitioned from a breadboard prototype to a custom-designed PCB (Designed in KiCad).

### 2.1. Carrier Board Architecture
Rather than soldering surface-mount microcontrollers directly, the custom PCB was designed as a "carrier board." Two sets of 15-pin female headers (`Conn_01x15`) secure the dual ESP32 development modules. 
*   **Thermal Management:** Elevating the ESP32s slightly off the main PCB allows for better heat dissipation during intensive AI inference.
*   **Maintainability:** ESP32s can be easily un-slotted and replaced without desoldering.

### 2.2. Sensor and Peripheral Breakouts
*   **I2C Communication Bus:** Dedicated 4-pin headers were routed for the MPU6050 IMU, MAX1704x Fuel Gauge, and SSD1306 OLED Display. Pull-up resistors were calculated to ensure stable data transmission at 400kHz fast-mode speeds (`Wire.setClock(400000)`).
*   **Optical Sensor Integration:** Headers align the PMW3610 optical sensor precisely with the bottom of the enclosure for accurate surface tracking.

### 2.3. Human-Machine Interface (HMI) and Mechanical Constraints
Integrating tactile switches required a careful balance between PCB compactness and ergonomic accessibility.
*   **On-Board Integration (Scroll Wheel):** Only one tactile push button (PB1) was soldered directly onto the PCB. This sits precisely beneath the mechanical scroll wheel assembly, keeping it hidden.
*   **Off-Board Ergonomic Placement:** The remaining functional buttons (Left/Right Click, Mode Toggle) were connected to the PCB via flexible flying wires instead of being soldered directly. 
    *   *Constraint 1 (Footprint):* Removing switches from the main PCB layer reduced the board's footprint to fit within the constrained internal volume.
    *   *Constraint 2 (Actuation Tolerance):* If buttons were flat on the PCB, there would be a massive vertical gap between the switch actuator and the curved upper shell of the enclosure. Flying wires allowed the switches to be mounted directly against the inner top surface of the PLA+ casing, ensuring natural ergonomic actuation without complex plastic plungers.

### 2.4. Mechanical Layout
*   **Mounting Alignment:** Precision mounting holes (`MountingHole_3.2mm_M3`) align directly with internal standoffs in the Fusion 360 3D-printed enclosure, ensuring zero movement during aggressive air-mouse gestures.

## 3. Inertial Navigation & Orientation Processing (MPU6050)
*   **Hardware over Software:** Instead of using CPU-heavy software sensor fusion algorithms (like Madgwick), the MPU6050’s internal **Digital Motion Processor (DMP)** was utilized.
*   **Data Extraction:** The DMP directly computes and outputs **Quaternions** and **Gravity Vectors**. `mpu.dmpGetLinearAccel()` is used to subtract gravity, yielding pure linear acceleration for the AI model.

## 4. Resolving Hardware Resource Contention (The FIFO State Machine)
*   **The Problem:** Both Space Mouse tracking and AI Gesture recording require access to the MPU6050's hardware FIFO buffer. Simultaneous reads caused a "FIFO Race Condition" leading to buffer overflows (`fifoCount >= 1024`) and system crashes.
*   **The Solution:** Implemented a **Centralized Single-Poll State Machine** with mutual exclusion. If the user records a gesture, `executeAIGestureInference()` takes *exclusive* control of draining the FIFO buffer. Otherwise, `pollMPU_Once()` reads the packet exactly once per loop and caches the Quaternion.

## 5. Artificial Intelligence Gesture Recognition Pipeline
*   **Framework:** Built using Edge Impulse (`five-gesture_v1_inferencing.h`).
*   **Feature Engineering:** Model inputs are a 6-axis fusion array (Linear Acceleration X,Y,Z and Gyroscope X,Y,Z).
*   **Debouncing Algorithm:** To eliminate false positives, a custom buffering algorithm (`process_logic`) requires multiple consecutive identical predictions in a 3-frame buffer before executing an action.
*   **Action Mapping:** Gestures (Circle, Forward, Left/Right, Up/Down) trigger BLE Keyboard macros (e.g., `GUI + Shift + S` for Snipping Tool).

## 6. Optical Surface Tracking (Pen Mode)
*   The PMW3610 optical sensor dictates state. If `isSensorOnSurface()` returns true, the state machine instantly switches to `MODE_PEN`. 
*   A lift-off timeout (`LIFT_TIMEOUT_MS = 150`) prevents jitter when momentarily lifting the pen.
*   Dynamic, on-the-fly DPI adjustment is handled via hardware button debouncing.

## 7. 3D Mechanical Enclosure (Fusion 360)
*(To be expanded)*
*   Iterative design: Version 1 (Bulky) -> Version 2 (Ergonomic improvements) -> Version 3 (Refined curves).
*   Material selection: Transitioned from Silk PLA (found to be too weak/brittle) to PLA+ for superior layer adhesion and impact resistance.

## 8. Host-Side Integration: 3D Software Plugin (Blender)
To bridge the gap between the ESP32 hardware and professional 3D CAD environments, a custom Python add-on was developed for Blender.
*   **Asynchronous UDP Communication:** The plugin spawns a background Daemon thread that listens for incoming UDP packets on port `12345`. This prevents the network polling from freezing Blender's main UI thread.
*   **Dynamic Interpolation (SLERP):** Raw quaternions are not mapped 1:1, which would cause jitter. The script utilizes Spherical Linear Interpolation (`slerp`) with a dynamic alpha. Small rotational deltas use a high-smoothing alpha (`0.2`), while large, fast movements use a snappy alpha (`0.6`) to maintain responsiveness.
*   **Dual Tare System (Zeroing Logic):**
    *   *Hard Tare:* A brutal reset that snaps the active 3D object to face the camera, completely zeroing out the rotational offset matrix.
    *   *Soft Tare:* Used when toggling between "Object Manipulation" and "Camera Viewport" modes. It calculates and caches an `obj_offset_quat`, ensuring that when the user switches back to rotating an object, it resumes from its exact last rotation rather than aggressively snapping back to center.
*   **Context-Aware Operation:** The script parses telemetry data (`M,0` vs `M,1`) to automatically put the listener to sleep when the device is used as a 2D Air Mouse, preventing background interference.
