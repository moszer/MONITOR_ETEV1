#include "page_manager.h"
#include "display_utils.h"
#include "menu_system.h"
#include "ui_elements.h"
#include "config.h"
#include "rotary_encoder.h"
#include "weather_api.h"
#include "wifi_manager.h"
#include "clock_manager.h"
#include "esp_log.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define TAG "PAGE_MGR"
#define CHAR_WIDTH 6  // 5px character + 1px spacing for simple font

// Page state
static display_page_t current_page = PAGE_WEATHER;
static display_page_t previous_page = PAGE_WEATHER;
static bool needs_redraw = true;

// Statistics data
static stats_data_t stats = {
    .temp_min = 999.0,
    .temp_max = -999.0,
    .temp_avg = 0.0,
    .humidity_min = 999.0,
    .humidity_max = -999.0,
    .humidity_avg = 0.0,
    .sample_count = 0
};

// Page titles
static const char* page_titles[PAGE_COUNT] = {
    "WEATHER",
    "ONLINE",
    "STATISTICS",
    "CLOCK",
    "SETTINGS"
};

// Clock page state (Page 4)
static struct {
    int selected_alarm;
    int prev_selected_alarm;
    bool in_edit_mode;
    int editing_field;  // 0=hour, 1=minute, 2=enabled
    int max_alarms;
} clock_state = {
    .selected_alarm = 0,
    .prev_selected_alarm = -1,
    .in_edit_mode = false,
    .editing_field = 0,
    .max_alarms = 3  // Show first 3 alarms on clock page
};

// Settings page state (Page 5 - last page)
static struct {
    int selected_item;
    int prev_selected_item;
    bool in_edit_mode;
    int max_items;
} settings_state = {
    .selected_item = 0,
    .prev_selected_item = -1,
    .in_edit_mode = false,
    .max_items = 5  // temp_offset, humidity_offset, brightness, timeout, auto_return
};

// Initialize page manager
void page_manager_init(void) {
    current_page = PAGE_WEATHER;
    previous_page = PAGE_WEATHER;
    needs_redraw = true;
    page_manager_reset_stats();
    ESP_LOGI(TAG, "Page manager initialized");
}

// Get current page
display_page_t page_manager_get_current(void) {
    return current_page;
}

// Forward declaration for reset function
static void reset_page_init_flags(void);

// Navigate to next page
void page_manager_next(void) {
    previous_page = current_page;
    current_page = (current_page + 1) % PAGE_COUNT;
    needs_redraw = true;
    reset_page_init_flags();  // Reset all page init flags
    ESP_LOGI(TAG, "Swipe right: %s -> %s", page_titles[previous_page], page_titles[current_page]);
    
    // Trigger immediate weather fetch if navigating to online weather page without data
    if (current_page == PAGE_WEATHER_ONLINE && !weather_api_has_data() && wifi_manager_is_connected()) {
        ESP_LOGI(TAG, "No weather data available, triggering immediate fetch...");
        weather_api_fetch(NULL);
    }
}

// Navigate to previous page
void page_manager_previous(void) {
    previous_page = current_page;
    current_page = (current_page - 1 + PAGE_COUNT) % PAGE_COUNT;
    needs_redraw = true;
    reset_page_init_flags();  // Reset all page init flags
    ESP_LOGI(TAG, "Swipe left: %s -> %s", page_titles[previous_page], page_titles[current_page]);
    
    // Trigger immediate weather fetch if navigating to online weather page without data
    if (current_page == PAGE_WEATHER_ONLINE && !weather_api_has_data() && wifi_manager_is_connected()) {
        ESP_LOGI(TAG, "No weather data available, triggering immediate fetch...");
        weather_api_fetch(NULL);
    }
}

// Set specific page
void page_manager_set_page(display_page_t page) {
    if (page < PAGE_COUNT) {
        previous_page = current_page;
        current_page = page;
        needs_redraw = true;
        reset_page_init_flags();  // Reset all page init flags
        ESP_LOGI(TAG, "Jump to page: %s", page_titles[current_page]);
        
        // Trigger immediate weather fetch if navigating to online weather page without data
        if (current_page == PAGE_WEATHER_ONLINE && !weather_api_has_data() && wifi_manager_is_connected()) {
            ESP_LOGI(TAG, "No weather data available, triggering immediate fetch...");
            weather_api_fetch(NULL);
        }
    }
}

// Update statistics
void page_manager_update_stats(float temperature, float humidity) {
    // Skip invalid readings
    if (temperature < -50.0 || temperature > 100.0) return;
    if (humidity < 0.0 || humidity > 100.0) return;
    
    // Update min/max
    if (temperature < stats.temp_min) stats.temp_min = temperature;
    if (temperature > stats.temp_max) stats.temp_max = temperature;
    if (humidity < stats.humidity_min) stats.humidity_min = humidity;
    if (humidity > stats.humidity_max) stats.humidity_max = humidity;
    
    // Update running average
    stats.temp_avg = ((stats.temp_avg * stats.sample_count) + temperature) / (stats.sample_count + 1);
    stats.humidity_avg = ((stats.humidity_avg * stats.sample_count) + humidity) / (stats.sample_count + 1);
    
    stats.sample_count++;
}

// Get statistics
const stats_data_t* page_manager_get_stats(void) {
    return &stats;
}

// Reset statistics
void page_manager_reset_stats(void) {
    stats.temp_min = 999.0;
    stats.temp_max = -999.0;
    stats.temp_avg = 0.0;
    stats.humidity_min = 999.0;
    stats.humidity_max = -999.0;
    stats.humidity_avg = 0.0;
    stats.sample_count = 0;
    ESP_LOGI(TAG, "Statistics reset");
}

