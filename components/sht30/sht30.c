#include "sht30.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "SHT30";

// CRC-8 calculation for SHT30 data validation
static uint8_t sht30_crc8(const uint8_t *data, int len) {
    const uint8_t polynomial = 0x31;
    uint8_t crc = 0xFF;
    
    for (int j = len; j; --j) {
        crc ^= *data++;
        for (int i = 8; i; --i) {
            crc = (crc & 0x80) ? (crc << 1) ^ polynomial : (crc << 1);
        }
    }
    return crc;
}

// I2C scanner function to detect devices at specific address
static esp_err_t i2c_scan_device(i2c_port_t port, uint8_t addr) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(port, cmd, pdMS_TO_TICKS(50));
    i2c_cmd_link_delete(cmd);
    return ret;
}

esp_err_t sht30_init(sht30_handle_t *handle, i2c_port_t i2c_port, 
                     uint8_t sda_pin, uint8_t scl_pin, uint32_t clk_speed) {
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // Store configuration
    handle->i2c_port = i2c_port;
    handle->sda_pin = sda_pin;
    handle->scl_pin = scl_pin;
    handle->clk_speed = clk_speed;
    handle->i2c_addr = SHT30_ADDR_1; // Default address
    
    ESP_LOGI(TAG, "Initializing I2C on SDA=%d, SCL=%d, Port=%d", sda_pin, scl_pin, i2c_port);
    
    // Configure I2C
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda_pin,
        .scl_io_num = scl_pin,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = clk_speed,
        .clk_flags = 0
    };
    
    esp_err_t ret = i2c_param_config(i2c_port, &conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "i2c_param_config failed: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = i2c_driver_install(i2c_port, conf.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "i2c_driver_install failed: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "I2C initialized successfully");
    
    // Wait for I2C to stabilize
    vTaskDelay(pdMS_TO_TICKS(100));
    
    return ESP_OK;
}

esp_err_t sht30_detect(sht30_handle_t *handle) {
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Scanning I2C bus for SHT30 sensor...");
    
    // Try both possible SHT30 addresses
    if (i2c_scan_device(handle->i2c_port, SHT30_ADDR_1) == ESP_OK) {
        handle->i2c_addr = SHT30_ADDR_1;
        ESP_LOGI(TAG, "SHT30 found at address 0x%02X", handle->i2c_addr);
        return ESP_OK;
    } else if (i2c_scan_device(handle->i2c_port, SHT30_ADDR_2) == ESP_OK) {
        handle->i2c_addr = SHT30_ADDR_2;
        ESP_LOGI(TAG, "SHT30 found at address 0x%02X", handle->i2c_addr);
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "SHT30 not found at addresses 0x%02X or 0x%02X", SHT30_ADDR_1, SHT30_ADDR_2);
        return ESP_ERR_NOT_FOUND;
    }
}

esp_err_t sht30_scan_bus(sht30_handle_t *handle) {
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Scanning entire I2C bus...");
    bool found_any = false;
    
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        if (i2c_scan_device(handle->i2c_port, addr) == ESP_OK) {
            ESP_LOGI(TAG, "Device found at address 0x%02X", addr);
            found_any = true;
        }
    }
    
    if (!found_any) {
        ESP_LOGE(TAG, "No I2C devices found. Check wiring and power supply.");
        return ESP_ERR_NOT_FOUND;
    }
    
    return ESP_OK;
}

esp_err_t sht30_read(sht30_handle_t *handle, float *temp_c, float *humidity) {
    if (handle == NULL || temp_c == NULL || humidity == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // Single shot, high repeatability, clock stretching disabled: 0x24 0x00
    uint8_t cmd[2] = {0x24, 0x00};
    i2c_cmd_handle_t h = i2c_cmd_link_create();
    i2c_master_start(h);
    i2c_master_write_byte(h, (handle->i2c_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(h, cmd, 2, true);
    i2c_master_stop(h);
    esp_err_t err = i2c_master_cmd_begin(handle->i2c_port, h, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(h);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Write command failed: %s", esp_err_to_name(err));
        return err;
    }
    
    // Wait for measurement to complete
    vTaskDelay(pdMS_TO_TICKS(20));
    
    // Read data
    uint8_t data[6] = {0};
    h = i2c_cmd_link_create();
    i2c_master_start(h);
    i2c_master_write_byte(h, (handle->i2c_addr << 1) | I2C_MASTER_READ, true);
    i2c_master_read(h, data, 6, I2C_MASTER_LAST_NACK);
    i2c_master_stop(h);
    err = i2c_master_cmd_begin(handle->i2c_port, h, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(h);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Read data failed: %s", esp_err_to_name(err));
        return err;
    }
    
    // Validate CRC for temperature data
    if (sht30_crc8(&data[0], 2) != data[2]) {
        ESP_LOGE(TAG, "Temperature CRC mismatch");
        return ESP_ERR_INVALID_CRC;
    }
    
    // Validate CRC for humidity data
    if (sht30_crc8(&data[3], 2) != data[5]) {
        ESP_LOGE(TAG, "Humidity CRC mismatch");
        return ESP_ERR_INVALID_CRC;
    }
    
    // Calculate temperature and humidity
    uint16_t t_raw = (data[0] << 8) | data[1];
    uint16_t h_raw = (data[3] << 8) | data[4];
    *temp_c = -45.0f + 175.0f * ((float)t_raw / 65535.0f);
    *humidity = 100.0f * ((float)h_raw / 65535.0f);
    
    ESP_LOGD(TAG, "Raw data: T=0x%04X, H=0x%04X", t_raw, h_raw);
    
    return ESP_OK;
}

esp_err_t sht30_deinit(sht30_handle_t *handle) {
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    esp_err_t ret = i2c_driver_delete(handle->i2c_port);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "i2c_driver_delete failed: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "SHT30 deinitialized");
    return ESP_OK;
}
