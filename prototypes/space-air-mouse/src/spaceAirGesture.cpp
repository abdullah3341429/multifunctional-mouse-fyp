// /* Includes ---------------------------------------------------------------- */
// #include <Arduino.h>
// #include <Wire.h>
// #include <MPU6050_6Axis_MotionApps20.h>
// #include <BleCombo.h> 
// #include <WiFi.h>
// #include <WiFiUdp.h>


// #include <five-gesture_v1_inferencing.h> 
// #include "esp_task_wdt.h"

// // ==========================================
// // USER CONFIGURATION
// // ==========================================
// const char* ssid = "YOUR_WIFI_SSID";         
// const char* password = "YOUR_WIFI_PASSWORD"; 
// const char* targetIP = "255.255.255.255";        
// const int udpPort = 12345;                   

// // ---- PINS ----
// #define LEFT_BTN_PIN 2
// #define RIGHT_BTN_PIN 4
// const int modeButtonPin = 25;
// const int masterTogglePin = 12;      
// const int INTERRUPT_PIN = 18;        

// // ---- AIR MOUSE CONFIG ----
// #define SLOW_DIVIDER 100.0
// #define FAST_DIVIDER 700.0
// #define SPEED_THRESHOLD 115.0 

// // ---- STATE VARIABLES ----
// bool isSpaceMode = false; 

// // Button Hold/Press Logic Variables
// bool lastMasterToggleState = false;
// unsigned long masterBtnPressTime = 0;
// bool isMasterPressing = false;
// bool isMasterHolding = false;
// const unsigned long HOLD_DELAY = 250; 

// // Shared Button States
// bool lastModeState = false;
// bool lastLeftState = false;
// bool lastRightState = false;
// bool lastComboState = false;

// // Air Mouse Variables
// float gxOffset = 0, gyOffset = 0, gzOffset = 0;
// float avgGx = 0, avgGy = 0;

// // ---- DMP & SENSOR VARIABLES ----
// MPU6050 mpu;
// WiFiUDP udp;
// bool dmpReady = false;
// uint8_t MPUIntStatus;
// uint16_t packetSize;
// uint8_t fifoBuffer[64];

// Quaternion q;
// VectorInt16 aa;
// VectorInt16 gy;
// VectorInt16 aaReal;
// VectorFloat gravity;

// volatile bool MPUInterrupt = false;
// void DMPDataReady() {
//     MPUInterrupt = true;
// }

// // --- EDGE IMPULSE GLOBALS ---
// #define N_SENSORS 7 
// static const bool debug_nn = false;
// static float data[N_SENSORS];
// static int8_t fusion_sensors[N_SENSORS];
// static int fusion_ix = 0;

// int label_buffer[3] = {-1, -1, -1}; 
// int buffer_count = 0;              
// int CIRCLE_INDEX = 0;              
// int IDLE_INDEX = 2;

// // Forward declarations
// float ei_get_sign(float number);
// static bool ei_connect_fusion_list(const char *input_list);
// bool init_IMU(void);
// bool init_ADC(void);
// uint8_t poll_IMU(void);
// uint8_t poll_ADC(void);
// int run_inference_and_get_max();
// void process_logic(int new_reading);
// void execute_gesture_action(int gesture_index);

// typedef struct{
//     const char *name;
//     float *value;
//     uint8_t (*poll_sensor)(void);
//     bool (*init_sensor)(void);
//     int8_t status;
// } eiSensors;

// eiSensors sensors[] = {
//     "ax", &data[0], &poll_IMU, &init_IMU, -1,
//     "ay", &data[1], &poll_IMU, &init_IMU, -1,
//     "az", &data[2], &poll_IMU, &init_IMU, -1,
//     "gx", &data[3], &poll_IMU, &init_IMU, -1,
//     "gy", &data[4], &poll_IMU, &init_IMU, -1,
//     "gz", &data[5], &poll_IMU, &init_IMU, -1,
//     "adc", &data[6], &poll_ADC, &init_ADC, -1,
// };
// #include <BLEDevice.h> // Required for deinit

// // ==========================================
// // DYNAMIC WI-FI & BLE FUNCTIONS (SRAM SAVERS)
// // ==========================================

// void startBLE() {
//     if (!BLEDevice::getInitialized()) {
//         Serial.println("Starting BLE...");
//         Keyboard.begin();
//         Mouse.begin();
//     }
// }