// Check if redraw needed
bool page_manager_needs_redraw(void) {
    bool result = needs_redraw;
    needs_redraw = false;  // Clear flag
    return result;
}

// Helper: Calculate centered X position for text
static int get_centered_x(const char* text, int screen_width) {
    int text_width = strlen(text) * CHAR_WIDTH;
    return (screen_width - text_width) / 2;
}

// Reset all page initialization flags when switching pages
static void reset_page_init_flags(void) {
    // This is a placeholder - actual flags are static in their respective functions
    // The force_redraw mechanism will handle proper re-initialization
}

// ═══════════════════════════════════════════════════════════════════
// 🎨 BEAUTIFUL MODERN TOPBAR - Premium Design
// ═══════════════════════════════════════════════════════════════════
static void draw_page_indicator(TFT_t *dev) {
    static display_page_t last_drawn_page = (display_page_t)-1;
    static bool last_wifi_connected = false;
    
    bool wifi_connected = wifi_manager_is_connected();
    
    // Only redraw if page changed or WiFi status changed
    if (last_drawn_page == current_page && last_wifi_connected == wifi_connected) {
        return;  // Skip unnecessary redraw
    }
    
    last_drawn_page = current_page;
    last_wifi_connected = wifi_connected;
    
    // ═══════════════════════════════════════════════════════
    // Step 1: Draw Beautiful Gradient Background
    // ═══════════════════════════════════════════════════════
    draw_gradient_v(dev, 0, 0, 240, 38, BG_ELEVATED, BG_MEDIUM);
    
    // ═══════════════════════════════════════════════════════
    // Step 2: Add Accent Line at Top (Bright Blue)
    // ═══════════════════════════════════════════════════════
    lcdDrawFillRect(dev, 0, 0, 240, 2, ACCENT_PRIMARY);
    
    // ═══════════════════════════════════════════════════════
    // Step 3: Draw Glowing Page Title (Center)
    // ═══════════════════════════════════════════════════════
    const char* page_name = page_titles[current_page];
    int name_x = get_centered_x(page_name, 240);
    int name_y = 6;
    
    // Draw with glow effect for premium look
    draw_glow_text(dev, name_x, name_y, page_name, TEXT_BRIGHT, ACCENT_GLOW);
    
    // ═══════════════════════════════════════════════════════
    // Step 4: Modern Page Dots with Glow (Bottom Center)
    // ═══════════════════════════════════════════════════════
    uint16_t dot_spacing = 18;
    uint16_t dots_total_width = (PAGE_COUNT - 1) * dot_spacing;
    uint16_t dot_start_x = (240 - dots_total_width) / 2;
    uint16_t dot_y = 28;
    
    for (int i = 0; i < PAGE_COUNT; i++) {
        uint16_t dot_x = dot_start_x + i * dot_spacing;
        
        if (i == current_page) {
            // Current page: Glowing filled circle with halo
            lcdDrawFillCircle(dev, dot_x, dot_y, 4, ACCENT_PRIMARY);
            lcdDrawCircle(dev, dot_x, dot_y, 5, ACCENT_GLOW);
            // Inner highlight
            lcdDrawPixel(dev, dot_x-1, dot_y-1, ACCENT_ELECTRIC);
        } else {
            // Other pages: Subtle circle
            lcdDrawCircle(dev, dot_x, dot_y, 3, BORDER_NORMAL);
            lcdDrawFillCircle(dev, dot_x, dot_y, 1, TEXT_DIM);
        }
    }
    
    // ═══════════════════════════════════════════════════════
    // Step 5: Beautiful WiFi Indicator (Top Right)
    // ═══════════════════════════════════════════════════════
    if (wifi_connected) {
        // WiFi connected - Modern gradient signal bars
        // Bar 1 (shortest)
        lcdDrawFillRect(dev, 212, 8, 215, 12, GLOW_GREEN);
        lcdDrawFillRect(dev, 212, 7, 215, 8, STATUS_OK);  // Bright top
        
        // Bar 2 (medium)
        lcdDrawFillRect(dev, 217, 6, 220, 12, GLOW_GREEN);
        lcdDrawFillRect(dev, 217, 5, 220, 6, STATUS_OK);  // Bright top
        
        // Bar 3 (tallest)
        lcdDrawFillRect(dev, 222, 4, 225, 12, GLOW_GREEN);
        lcdDrawFillRect(dev, 222, 3, 225, 4, STATUS_OK);  // Bright top
        
        // Signal base
        lcdDrawFillCircle(dev, 213, 13, 2, STATUS_OK);
        
    } else {
        // WiFi disconnected - Glowing X mark
        // Draw thick X with glow
        lcdDrawLine(dev, 212, 4, 224, 12, ERROR_RED);
        lcdDrawLine(dev, 213, 4, 225, 12, ERROR_RED);
        lcdDrawLine(dev, 212, 12, 224, 4, ERROR_RED);
        lcdDrawLine(dev, 213, 12, 225, 4, ERROR_RED);
        
        // Dim glow effect
        uint8_t r = (ERROR_RED >> 11) & 0x1F;
        uint8_t g = (ERROR_RED >> 5) & 0x3F;
        uint8_t b = ERROR_RED & 0x1F;
        uint16_t dim_red = rgb565((r >> 1) << 3, (g >> 1) << 2, (b >> 1) << 3);
        
        lcdDrawLine(dev, 211, 3, 225, 13, dim_red);
        lcdDrawLine(dev, 211, 13, 225, 3, dim_red);
    }
    
    // ═══════════════════════════════════════════════════════
    // Step 6: Decorative Corner Elements
    // ═══════════════════════════════════════════════════════
    // Top left corner accent
    lcdDrawFillRect(dev, 0, 2, 3, 4, ACCENT_GLOW);
    lcdDrawFillRect(dev, 0, 4, 2, 6, ACCENT_DEEP);
    
    // Top right corner accent (opposite side from WiFi)
    lcdDrawFillRect(dev, 237, 2, 240, 4, ACCENT_GLOW);
    lcdDrawFillRect(dev, 238, 4, 240, 6, ACCENT_DEEP);
    
    // ═══════════════════════════════════════════════════════
    // Step 7: Bottom Separator with Shadow Effect
    // ═══════════════════════════════════════════════════════
    // Bright accent line
    lcdDrawFillRect(dev, 0, 36, 240, 37, ACCENT_PRIMARY);
    // Subtle shadow below
    lcdDrawFillRect(dev, 0, 37, 240, 38, BG_DARK);
}

