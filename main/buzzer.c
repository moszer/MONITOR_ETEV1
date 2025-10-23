#include "buzzer.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#define TAG "BUZZER"

// PWM configuration for buzzer
#define LEDC_TIMER              LEDC_TIMER_0
#define LEDC_MODE               LEDC_LOW_SPEED_MODE
#define LEDC_CHANNEL            LEDC_CHANNEL_0
#define LEDC_DUTY_RES           LEDC_TIMER_8_BIT
#define LEDC_DUTY               (128) // 50% duty cycle
#define LEDC_FREQUENCY          (2000) // Default frequency in Hz

// Musical note frequencies (in Hz)
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_B5  988
#define NOTE_C6  1047

static bool buzzer_enabled = true;
static bool use_pwm = true;

/**
 * @brief Initialize the buzzer with PWM support
 */
esp_err_t buzzer_init(void) {
    // Configure LEDC timer
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_MODE,
        .timer_num        = LEDC_TIMER,
        .duty_resolution  = LEDC_DUTY_RES,
        .freq_hz          = LEDC_FREQUENCY,
        .clk_cfg          = LEDC_AUTO_CLK
    };
    esp_err_t ret = ledc_timer_config(&ledc_timer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure LEDC timer: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Configure LEDC channel
    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_MODE,
        .channel        = LEDC_CHANNEL,
        .timer_sel      = LEDC_TIMER,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = BUZZER_GPIO,
        .duty           = 0,
        .hpoint         = 0
    };
    ret = ledc_channel_config(&ledc_channel);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure LEDC channel: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "Buzzer initialized on GPIO%d with PWM support", BUZZER_GPIO);
    return ESP_OK;
}

/**
 * @brief Enable or disable buzzer
 */
void buzzer_set_enabled(bool enabled) {
    buzzer_enabled = enabled;
    ESP_LOGI(TAG, "Buzzer %s", enabled ? "enabled" : "disabled");
}

/**
 * @brief Check if buzzer is enabled
 */
bool buzzer_is_enabled(void) {
    return buzzer_enabled;
}

/**
 * @brief Internal function to generate a tone with specific frequency
 */
static void buzzer_tone_freq(uint32_t frequency_hz, uint32_t duration_ms) {
    if (!buzzer_enabled) return;
    
    if (use_pwm && frequency_hz > 0) {
        // Set frequency
        ledc_set_freq(LEDC_MODE, LEDC_TIMER, frequency_hz);
        // Set duty cycle (50%)
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, LEDC_DUTY);
        ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
        
        vTaskDelay(pdMS_TO_TICKS(duration_ms));
        
        // Turn off
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
        ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
    }
}

/**
 * @brief Internal function to generate a tone (legacy, uses default frequency)
 */
static void buzzer_tone(uint32_t duration_ms) {
    buzzer_tone_freq(2000, duration_ms);
}

/**
 * @brief Short beep for button press (single high note)
 */
void buzzer_beep_short(void) {
    if (!buzzer_enabled) return;
    buzzer_tone_freq(NOTE_C6, 40);
}

/**
 * @brief Medium beep for menu navigation (mid tone)
 */
void buzzer_beep_medium(void) {
    if (!buzzer_enabled) return;
    buzzer_tone_freq(NOTE_G5, 60);
}

/**
 * @brief Long beep for long press (low sustained tone)
 */
void buzzer_beep_long(void) {
    if (!buzzer_enabled) return;
    buzzer_tone_freq(NOTE_E5, 200);
}

/**
 * @brief Double beep for page change (two quick notes)
 */
void buzzer_beep_double(void) {
    if (!buzzer_enabled) return;
    buzzer_tone_freq(NOTE_E5, 50);
    vTaskDelay(pdMS_TO_TICKS(30));
    buzzer_tone_freq(NOTE_G5, 50);
}

/**
 * @brief Success beep pattern (ascending melody: C-E-G)
 */
void buzzer_beep_success(void) {
    if (!buzzer_enabled) return;
    buzzer_tone_freq(NOTE_C5, 80);
    vTaskDelay(pdMS_TO_TICKS(40));
    buzzer_tone_freq(NOTE_E5, 80);
    vTaskDelay(pdMS_TO_TICKS(40));
    buzzer_tone_freq(NOTE_G5, 120);
}

/**
 * @brief Error beep pattern (urgent low-high-low pattern)
 */
void buzzer_beep_error(void) {
    if (!buzzer_enabled) return;
    for (int i = 0; i < 3; i++) {
        buzzer_tone_freq(NOTE_E5, 100);
        vTaskDelay(pdMS_TO_TICKS(80));
        buzzer_tone_freq(NOTE_A5, 100);
        vTaskDelay(pdMS_TO_TICKS(80));
    }
}

/**
 * @brief Startup beep pattern (cheerful rising melody: C-E-G-C)
 */
void buzzer_beep_startup(void) {
    if (!buzzer_enabled) return;
    buzzer_tone_freq(NOTE_C5, 100);
    vTaskDelay(pdMS_TO_TICKS(50));
    buzzer_tone_freq(NOTE_E5, 100);
    vTaskDelay(pdMS_TO_TICKS(50));
    buzzer_tone_freq(NOTE_G5, 100);
    vTaskDelay(pdMS_TO_TICKS(50));
    buzzer_tone_freq(NOTE_C6, 200);
}
