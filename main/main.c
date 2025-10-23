#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_vfs.h"
#include "esp_spiffs.h"
#include "st7789.h"
#include "fontx.h"
#include "sht30.h"
#include "rotary_encoder.h"
#include "config.h"
#include "display_utils.h"
#include "menu_system.h"
#include "page_manager.h"
#include "wifi_manager.h"
#include "weather_api.h"
#include "buzzer.h"
#include "clock_manager.h"
#include "rgb_led.h"

#define TAG "MAIN"

// Weather API update interval (60 seconds)
#define WEATHER_API_UPDATE_INTERVAL_MS  60000

// Global variables
static rotary_encoder_handle_t encoder;
static QueueHandle_t encoder_queue;

/**
 * @brief Initialize the rotary encoder
 */
static esp_err_t init_rotary_encoder(void) {
    // Larger queue for fast input buffering (prevent event loss)
    encoder_queue = xQueueCreate(50, sizeof(rotary_encoder_event_t));
    if (!encoder_queue) {
        ESP_LOGE(TAG, "Failed to create encoder queue");
        return ESP_FAIL;
    }
    
    rotary_encoder_config_t encoder_config = {
        .clk_pin = ENCODER_CLK_PIN,
        .dt_pin = ENCODER_DT_PIN,
        .sw_pin = ENCODER_SW_PIN,
        .enable_half_steps = false,
        .long_press_ms = 1000,  // Reduced to 1 second for faster long press detection
        .event_queue = encoder_queue
    };
    
    esp_err_t ret = rotary_encoder_init(&encoder, &encoder_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize rotary encoder: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "Rotary encoder initialized successfully");
    return ESP_OK;
}

/**
 * @brief Initialize the SHT30 sensor
 */
static esp_err_t init_sht30_sensor(sht30_handle_t *sht30, TFT_t *dev) {
    esp_err_t ret = sht30_init(sht30, I2C_PORT, I2C_SDA, I2C_SCL, I2C_FREQ);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SHT30 initialization failed: %s", esp_err_to_name(ret));
        lcdFillScreen(dev, RED);
        return ret;
    }
    
    // Detect SHT30 sensor
    ESP_LOGI(TAG, "Detecting SHT30 sensor...");
    if (sht30_detect(sht30) != ESP_OK) {
        ESP_LOGW(TAG, "SHT30 not detected, scanning I2C bus...");
        sht30_scan_bus(sht30);
        
        // Show error on display
        lcdFillScreen(dev, BLACK);
        lcdDrawFillRect(dev, 50, 100, 190, 140, RED);
        ESP_LOGE(TAG, "SHT30 sensor not found!");
        
        // Continue without sensor for display demo
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
    
    return ESP_OK;
}

/**
 * @brief Initialize SPIFFS for font files
 */
static esp_err_t init_spiffs(void) {
    ESP_LOGI(TAG, "Initializing SPIFFS...");
    
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = "storage",
        .max_files = 5,
        .format_if_mount_failed = true
    };
    
    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount or format filesystem");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "Failed to find SPIFFS partition");
        } else {
            ESP_LOGE(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
        }
        return ret;
    }
    
    size_t total = 0, used = 0;
    ret = esp_spiffs_info("storage", &total, &used);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get SPIFFS partition information (%s)", esp_err_to_name(ret));
    } else {
        ESP_LOGI(TAG, "SPIFFS: %d KB total, %d KB used", total / 1024, used / 1024);
    }
    
    return ESP_OK;
}

/**
 * @brief Initialize the TFT display
 */
static void init_tft_display(TFT_t *dev) {
    ESP_LOGI(TAG, "Display pins from menuconfig:");
    ESP_LOGI(TAG, "  MOSI: GPIO%d", CONFIG_MOSI_GPIO);
    ESP_LOGI(TAG, "  SCLK: GPIO%d", CONFIG_SCLK_GPIO);
    ESP_LOGI(TAG, "  CS:   GPIO%d", CONFIG_CS_GPIO);
    ESP_LOGI(TAG, "  DC:   GPIO%d", CONFIG_DC_GPIO);
    ESP_LOGI(TAG, "  RST:  GPIO%d", CONFIG_RESET_GPIO);
    ESP_LOGI(TAG, "  BL:   GPIO%d", CONFIG_BL_GPIO);
    
    // Initialize SPI and display using menuconfig settings
    spi_master_init(dev, 
                    CONFIG_MOSI_GPIO, 
                    CONFIG_SCLK_GPIO, 
                    CONFIG_CS_GPIO, 
                    CONFIG_DC_GPIO, 
                    CONFIG_RESET_GPIO, 
                    CONFIG_BL_GPIO);
    
    // Initialize LCD with screen dimensions from menuconfig
    lcdInit(dev, CONFIG_WIDTH, CONFIG_HEIGHT, CONFIG_OFFSETX, CONFIG_OFFSETY);
    
    ESP_LOGI(TAG, "Display initialized");
    
    // Turn on backlight if GPIO is configured
    if (CONFIG_BL_GPIO >= 0) {
        lcdBacklightOn(dev);
    }
}