// Draw weather page
static void draw_weather_page(TFT_t *dev, float temperature, float humidity,
                             bool sensor_ok, uint32_t read_count, uint32_t error_count) {
    // This uses the existing weather display functions
    update_temperature_display(dev, temperature);
    update_humidity_display(dev, humidity);
    update_status_bar(dev, sensor_ok, read_count, error_count);
}

// Draw dedicated clock page - SMART REDRAW (only when time/alarms change)
static void draw_clock_page(TFT_t *dev, bool force_redraw) {
    static bool page_initialized = false;
    static char prev_time_str[16] = "";
    static char prev_date_str[16] = "";
    static uint8_t prev_alarm_count = 255;
    static bool prev_time_synced = false;
    static bool prev_edit_mode = false;
    static int prev_editing_field = -1;
    
    // Reset on force redraw (page switch)
    if (force_redraw) {
        page_initialized = false;
    }
    
    // Get current time and alarm info
    char time_str[16];
    char date_str[16];
    clock_manager_get_time_string(time_str);
    clock_manager_get_date_string(date_str);
    uint8_t alarm_count = clock_manager_get_active_alarm_count();
    bool time_synced = clock_manager_is_time_set();
    
    // Check if anything changed
    bool time_changed = strcmp(time_str, prev_time_str) != 0;
    bool date_changed = strcmp(date_str, prev_date_str) != 0;
    bool alarm_changed = alarm_count != prev_alarm_count;
    bool sync_changed = time_synced != prev_time_synced;
    bool selection_changed = clock_state.selected_alarm != clock_state.prev_selected_alarm;
    bool edit_mode_changed = clock_state.in_edit_mode != prev_edit_mode;
    bool editing_field_changed = clock_state.editing_field != prev_editing_field;
    
    // Only redraw if something changed or page not initialized
    if (page_initialized && !time_changed && !date_changed && !alarm_changed && 
        !sync_changed && !selection_changed && !edit_mode_changed && !editing_field_changed) {
        return; // Skip unnecessary redraw
    }
    
    // Clear content area when entering page or data changed (240x240)
    lcdDrawFillRect(dev, 0, 38, 239, 239, BLACK);
    page_initialized = true;
    
    // Large time display in center
    int center_x = 120;
    
    if (time_synced) {
        // Draw large time using custom font with modern card (compact for 240x240)
        draw_card(dev, 10, 60, 220, 40, BG_ELEVATED, ACCENT_PRIMARY);
        draw_gradient_v(dev, 11, 61, 229, 63, ACCENT_PRIMARY, BG_ELEVATED);
        
        uint16_t time_width = get_large_time_width(time_str);
        int time_x = center_x - time_width / 2;  // Perfect centering
        
        // Draw large time with custom font and glow effect
        draw_large_time(dev, time_x, 68, time_str, GLOW_YELLOW);
        
        // Date below time in separate card (compact)
        draw_card(dev, 10, 108, 220, 20, CARD_BG, BORDER_BRIGHT);
        int date_len = strlen(date_str);
        int date_x = center_x - (date_len * 9) / 2;  // Approximate centering
        draw_simple_text(dev, date_x, 114, date_str, TEXT_SECONDARY, 0xFFFF);
        
    } else {
        // Show "Time not synced" message in warning card (compact)
        draw_card(dev, 10, 70, 220, 40, rgb565(50, 20, 20), ERROR_RED);
        draw_simple_text(dev, 40, 78, "TIME NOT SYNCED", ERROR_RED, 0xFFFF);
        draw_simple_text(dev, 45, 94, "Connect to WiFi", TEXT_SECONDARY, 0xFFFF);
    }
    
    // Alarm section with modern cards (compact for 240x240)
    int alarm_y = 135;
    draw_card(dev, 10, alarm_y, 220, 16, BG_ELEVATED, rgb565(255, 200, 0));
    draw_simple_text(dev, 80, alarm_y+4, "ALARMS", rgb565(255, 200, 0), 0xFFFF);
    alarm_y += 22;
    
    // Show individual alarms with modern card highlighting
    for (int i = 0; i < 3; i++) {  // Show first 3 alarms
        alarm_t alarm;
        if (clock_manager_get_alarm(i, &alarm) == ESP_OK) {
            int item_y = alarm_y + i * 26;  // Compact spacing for 240x240
            
            // Determine card colors based on selection and edit mode
            uint16_t bg_color, border_color;
            if (i == clock_state.selected_alarm) {
                bg_color = clock_state.in_edit_mode ? rgb565(255, 150, 0) : rgb565(50, 100, 150);
                border_color = clock_state.in_edit_mode ? WARNING_ORANGE : ACCENT_PRIMARY;
            } else {
                bg_color = CARD_BG;
                border_color = alarm.enabled ? SUCCESS_GREEN : BORDER_DIM;
            }
            
            // Draw alarm card (compact for 240x240)
            draw_card(dev, 10, item_y, 220, 22, bg_color, border_color);
            
            // Alarm text
            char alarm_text[32];
            snprintf(alarm_text, sizeof(alarm_text), "%d: %02d:%02d %s", 
                     i + 1, alarm.hour, alarm.minute, alarm.enabled ? "ON" : "OFF");
            
            uint16_t text_color;
            if (i == clock_state.selected_alarm) {
                text_color = TEXT_BRIGHT;
            } else {
                text_color = alarm.enabled ? SUCCESS_GREEN : TEXT_DIM;
            }
            
            draw_simple_text(dev, 20, item_y + 7, alarm_text, text_color, 0xFFFF);
            
            // Draw alarm icon (compact)
            draw_alarm_icon(dev, 195, item_y + 6, alarm.enabled, text_color);
            
            // Show field highlighting in edit mode with glow effect
            if (i == clock_state.selected_alarm && clock_state.in_edit_mode) {
                uint16_t highlight_color = GLOW_YELLOW;
                switch (clock_state.editing_field) {
                    case 0: // Hour
                        lcdDrawRect(dev, 35, item_y + 5, 50, item_y + 16, highlight_color);
                        lcdDrawRect(dev, 36, item_y + 6, 49, item_y + 15, highlight_color);
                        break;
                    case 1: // Minute
                        lcdDrawRect(dev, 54, item_y + 5, 69, item_y + 16, highlight_color);
                        lcdDrawRect(dev, 55, item_y + 6, 68, item_y + 15, highlight_color);
                        break;
                    case 2: // Enabled
                        lcdDrawRect(dev, 73, item_y + 5, 95, item_y + 16, highlight_color);
                        lcdDrawRect(dev, 74, item_y + 6, 94, item_y + 15, highlight_color);
                        break;
                }
            }
        }
    }
    
    // Show total active alarms
    if (alarm_count > 0) {
        char count_text[16];
        snprintf(count_text, sizeof(count_text), "Active: %d", alarm_count);
        draw_simple_text(dev, 20, alarm_y + 90, count_text, rgb565(255, 200, 0), BLACK);
    } else {
        draw_simple_text(dev, 20, alarm_y + 90, "No active alarms", rgb565(100, 100, 100), BLACK);
    }
    
    // Show instructions at bottom
    if (clock_state.in_edit_mode) {
        char edit_text[40];
        const char* field_names[] = {"HOUR", "MINUTE", "ON/OFF"};
        snprintf(edit_text, sizeof(edit_text), "EDIT %s - ROTATE/PRESS", field_names[clock_state.editing_field]);
        draw_simple_text(dev, 15, 290, edit_text, rgb565(255, 150, 0), BLACK);
    } else {
        draw_simple_text(dev, 15, 290, "ROTATE: Select  PRESS: Edit", rgb565(150, 150, 150), BLACK);
    }
    
    // Save previous values
    strncpy(prev_time_str, time_str, sizeof(prev_time_str) - 1);
    strncpy(prev_date_str, date_str, sizeof(prev_date_str) - 1);
    prev_alarm_count = alarm_count;
    prev_time_synced = time_synced;
    prev_edit_mode = clock_state.in_edit_mode;
    prev_editing_field = clock_state.editing_field;
    clock_state.prev_selected_alarm = clock_state.selected_alarm;
}

