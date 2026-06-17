#include "ai_gesture_handler.h"
#include <five-gesture_v1_inferencing.h>
#include <BleCombo.h>
#include "mpu_handler.h"
#include "button_handler.h"

#define N_SENSORS 7 

typedef struct{
    const char *name;
    float *value;
    uint8_t (*poll_sensor)(void);
    bool (*init_sensor)(void);
    int8_t status;
} eiSensors;

static float ai_data[N_SENSORS];
static int8_t fusion_sensors[N_SENSORS];
static int fusion_ix = 0;
static bool debug_nn = false;
static bool isRecordingGesture = false;

int label_buffer[3] = {-1, -1, -1}; 
int buffer_count = 0;              
int CIRCLE_INDEX = 0;              
int IDLE_INDEX = 2;

// --- Forward Declarations ---
uint8_t poll_IMU_Wrapper();
bool init_IMU_Wrapper();
uint8_t poll_ADC_Wrapper();
bool init_ADC_Wrapper();
int run_inference_and_get_max();
void process_logic(int new_reading);
void execute_gesture_action(int gesture_index);

// --- EI Sensor Struct ---
eiSensors sensors[] =
{
    "ax", &ai_data[0], &poll_IMU_Wrapper, &init_IMU_Wrapper, -1,
    "ay", &ai_data[1], &poll_IMU_Wrapper, &init_IMU_Wrapper, -1,
    "az", &ai_data[2], &poll_IMU_Wrapper, &init_IMU_Wrapper, -1,
    "gx", &ai_data[3], &poll_IMU_Wrapper, &init_IMU_Wrapper, -1,
    "gy", &ai_data[4], &poll_IMU_Wrapper, &init_IMU_Wrapper, -1,
    "gz", &ai_data[5], &poll_IMU_Wrapper, &init_IMU_Wrapper, -1,
    "adc", &ai_data[6], &poll_ADC_Wrapper, &init_ADC_Wrapper, -1,
};

static int8_t ei_find_axis(char *axis_name) {
    int ix;
    for(ix = 0; ix < N_SENSORS; ix++) {
        if(strstr(axis_name, sensors[ix].name)) return ix;
    }
    return -1;
}

static bool ei_connect_fusion_list(const char *input_list) {
    char *buff;
    char *input_string = (char *)ei_malloc(strlen(input_list) + 1);
    if (input_string == NULL) return false;
    memset(input_string, 0, strlen(input_list) + 1);
    strncpy(input_string, input_list, strlen(input_list));
    memset(fusion_sensors, 0, N_SENSORS);
    fusion_ix = 0;
    buff = strtok(input_string, "+");

    while (buff != NULL) {
        int8_t found_axis = ei_find_axis(buff);
        if(found_axis >= 0) {
            if(fusion_ix < N_SENSORS) {
                fusion_sensors[fusion_ix++] = found_axis;
                sensors[found_axis].status = 0;
            }
        }
        buff = strtok(NULL, "+ ");
    }
    ei_free(input_string);
    return true;
}

uint8_t poll_IMU_Wrapper() {
    poll_IMU_AI(ai_data);
    return 0;
}

bool init_IMU_Wrapper() {
    return true; // Already initialized in setup() by mpu_handler
}

uint8_t poll_ADC_Wrapper() {
    ai_data[6] = 0.0; // Unused or replace with analogRead if necessary
    return 0;
}

bool init_ADC_Wrapper() {
    return true;
}

void initAIGestures() {
    if(ei_connect_fusion_list(EI_CLASSIFIER_FUSION_AXES_STRING) == false) {
        ei_printf("ERR: Errors in sensor list detected\r\n");
        return;
    }

    for(int i = 0; i < fusion_ix; i++) {
        int sensor_ix = fusion_sensors[i];
        sensors[sensor_ix].status = 1; // Assuming success as MPU is tested locally
    }
    ei_printf("Edge Impulse Fusion Link Init Complete.\n");
}

void setAIGestureRecordingState(bool recording) {
    if (!recording && isRecordingGesture) {
        // Reset buffers when released
        buffer_count = 0;
        label_buffer[0] = -1;
        label_buffer[1] = -1;
        label_buffer[2] = -1;
    }
    isRecordingGesture = recording;
}

bool isAIGestureRecording() {
    return isRecordingGesture;
}

void executeAIGestureInference() {
    // FIFO mutual exclusion: only poll hardware when AI is actively recording.
    // When NOT recording, the main loop's pollMPU_Once() owns the FIFO.
    if (!isRecordingGesture) return;

    poll_IMU_Wrapper();

    static unsigned long last_inference_time = 0;
    if (millis() - last_inference_time > EI_CLASSIFIER_INTERVAL_MS) {
        int prediction_index = run_inference_and_get_max();
        
        if (prediction_index != -1) {
            process_logic(prediction_index);
            last_inference_time = millis();
        }
    }
}

