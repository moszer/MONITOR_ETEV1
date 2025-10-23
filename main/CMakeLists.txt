idf_component_register(SRCS "main.c" "display_utils.c" "menu_system.c" "page_manager.c" "ui_elements.c" "wifi_manager.c" "weather_api.c" "buzzer.c" "clock_manager.c" "rgb_led.c" "led_strip_encoder.c"
                    INCLUDE_DIRS "."
                    REQUIRES st7789 sht30 rotary_encoder nvs_flash esp_wifi esp_http_client json vfs spiffs lwip driver)
