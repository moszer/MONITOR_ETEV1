#include "menu_system.h"
#include "display_utils.h"
#include "config.h"
#include "rotary_encoder.h"
#include "buzzer.h"
#include "clock_manager.h"
#include "esp_log.h"
#include <stdio.h>

#define TAG "MENU"

// Menu page definitions
static const menu_page_info_t menu_pages[] = {
    [MENU_MAIN] = {
        .title = "MAIN MENU",
        .items = {"Weather View", "Settings", "Alarms", "About", "", "", "", ""},
        .item_count = 4,
        .icon_color = LIGHT_BLUE
    },
    [MENU_SETTINGS] = {
        .title = "SETTINGS",
        .items = {"Display", "Sensors", "Auto Return", "Reset All", "", "", "", ""},
        .item_count = 4,
        .icon_color = ACCENT_BLUE
    },
    [MENU_DISPLAY_SETTINGS] = {
        .title = "DISPLAY",
        .items = {"Brightness", "Contrast", "Timeout", "Back", "", "", "", ""},
        .item_count = 4,
        .icon_color = WARNING_ORANGE
    },
    [MENU_SENSOR_SETTINGS] = {
        .title = "SENSORS",
        .items = {"Temp Offset", "Humidity Offset", "Calibrate", "Back", "", "", "", ""},
        .item_count = 4,
        .icon_color = SUCCESS_GREEN
    },
    [MENU_CALIBRATION] = {
        .title = "CALIBRATION",
        .items = {"Auto Calibrate", "Manual Setup", "Reset", "Back", "", "", "", ""},
        .item_count = 4,
        .icon_color = MAGENTA
    },
    [MENU_ABOUT] = {
        .title = "ABOUT",
        .items = {"Version Info", "Hardware", "Credits", "Back", "", "", "", ""},
        .item_count = 4,
        .icon_color = CYAN
    },
    [MENU_ALARMS] = {
        .title = "ALARMS",
        .items = {"Alarm 1", "Alarm 2", "Alarm 3", "Clock Settings", "Back", "", "", ""},
        .item_count = 5,
        .icon_color = rgb565(255, 200, 0)
    },
    [MENU_CLOCK_SETTINGS] = {
        .title = "CLOCK",
        .items = {"Timezone", "Sync Time", "Back", "", "", "", "", ""},
        .item_count = 3,
        .icon_color = rgb565(100, 200, 255)
    }
};

// Global menu state
static menu_state_t menu = {
    .current_page = MENU_MAIN,
    .parent_page = MENU_MAIN,
    .selected_item = 0,
    .prev_selected_item = -1,
    .max_items = 4,
    .in_edit_mode = false,
    .menu_animation = false,
    .animation_start_time = 0,
    .temp_offset = 0.0,
    .humidity_offset = 0.0,
    .display_brightness = 80,
    .menu_timeout = 30,
    .auto_return = true,
    .menu_needs_full_redraw = true,
    .editing_alarm_index = -1,
    .editing_alarm_field = 0  // 0=hour, 1=minute, 2=enabled
};

// Initialize the menu system
void menu_system_init(void) {
    menu.current_page = MENU_MAIN;
    menu.parent_page = MENU_MAIN;
    menu.selected_item = 0;
    menu.prev_selected_item = -1;
    menu.max_items = menu_pages[MENU_MAIN].item_count;
    menu.in_edit_mode = false;
    menu.menu_needs_full_redraw = true;
}

// Get pointer to menu state
menu_state_t* menu_get_state(void) {
    return &menu;
}

// Get menu page information
const menu_page_info_t* menu_get_page_info(menu_page_t page) {
    return &menu_pages[page];
}

// Optimized menu overlay with partial redraw support
void menu_draw_overlay(TFT_t *dev) {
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
            menu_draw_item(dev, i, current_page_info);
        }
        
        // Draw navigation hints at bottom
        menu_draw_navigation_hints(dev);
        
        menu.menu_needs_full_redraw = false;
        menu.prev_selected_item = menu.selected_item;
    } else {
        // Partial redraw - only update changed items
        if (menu.prev_selected_item != menu.selected_item) {
            // Redraw previous selected item (deselect)
            if (menu.prev_selected_item >= 0 && menu.prev_selected_item < current_page_info->item_count) {
                menu_draw_item(dev, menu.prev_selected_item, current_page_info);
            }
            
            // Redraw current selected item (select)
            menu_draw_item(dev, menu.selected_item, current_page_info);
            
            menu.prev_selected_item = menu.selected_item;
        }
        
        // Update navigation hints if edit mode changed
        static bool prev_edit_mode = false;
        if (prev_edit_mode != menu.in_edit_mode) {
            menu_draw_navigation_hints(dev);
            prev_edit_mode = menu.in_edit_mode;
        }
    }
}

