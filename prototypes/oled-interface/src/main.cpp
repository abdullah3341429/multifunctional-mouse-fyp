#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h"
#include "driver/rtc_io.h" // Required for configuring RTC pins during sleep

// --- Pin Definitions ---
#define WAKE_BTN_PIN    GPIO_NUM_32 // Must be an RTC GPIO for Deep Sleep wake
#define SCREEN_WIDTH    128 
#define SCREEN_HEIGHT   32 
#define OLED_RESET      -1 
#define SCREEN_ADDRESS  0x3C 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
SFE_MAX1704X lipo;

// Placeholder for your 4-in-1 input device modes
String currentMouseMode = "Air Mouse (WIP)";

void setup() {
  Serial.begin(115200);
  delay(100); // Give hardware and I2C a moment to stabilize
  Wire.begin();

  // Configure the wake button pin for normal active use
  pinMode(WAKE_BTN_PIN, INPUT_PULLUP);

  // Initialize MAX17043
  if (!lipo.begin()) {
    Serial.println(F("MAX17043 not detected. Check wiring."));
  }

  // --- WAKE UP LOGIC ---
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();

  if (wakeup_reason == ESP_SLEEP_WAKEUP_EXT0) {
    // Woke up from deep sleep via button
    Serial.println(F("Woke from Deep Sleep! Bypassing Quick-Start."));
    // We do NOT call quickStart() here so the ModelGauge algorithm keeps its history.
  } else {
    // Cold Boot (Battery just plugged in)
    Serial.println(F("Cold Boot. Initializing Fuel Gauge..."));
    delay(500); // Allow battery voltage to settle after ESP32 power-spike
    lipo.quickStart();
    lipo.clearAlert();
  }

  // Initialize Display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed. Rebooting..."));
    delay(1000);
    ESP.restart(); // Don't hang forever, reboot to try again
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("System Ready..."));
  display.display();
  delay(1000);

  // --- PREPARE FOR NEXT SLEEP ---
  // Enable internal pull-up on GPIO 33 specifically for the RTC domain during sleep
  rtc_gpio_pullup_en(WAKE_BTN_PIN);
  rtc_gpio_pulldown_dis(WAKE_BTN_PIN);
  
  // Tell ESP32 to wake up if GPIO 33 is pulled LOW (button pressed to GND)
  esp_sleep_enable_ext0_wakeup(WAKE_BTN_PIN, 0);

  // Wait for the user to release the button if they just woke it up (with timeout)
  if (wakeup_reason == ESP_SLEEP_WAKEUP_EXT0) {
    Serial.println(F("Waiting for button release..."));
    unsigned long waitStart = millis();
    while(digitalRead(WAKE_BTN_PIN) == LOW && millis() - waitStart < 3000) {
      delay(10);
    }
    Serial.println(F("Button released or timeout reached, starting normal operation."));
  }
}

void loop() {
  static unsigned long buttonPressStartTime = 0;

  // 1. Check if user wants to turn off the device (requires 2-second hold)
  if (digitalRead(WAKE_BTN_PIN) == LOW) {
    if (buttonPressStartTime == 0) {
      buttonPressStartTime = millis(); // Record when they started pressing
    } else if (millis() - buttonPressStartTime > 2000) { 
      // Button held for more than 2000ms (2 seconds)
      display.clearDisplay();
      display.setCursor(0, 10);
      display.setTextSize(1);
      display.println(F("Shutting down..."));
      display.display();
      
      // Wait for release so it doesn't immediately re-wake after sleeping
      while(digitalRead(WAKE_BTN_PIN) == LOW) { delay(10); }
      
      Serial.println(F("Entering Deep Sleep now."));
      
      // Physically turn off the OLED screen to save maximum battery
      display.ssd1306_command(SSD1306_DISPLAYOFF); 
      
      esp_deep_sleep_start(); // CPU stops here
    }
  } else {
    // Button is not pressed, reset the counter
    buttonPressStartTime = 0;
  }

  // 2. Read Battery Percentage
  int batteryPercentage = (int)lipo.getSOC();
  if (batteryPercentage > 100) batteryPercentage = 100;
  if (batteryPercentage < 0) batteryPercentage = 0;

  // 3. Read Charging State using Voltage (Software Approach)
  float rawVoltage = lipo.getVoltage();
  static float currentVoltage = rawVoltage;
  currentVoltage = (currentVoltage * 0.8) + (rawVoltage * 0.2);
 
  static float lastSteadyVoltage = currentVoltage;
  static bool isCharging = false;
  static unsigned long lastVoltageCheckTime = millis();

  // Instant detect plug-in/plug-out (voltage jumps/drops by > 80mV instantly)
  if (currentVoltage - lastSteadyVoltage >= 0.08) {
    isCharging = true;
    lastSteadyVoltage = currentVoltage;
  } else if (lastSteadyVoltage - currentVoltage >= 0.08) {
    isCharging = false;
    lastSteadyVoltage = currentVoltage;
  }

  // Slow trend detect over 5 seconds
  if (millis() - lastVoltageCheckTime > 5000) {
    if (currentVoltage - lastSteadyVoltage >= 0.02) {
      // 20mV slow increase means charging
      isCharging = true;
    } else if (lastSteadyVoltage - currentVoltage >= 0.02) {
      // 20mV slow decrease means discharging
      isCharging = false;
    } else if (currentVoltage >= 4.15) {
      // If voltage is holding steady but very high, it is fully charged/plugged in
      isCharging = true;
    }
    lastSteadyVoltage = currentVoltage;
    lastVoltageCheckTime = millis();
  }

  // --- Update Display ---
  display.clearDisplay();

  // Battery Level (Top Right)
  display.setTextSize(1);
  display.setCursor(75, 0); 
  if (isCharging) {
    display.print(F("Chg: ")); 
  } else {
    display.print(F("Bat: "));
  }
  display.print(batteryPercentage);
  display.print(F("%"));

  // Mouse Type Placeholder (Top Left & Center)
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("Mode:"));
  
  display.setTextSize(1); // Kept at size 1 so "Air Mouse (WIP)" fits
  display.setCursor(0, 16); 
  display.print(currentMouseMode);

  display.display();

  delay(100); 
}