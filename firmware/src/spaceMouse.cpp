// #include <Arduino.h>
// #include <WiFi.h>
// #include <WiFiUdp.h>
// #include <Wire.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_SSD1306.h>
// #include "SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h"
// #include "driver/rtc_io.h"

// // ==========================================
// // ⚠️ USER CONFIGURATION
// // ==========================================
// const char* ssid = "YOUR_WIFI_SSID";         
// const char* password = "YOUR_WIFI_PASSWORD"; 
// const char* targetIP = "255.255.255.255";        
// const int udpPort = 12345;                   
// // ==========================================

// WiFiUDP udp;

// // --- OLED & BATTERY CONFIG ---
// #define WAKE_BTN_PIN    GPIO_NUM_32 
// #define SCREEN_WIDTH    128 
// #define SCREEN_HEIGHT   32 
// #define OLED_RESET      -1 
// #define SCREEN_ADDRESS  0x3C 

// Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
// SFE_MAX1704X lipo;

// // --- UI STATE ---
// String currentMouseMode = "WAITING...";
// String currentOverlayText = "";
// unsigned long overlayClearTime = 0;
// unsigned long lastDisplayUpdate = 0;
// bool lipoConnected = false;

// void setup() {
//   Serial.begin(115200);
//   delay(100); // Give hardware and I2C a moment to stabilize

//   // Force explicit I2C pins and internal pull-ups for stability
//   pinMode(21, INPUT_PULLUP);
//   pinMode(22, INPUT_PULLUP);
//   Wire.begin(21, 22);
//   Wire.setTimeOut(150); // Prevent I2C from hanging the entire ESP32 if MAX17043 is missing

//   pinMode(WAKE_BTN_PIN, INPUT_PULLUP);

//   // Initialize MAX17043
//   lipoConnected = lipo.begin();
//   if (!lipoConnected) Serial.println(F("MAX17043 not detected! Running in degraded mode."));
  
//   esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
//   if (lipoConnected && wakeup_reason != ESP_SLEEP_WAKEUP_EXT0) {
//     delay(500); 
//     lipo.quickStart();
//     lipo.clearAlert();
//   }

//   // Initialize OLED
//   if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
//     Serial.println(F("SSD1306 config failed. Rebooting..."));
//     delay(1000); ESP.restart();
//   }
//   display.clearDisplay(); display.setTextSize(1);
//   display.setTextColor(SSD1306_WHITE); display.setCursor(0, 0);
//   display.println(F("System Ready...")); display.display();
//   delay(1000);

//   // Ready Deep Sleep Pins
//   rtc_gpio_pullup_en(WAKE_BTN_PIN);
//   rtc_gpio_pulldown_dis(WAKE_BTN_PIN);
//   esp_sleep_enable_ext0_wakeup(WAKE_BTN_PIN, 0);

//   if (wakeup_reason == ESP_SLEEP_WAKEUP_EXT0) {
//     unsigned long waitStart = millis();
//     while(digitalRead(WAKE_BTN_PIN) == LOW && millis() - waitStart < 3000) delay(10);
//   }

//   // Start UART connection to listen to the Air Mouse ESP32 (RX=16, TX=17)
//   Serial2.begin(115200, SERIAL_8N1, 16, 17);
  
//   Serial.println("\n--- BOOTING SPACE MOUSE (RELAY) ---");
//   Serial.println("Connecting to Wi-Fi...");
//   WiFi.setTxPower(WIFI_POWER_2dBm); // Diagnostic test: Limit WiFi power spike
//   WiFi.begin(ssid, password);
  
//   unsigned long wifiStart = millis();
//   while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 5000) {
//     delay(300); Serial.print(".");
//   }
// }

// void updateOLED() {
//   // Battery State Logic
//   static int batteryPercentage = 0;
//   static bool isCharging = false;
  
//   if (lipoConnected) {
//     batteryPercentage = (int)lipo.getSOC();
//     if (batteryPercentage > 100) batteryPercentage = 100;
//     if (batteryPercentage < 0) batteryPercentage = 0;

//     float rawVoltage = lipo.getVoltage();
//     static float currentVoltage = rawVoltage;
//     if (currentVoltage == 0.0) currentVoltage = rawVoltage; // init
//     currentVoltage = (currentVoltage * 0.8) + (rawVoltage * 0.2);
    