// void stopBLE() {
//     if (BLEDevice::getInitialized()) {
//          Serial.println("Stopping BLE to free SRAM...");
//          BLEDevice::deinit(true); // Aggressive de-init to free RAM
//     }
// }

// void startWiFi() {
//     if (WiFi.status() == WL_CONNECTED) return;
//     Serial.println("Starting Wi-Fi...");
    
//     WiFi.mode(WIFI_STA); // Re-allocates the Wi-Fi driver memory
//     WiFi.begin(ssid, password);
    
//     // Non-blocking wait to prevent freezing
//     int attempts = 0;
//     while (WiFi.status() != WL_CONNECTED && attempts < 20) {
//         delay(100);
//         Serial.print(".");
//         attempts++;
//     }
//     if (WiFi.status() == WL_CONNECTED) {
//         Serial.println("\nWi-Fi Connected!");
//     } else {
//         Serial.println("\nWi-Fi Connection Timeout.");
//     }
// }

// void stopWiFi() {
//     Serial.println("Stopping Wi-Fi to free SRAM...");
//     WiFi.disconnect(true, true); // true, true = aggressively disconnect and clear AP cache
//     delay(50); 
//     WiFi.mode(WIFI_OFF); // Completely de-initializes the Wi-Fi driver, freeing the heap
//     delay(50); // Give the ESP32 a moment to finish wiping the memory
// }

// void sendUdpMessage(const char* msg) {
//   if (isSpaceMode && WiFi.status() == WL_CONNECTED) {
//     udp.beginPacket(targetIP, udpPort);
//     udp.print(msg);
//     udp.endPacket();
//   }
// }

// // ==========================================

// void calibrateAirMouse() {
//   Serial.println("Calibrating Air Mouse...");
//   avgGx = 0; avgGy = 0;
//   delay(500); 

//   long gxSum = 0, gySum = 0;
//   int numReadings = 500;
  
//   for (int i = 0; i < numReadings; i++) {
//     int16_t ax, ay, az, gxRaw, gyRaw, gzRaw;
//     mpu.getMotion6(&ax, &ay, &az, &gxRaw, &gyRaw, &gzRaw);
//     gxSum += gxRaw;
//     gySum += gyRaw;
//     delay(2);
//   }
  
//   gxOffset = gxSum / (float)numReadings;
//   gyOffset = gySum / (float)numReadings;
//   if (dmpReady) mpu.resetFIFO(); 
// }

// void setup() {
//   Serial.begin(115200);
//   delay(1000); 

//   pinMode(LEFT_BTN_PIN, INPUT_PULLUP);
//   pinMode(RIGHT_BTN_PIN, INPUT_PULLUP);
//   pinMode(modeButtonPin, INPUT_PULLUP);
//   pinMode(masterTogglePin, INPUT_PULLUP);
//   pinMode(INTERRUPT_PIN, INPUT); 

//   Wire.begin(); 
//   Wire.setClock(400000); 

//   // Start with Wi-Fi OFF to save memory for AI & BLE
//   WiFi.mode(WIFI_OFF);
  
//   Keyboard.begin();
//   Mouse.begin();
//   delay(500);

//   Serial.println("Initializing MPU6050 & DMP...");
//   mpu.initialize();
//   if (!mpu.testConnection()) {
//     Serial.println("ERROR: MPU connection failed!");
//     while (1); 
//   }

//   calibrateAirMouse();

//   uint8_t devStatus = mpu.dmpInitialize();
//   mpu.setXGyroOffset(220);
//   mpu.setYGyroOffset(76);
//   mpu.setZGyroOffset(-85);
//   mpu.setZAccelOffset(1788);

//   if (devStatus == 0) {
//     mpu.setDMPEnabled(true);
//     attachInterrupt(digitalPinToInterrupt(INTERRUPT_PIN), DMPDataReady, RISING);
//     dmpReady = true;
//     packetSize = mpu.dmpGetFIFOPacketSize();
//     Serial.println("DMP Ready!");
//   }

//   if(ei_connect_fusion_list(EI_CLASSIFIER_FUSION_AXES_STRING) == false) {
//       Serial.println("ERR: Edge Impulse sensor list error");
//   }
//   for(int i = 0; i < fusion_ix; i++) {
//       sensors[fusion_sensors[i]].status = 1; 
//   }
// }

