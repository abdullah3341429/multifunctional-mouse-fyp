#pragma once

// ---- PINS ----
#define LEFT_BTN_PIN 33//correct
#define RIGHT_BTN_PIN 5//correct
const int modeButtonPin = 25;//correct
const int masterTogglePin = 23;  
const int mpuInterruptPin = 26; //correct

// ---- PMW3610 SENSOR PINS ---- all correct
#define PIN_SDIO    27
#define PIN_SCLK    14
#define PIN_NCS     12
#define PIN_NRESET  13


const int scrollPinA = 18;//correct
const int scrollPinB = 19;//correct

// ---- AIR MOUSE SENSITIVITY CONFIG ----
#define SLOW_DIVIDER 100.0
#define FAST_DIVIDER 700.0
#define SPEED_THRESHOLD 115.0 
