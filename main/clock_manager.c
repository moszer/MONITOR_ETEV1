#include "clock_manager.h"
#include "esp_sntp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <sys/time.h>

#define TAG "CLOCK"

// NTP servers
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.nist.gov"

// Static variables
static bool time_synchronized = false;
static int timezone_offset = 7; // Default: UTC+7 (Bangkok)
static alarm_t alarms[MAX_ALARMS];
static time_t last_alarm_check = 0;

/**
 * @brief SNTP time sync notification callback
 */
static void time_sync_notification_cb(struct timeval *tv)
{
    ESP_LOGI(TAG, "Time synchronized with NTP server");
    time_synchronized = true;
}

/**
 * @brief Initialize clock manager
 */
esp_err_t clock_manager_init(void)
{
    ESP_LOGI(TAG, "Initializing clock manager...");
    
    // Initialize all alarms as disabled
    memset(alarms, 0, sizeof(alarms));
    
    // Configure SNTP
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, NTP_SERVER_1);
    esp_sntp_setservername(1, NTP_SERVER_2);
    esp_sntp_set_time_sync_notification_cb(time_sync_notification_cb);
    
    // Set timezone for Thailand (ICT = Indochina Time, UTC+7)
    // POSIX format: "ICT-7" means Indochina Time, 7 hours ahead of UTC
    setenv("TZ", "ICT-7", 1);
    tzset();
    
    ESP_LOGI(TAG, "Clock manager initialized with timezone ICT-7 (Thailand, UTC+7)");
    return ESP_OK;
}

/**
 * @brief Sync time with NTP
 */