//     static float lastSteadyVoltage = currentVoltage;
//     static unsigned long lastVoltageCheckTime = millis();

//     if (abs(currentVoltage - lastSteadyVoltage) >= 0.08) {
//       isCharging = (currentVoltage > lastSteadyVoltage);
//       lastSteadyVoltage = currentVoltage;
//     }
//     if (millis() - lastVoltageCheckTime > 5000) {
//       if (abs(currentVoltage - lastSteadyVoltage) >= 0.02) {
//         isCharging = (currentVoltage > lastSteadyVoltage);
//       } else if (currentVoltage >= 4.15) {
//         isCharging = true;
//       }
//       lastSteadyVoltage = currentVoltage;
//       lastVoltageCheckTime = millis();
//     }
//   }

//   display.clearDisplay();
//   display.setTextSize(1);
//   display.setCursor(0, 0);
//   display.print(currentMouseMode);
  
//   display.setCursor(90, 0);
//   if (!lipoConnected) {
//     display.print(F("Bat:--%"));
//   } else {
//     if (isCharging) display.print(F("Chg:")); 
//     else display.print(F("Bat:"));
//     display.print(batteryPercentage); display.print(F("%"));
//   }

//   if (millis() < overlayClearTime && currentOverlayText != "") {
//     display.setTextSize(2);
//     display.setCursor(0, 14);
//     display.print(currentOverlayText);
//   }

//   display.display();
// }

// void loop() {
//   // Deep Sleep Reset Check
//   static unsigned long buttonPressStartTime = 0;
//   if (digitalRead(WAKE_BTN_PIN) == LOW) {
//     if (buttonPressStartTime == 0) buttonPressStartTime = millis();
//     else if (millis() - buttonPressStartTime > 2000) { 
//       display.clearDisplay(); display.setCursor(0, 10); display.setTextSize(1);
//       display.println(F("Shutting down...")); display.display();
//       while(digitalRead(WAKE_BTN_PIN) == LOW) delay(10);
//       display.ssd1306_command(SSD1306_DISPLAYOFF); 
//       esp_deep_sleep_start();
//     }
//   } else buttonPressStartTime = 0;

//   // OLED Refresh Loop (every 100ms)
//   if (millis() - lastDisplayUpdate > 100) {
//      updateOLED();
//      lastDisplayUpdate = millis();
//   }

//   // Check if the Air Mouse ESP32 has sent us any data over UART
//   if (Serial2.available()) {
//     String incomingMsg = Serial2.readStringUntil('\n');
//     incomingMsg.trim(); // remove \r or \n
    
//     // Parse UI Telemetry from Air Mouse
//     if (incomingMsg.startsWith("UI:")) {
//       String command = incomingMsg.substring(3); // remove "UI:"
//       int separatorIndex = command.indexOf(':');
//       if (separatorIndex != -1) {
//         String key = command.substring(0, separatorIndex);
//         String value = command.substring(separatorIndex + 1);
        
//         if (key == "MODE") {
//           if (currentMouseMode != value) {
//             currentMouseMode = value;
//             // Set an overlay to boldly declare mode change too
//             currentOverlayText = value;
//             overlayClearTime = millis() + 1500;
//           }
//         } 
//         else if (key == "BTN") {
//           currentOverlayText = value;
//           overlayClearTime = millis() + 1000;
//         }
//         else if (key == "DPI") {
//           currentOverlayText = "DPI: " + value;
//           overlayClearTime = millis() + 1500;
//         }
//       }
//       return; // DO NOT BROADCAST THIS OVER UDP
//     }

//     // Otherwise, broadcast the standard generic string over UDP
//     incomingMsg += "\n"; 
    
//     // Broadcast the exact string over UDP
//     if (WiFi.status() == WL_CONNECTED) {
//       udp.beginPacket(targetIP, udpPort);
//       udp.print(incomingMsg);
//       udp.endPacket();
      
//       // Optional: Print to serial monitor for debugging
//       Serial.print("Relayed: ");
//       Serial.print(incomingMsg);
//     }
//   }
// }