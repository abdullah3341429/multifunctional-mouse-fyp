#pragma once

#include <MPU6050_6Axis_MotionApps20.h>

extern MPU6050 mpu;
extern bool dmpReady;
extern uint8_t fifoBuffer[64];
extern Quaternion q;

extern float gxOffset;
extern float gyOffset;
extern float avgGx;
extern float avgGy;

void initMPU();
void calibrateAirMouse();
void poll_IMU_AI(float* ai_data);
bool pollMPU_Once();
