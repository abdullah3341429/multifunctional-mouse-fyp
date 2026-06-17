/**
 * PMW3610 Bluetooth Mouse with DPI Toggle
 * Hardware: ESP32 + PMW3610 Breakout
 * Button: GPIO 25 (Active HIGH, using Internal Pull-Down)
 */

#include <Arduino.h>
#include <BleMouse.h>

// --- Pin Definitions ---
#define PIN_SCLK    14
#define PIN_SDIO    27
#define PIN_NCS     12
#define PIN_NRESET  13
#define PIN_DPI_BTN 12 
#define PIN_DPI_UP  33
#define PIN_DPI_DOWN 32

// --- PMW3610 Registers ---
#define REG_PRODUCT_ID   0x00
#define REG_MOTION       0x02
#define REG_DELTA_X_L    0x03
#define REG_DELTA_Y_L    0x04
#define REG_DELTA_XY_H   0x05
#define REG_PERFORMANCE  0x11
#define REG_RUN_DOWN     0x1B
#define REG_REST1_RATE   0x1C
#define REG_REST1_DOWN   0x1D
#define REG_OBSERVATION  0x2D
#define REG_SPI_CLK_ON   0x41
#define REG_SPI_PAGE     0x7F
#define REG_RES_STEP     0x85

// --- Global Variables ---
BleMouse bleMouse("ESP32 Mouse", "Jaleed Labs", 100);
int currentDPI = 1200;     // Start at Default 1200

bool isDpiModeActive = false;

// Debouncing for DPI Mode Btn (PIN 12)
unsigned long lastDpiDebounceTime = 0;
int dpiBtnState = HIGH;

// Debouncing for DPI UP Btn (PIN 33)
unsigned long lastUpDebounceTime = 0;
int upBtnState = HIGH;

// Debouncing for DPI DOWN Btn (PIN 32)
unsigned long lastDownDebounceTime = 0;
int downBtnState = HIGH;

// --- Function Prototypes ---
void moveMouseSafe(int16_t x, int16_t y);
void writeRegister(byte addr, byte data);
byte readRegister(byte addr);
void setDPI(int newDPI);
void handleButtons();

void setup() {
  Serial.begin(115200);
  Serial.println("Initializing Bluetooth Mouse...");

  // 1. Initialize Buttons
  //    Mode button uses Internal Pull-Up
  pinMode(PIN_DPI_BTN, INPUT_PULLUP); 
  //    Up and Down buttons use Internal Pull-Up
  pinMode(PIN_DPI_UP, INPUT_PULLUP);
  pinMode(PIN_DPI_DOWN, INPUT_PULLUP);

  // 2. Initialize Sensor Pins
  pinMode(PIN_SCLK, OUTPUT);
  pinMode(PIN_SDIO, OUTPUT);
  pinMode(PIN_NCS, OUTPUT);
  pinMode(PIN_NRESET, OUTPUT);
  // pinMode(PIN_MOTION, INPUT);

  digitalWrite(PIN_SCLK, HIGH);
  digitalWrite(PIN_NCS, HIGH);

  // 3. Hardware Reset Sensor
  digitalWrite(PIN_NRESET, LOW);
  delay(10);
  digitalWrite(PIN_NRESET, HIGH);
  delay(50);

  // 4. Enable SPI Clock
  writeRegister(REG_SPI_CLK_ON, 0xBA); 
  delayMicroseconds(300); 

  // 5. Sensor Init Sequence
  writeRegister(REG_OBSERVATION, 0x00);
  delay(10); 
  readRegister(REG_MOTION);
  readRegister(REG_DELTA_X_L);
  readRegister(REG_DELTA_Y_L);
  readRegister(REG_DELTA_XY_H);
  
  // Performance settings
  writeRegister(REG_PERFORMANCE, 0x0D);
  writeRegister(REG_RUN_DOWN, 0x04);
  writeRegister(REG_REST1_RATE, 0x04);
  writeRegister(REG_REST1_DOWN, 0x0F);

  // 6. Set Default DPI
  setDPI(currentDPI);

  // 7. Start Bluetooth
  bleMouse.begin();
  
  byte pid = readRegister(REG_PRODUCT_ID);
  Serial.printf("Sensor ID: 0x%02X. Battery: 100%%\n", pid);
}

void loop() {
  // Always check buttons (blocking or non-blocking)
  handleButtons();

  if (bleMouse.isConnected()) {
    byte motionStatus = readRegister(REG_MOTION);
    
    if (motionStatus & 0x80) { 
      byte x_low = readRegister(REG_DELTA_X_L);
      byte y_low = readRegister(REG_DELTA_Y_L);
      byte xy_high = readRegister(REG_DELTA_XY_H);

      int16_t deltaX = x_low | ((xy_high & 0xF0) << 4);
      int16_t deltaY = y_low | ((xy_high & 0x0F) << 8);

      if (deltaX & 0x0800) deltaX |= 0xF000;
      if (deltaY & 0x0800) deltaY |= 0xF000;

      moveMouseSafe(deltaX, deltaY);
    }
  }
  
  delay(4); 
}