// Draw statistics page - SMART REDRAW (only when data changes)
static void draw_statistics_page(TFT_t *dev, bool force_redraw) {
    static bool page_initialized = false;
    static uint32_t last_sample_count = 0;
    
    // Reset on force redraw (page switch)
    if (force_redraw) {
        page_initialized = false;
    }
    
    // Only redraw if data changed or page not initialized
    if (page_initialized && last_sample_count == stats.sample_count) {
        return; // Skip unnecessary redraw
    }
    
    last_sample_count = stats.sample_count;
    char text[50];
    
    // Clear content area when entering page or data changed (240x240)
    lcdDrawFillRect(dev, 0, 38, 239, 239, BLACK);
    page_initialized = true;
    
    int y = 50;  // Starting position (240x240 optimized)
    
    // Title card with sample count (compact)
    draw_card(dev, 10, y, 220, 22, BG_ELEVATED, ACCENT_PRIMARY);
    snprintf(text, sizeof(text), "STATS N=%lu", stats.sample_count);
    draw_simple_text(dev, 20, y+7, text, TEXT_BRIGHT, 0xFFFF);
    y += 32;
    
    // ═══════════════════════════════════════════════════════════
    // Temperature Section with Visual Gauges (compact)
    // ═══════════════════════════════════════════════════════════
    draw_card(dev, 10, y, 220, 55, CARD_BG, rgb565(255, 150, 100));
    draw_gradient_v(dev, 11, y+1, 229, y+3, rgb565(255, 150, 100), CARD_BG);
    
    draw_simple_text(dev, 20, y+6, "TEMP C", rgb565(255, 180, 100), 0xFFFF);
    
    // Min/Avg/Max in compact layout
    snprintf(text, sizeof(text), "%.1f", stats.temp_min);
    draw_simple_text(dev, 20, y+20, text, TEXT_SECONDARY, 0xFFFF);
    snprintf(text, sizeof(text), "%.1f", stats.temp_avg);
    draw_simple_text(dev, 85, y+20, text, TEXT_PRIMARY, 0xFFFF);
    snprintf(text, sizeof(text), "%.1f", stats.temp_max);
    draw_simple_text(dev, 150, y+20, text, TEXT_BRIGHT, 0xFFFF);
    
    // Single progress bar for range
    uint8_t temp_avg_pct = (uint8_t)((stats.temp_avg + 10) * 2);
    if (temp_avg_pct > 100) temp_avg_pct = 100;
    draw_progress_bar(dev, 20, y+38, 200, 10, temp_avg_pct, VALUE_COOL, VALUE_WARM);
    
    y += 65;
    
    // ═══════════════════════════════════════════════════════════
    // Humidity Section with Visual Gauges (compact)
    // ═══════════════════════════════════════════════════════════
    draw_card(dev, 10, y, 220, 55, CARD_BG, rgb565(100, 200, 255));
    draw_gradient_v(dev, 11, y+1, 229, y+3, rgb565(100, 200, 255), CARD_BG);
    
    draw_simple_text(dev, 20, y+6, "HUMID %", rgb565(100, 180, 255), 0xFFFF);
    
    // Min/Avg/Max in compact layout
    snprintf(text, sizeof(text), "%.0f", stats.humidity_min);
    draw_simple_text(dev, 20, y+20, text, TEXT_SECONDARY, 0xFFFF);
    snprintf(text, sizeof(text), "%.0f", stats.humidity_avg);
    draw_simple_text(dev, 85, y+20, text, TEXT_PRIMARY, 0xFFFF);
    snprintf(text, sizeof(text), "%.0f", stats.humidity_max);
    draw_simple_text(dev, 150, y+20, text, TEXT_BRIGHT, 0xFFFF);
    
    // Single progress bar for range
    uint8_t humid_avg_pct = (uint8_t)stats.humidity_avg;
    if (humid_avg_pct > 100) humid_avg_pct = 100;
    draw_progress_bar(dev, 20, y+38, 200, 10, humid_avg_pct, rgb565(100, 200, 255), rgb565(0, 150, 255));
}

