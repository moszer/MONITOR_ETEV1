/*
 * Rotary Encoder Example
 * 
 * This example demonstrates how to use the rotary encoder component
 * with event handling and position tracking.
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "rotary_encoder.h"

static const char *TAG = "ENCODER_EXAMPLE";

// Encoder configuration
#define ENCODER_CLK_PIN     GPIO_NUM_5
#define ENCODER_DT_PIN      GPIO_NUM_6  
#define ENCODER_SW_PIN      GPIO_NUM_7

// Global encoder handle
static rotary_encoder_handle_t encoder;
static QueueHandle_t encoder_queue;

void encoder_event_task(void *pvParameters) {
    rotary_encoder_event_t event;
    int32_t position;
    
    ESP_LOGI(TAG, "Encoder event task started");
    
    while (1) {
        // Wait for encoder events
        if (rotary_encoder_wait_event(&encoder, &event, portMAX_DELAY) == ESP_OK) {
            position = rotary_encoder_get_position(&encoder);
            
            switch (event) {
                case ROTARY_ENCODER_EVENT_CLOCKWISE:
                    ESP_LOGI(TAG, "🔄 Clockwise rotation - Position: %ld", position);
                    break;
                    
                case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                    ESP_LOGI(TAG, "🔄 Counter-clockwise rotation - Position: %ld", position);
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_PRESSED:
                    ESP_LOGI(TAG, "🔘 Button pressed - Position: %ld", position);
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                    ESP_LOGI(TAG, "⚪ Button released - Position: %ld", position);
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                    ESP_LOGI(TAG, "🔴 Button LONG PRESS - Resetting position to 0");
                    rotary_encoder_reset_position(&encoder);
                    break;
                    
                default:
                    ESP_LOGW(TAG, "Unknown event: %d", event);
                    break;
            }
        }
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Rotary Encoder Example Starting...");
    
    // Create event queue
    encoder_queue = xQueueCreate(20, sizeof(rotary_encoder_event_t));
    if (!encoder_queue) {
        ESP_LOGE(TAG, "Failed to create encoder queue");
        return;
    }
    
    // Configure rotary encoder
    rotary_encoder_config_t config = {
        .clk_pin = ENCODER_CLK_PIN,
        .dt_pin = ENCODER_DT_PIN,
        .sw_pin = ENCODER_SW_PIN,
        .enable_half_steps = false,     // Standard resolution
        .long_press_ms = 2000,          // 2 second long press
        .event_queue = encoder_queue
    };
    
    // Initialize encoder
    esp_err_t ret = rotary_encoder_init(&encoder, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize rotary encoder: %s", esp_err_to_name(ret));
        return;
    }
    
    ESP_LOGI(TAG, "Rotary encoder initialized successfully");
    ESP_LOGI(TAG, "CLK: GPIO%d, DT: GPIO%d, SW: GPIO%d", 
             ENCODER_CLK_PIN, ENCODER_DT_PIN, ENCODER_SW_PIN);
    ESP_LOGI(TAG, "Try rotating the encoder and pressing the button!");
    ESP_LOGI(TAG, "Long press (2s) to reset position to 0");
    
    // Create task to handle encoder events
    xTaskCreate(encoder_event_task, "encoder_events", 4096, NULL, 5, NULL);
    
    // Main loop - demonstrate polling method
    int32_t last_position = 0;
    while (1) {
        int32_t current_position = rotary_encoder_get_position(&encoder);
        
        // Check for position changes (alternative to event system)
        if (current_position != last_position) {
            ESP_LOGI(TAG, "📍 Position changed: %ld -> %ld (diff: %ld)", 
                     last_position, current_position, current_position - last_position);
            last_position = current_position;
        }
        
        // Check button state (polling method)
        static bool last_button_state = false;
        bool current_button_state = rotary_encoder_is_button_pressed(&encoder);
        if (current_button_state != last_button_state) {
            ESP_LOGI(TAG, "🔘 Button state changed: %s", 
                     current_button_state ? "PRESSED" : "RELEASED");
            last_button_state = current_button_state;
        }
        
        vTaskDelay(pdMS_TO_TICKS(100)); // Check every 100ms
    }
}
