#include <Arduino.h>
#include <Wire.h>
#include <MPU6050_6Axis_MotionApps20.h>
#include "BluetoothSerial.h"

MPU6050 mpu;
BluetoothSerial SerialBT;

// Buttons
const int tareButtonPin = 27;
const int modeButtonPin = 25;

bool lastTareState = false;
bool lastModeState = false;

// DMP variables
bool dmpReady = false;
uint8_t fifoBuffer[64];
Quaternion q;

void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32_IMU");
  Serial.println("Bluetooth Started! Pair with 'ESP32_IMU'");

  Wire.begin();
  
  // Enable internal pull-ups for both buttons
  pinMode(tareButtonPin, INPUT_PULLUP); 
  pinMode(modeButtonPin, INPUT_PULLUP);

  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("MPU connection failed!");
    while (1);
  }

  uint8_t devStatus = mpu.dmpInitialize();

  mpu.setXGyroOffset(220);
  mpu.setYGyroOffset(76);
  mpu.setZGyroOffset(-85);
  mpu.setZAccelOffset(1788);

  if (devStatus == 0) {
    mpu.setDMPEnabled(true);
    dmpReady = true;
    Serial.println("DMP ready!");
  } else {
    Serial.print("DMP init failed (code ");
    Serial.print(devStatus);
    Serial.println(")");
  }
}

void loop() {
  // ---- TARE BUTTON (Pin 27) ----
  bool isTarePressed = !digitalRead(tareButtonPin);
  if (isTarePressed && !lastTareState) {
    SerialBT.println("B,1");
  }
  lastTareState = isTarePressed;

  // ---- MODE BUTTON (Pin 26) ----
  bool isModePressed = !digitalRead(modeButtonPin);
  if (isModePressed && !lastModeState) {
    SerialBT.println("B,2");
  }
  lastModeState = isModePressed;

  // ---- DMP ORIENTATION ----
  if (!dmpReady) return;

  if (mpu.dmpGetCurrentFIFOPacket(fifoBuffer)) {
    mpu.dmpGetQuaternion(&q, fifoBuffer);

    // Your custom hardware mapping
    float q_w = q.w;
    float q_x = -q.y;
    float q_y = -q.z;
    float q_z = q.x;

    SerialBT.print("Q,");
    SerialBT.print(q_w, 4); SerialBT.print(",");
    SerialBT.print(q_x, 4); SerialBT.print(",");
    SerialBT.print(q_y, 4); SerialBT.print(",");
    SerialBT.println(q_z, 4);
  }
}