// Fast menu item drawing
void menu_draw_item(TFT_t *dev, int item_index, const menu_page_info_t *page_info) {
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
    
    lcdDrawFillRect(dev, 28, y_pos + 2, 36, y_pos + 10, icon_color);
    
    // Draw item text
    draw_simple_text(dev, 45, y_pos + 3, page_info->items[item_index], text_color, 0);
    
    // Draw setting value indicators for settings and alarms
    if (menu.current_page == MENU_SENSOR_SETTINGS || menu.current_page == MENU_DISPLAY_SETTINGS) {
        menu_draw_setting_value(dev, 160, y_pos + 2, item_index, text_color);
    } else if (menu.current_page == MENU_ALARMS && item_index <= 2) {
        menu_draw_alarm_value(dev, 160, y_pos + 2, item_index, text_color);
    }
}

// Fast navigation hints drawing
void menu_draw_navigation_hints(TFT_t *dev) {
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
void menu_draw_setting_value(TFT_t *dev, uint16_t x, uint16_t y, int setting_index, uint16_t color) {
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

// Draw alarm value indicators
void menu_draw_alarm_value(TFT_t *dev, uint16_t x, uint16_t y, int alarm_index, uint16_t color) {
    alarm_t alarm;
    if (clock_manager_get_alarm(alarm_index, &alarm) != ESP_OK) {
        return;
    }
    
    char value_str[16];
    
    // Show current alarm time and status
    if (alarm.enabled) {
        snprintf(value_str, sizeof(value_str), "%02d:%02d ON", alarm.hour, alarm.minute);
    } else {
        snprintf(value_str, sizeof(value_str), "%02d:%02d OFF", alarm.hour, alarm.minute);
    }
    
    // Highlight the field being edited
    if (menu.editing_alarm_index == alarm_index && menu.in_edit_mode) {
        uint16_t highlight_color = WARNING_ORANGE;
        switch (menu.editing_alarm_field) {
            case 0: // Hour - highlight first 2 chars
                lcdDrawFillRect(dev, x, y + 3, x + 16, y + 13, highlight_color);
                break;
            case 1: // Minute - highlight chars 3-4 (after colon)
                lcdDrawFillRect(dev, x + 24, y + 3, x + 40, y + 13, highlight_color);
                break;
            case 2: // Enabled - highlight ON/OFF
                lcdDrawFillRect(dev, x + 48, y + 3, x + 72, y + 13, highlight_color);
                break;
        }
    }
    
    draw_simple_text(dev, x, y + 5, value_str, color, 0xFFFF);
}

// Handle encoder events for menu navigation
void menu_handle_encoder_event(TFT_t *dev, int event, bool *show_menu, bool *menu_changed) {
    (void)dev; // Unused parameter
    
    *menu_changed = true;
    
    switch (event) {
        case ROTARY_ENCODER_EVENT_CLOCKWISE:
            if (*show_menu) {
                if (menu.in_edit_mode) {
                    menu_adjust_setting(1); // Increase value
                    buzzer_beep_short();  // Feedback for value adjustment
                } else {
                    // Navigate menu down
                    menu.selected_item = (menu.selected_item + 1) % menu.max_items;
                    buzzer_beep_short();  // Feedback for menu navigation
                }
            }
            ESP_LOGI(TAG, "Encoder: Clockwise - Menu item: %d", menu.selected_item);
            break;
            
        case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
            if (*show_menu) {
                if (menu.in_edit_mode) {
                    menu_adjust_setting(-1); // Decrease value
                    buzzer_beep_short();  // Feedback for value adjustment
                } else {
                    // Navigate menu up
                    menu.selected_item = (menu.selected_item - 1 + menu.max_items) % menu.max_items;
                    buzzer_beep_short();  // Feedback for menu navigation
                }
            }
            ESP_LOGI(TAG, "Encoder: Counter-clockwise - Menu item: %d", menu.selected_item);
            break;
            
        case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
            if (*show_menu) {
                if (menu.in_edit_mode) {
                    // Exit edit mode
                    menu.in_edit_mode = false;
                    menu.editing_alarm_index = -1;
                    menu.editing_alarm_field = 0;
                    buzzer_beep_medium();  // Feedback for confirming edit
                    ESP_LOGI(TAG, "Exited edit mode");
                } else {
                    // Handle menu selection
                    menu_handle_selection(show_menu);
                    buzzer_beep_medium();  // Feedback for menu selection
                }
            } else {
                // Show main menu
                *show_menu = true;
                menu_navigate_to_page(MENU_MAIN);
                buzzer_beep_medium();  // Feedback for opening menu
            }
            ESP_LOGI(TAG, "Button pressed - Show menu: %d", *show_menu);
            break;
            
        case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
            if (*show_menu) {
                if (menu.in_edit_mode) {
                    // Cancel edit mode without saving
                    menu.in_edit_mode = false;
                    menu.editing_alarm_index = -1;
                    menu.editing_alarm_field = 0;
                    buzzer_beep_long();  // Feedback for cancel
                    ESP_LOGI(TAG, "Long press - Cancel edit mode");
                } else if (menu.current_page != MENU_MAIN) {
                    // Navigate back to parent menu
                    menu_navigate_to_page(menu.parent_page);
                    buzzer_beep_long();  // Feedback for back navigation
                    ESP_LOGI(TAG, "Long press - Back to parent menu");
                } else {
                    // Exit menu system
                    *show_menu = false;
                    buzzer_beep_long();  // Feedback for menu exit
                    ESP_LOGI(TAG, "Long press - Exit menu");
                }
            }
            break;
            
        default:
            *menu_changed = false;
            break;
    }
}

// Navigate to a specific menu page
void menu_navigate_to_page(menu_page_t page) {
    menu.parent_page = menu.current_page;
    menu.current_page = page;
    menu.selected_item = 0;
    menu.prev_selected_item = -1;
    menu.max_items = menu_pages[page].item_count;
    menu.in_edit_mode = false;
    menu.menu_needs_full_redraw = true;  // Trigger full redraw on page change
}

// Handle menu item selection
void menu_handle_selection(bool *show_menu) {
    const menu_page_info_t *current_page_info = &menu_pages[menu.current_page];
    
    switch (menu.current_page) {
        case MENU_MAIN:
            switch (menu.selected_item) {
                case 0: // Weather View
                    *show_menu = false;
                    break;
                case 1: // Settings
                    menu_navigate_to_page(MENU_SETTINGS);
                    break;
                case 2: // Alarms
                    menu_navigate_to_page(MENU_ALARMS);
                    break;
                case 3: // About
                    menu_navigate_to_page(MENU_ABOUT);
                    break;
            }
            break;
            
        case MENU_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Display Settings
                    menu_navigate_to_page(MENU_DISPLAY_SETTINGS);
                    break;
                case 1: // Sensor Settings
                    menu_navigate_to_page(MENU_SENSOR_SETTINGS);
                    break;
                case 2: // Auto Return
                    menu.auto_return = !menu.auto_return;
                    ESP_LOGI(TAG, "Auto return: %s", menu.auto_return ? "ON" : "OFF");
                    break;
                case 3: // Reset All
                    menu_reset_all_settings();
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
                    menu_navigate_to_page(MENU_SETTINGS);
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
                    menu_perform_auto_calibration();
                    break;
                case 3: // Back
                    menu_navigate_to_page(MENU_SETTINGS);
                    break;
            }
            break;
            
        case MENU_ALARMS:
            switch (menu.selected_item) {
                case 0: // Alarm 1
                case 1: // Alarm 2
                case 2: // Alarm 3
                    menu.in_edit_mode = true;
                    menu.editing_alarm_index = menu.selected_item;
                    menu.editing_alarm_field = 0; // Start with hour
                    ESP_LOGI(TAG, "Editing alarm %d", menu.selected_item);
                    break;
                case 3: // Clock Settings
                    menu_navigate_to_page(MENU_CLOCK_SETTINGS);
                    break;
                case 4: // Back
                    menu_navigate_to_page(MENU_MAIN);
                    break;
            }
            break;
            
        case MENU_CLOCK_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Timezone
                    menu.in_edit_mode = true;
                    ESP_LOGI(TAG, "Editing timezone");
                    break;
                case 1: // Sync Time
                    ESP_LOGI(TAG, "Syncing time with NTP...");
                    clock_manager_sync_ntp();
                    break;
                case 2: // Back
                    menu_navigate_to_page(MENU_ALARMS);
                    break;
            }
            break;
            
        case MENU_CALIBRATION:
        case MENU_ABOUT:
            // Handle back navigation for these menus
            if (menu.selected_item == current_page_info->item_count - 1) {
                menu_navigate_to_page(MENU_MAIN);
            }
            break;
            
        default:
            break;
    }
}

