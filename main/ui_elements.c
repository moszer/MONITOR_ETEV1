#include "ui_elements.h"
#include "display_utils.h"
#include "config.h"
#include <stdio.h>
#include <string.h>

// Draw a progress bar
void ui_draw_progress_bar(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          uint8_t percentage, uint16_t color, uint16_t bg_color) {
    // Clamp percentage
    if (percentage > 100) percentage = 100;
    
    // Draw background
    lcdDrawFillRect(dev, x, y, x + width, y + height, bg_color);
    
    // Draw border
    lcdDrawRect(dev, x, y, x + width, y + height, rgb565(100, 100, 120));
    
    // Calculate fill width
    uint16_t fill_width = (width - 2) * percentage / 100;
    
    // Draw fill
    if (fill_width > 0) {
        lcdDrawFillRect(dev, x + 1, y + 1, x + 1 + fill_width, y + height - 1, color);
    }
}

// Draw a labeled value with units
void ui_draw_labeled_value(TFT_t *dev, uint16_t x, uint16_t y, const char* label,
                           float value, const char* unit, uint16_t color) {
    char text[30];
    
    // Draw label
    draw_simple_text(dev, x, y, label, TEXT_SECONDARY, 0);
    
    // Draw value with unit
    snprintf(text, sizeof(text), "%.1f%s", value, unit);
    draw_simple_text(dev, x, y + 10, text, color, 0);
}

// Draw a card with subtle depth
void ui_draw_card(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                 uint16_t bg_color, uint16_t border_color) {
    // Shadow effect (offset by 2 pixels)
    lcdDrawFillRect(dev, x + 2, y + 2, x + width + 2, y + height + 2, rgb565(10, 15, 20));
    
    // Main card
    lcdDrawFillRect(dev, x, y, x + width, y + height, bg_color);
    
    // Border
    lcdDrawRect(dev, x, y, x + width, y + height, border_color);
    
    // Top highlight
    lcdDrawFillRect(dev, x + 1, y + 1, x + width - 1, y + 2, border_color);
}

// Draw a badge
void ui_draw_badge(TFT_t *dev, uint16_t x, uint16_t y, const char* text, uint16_t color) {
    uint16_t text_len = strlen(text);
    uint16_t badge_width = text_len * 6 + 4;
    
    // Badge background (rounded effect)
    lcdDrawFillRect(dev, x, y + 1, x + badge_width, y + 9, color);
    lcdDrawFillRect(dev, x + 1, y, x + badge_width - 1, y + 10, color);
    
    // Badge text
    draw_simple_text(dev, x + 2, y + 2, text, BLACK, 0);
}

// Draw trend arrow
void ui_draw_trend_arrow(TFT_t *dev, uint16_t x, uint16_t y, int direction, uint16_t color) {
    if (direction > 0) {
        // Up arrow (triangle)
        for (int i = 0; i < 5; i++) {
            lcdDrawLine(dev, x + 5 - i, y + i, x + 5 + i, y + i, color);
        }
    } else if (direction < 0) {
        // Down arrow (inverted triangle)
        for (int i = 0; i < 5; i++) {
            lcdDrawLine(dev, x + i, y + i, x + 10 - i, y + i, color);
        }
    } else {
        // Neutral (horizontal line)
        lcdDrawFillRect(dev, x + 2, y + 2, x + 8, y + 3, color);
    }
}

// Draw a simple gauge (semi-circle with needle)
void ui_draw_gauge(TFT_t *dev, uint16_t x, uint16_t y, uint16_t radius,
                  uint8_t value, uint16_t color) {
    // Clamp value
    if (value > 100) value = 100;
    
    // Draw arc segments (simplified gauge)
    // Green zone (0-33%)
    lcdDrawFillRect(dev, x - radius, y, x - radius/2, y + 2, SUCCESS_GREEN);
    
    // Yellow zone (34-66%)
    lcdDrawFillRect(dev, x - radius/2 + 1, y, x, y + 2, WARNING_ORANGE);
    
    // Red zone (67-100%)
    lcdDrawFillRect(dev, x + 1, y, x + radius, y + 2, ERROR_RED);
    
    // Needle position based on value
    int needle_x = x - radius + (radius * 2 * value / 100);
    
    // Draw needle (vertical line)
    lcdDrawFillRect(dev, needle_x - 1, y - 3, needle_x + 1, y + 3, color);
    
    // Center dot
    lcdDrawFillCircle(dev, x, y, 3, color);
}
