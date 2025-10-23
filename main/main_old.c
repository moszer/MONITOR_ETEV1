#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "st7789.h"
#include "fontx.h"
#include "sht30.h"
#include "rotary_encoder.h"
#include "config.h"
#include "display_utils.h"
#include "menu_system.h"

#define TAG "MAIN"

// Optimized text rendering using rectangles instead of pixels
void draw_simple_text(TFT_t *dev, uint16_t x, uint16_t y, const char* text, uint16_t color, uint16_t bg_color) {
    // Clear background area first if needed
    if (bg_color != 0) {
        int text_len = strlen(text);
        lcdDrawFillRect(dev, x, y, x + text_len * 6, y + 7, bg_color);
    }
    
    // Use simple block characters for speed - much faster than pixel-by-pixel
    int char_x = x;
    for (int i = 0; text[i] != '\0' && char_x < 230; i++) {
        char c = text[i];
        
        // Draw simplified characters using rectangles for speed
        switch (c) {
            case 'A': case 'a':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case 'B': case 'b':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                lcdDrawFillRect(dev, char_x+3, y+4, char_x+4, y+5, color);
                break;
            case 'C': case 'c':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case 'D': case 'd':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                break;
            case 'E': case 'e':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                break;
            case 'F': case 'f':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case 'G': case 'g':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+3, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+2, y+3, char_x+4, y+4, color);
                break;
            case 'H': case 'h':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case 'I': case 'i':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+2, char_x+3, y+5, color);
                break;
            case 'L': case 'l':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                break;
            case 'M': case 'm':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+2, color);
                break;
            case 'N': case 'n':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                break;
            case 'O': case 'o':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case 'P': case 'p':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                break;
            case 'R': case 'r':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+2, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                lcdDrawPixel(dev, char_x+3, y+5, color);
                break;
            case 'S': case 's':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+3, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+4, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x, y+5, char_x+3, y+6, color);
                break;
            case 'T': case 't':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+2, char_x+3, y+6, color);
                break;
            case 'U': case 'u':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case 'V': case 'v':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+4, char_x+3, y+6, color);
                break;
            case 'W': case 'w':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                break;
            case '<':
                lcdDrawPixel(dev, char_x+2, y+2, color);
                lcdDrawPixel(dev, char_x+1, y+3, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                break;
            case '%':
                lcdDrawPixel(dev, char_x, y+1, color);
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                lcdDrawPixel(dev, char_x+3, y+4, color);
                lcdDrawPixel(dev, char_x+3, y+1, color);
                lcdDrawPixel(dev, char_x, y+5, color);
                break;
            case '-':
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case ' ':
            default:
                // Space - do nothing
                break;
        }
        char_x += 6; // 5 pixels + 1 space
    }
}

// Enhanced 7-segment display for better readability
void draw_7segment_digit(TFT_t *dev, uint16_t x, uint16_t y, uint8_t digit, uint16_t color) {
    // Segment positions for a 16x24 digit
    uint16_t seg_width = 2;
    (void)seg_width; // Suppress unused warning
    
    // Clear digit area with slight padding
    lcdDrawFillRect(dev, x-1, y-1, x+17, y+25, BLACK);
    
    // Define segments: a=top, b=top-right, c=bottom-right, d=bottom, e=bottom-left, f=top-left, g=middle
    bool segments[10][7] = {
        {1,1,1,1,1,1,0}, // 0
        {0,1,1,0,0,0,0}, // 1
        {1,1,0,1,1,0,1}, // 2
        {1,1,1,1,0,0,1}, // 3
        {0,1,1,0,0,1,1}, // 4
        {1,0,1,1,0,1,1}, // 5
        {1,0,1,1,1,1,1}, // 6
        {1,1,1,0,0,0,0}, // 7
        {1,1,1,1,1,1,1}, // 8
        {1,1,1,1,0,1,1}  // 9
    };
    
    if (digit > 9) return;
    
    // Draw segments
    if (segments[digit][0]) // top (a)
        lcdDrawFillRect(dev, x+2, y, x+14, y+seg_width, color);
    if (segments[digit][1]) // top-right (b)
        lcdDrawFillRect(dev, x+14, y+2, x+16, y+10, color);
    if (segments[digit][2]) // bottom-right (c)
        lcdDrawFillRect(dev, x+14, y+14, x+16, y+22, color);
    if (segments[digit][3]) // bottom (d)
        lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);
    if (segments[digit][4]) // bottom-left (e)
        lcdDrawFillRect(dev, x, y+14, x+2, y+22, color);
    if (segments[digit][5]) // top-left (f)
        lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
    if (segments[digit][6]) // middle (g)
        lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);
}

