#pragma once

#include <Arduino.h>

void initAIGestures();
void executeAIGestureInference();
void setAIGestureRecordingState(bool isRecording);
bool isAIGestureRecording();
