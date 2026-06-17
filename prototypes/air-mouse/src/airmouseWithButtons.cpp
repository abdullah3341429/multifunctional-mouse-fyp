#include <Wire.h>
#include <I2Cdev.h>
#include <MPU6050.h>
#include <BleMouse.h>

// --- Config ---
#define LEFT_BTN_PIN 2
#define RIGHT_BTN_PIN 4

// Sensitivity 
#define SLOW_DIVIDER 1200.0
#define FAST_DIVIDER 600.0
#define SPEED_THRESHOLD 15.0 

MPU6050 mpu;
BleMouse bleMouse("AirMouse Pro", "ESP32", 100);

void   performCalibration();
void checkResetCombo();
// --- State Variables ---
int oldLeftState = LOW;
int oldRightState = LOW;
float gxOffset = 0, gyOffset = 0, gzOffset = 0;
float avgGx = 0, avgGy = 0;

// Reset Combo Timer
unsigned long comboStartTime = 0;
bool comboActive = false;

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  Wire.setClock(400000); 
  
  // Button Setup
  pinMode(LEFT_BTN_PIN, INPUT_PULLDOWN);
  pinMode(RIGHT_BTN_PIN, INPUT_PULLDOWN);

  // Initial Startup
  performCalibration();

  bleMouse.begin();
  Serial.println("Bluetooth started.");
}

void loop() {
  // Check if we need to reset/rescue the sensor
  checkResetCombo();

  if (bleMouse.isConnected()) {
    
    // 1. Read Raw Data
    int16_t ax, ay, az, gxRaw, gyRaw, gzRaw;
    mpu.getMotion6(&ax, &ay, &az, &gxRaw, &gyRaw, &gzRaw);

    // 2. Apply Calibration
    float gx = gxRaw - gxOffset;
    float gy = gyRaw - gyOffset;

    // 3. Smoothing
    float alpha = 0.2; 
    avgGx = (alpha * gx) + ((1.0 - alpha) * avgGx);
    avgGy = (alpha * gy) + ((1.0 - alpha) * avgGy);

    // 4. Adaptive Sensitivity
    float moveX = 0;
    float moveY = 0;

    // Logic for X (Vertical Axis)
    if (abs(avgGx) > SPEED_THRESHOLD * 100) moveX = avgGx / FAST_DIVIDER; 
    else moveX = avgGx / SLOW_DIVIDER;

    // Logic for Y (Horizontal Axis)
    if (abs(avgGy) > SPEED_THRESHOLD * 100) moveY = -avgGy / FAST_DIVIDER; 
    else moveY = -avgGy / SLOW_DIVIDER;

    // 5. Deadzone & Final Move
    int finalX = (int)moveX;
    int finalY = (int)moveY;

    if (abs(finalX) < 1) finalX = 0;
    if (abs(finalY) < 1) finalY = 0;

    if (finalX != 0 || finalY != 0) {
      bleMouse.move(-finalX, -finalY);
    }

    // 6. Button Logic
    int currentLeftState = digitalRead(LEFT_BTN_PIN);
    int currentRightState = digitalRead(RIGHT_BTN_PIN);

    // Only process clicks if NOT doing the combo
    if (!comboActive) {
        if (currentLeftState == HIGH && oldLeftState == LOW) bleMouse.press(MOUSE_LEFT);
        else if (currentLeftState == LOW && oldLeftState == HIGH) bleMouse.release(MOUSE_LEFT);
        
        if (currentRightState == HIGH && oldRightState == LOW) bleMouse.press(MOUSE_RIGHT);
        else if (currentRightState == LOW && oldRightState == HIGH) bleMouse.release(MOUSE_RIGHT);
    }
    
    oldLeftState = currentLeftState;
    oldRightState = currentRightState;
  }
  
  delay(10); 
}

// --- NEW FUNCTION: Detects Left+Right Hold ---
void checkResetCombo() {
  int left = digitalRead(LEFT_BTN_PIN);
  int right = digitalRead(RIGHT_BTN_PIN);

  // If BOTH are pressed
  if (left == HIGH && right == HIGH) {
    if (comboStartTime == 0) {
      comboStartTime = millis(); // Start timer
    }
    
    // If held for more than 2 seconds
    if (millis() - comboStartTime > 2000) {
      comboActive = true;
      Serial.println("!!! RESCUE MODE ACTIVATED !!!");
      
      // Release any stuck clicks so you don't drag things during reset
      bleMouse.release(MOUSE_LEFT);
      bleMouse.release(MOUSE_RIGHT);
      
      performCalibration(); // RE-RUN SETUP
      
      comboStartTime = 0; // Reset timer
      comboActive = false; // Reset flag
    }
  } else {
    // If buttons are released before 2 seconds, cancel timer
    comboStartTime = 0;
    comboActive = false;
  }
}

// --- NEW FUNCTION: Re-inits and Calibrates ---
void performCalibration() {
  Serial.println("Resetting Sensor...");
  
  // 1. Force Re-Initialize MPU (Fixes the "Drop" crash)
  mpu.initialize();
  
  // 2. Clear old smoothing data (Fixes drift)
  avgGx = 0; 
  avgGy = 0;

  Serial.println("Calibrating... KEEP STILL!");
  // Optional: You could blink an LED here if you have one
  delay(500); // Short pause to let you stabilize your hand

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
}