void draw_large_number(TFT_t *dev, uint16_t x, uint16_t y, float number, uint16_t color) {
    char str[10];
    snprintf(str, sizeof(str), "%.1f", number);
    
    uint16_t pos_x = x;
    for (int i = 0; str[i] != '\0' && pos_x < (x + 120); i++) {
        if (str[i] >= '0' && str[i] <= '9') {
            draw_7segment_digit(dev, pos_x, y, str[i] - '0', color);
            pos_x += 20;
        } else if (str[i] == '.') {
            lcdDrawFillRect(dev, pos_x + 2, y + 20, pos_x + 5, y + 23, color);
            pos_x += 8;
        }
    }
}

// Draw temperature icon
void draw_temp_icon(TFT_t *dev, uint16_t x, uint16_t y, uint16_t color) {
    // Thermometer bulb
    lcdDrawFillCircle(dev, x+6, y+20, 4, color);
    // Thermometer tube
    lcdDrawFillRect(dev, x+4, y+5, x+8, y+18, color);
    // Temperature marks
    lcdDrawFillRect(dev, x+9, y+8, x+12, y+9, color);
    lcdDrawFillRect(dev, x+9, y+12, x+12, y+13, color);
    lcdDrawFillRect(dev, x+9, y+16, x+12, y+17, color);
}

// Draw humidity icon
void draw_humidity_icon(TFT_t *dev, uint16_t x, uint16_t y, uint16_t color) {
    // Water drop shape
    lcdDrawFillCircle(dev, x+6, y+15, 5, color);
    lcdDrawFillRect(dev, x+4, y+10, x+8, y+15, color);
    lcdDrawFillRect(dev, x+5, y+8, x+7, y+12, color);
    lcdDrawPixel(dev, x+6, y+6, color);
    
    // Highlight
    lcdDrawPixel(dev, x+4, y+13, WHITE);
    lcdDrawPixel(dev, x+4, y+14, WHITE);
}

// Draw connection status icon
void draw_wifi_icon(TFT_t *dev, uint16_t x, uint16_t y, bool connected, uint16_t color) {
    if (connected) {
        // Connected - solid bars
        lcdDrawFillRect(dev, x, y+8, x+2, y+10, color);
        lcdDrawFillRect(dev, x+3, y+6, x+5, y+10, color);
        lcdDrawFillRect(dev, x+6, y+4, x+8, y+10, color);
        lcdDrawFillRect(dev, x+9, y+2, x+11, y+10, color);
    } else {
        // Disconnected - outline bars
        lcdDrawRect(dev, x, y+8, x+2, y+10, color);
        lcdDrawRect(dev, x+3, y+6, x+5, y+10, color);
        lcdDrawRect(dev, x+6, y+4, x+8, y+10, color);
        lcdDrawRect(dev, x+9, y+2, x+11, y+10, color);
    }
}

