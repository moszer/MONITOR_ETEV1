#ifndef ROTARY_ENCODER_H_
#define ROTARY_ENCODER_H_

#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

// Rotary encoder events
typedef enum {
    ROTARY_ENCODER_EVENT_CLOCKWISE,
    ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE,
    ROTARY_ENCODER_EVENT_BUTTON_PRESSED,
    ROTARY_ENCODER_EVENT_BUTTON_RELEASED,
    ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS
} rotary_encoder_event_t;

// Rotary encoder configuration
typedef struct {
    gpio_num_t clk_pin;          // CLK pin (A phase)
    gpio_num_t dt_pin;           // DT pin (B phase)  
    gpio_num_t sw_pin;           // SW pin (button)
    bool enable_half_steps;      // Enable half-step mode for higher resolution
    uint32_t long_press_ms;      // Long press threshold in milliseconds (0 = disable)
    QueueHandle_t event_queue;   // Queue to receive events (optional)
} rotary_encoder_config_t;

// Rotary encoder handle
typedef struct {
    gpio_num_t clk_pin;
    gpio_num_t dt_pin;
    gpio_num_t sw_pin;
    bool enable_half_steps;
    uint32_t long_press_ms;
    
    // Internal state
    int32_t position;
    uint8_t last_state;
    bool button_pressed;
    uint32_t button_press_time;
    uint32_t last_event_time;    // For debouncing
    QueueHandle_t event_queue;
    
    // Interrupt handles
    bool interrupts_installed;
} rotary_encoder_handle_t;

/**
 * @brief Initialize rotary encoder
 * 
 * @param handle Pointer to rotary encoder handle
 * @param config Pointer to configuration structure
 * @return esp_err_t ESP_OK on success
 */
esp_err_t rotary_encoder_init(rotary_encoder_handle_t *handle, const rotary_encoder_config_t *config);

/**
 * @brief Get current encoder position
 * 
 * @param handle Pointer to rotary encoder handle
 * @return int32_t Current position (increments/decrements based on rotation)
 */
int32_t rotary_encoder_get_position(rotary_encoder_handle_t *handle);

/**
 * @brief Reset encoder position to zero
 * 
 * @param handle Pointer to rotary encoder handle
 * @return esp_err_t ESP_OK on success
 */
esp_err_t rotary_encoder_reset_position(rotary_encoder_handle_t *handle);

/**
 * @brief Set encoder position to specific value
 * 
 * @param handle Pointer to rotary encoder handle
 * @param position New position value
 * @return esp_err_t ESP_OK on success
 */
esp_err_t rotary_encoder_set_position(rotary_encoder_handle_t *handle, int32_t position);

/**
 * @brief Check if button is currently pressed
 * 
 * @param handle Pointer to rotary encoder handle
 * @return true if button is pressed, false otherwise
 */
bool rotary_encoder_is_button_pressed(rotary_encoder_handle_t *handle);

/**
 * @brief Get next event from queue (non-blocking)
 * 
 * @param handle Pointer to rotary encoder handle
 * @param event Pointer to store the event
 * @return esp_err_t ESP_OK if event received, ESP_ERR_NOT_FOUND if no event
 */
esp_err_t rotary_encoder_get_event(rotary_encoder_handle_t *handle, rotary_encoder_event_t *event);

/**
 * @brief Wait for next event from queue (blocking)
 * 
 * @param handle Pointer to rotary encoder handle
 * @param event Pointer to store the event
 * @param timeout_ms Timeout in milliseconds (portMAX_DELAY for infinite)
 * @return esp_err_t ESP_OK if event received, ESP_ERR_TIMEOUT if timeout
 */
esp_err_t rotary_encoder_wait_event(rotary_encoder_handle_t *handle, rotary_encoder_event_t *event, uint32_t timeout_ms);

/**
 * @brief Deinitialize rotary encoder and free resources
 * 
 * @param handle Pointer to rotary encoder handle
 * @return esp_err_t ESP_OK on success
 */
esp_err_t rotary_encoder_deinit(rotary_encoder_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif /* ROTARY_ENCODER_H_ */