// --- Handle All Buttons with Debouncing ---
void handleButtons() {
  unsigned long currentMillis = millis();

  // 1. Handle DPI Mode Toggle (GPIO 12, PULLUP -> active LOW)
  int dpiReading = digitalRead(PIN_DPI_BTN);
  if (dpiReading != dpiBtnState && (currentMillis - lastDpiDebounceTime) > 50) {
    dpiBtnState = dpiReading;
    lastDpiDebounceTime = currentMillis;
    
    if (dpiBtnState == LOW) { // Pressed
      isDpiModeActive = !isDpiModeActive;
      Serial.printf(">>> DPI Adjustment Mode: %s <<<\n", isDpiModeActive ? "ON" : "OFF");
    }
  }

  // 2. Handle DPI UP (GPIO 33, PULLUP -> active LOW)
  int upReading = digitalRead(PIN_DPI_UP);
  if (upReading != upBtnState && (currentMillis - lastUpDebounceTime) > 50) {
    upBtnState = upReading;
    lastUpDebounceTime = currentMillis;
    
    if (upBtnState == LOW && isDpiModeActive) { // Pressed while in mode
      if (currentDPI < 3200) {
        currentDPI += 200;
        setDPI(currentDPI);
      } else {
        Serial.println(">>> DPI is already at Maximum (3200) <<<");
      }
    }
  }

  // 3. Handle DPI DOWN (GPIO 32, PULLUP -> active LOW)
  int downReading = digitalRead(PIN_DPI_DOWN);
  if (downReading != downBtnState && (currentMillis - lastDownDebounceTime) > 50) {
    downBtnState = downReading;
    lastDownDebounceTime = currentMillis;
    
    if (downBtnState == LOW && isDpiModeActive) { // Pressed while in mode
      if (currentDPI > 200) {
        currentDPI -= 200;
        setDPI(currentDPI);
      } else {
        Serial.println(">>> DPI is already at Minimum (200) <<<");
      }
    }
  }
}

// --- Set DPI Function ---
void setDPI(int newDPI) {
  // 1. Calculate hex value (Steps of 200)
  byte value = newDPI / 200;

  // 2. Switch to Page 1
  writeRegister(REG_SPI_PAGE, 0xFF); 

  // 3. Write new DPI
  writeRegister(REG_RES_STEP, value);

  // 4. Switch back to Page 0
  writeRegister(REG_SPI_PAGE, 0x00);

  Serial.printf(">>> DPI Switched to: %d (Reg: 0x%02X) <<<\n", newDPI, value);
}

// --- Safe Move Helper ---
void moveMouseSafe(int16_t x, int16_t y) {
  while (x != 0 || y != 0) {
    int8_t x_move = max(-127, min(127, (int)x));
    int8_t y_move = max(-127, min(127, (int)y));
    bleMouse.move(x_move, -y_move); 
    x -= x_move;
    y -= y_move;
  }
}

// --- SPI Functions ---
void writeRegister(byte addr, byte data) {
  addr |= 0x80; 
  digitalWrite(PIN_NCS, LOW);
  delayMicroseconds(1);
  pinMode(PIN_SDIO, OUTPUT);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_SCLK, LOW);
    digitalWrite(PIN_SDIO, (addr >> i) & 1);
    delayMicroseconds(2); 
    digitalWrite(PIN_SCLK, HIGH);
    delayMicroseconds(2); 
  }
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_SCLK, LOW);
    digitalWrite(PIN_SDIO, (data >> i) & 1);
    delayMicroseconds(2); 
    digitalWrite(PIN_SCLK, HIGH);
    delayMicroseconds(2); 
  }
  digitalWrite(PIN_NCS, HIGH);
  delayMicroseconds(30); 
}

byte readRegister(byte addr) {
  addr &= 0x7F; 
  digitalWrite(PIN_NCS, LOW);
  delayMicroseconds(1);
  pinMode(PIN_SDIO, OUTPUT);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_SCLK, LOW);
    digitalWrite(PIN_SDIO, (addr >> i) & 1);
    delayMicroseconds(2); 
    digitalWrite(PIN_SCLK, HIGH);
    delayMicroseconds(2); 
  }
  pinMode(PIN_SDIO, INPUT);
  delayMicroseconds(5); 
  byte data = 0;
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_SCLK, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_SCLK, HIGH);
    if (digitalRead(PIN_SDIO)) data |= (1 << i);
    delayMicroseconds(2);
  }
  digitalWrite(PIN_NCS, HIGH);
  delayMicroseconds(30); 
  return data;
}