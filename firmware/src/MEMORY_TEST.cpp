#include <Arduino.h>

// ==========================================
// UNCOMMENT ONE OF THESE AT A TIME TO TEST
// ==========================================
// #define TEST_WIFI
// #define TEST_BLE
#define TEST_EDGE_IMPULSE
// ==========================================

#ifdef TEST_WIFI
#include <WiFi.h>
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
#endif

#ifdef TEST_BLE
#include <BleCombo.h>
#endif

#ifdef TEST_EDGE_IMPULSE
#include <five-gesture_v1_inferencing.h>
#endif

void printMemoryStats(const char* stage) {
    Serial.println("------------------------------------");
    Serial.printf("--- MEMORY STATS: %s ---\n", stage);
    
    uint32_t free_heap = ESP.getFreeHeap();
    
    // MALLOC_CAP_8BIT ensures we are looking at memory capable of storing data/variables
    uint32_t largest_block = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
    
    Serial.printf("Total Free Heap:       %u bytes (%.2f KB)\n", free_heap, free_heap / 1024.0);
    Serial.printf("Max Contiguous Block:  %u bytes (%.2f KB)\n", largest_block, largest_block / 1024.0);
    Serial.println("------------------------------------\n");
}

void setup() {
    Serial.begin(115200);
    delay(2000); 
    
    Serial.println("\n\n=== ESP32 MEMORY PROFILER STARTING ===");
    printMemoryStats("BASELINE (AFTER BOOT)");

#ifdef TEST_WIFI
    Serial.println("Initializing Wi-Fi...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    delay(1000); 
    printMemoryStats("AFTER WIFI INIT");
#endif

#ifdef TEST_BLE
    Serial.println("Initializing BLE Combo...");
    Keyboard.begin();
    Mouse.begin();
    delay(1000);
    printMemoryStats("AFTER BLE INIT");
#endif

#ifdef TEST_EDGE_IMPULSE
    Serial.println("Initializing Edge Impulse Inference...");
    ei_impulse_result_t result = { 0 };
    float dummy_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = { 0 };
    signal_t signal;
    numpy::signal_from_buffer(dummy_buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
    
    run_classifier(&signal, &result, false);
    printMemoryStats("AFTER EDGE IMPULSE");
#endif

    // CORRECTED: Preprocessor check for no tests selected
#if !defined(TEST_WIFI) && !defined(TEST_BLE) && !defined(TEST_EDGE_IMPULSE)
    Serial.println("⚠️ NO TEST SELECTED! Uncomment a #define at the top of the file.");
#endif
}

void loop() {
    delay(1000);
}