esp_err_t clock_manager_sync_ntp(void)
{
    ESP_LOGI(TAG, "Starting NTP synchronization...");
    esp_sntp_init();
    
    // Wait for time to be set (with timeout)
    int retry = 0;
    const int retry_count = 15;
    while (esp_sntp_get_sync_status() == SNTP_SYNC_STATUS_RESET && ++retry < retry_count) {
        ESP_LOGI(TAG, "Waiting for NTP sync... (%d/%d)", retry, retry_count);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    
    if (retry >= retry_count) {
        ESP_LOGW(TAG, "NTP sync timeout - time may not be accurate");
        return ESP_ERR_TIMEOUT;
    }
    
    time_synchronized = true;
    
    // Get and log current time
    time_t now;
    struct tm timeinfo;
    time(&now);
    localtime_r(&now, &timeinfo);
    char strftime_buf[64];
    strftime(strftime_buf, sizeof(strftime_buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
    ESP_LOGI(TAG, "Current time: %s", strftime_buf);
    
    return ESP_OK;
}

/**
 * @brief Get current time
 */
esp_err_t clock_manager_get_time(struct tm *timeinfo)
{
    if (!timeinfo) {
        return ESP_ERR_INVALID_ARG;
    }
    
    time_t now;
    time(&now);
    localtime_r(&now, timeinfo);
    
    return ESP_OK;
}

/**
 * @brief Get formatted time string
 */
void clock_manager_get_time_string(char *buffer)
{
    struct tm timeinfo;
    clock_manager_get_time(&timeinfo);
    
    if (time_synchronized) {
        strftime(buffer, 9, "%H:%M:%S", &timeinfo);
    } else {
        strcpy(buffer, "--:--:--");
    }
}

/**
 * @brief Get formatted date string
 */
void clock_manager_get_date_string(char *buffer)
{
    struct tm timeinfo;
    clock_manager_get_time(&timeinfo);
    
    if (time_synchronized) {
        strftime(buffer, 11, "%Y-%m-%d", &timeinfo);
    } else {
        strcpy(buffer, "----/--/--");
    }
}

/**
 * @brief Check if time is set
 */
bool clock_manager_is_time_set(void)
{
    return time_synchronized;
}

/**
 * @brief Set timezone offset
 */
void clock_manager_set_timezone(int offset_hours)
{
    timezone_offset = offset_hours;
    
    // Set timezone using POSIX format
    // For positive offsets (east of UTC), use negative value in TZ string
    // For Thailand UTC+7, use "ICT-7"
    char tz_str[32];
    if (timezone_offset >= 0) {
        snprintf(tz_str, sizeof(tz_str), "UTC-%d", timezone_offset);
    } else {
        snprintf(tz_str, sizeof(tz_str), "UTC+%d", -timezone_offset);
    }
    setenv("TZ", tz_str, 1);
    tzset();
    
    ESP_LOGI(TAG, "Timezone set to UTC%+d (TZ=%s)", timezone_offset, tz_str);
}

/**
 * @brief Get timezone offset
 */
int clock_manager_get_timezone(void)
{
    return timezone_offset;
}

/**
 * @brief Set an alarm
 */
esp_err_t clock_manager_set_alarm(uint8_t index, const alarm_t *alarm)
{
    if (index >= MAX_ALARMS || !alarm) {
        return ESP_ERR_INVALID_ARG;
    }
    
    if (alarm->hour > 23 || alarm->minute > 59) {
        return ESP_ERR_INVALID_ARG;
    }
    
    memcpy(&alarms[index], alarm, sizeof(alarm_t));
    ESP_LOGI(TAG, "Alarm %d set: %02d:%02d %s (%s)", 
             index, alarm->hour, alarm->minute, 
             alarm->enabled ? "ON" : "OFF",
             alarm->label);
    
    return ESP_OK;
}

/**
 * @brief Get an alarm
 */
esp_err_t clock_manager_get_alarm(uint8_t index, alarm_t *alarm)
{
    if (index >= MAX_ALARMS || !alarm) {
        return ESP_ERR_INVALID_ARG;
    }
    
    memcpy(alarm, &alarms[index], sizeof(alarm_t));
    return ESP_OK;
}

/**
 * @brief Enable/disable alarm
 */
esp_err_t clock_manager_enable_alarm(uint8_t index, bool enabled)
{
    if (index >= MAX_ALARMS) {
        return ESP_ERR_INVALID_ARG;
    }
    
    alarms[index].enabled = enabled;
    ESP_LOGI(TAG, "Alarm %d %s", index, enabled ? "enabled" : "disabled");
    
    return ESP_OK;
}

/**
 * @brief Check alarms and trigger if needed
 */
int clock_manager_check_alarms(void)
{
    if (!time_synchronized) {
        return -1;
    }
    
    struct tm timeinfo;
    clock_manager_get_time(&timeinfo);
    
    time_t now;
    time(&now);
    
    // Only check once per minute
    if (now - last_alarm_check < 60) {
        return -1;
    }
    
    last_alarm_check = now;
    
    // Check each alarm
    for (int i = 0; i < MAX_ALARMS; i++) {
        if (alarms[i].enabled) {
            if (timeinfo.tm_hour == alarms[i].hour && 
                timeinfo.tm_min == alarms[i].minute) {
                ESP_LOGI(TAG, "Alarm %d triggered: %s", i, alarms[i].label);
                
                // Disable one-time alarms
                if (!alarms[i].repeat_daily) {
                    alarms[i].enabled = false;
                }
                
                return i;
            }
        }
    }
    
    return -1;
}

/**
 * @brief Get active alarm count
 */
uint8_t clock_manager_get_active_alarm_count(void)
{
    uint8_t count = 0;
    for (int i = 0; i < MAX_ALARMS; i++) {
        if (alarms[i].enabled) {
            count++;
        }
    }
    return count;
}

/**
 * @brief Clear an alarm
 */
esp_err_t clock_manager_clear_alarm(uint8_t index)
{
    if (index >= MAX_ALARMS) {
        return ESP_ERR_INVALID_ARG;
    }
    
    memset(&alarms[index], 0, sizeof(alarm_t));
    ESP_LOGI(TAG, "Alarm %d cleared", index);
    
    return ESP_OK;
}