// Draw settings page - SMART REDRAW (only when settings change)
static void draw_settings_page(TFT_t *dev, bool force_redraw) {
    static bool page_initialized = false;
    static int prev_sel = -1;
    static bool prev_edit_mode = false;
    static float prev_temp_offset = 0.0;
    static float prev_humidity_offset = 0.0;
    static int prev_brightness = 0;
    static int prev_timeout = 0;
    static bool prev_auto_return = false;
    
    // Reset on force redraw (page switch)
    if (force_redraw) {
        page_initialized = false;
    }
    
    char text[60];
    menu_state_t *menu_state = menu_get_state();
    int sel = settings_state.selected_item;
    bool edit_mode = settings_state.in_edit_mode;
    
    // Check if anything changed
    bool settings_changed = (prev_sel != sel) ||
                           (prev_edit_mode != edit_mode) ||
                           (prev_temp_offset != menu_state->temp_offset) ||
                           (prev_humidity_offset != menu_state->humidity_offset) ||
                           (prev_brightness != menu_state->display_brightness) ||
                           (prev_timeout != menu_state->menu_timeout) ||
                           (prev_auto_return != menu_state->auto_return);
    
    // Only redraw if page not initialized or settings changed
    if (page_initialized && !settings_changed) {
        return;  // Skip unnecessary redraw
    }
    
    // Clear content area when entering page or settings changed (240x240)
    lcdDrawFillRect(dev, 0, 38, 239, 239, BLACK);
    page_initialized = true;
    
    // Update tracked state
    prev_sel = sel;
    prev_edit_mode = edit_mode;
    prev_temp_offset = menu_state->temp_offset;
    prev_humidity_offset = menu_state->humidity_offset;
    prev_brightness = menu_state->display_brightness;
    prev_timeout = menu_state->menu_timeout;
    prev_auto_return = menu_state->auto_return;
    
    int y = 50;  // Starting position (240x240 optimized)
    
    // Title card (compact for 240x240)
    draw_card(dev, 10, y, 220, 18, BG_ELEVATED, ACCENT_PRIMARY);
    draw_simple_text(dev, 70, y+5, "SETTINGS", TEXT_BRIGHT, 0xFFFF);
    y += 28;
    
    // Setting 1: Temp Offset (compact)
    uint16_t bg1 = (sel == 0) ? (edit_mode ? rgb565(255, 150, 0) : rgb565(50, 100, 150)) : CARD_BG;
    draw_card(dev, 10, y, 220, 24, bg1, sel == 0 ? WARNING_ORANGE : BORDER_NORMAL);
    snprintf(text, sizeof(text), "Temp %+.1fC", menu_state->temp_offset);
    draw_simple_text(dev, 20, y+8, text, sel == 0 ? TEXT_BRIGHT : TEXT_PRIMARY, 0xFFFF);
    y += 28;
    
    // Setting 2: Humidity Offset (compact)
    uint16_t bg2 = (sel == 1) ? (edit_mode ? rgb565(255, 150, 0) : rgb565(50, 100, 150)) : CARD_BG;
    draw_card(dev, 10, y, 220, 24, bg2, sel == 1 ? WARNING_ORANGE : BORDER_NORMAL);
    snprintf(text, sizeof(text), "Humid %+.1f%%", menu_state->humidity_offset);
    draw_simple_text(dev, 20, y+8, text, sel == 1 ? TEXT_BRIGHT : TEXT_PRIMARY, 0xFFFF);
    y += 28;
    
    // Setting 3: Brightness with progress bar (compact)
    uint16_t bg3 = (sel == 2) ? (edit_mode ? rgb565(255, 150, 0) : rgb565(50, 100, 150)) : CARD_BG;
    draw_card(dev, 10, y, 220, 32, bg3, sel == 2 ? WARNING_ORANGE : BORDER_NORMAL);
    snprintf(text, sizeof(text), "Bright %d%%", menu_state->display_brightness);
    draw_simple_text(dev, 20, y+6, text, sel == 2 ? TEXT_BRIGHT : TEXT_PRIMARY, 0xFFFF);
    draw_progress_bar(dev, 20, y+19, 200, 8, menu_state->display_brightness, 
                      rgb565(50, 50, 50), rgb565(255, 255, 100));
    y += 36;
    
    // Setting 4: Timeout with progress bar (compact)
    uint16_t bg4 = (sel == 3) ? (edit_mode ? rgb565(255, 150, 0) : rgb565(50, 100, 150)) : CARD_BG;
    draw_card(dev, 10, y, 220, 32, bg4, sel == 3 ? WARNING_ORANGE : BORDER_NORMAL);
    snprintf(text, sizeof(text), "Timeout %ds", menu_state->menu_timeout);
    draw_simple_text(dev, 20, y+6, text, sel == 3 ? TEXT_BRIGHT : TEXT_PRIMARY, 0xFFFF);
    uint8_t timeout_pct = (menu_state->menu_timeout * 100) / TIMEOUT_MAX;
    draw_progress_bar(dev, 20, y+19, 200, 8, timeout_pct, 
                      rgb565(100, 200, 255), rgb565(0, 150, 255));
    y += 36;
    
    // Setting 5: Auto Return toggle (compact)
    uint16_t bg5 = (sel == 4) ? (edit_mode ? rgb565(255, 150, 0) : rgb565(50, 100, 150)) : CARD_BG;
    draw_card(dev, 10, y, 220, 24, bg5, sel == 4 ? WARNING_ORANGE : BORDER_NORMAL);
    snprintf(text, sizeof(text), "Auto %s", menu_state->auto_return ? "ON" : "OFF");
    uint16_t toggle_color = menu_state->auto_return ? SUCCESS_GREEN : rgb565(100, 100, 100);
    draw_simple_text(dev, 20, y+8, text, sel == 4 ? TEXT_BRIGHT : toggle_color, 0xFFFF);
}