// Adjust setting values during edit mode
void menu_adjust_setting(int direction) {
    switch (menu.current_page) {
        case MENU_DISPLAY_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Brightness
                    menu.display_brightness += direction * BRIGHTNESS_STEP;
                    if (menu.display_brightness > BRIGHTNESS_MAX) menu.display_brightness = BRIGHTNESS_MAX;
                    if (menu.display_brightness < BRIGHTNESS_MIN) menu.display_brightness = BRIGHTNESS_MIN;
                    break;
                case 2: // Timeout
                    menu.menu_timeout += direction * TIMEOUT_STEP;
                    if (menu.menu_timeout > TIMEOUT_MAX) menu.menu_timeout = TIMEOUT_MAX;
                    if (menu.menu_timeout < TIMEOUT_MIN) menu.menu_timeout = TIMEOUT_MIN;
                    break;
            }
            break;
            
        case MENU_SENSOR_SETTINGS:
            switch (menu.selected_item) {
                case 0: // Temperature offset
                    menu.temp_offset += direction * TEMP_OFFSET_STEP;
                    if (menu.temp_offset > TEMP_OFFSET_MAX) menu.temp_offset = TEMP_OFFSET_MAX;
                    if (menu.temp_offset < TEMP_OFFSET_MIN) menu.temp_offset = TEMP_OFFSET_MIN;
                    break;
                case 1: // Humidity Offset
                    menu.humidity_offset += direction * HUMIDITY_OFFSET_STEP;
                    if (menu.humidity_offset > HUMIDITY_OFFSET_MAX) menu.humidity_offset = HUMIDITY_OFFSET_MAX;
                    if (menu.humidity_offset < HUMIDITY_OFFSET_MIN) menu.humidity_offset = HUMIDITY_OFFSET_MIN;
                    break;
            }
            break;
            
        case MENU_ALARMS:
            // Enhanced alarm editing with time setting
            if (menu.selected_item >= 0 && menu.selected_item <= 2) {
                if (menu.editing_alarm_index == menu.selected_item) {
                    // Already editing this alarm - adjust current field
                    alarm_t alarm;
                    clock_manager_get_alarm(menu.selected_item, &alarm);
                    
                    switch (menu.editing_alarm_field) {
                        case 0: // Hour
                            alarm.hour = (alarm.hour + direction + 24) % 24;
                            break;
                        case 1: // Minute
                            alarm.minute = (alarm.minute + direction + 60) % 60;
                            break;
                        case 2: // Enabled
                            alarm.enabled = !alarm.enabled;
                            break;
                    }
                    
                    clock_manager_set_alarm(menu.selected_item, &alarm);
                    ESP_LOGI(TAG, "Alarm %d: %02d:%02d %s", menu.selected_item, 
                             alarm.hour, alarm.minute, alarm.enabled ? "ON" : "OFF");
                } else {
                    // Start editing this alarm (cycle through fields)
                    menu.editing_alarm_index = menu.selected_item;
                    menu.editing_alarm_field = (menu.editing_alarm_field + 1) % 3;
                    ESP_LOGI(TAG, "Editing alarm %d field %d", menu.selected_item, menu.editing_alarm_field);
                }
            }
            break;
            
        case MENU_CLOCK_SETTINGS:
            if (menu.selected_item == 0) { // Timezone
                int tz = clock_manager_get_timezone();
                tz += direction;
                if (tz > 12) tz = 12;
                if (tz < -12) tz = -12;
                clock_manager_set_timezone(tz);
                ESP_LOGI(TAG, "Timezone set to UTC%+d", tz);
            }
            break;
            
        default:
            break;
    }
}
void menu_reset_all_settings(void) {
    menu.temp_offset = 0.0;
    menu.humidity_offset = 0.0;
    menu.display_brightness = 80;
    menu.menu_timeout = 30;
    menu.auto_return = true;
    ESP_LOGI(TAG, "All settings reset to defaults");
}

// Perform automatic sensor calibration
void menu_perform_auto_calibration(void) {
    ESP_LOGI(TAG, "Starting auto calibration...");
    // Add calibration logic here
    ESP_LOGI(TAG, "Auto calibration completed");
}
