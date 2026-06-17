#include <Arduino.h>
#include <Wire.h>
#include <MPU6050_6Axis_MotionApps20.h>
#include <BleCombo.h> 
#include <WiFi.h>
#include <WiFiUdp.h>

MPU6050 mpu;

// ==========================================
// ⚠️ USER CONFIGURATION: CHANGE THESE 3 LINES
// ==========================================
const char* ssid = "YOUR_WIFI_SSID";         // E.g., "PTCL-BB"
const char* password = "YOUR_WIFI_PASSWORD"; // Your Wi-Fi password
const char* targetIP = "255.255.255.255";        // Universal Broadcast
const int udpPort = 12345;                   // Port for Blender
// ==========================================

WiFiUDP udp;

// ---- PINS ----
#define LEFT_BTN_PIN 2
#define RIGHT_BTN_PIN 4
const int modeButtonPin = 25;
const int masterTogglePin = 12;

// ---- AIR MOUSE SENSITIVITY CONFIG ----
#define SLOW_DIVIDER 100.0
#define FAST_DIVIDER 700.0
#define SPEED_THRESHOLD 115.0 

// ---- STATE VARIABLES ----
bool isSpaceMode = false; 
bool lastMasterToggleState = false;
bool lastModeState = false;

// Shared Button States
bool lastLeftState = false;
bool lastRightState = false;
bool lastComboState = false;

// Air Mouse Variables
float gxOffset = 0, gyOffset = 0, gzOffset = 0;
float avgGx = 0, avgGy = 0;

// ---- DMP VARIABLES ----
bool dmpReady = false;
uint8_t fifoBuffer[64];
Quaternion q;

// --- AIR MOUSE CALIBRATION FUNCTION ---
void calibrateAirMouse() {
  Serial.println("Calibrating Air Mouse... KEEP STILL!");
  
  // Clear old smoothing data to fix drift
  avgGx = 0; 
  avgGy = 0;

  delay(500); 

  long gxSum = 0, gySum = 0;
  int numReadings = 500;
  
  for (int i = 0; i < numReadings; i++) {
    int16_t ax, ay, az, gx, gy, gz;
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    gxSum += gx;
    gySum += gy;
    delay(2);
  }
  
  gxOffset = gxSum / (float)numReadings;
  gyOffset = gySum / (float)numReadings;
  
  Serial.println("Air Mouse Calibrated.");
  
  // Prevent Space Mouse DMP crash after pausing for calibration
  if (dmpReady) mpu.resetFIFO(); 
}

void setup() {
  Serial.begin(115200);
  delay(2000); 
  Serial.println("\n--- BOOTING ESP32 ---");

  pinMode(LEFT_BTN_PIN, INPUT_PULLUP);
  pinMode(RIGHT_BTN_PIN, INPUT_PULLUP);
  pinMode(modeButtonPin, INPUT_PULLUP);
  pinMode(masterTogglePin, INPUT_PULLUP);
  
  // INTERRUPT PIN CONFIG
  pinMode(18, INPUT); 

  Serial.println("1. Starting I2C (Wire)...");
  Wire.begin(); 
  Wire.setClock(400000); // 400kHz Fast Mode

  // --- HARDCODED WIFI CONNECTION ---
  Serial.println("2. Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n>>> Wi-Fi Connected! <<<");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  Serial.println("3. Starting BLE Combo...");
  Keyboard.begin();
  Mouse.begin();
  delay(500);

  Serial.println("4. Initializing MPU6050...");
  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("ERROR: MPU connection failed!");
    while (1); 
  }

  // Calculate initial Air Mouse offsets
  calibrateAirMouse();

  Serial.println("5. Starting DMP...");
  uint8_t devStatus = mpu.dmpInitialize();
  mpu.setXGyroOffset(220);
  mpu.setYGyroOffset(76);
  mpu.setZGyroOffset(-85);
  mpu.setZAccelOffset(1788);

  if (devStatus == 0) {
    mpu.setDMPEnabled(true);
    dmpReady = true;
    Serial.println("SETUP COMPLETE! Device is ready!");
  } else {
    Serial.print("ERROR: DMP init failed (code ");
    Serial.println(devStatus);
  }
}

void sendUdpMessage(const char* msg) {
  if (WiFi.status() == WL_CONNECTED) {
    udp.beginPacket(targetIP, udpPort);
    udp.print(msg);
    udp.endPacket();
  }
}

