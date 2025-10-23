#ifndef UI_ELEMENTS_H
#define UI_ELEMENTS_H

#include "st7789.h"
#include <stdint.h>

/**
 * @brief Draw a progress bar
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param width Bar width
 * @param height Bar height
 * @param percentage Fill percentage (0-100)
 * @param color Fill color
 * @param bg_color Background color
 */
void ui_draw_progress_bar(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          uint8_t percentage, uint16_t color, uint16_t bg_color);

/**
 * @brief Draw a labeled value with units
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param label Label text
 * @param value Value to display
 * @param unit Unit string (e.g., "C", "%")
 * @param color Text color
 */
void ui_draw_labeled_value(TFT_t *dev, uint16_t x, uint16_t y, const char* label,
                           float value, const char* unit, uint16_t color);

/**
 * @brief Draw a card with shadow effect
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param width Card width
 * @param height Card height
 * @param bg_color Card background color
 * @param border_color Border color
 */
void ui_draw_card(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                 uint16_t bg_color, uint16_t border_color);

/**
 * @brief Draw a badge with text
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param text Badge text
 * @param color Badge color
 */
void ui_draw_badge(TFT_t *dev, uint16_t x, uint16_t y, const char* text, uint16_t color);

/**
 * @brief Draw up/down arrow indicator
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param direction 1 for up, -1 for down
 * @param color Arrow color
 */
void ui_draw_trend_arrow(TFT_t *dev, uint16_t x, uint16_t y, int direction, uint16_t color);

/**
 * @brief Draw a gauge (semi-circle meter)
 * 
 * @param dev TFT device handle
 * @param x Center X coordinate
 * @param y Center Y coordinate
 * @param radius Gauge radius
 * @param value Current value (0-100)
 * @param color Gauge color
 */
void ui_draw_gauge(TFT_t *dev, uint16_t x, uint16_t y, uint16_t radius,
                  uint8_t value, uint16_t color);

#endif // UI_ELEMENTS_H
