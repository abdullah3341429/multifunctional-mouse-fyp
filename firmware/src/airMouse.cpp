// #include <Arduino.h>
// #include <Wire.h>
// #include "config.h"
// #include "mpu_handler.h"
// #include "button_handler.h"
// #include "ble_mouse_handler.h"
// #include "ai_gesture_handler.h"
// #include "pmw_handler.h"

// enum DeviceMode {
//   MODE_AIR,
//   MODE_PEN
// };

// DeviceMode currentMode = MODE_AIR;
// DeviceMode lastReportedMode = MODE_AIR;
// unsigned long lastSurfaceContactTime = 0;
// const unsigned long LIFT_TIMEOUT_MS = 150;

// bool isSpaceMouseActive = false;

// void setup() {
//   Serial.begin(115200);
//   Serial2.begin(115200, SERIAL_8N1, 16, 17); // TX=17, RX=16
//   delay(2000); 
//   Serial.println("\n--- BOOTING AIR MOUSE (BRAIN) ---");

//   initButtons();

//   Wire.begin(); 
//   Wire.setClock(400000);                                                    

//   initBLEMouse();
//   initMPU();
//   initAIGestures();
//   initPMW();

//   Serial2.print("UI:MODE:Air Mouse\n");
// }

// void loop() {
//   if (!dmpReady) return;

//   unsigned long currentMillis = millis();

//   // 1. READ ALL PINS INSTANTLY
//   readPinsInstantly();

//   // 2. READ PMW3610 OPTICAL SENSOR STATUS
//   byte motionStatus = readRegister(REG_MOTION);
//   bool isOpticalMotionActive = (motionStatus & 0x80) != 0;
//   bool isOnSurface = isSensorOnSurface();

//   // 3. STATE TRANSITION LOGIC (Air vs Pen)
//   if (isOnSurface || isOpticalMotionActive) {
//       currentMode = MODE_PEN;
//       lastSurfaceContactTime = currentMillis;
//   } else {
//       if (currentMode == MODE_PEN) {
//           if ((currentMillis - lastSurfaceContactTime) > LIFT_TIMEOUT_MS) {
//               currentMode = MODE_AIR;
//               isDpiModeActive = false; // Safety: exit DPI mode if we lift the pen
//           }
//       }
//   }

//   static unsigned long lastModeBroadcast = 0;
//   if (currentMode != lastReportedMode || currentMillis - lastModeBroadcast > 2000) {
//       lastReportedMode = currentMode;
//       lastModeBroadcast = currentMillis;
//       if (currentMode == MODE_PEN) {
//           Serial2.print("UI:MODE:Pen Mode\n");
//       } else {
//           if (isSpaceMouseActive) Serial2.print("UI:MODE:Space Mouse\n");
//           else Serial2.print("UI:MODE:Air Mouse\n");
//       }
//   }

//   // 4. AIR/SPACE MODE MASTER TOGGLE AND AI GESTURE
//   static unsigned long togglePressTime = 0;
//   static bool toggleHandled = false;
//   static unsigned long dpiDebounceTime = 0;

//   if (currentMode == MODE_PEN) {
//       if (isTogglePressed && !lastMasterToggleState && (currentMillis - dpiDebounceTime) > 50) {
//           dpiDebounceTime = currentMillis;
//           isDpiModeActive = !isDpiModeActive;
//           Serial.printf("\n>>> DPI Adjustment Mode: %s <<<\n", isDpiModeActive ? "ON" : "OFF");
          
//           if(isDpiModeActive) Serial2.print("UI:BTN:DPI Adjust ON\n");
//           else Serial2.print("UI:BTN:DPI Adjust OFF\n");
//       }
//   } else {
//       // MODE_AIR logic for GPIO 12/23
//       if (isTogglePressed) {
//           if (!lastMasterToggleState) {
//               togglePressTime = millis();
//               toggleHandled = false;
//           } else if (millis() - togglePressTime > 300 && !toggleHandled) {
//               Serial.println("\n>>> AI GESTURE RECORDING STARTED");
//               setAIGestureRecordingState(true);
//               Serial2.print("UI:MODE:Recording Gesture\n");
//               toggleHandled = true;
//           }
//       } else {
//           // Released
//           if (lastMasterToggleState) {
//               if (!toggleHandled) {
//                   // Short press: Toggle Space/Air modes
//                   isSpaceMouseActive = !isSpaceMouseActive; 
                  
//                   lastComboState = false;
//                   lastLeftState = false;
//                   lastRightState = false;
//                   lastModeState = false;
                  
//                   if (!isSpaceMouseActive) {
//                       Serial.println("\n>>> Switched to 2D AIR MOUSE");
//                       Serial2.print("M,0\n"); 
//                       Serial2.print("UI:MODE:Air Mouse\n");
//                   } else {
//                       Serial.println("\n>>> Switched to SPACE MOUSE");
//                       Serial2.print("M,1\n"); 
//                       Serial2.print("UI:MODE:Space Mouse\n");
//                       mpu.resetFIFO();
//                   }
//               } else {
//                   // Long press released
//                   Serial.println("\n>>> AI GESTURE RECORDING STOPPED");
//                   setAIGestureRecordingState(false);
                  
//                   if (isSpaceMouseActive) Serial2.print("UI:MODE:Space Mouse\n");
//                   else Serial2.print("UI:MODE:Air Mouse\n");
//               }
//           }
//       }
//   }

//   // 5. CENTRALIZED SINGLE-POLL STATE MACHINE
//   // Only ONE subsystem reads the hardware FIFO per loop iteration.
//   // This eradicates the FIFO race condition between AI and Space Mouse.
//   bool newDmpData = false;

//   // AI gets exclusive FIFO access when recording gestures
//   executeAIGestureInference();

//   // Main loop reads FIFO only when AI is NOT recording (mutual exclusion)
//   if (!isAIGestureRecording()) {
//       newDmpData = pollMPU_Once();
//   }

//   // 6. EXECUTION LOGIC PER MODE
//   switch(currentMode) {
//       case MODE_PEN:
//           if (isOpticalMotionActive) {
//               processPMWMovement();
//           }

//           if (isDpiModeActive) {
//              static unsigned long leftDebounce = 0;
//              static unsigned long rightDebounce = 0;

//              if (currentLeftState && !lastLeftState && (currentMillis - leftDebounce > 50)) {
//                  leftDebounce = currentMillis;
//                  if (currentDPI < 3200) {
//                      setDPI(currentDPI + 200);
//                      Serial2.printf("UI:DPI:%d\n", currentDPI);
//                  }
//                  else Serial.println(">>> DPI is already at Maximum (3200) <<<");
//              }
//              if (currentRightState && !lastRightState && (currentMillis - rightDebounce > 50)) {
//                  rightDebounce = currentMillis;
//                  if (currentDPI > 200) {
//                      setDPI(currentDPI - 200);
//                      Serial2.printf("UI:DPI:%d\n", currentDPI);
//                  }
//                  else Serial.println(">>> DPI is already at Minimum (200) <<<");
//              }
//           } else {
//              handleStandardMouseButtons();
//              handleScrollWheel();
//           }
//           break;

//       case MODE_AIR:
//           if (!isSpaceMouseActive) {
//              handleAirMouseMovement();
//              handleStandardMouseButtons();
//              handleScrollWheel();
//           } else {
//              handleSpaceMouseLogic(newDmpData);
//           }
//           break;
//   }

//   // 7. UPDATE BUTTON STATES
//   updateButtonStates();
//   delay(4);
// }