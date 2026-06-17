# Multi-Functional Mouse: Comprehensive Feature Map

## 1. Core Architecture & Operating Modes
The Multi-Functional Mouse is a dynamically adapting input device that intelligently switches between continuous spatial input (Air/Space modes) and standard surface-based input (Pen/Stylus mode). It uses a hybrid sensor stack (MPU6050 IMU + PMW3610 Optical Sensor) to fulfill the roles of multiple specialized peripherals.

---

### 1.1 Pen Mode (Drawing & Stylus)
- **Automatic Trigger:** Engages automatically when the PMW3610 Optical Sensor detects it is placed on a surface (analyzing `REG_SQUAL > 5` surface quality or active optical motion).
- **Core Purpose:** Relative surface tracking for drawing, sketching, or general 2D desktop navigation.
- **LCD Display Text:** `"Pen Mode"` (Top-left persistent state).
- **Sub-Functions:**
  - **2D Tracking:** High-precision cursor movement replicating a standard relative mouse.
  - **Standard Clicks:** Physical Left and Right buttons act natively. Physical Scroll Wheel provides vertical page navigation.
  - **DPI Adjustment Sub-Mode:**
    - *Activation:* Pressing the **Master Toggle** while already in Pen Mode.
    - *Behavior:* Re-maps the physical Left/Right click buttons to manually increase (`+200`) or decrease (`-200`) the PMW3610 hardware resolution on the fly. DPI ranges from **200 (Min)** to **3200 (Max)**.
    - *LCD Overlay Response:* Momentarily displays large text center-screen: `"DPI Adjust ON"`, `"DPI: [Value]"`, and `"DPI Adjust OFF"` when the toggle is released/re-pressed.

---

### 1.2 Air Mouse Mode (2D Spatial Navigation)
- **Automatic Trigger:** The default operational mode when the device is lifted off a surface for longer than the 150ms timeout.
- **Core Purpose:** Allowing a presenter to freely walk around a room or auditorium with fully untethered cursor control.
- **LCD Display Text:** `"Air Mouse"`
- **Sub-Functions:**
  - **Spatial Cursor Tracking:** MPU6050 translates continuous wrist and hand orientation into X/Y desktop cursor movements mapped over BLE.
  - **Standard Clicks:** Standard Left/Right clicks and scroll wheel function optimally.
  - **Recalibration (Tare):** Dedicated hardware Tare button used to execute `mpu.resetFIFO()` to re-center the starting horizon of the cursor immediately, mitigating spatial drift during presentations.

---

### 1.3 Space Mouse Mode (3D CAD Control)
- **Manual Trigger:** Initiated via a **short press** of the **Master Toggle** button while the device is in the default Air Mouse Mode.
- **Core Purpose:** A specialized 3D 6-DOF (Degrees of Freedom) navigation tool tailored for 3D modeling software (e.g., Blender).
- **LCD Display Text:** `"Space Mouse"`
- **Sub-Functions:**
  - **Camera Pan:** Allows intuitive panning and translation of the viewport camera in 3D space by moving the physical device.
  - **Object Rotation:** Overrides standard 2D cursor mapping to allow realistic, 6-DOF rotation of 3D objects. Physically tilting the device realistically rotates the virtual 3D CAD model.
  - **Tare Reset (Re-centering):** Pressing the Tare button resets the object's rotational origin. For instance, if an object is rotated to the left, pressing Tare will set that new orientation as "forward," realigning it directly towards you.
  - **Low-Latency Wi-Fi UDP Broadcast:** 3D manipulation telemetry is continuously streamed from the sensor logic board (Brain) via internal UART up to the secondary connection board (Relay), which rapidly broadcasts the matrix data over a local Wi-Fi UDP socket (`255.255.255.255:12345`) directly to host software plugins.
- **Exit Condition:** Short pressing the Master Toggle reverts to standard Air Mouse Mode.

---

### 1.4 AI Gesture Mode (Operating System Shortcuts)
- **Manual Trigger:** Executed by a **long press** (>300ms) and hold of the **Master Toggle** button while lifted in Air Mode.
- **Core Purpose:** Seamlessly deploy physically mapped OS macros and commands without returning to a host laptop/keyboard.
- **LCD Display Text:** `"Recording Gesture"`
- **Sub-Functions:**
  - **Machine Learning Inference:** Physical shapes drawn in the air are sampled and fed into an Edge Impulse neural network (Fusion Model/IMU data).
  - **Embedded Actions:**
    - *Circle Drawing* -> Triggers Snipping Tool (`Win + Shift + S`).
    - *Forward Thrust* -> Triggers Windows Clipboard History (`Win + V`).
    - *Left-Right Swipe* -> Task Switching (`Alt + Tab`).
    - *Up-Down Swipe* -> Task View (`Win + Tab`).
    - *Idle Gesture* -> Actively recognized by the Edge Impulse network when the device is held relatively still, though currently unmapped to any specific system action. Ready for future assignment.
- **Exit Condition:** Releasing the button finalizes the recording and the device returns to the previously active Air/Space mode.

---

## 2. Dynamic Hardware Displays (SSD1306 OLED)
The device explicitly displays real-time UX states to keep users oriented without needing a software-based companion app.

### 2.1 Persistent Top Bar
- **Current Mode (Top-Left):** Relays `"WAITING..."`, `"Air Mouse"`, `"Pen Mode"`, `"Space Mouse"`, or `"Recording Gesture"`.
- **Battery & Charging Telemetry (Top-Right):** 
  - Retrieves SOC (State of Charge) from the MAX17043 I2C Fuel Gauge.
  - Reads `"Bat: XX%"` under standard discharge.
  - Advanced monitoring tracks current micro-voltage over a 5-second delta. If steady voltage increases or stabilizes >4.15V, it dynamically updates to `"Chg: XX%"` indicating active charging.
  - Failsafe displays `"Bat: --%"` if battery data links are unresponsive.

### 2.2 Transient Pop-up Overlays (Action Feedback)
Specialized actions generate large, central screen pop-ups that expire after 1.0 - 1.5 seconds:
- **System Boots:** `"System Ready..."`
- **Deep Sleep Request:** Holding the specialized physical Wake/Sleep button for >2 seconds prompts `"Shutting down..."` and cuts display power before entering ESP32 Deep Sleep.
- **DPI Setting Events:** Large central numbers explicitly confirming the PMW3610 DPI index scale.
- **Action Confirmations:** Large text displaying `"BTN"` macro actions instantly when fired. 

---

## 3. Communication Pipelines
To achieve minimal latency on multiple different protocols, the device utilizes a dual-processor architecture:
1. **Brain Node (Air Mouse):** Handles BLE (Bluetooth Low Energy) for continuous Pen Mode tracking and standard USB-HID Air Mouse functionality, processes Edge AI inference, and oversees exact physical motion math.
2. **Relay Node (Space Mouse):** Handles UART receipt from the Brain Node to manage the OLED User Interface, monitors battery state-of-charge, and commands local Wi-Fi to establish a UDP broadcast server exclusively for low-latency Space Mouse model telemetry.