/**
 * @brief Handle encoder events and update menu or swipe pages
 * @return true if display needs update, false otherwise
 */
static bool handle_encoder_events(TFT_t *dev, bool *show_menu, bool *menu_changed) {
    rotary_encoder_event_t event;
    bool display_changed = false;
    
    while (rotary_encoder_get_event(&encoder, &event) == ESP_OK) {
        display_changed = true;  // Any encoder event means display needs update
        
        if (*show_menu) {
            // Menu is shown - handle menu navigation
            // Buzzer feedback is handled inside menu_handle_encoder_event
            menu_handle_encoder_event(dev, event, show_menu, menu_changed);
            
            // RGB LED feedback for menu navigation
            if (event == ROTARY_ENCODER_EVENT_CLOCKWISE || event == ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE) {
                rgb_led_menu_navigation();
            } else if (event == ROTARY_ENCODER_EVENT_BUTTON_RELEASED) {
                rgb_led_encoder_press();
            }
        } else if (page_manager_get_current() == PAGE_CLOCK) {
            // Page 4 clock - handle alarm setting
            switch (event) {
                case ROTARY_ENCODER_EVENT_CLOCKWISE:
                case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                    // Route to clock page handler
                    page_manager_handle_clock_input(event);
                    buzzer_beep_short();  // Feedback for rotary input
                    rgb_led_encoder_rotation(event == ROTARY_ENCODER_EVENT_CLOCKWISE);
                    break;
                
                case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                    page_manager_handle_clock_input(event);
                    buzzer_beep_medium();  // Feedback for button press
                    rgb_led_encoder_press();
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                    // Long press goes back to Page 1 (if not editing)
                    if (!page_manager_is_clock_editing()) {
                        page_manager_set_page(PAGE_WEATHER);
                        buzzer_beep_long();  // Feedback for long press / back action
                        rgb_led_page_change(1);  // Set RGB to RED (Page 1)
                        ESP_LOGI(TAG, "Long press - Return to weather page");
                    }
                    break;
                    
                default:
                    break;
            }
        } else if (page_manager_get_current() == PAGE_SETTINGS) {
            // Page 5 settings - handle interactive settings
            switch (event) {
                case ROTARY_ENCODER_EVENT_CLOCKWISE:
                case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                    // Route to page 5 settings handler
                    page_manager_handle_settings_input(event);
                    buzzer_beep_short();  // Feedback for rotary input
                    rgb_led_encoder_rotation(event == ROTARY_ENCODER_EVENT_CLOCKWISE);
                    break;
                
                case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                    page_manager_handle_settings_input(event);
                    buzzer_beep_medium();  // Feedback for button press
                    rgb_led_encoder_press();
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                    // Long press goes back to Page 1 (if not editing)
                    if (!page_manager_is_settings_editing()) {
                        page_manager_set_page(PAGE_WEATHER);
                        buzzer_beep_long();  // Feedback for long press / back action
                        rgb_led_page_change(1);  // Set RGB to RED (Page 1)
                        ESP_LOGI(TAG, "Long press - Return to weather page");
                    }
                    break;
                    
                default:
                    break;
            }
        } else {
            // Other pages - handle page swiping
            switch (event) {
                case ROTARY_ENCODER_EVENT_CLOCKWISE:
                    page_manager_next();
                    buzzer_beep_double();  // Feedback for page change
                    rgb_led_page_change(page_manager_get_current() + 1);
                    ESP_LOGI(TAG, "Swipe right to next page");
                    break;
                    
                case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                    page_manager_previous();
                    buzzer_beep_double();  // Feedback for page change
                    rgb_led_page_change(page_manager_get_current() + 1);
                    ESP_LOGI(TAG, "Swipe left to previous page");
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                    // Short press - disabled (no menu)
                    buzzer_beep_short();  // Just feedback beep
                    rgb_led_encoder_press();
                    ESP_LOGI(TAG, "Button pressed - Menu disabled");
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                    // Long press returns to Page 1 from any page
                    if (page_manager_get_current() != PAGE_WEATHER) {
                        page_manager_set_page(PAGE_WEATHER);
                        buzzer_beep_long();  // Feedback for long press / back action
                        rgb_led_page_change(1);  // Set RGB to RED (Page 1)
                        ESP_LOGI(TAG, "Long press - Return to weather page");
                    }
                    break;
                    
                default:
                    break;
            }
        }
    }
    
    return display_changed;
}

