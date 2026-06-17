# Multi-Functional Portable Mouse 🖱️

> A single ESP32-powered device that replaces an **air mouse**, a **gesture controller**, an **optical drawing stylus**, and a **3D CAD space mouse** — built as a Final Year Project (FYP) proof-of-concept.

![Platform](https://img.shields.io/badge/Platform-ESP32-000000?logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Framework-Arduino%20%2F%20PlatformIO-orange?logo=platformio&logoColor=white)
![Language](https://img.shields.io/badge/Language-C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![TinyML](https://img.shields.io/badge/TinyML-Edge%20Impulse-3848A6)
![License](https://img.shields.io/badge/License-MIT-green.svg)

---

## 📌 Overview

Professional, educational, and creative workflows are fragmented across expensive, single-purpose input devices — clickers, graphics tablets, and 3D "space mice". This project consolidates four of those interaction paradigms into **one portable, low-cost device**.

It fuses a **6-axis IMU (MPU6050)** and a **high-precision optical sensor (PMW3610)** on a **dual-core ESP32**, which concurrently handles continuous sensor polling, on-device neural-network inference, and simultaneous **BLE + Wi-Fi** communication — switching modes based on the user's context.

## ✨ Key Results

| Metric | Result |
|---|---|
| 🧠 Gesture classification accuracy | **95%** (real-world testing) |
| ⚡ On-device inference time | **~10 ms** |
| 🔀 Mode-switching latency (BLE ↔ Wi-Fi) | **~10 ms** |
| 🎯 Optical tracking resolution | **200 – 3200 DPI** |
| 🧩 Interaction modes in one device | **4** |

## 🧭 The Four Modes

| Mode | Sensor | What it does |
|---|---|---|
| 🪄 **Air Mouse** | MPU6050 (IMU) | Untethered spatial cursor control — point at the screen from across the room |
| 🤖 **AI Gesture** | MPU6050 + TinyML | Hand gestures trigger OS shortcuts (snip, clipboard, Alt-Tab, Task View) |
| ✏️ **Drawing Stylus** | PMW3610 (optical) | Hold like a pen and sketch on any trackable surface |
| 🧊 **3D Space Mouse** | MPU6050 + Wi-Fi | 6-DOF camera/object manipulation in Blender |

The AI gestures map physical motions to system actions:
- **Circle** → Snipping Tool (`Win+Shift+S`)
- **Forward thrust** → Clipboard History (`Win+V`)
- **Left–right swipe** → Task Switch (`Alt+Tab`)
- **Up–down swipe** → Task View (`Win+Tab`)

A **consecutive temporal validation** algorithm filters false positives from noisy IMU data, which is what pushes real-world accuracy to 95%.

## 🏗️ System Architecture

The firmware runs a distributed, dual-core design so sensor polling and inference never block wireless I/O.

![System Architecture](docs/diagrams/system_architecture.png)

**Firmware modules** (`firmware/src/`):

| Module | Responsibility |
|---|---|
| `mpu_handler` | MPU6050 IMU init + DMP quaternion/motion polling |
| `pmw_handler` | PMW3610 optical sensor SPI driver + DPI control |
| `ai_gesture_handler` | Edge Impulse fusion model inference + temporal validation |
| `ble_mouse_handler` | BLE HID mouse/keyboard reports |
| `button_handler` | Physical buttons, scroll encoder, mode/tare toggles |
| `airMouse` / `spaceMouse` | Per-mode motion-to-pointer mapping |
| `config.h` | Central pin map + sensitivity tuning |

## 🔩 Hardware

| Component | Role |
|---|---|
| ESP32-WROOM (`upesy_wroom`) | Dual-core MCU |
| MPU6050 | 6-axis IMU (air mouse, gestures, space mouse) |
| PMW3610 | Optical motion sensor (stylus mode) |
| SSD1306 OLED | On-device status/mode display |
| MAX1704x | Battery fuel gauge |
| TP4056 | Li-ion charging |
| Buttons + scroll encoder | Left/right click, scroll, mode & tare |

A custom ergonomic enclosure and PCB were designed for the build:

<p align="center">
  <img src="docs/diagrams/enclosure_assembly.png" width="45%" alt="Enclosure CAD">
  <img src="docs/diagrams/pcb_schematic.png" width="45%" alt="PCB schematic">
</p>

## 📈 Testing & Validation

Reproducible test harnesses and raw result plots live in [`testing/`](testing/):

- `fyp_testing_suite.py` — automated test runner
- `generate_results.py` — plot/figure generation
- `testing/results/` — IMU drift and optical-surface tracking measurements

<p align="center">
  <img src="docs/diagrams/ai_gesture_cm.png" width="45%" alt="Gesture confusion matrix (95%)">
  <img src="docs/diagrams/imu_drift_plot.png" width="45%" alt="IMU drift analysis">
</p>

## 🚀 Build & Flash

This is a [PlatformIO](https://platformio.org/) project.

```bash
# from the firmware/ directory
pio run                 # build
pio run --target upload # flash to the ESP32
pio device monitor      # serial monitor @ 115200
```

> **Wi-Fi setup:** Space-mouse mode talks to Blender over Wi-Fi. SSID/password are placeholders (`YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`) — set your own credentials before flashing. The project also bundles WiFiManager for captive-portal provisioning.

## 📁 Repository Structure

```
multifunctional-mouse-fyp/
├── firmware/        Integrated 4-in-1 firmware (the final product)
│   ├── src/         Modular handlers (IMU, optical, gesture, BLE, buttons)
│   ├── lib/         Vendored libs incl. the Edge Impulse gesture model
│   └── datasheets/  Sensor reference docs
├── prototypes/      Standalone iterations that led to the final build
├── docs/            Project overview, feature map, diagrams
├── testing/         Test harnesses + result plots
└── media/           Demo screenshots + 3D model
```

See [`prototypes/README.md`](prototypes/README.md) for the development journey, and [`docs/Project_Overview.md`](docs/Project_Overview.md) for the full design write-up.

## 🔗 Related

- 🧠 **Gesture recognition (TinyML) deep-dive** → [`gesture-recognition-tinyml`](https://github.com/abdullah3341429/gesture-recognition-tinyml) — the Edge Impulse training, model, and on-device classification in isolation.

## 👤 Author

**Abdullah Irshad** — Final Year Project
<!-- TODO: add team members, supervisor, and university if you'd like to credit them -->

## 📄 License

This project's original source is released under the [MIT License](LICENSE).
Third-party libraries under `firmware/lib/` (Edge Impulse SDK, ESP32-BLE-Combo, etc.) retain their respective upstream licenses.