// Draw online weather page - SMART REDRAW (only when data changes)
static void draw_online_weather_page(TFT_t *dev, bool force_redraw) {
    static bool page_initialized = false;
    static bool prev_wifi_connected = false;
    static bool prev_has_data = false;
    static uint32_t prev_timestamp = 0;
    
    // Reset on force redraw (page switch)
    if (force_redraw) {
        page_initialized = false;
    }
    
    char text[64];
    const weather_data_t *weather = weather_api_get_data();
    bool wifi_connected = wifi_manager_is_connected();
    bool has_data = weather_api_has_data();
    uint32_t current_timestamp = has_data ? weather->last_update : 0;
    
    // Check if anything changed
    bool state_changed = (prev_wifi_connected != wifi_connected) ||
                        (prev_has_data != has_data) ||
                        (prev_timestamp != current_timestamp);
    
    // Only redraw if page not initialized or state changed
    if (page_initialized && !state_changed) {
        return;  // Skip unnecessary redraw
    }
    
    // Clear content area when entering page or state changed (240x240)
    lcdDrawFillRect(dev, 0, 38, 239, 239, BLACK);
    page_initialized = true;
    
    // Update tracked state
    prev_wifi_connected = wifi_connected;
    prev_has_data = has_data;
    prev_timestamp = current_timestamp;
    
    // Check WiFi status
    if (!wifi_connected) {
        draw_simple_text(dev, 20, 100, "NO WIFI", ERROR_RED, BLACK);
        draw_simple_text(dev, 20, 120, "Please connect", TEXT_SECONDARY, BLACK);
        return;
    }
    
    // Check data availability
    if (!has_data) {
        draw_simple_text(dev, 20, 100, "LOADING", LIGHT_BLUE, BLACK);
        draw_simple_text(dev, 20, 120, "Getting data...", TEXT_SECONDARY, BLACK);
        return;
    }
    
    // Display weather with modern card-based layout (240x240 optimized)
    int y = 50;  // Starting Y position
    
    // City header card (compact)
    draw_card(dev, 10, y, 220, 22, BG_ELEVATED, ACCENT_PRIMARY);
    snprintf(text, sizeof(text), "%s", weather->city);
    int city_x = 120 - (strlen(text) * 9) / 2;  // Center text
    draw_simple_text(dev, city_x, y+7, text, TEXT_BRIGHT, 0xFFFF);
    y += 30;
    
    // Main temperature card with icon (compact)
    draw_card(dev, 10, y, 220, 38, CARD_BG, rgb565(255, 150, 100));
    draw_gradient_v(dev, 11, y+1, 229, y+3, rgb565(255, 150, 100), CARD_BG);
    
    // Weather icon (smaller)
    draw_weather_icon(dev, 20, y+10, weather->description, rgb565(255, 200, 100));
    
    // Temperature value
    snprintf(text, sizeof(text), "%.1fC", weather->temperature);
    draw_simple_text(dev, 50, y+8, text, rgb565(255, 200, 100), 0xFFFF);
    
    // Feels like
    snprintf(text, sizeof(text), "Feel %.1fC", weather->feels_like);
    draw_simple_text(dev, 50, y+22, text, TEXT_SECONDARY, 0xFFFF);
    y += 46;
    
    // Humidity & Pressure card (compact)
    draw_card(dev, 10, y, 220, 36, CARD_BG, rgb565(100, 200, 255));
    draw_gradient_v(dev, 11, y+1, 229, y+3, rgb565(100, 200, 255), CARD_BG);
    
    // Humidity with progress bar
    snprintf(text, sizeof(text), "H %.0f%%", weather->humidity);
    draw_simple_text(dev, 20, y+6, text, rgb565(100, 180, 255), 0xFFFF);
    uint8_t humid_pct = (uint8_t)weather->humidity;
    if (humid_pct > 100) humid_pct = 100;
    draw_progress_bar(dev, 20, y+18, 200, 7, humid_pct, 
                      rgb565(100, 200, 255), rgb565(0, 150, 255));
    
    // Pressure
    snprintf(text, sizeof(text), "P %.0fhPa", weather->pressure);
    draw_simple_text(dev, 120, y+6, text, TEXT_SECONDARY, 0xFFFF);
    y += 44;
    
    // Wind card (compact)
    draw_card(dev, 10, y, 220, 28, CARD_BG, rgb565(100, 255, 150));
    draw_gradient_v(dev, 11, y+1, 229, y+3, rgb565(100, 255, 150), CARD_BG);
    
    const char *dir = "N";
    int deg = weather->wind_deg;
    if (deg > 337 || deg <= 22) dir = "N";
    else if (deg <= 67) dir = "NE";
    else if (deg <= 112) dir = "E";
    else if (deg <= 157) dir = "SE";
    else if (deg <= 202) dir = "S";
    else if (deg <= 247) dir = "SW";
    else if (deg <= 292) dir = "W";
    else dir = "NW";
    
    snprintf(text, sizeof(text), "Wind %.1fm/s %s", weather->wind_speed, dir);
    draw_simple_text(dev, 20, y+6, text, SUCCESS_GREEN, 0xFFFF);
    
    // Description
    draw_simple_text(dev, 20, y+18, weather->description, LIGHT_BLUE, 0xFFFF);
}