// void loop() {
//   // ---- 1. MASTER TOGGLE & GESTURE HOLD LOGIC ----
//   bool currentMasterBtn = !digitalRead(masterTogglePin);
  
//   if (currentMasterBtn && !lastMasterToggleState) {
//     masterBtnPressTime = millis();
//     isMasterPressing = true;
//     isMasterHolding = false;
//   }
  
//   if (!currentMasterBtn && lastMasterToggleState) {
//     isMasterPressing = false;
    
//     if (!isMasterHolding) {
//       isSpaceMode = !isSpaceMode; 
//       lastComboState = false; lastLeftState = false; lastRightState = false;
      
//       if (isSpaceMode) {
//         Serial.println("\n>>> Switched to SPACE MOUSE");
//         stopBLE();   // 1. Kill BLE first
//         startWiFi(); // 2. Turn ON Wi-Fi dynamically
//         sendUdpMessage("M,1\n");
//       } else {
//         Serial.println("\n>>> Switched to 2D AIR MOUSE");
//         stopWiFi();  // 1. Kill Wi-Fi first
//         startBLE();  // 2. Start BLE
//         calibrateAirMouse(); 
//       }
//       mpu.resetFIFO();
//     }
//     isMasterHolding = false; 
//   }

//   if (isMasterPressing && (millis() - masterBtnPressTime > HOLD_DELAY)) {
//     if (!isMasterHolding) {
//       isMasterHolding = true; 
//       Serial.println("\n>>> AI GESTURE MODE ACTIVATED (Holding)");
//       // Wi-Fi is guaranteed to be OFF here if triggered from Air Mouse mode
//       mpu.resetFIFO(); 
//     }
//   }
  
//   lastMasterToggleState = currentMasterBtn;

//   // ---- 2. STATE EXECUTION ----
//   if (isMasterHolding) {
//       static unsigned long last_inference_time = 0;
//       if (millis() - last_inference_time > EI_CLASSIFIER_INTERVAL_MS) {
//           int prediction_index = run_inference_and_get_max();
//           if (prediction_index != -1) {
//               process_logic(prediction_index);
//               last_inference_time = millis();
//           }
//       }
//   } 
//   else {
//       buffer_count = 0;
//       label_buffer[0] = -1; label_buffer[1] = -1; label_buffer[2] = -1;

//       bool currentLeftState = !digitalRead(LEFT_BTN_PIN);
//       bool currentRightState = !digitalRead(RIGHT_BTN_PIN);
//       bool currentCombo = (currentLeftState && currentRightState);

//       if (!isSpaceMode) {
//         if (Keyboard.isConnected()) {
//           // --- FIXED: INDEPENDENT CLICK LOGIC ---
//           if (currentLeftState && !lastLeftState) Mouse.press(MOUSE_LEFT);
//           else if (!currentLeftState && lastLeftState) Mouse.release(MOUSE_LEFT);
          
//           if (currentRightState && !lastRightState) Mouse.press(MOUSE_RIGHT);
//           else if (!currentRightState && lastRightState) Mouse.release(MOUSE_RIGHT);

//           // COMBO OVERRIDE
//           if (currentCombo && !lastComboState) {
//               Mouse.release(MOUSE_LEFT); 
//               Mouse.release(MOUSE_RIGHT);
//               calibrateAirMouse();
//           } 

//           // CURSOR MOVEMENT
//           int16_t ax, ay, az, gxRaw, gyRaw, gzRaw;
//           mpu.getMotion6(&ax, &ay, &az, &gxRaw, &gyRaw, &gzRaw);

//           float gx = gxRaw - gxOffset; float gy = gyRaw - gyOffset;
//           float alpha = 0.2; 
//           avgGx = (alpha * gx) + ((1.0 - alpha) * avgGx);
//           avgGy = (alpha * gy) + ((1.0 - alpha) * avgGy);

//           float moveX = (abs(avgGx) > SPEED_THRESHOLD * 100) ? (avgGx / FAST_DIVIDER) : (avgGx / SLOW_DIVIDER);
//           float moveY = (abs(avgGy) > SPEED_THRESHOLD * 100) ? (-avgGy / FAST_DIVIDER) : (-avgGy / SLOW_DIVIDER);

