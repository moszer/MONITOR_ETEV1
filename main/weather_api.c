#include "weather_api.h"
#include "wifi_manager.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "cJSON.h"
#include <string.h>
#include <time.h>

#define TAG "WEATHER_API"

// OpenWeatherMap API configuration
// Get your free API key from: https://openweathermap.org/api
#define WEATHER_API_KEY     "9317e78ecfc4e586e3b6ef676f9fc09e"  // Replace with your API key
#define WEATHER_CITY        "Bangkok"            // Change to your city
#define WEATHER_UNITS       "metric"             // metric = Celsius, imperial = Fahrenheit

// API endpoint
#define WEATHER_API_URL     "http://api.openweathermap.org/data/2.5/weather?q=" WEATHER_CITY "&appid=" WEATHER_API_KEY "&units=" WEATHER_UNITS

// HTTP response buffer
#define HTTP_BUFFER_SIZE    2048
static char http_response_buffer[HTTP_BUFFER_SIZE];
static int http_response_len = 0;

// Weather data storage
static weather_data_t current_weather = {0};

/**
 * @brief HTTP event handler
 */
static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (http_response_len + evt->data_len < HTTP_BUFFER_SIZE) {
                memcpy(http_response_buffer + http_response_len, evt->data, evt->data_len);
                http_response_len += evt->data_len;
                http_response_buffer[http_response_len] = 0;
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

/**
 * @brief Parse JSON weather data
 */
static esp_err_t parse_weather_json(const char *json_str, weather_data_t *data)
{
    cJSON *root = cJSON_Parse(json_str);
    if (root == NULL) {
        ESP_LOGE(TAG, "Failed to parse JSON");
        return ESP_FAIL;
    }

    // Parse main weather data
    cJSON *main = cJSON_GetObjectItem(root, "main");
    if (main != NULL) {
        cJSON *temp = cJSON_GetObjectItem(main, "temp");
        cJSON *feels = cJSON_GetObjectItem(main, "feels_like");
        cJSON *humidity = cJSON_GetObjectItem(main, "humidity");
        cJSON *pressure = cJSON_GetObjectItem(main, "pressure");
        
        if (temp) data->temperature = temp->valuedouble;
        if (feels) data->feels_like = feels->valuedouble;
        if (humidity) data->humidity = humidity->valuedouble;
        if (pressure) data->pressure = pressure->valuedouble;
    }

    // Parse wind data
    cJSON *wind = cJSON_GetObjectItem(root, "wind");
    if (wind != NULL) {
        cJSON *speed = cJSON_GetObjectItem(wind, "speed");
        cJSON *deg = cJSON_GetObjectItem(wind, "deg");
        
        if (speed) data->wind_speed = speed->valuedouble;
        if (deg) data->wind_deg = deg->valueint;
    }

    // Parse weather description
    cJSON *weather = cJSON_GetObjectItem(root, "weather");
    if (weather != NULL && cJSON_IsArray(weather)) {
        cJSON *first = cJSON_GetArrayItem(weather, 0);
        if (first != NULL) {
            cJSON *desc = cJSON_GetObjectItem(first, "description");
            cJSON *icon = cJSON_GetObjectItem(first, "icon");
            
            if (desc && cJSON_IsString(desc)) {
                strncpy(data->description, desc->valuestring, sizeof(data->description) - 1);
            }
            if (icon && cJSON_IsString(icon)) {
                strncpy(data->icon, icon->valuestring, sizeof(data->icon) - 1);
            }
        }
    }

    // Parse city name
    cJSON *name = cJSON_GetObjectItem(root, "name");
    if (name && cJSON_IsString(name)) {
        strncpy(data->city, name->valuestring, sizeof(data->city) - 1);
    }

    data->data_valid = true;
    data->last_update = (uint32_t)time(NULL);

    cJSON_Delete(root);
    ESP_LOGI(TAG, "Weather data parsed: %s, %.1f°C, %s", 
             data->city, data->temperature, data->description);
    
    return ESP_OK;
}

/**
 * @brief Initialize weather API
 */
esp_err_t weather_api_init(void)
{
    memset(&current_weather, 0, sizeof(weather_data_t));
    strcpy(current_weather.city, WEATHER_CITY);
    strcpy(current_weather.description, "No data yet");
    
    ESP_LOGI(TAG, "Weather API initialized for city: %s", WEATHER_CITY);
    ESP_LOGI(TAG, "API endpoint: %s", WEATHER_API_URL);
    
    return ESP_OK;
}

/**
 * @brief Fetch weather data from API
 */
esp_err_t weather_api_fetch(weather_data_t *data)
{
    // Check WiFi connection
    if (!wifi_manager_is_connected()) {
        ESP_LOGW(TAG, "WiFi not connected, cannot fetch weather");
        return ESP_FAIL;
    }

    // Check API key
    if (strcmp(WEATHER_API_KEY, "YOUR_API_KEY_HERE") == 0) {
        ESP_LOGW(TAG, "API key not configured! Get one from openweathermap.org");
        strcpy(current_weather.description, "API key required");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Fetching weather data from API...");

    // Reset response buffer
    http_response_len = 0;
    memset(http_response_buffer, 0, HTTP_BUFFER_SIZE);

    // Configure HTTP client
    esp_http_client_config_t config = {
        .url = WEATHER_API_URL,
        .event_handler = http_event_handler,
        .timeout_ms = 10000,
        .buffer_size = 1024,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return ESP_FAIL;
    }

    // Perform HTTP GET request
    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP GET Status = %d, content_length = %d",
                status_code, http_response_len);

        if (status_code == 200) {
            // Parse JSON response
            if (parse_weather_json(http_response_buffer, &current_weather) == ESP_OK) {
                if (data != NULL) {
                    memcpy(data, &current_weather, sizeof(weather_data_t));
                }
                err = ESP_OK;
            } else {
                ESP_LOGE(TAG, "Failed to parse weather data");
                err = ESP_FAIL;
            }
        } else {
            ESP_LOGE(TAG, "HTTP request failed with status %d", status_code);
            if (status_code == 401) {
                ESP_LOGE(TAG, "Invalid API key!");
                strcpy(current_weather.description, "Invalid API key");
            } else if (status_code == 404) {
                ESP_LOGE(TAG, "City not found!");
                strcpy(current_weather.description, "City not found");
            }
            err = ESP_FAIL;
        }
    } else {
        ESP_LOGE(TAG, "HTTP GET request failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}

/**
 * @brief Get last fetched weather data
 */
const weather_data_t* weather_api_get_data(void)
{
    return &current_weather;
}

/**
 * @brief Check if weather data is available
 */
bool weather_api_has_data(void)
{
    return current_weather.data_valid;
}
