#ifndef SHT30_H_
#define SHT30_H_

#include "driver/i2c.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// SHT30 I2C addresses
#define SHT30_ADDR_1   0x44  // ADDR pin connected to GND
#define SHT30_ADDR_2   0x45  // ADDR pin connected to VDD

// SHT30 handle structure
typedef struct {
    i2c_port_t i2c_port;
    uint8_t i2c_addr;
    uint8_t sda_pin;
    uint8_t scl_pin;
    uint32_t clk_speed;
} sht30_handle_t;

/**
 * @brief Initialize SHT30 sensor and I2C bus
 * 
 * @param handle Pointer to SHT30 handle structure
 * @param i2c_port I2C port number (I2C_NUM_0 or I2C_NUM_1)
 * @param sda_pin GPIO pin for SDA
 * @param scl_pin GPIO pin for SCL
 * @param clk_speed I2C clock speed (typically 100000 for 100kHz)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t sht30_init(sht30_handle_t *handle, i2c_port_t i2c_port, 
                     uint8_t sda_pin, uint8_t scl_pin, uint32_t clk_speed);

/**
 * @brief Scan I2C bus to detect SHT30 sensor
 * 
 * @param handle Pointer to SHT30 handle structure
 * @return ESP_OK if sensor found, ESP_ERR_NOT_FOUND otherwise
 */
esp_err_t sht30_detect(sht30_handle_t *handle);

/**
 * @brief Read temperature and humidity from SHT30 sensor
 * 
 * @param handle Pointer to SHT30 handle structure
 * @param temp_c Pointer to store temperature in Celsius
 * @param humidity Pointer to store relative humidity in percentage
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t sht30_read(sht30_handle_t *handle, float *temp_c, float *humidity);

/**
 * @brief Scan entire I2C bus for devices (diagnostic function)
 * 
 * @param handle Pointer to SHT30 handle structure
 * @return ESP_OK if any device found, ESP_ERR_NOT_FOUND otherwise
 */
esp_err_t sht30_scan_bus(sht30_handle_t *handle);

/**
 * @brief Deinitialize SHT30 and free I2C resources
 * 
 * @param handle Pointer to SHT30 handle structure
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t sht30_deinit(sht30_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif /* SHT30_H_ */
