#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>
#include "esp_err.h"

/**
 * @brief WiFi connection status
 */
typedef enum {
    WIFI_STATUS_DISCONNECTED = 0,
    WIFI_STATUS_CONNECTING,
    WIFI_STATUS_CONNECTED,
    WIFI_STATUS_FAILED
} wifi_status_t;

/**
 * @brief Initialize WiFi and connect
 * 
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_init(void);

/**
 * @brief Get current WiFi status
 * 
 * @return Current WiFi status
 */
wifi_status_t wifi_manager_get_status(void);

/**
 * @brief Get WiFi signal strength (RSSI)
 * 
 * @return RSSI value in dBm, or 0 if not connected
 */
int wifi_manager_get_rssi(void);

/**
 * @brief Check if WiFi is connected
 * 
 * @return true if connected, false otherwise
 */
bool wifi_manager_is_connected(void);

/**
 * @brief Get IP address as string
 * 
 * @param ip_str Buffer to store IP address string (minimum 16 bytes)
 * @return ESP_OK if connected and IP retrieved
 */
esp_err_t wifi_manager_get_ip(char *ip_str);

#endif // WIFI_MANAGER_H
