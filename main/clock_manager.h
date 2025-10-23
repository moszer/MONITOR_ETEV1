#ifndef CLOCK_MANAGER_H
#define CLOCK_MANAGER_H

#include <time.h>
#include <stdbool.h>
#include "esp_err.h"

// Alarm structure
typedef struct {
    uint8_t hour;
    uint8_t minute;
    bool enabled;
    bool repeat_daily;
    char label[16];
} alarm_t;

// Maximum number of alarms
#define MAX_ALARMS 5

/**
 * @brief Initialize clock manager and sync with NTP
 * @return ESP_OK on success
 */
esp_err_t clock_manager_init(void);

/**
 * @brief Sync time with NTP server
 * @return ESP_OK on success
 */
esp_err_t clock_manager_sync_ntp(void);

/**
 * @brief Get current time
 * @param timeinfo Pointer to struct tm to store time
 * @return ESP_OK on success
 */
esp_err_t clock_manager_get_time(struct tm *timeinfo);

/**
 * @brief Get formatted time string (HH:MM:SS)
 * @param buffer Buffer to store formatted time (min 9 bytes)
 */
void clock_manager_get_time_string(char *buffer);

/**
 * @brief Get formatted date string (YYYY-MM-DD)
 * @param buffer Buffer to store formatted date (min 11 bytes)
 */
void clock_manager_get_date_string(char *buffer);

/**
 * @brief Check if time is synchronized
 * @return true if time is valid
 */
bool clock_manager_is_time_set(void);

/**
 * @brief Set timezone offset from UTC
 * @param offset_hours Offset in hours (e.g., +7 for Bangkok)
 */
void clock_manager_set_timezone(int offset_hours);

/**
 * @brief Get timezone offset
 * @return Offset in hours
 */
int clock_manager_get_timezone(void);

/**
 * @brief Add/update an alarm
 * @param index Alarm index (0 to MAX_ALARMS-1)
 * @param alarm Pointer to alarm structure
 * @return ESP_OK on success
 */
esp_err_t clock_manager_set_alarm(uint8_t index, const alarm_t *alarm);

/**
 * @brief Get alarm by index
 * @param index Alarm index
 * @param alarm Pointer to store alarm data
 * @return ESP_OK on success
 */
esp_err_t clock_manager_get_alarm(uint8_t index, alarm_t *alarm);

/**
 * @brief Enable/disable an alarm
 * @param index Alarm index
 * @param enabled true to enable, false to disable
 * @return ESP_OK on success
 */
esp_err_t clock_manager_enable_alarm(uint8_t index, bool enabled);

/**
 * @brief Check and trigger alarms
 * @return Index of triggered alarm, or -1 if none
 */
int clock_manager_check_alarms(void);

/**
 * @brief Get number of active alarms
 * @return Number of enabled alarms
 */
uint8_t clock_manager_get_active_alarm_count(void);

/**
 * @brief Clear/delete an alarm
 * @param index Alarm index
 * @return ESP_OK on success
 */
esp_err_t clock_manager_clear_alarm(uint8_t index);

#endif // CLOCK_MANAGER_H
