#include "pmw_handler.h"
#include "config.h"
#include <BleCombo.h> // We need BleCombo since BleMouse might not be standalone anymore

int currentDPI = 1200;
bool isDpiModeActive = false;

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

void setDPI(int newDPI) {
  // Update the global value so the rest of the program knows
  currentDPI = newDPI;

  // 1. Calculate hex value (Steps of 200)
  byte value = currentDPI / 200;

  // 2. Switch to Page 1
  writeRegister(REG_SPI_PAGE, 0xFF); 

  // 3. Write new DPI
  writeRegister(REG_RES_STEP, value);

  // 4. Switch back to Page 0
  writeRegister(REG_SPI_PAGE, 0x00);

  Serial.printf("\n>>> DPI Switched to: %d <<<\n", currentDPI);
}


void initPMW() {
  pinMode(PIN_SCLK, OUTPUT);
  pinMode(PIN_SDIO, OUTPUT);
  pinMode(PIN_NCS, OUTPUT);
  pinMode(PIN_NRESET, OUTPUT);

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
  
  byte pid = readRegister(REG_PRODUCT_ID);
  Serial.printf("PMW3610 Sensor ID: 0x%02X \n", pid);
}

bool isSensorOnSurface() {
    // SQUAL (Surface Quality) register indicates the number of valid features visible.
    // Near 0 when lifted, up to ~361 when perfectly touching the surface. 
    // It's the upper 8 bits of a 9-bit number, so max is ~180 (if bitshifted) or typically > 10 when tracking.
    // Let's use a threshold. If SQUAL > 10, it's definitively on a surface.
    byte squal = readRegister(REG_SQUAL);
    return squal > 5;
}

void processPMWMovement() {
    byte x_low = readRegister(REG_DELTA_X_L);
    byte y_low = readRegister(REG_DELTA_Y_L);
    byte xy_high = readRegister(REG_DELTA_XY_H);

    int16_t deltaX = x_low | ((xy_high & 0xF0) << 4);
    int16_t deltaY = y_low | ((xy_high & 0x0F) << 8);

    if (deltaX & 0x0800) deltaX |= 0xF000;
    if (deltaY & 0x0800) deltaY |= 0xF000;

    int16_t x = deltaX;
    int16_t y = deltaY;

    // Safe move logic mapped directly back to Mouse.move
    while (x != 0 || y != 0) {
        int8_t x_move = max(-127, min(127, (int)x));
        int8_t y_move = max(-127, min(127, (int)y));
        Mouse.move(x_move, -y_move, 0); 
        x -= x_move;
        y -= y_move;
    }
}