//           int finalX = (int)moveX; int finalY = (int)moveY;
//           if (abs(finalX) < 1) finalX = 0; if (abs(finalY) < 1) finalY = 0;

//           if (finalX != 0 || finalY != 0) Mouse.move(-finalX, -finalY); 
//           delay(10); 
//         }
//       } 
//       else {
//         if (currentCombo && !lastComboState) sendUdpMessage("B,1\n");
//         bool isModePressed = !digitalRead(modeButtonPin);
//         if (isModePressed && !lastModeState) sendUdpMessage("B,2\n");
//         lastModeState = isModePressed;

//         if (dmpReady && mpu.dmpGetCurrentFIFOPacket(fifoBuffer)) {
//           mpu.dmpGetQuaternion(&q, fifoBuffer);
//           char udpMsg[64];
//           snprintf(udpMsg, sizeof(udpMsg), "Q,%.4f,%.4f,%.4f,%.4f\n", q.w, -q.y, -q.z, q.x);
//           sendUdpMessage(udpMsg);
//         }
//       }

//       lastComboState = currentCombo;
//       lastLeftState = currentLeftState;
//       lastRightState = currentRightState;
//   }
// }

// // ==========================================
// // EDGE IMPULSE HELPER FUNCTIONS
// // ==========================================

// void process_logic(int new_reading) {
//     if (buffer_count < 3) {
//         label_buffer[buffer_count] = new_reading; buffer_count++;
//     } else {
//         label_buffer[0] = label_buffer[1]; label_buffer[1] = label_buffer[2]; label_buffer[2] = new_reading;
//     }

//     if (buffer_count < 2) return;

//     if (label_buffer[0] != IDLE_INDEX && label_buffer[0] != -1) {
//         if (label_buffer[1] == label_buffer[0]) {
//             execute_gesture_action(label_buffer[0]);
//             buffer_count = 0; label_buffer[0] = -1; label_buffer[1] = -1; label_buffer[2] = -1;
//             return;
//         }
//     }

//     if (buffer_count < 3) return;

//     if (label_buffer[0] == label_buffer[1] && label_buffer[1] == label_buffer[2]) {
//         if (label_buffer[0] == IDLE_INDEX) {
//             buffer_count = 0; return;
//         } else {
//             execute_gesture_action(label_buffer[0]); buffer_count = 0; return;
//         }
//     }

//     if (label_buffer[0] == IDLE_INDEX && label_buffer[1] == IDLE_INDEX && label_buffer[2] != IDLE_INDEX) {
//         label_buffer[0] = label_buffer[1]; label_buffer[1] = label_buffer[2];
//         buffer_count = 2; return; 
//     }

//     int final_output = -1;
//     if (label_buffer[1] == CIRCLE_INDEX) final_output = CIRCLE_INDEX;
//     else if (label_buffer[2] == CIRCLE_INDEX) final_output = CIRCLE_INDEX;
//     else final_output = label_buffer[1];

//     execute_gesture_action(final_output);
//     buffer_count = 0; label_buffer[0] = -1; label_buffer[1] = -1; label_buffer[2] = -1;
// }

// void execute_gesture_action(int gesture_index) {
//     if (gesture_index >= 0 && gesture_index < EI_CLASSIFIER_LABEL_COUNT) {
//         ei_printf("GESTURE: %s\n", ei_classifier_inferencing_categories[gesture_index]);
//     }

//     // --- DUAL TRANSPORT STRATEGY ---
//     if (isSpaceMode && WiFi.status() == WL_CONNECTED) {
//         // SPACE MOUSE MODE -> Send UDP Message
//         // Format: "G,1", "G,2", etc.
//         char msg[10];
//         snprintf(msg, sizeof(msg), "G,%d", gesture_index);
//         sendUdpMessage(msg);
//         Serial.print("Sent via UDP: "); Serial.println(msg);
//     } 
//     else {
//         // AIR MOUSE MODE -> Send BLE Keystrokes
//         if (Keyboard.isConnected()) {
//             if (gesture_index == 0) {
//                 Keyboard.press(KEY_LEFT_GUI); Keyboard.press(KEY_LEFT_SHIFT); Keyboard.press('s');
//                 delay(100); Keyboard.releaseAll();
//             } else if (gesture_index == 1) { 
//                 Keyboard.press(KEY_LEFT_GUI); Keyboard.press('v');
//                 delay(100); Keyboard.releaseAll();
//             } else if (gesture_index == 3) { 
//                 Keyboard.press(KEY_LEFT_ALT); Keyboard.press(KEY_TAB);
//                 delay(100); Keyboard.releaseAll();
//             } else if (gesture_index == 4) { 
//                 Keyboard.press(KEY_LEFT_GUI); Keyboard.press(KEY_TAB);
//                 delay(100); Keyboard.releaseAll();
//             }
//         }
//     }
// }