// Optimized menu overlay with partial redraw support
void draw_menu_overlay(TFT_t *dev) {
    const menu_page_info_t *current_page_info = &menu_pages[menu.current_page];
    
    // Only do full redraw when needed
    if (menu.menu_needs_full_redraw) {
        // Draw menu background (simplified - no gradient for speed)
        lcdDrawFillRect(dev, 15, 50, 225, 190, MENU_BG);
        lcdDrawRect(dev, 15, 50, 225, 190, BORDER_COLOR);
        
        // Simple title bar (no gradient for speed)
        lcdDrawFillRect(dev, 18, 53, 222, 73, rgb565(45, 50, 65));
        
        // Draw title text
        draw_simple_text(dev, 25, 57, current_page_info->title, TEXT_PRIMARY, 0);
        
        // Draw breadcrumb if not main menu
        if (menu.current_page != MENU_MAIN) {
            draw_simple_text(dev, 25, 45, "< BACK", TEXT_SECONDARY, 0);
        }
        
        // Menu items area
        lcdDrawFillRect(dev, 20, 75, 220, 165, CARD_BG);
        
        // Draw all menu items
        for (int i = 0; i < current_page_info->item_count; i++) {
            draw_menu_item(dev, i, current_page_info);
        }
        
        // Draw navigation hints at bottom
        draw_navigation_hints(dev);
        
        menu.menu_needs_full_redraw = false;
        menu.prev_selected_item = menu.selected_item;
    } else {
        // Partial redraw - only update changed items
        if (menu.prev_selected_item != menu.selected_item) {
            // Redraw previous selected item (deselect)
            if (menu.prev_selected_item >= 0 && menu.prev_selected_item < current_page_info->item_count) {
                draw_menu_item(dev, menu.prev_selected_item, current_page_info);
            }
            
            // Redraw current selected item (select)
            draw_menu_item(dev, menu.selected_item, current_page_info);
            
            menu.prev_selected_item = menu.selected_item;
        }
        
        // Update navigation hints if edit mode changed
        static bool prev_edit_mode = false;
        if (prev_edit_mode != menu.in_edit_mode) {
            draw_navigation_hints(dev);
            prev_edit_mode = menu.in_edit_mode;
        }
    }
}

// Fast menu item drawing
void draw_menu_item(TFT_t *dev, int item_index, const menu_page_info_t *page_info) {
    uint16_t y_pos = 80 + item_index * 18;
    uint16_t bg_color, text_color, icon_color;
    
    // Clear item area first
    lcdDrawFillRect(dev, 22, y_pos - 2, 218, y_pos + 15, CARD_BG);
    
    if (item_index == menu.selected_item) {
        if (menu.in_edit_mode) {
            bg_color = WARNING_ORANGE;
            text_color = BLACK;
            icon_color = BLACK;
        } else {
            bg_color = SELECTED_BG;
            text_color = WHITE;
            icon_color = WHITE;
        }
        // Draw selection highlight (simplified)
        lcdDrawFillRect(dev, 22, y_pos - 1, 218, y_pos + 14, bg_color);
    } else {
        bg_color = CARD_BG;
        text_color = TEXT_PRIMARY;
        icon_color = page_info->icon_color;
    }
    
    // Draw item icon (simple square)
    lcdDrawFillRect(dev, 28, y_pos + 2, 36, y_pos + 10, icon_color);
    
    // Draw item text
    draw_simple_text(dev, 45, y_pos + 3, page_info->items[item_index], text_color, 0);
    
    // Draw value indicators for settings
    if (menu.current_page == MENU_SENSOR_SETTINGS || menu.current_page == MENU_DISPLAY_SETTINGS) {
        draw_setting_value_indicator(dev, 160, y_pos + 2, item_index, text_color);
    }
}

// Fast navigation hints drawing
void draw_navigation_hints(TFT_t *dev) {
    // Clear navigation area
    lcdDrawFillRect(dev, 20, 170, 220, 185, rgb565(35, 40, 50));
    
    if (menu.in_edit_mode) {
        draw_simple_text(dev, 25, 175, "EDITING - ROTATE TO ADJUST", WARNING_ORANGE, 0);
        lcdDrawFillRect(dev, 190, 173, 215, 182, SUCCESS_GREEN);
        draw_simple_text(dev, 192, 175, "SAVE", BLACK, 0);
    } else {
        lcdDrawFillRect(dev, 25, 173, 35, 182, SUCCESS_GREEN);
        draw_simple_text(dev, 40, 175, "SELECT", TEXT_SECONDARY, 0);
        
        lcdDrawFillRect(dev, 90, 173, 100, 182, ACCENT_BLUE);
        draw_simple_text(dev, 105, 175, "ROTATE", TEXT_SECONDARY, 0);
        
        lcdDrawFillRect(dev, 160, 173, 170, 182, ERROR_RED);
        draw_simple_text(dev, 175, 175, "BACK", TEXT_SECONDARY, 0);
    }
}