// Initialize display with modern design
void page_manager_init_display(TFT_t *dev) {
    // Fill background - dark theme
    lcdFillScreen(dev, BLACK);
    
    // Draw modern top bar
    draw_page_indicator(dev);
    
    // Draw subtle separator line under top bar
    lcdDrawFillRect(dev, 0, 35, 240, 37, rgb565(50, 60, 80));
    
    ESP_LOGI(TAG, "Display initialized with modern design");
}

// Draw current page (ULTRA FAST - OPTIMIZED FOR SPEED)
void page_manager_draw_page(TFT_t *dev, float temperature, float humidity,
                           bool sensor_ok, uint32_t read_count, uint32_t error_count) {
    // Check if full redraw needed
    bool force_redraw = page_manager_needs_redraw();
    
    // Ultra-fast redraw if page changed
    if (force_redraw) {
        ESP_LOGI(TAG, "Fast switch: %s", page_titles[current_page]);
        
        // Single large clear operation (faster than multiple small ones)
        lcdDrawFillRect(dev, 0, 36, CONFIG_WIDTH-1, CONFIG_HEIGHT-1, rgb565(20, 25, 35));
        
        // Update page indicator
        draw_page_indicator(dev);
        
        // Weather page: draw cards in optimized batched operations
        if (current_page == PAGE_WEATHER) {
            // Draw cards immediately on page entry
            init_weather_display(dev);
            // Clear any residual clock display area
            clear_clock_display_area(dev);
        }
    }
    
    // Draw page content (with smart incremental updates)
    switch (current_page) {
        case PAGE_WEATHER:
            // Weather always updates (temperature/humidity changes frequently)
            draw_weather_page(dev, temperature, humidity, sensor_ok, read_count, error_count);
            break;
            
        case PAGE_STATISTICS:
            // Statistics only update when data changes
            draw_statistics_page(dev, force_redraw);
            break;
            
        case PAGE_CLOCK:
            // Clock and alarm page
            draw_clock_page(dev, force_redraw);
            break;
            
        case PAGE_SETTINGS:
            // Interactive settings page (always update for nav/edit)
            draw_settings_page(dev, force_redraw);
            break;
            
        case PAGE_WEATHER_ONLINE:
            // Online weather page (API data)
            draw_online_weather_page(dev, force_redraw);
            break;
            
        default:
            break;
    }
}