// int run_inference_and_get_max() {
//     float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = { 0 };

//     for (size_t ix = 0; ix < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE; ix += EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME) {
//         int64_t next_tick = (int64_t)micros() + ((int64_t)EI_CLASSIFIER_INTERVAL_MS * 1000);

//         for(int i = 0; i < fusion_ix; i++) {
//             if (sensors[fusion_sensors[i]].status == 1) {
//                 sensors[fusion_sensors[i]].poll_sensor(); sensors[fusion_sensors[i]].status = 2;
//             }
//             if (sensors[fusion_sensors[i]].status == 2) {
//                 buffer[ix + i] = *sensors[fusion_sensors[i]].value; sensors[fusion_sensors[i]].status = 1;
//             }
//         }
//         while ((int64_t)micros() < next_tick) poll_IMU();
//     }

//     signal_t signal;
//     int err = numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
//     if (err != 0) return -1;

//     ei_impulse_result_t result = { 0 };
//     err = run_classifier(&signal, &result, debug_nn);
//     if (err != EI_IMPULSE_OK) return -1;

//     float max_score = 0.0; int max_index = -1;
//     for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
//         if (result.classification[ix].value > max_score) {
//             max_score = result.classification[ix].value; max_index = ix;
//         }
//     }
//     return max_index;
// }

// static int8_t ei_find_axis(char *axis_name) {
//     for(int ix = 0; ix < N_SENSORS; ix++) if(strstr(axis_name, sensors[ix].name)) return ix;
//     return -1;
// }

// static bool ei_connect_fusion_list(const char *input_list) {
//     char *input_string = (char *)ei_malloc(strlen(input_list) + 1);
//     if (input_string == NULL) return false;
//     memset(input_string, 0, strlen(input_list) + 1);
//     strncpy(input_string, input_list, strlen(input_list));
//     memset(fusion_sensors, 0, N_SENSORS); fusion_ix = 0;
//     char *buff = strtok(input_string, "+");

//     while (buff != NULL) {
//         int8_t found_axis = ei_find_axis(buff);
//         if(found_axis >= 0 && fusion_ix < N_SENSORS) {
//             fusion_sensors[fusion_ix++] = found_axis; sensors[found_axis].status = 0;
//         }
//         buff = strtok(NULL, "+ ");
//     }
//     ei_free(input_string); return true;
// }

// bool init_IMU(void) { return dmpReady; }
// bool init_ADC(void) { return true; }

// uint8_t poll_IMU(void) {
//     if (!dmpReady || !MPUInterrupt) return 0;
//     MPUInterrupt = false; 
//     MPUIntStatus = mpu.getIntStatus();
//     uint16_t fifoCount = mpu.getFIFOCount();

//     if ((MPUIntStatus & _BV(MPU6050_INTERRUPT_FIFO_OFLOW_BIT)) || fifoCount >= 1024) {
//         mpu.resetFIFO(); return 0;
//     } 

//     while (fifoCount >= packetSize) {
//         mpu.getFIFOBytes(fifoBuffer, packetSize); fifoCount -= packetSize;
//         mpu.dmpGetQuaternion(&q, fifoBuffer); mpu.dmpGetAccel(&aa, fifoBuffer); mpu.dmpGetGyro(&gy, fifoBuffer);
//         mpu.dmpGetGravity(&gravity, &q); mpu.dmpGetLinearAccel(&aaReal, &aa, &gravity);
//         data[0] = (float)aaReal.x; data[1] = (float)aaReal.y; data[2] = (float)aaReal.z;
//         data[3] = (float)gy.x; data[4] = (float)gy.y; data[5] = (float)gy.z;
//     }
//     return 0; 
// }

// uint8_t poll_ADC(void) { data[6] = analogRead(A0); return 0; }