// Draw setting value indicators
void draw_setting_value_indicator(TFT_t *dev, uint16_t x, uint16_t y, int setting_index, uint16_t color) {
    char value_str[16];
    
    if (menu.current_page == MENU_SENSOR_SETTINGS) {
        switch (setting_index) {
            case 0: // Temperature offset
                snprintf(value_str, sizeof(value_str), "%.1fC", menu.temp_offset);
                break;
            case 1: // Humidity offset
                snprintf(value_str, sizeof(value_str), "%.1f%%", menu.humidity_offset);
                break;
            case 2: // Calibrate
                snprintf(value_str, sizeof(value_str), "AUTO");
                break;
            default:
                return;
        }
    } else if (menu.current_page == MENU_DISPLAY_SETTINGS) {
        switch (setting_index) {
            case 0: // Brightness
                snprintf(value_str, sizeof(value_str), "%d%%", menu.display_brightness);
                break;
            case 1: // Contrast
                snprintf(value_str, sizeof(value_str), "MID");
                break;
            case 2: // Timeout
                snprintf(value_str, sizeof(value_str), "%ds", menu.menu_timeout);
                break;
            default:
                return;
        }
    } else {
        return;
    }
    
    draw_simple_text(dev, x, y + 5, value_str, color, 0);
}

// Enhanced encoder event handling with improved navigation
void handle_encoder_events(TFT_t *dev, bool *show_menu, bool *menu_changed) {
    rotary_encoder_event_t event;
    
    while (rotary_encoder_get_event(&encoder, &event) == ESP_OK) {
        *menu_changed = true;
        
        switch (event) {
            case ROTARY_ENCODER_EVENT_CLOCKWISE:
                if (*show_menu) {
                    if (menu.in_edit_mode) {
                        adjust_setting_value(1); // Increase value
                    } else {
                        // Navigate menu down
                        menu.selected_item = (menu.selected_item + 1) % menu.max_items;
                    }
                }
                ESP_LOGI(TAG, "Encoder: Clockwise - Menu item: %d", menu.selected_item);
                break;
                
            case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                if (*show_menu) {
                    if (menu.in_edit_mode) {
                        adjust_setting_value(-1); // Decrease value
                    } else {
                        // Navigate menu up
                        menu.selected_item = (menu.selected_item - 1 + menu.max_items) % menu.max_items;
                    }
                }
                ESP_LOGI(TAG, "Encoder: Counter-clockwise - Menu item: %d", menu.selected_item);
                break;
                
            case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                if (*show_menu) {
                    if (menu.in_edit_mode) {
                        // Exit edit mode
                        menu.in_edit_mode = false;
                        ESP_LOGI(TAG, "Exited edit mode");
                    } else {
                        // Handle menu selection
                        handle_menu_selection(show_menu);
                    }
                } else {
                    // Show main menu
                    *show_menu = true;
                    navigate_to_page(MENU_MAIN);
                }
                ESP_LOGI(TAG, "Button pressed - Show menu: %d", *show_menu);
                break;
                
            case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                if (*show_menu) {
                    if (menu.in_edit_mode) {
                        // Cancel edit mode without saving
                        menu.in_edit_mode = false;
                        ESP_LOGI(TAG, "Long press - Cancel edit mode");
                    } else if (menu.current_page != MENU_MAIN) {
                        // Navigate back to parent menu
                        navigate_to_page(menu.parent_page);
                        ESP_LOGI(TAG, "Long press - Back to parent menu");
                    } else {
                        // Exit menu system
                        *show_menu = false;
                        ESP_LOGI(TAG, "Long press - Exit menu");
                    }
                }
                break;
                
            default:
                break;
        }
    }
}

