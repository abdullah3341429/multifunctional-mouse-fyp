// #include <Arduino.h>
// #include <Wire.h>
// #include <MPU6050_6Axis_MotionApps20.h>
// #include <BLEDevice.h>
// #include <BLEServer.h>
// #include <BLEUtils.h>
// #include <BLE2902.h>

// MPU6050 mpu;

// #define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
// #define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// BLECharacteristic* pCharacteristic = NULL;

// // Button Pins
// const int leftButtonPin = 2;       // Left click (Air Mouse)
// const int rightButtonPin = 4;      // Right click (Air Mouse)
// const int modeTogglePin = 12;      // Air ↔ Space mode switch
// const int objCamTogglePin = 26;    // Object ↔ Camera (Space mode only)
// const int tareButtonPin = 27;      // Tare/Reset

// bool lastLeftState = false;
// bool lastRightState = false;
// bool lastModeToggleState = false;
// bool lastObjCamToggleState = false;
// bool lastTareState = false;

// // MPU state
// bool dmpReady = false;
// uint8_t fifoBuffer[64];
// Quaternion q;
// int16_t gxRaw, gyRaw, gzRaw;

// void setup() {
//   Serial.begin(115200);
//   delay(1000);
//   Serial.println("\n=== ESP32 Unified Space/Air Mouse ===");

//   // GPIO Setup
//   Wire.begin(21, 22);
//   Wire.setClock(400000);
  
//   pinMode(leftButtonPin, INPUT_PULLUP);
//   pinMode(rightButtonPin, INPUT_PULLUP);
//   pinMode(modeTogglePin, INPUT_PULLUP);
//   pinMode(objCamTogglePin, INPUT_PULLUP);
//   pinMode(tareButtonPin, INPUT_PULLUP);

//   // BLE Setup
//   BLEDevice::init("ESP32_ComboMouse");
//   BLEServer* pServer = BLEDevice::createServer();
//   BLEService *pService = pServer->createService(SERVICE_UUID);
  
//   pCharacteristic = pService->createCharacteristic(
//                       CHARACTERISTIC_UUID,
//                       BLECharacteristic::PROPERTY_NOTIFY
//                     );
//   pCharacteristic->addDescriptor(new BLE2902());
//   pService->start();
  
//   BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
//   pAdvertising->addServiceUUID(SERVICE_UUID);
//   pAdvertising->setScanResponse(true);
//   pAdvertising->start();

//   // MPU6050 Setup
//   mpu.initialize();
//   if (!mpu.testConnection()) {
//     Serial.println("MPU FAIL!");
//     while (1);
//   }
  
//   if (mpu.dmpInitialize() == 0) {
//     mpu.setXGyroOffset(220);
//     mpu.setYGyroOffset(76);
//     mpu.setZGyroOffset(-85);
//     mpu.setZAccelOffset(1788);
//     mpu.setDMPEnabled(true);
//     dmpReady = true;
//     Serial.println("DMP Ready!");
//   }

//   Serial.println("=== Ready! Waiting for connection ===");
// }

// void loop() {
//   // Read all buttons (active LOW with internal pullup)
//   bool leftPressed = !digitalRead(leftButtonPin);
//   bool rightPressed = !digitalRead(rightButtonPin);
//   bool modeTogglePressed = !digitalRead(modeTogglePin);
//   bool objCamTogglePressed = !digitalRead(objCamTogglePin);
//   bool tarePressed = !digitalRead(tareButtonPin);

//   // ---- Button 1: TARE (Pin 27) ----
//   if (tarePressed && !lastTareState) {
//     pCharacteristic->setValue("BTN,TARE,1");
//     pCharacteristic->notify();
//     Serial.println("Tare pressed");
//   }
//   lastTareState = tarePressed;

//   // ---- Button 2: Object/Camera Toggle (Pin 26) ----
//   if (objCamTogglePressed && !lastObjCamToggleState) {
//     pCharacteristic->setValue("BTN,OBJCAM,1");
//     pCharacteristic->notify();
//     Serial.println("Object/Camera toggle");
//   }
//   lastObjCamToggleState = objCamTogglePressed;

//   // ---- Button 3: Air/Space Mode Toggle (Pin 12) ----
//   if (modeTogglePressed && !lastModeToggleState) {
//     pCharacteristic->setValue("BTN,MODE,1");
//     pCharacteristic->notify();
//     Serial.println("Mode toggle");
//   }
//   lastModeToggleState = modeTogglePressed;

//   // ---- Button 4 & 5: Mouse Clicks (Pins 2 & 4) ----
//   if (leftPressed && !lastLeftState) {
//     pCharacteristic->setValue("BTN,LCLICK,1");
//     pCharacteristic->notify();
//   } else if (!leftPressed && lastLeftState) {
//     pCharacteristic->setValue("BTN,LCLICK,0");
//     pCharacteristic->notify();
//   }
//   lastLeftState = leftPressed;

//   if (rightPressed && !lastRightState) {
//     pCharacteristic->setValue("BTN,RCLICK,1");
//     pCharacteristic->notify();
//   } else if (!rightPressed && lastRightState) {
//     pCharacteristic->setValue("BTN,RCLICK,0");
//     pCharacteristic->notify();
//   }
//   lastRightState = rightPressed;

//   // ---- MPU Data ----
//   if (dmpReady && mpu.dmpGetCurrentFIFOPacket(fifoBuffer)) {
//     // Get quaternion
//     mpu.dmpGetQuaternion(&q, fifoBuffer);
    
//     // Get raw gyro for air mouse
//     mpu.getRotation(&gxRaw, &gyRaw, &gzRaw);

//     // Hardware remapping (your original mapping)
//     float q_w = q.w;
//     float q_x = -q.y;
//     float q_y = -q.z;
//     float q_z = q.x;

//     // Send data packet
//     char dataString[128];
//     snprintf(dataString, sizeof(dataString), 
//              "DATA,%.4f,%.4f,%.4f,%.4f,%d,%d,%d",
//              q_w, q_x, q_y, q_z,      // Quaternion
//              gxRaw, gyRaw, gzRaw);    // Raw gyro
    
//     pCharacteristic->setValue(dataString);
//     pCharacteristic->notify();
//   }

//   delay(15);  // ~60Hz
// }