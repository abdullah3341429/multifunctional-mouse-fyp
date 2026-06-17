# Prototypes — the development journey

Before the four modes were unified into a single firmware (see [`../firmware/`](../firmware/)), each capability was built and validated as its own standalone PlatformIO sketch. These are kept here as **source-only** iterations to document how the final device came together.

> ℹ️ To keep the repository lean, the large vendored Edge Impulse model (~23 MB) is **not** duplicated in each prototype — it lives once in [`../firmware/lib/`](../firmware/lib/). Prototypes that reference it won't build standalone without re-adding the model export, but their source shows the per-mode logic clearly.

| Prototype | Sensor(s) | What it proved |
|---|---|---|
| [`air-mouse/`](air-mouse/) | MPU6050 | IMU-driven spatial cursor control with button support and DMP-based orientation |
| [`pen-mouse/`](pen-mouse/) | PMW3610 | Optical "hold-like-a-pen" stylus tracking on flat surfaces |
| [`space-mouse/`](space-mouse/) | MPU6050 + Wi-Fi | 6-DOF camera/object control streamed to Blender |
| [`space-air-mouse/`](space-air-mouse/) | MPU6050 + Wi-Fi | Combined air-mouse + space-mouse with on-device gesture inference |
| [`oled-interface/`](oled-interface/) | SSD1306 | On-device status/mode display UI |
| [`battery-monitor/`](battery-monitor/) | MAX1704x | Battery fuel-gauge / percentage monitoring |

Each folder is an independent PlatformIO project (`platformio.ini` + `src/`).