/**
 * @brief Read sensor data with calibration applied
 */
static esp_err_t read_sensor_data(sht30_handle_t *sht30, float *temperature, float *humidity, 
                                   uint32_t *read_count, uint32_t *error_count) {
    menu_state_t *menu_state = menu_get_state();
    
    // Try to read from SHT30
    esp_err_t result = sht30_read(sht30, temperature, humidity);
    (*read_count)++;
    
    if (result == ESP_OK) {
        ESP_LOGI(TAG, "T=%.1f°C, RH=%.1f%% (reads: %lu, errors: %lu)", 
                 *temperature, *humidity, *read_count, *error_count);
    } else {
        (*error_count)++;
        ESP_LOGE(TAG, "SHT30 read failed: %s", esp_err_to_name(result));
        
        // Use demo values when sensor fails
        *temperature = 23.5 + (rand() % 100) / 10.0;
        *humidity = 45.0 + (rand() % 200) / 10.0;
    }
    
    // Apply calibration offsets from menu settings
    *temperature += menu_state->temp_offset;
    *humidity += menu_state->humidity_offset;
    
    return result;
}

/**
 * @brief Update trend indicator animation
 */
static void update_trend_indicator(TFT_t *dev) {
    static int trend_counter = 0;
    static int trend_pos = 0;
    
    trend_counter++;
    if (trend_counter % 5 == 0) { // Update every 5th cycle (10 seconds)
        lcdDrawFillRect(dev, 200 + trend_pos, 95, 202 + trend_pos, 97, CARD_BG); // Clear old
        trend_pos = (trend_pos + 2) % 18;
        lcdDrawFillRect(dev, 200 + trend_pos, 95, 202 + trend_pos, 97, YELLOW); // Moving indicator
    }
}

