#pragma once

#include <Arduino.h>

// --- PMW3610 Registers ---
#define REG_PRODUCT_ID   0x00
#define REG_MOTION       0x02
#define REG_DELTA_X_L    0x03
#define REG_DELTA_Y_L    0x04
#define REG_DELTA_XY_H   0x05
#define REG_SQUAL        0x06
#define REG_PERFORMANCE  0x11
#define REG_RUN_DOWN     0x1B
#define REG_REST1_RATE   0x1C
#define REG_REST1_DOWN   0x1D
#define REG_OBSERVATION  0x2D
#define REG_SPI_CLK_ON   0x41
#define REG_SPI_PAGE     0x7F
#define REG_RES_STEP     0x85

extern int currentDPI;
extern bool isDpiModeActive;

void initPMW();
byte readRegister(byte addr);
void writeRegister(byte addr, byte data);
void setDPI(int newDPI);
void processPMWMovement();
bool isSensorOnSurface();
