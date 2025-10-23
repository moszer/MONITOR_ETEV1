#ifndef PAGE_MANAGER_H
#define PAGE_MANAGER_H
#include "st7789.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Display page identifiers
 */
typedef enum {
    PAGE_WEATHER = 0,      // Main weather display (local sensor)
    PAGE_WEATHER_ONLINE,   // Online weather from API (Page 2)
    PAGE_STATISTICS,       // Min/max statistics (Page 3)
    PAGE_CLOCK,            // Clock and alarm display (Page 4)
    PAGE_SETTINGS,         // Interactive settings (Page 5 - Last)
    PAGE_COUNT             // Total number of pages
} display_page_t;

/**
 * @brief Statistics data structure
 */
typedef struct {
    float temp_min;
    float temp_max;
    float temp_avg;
    float humidity_min;
    float humidity_max;
    float humidity_avg;
    uint32_t sample_count;
} stats_data_t;

/**
 * @brief Initialize page manager
 */
void page_manager_init(void);

/**
 * @brief Initialize the static title bar (call once at startup)
 * 
 * @param dev TFT device handle
 */
void page_manager_init_display(TFT_t *dev);

/**
 * @brief Get current page
 * 
 * @return Current page identifier
 */
display_page_t page_manager_get_current(void);

/**
 * @brief Navigate to next page (swipe right)
 */
void page_manager_next(void);

/**
 * @brief Navigate to previous page (swipe left)
 */
void page_manager_previous(void);

/**
 * @brief Set specific page
 * 
 * @param page Target page
 */
void page_manager_set_page(display_page_t page);

/**
 * @brief Update statistics with new sensor data
 * 
 * @param temperature Current temperature
 * @param humidity Current humidity
 */
void page_manager_update_stats(float temperature, float humidity);

/**
 * @brief Get statistics data
 * 
 * @return Pointer to statistics structure
 */
const stats_data_t* page_manager_get_stats(void);

/**
 * @brief Reset statistics
 */
void page_manager_reset_stats(void);

/**
 * @brief Draw current page
 * 
 * @param dev TFT device handle
 * @param temperature Current temperature
 * @param humidity Current humidity
 * @param sensor_ok Sensor status
 * @param read_count Read counter
 * @param error_count Error counter
 */
void page_manager_draw_page(TFT_t *dev, float temperature, float humidity, 
                            bool sensor_ok, uint32_t read_count, uint32_t error_count);

/**
 * @brief Check if page needs redraw (after navigation)
 * 
 * @return true if redraw needed
 */
bool page_manager_needs_redraw(void);

/**
 * @brief Handle encoder events on settings page (page 4)
 * 
 * @param event Encoder event type
 */
void page_manager_handle_settings_input(int event);

/**
 * @brief Check if settings page is in edit mode
 * 
 * @return true if editing a setting
 */
bool page_manager_is_settings_editing(void);

/**
 * @brief Handle encoder events on clock page (page 4)
 * 
 * @param event Encoder event type
 */
void page_manager_handle_clock_input(int event);

/**
 * @brief Check if clock page is in edit mode
 * 
 * @return true if editing an alarm
 */
bool page_manager_is_clock_editing(void);

#endif // PAGE_MANAGER_H