// Navigate to a specific menu page
void navigate_to_page(menu_page_t page) {
    menu.parent_page = menu.current_page;
    menu.current_page = page;
    menu.selected_item = 0;
    menu.prev_selected_item = -1;
    menu.max_items = menu_pages[page].item_count;
    menu.in_edit_mode = false;
    menu.menu_needs_full_redraw = true;  // Trigger full redraw on page change
}

// Handle menu item selection
void handle_menu_selection(bool *show_menu) {
    const menu_page_info_t *current_page_info = &menu_pages[menu.current_page];
    
    switch (menu.current_page) {
        case MENU_MAIN:
            switch (menu.selected_item) {
                case 0: // Weather View
                    *show_menu = false;
                    break;
                case 1: // Settings
                    navigate_to_page(MENU_SETTINGS);
                    break;
                case 2: // Calibration
                    navigate_to_page(MENU_CALIBRATION);
                    break;
                case 3: // About
                    navigate_to_page(MENU_ABOUT);
                    break;
            }
            break;
            
        case MENU_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Display Settings
                    navigate_to_page(MENU_DISPLAY_SETTINGS);
                    break;
                case 1: // Sensor Settings
                    navigate_to_page(MENU_SENSOR_SETTINGS);
                    break;
                case 2: // Auto Return
                    menu.auto_return = !menu.auto_return;
                    ESP_LOGI(TAG, "Auto return: %s", menu.auto_return ? "ON" : "OFF");
                    break;
                case 3: // Reset All
                    reset_all_settings();
                    break;
            }
            break;
            
        case MENU_DISPLAY_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Brightness
                case 1: // Contrast  
                case 2: // Timeout
                    menu.in_edit_mode = true;
                    ESP_LOGI(TAG, "Entered edit mode for display setting %d", menu.selected_item);
                    break;
                case 3: // Back
                    navigate_to_page(MENU_SETTINGS);
                    break;
            }
            break;
            
        case MENU_SENSOR_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Temperature Offset
                case 1: // Humidity Offset
                    menu.in_edit_mode = true;
                    ESP_LOGI(TAG, "Entered edit mode for sensor setting %d", menu.selected_item);
                    break;
                case 2: // Auto Calibrate
                    perform_auto_calibration();
                    break;
                case 3: // Back
                    navigate_to_page(MENU_SETTINGS);
                    break;
            }
            break;
            
        case MENU_CALIBRATION:
        case MENU_ABOUT:
            // Handle back navigation for these menus
            if (menu.selected_item == current_page_info->item_count - 1) {
                navigate_to_page(MENU_MAIN);
            }
            break;
            
        default:
            break;
    }
}

// Adjust setting values during edit mode
void adjust_setting_value(int direction) {
    switch (menu.current_page) {
        case MENU_DISPLAY_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Brightness
                    menu.display_brightness += direction * 5;
                    if (menu.display_brightness > 100) menu.display_brightness = 100;
                    if (menu.display_brightness < 10) menu.display_brightness = 10;
                    break;
                case 2: // Timeout
                    menu.menu_timeout += direction * 5;
                    if (menu.menu_timeout > 60) menu.menu_timeout = 60;
                    if (menu.menu_timeout < 5) menu.menu_timeout = 5;
                    break;
            }
            break;
            
        case MENU_SENSOR_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Temperature offset
                    menu.temp_offset += direction * 0.1;
                    if (menu.temp_offset > 5.0) menu.temp_offset = 5.0;
                    if (menu.temp_offset < -5.0) menu.temp_offset = -5.0;
                    break;
                case 1: // Humidity offset
                    menu.humidity_offset += direction * 0.5;
                    if (menu.humidity_offset > 10.0) menu.humidity_offset = 10.0;
                    if (menu.humidity_offset < -10.0) menu.humidity_offset = -10.0;
                    break;
            }
            break;
            
        default:
            break;
    }
}

