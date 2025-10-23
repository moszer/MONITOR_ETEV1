#include "rgb_led.h"
#include "config.h"
#include "driver/rmt_tx.h"
#include "led_strip_encoder.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>

#define TAG "RGB_LED"

// WS2812B timing (in nanoseconds)
#define WS2812_T0H_NS   350
#define WS2812_T0L_NS   900
#define WS2812_T1H_NS   900
#define WS2812_T1L_NS   350
#define WS2812_RESET_US 280

// RMT configuration
static rmt_channel_handle_t led_chan = NULL;
static rmt_encoder_handle_t led_encoder = NULL;
static rmt_transmit_config_t tx_config = {
    .loop_count = 0, // no loop
};

// Current LED state
static rgb_color_t current_color = {0, 0, 0};
static uint8_t current_brightness = 100;
static bool led_is_on = false;

/**
 * @brief Apply brightness to color
 */
static rgb_color_t apply_brightness(rgb_color_t color, uint8_t brightness) {
    if (brightness > 100) brightness = 100;
    
    rgb_color_t result;
    result.r = (color.r * brightness) / 100;
    result.g = (color.g * brightness) / 100;
    result.b = (color.b * brightness) / 100;
    return result;
}

/**
 * @brief Send color data to WS2812 LED
 */
static esp_err_t send_color(rgb_color_t color) {
    // WS2812 expects GRB format
    uint8_t led_data[3] = {color.g, color.r, color.b};
    
    if (led_chan == NULL) {
        ESP_LOGE(TAG, "LED channel not initialized!");
        return ESP_ERR_INVALID_STATE;
    }
    
    // Only log non-zero colors to reduce spam
    if (color.r > 0 || color.g > 0 || color.b > 0) {
        ESP_LOGI(TAG, "RGB: R=%d G=%d B=%d", color.r, color.g, color.b);
    }
    
    esp_err_t ret = rmt_transmit(led_chan, led_encoder, led_data, sizeof(led_data), &tx_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to transmit: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Wait for transmission to complete
    ret = rmt_tx_wait_all_done(led_chan, 100);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to wait: %s", esp_err_to_name(ret));
    }
    
    return ret;
}

/**
 * @brief Initialize RGB LED (WS2812B)
 */
esp_err_t rgb_led_init(void) {
    ESP_LOGI(TAG, "Initializing RGB LED on GPIO%d...", RGB_LED_GPIO);
    
    // Configure RMT TX channel
    rmt_tx_channel_config_t tx_chan_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = RGB_LED_GPIO,
        .mem_block_symbols = 64,
        .resolution_hz = 10000000, // 10MHz, 1 tick = 0.1us
        .trans_queue_depth = 4,
        .flags.invert_out = false,
        .flags.with_dma = false,
    };
    
    esp_err_t ret = rmt_new_tx_channel(&tx_chan_config, &led_chan);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create RMT TX channel: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Create LED strip encoder
    led_strip_encoder_config_t encoder_config = {
        .resolution = tx_chan_config.resolution_hz,
    };
    
    ret = rmt_new_led_strip_encoder(&encoder_config, &led_encoder);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create LED strip encoder: %s", esp_err_to_name(ret));
        rmt_del_channel(led_chan);
        return ret;
    }
    
    // Enable RMT channel
    ret = rmt_enable(led_chan);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable RMT channel: %s", esp_err_to_name(ret));
        rmt_del_encoder(led_encoder);
        rmt_del_channel(led_chan);
        return ret;
    }
    
    // Test LED with color sequence
    ESP_LOGI(TAG, "Testing RGB LED...");
    
    // Test RED
    ESP_LOGI(TAG, "Test: RED");
    rgb_led_set_color(RGB_COLOR_RED);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // Test GREEN
    ESP_LOGI(TAG, "Test: GREEN");
    rgb_led_set_color(RGB_COLOR_GREEN);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // Test BLUE
    ESP_LOGI(TAG, "Test: BLUE");
    rgb_led_set_color(RGB_COLOR_BLUE);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // Turn off
    ESP_LOGI(TAG, "Test: OFF");
    rgb_led_off();
    
    ESP_LOGI(TAG, "RGB LED initialized successfully on GPIO%d", RGB_LED_GPIO);
    return ESP_OK;
}

/**
 * @brief Set RGB LED color
 */
esp_err_t rgb_led_set_color(rgb_color_t color) {
    current_color = color;
    rgb_color_t adjusted = apply_brightness(color, current_brightness);
    return send_color(adjusted);
}

/**
 * @brief Set RGB LED color with brightness
 */
esp_err_t rgb_led_set_color_brightness(rgb_color_t color, uint8_t brightness) {
    current_color = color;
    current_brightness = brightness;
    rgb_color_t adjusted = apply_brightness(color, brightness);
    return send_color(adjusted);
}

/**
 * @brief Turn off RGB LED
 */
esp_err_t rgb_led_off(void) {
    return send_color(RGB_COLOR_OFF);
}

/**
 * @brief Flash RGB LED with specified color and duration
 */
esp_err_t rgb_led_flash(rgb_color_t color, uint32_t duration_ms) {
    // Set the color
    esp_err_t ret = rgb_led_set_color(color);
    if (ret != ESP_OK) return ret;
    
    led_is_on = true;
    
    // Delay for the flash duration
    vTaskDelay(pdMS_TO_TICKS(duration_ms));
    
    // Turn off
    led_is_on = false;
    return rgb_led_off();
}

