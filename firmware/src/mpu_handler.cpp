#include <Arduino.h>
#include "mpu_handler.h"
#include "config.h"

MPU6050 mpu;
bool dmpReady = false;
uint8_t fifoBuffer[64];
Quaternion q;

float gxOffset = 0, gyOffset = 0;
float avgGx = 0, avgGy = 0;

void calibrateAirMouse() {
  Serial.println("Resetting Sensor...");
  
  // 1. Force Re-Initialize MPU (Fixes the "Drop" crash)
  mpu.initialize();
  
  // 2. Re-enable DMP (initialize() wipes it)
  uint8_t devStatus = mpu.dmpInitialize();
  mpu.setXGyroOffset(-3);
  mpu.setYGyroOffset(-40);
  mpu.setZGyroOffset(-79);
  mpu.setZAccelOffset(5558);
  if (devStatus == 0) {
    mpu.setDMPEnabled(true);
    dmpReady = true;
  }
  
  // 3. Clear old smoothing data (Fixes drift)
  avgGx = 0; 
  avgGy = 0;

  Serial.println("Calibrating... KEEP STILL!");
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
  
  Serial.println("Sensor Rescued & Recalibrated.");
  if (dmpReady) mpu.resetFIFO(); // Flush stale packets
}

void initMPU() {
  pinMode(mpuInterruptPin, INPUT);
  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("ERROR: MPU connection failed!");
    while (1); 
  }

  uint8_t devStatus = mpu.dmpInitialize();
  // -4362.00000,	-1414.00000,	5558.00000,	-32.00000,	-40.00000,	-79.00000


  mpu.setXGyroOffset(-3);
  mpu.setYGyroOffset(-40);
  mpu.setZGyroOffset(-79);
  mpu.setZAccelOffset(5558);

  if (devStatus == 0) {
    mpu.setDMPEnabled(true);
    dmpReady = true;
    Serial.println("DMP Ready! Calibrating...");
    //calibrateAirMouse();
  } else {
    Serial.println("ERROR: DMP init failed");
  }
}

// ==========================================
// CENTRALIZED SINGLE-POLL STATE MACHINE
// Reads the DMP FIFO exactly ONCE per loop.
// Caches the quaternion in the global 'q'.
// All non-AI subsystems read from this cache.
// ==========================================
bool pollMPU_Once() {
    if (!dmpReady) return false;
    if (!mpu.dmpGetCurrentFIFOPacket(fifoBuffer)) return false;

    // Extract quaternion from this single hardware read
    mpu.dmpGetQuaternion(&q, fifoBuffer);
    return true;
}

// AI-exclusive FIFO drain (only called during gesture recording)
void poll_IMU_AI(float* ai_data) {
    if (!dmpReady) return;

    uint8_t MPUIntStatus = mpu.getIntStatus();
    uint16_t fifoCount = mpu.getFIFOCount();
    uint16_t packetSize = mpu.dmpGetFIFOPacketSize();

    if ((MPUIntStatus & _BV(MPU6050_INTERRUPT_FIFO_OFLOW_BIT)) || fifoCount >= 1024) {
        mpu.resetFIFO();
        return;
    } 

    while (fifoCount >= packetSize) {
        mpu.getFIFOBytes(fifoBuffer, packetSize);
        fifoCount -= packetSize;

        VectorInt16 aa, gy, aaReal;
        VectorFloat gravity;

        mpu.dmpGetQuaternion(&q, fifoBuffer);
        mpu.dmpGetAccel(&aa, fifoBuffer);
        mpu.dmpGetGyro(&gy, fifoBuffer);
        mpu.dmpGetGravity(&gravity, &q);
        mpu.dmpGetLinearAccel(&aaReal, &aa, &gravity);

        ai_data[0] = (float)aaReal.x;
        ai_data[1] = (float)aaReal.y;
        ai_data[2] = (float)aaReal.z;
        ai_data[3] = (float)gy.x;
        ai_data[4] = (float)gy.y;
        ai_data[5] = (float)gy.z;
    }
}
