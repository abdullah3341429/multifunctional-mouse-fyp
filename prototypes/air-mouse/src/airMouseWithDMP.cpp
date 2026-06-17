// #include <Arduino.h>
// #include <Wire.h>
// #include <I2Cdev.h>
// #include <MPU6050.h>
// #include <BleMouse.h>

// // --- Config ---
// #define LEFT_BTN_PIN 2
// #define RIGHT_BTN_PIN 4
// #define INTERRUPT_PIN 18

// // Sensitivity 
// #define SLOW_DIVIDER 1200.0
// #define FAST_DIVIDER 600.0
// #define SPEED_THRESHOLD 15.0 

// // --- Function Prototypes ---
// void performCalibration();
// void checkResetCombo();
// void processButtons();

// MPU6050 mpu;
// BleMouse bleMouse("AirMouse Pro", "ESP32", 100);

// // --- State Variables ---
// int oldLeftState = HIGH; // HIGH because buttons are grounded (Active-Low)
// int oldRightState = HIGH;
// float gxOffset = 0, gyOffset = 0, gzOffset = 0;
// float avgGx = 0, avgGy = 0;

// // --- Interrupt Routine ---
// volatile bool dataReady = false;
// void IRAM_ATTR mpuDataReadyISR() {
//     dataReady = true;
// }

// void setup() {
//   Serial.begin(115200);

//   Wire.begin(21, 22);
//   Wire.setClock(400000); 
  
//   pinMode(LEFT_BTN_PIN, INPUT_PULLUP);
//   pinMode(RIGHT_BTN_PIN, INPUT_PULLUP);
//   pinMode(INTERRUPT_PIN, INPUT_PULLDOWN);

//   Serial.println("Starting up...");
//   mpu.initialize();
  
//   if (!mpu.testConnection()) {
//     Serial.println("MPU6050 connection failed! Check wiring.");
//   }

//   // Enable the native Data Ready Interrupt
//   mpu.setIntDataReadyEnabled(true);
//   attachInterrupt(digitalPinToInterrupt(INTERRUPT_PIN), mpuDataReadyISR, RISING);

//   // Initial Startup
//   performCalibration();

//   bleMouse.begin();
//   Serial.println("Bluetooth started.");
// }

// void loop() {
//   checkResetCombo();

//   if (bleMouse.isConnected()) {
    
//     // Only read and calculate when Pin 18 fires the interrupt
//     if (dataReady) {
//       dataReady = false; // Reset flag immediately
      
//       // 1. Read Raw Data
//       int16_t ax, ay, az, gxRaw, gyRaw, gzRaw;
//       mpu.getMotion6(&ax, &ay, &az, &gxRaw, &gyRaw, &gzRaw);

//       // 2. Apply Calibration
//       float gx = gxRaw - gxOffset;
//       float gy = gyRaw - gyOffset;

//       // 3. Smoothing
//       float alpha = 0.2; 
//       avgGx = (alpha * gx) + ((1.0 - alpha) * avgGx);
//       avgGy = (alpha * gy) + ((1.0 - alpha) * avgGy);

//       // 4. Adaptive Sensitivity
//       float moveX = 0;
//       float moveY = 0;

//       // Logic for X (Vertical Axis)
//       if (abs(avgGx) > SPEED_THRESHOLD * 100) moveX = avgGx / FAST_DIVIDER; 
//       else moveX = avgGx / SLOW_DIVIDER;

//       // Logic for Y (Horizontal Axis)
//       if (abs(avgGy) > SPEED_THRESHOLD * 100) moveY = -avgGy / FAST_DIVIDER; 
//       else moveY = -avgGy / SLOW_DIVIDER;

//       // 5. Deadzone & Final Move
//       int finalX = (int)moveX;
//       int finalY = (int)moveY;

//       if (abs(finalX) < 1) finalX = 0;
//       if (abs(finalY) < 1) finalY = 0;

//       if (finalX != 0 || finalY != 0) {
//         bleMouse.move(-finalX, -finalY);
//       }
//     }
//   }
  
//   // 6. Button Logic
//   processButtons();
// }

// // --- Flipped Logic for Grounded (Active-Low) Buttons ---
// void processButtons() {
//   int currentLeftState = digitalRead(LEFT_BTN_PIN);
//   int currentRightState = digitalRead(RIGHT_BTN_PIN);

//   if (currentLeftState == LOW && oldLeftState == HIGH) bleMouse.press(MOUSE_LEFT);
//   else if (currentLeftState == HIGH && oldLeftState == LOW) bleMouse.release(MOUSE_LEFT);
  
//   if (currentRightState == LOW && oldRightState == HIGH) bleMouse.press(MOUSE_RIGHT);
//   else if (currentRightState == HIGH && oldRightState == LOW) bleMouse.release(MOUSE_RIGHT);
  
//   oldLeftState = currentLeftState;
//   oldRightState = currentRightState;
// }

// // --- Instant Left+Right Press (Both Grounded/LOW) ---
// void checkResetCombo() {
//   int left = digitalRead(LEFT_BTN_PIN);
//   int right = digitalRead(RIGHT_BTN_PIN);

//   if (left == LOW && right == LOW) {
//     Serial.println("!!! INSTANT RESCUE MODE ACTIVATED !!!");
    
//     bleMouse.release(MOUSE_LEFT);
//     bleMouse.release(MOUSE_RIGHT);
    
//     oldLeftState = HIGH;
//     oldRightState = HIGH;
    
//     performCalibration(); 
    
//     delay(400); 
//   }
// }

// void performCalibration() {
//   Serial.println("Calibrating... KEEP STILL!");
//   delay(500); 

//   avgGx = 0; 
//   avgGy = 0;

//   long gxSum = 0, gySum = 0;
//   int numReadings = 500;
  
//   for (int i = 0; i < numReadings; i++) {
//     int16_t ax, ay, az, gx, gy, gz;
//     mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
//     gxSum += gx;
//     gySum += gy;
//     delay(2);
//   }
  
//   gxOffset = gxSum / (float)numReadings;
//   gyOffset = gySum / (float)numReadings;
  
//   dataReady = false; // Clear any pending interrupt triggers from during calibration
//   Serial.println("Sensor Rescued & Recalibrated.");
// }