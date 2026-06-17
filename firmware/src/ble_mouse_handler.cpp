#include <Arduino.h>
#include <BleCombo.h> 
#include "ble_mouse_handler.h"
#include "config.h"
#include "button_handler.h"
#include "mpu_handler.h"

void initBLEMouse() {
  Keyboard.begin();
  Mouse.begin();
  delay(500);
}

void handleStandardMouseButtons() {
    if (!Keyboard.isConnected()) return;
    
    static unsigned long comboStartTime = 0;
    static bool comboHeldCommand = false;

    if (currentCombo) {
        if (!lastComboState) {
            comboStartTime = millis();
            comboHeldCommand = false;
            Mouse.release(MOUSE_LEFT);
            Mouse.release(MOUSE_RIGHT);
        } else if (millis() - comboStartTime > 400) {
            comboHeldCommand = true;
        }
    } else {
        if (lastComboState) {
            if (!comboHeldCommand) {
                Serial.println("!!! INSTANT RESCUE ACTIVATED (CALIBRATE) !!!");
                Serial2.print("UI:BTN:Calibrating...\n");
                calibrateAirMouse();
            }
        } else {
            if (currentLeftState && !lastLeftState) {
                Mouse.press(MOUSE_LEFT);
                Serial2.print("UI:BTN:Left Click\n");
            }
            else if (!currentLeftState && lastLeftState) Mouse.release(MOUSE_LEFT);
            
            if (currentRightState && !lastRightState) {
                Mouse.press(MOUSE_RIGHT);
                Serial2.print("UI:BTN:Right Click\n");
            }
            else if (!currentRightState && lastRightState) Mouse.release(MOUSE_RIGHT);
            
            if (isModePressed && !lastModeState) {
                Serial.println("!!! MODE BTN PRESSED (MIDDLE CLICK) !!!");
                Mouse.press(MOUSE_MIDDLE);
                Serial2.print("UI:BTN:Middle Click\n");
            }
            else if (!isModePressed && lastModeState) {
                Serial.println("!!! MODE BTN RELEASED (MIDDLE CLICK) !!!");
                Mouse.release(MOUSE_MIDDLE);
            }
        }
    }
}

void handleScrollWheel() {
    if (!Keyboard.isConnected()) return;

    static int lastEncoderCount = 0;
    int currentEncoder = encoderCount; // Atomic read
    int scrollDiff = currentEncoder - lastEncoderCount;
    lastEncoderCount = currentEncoder;

    if (!currentCombo && scrollDiff != 0) {
        Mouse.move(0, 0, scrollDiff); 
    }
}

void handleAirMouseMovement() {
    if (!Keyboard.isConnected()) return;

    int16_t ax, ay, az, gxRaw, gyRaw, gzRaw;
    mpu.getMotion6(&ax, &ay, &az, &gxRaw, &gyRaw, &gzRaw);

    float gx = gxRaw - gxOffset;
    float gy_val = gyRaw - gyOffset;

    float alpha = 0.2; 
    avgGx = (alpha * gx) + ((1.0 - alpha) * avgGx);
    avgGy = (alpha * gy_val) + ((1.0 - alpha) * avgGy);

    float moveX = (abs(avgGx) > SPEED_THRESHOLD * 100) ? avgGx / FAST_DIVIDER : avgGx / SLOW_DIVIDER;
    float moveY = (abs(avgGy) > SPEED_THRESHOLD * 100) ? -avgGy / FAST_DIVIDER : -avgGy / SLOW_DIVIDER;

    int finalX = (abs((int)moveX) < 1) ? 0 : (int)moveX;
    int finalY = (abs((int)moveY) < 1) ? 0 : (int)moveY;

    if (!currentCombo && (finalX != 0 || finalY != 0)) {
        Mouse.move(-finalX, -finalY, 0); 
    }
}

void handleSpaceMouseLogic(bool newDmpData) {
    if (currentCombo && !lastComboState) {
      Serial.println(">>> TARE TRIGGERED");
      Serial2.print("B,1\n");
      Serial2.print("UI:BTN:Tare\n");
    }
    
    if (isModePressed && !lastModeState) {
      Serial.println(">>> Mode Button Pressed");
      Serial2.print("B,2\n");
      Serial2.print("UI:BTN:Reset\n");
    }

    if (newDmpData) {
      // Quaternion 'q' is already populated by pollMPU_Once() — read from cached RAM
      Serial2.printf("Q,%.4f,%.4f,%.4f,%.4f\n", q.w, -q.y, -q.z, q.x);
    }
}
