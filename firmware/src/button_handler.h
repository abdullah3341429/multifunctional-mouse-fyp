#pragma once

// External variables managed by button handler
extern volatile int encoderCount;
extern int lastEncoded;

extern bool lastMasterToggleState;
extern bool lastModeState;
extern bool lastLeftState;
extern bool lastRightState;
extern bool lastComboState;
extern bool currentLeftState;
extern bool currentRightState;
extern bool currentCombo;
extern bool isModePressed;
extern bool isTogglePressed;

// Function declarations
void initButtons();
void readPinsInstantly();
void updateButtonStates();
