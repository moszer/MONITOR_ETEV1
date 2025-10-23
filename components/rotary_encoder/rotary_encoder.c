#include "rotary_encoder.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include <string.h>

static const char *TAG = "ROTARY_ENCODER";

// Global handle for ISR access (single encoder support)
static rotary_encoder_handle_t *g_encoder_handle = NULL;

// ULTRA FAST ISR handler - optimized for instant response
static void IRAM_ATTR rotary_encoder_isr_handler(void *arg) {
    rotary_encoder_handle_t *handle = (rotary_encoder_handle_t *)arg;
    if (!handle) return;
    
    // Fast debouncing - minimal delay for instant response
    uint32_t current_time = esp_timer_get_time() / 1000; // Convert to ms
    
    // Reduced debounce time for faster response (3ms is optimal)
    if (current_time - handle->last_event_time < 3) {
        return;
    }
    
    // Read CLK state first for validation
    bool clk_state = gpio_get_level(handle->clk_pin);
    
    // Only process on CLK falling edge (should be 0 now)
    if (clk_state != 0) {
        return; // Not a falling edge, ignore
    }
    
    // Minimal stabilization delay (10μs is enough)
    esp_rom_delay_us(10);
    
    // Read DT for direction detection
    bool dt_state = gpio_get_level(handle->dt_pin);
    
    rotary_encoder_event_t event;
    if (dt_state) {
        // DT high when CLK falls = clockwise rotation
        handle->position++;
        event = ROTARY_ENCODER_EVENT_CLOCKWISE;
    } else {
        // DT low when CLK falls = counter-clockwise rotation
        handle->position--;
        event = ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE;
    }
    
    handle->last_event_time = current_time;
    
    // Send event to queue if available
    if (handle->event_queue) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(handle->event_queue, &event, &xHigherPriorityTaskWoken);
        if (xHigherPriorityTaskWoken) {
            portYIELD_FROM_ISR();
        }
    }
}

// FAST button ISR handler - optimized for quick response
static void IRAM_ATTR rotary_encoder_button_isr_handler(void *arg) {
    rotary_encoder_handle_t *handle = (rotary_encoder_handle_t *)arg;
    if (!handle) return;
    
    bool button_state = !gpio_get_level(handle->sw_pin); // Active low
    uint32_t current_time = esp_timer_get_time() / 1000; // Convert to ms
    
    // Faster button debouncing for responsive UI
    static uint32_t last_button_time = 0;
    if (current_time - last_button_time < 30) { // Reduced to 30ms for faster response
        return;
    }
    last_button_time = current_time;
    
    if (button_state && !handle->button_pressed) {
        // Button pressed
        handle->button_pressed = true;
        handle->button_press_time = current_time;
        
        if (handle->event_queue) {
            rotary_encoder_event_t event = ROTARY_ENCODER_EVENT_BUTTON_PRESSED;
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            xQueueSendFromISR(handle->event_queue, &event, &xHigherPriorityTaskWoken);
            if (xHigherPriorityTaskWoken) {
                portYIELD_FROM_ISR();
            }
        }
    } else if (!button_state && handle->button_pressed) {
        // Button released
        handle->button_pressed = false;
        uint32_t press_duration = current_time - handle->button_press_time;
        
        // Only process release if minimum press duration met (avoid bounce)
        if (press_duration >= 10) { // Reduced to 10ms for faster response
            if (handle->event_queue) {
                rotary_encoder_event_t event;
                if (handle->long_press_ms > 0 && press_duration >= handle->long_press_ms) {
                    event = ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS;
                } else {
                    event = ROTARY_ENCODER_EVENT_BUTTON_RELEASED;
                }
                BaseType_t xHigherPriorityTaskWoken = pdFALSE;
                xQueueSendFromISR(handle->event_queue, &event, &xHigherPriorityTaskWoken);
                if (xHigherPriorityTaskWoken) {
                    portYIELD_FROM_ISR();
                }
            }
        }
    }
}