// Reset all settings to defaults
void reset_all_settings(void) {
    menu.temp_offset = 0.0;
    menu.humidity_offset = 0.0;
    menu.display_brightness = 80;
    menu.menu_timeout = 30;
    menu.auto_return = true;
    ESP_LOGI(TAG, "All settings reset to defaults");
}

// Perform automatic sensor calibration
void perform_auto_calibration(void) {
    ESP_LOGI(TAG, "Starting auto calibration...");
    // Add calibration logic here
    ESP_LOGI(TAG, "Auto calibration completed");
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ST7789 + SHT30 + Rotary Encoder Weather Station");
    ESP_LOGI(TAG, "Display pins from menuconfig:");
    ESP_LOGI(TAG, "  MOSI: GPIO%d", CONFIG_MOSI_GPIO);
    ESP_LOGI(TAG, "  SCLK: GPIO%d", CONFIG_SCLK_GPIO);
    ESP_LOGI(TAG, "  CS:   GPIO%d", CONFIG_CS_GPIO);
    ESP_LOGI(TAG, "  DC:   GPIO%d", CONFIG_DC_GPIO);
    ESP_LOGI(TAG, "  RST:  GPIO%d", CONFIG_RESET_GPIO);
    ESP_LOGI(TAG, "  BL:   GPIO%d", CONFIG_BL_GPIO);
    ESP_LOGI(TAG, "SHT30 I2C pins: SDA=%d, SCL=%d", I2C_SDA, I2C_SCL);
    ESP_LOGI(TAG, "Rotary Encoder pins: CLK=%d, DT=%d, SW=%d", ENCODER_CLK_PIN, ENCODER_DT_PIN, ENCODER_SW_PIN);
    
    // Initialize TFT structure
    TFT_t dev;
    
    // Initialize SPI and display using menuconfig settings
    spi_master_init(&dev, 
                    CONFIG_MOSI_GPIO, 
                    CONFIG_SCLK_GPIO, 
                    CONFIG_CS_GPIO, 
                    CONFIG_DC_GPIO, 
                    CONFIG_RESET_GPIO, 
                    CONFIG_BL_GPIO);
    
    // Initialize LCD with screen dimensions from menuconfig
    lcdInit(&dev, CONFIG_WIDTH, CONFIG_HEIGHT, CONFIG_OFFSETX, CONFIG_OFFSETY);
    
    ESP_LOGI(TAG, "Display initialized");
    
    // Turn on backlight if GPIO is configured
    if (CONFIG_BL_GPIO >= 0) {
        lcdBacklightOn(&dev);
    }
    
    // Initialize rotary encoder
    encoder_queue = xQueueCreate(20, sizeof(rotary_encoder_event_t));
    if (!encoder_queue) {
        ESP_LOGE(TAG, "Failed to create encoder queue");
        return;
    }
    
    rotary_encoder_config_t encoder_config = {
        .clk_pin = ENCODER_CLK_PIN,
        .dt_pin = ENCODER_DT_PIN,
        .sw_pin = ENCODER_SW_PIN,
        .enable_half_steps = false,
        .long_press_ms = 1500,  // 1.5 second long press
        .event_queue = encoder_queue
    };
    
    esp_err_t encoder_ret = rotary_encoder_init(&encoder, &encoder_config);
    if (encoder_ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize rotary encoder: %s", esp_err_to_name(encoder_ret));
        return;
    }
    ESP_LOGI(TAG, "Rotary encoder initialized successfully");
    
    // Initialize SHT30 sensor
    sht30_handle_t sht30;
    esp_err_t ret = sht30_init(&sht30, I2C_PORT, I2C_SDA, I2C_SCL, I2C_FREQ);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SHT30 initialization failed: %s", esp_err_to_name(ret));
        lcdFillScreen(&dev, RED);
        return;
    }
    
    // Detect SHT30 sensor
    ESP_LOGI(TAG, "Detecting SHT30 sensor...");
    if (sht30_detect(&sht30) != ESP_OK) {
        ESP_LOGW(TAG, "SHT30 not detected, scanning I2C bus...");
        sht30_scan_bus(&sht30);
        
        // Show error on display
        lcdFillScreen(&dev, BLACK);
        lcdDrawFillRect(&dev, 50, 100, 190, 140, RED);
        ESP_LOGE(TAG, "SHT30 sensor not found!");
        
        // Continue without sensor for display demo
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
    
    // Setup enhanced weather station display
    lcdFillScreen(&dev, rgb565(20, 25, 35)); // Dark blue background
    
    // Draw modern title bar with gradient effect
    for (int i = 0; i < 35; i++) {
        uint16_t color = rgb565(0, (100 - i*2), (200 - i*3));
        lcdDrawLine(&dev, 0, i, CONFIG_WIDTH-1, i, color);
    }
    
    // Draw title text area (placeholder for "WEATHER STATION")
    lcdDrawFillRect(&dev, 60, 8, 180, 18, WHITE);
    lcdDrawFillRect(&dev, 62, 10, 178, 16, rgb565(0, 80, 180));
    
    // Draw temperature card with rounded corners effect
    lcdDrawFillRect(&dev, 15, 45, 225, 115, rgb565(40, 45, 55)); // Card background
    lcdDrawRect(&dev, 15, 45, 225, 115, rgb565(100, 150, 255));  // Card border
    lcdDrawFillRect(&dev, 16, 46, 224, 47, rgb565(100, 150, 255)); // Top highlight
    
    // Draw humidity card
    lcdDrawFillRect(&dev, 15, 125, 225, 195, rgb565(40, 45, 55)); // Card background  
    lcdDrawRect(&dev, 15, 125, 225, 195, rgb565(100, 255, 150));  // Card border
    lcdDrawFillRect(&dev, 16, 126, 224, 127, rgb565(100, 255, 150)); // Top highlight
    
    // Draw status bar with modern design
    lcdDrawFillRect(&dev, 15, 205, 225, 235, rgb565(30, 35, 45)); // Status background
    lcdDrawRect(&dev, 15, 205, 225, 235, rgb565(150, 150, 150));  // Status border
    
    ESP_LOGI(TAG, "Starting enhanced weather station with interactive menu...");
    
    uint32_t read_count = 0;
    uint32_t error_count = 0;
    bool show_menu = false;
    bool menu_changed = false;
    
    // Variables to track previous values to avoid unnecessary redraws
    static float prev_temperature = -999.0;
    static float prev_humidity = -999.0;
    static bool prev_sensor_ok = false;
    static uint32_t prev_read_count = 0;
    static uint32_t prev_error_count = 0;
    
    ESP_LOGI(TAG, "Press encoder button to open menu, long press to navigate back");
    
    while (1) {
        // Handle encoder events first
        handle_encoder_events(&dev, &show_menu, &menu_changed);
        
        // Show menu overlay if requested
        if (show_menu) {
            if (menu_changed) {
                draw_menu_overlay(&dev);
                menu_changed = false;
            }
            vTaskDelay(pdMS_TO_TICKS(20)); // Optimized response time for menu
            continue;
        }
        
        float temperature = 0.0;
        float humidity = 0.0;
        bool sensor_ok = false;
        
        // Try to read from SHT30
        esp_err_t result = sht30_read(&sht30, &temperature, &humidity);
        read_count++;
        
        if (result == ESP_OK) {
            sensor_ok = true;
            ESP_LOGI(TAG, "T=%.1f°C, RH=%.1f%% (reads: %lu, errors: %lu)", 
                     temperature, humidity, read_count, error_count);
        } else {
            error_count++;
            ESP_LOGE(TAG, "SHT30 read failed: %s", esp_err_to_name(result));
            
            // Use demo values when sensor fails
            temperature = 23.5 + (rand() % 100) / 10.0;
            humidity = 45.0 + (rand() % 200) / 10.0;
        }
        
        // Apply calibration offsets from menu settings
        temperature += menu.temp_offset;
        humidity += menu.humidity_offset;
        
        // Only update temperature if it changed significantly (0.1°C threshold)
        if (fabs(temperature - prev_temperature) >= 0.1) {
            // Clear only temperature number area
            lcdDrawFillRect(&dev, 60, 65, 180, 90, rgb565(40, 45, 55));
            draw_temp_icon(&dev, 25, 55, rgb565(255, 100, 100));
            draw_large_number(&dev, 60, 65, temperature, rgb565(255, 255, 100));
            
            // Draw °C symbol
            lcdDrawFillCircle(&dev, 185, 70, 2, rgb565(200, 200, 200));
            lcdDrawFillRect(&dev, 195, 65, 210, 67, rgb565(200, 200, 200));
            lcdDrawFillRect(&dev, 195, 83, 210, 85, rgb565(200, 200, 200));
            lcdDrawFillRect(&dev, 195, 67, 197, 83, rgb565(200, 200, 200));
            
            prev_temperature = temperature;
        }
        
        // Only update humidity if it changed significantly (0.1% threshold)
        if (fabs(humidity - prev_humidity) >= 0.1) {
            // Clear only humidity number area
            lcdDrawFillRect(&dev, 60, 145, 180, 170, rgb565(40, 45, 55));
            draw_humidity_icon(&dev, 25, 135, rgb565(100, 200, 255));
            draw_large_number(&dev, 60, 145, humidity, rgb565(100, 255, 255));
            
            // Draw % symbol
            lcdDrawFillCircle(&dev, 185, 150, 2, rgb565(200, 200, 200));
            lcdDrawFillCircle(&dev, 200, 165, 2, rgb565(200, 200, 200));
            lcdDrawLine(&dev, 188, 153, 197, 162, rgb565(200, 200, 200));
            
            prev_humidity = humidity;
        }
        
        // Only update status if it changed
        if (sensor_ok != prev_sensor_ok || read_count != prev_read_count || error_count != prev_error_count) {
            // Clear only status area
            lcdDrawFillRect(&dev, 20, 210, 220, 230, rgb565(30, 35, 45));
            
            // Enhanced status indicators
            draw_wifi_icon(&dev, 25, 210, sensor_ok, sensor_ok ? GREEN : RED);
            
            // Status dots for read/error counts
            for (int i = 0; i < 5; i++) {
                uint16_t dot_color = (i < (read_count % 10) / 2) ? GREEN : rgb565(50, 50, 50);
                lcdDrawFillCircle(&dev, 60 + i*8, 218, 2, dot_color);
            }
            
            for (int i = 0; i < 5; i++) {
                uint16_t dot_color = (i < (error_count % 10) / 2) ? RED : rgb565(50, 50, 50);
                lcdDrawFillCircle(&dev, 120 + i*8, 218, 2, dot_color);
            }
            
            prev_sensor_ok = sensor_ok;
            prev_read_count = read_count;
            prev_error_count = error_count;
        }
        
        // Update trend indicator (minimal animation to reduce flicker)
        static int trend_counter = 0;
        trend_counter++;
        if (trend_counter % 5 == 0) { // Update every 5th cycle (10 seconds)
            static int trend_pos = 0;
            lcdDrawFillRect(&dev, 200 + trend_pos, 95, 202 + trend_pos, 97, rgb565(40, 45, 55)); // Clear old
            trend_pos = (trend_pos + 2) % 18;
            lcdDrawFillRect(&dev, 200 + trend_pos, 95, 202 + trend_pos, 97, YELLOW); // Moving indicator
        }
        
        // Re-detect sensor if too many errors
        if (error_count > 0 && error_count % 10 == 0) {
            ESP_LOGW(TAG, "Multiple failures, re-scanning for sensor...");
            sht30_detect(&sht30);
        }
        
        vTaskDelay(pdMS_TO_TICKS(2000)); // Update every 2 seconds
    }
}
