#ifndef MENU_SYSTEM_H
#define MENU_SYSTEM_H

#include "st7789.h"
#include <stdint.h>
#include <stdbool.h>

// Enhanced menu system
typedef enum {
    MENU_MAIN = 0,
    MENU_SETTINGS,
    MENU_CALIBRATION,
    MENU_ABOUT,
    MENU_DISPLAY_SETTINGS,
    MENU_SENSOR_SETTINGS,
    MENU_ALARMS,
    MENU_CLOCK_SETTINGS
} menu_page_t;

typedef struct {
    const char* title;
    const char* items[8];
    int item_count;
    uint16_t icon_color;
} menu_page_info_t;

typedef struct {
    menu_page_t current_page;
    menu_page_t parent_page;
    int selected_item;
    int prev_selected_item;  // Track previous selection for partial updates
    int max_items;
    bool in_edit_mode;
    bool menu_animation;
    uint32_t animation_start_time;
    float temp_offset;
    float humidity_offset;
    int display_brightness;
    int menu_timeout;
    bool auto_return;
    bool menu_needs_full_redraw;  // Flag for full vs partial redraw
    int editing_alarm_index;      // Which alarm is being edited (-1 = none)
    int editing_alarm_field;      // Which field: 0=hour, 1=minute, 2=enabled
} menu_state_t;

/**
 * @brief Initialize the menu system
 */
void menu_system_init(void);

/**
 * @brief Get pointer to menu state (for reading/modifying settings)
 * 
 * @return Pointer to menu state structure
 */
menu_state_t* menu_get_state(void);

/**
 * @brief Draw menu overlay on display
 * 
 * @param dev TFT device handle
 */
void menu_draw_overlay(TFT_t *dev);

/**
 * @brief Draw a single menu item
 * 
 * @param dev TFT device handle
 * @param item_index Index of item to draw
 * @param page_info Page information structure
 */
void menu_draw_item(TFT_t *dev, int item_index, const menu_page_info_t *page_info);

/**
 * @brief Draw navigation hints at bottom of menu
 * 
 * @param dev TFT device handle
 */
void menu_draw_navigation_hints(TFT_t *dev);

/**
 * @brief Draw setting value indicator
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param setting_index Setting index
 * @param color Text color
 */
void menu_draw_setting_value(TFT_t *dev, uint16_t x, uint16_t y, int setting_index, uint16_t color);

/**
 * @brief Draw alarm value indicator
 * 
 * @param dev TFT device handle
 * @param x X coordinate
 * @param y Y coordinate
 * @param alarm_index Alarm index
 * @param color Text color
 */
void menu_draw_alarm_value(TFT_t *dev, uint16_t x, uint16_t y, int alarm_index, uint16_t color);

/**
 * @brief Handle encoder events for menu navigation
 * 
 * @param dev TFT device handle
 * @param event Encoder event
 * @param show_menu Pointer to menu visibility flag
 * @param menu_changed Pointer to menu changed flag
 */
void menu_handle_encoder_event(TFT_t *dev, int event, bool *show_menu, bool *menu_changed);

/**
 * @brief Navigate to a specific menu page
 * 
 * @param page Target page
 */
void menu_navigate_to_page(menu_page_t page);

/**
 * @brief Handle menu item selection
 * 
 * @param show_menu Pointer to menu visibility flag
 */
void menu_handle_selection(bool *show_menu);

/**
 * @brief Adjust setting value in edit mode
 * 
 * @param direction Direction of adjustment (1 or -1)
 */
void menu_adjust_setting(int direction);

/**
 * @brief Reset all settings to defaults
 */
void menu_reset_all_settings(void);

/**
 * @brief Perform automatic sensor calibration
 */
void menu_perform_auto_calibration(void);

/**
 * @brief Get menu page information
 * 
 * @param page Page identifier
 * @return Pointer to page information structure
 */
const menu_page_info_t* menu_get_page_info(menu_page_t page);

#endif // MENU_SYSTEM_H
