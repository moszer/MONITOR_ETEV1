#ifndef WEATHER_API_H
#define WEATHER_API_H

#include <stdbool.h>
#include "esp_err.h"

/**
 * @brief Weather data from online API
 */
typedef struct {
    float temperature;      // Temperature in Celsius
    float feels_like;       // Feels like temperature
    float humidity;         // Humidity percentage
    float pressure;         // Atmospheric pressure in hPa
    float wind_speed;       // Wind speed in m/s
    int wind_deg;          // Wind direction in degrees
    char description[64];   // Weather description (e.g., "clear sky")
    char icon[8];          // Weather icon code
    char city[64];         // City name
    bool data_valid;       // True if data is valid
    uint32_t last_update;  // Last update timestamp
} weather_data_t;

/**
 * @brief Initialize weather API client
 * 
 * @return ESP_OK on success
 */
esp_err_t weather_api_init(void);

/**
 * @brief Fetch weather data from API
 * 
 * @param data Pointer to weather data structure
 * @return ESP_OK on success
 */
esp_err_t weather_api_fetch(weather_data_t *data);

/**
 * @brief Get last fetched weather data
 * 
 * @return Pointer to weather data (read-only)
 */
const weather_data_t* weather_api_get_data(void);

/**
 * @brief Check if weather data is available
 * 
 * @return true if data is valid
 */
bool weather_api_has_data(void);

#endif // WEATHER_API_H