// Handle encoder events on settings page (page 5)
void page_manager_handle_settings_input(int event) {
    menu_state_t *menu_state = menu_get_state();
    
    switch (event) {
        case ROTARY_ENCODER_EVENT_CLOCKWISE:
            if (settings_state.in_edit_mode) {
                // Adjust value up
                switch (settings_state.selected_item) {
                    case 0: // Temp offset
                        menu_state->temp_offset += TEMP_OFFSET_STEP;
                        if (menu_state->temp_offset > TEMP_OFFSET_MAX) 
                            menu_state->temp_offset = TEMP_OFFSET_MAX;
                        break;
                    case 1: // Humidity offset
                        menu_state->humidity_offset += HUMIDITY_OFFSET_STEP;
                        if (menu_state->humidity_offset > HUMIDITY_OFFSET_MAX)
                            menu_state->humidity_offset = HUMIDITY_OFFSET_MAX;
                        break;
                    case 2: // Brightness
                        menu_state->display_brightness += BRIGHTNESS_STEP;
                        if (menu_state->display_brightness > BRIGHTNESS_MAX)
                            menu_state->display_brightness = BRIGHTNESS_MAX;
                        break;
                    case 3: // Timeout
                        menu_state->menu_timeout += TIMEOUT_STEP;
                        if (menu_state->menu_timeout > TIMEOUT_MAX)
                            menu_state->menu_timeout = TIMEOUT_MAX;
                        break;
                    case 4: // Auto return (toggle)
                        menu_state->auto_return = !menu_state->auto_return;
                        break;
                }
                ESP_LOGI(TAG, "Adjusted setting %d", settings_state.selected_item);
            } else {
                // Navigate down
                settings_state.selected_item = (settings_state.selected_item + 1) % settings_state.max_items;
                ESP_LOGI(TAG, "Navigate to item %d", settings_state.selected_item);
            }
            break;
            
        case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
            if (settings_state.in_edit_mode) {
                // Adjust value down
                switch (settings_state.selected_item) {
                    case 0: // Temp offset
                        menu_state->temp_offset -= TEMP_OFFSET_STEP;
                        if (menu_state->temp_offset < TEMP_OFFSET_MIN)
                            menu_state->temp_offset = TEMP_OFFSET_MIN;
                        break;
                    case 1: // Humidity offset
                        menu_state->humidity_offset -= HUMIDITY_OFFSET_STEP;
                        if (menu_state->humidity_offset < HUMIDITY_OFFSET_MIN)
                            menu_state->humidity_offset = HUMIDITY_OFFSET_MIN;
                        break;
                    case 2: // Brightness
                        menu_state->display_brightness -= BRIGHTNESS_STEP;
                        if (menu_state->display_brightness < BRIGHTNESS_MIN)
                            menu_state->display_brightness = BRIGHTNESS_MIN;
                        break;
                    case 3: // Timeout
                        menu_state->menu_timeout -= TIMEOUT_STEP;
                        if (menu_state->menu_timeout < TIMEOUT_MIN)
                            menu_state->menu_timeout = TIMEOUT_MIN;
                        break;
                    case 4: // Auto return (toggle)
                        menu_state->auto_return = !menu_state->auto_return;
                        break;
                }
                ESP_LOGI(TAG, "Adjusted setting %d", settings_state.selected_item);
            } else {
                // Navigate up
                settings_state.selected_item = (settings_state.selected_item - 1 + settings_state.max_items) % settings_state.max_items;
                ESP_LOGI(TAG, "Navigate to item %d", settings_state.selected_item);
            }
            break;
            
        case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
            // Toggle edit mode
            settings_state.in_edit_mode = !settings_state.in_edit_mode;
            ESP_LOGI(TAG, "Settings edit mode: %s", settings_state.in_edit_mode ? "ON" : "OFF");
            break;
            
        default:
            break;
    }
}

// Check if settings page is in edit mode
bool page_manager_is_settings_editing(void) {
    return settings_state.in_edit_mode;
}

// Handle encoder events on clock page (page 4)
void page_manager_handle_clock_input(int event) {
    switch (event) {
        case ROTARY_ENCODER_EVENT_CLOCKWISE:
            if (clock_state.in_edit_mode) {
                // Adjust alarm value up
                alarm_t alarm;
                if (clock_manager_get_alarm(clock_state.selected_alarm, &alarm) == ESP_OK) {
                    switch (clock_state.editing_field) {
                        case 0: // Hour
                            alarm.hour = (alarm.hour + 1) % 24;
                            break;
                        case 1: // Minute
                            alarm.minute = (alarm.minute + 1) % 60;
                            break;
                        case 2: // Enabled
                            alarm.enabled = !alarm.enabled;
                            break;
                    }
                    clock_manager_set_alarm(clock_state.selected_alarm, &alarm);
                    ESP_LOGI(TAG, "Adjusted alarm %d field %d", clock_state.selected_alarm, clock_state.editing_field);
                }
            } else {
                // Navigate down through alarms
                clock_state.selected_alarm = (clock_state.selected_alarm + 1) % clock_state.max_alarms;
                ESP_LOGI(TAG, "Navigate to alarm %d", clock_state.selected_alarm);
            }
            break;
            
        case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
            if (clock_state.in_edit_mode) {
                // Adjust alarm value down
                alarm_t alarm;
                if (clock_manager_get_alarm(clock_state.selected_alarm, &alarm) == ESP_OK) {
                    switch (clock_state.editing_field) {
                        case 0: // Hour
                            alarm.hour = (alarm.hour - 1 + 24) % 24;
                            break;
                        case 1: // Minute
                            alarm.minute = (alarm.minute - 1 + 60) % 60;
                            break;
                        case 2: // Enabled
                            alarm.enabled = !alarm.enabled;
                            break;
                    }
                    clock_manager_set_alarm(clock_state.selected_alarm, &alarm);
                    ESP_LOGI(TAG, "Adjusted alarm %d field %d", clock_state.selected_alarm, clock_state.editing_field);
                }
            } else {
                // Navigate up through alarms
                clock_state.selected_alarm = (clock_state.selected_alarm - 1 + clock_state.max_alarms) % clock_state.max_alarms;
                ESP_LOGI(TAG, "Navigate to alarm %d", clock_state.selected_alarm);
            }
            break;
            
        case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
            if (clock_state.in_edit_mode) {
                // Cycle through fields or exit edit mode
                clock_state.editing_field = (clock_state.editing_field + 1) % 3;
                if (clock_state.editing_field == 0) {
                    // Completed all fields, exit edit mode
                    clock_state.in_edit_mode = false;
                    ESP_LOGI(TAG, "Exited alarm edit mode");
                } else {
                    ESP_LOGI(TAG, "Editing alarm %d field %d", clock_state.selected_alarm, clock_state.editing_field);
                }
            } else {
                // Enter edit mode for selected alarm
                clock_state.in_edit_mode = true;
                clock_state.editing_field = 0; // Start with hour
                ESP_LOGI(TAG, "Entered alarm edit mode for alarm %d", clock_state.selected_alarm);
            }
            break;
            
        default:
            break;
    }
}

// Check if clock page is in edit mode
bool page_manager_is_clock_editing(void) {
    return clock_state.in_edit_mode;
}