void loop() {
  // ---- 1. MASTER MODE TOGGLE ----
  bool isTogglePressed = !digitalRead(masterTogglePin);
  
  if (isTogglePressed && !lastMasterToggleState) {
    isSpaceMode = !isSpaceMode; 
    
    // Reset button states to prevent accidental clicks
    lastComboState = false;
    lastLeftState = false;
    lastRightState = false;
    
    if (isSpaceMode) {
      Serial.println("\n>>> Switched to SPACE MOUSE");
      sendUdpMessage("M,1\n");
      mpu.resetFIFO(); 
    } else {
      Serial.println("\n>>> Switched to 2D AIR MOUSE");
      sendUdpMessage("M,0\n");
      mpu.resetFIFO(); // Prevent FIFO overflow while we ignore it
      calibrateAirMouse(); 
    }
  }
  lastMasterToggleState = isTogglePressed;

  // ---- 2. READ GLOBAL BUTTON STATES ----
  bool currentLeftState = !digitalRead(LEFT_BTN_PIN);
  bool currentRightState = !digitalRead(RIGHT_BTN_PIN);
  bool currentCombo = (currentLeftState && currentRightState);

  // ---- 3. MODE EXECUTION ----
  if (!isSpaceMode) {
    // ==========================================
    //        2D AIR MOUSE MODE (BLE)
    // ==========================================
    if (Keyboard.isConnected()) {
      
      // -- INSTANT RESET COMBO --
      if (currentCombo && !lastComboState) {
          Serial.println("!!! INSTANT RESCUE ACTIVATED !!!");
          Mouse.release(MOUSE_LEFT);
          Mouse.release(MOUSE_RIGHT);
          calibrateAirMouse();
      } 
      // -- NORMAL CLICKS --
      else if (!currentCombo) {
          if (currentLeftState && !lastLeftState) Mouse.press(MOUSE_LEFT);
          else if (!currentLeftState && lastLeftState) Mouse.release(MOUSE_LEFT);
          
          if (currentRightState && !lastRightState) Mouse.press(MOUSE_RIGHT);
          else if (!currentRightState && lastRightState) Mouse.release(MOUSE_RIGHT);
      }

      // -- EXACT GYRO CURSOR MATH FROM STANDALONE --
      int16_t ax, ay, az, gxRaw, gyRaw, gzRaw;
      mpu.getMotion6(&ax, &ay, &az, &gxRaw, &gyRaw, &gzRaw);

      float gx = gxRaw - gxOffset;
      float gy = gyRaw - gyOffset;

      float alpha = 0.2; 
      avgGx = (alpha * gx) + ((1.0 - alpha) * avgGx);
      avgGy = (alpha * gy) + ((1.0 - alpha) * avgGy);

      float moveX = 0;
      float moveY = 0;

      if (abs(avgGx) > SPEED_THRESHOLD * 100) moveX = avgGx / FAST_DIVIDER; 
      else moveX = avgGx / SLOW_DIVIDER;

      if (abs(avgGy) > SPEED_THRESHOLD * 100) moveY = -avgGy / FAST_DIVIDER; 
      else moveY = -avgGy / SLOW_DIVIDER;

      int finalX = (int)moveX;
      int finalY = (int)moveY;
      
      if (abs(finalX) < 1) finalX = 0;
      if (abs(finalY) < 1) finalY = 0;

      if (finalX != 0 || finalY != 0) {
        // MATCHED STANDALONE POLARITY (NEGATIVES ADDED)
        Mouse.move(-finalX, -finalY); 
      }

      // -- THE SECRET SAUCE PACING --
      delay(10); 
    }
  } 
  else {
    // ==========================================
    //      SPACE MOUSE MODE (Wi-Fi UDP)
    // ==========================================
    
    if (currentCombo && !lastComboState) {
      Serial.println(">>> TARE TRIGGERED (Left+Right Combo Pressed)");
      sendUdpMessage("B,1\n");
    }

    bool isModePressed = !digitalRead(modeButtonPin);
    if (isModePressed && !lastModeState) {
      Serial.println(">>> Mode Button Pressed");
      sendUdpMessage("B,2\n");
    }
    lastModeState = isModePressed;

    if (dmpReady && mpu.dmpGetCurrentFIFOPacket(fifoBuffer)) {
      mpu.dmpGetQuaternion(&q, fifoBuffer);
      
      char udpMsg[64];
      snprintf(udpMsg, sizeof(udpMsg), "Q,%.4f,%.4f,%.4f,%.4f\n", q.w, -q.y, -q.z, q.x);
      sendUdpMessage(udpMsg);
    }
  }

  // ---- 4. UPDATE GLOBAL STATE VARIABLES ----
  lastComboState = currentCombo;
  lastLeftState = currentLeftState;
  lastRightState = currentRightState;
}