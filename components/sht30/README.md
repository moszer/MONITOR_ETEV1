# SHT30 Temperature and Humidity Sensor Library

ESP-IDF component for the SHT30 temperature and humidity sensor.

## Features

- ✅ Auto-detection of SHT30 I2C address (0x44 or 0x45)
- ✅ CRC validation for reliable readings
- ✅ I2C bus scanning for diagnostics
- ✅ Clean API with handle-based design
- ✅ Comprehensive error handling

## Wiring

| SHT30 Pin | ESP32 Pin | Description |
|-----------|-----------|-------------|
| VDD       | 3.3V      | Power supply |
| GND       | GND       | Ground |
| SDA       | GPIO19*   | I2C Data |
| SCL       | GPIO20*   | I2C Clock |
| ADDR      | GND/VDD   | Address select |

*GPIO pins can be configured in your code

**Note:** External pull-up resistors (4.7kΩ) on SDA and SCL lines are recommended if not built-in.

## API Usage

### Initialize

```c
#include "sht30.h"

sht30_handle_t sht30;

// Initialize I2C and SHT30
esp_err_t ret = sht30_init(&sht30, I2C_NUM_0, 19, 20, 100000);
if (ret != ESP_OK) {
    ESP_LOGE(TAG, "SHT30 init failed");
    return;
}
```

### Detect Sensor

```c
// Auto-detect SHT30 at 0x44 or 0x45
if (sht30_detect(&sht30) != ESP_OK) {
    ESP_LOGE(TAG, "SHT30 not found");
    // Optionally scan entire I2C bus
    sht30_scan_bus(&sht30);
}
```

### Read Temperature and Humidity

```c
float temperature, humidity;

esp_err_t ret = sht30_read(&sht30, &temperature, &humidity);
if (ret == ESP_OK) {
    printf("Temperature: %.2f °C\n", temperature);
    printf("Humidity: %.2f %%\n", humidity);
} else {
    ESP_LOGE(TAG, "Read failed: %s", esp_err_to_name(ret));
}
```

### Scan I2C Bus (Diagnostic)

```c
// Scan for all I2C devices
sht30_scan_bus(&sht30);
```

### Cleanup

```c
sht30_deinit(&sht30);
```

## Example

See `main/main.c` for a complete example integrating SHT30 with ST7789 display.

## Troubleshooting

### Sensor Not Found
- Verify wiring connections
- Check power supply (3.3V)
- Ensure pull-up resistors on SDA/SCL
- Run `sht30_scan_bus()` to see all I2C devices

### CRC Errors
- Check for loose connections
- Reduce I2C clock speed (try 50kHz)
- Add/check pull-up resistors
- Verify power supply stability

### Incorrect Readings
- Wait adequate time between readings (≥2 seconds recommended)
- Ensure sensor is not heating from nearby components
- Calibrate if necessary

## Technical Specifications

- **Temperature Range:** -40°C to 125°C
- **Humidity Range:** 0% to 100% RH
- **Accuracy:** ±0.2°C, ±2% RH (typical)
- **I2C Clock Speed:** Up to 1 MHz (100kHz recommended)
- **Supply Voltage:** 2.4V to 5.5V (3.3V typical)

## License

MIT License
