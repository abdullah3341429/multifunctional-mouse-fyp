# Multi-Functional Portable Mouse (Proof of Concept)

## 📌 Introduction
The Multi-Functional Mouse is a robust, cost-effective, and highly portable hardware Proof of Concept (POC) designed to seamlessly bridge the gap between a standard mouse, a presenter clicker, a 3D space mouse, and a drawing stylus. By integrating advanced motion processing (MPU6050 IMU) and high-precision optical tracking (PMW3610) with a dual-core ESP32 microcontroller architecture, this single device seamlessly manages continuous sensor polling, neural network inference, and concurrent BLE and Wi-Fi communications without performance bottlenecks, adapting completely to a user's workflow geometry.

---

## 🛑 The Problem Statement
In professional, educational, and creative workflows, users are constantly hindered by restrictive or highly expensive specialized input devices:

1. **Tethered Presentations:** Instructors and presenters are often tethered to their laptops to navigate slides or interact with the screen. Basic clickers exist, but they lack responsive screen control and advanced gesture support for system-wide navigation.
2. **Expensive 3D Modeling (CAD) Hardware:** Standard mice and keyboards are clunky for 3D navigation (relying on complex shortcuts or intrusive on-screen view-cubes). While dedicated "Space Mice" exist and provide excellent 6-DOF control, they are notoriously expensive and immobile, cluttering the desk and presenting poorly on the go.
3. **Lack of Portable Drawing Capabilities:** Users wishing to sketch concepts or annotate intuitively often require a specialized graphics tablet or a costly touch screen display. 

---

## 💡 The Solution
Our POC offers a highly portable, cost-effective alternative to purchasing multiple specialized peripherals. It is a single, unified device that changes modes based on the user's contextual needs—transforming from an air pointer and gesture controller to an optical stylus, and further into an intelligent 3D navigational space mouse.

---

## ⚙️ Core Features & Capabilities

### 1. Air Mouse Mode
- **What it is:** A dynamic spatial pointer designed for presentations and untethered cursor control.
- **How it functions:** By utilizing the MPU6050, the device acts as a continuous spatial tracker. It tracks wrist and hand movements in the air to directly control the on-screen cursor.
- **Impact:** Allows a presenter to freely walk the room without needing to return to their laptop, providing pure, intuitive spatial cursor control.

### 2. Gesture Mode 
- **What it is:** An integrated AI-driven gesture recognition system allowing for quick, system-wide shortcuts without needing a keyboard.
- **How it functions:** The MPU6050 captures specific hand movements which are processed via an Edge Impulse neural network (Fusion model) to trigger system shortcuts. To mitigate false positives in dynamic environments, a consecutive temporal validation algorithm was implemented, achieving a robust 95% classification accuracy during real-world testing with an on-device inference execution time of ~10 ms. The mapped AI gestures are:
  - **Circle Motion:** Triggers the Snipping Tool (`Win + Shift + S`) for quick screenshots.
  - **Forward Thrust:** Opens the Windows Clipboard History (`Win + V`).
  - **Left-Right Swipe:** Triggers Task Switching (`Alt + Tab`) to cycle between open windows.
  - **Up-Down Swipe:** Triggers Task View (`Win + Tab`) for a bird's-eye view of workspaces.
- **Impact:** Supercharges the presenter or user experience by offering physical macros that bring up critical operating system features without returning to the keyboard. Furthermore, concurrent Wi-Fi and BLE connections enable near-instantaneous latency when switching between operational modes.

### 3. Drawing (Stylus) Mode
- **What it is:** A versatile drawing interface that allows users to sketch on flat surfaces as they would with a touch screen or graphic stylus.
- **How it functions:** Driven by the PMW3610 optical sensor, the user can hold the device like a pen to draw. During testing, the optical sensor provided accurate tracking on standard surfaces (where normal mice are used), utilizing a programmable tracking resolution ranging from 200 to 3200 DPI.
- **Important Limitations:** This module operates strictly as a **relative stylus**, meaning the mapping of movements to the screen is relative (just like a standard mouse) rather than an absolute 1:1 mapping (like a dedicated graphics tablet). Moreover, it relies entirely on the PMW3610 sensor, so the physical surface must be capable of being optically registered.

### 4. Space Mouse (3D CAD) Mode
- **What it is:** An emulation of an expensive 3D CAD space controller for intuitive object and scene manipulation.
- **How it functions:** Leveraging the MPU6050, the device performs specialized 3D space transformations without touching standard UI widgets:
  - **Camera Pan:** Intuitively look around the 3D scene.
  - **Object Rotation:** Rotate the 3D object directly without moving the camera. For example, physically tilting the device shows the under-side of the virtual 3D model in real-time, mapping physical rotation accurately to digital orientation.
- **Limitations:** Due to specific API requirements, this Space Mouse emulation operates over Wi-Fi and is currently only implemented and validated for **Blender**. 

### 5. Auxiliary Hardware & Interface Features
To ensure the device is completely versatile for day-to-day use, the hardware is housed in a custom-designed ergonomic enclosure (validated by testers as easy to grip and highly portable), and includes:
- **LCD Display Screen:** Provides real-time visual feedback for the user (e.g., active mode, battery, connectivity).
- **Standard Peripherals:** Fully functional physical Scroll Wheel, Left Click, and Right Click buttons.
- **Tare Button:** A dedicated button used to quickly recalibrate and reset the MPU6050’s orientation baseline on the fly.
- **Fast Connectivity:** Supports reliable wireless **Bluetooth Low Energy (BLE)** to ensure uninterrupted, portable use.

---

## 🚀 Conclusion
By synergizing 6-DOF motion processing and optical surface tracking on a distributed dual-core architecture, this research demonstrates the technical viability of a low-latency, multi-modal unified peripheral. It proves that intelligently integrating these sensors on a unified hardware platform can effectively consolidate the capabilities of multiple specialized input devices into a single portable solution.