esp_err_t rotary_encoder_init(rotary_encoder_handle_t *handle, const rotary_encoder_config_t *config) {
    if (!handle || !config) {
        ESP_LOGE(TAG, "Invalid parameters");
        return ESP_ERR_INVALID_ARG;
    }
    
    // Validate GPIO pins
    if (!GPIO_IS_VALID_GPIO(config->clk_pin) || 
        !GPIO_IS_VALID_GPIO(config->dt_pin) || 
        !GPIO_IS_VALID_GPIO(config->sw_pin)) {
        ESP_LOGE(TAG, "Invalid GPIO pins");
        return ESP_ERR_INVALID_ARG;
    }
    
    // Initialize handle
    memset(handle, 0, sizeof(rotary_encoder_handle_t));
    handle->clk_pin = config->clk_pin;
    handle->dt_pin = config->dt_pin;
    handle->sw_pin = config->sw_pin;
    handle->enable_half_steps = config->enable_half_steps;
    handle->long_press_ms = config->long_press_ms;
    handle->event_queue = config->event_queue;
    handle->position = 0;
    handle->button_pressed = false;
    
    // Configure CLK pin - optimized for clean signal detection
    gpio_config_t clk_config = {
        .pin_bit_mask = (1ULL << config->clk_pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE  // Only falling edge for clean detection
    };
    ESP_ERROR_CHECK(gpio_config(&clk_config));
    
    // Configure DT pin - no interrupt, optimized for stable reading
    gpio_config_t dt_config = {
        .pin_bit_mask = (1ULL << config->dt_pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE  // No interrupt - read in CLK ISR
    };
    ESP_ERROR_CHECK(gpio_config(&dt_config));
    
    // Configure SW pin with enhanced debouncing
    gpio_config_t sw_config = {
        .pin_bit_mask = (1ULL << config->sw_pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE  // Both edges for press/release detection
    };
    ESP_ERROR_CHECK(gpio_config(&sw_config));
    
    // Add GPIO input filter for noise reduction (if supported)
    gpio_set_intr_type(config->clk_pin, GPIO_INTR_NEGEDGE);
    gpio_set_intr_type(config->sw_pin, GPIO_INTR_ANYEDGE);
    
    // Initialize timing
    handle->last_event_time = 0;
    
    // Install ISR service if not already installed
    esp_err_t ret = gpio_install_isr_service(0);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "Failed to install ISR service: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Add ISR handlers - only CLK pin triggers rotation ISR
    ESP_ERROR_CHECK(gpio_isr_handler_add(config->clk_pin, rotary_encoder_isr_handler, handle));
    ESP_ERROR_CHECK(gpio_isr_handler_add(config->sw_pin, rotary_encoder_button_isr_handler, handle));
    
    handle->interrupts_installed = true;
    g_encoder_handle = handle; // Store global reference
    
    ESP_LOGI(TAG, "Rotary encoder initialized on CLK=%d, DT=%d, SW=%d", 
             config->clk_pin, config->dt_pin, config->sw_pin);
    
    return ESP_OK;
}

int32_t rotary_encoder_get_position(rotary_encoder_handle_t *handle) {
    if (!handle) return 0;
    return handle->position;
}

esp_err_t rotary_encoder_reset_position(rotary_encoder_handle_t *handle) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    handle->position = 0;
    return ESP_OK;
}

esp_err_t rotary_encoder_set_position(rotary_encoder_handle_t *handle, int32_t position) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    handle->position = position;
    return ESP_OK;
}

bool rotary_encoder_is_button_pressed(rotary_encoder_handle_t *handle) {
    if (!handle) return false;
    return !gpio_get_level(handle->sw_pin); // Active low
}

esp_err_t rotary_encoder_get_event(rotary_encoder_handle_t *handle, rotary_encoder_event_t *event) {
    if (!handle || !event || !handle->event_queue) {
        return ESP_ERR_INVALID_ARG;
    }
    
    if (xQueueReceive(handle->event_queue, event, 0) == pdTRUE) {
        return ESP_OK;
    }
    
    return ESP_ERR_NOT_FOUND;
}

esp_err_t rotary_encoder_wait_event(rotary_encoder_handle_t *handle, rotary_encoder_event_t *event, uint32_t timeout_ms) {
    if (!handle || !event || !handle->event_queue) {
        return ESP_ERR_INVALID_ARG;
    }
    
    TickType_t timeout_ticks = (timeout_ms == UINT32_MAX) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    
    if (xQueueReceive(handle->event_queue, event, timeout_ticks) == pdTRUE) {
        return ESP_OK;
    }
    
    return ESP_ERR_TIMEOUT;
}

esp_err_t rotary_encoder_deinit(rotary_encoder_handle_t *handle) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    if (handle->interrupts_installed) {
        gpio_isr_handler_remove(handle->clk_pin);
        gpio_isr_handler_remove(handle->sw_pin);
        handle->interrupts_installed = false;
    }
    
    // Reset GPIO pins to default state
    gpio_reset_pin(handle->clk_pin);
    gpio_reset_pin(handle->dt_pin);
    gpio_reset_pin(handle->sw_pin);
    
    if (g_encoder_handle == handle) {
        g_encoder_handle = NULL;
    }
    
    ESP_LOGI(TAG, "Rotary encoder deinitialized");
    return ESP_OK;
}
