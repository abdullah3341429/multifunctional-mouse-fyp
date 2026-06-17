#include <Arduino.h>
#include <Wire.h>
#include "SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h"

// Define the MAX17043 fuel gauge object
SFE_MAX1704X lipo;

void setup() {
  Serial.begin(115200);
  
  // Initialize I2C. Default ESP32 I2C pins are SDA=GPIO21, SCL=GPIO22.
  Wire.begin(); 
  
  // Set up the MAX17043 lipo fuel gauge
  if (!lipo.begin()) {
    Serial.println("MAX17043 not detected. Please check wiring.");
  } else {
    Serial.println("MAX17043 Battery Monitor starting...");
    // quickStart resets the MAX17043 and restarts the SOC algorithm
    lipo.quickStart();
    lipo.clearAlert();
  }
}

void loop() {
  // Read voltage and percentage
  float voltage = lipo.getVoltage();
  float percentage = lipo.getSOC();
  
  Serial.print("Battery Voltage: ");
  Serial.print(voltage, 2);
  Serial.print(" V | Percentage: ");
  Serial.print(percentage, 1);
  Serial.println(" %");
  
  delay(2000);
}