/**
 * @brief Pulse RGB LED (fade in and out)
 */
esp_err_t rgb_led_pulse(rgb_color_t color, uint32_t duration_ms) {
    const int steps = 20;
    const int step_delay = duration_ms / (steps * 2);
    
    // Fade in
    for (int i = 0; i <= steps; i++) {
        uint8_t brightness = (i * 100) / steps;
        rgb_led_set_color_brightness(color, brightness);
        vTaskDelay(pdMS_TO_TICKS(step_delay));
    }
    
    // Fade out
    for (int i = steps; i >= 0; i--) {
        uint8_t brightness = (i * 100) / steps;
        rgb_led_set_color_brightness(color, brightness);
        vTaskDelay(pdMS_TO_TICKS(step_delay));
    }
    
    return rgb_led_off();
}

/**
 * @brief Show rainbow effect
 */
esp_err_t rgb_led_rainbow(uint32_t duration_ms) {
    const int steps = 360;
    const int step_delay = duration_ms / steps;
    
    for (int hue = 0; hue < steps; hue++) {
        // Convert HSV to RGB (simplified)
        float h = hue / 60.0f;
        float x = 1.0f - fabsf(fmodf(h, 2.0f) - 1.0f);
        
        rgb_color_t color = {0, 0, 0};
        
        if (h < 1.0f) {
            color.r = 255; color.g = (uint8_t)(x * 255); color.b = 0;
        } else if (h < 2.0f) {
            color.r = (uint8_t)(x * 255); color.g = 255; color.b = 0;
        } else if (h < 3.0f) {
            color.r = 0; color.g = 255; color.b = (uint8_t)(x * 255);
        } else if (h < 4.0f) {
            color.r = 0; color.g = (uint8_t)(x * 255); color.b = 255;
        } else if (h < 5.0f) {
            color.r = (uint8_t)(x * 255); color.g = 0; color.b = 255;
        } else {
            color.r = 255; color.g = 0; color.b = (uint8_t)(x * 255);
        }
        
        rgb_led_set_color(color);
        vTaskDelay(pdMS_TO_TICKS(step_delay));
    }
    
    return rgb_led_off();
}

/**
 * @brief Encoder rotation feedback - instant color change (no flash)
 */
esp_err_t rgb_led_encoder_rotation(bool clockwise) {
    // Clockwise = Blue, Counter-clockwise = Cyan
    // Just set the color without delay - very fast feedback
    rgb_color_t color = clockwise ? RGB_COLOR_BLUE : RGB_COLOR_CYAN;
    ESP_LOGI(TAG, "Encoder rotation: %s → LED %s", 
             clockwise ? "CW" : "CCW", 
             clockwise ? "BLUE" : "CYAN");
    return rgb_led_set_color(color);
}

/**
 * @brief Encoder button press feedback
 */
esp_err_t rgb_led_encoder_press(void) {
    // White flash for button press
    return rgb_led_flash(RGB_COLOR_WHITE, 100);
}

/**
 * @brief Encoder long press feedback
 */
esp_err_t rgb_led_encoder_long_press(void) {
    // Yellow pulse for long press
    return rgb_led_pulse(RGB_COLOR_YELLOW, 300);
}

/**
 * @brief Page change feedback - LED stays on with page color
 */
esp_err_t rgb_led_page_change(int page_number) {
    // Different color for each page
    rgb_color_t colors[] = {
        RGB_COLOR_RED,      // Page 1 - Weather
        RGB_COLOR_GREEN,    // Page 2 - Online Weather
        RGB_COLOR_BLUE,     // Page 3 - Statistics
        RGB_COLOR_YELLOW,   // Page 4 - Clock/Alarms
        RGB_COLOR_MAGENTA   // Page 5 - Settings
    };
    
    const char* page_names[] = {
        "Weather", "Online Weather", "Statistics", "Clock/Alarms", "Settings"
    };
    
    int index = (page_number - 1) % 5;
    ESP_LOGI(TAG, "Page change to %d (%s) - LED color: %s", page_number, page_names[index],
             index == 0 ? "RED" : index == 1 ? "GREEN" : index == 2 ? "BLUE" : 
             index == 3 ? "YELLOW" : "MAGENTA");
    
    // Set color and keep it on - LED shows current page
    return rgb_led_set_color(colors[index]);
}

/**
 * @brief Menu navigation feedback - instant purple
 */
esp_err_t rgb_led_menu_navigation(void) {
    // Purple color for menu - stays on
    return rgb_led_set_color(RGB_COLOR_PURPLE);
}

/**
 * @brief Success feedback (green pulse)
 */
esp_err_t rgb_led_success(void) {
    return rgb_led_pulse(RGB_COLOR_GREEN, 400);
}

/**
 * @brief Error feedback (red flash)
 */
esp_err_t rgb_led_error(void) {
    // Flash red 3 times
    for (int i = 0; i < 3; i++) {
        rgb_led_set_color(RGB_COLOR_RED);
        vTaskDelay(pdMS_TO_TICKS(100));
        rgb_led_off();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    return ESP_OK;
}