int run_inference_and_get_max() {
    float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = { 0 };

    for (size_t ix = 0; ix < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE; ix += EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME) {
        int64_t next_tick = (int64_t)micros() + ((int64_t)EI_CLASSIFIER_INTERVAL_MS * 1000);

        for(int i = 0; i < fusion_ix; i++) {
            if (sensors[fusion_sensors[i]].status == 1) {
                sensors[fusion_sensors[i]].poll_sensor();
                sensors[fusion_sensors[i]].status = 2;
            }
            if (sensors[fusion_sensors[i]].status == 2) {
                buffer[ix + i] = *sensors[fusion_sensors[i]].value;
                sensors[fusion_sensors[i]].status = 1;
            }
        }

        while ((int64_t)micros() < next_tick) {
            poll_IMU_Wrapper();
        }
    }

    signal_t signal;
    int err = numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
    if (err != 0) return -1;

    ei_impulse_result_t result = { 0 };
    err = run_classifier(&signal, &result, debug_nn);
    if (err != EI_IMPULSE_OK) return -1;

    float max_score = 0.0;
    int max_index = -1;

    for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
        if (result.classification[ix].value > max_score) {
            max_score = result.classification[ix].value;
            max_index = ix;
        }
    }

    return max_index;
}

void process_logic(int new_reading) {
    if (buffer_count < 3) {
        label_buffer[buffer_count] = new_reading;
        buffer_count++;
    } else {
        label_buffer[0] = label_buffer[1];
        label_buffer[1] = label_buffer[2];
        label_buffer[2] = new_reading;
    }

    if (buffer_count < 2) return;

    if (label_buffer[0] != IDLE_INDEX && label_buffer[0] != -1) {
        if (label_buffer[1] == label_buffer[0]) {
            execute_gesture_action(label_buffer[0]);
            
            buffer_count = 0;
            label_buffer[0] = -1; label_buffer[1] = -1; label_buffer[2] = -1;
            return;
        }
    }

    if (buffer_count < 3) return;

    if (label_buffer[0] == label_buffer[1] && label_buffer[1] == label_buffer[2]) {
        if (label_buffer[0] == IDLE_INDEX) {
            buffer_count = 0; 
            return;
        } else {
            execute_gesture_action(label_buffer[0]);
            buffer_count = 0;
            return;
        }
    }

    if (label_buffer[0] == IDLE_INDEX && 
        label_buffer[1] == IDLE_INDEX && 
        label_buffer[2] != IDLE_INDEX) {
        
        label_buffer[0] = label_buffer[1];
        label_buffer[1] = label_buffer[2];
        buffer_count = 2; 
        return; 
    }

    int final_output = -1;
    if (label_buffer[1] == CIRCLE_INDEX) final_output = CIRCLE_INDEX;
    else if (label_buffer[2] == CIRCLE_INDEX) final_output = CIRCLE_INDEX;
    else final_output = label_buffer[1];

    execute_gesture_action(final_output);
    
    buffer_count = 0;
    label_buffer[0] = -1; label_buffer[1] = -1; label_buffer[2] = -1;
}

void execute_gesture_action(int gesture_index) {
    if (gesture_index >= 0 && gesture_index < EI_CLASSIFIER_LABEL_COUNT) {
        ei_printf("GESTURE DETECTED: %s\n", ei_classifier_inferencing_categories[gesture_index]);
    }

    if (Keyboard.isConnected()) {
        if (gesture_index == 0) { // CIRCLE -> Snipping Tool
            Keyboard.press(KEY_LEFT_GUI); Keyboard.press(KEY_LEFT_SHIFT); Keyboard.press('s');
            delay(100); Keyboard.releaseAll();
        }
        else if (gesture_index == 1) { // FORWARD -> Clipboard
            Keyboard.press(KEY_LEFT_GUI); Keyboard.press('v');
            delay(100); Keyboard.releaseAll();
        }
        else if (gesture_index == 3) { // LEFTRIGHT -> Alt+Tab
            Keyboard.press(KEY_LEFT_ALT); Keyboard.press(KEY_TAB);
            delay(100); Keyboard.releaseAll();
        }
        else if (gesture_index == 4) { // UPDOWN -> Task View
            Keyboard.press(KEY_LEFT_GUI); Keyboard.press(KEY_TAB);
            delay(100); Keyboard.releaseAll();
        }
    }
}
