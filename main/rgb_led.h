#ifndef RGB_LED_H
#define RGB_LED_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief RGB LED color structure
 */
typedef struct {
    uint8_t r;  // Red (0-255)
    uint8_t g;  // Green (0-255)
    uint8_t b;  // Blue (0-255)
} rgb_color_t;

/**
 * @brief RGB LED effect types
 */
typedef enum {
    RGB_EFFECT_SOLID,           // Solid color
    RGB_EFFECT_FADE,            // Fade in/out
    RGB_EFFECT_PULSE,           // Pulse effect
    RGB_EFFECT_RAINBOW,         // Rainbow cycle
    RGB_EFFECT_BREATHE,         // Breathing effect
} rgb_effect_t;

// Predefined colors
#define RGB_COLOR_OFF       ((rgb_color_t){0, 0, 0})
#define RGB_COLOR_RED       ((rgb_color_t){255, 0, 0})
#define RGB_COLOR_GREEN     ((rgb_color_t){0, 255, 0})
#define RGB_COLOR_BLUE      ((rgb_color_t){0, 0, 255})
#define RGB_COLOR_YELLOW    ((rgb_color_t){255, 255, 0})
#define RGB_COLOR_CYAN      ((rgb_color_t){0, 255, 255})
#define RGB_COLOR_MAGENTA   ((rgb_color_t){255, 0, 255})
#define RGB_COLOR_WHITE     ((rgb_color_t){255, 255, 255})
#define RGB_COLOR_ORANGE    ((rgb_color_t){255, 165, 0})
#define RGB_COLOR_PURPLE    ((rgb_color_t){128, 0, 128})
#define RGB_COLOR_PINK      ((rgb_color_t){255, 192, 203})

/**
 * @brief Initialize RGB LED (WS2812B)
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_init(void);

/**
 * @brief Set RGB LED color
 * 
 * @param color RGB color to set
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_set_color(rgb_color_t color);

/**
 * @brief Set RGB LED color with brightness
 * 
 * @param color RGB color to set
 * @param brightness Brightness level (0-100)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_set_color_brightness(rgb_color_t color, uint8_t brightness);

/**
 * @brief Turn off RGB LED
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_off(void);

/**
 * @brief Flash RGB LED with specified color and duration
 * 
 * @param color RGB color to flash
 * @param duration_ms Flash duration in milliseconds
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_flash(rgb_color_t color, uint32_t duration_ms);

/**
 * @brief Pulse RGB LED (fade in and out)
 * 
 * @param color RGB color to pulse
 * @param duration_ms Pulse duration in milliseconds
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_pulse(rgb_color_t color, uint32_t duration_ms);

/**
 * @brief Show rainbow effect
 * 
 * @param duration_ms Effect duration in milliseconds
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_rainbow(uint32_t duration_ms);

/**
 * @brief Encoder rotation feedback - quick flash
 * 
 * @param clockwise True if clockwise rotation
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_encoder_rotation(bool clockwise);

/**
 * @brief Encoder button press feedback
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_encoder_press(void);

/**
 * @brief Encoder long press feedback
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_encoder_long_press(void);

/**
 * @brief Page change feedback
 * 
 * @param page_number Current page number (1-5)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_page_change(int page_number);

/**
 * @brief Menu navigation feedback
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_menu_navigation(void);

/**
 * @brief Success feedback (green pulse)
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_success(void);

/**
 * @brief Error feedback (red flash)
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t rgb_led_error(void);

#endif // RGB_LED_H
