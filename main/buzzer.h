#ifndef BUZZER_H
#define BUZZER_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

// Buzzer GPIO pin
#define BUZZER_GPIO   15

/**
 * @brief Initialize the buzzer
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t buzzer_init(void);

/**
 * @brief Enable or disable buzzer sounds
 * @param enabled true to enable, false to disable
 */
void buzzer_set_enabled(bool enabled);

/**
 * @brief Check if buzzer is enabled
 * @return true if enabled, false otherwise
 */
bool buzzer_is_enabled(void);

/**
 * @brief Play a short beep (button press feedback)
 */
void buzzer_beep_short(void);

/**
 * @brief Play a medium beep (menu navigation)
 */
void buzzer_beep_medium(void);

/**
 * @brief Play a long beep (long press, back action)
 */
void buzzer_beep_long(void);

/**
 * @brief Play a double beep (page change, selection)
 */
void buzzer_beep_double(void);

/**
 * @brief Play a success beep pattern (WiFi connected, action complete)
 */
void buzzer_beep_success(void);

/**
 * @brief Play an error beep pattern (sensor error, network error)
 */
void buzzer_beep_error(void);

/**
 * @brief Play a startup beep pattern
 */
void buzzer_beep_startup(void);

#endif // BUZZER_H