/**
 * @brief Main application entry point
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32-C6 Weather Station with ST7789 + SHT30 + Rotary Encoder");
    ESP_LOGI(TAG, "SHT30 I2C pins: SDA=%d, SCL=%d", I2C_SDA, I2C_SCL);
    ESP_LOGI(TAG, "Rotary Encoder pins: CLK=%d, DT=%d, SW=%d", ENCODER_CLK_PIN, ENCODER_DT_PIN, ENCODER_SW_PIN);
    
    // Initialize TFT structure
    TFT_t dev;
    int boot_step = 0;
    
    // Initialize SPIFFS for fonts
    init_spiffs();
    
    // Initialize display
    init_tft_display(&dev);
    
    // ═══════════════════════════════════════════════════════
    // LOGO SPLASH SCREEN
    // ═══════════════════════════════════════════════════════
    show_logo_splash(&dev, 2000);  // Show logo for 2 seconds
    
    // ═══════════════════════════════════════════════════════
    // CYBERPUNK BOOT SEQUENCE
    // ═══════════════════════════════════════════════════════
    init_boot_screen(&dev);
    vTaskDelay(pdMS_TO_TICKS(300));
    
    draw_boot_log(&dev, "SYS_INIT: Starting...", boot_step++, false);
    vTaskDelay(pdMS_TO_TICKS(150));
    
    draw_boot_log(&dev, "SPIFFS: Mounted OK", boot_step++, false);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    draw_boot_log(&dev, "DISPLAY: ST7789 240x240", boot_step++, false);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize buzzer
    ESP_LOGI(TAG, "Initializing buzzer on GPIO%d...", BUZZER_GPIO);
    draw_boot_log(&dev, "BUZZER: Initializing...", boot_step++, false);
    if (buzzer_init() == ESP_OK) {
        draw_boot_log(&dev, "BUZZER: PWM Ready", boot_step++, false);
        buzzer_beep_startup();  // Play startup sound
    } else {
        draw_boot_log(&dev, "BUZZER: Init Failed", boot_step++, true);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize RGB LED
    ESP_LOGI(TAG, "Initializing RGB LED on GPIO%d...", RGB_LED_GPIO);
    draw_boot_log(&dev, "RGB_LED: Initializing...", boot_step++, false);
    if (rgb_led_init() == ESP_OK) {
        draw_boot_log(&dev, "RGB_LED: WS2812B Ready", boot_step++, false);
        // Rainbow effect on startup
        rgb_led_rainbow(500);
    } else {
        draw_boot_log(&dev, "RGB_LED: Init Failed", boot_step++, true);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize WiFi (non-blocking, connects in background)
    ESP_LOGI(TAG, "Initializing WiFi...");
    draw_boot_log(&dev, "WIFI: Connecting...", boot_step++, false);
    wifi_manager_init();
    vTaskDelay(pdMS_TO_TICKS(150));
    
    // Initialize weather API
    draw_boot_log(&dev, "API: Weather Ready", boot_step++, false);
    weather_api_init();
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize rotary encoder
    draw_boot_log(&dev, "ENCODER: Configuring...", boot_step++, false);
    if (init_rotary_encoder() != ESP_OK) {
        draw_boot_log(&dev, "ENCODER: Init Failed", boot_step++, true);
        vTaskDelay(pdMS_TO_TICKS(1000));
        return;
    }
    draw_boot_log(&dev, "ENCODER: Ready", boot_step++, false);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize SHT30 sensor
    draw_boot_log(&dev, "SENSOR: SHT30 I2C", boot_step++, false);
    sht30_handle_t sht30;
    init_sht30_sensor(&sht30, &dev);
    vTaskDelay(pdMS_TO_TICKS(150));
    
    // Initialize menu system
    draw_boot_log(&dev, "MENU: System Ready", boot_step++, false);
    menu_system_init();
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize clock manager
    ESP_LOGI(TAG, "Initializing clock manager...");
    draw_boot_log(&dev, "CLOCK: NTP Manager", boot_step++, false);
    if (clock_manager_init() != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize clock manager");
        draw_boot_log(&dev, "CLOCK: Init Failed", boot_step++, true);
    } else {
        draw_boot_log(&dev, "CLOCK: ICT-7 Ready", boot_step++, false);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Initialize page manager
    draw_boot_log(&dev, "PAGE_MGR: Loading...", boot_step++, false);
    page_manager_init();
    vTaskDelay(pdMS_TO_TICKS(100));
    
    draw_boot_log(&dev, "UI: Rendering...", boot_step++, false);
    vTaskDelay(pdMS_TO_TICKS(200));
    
    draw_boot_log(&dev, "BOOT: Complete!", boot_step++, false);
    draw_simple_text(&dev, 60, 220, "[ SYSTEM ONLINE ]", rgb565(0, 255, 100), 0xFFFF);
    vTaskDelay(pdMS_TO_TICKS(800));
    
    // ═══════════════════════════════════════════════════════
    // END BOOT SEQUENCE - TRANSITION TO MAIN UI
    // ═══════════════════════════════════════════════════════
    
    // Initialize display with static elements (title bar, background)
    page_manager_init_display(&dev);
    
    // Initialize weather page layout once
    init_weather_display(&dev);
    
    // Set RGB LED to show current page (Page 1 = RED)
    ESP_LOGI(TAG, "Setting RGB LED to current page color...");
    rgb_led_page_change(1);  // Page 1 = RED
    
    ESP_LOGI(TAG, "Starting enhanced weather station with page swipe navigation...");
    ESP_LOGI(TAG, "Rotate encoder to swipe pages, press to open menu");
    
    // Application state
    uint32_t read_count = 0;
    uint32_t error_count = 0;
    bool show_menu = false;
    bool menu_changed = false;
    uint32_t last_weather_fetch = 0;
    bool initial_weather_fetched = false;
    bool ntp_synced = false;
    
    // Main loop - OPTIMIZED FOR ULTRA-FAST ENCODER RESPONSE + ZERO FLICKER
    uint32_t loop_counter = 0;
    uint32_t last_sensor_read = 0;
    uint32_t last_trend_update = 0;
    float temperature = 0.0;
    float humidity = 0.0;
    bool sensor_ok = false;
    
    while (1) {
        loop_counter++;
        uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        
        // Handle encoder events ALWAYS (ultra-responsive)
        handle_encoder_events(&dev, &show_menu, &menu_changed);
        
        // Show menu overlay if requested
        if (show_menu) {
            if (menu_changed) {
                menu_draw_overlay(&dev);
                menu_changed = false;
            }
            vTaskDelay(pdMS_TO_TICKS(MENU_UPDATE_INTERVAL_MS));
            continue;
        }
        
        // Read sensor data every 2 seconds (not every loop)
        if (current_time - last_sensor_read >= SENSOR_UPDATE_INTERVAL_MS) {
            // Read sensor data
            sensor_ok = (read_sensor_data(&sht30, &temperature, &humidity, 
                                          &read_count, &error_count) == ESP_OK);
            
            // Update statistics with new sensor data
            if (sensor_ok) {
                page_manager_update_stats(temperature, humidity);
            }
            
            // Re-detect sensor if too many errors
            if (error_count > 0 && error_count % 10 == 0) {
                ESP_LOGW(TAG, "Multiple failures, re-scanning for sensor...");
                sht30_detect(&sht30);
            }
            
            last_sensor_read = current_time;
        }
        
        // Sync NTP time when WiFi connects (one-time)
        if (wifi_manager_is_connected() && !ntp_synced) {
            ESP_LOGI(TAG, "WiFi connected, syncing time with NTP...");
            if (clock_manager_sync_ntp() == ESP_OK) {
                ntp_synced = true;
                buzzer_beep_success(); // Feedback for successful time sync
                rgb_led_success(); // Green pulse for success
            }
        }
        
        // Fetch online weather data periodically (every 60 seconds)
        if (wifi_manager_is_connected()) {
            // Fetch immediately on first WiFi connection, then every 60 seconds
            if (!initial_weather_fetched || (current_time - last_weather_fetch > WEATHER_API_UPDATE_INTERVAL_MS)) {
                ESP_LOGI(TAG, "Fetching online weather data...");
                if (weather_api_fetch(NULL) == ESP_OK) {
                    initial_weather_fetched = true;
                }
                last_weather_fetch = current_time;
            }
        }
        
        // Check for triggered alarms (only when time is synchronized)
        if (ntp_synced) {
            int triggered_alarm = clock_manager_check_alarms();
            if (triggered_alarm >= 0) {
                ESP_LOGI(TAG, "⏰ ALARM %d TRIGGERED!", triggered_alarm + 1);
                
                // Sound alarm buzzer - multiple beeps for attention
                for (int i = 0; i < 5; i++) {
                    buzzer_beep_error(); // Use error pattern for alarm (attention-grabbing)
                    vTaskDelay(pdMS_TO_TICKS(300));
                }
                
                // Visual alarm notification - flash screen border
                for (int i = 0; i < 3; i++) {
                    lcdDrawRect(&dev, 0, 0, CONFIG_WIDTH-1, CONFIG_HEIGHT-1, RED);
                    lcdDrawRect(&dev, 1, 1, CONFIG_WIDTH-2, CONFIG_HEIGHT-2, RED);
                    vTaskDelay(pdMS_TO_TICKS(200));
                    lcdDrawRect(&dev, 0, 0, CONFIG_WIDTH-1, CONFIG_HEIGHT-1, BLACK);
                    lcdDrawRect(&dev, 1, 1, CONFIG_WIDTH-2, CONFIG_HEIGHT-2, BLACK);
                    vTaskDelay(pdMS_TO_TICKS(200));
                }
                
                // Show alarm message briefly
                lcdDrawFillRect(&dev, 50, 100, 190, 140, RED);
                lcdDrawRect(&dev, 50, 100, 190, 140, WHITE);
                char alarm_msg[32];
                snprintf(alarm_msg, sizeof(alarm_msg), "ALARM %d!", triggered_alarm + 1);
                draw_simple_text(&dev, 70, 115, alarm_msg, WHITE, 0xFFFF);
                vTaskDelay(pdMS_TO_TICKS(2000));
                
                // Clear alarm message
                lcdDrawFillRect(&dev, 50, 100, 190, 140, BLACK);
                
                ESP_LOGI(TAG, "Alarm notification complete");
            }
        }
        
        // Update trend indicator (only on weather page, every 250ms = 5 loops at 50ms)
        bool trend_updated = false;
        if (page_manager_get_current() == PAGE_WEATHER && 
            (current_time - last_trend_update >= 250)) {
            update_trend_indicator(&dev);
            last_trend_update = current_time;
            trend_updated = true;
        }
        
        // Draw current page ALWAYS (continuous refresh)
        if (!trend_updated) {
            page_manager_draw_page(&dev, temperature, humidity, sensor_ok, read_count, error_count);
        }
        
        // ULTRA-FAST encoder polling - 50ms loop for instant response
        vTaskDelay(pdMS_TO_TICKS(ENCODER_POLL_INTERVAL_MS));
    }
}
