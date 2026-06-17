#include <Arduino.h>
#include "button_handler.h"
#include "config.h"

volatile int encoderCount = 0;
int lastEncoded = 0;

bool lastMasterToggleState = false;
bool lastModeState = false;
bool lastLeftState = false;
bool lastRightState = false;
bool lastComboState = false;
bool currentLeftState = false;
bool currentRightState = false;
bool currentCombo = false;
bool isModePressed = false;
bool isTogglePressed = false;

void IRAM_ATTR updateEncoder() {
  int MSB = digitalRead(scrollPinA);
  int LSB = digitalRead(scrollPinB);

  int encoded = (MSB << 1) | LSB;
  int sum = (lastEncoded << 2) | encoded;

  if(sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011) encoderCount++;
  if(sum == 0b1110 || sum == 0b1000 || sum == 0b0001 || sum == 0b0111) encoderCount--;

  lastEncoded = encoded;
}

void initButtons() {
  pinMode(LEFT_BTN_PIN, INPUT_PULLUP);
  pinMode(RIGHT_BTN_PIN, INPUT_PULLUP);
  pinMode(modeButtonPin, INPUT_PULLUP);
  pinMode(masterTogglePin, INPUT_PULLUP);
  
  pinMode(scrollPinA, INPUT_PULLUP);
  pinMode(scrollPinB, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(scrollPinA), updateEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(scrollPinB), updateEncoder, CHANGE);
}

void readPinsInstantly() {
  isTogglePressed = !digitalRead(masterTogglePin);
  currentLeftState = !digitalRead(LEFT_BTN_PIN);
  currentRightState = !digitalRead(RIGHT_BTN_PIN);
  currentCombo = (currentLeftState && currentRightState);
  isModePressed = !digitalRead(modeButtonPin);
}

void updateButtonStates() {
  lastMasterToggleState = isTogglePressed;
  lastComboState = currentCombo;
  lastLeftState = currentLeftState;
  lastRightState = currentRightState;
  lastModeState = isModePressed;
}
