#ifndef DISPLAY_UTILS_H
#define DISPLAY_UTILS_H

#include "st7789.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Show ETE logo splash screen
 * 
 * @param dev TFT device handle
 * @param duration_ms Duration to show logo in milliseconds
 */
void show_logo_splash(TFT_t *dev, uint32_t duration_ms);

/**
 * @brief Draw cyberpunk-style boot screen with animated logs
 * 
 * @param dev TFT device handle
 * @param message Log message to display
 * @param line_number Line number (0-based, auto-scrolls after line 10)
 * @param is_error true for error messages (red), false for normal (cyan)
 */
void draw_boot_log(TFT_t *dev, const char* message, int line_number, bool is_error);

/**
 * @brief Initialize cyberpunk boot screen
 * 
 * @param dev TFT device handle
 */
void init_boot_screen(TFT_t *dev);

/**
 * @brief Draw simple text using optimized rectangle-based rendering
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param text Text string to draw
 * @param color Text color
 * @param bg_color Background color (0 for transparent)
 */
// Special bg_color values:
// - 0xFFFF (WHITE): No background clearing
// - Any other value (including BLACK/0x0000): Clear with that color
void draw_simple_text(TFT_t *dev, uint16_t x, uint16_t y, const char* text, uint16_t color, uint16_t bg_color);

/**
 * @brief Draw a single 7-segment digit
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param digit Digit to draw (0-9)
 * @param color Segment color
 */
void draw_7segment_digit(TFT_t *dev, uint16_t x, uint16_t y, uint8_t digit, uint16_t color);

/**
 * @brief Draw a large number using 7-segment display style
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param number Number to display (with decimal)
 * @param color Segment color
 */
void draw_large_number(TFT_t *dev, uint16_t x, uint16_t y, float number, uint16_t color);

/**
 * @brief Draw temperature icon
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param color Icon color
 */
void draw_temp_icon(TFT_t *dev, uint16_t x, uint16_t y, uint16_t color);

/**
 * @brief Draw humidity icon (water drop)
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param color Icon color
 */
void draw_humidity_icon(TFT_t *dev, uint16_t x, uint16_t y, uint16_t color);

/**
 * @brief Draw WiFi/connection status icon
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param connected Connection status
 * @param color Icon color
 */
void draw_wifi_icon(TFT_t *dev, uint16_t x, uint16_t y, bool connected, uint16_t color);

/**
 * @brief Initialize the weather station display layout
 * 
 * @param dev TFT device handle
 */
void init_weather_display(TFT_t *dev);

/**
 * @brief Update temperature display
 * 
 * @param dev TFT device handle
 * @param temperature Temperature value
 */
void update_temperature_display(TFT_t *dev, float temperature);

/**
 * @brief Update humidity display
 * 
 * @param dev TFT device handle
 * @param humidity Humidity value
 */
void update_humidity_display(TFT_t *dev, float humidity);

/**
 * @brief Update status bar
 * 
 * @param dev TFT device handle
 * @param sensor_ok Sensor connection status
 * @param read_count Read counter
 * @param error_count Error counter
 */
void update_status_bar(TFT_t *dev, bool sensor_ok, uint32_t read_count, uint32_t error_count);

/**
 * @brief Draw clock display with time and date
 * 
 * @param dev TFT device handle
 * @param time_str Time string (HH:MM:SS)
 * @param date_str Date string (YYYY-MM-DD)
 * @param alarm_count Number of active alarms
 */
void draw_clock_display(TFT_t *dev, const char *time_str, const char *date_str, uint8_t alarm_count);

/**
 * @brief Draw alarm icon
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param enabled Alarm status
 * @param color Icon color
 */
void draw_alarm_icon(TFT_t *dev, uint16_t x, uint16_t y, bool enabled, uint16_t color);

/**
 * @brief Clear clock display area
 * 
 * @param dev TFT device handle
 */
void clear_clock_display_area(TFT_t *dev);

/**
 * @brief Draw large 7-segment digit for clock display
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param digit Digit character ('0'-'9', ':')
 * @param color Digit color
 */
void draw_large_digit(TFT_t *dev, uint16_t x, uint16_t y, char digit, uint16_t color);

/**
 * @brief Draw large time string using 7-segment font
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param time_str Time string (HH:MM:SS format)
 * @param color Text color
 */
void draw_large_time(TFT_t *dev, uint16_t x, uint16_t y, const char* time_str, uint16_t color);

/**
 * @brief Get width of large 7-segment time string
 * 
 * @param time_str Time string
 * @return Width in pixels
 */
uint16_t get_large_time_width(const char* time_str);

/**
 * @brief Draw a beautiful card with shadow effect
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param width Card width
 * @param height Card height
 * @param bg_color Background color
 * @param border_color Border color
 */
void draw_card(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
               uint16_t bg_color, uint16_t border_color);

/**
 * @brief Draw vertical gradient rectangle
 * 
 * @param dev TFT device handle
 * @param x1 Start X
 * @param y1 Start Y
 * @param x2 End X
 * @param y2 End Y
 * @param color_top Top color
 * @param color_bottom Bottom color
 */
void draw_gradient_v(TFT_t *dev, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                     uint16_t color_top, uint16_t color_bottom);

/**
 * @brief Draw glowing text effect
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param text Text to draw
 * @param color Text color
 * @param glow_color Glow color
 */
void draw_glow_text(TFT_t *dev, uint16_t x, uint16_t y, const char* text, 
                    uint16_t color, uint16_t glow_color);

/**
 * @brief Draw a progress bar with gradient fill
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param width Bar width
 * @param height Bar height
 * @param percentage Fill percentage (0-100)
 * @param color_start Start color
 * @param color_end End color
 */
void draw_progress_bar(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       uint8_t percentage, uint16_t color_start, uint16_t color_end);

/**
 * @brief Draw a circular gauge/meter
 * 
 * @param dev TFT device handle
 * @param x Center X coordinate
 * @param y Center Y coordinate
 * @param radius Gauge radius
 * @param percentage Value percentage (0-100)
 * @param color Gauge color
 */
void draw_gauge(TFT_t *dev, uint16_t x, uint16_t y, uint16_t radius,
                uint8_t percentage, uint16_t color);

/**
 * @brief Get dynamic color based on temperature value
 * 
 * @param temperature Temperature in Celsius
 * @return RGB565 color
 */
uint16_t get_temperature_color(float temperature);

/**
 * @brief Get dynamic color based on humidity value
 * 
 * @param humidity Humidity percentage
 * @return RGB565 color
 */
uint16_t get_humidity_color(float humidity);

/**
 * @brief Draw enhanced temperature icon with gradient
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param temperature Temperature value for color
 */
void draw_temp_icon_enhanced(TFT_t *dev, uint16_t x, uint16_t y, float temperature);

/**
 * @brief Draw enhanced humidity icon with gradient
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param humidity Humidity value for color
 */
void draw_humidity_icon_enhanced(TFT_t *dev, uint16_t x, uint16_t y, float humidity);

/**
 * @brief Draw weather condition icon
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param condition Weather condition string
 * @param color Icon color
 */
void draw_weather_icon(TFT_t *dev, uint16_t x, uint16_t y, const char* condition, uint16_t color);

#endif // DISPLAY_UTILS_H
