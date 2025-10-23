#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdbool.h>

// I2C Configuration for SHT30
#define I2C_PORT       I2C_NUM_0
#define I2C_SDA        19
#define I2C_SCL        20
#define I2C_FREQ       100000  // 100kHz

// Rotary Encoder Configuration
#define ENCODER_CLK_PIN    6   // A (CLK)
#define ENCODER_DT_PIN     9   // B (DT)
#define ENCODER_SW_PIN     14  // SW (push button)

// Buzzer Configuration
#define BUZZER_GPIO        15  // Buzzer output pin

// RGB LED Configuration (WS2812B)
#define RGB_LED_GPIO       8   // RGB LED data pin

// ═══════════════════════════════════════════════════════════════════
// 🎨 BEAUTIFUL MODERN THEME - Premium Color Palette
// ═══════════════════════════════════════════════════════════════════

// 🌌 Background Colors - Deep & Sophisticated
#define BG_DEEP         rgb565(8, 12, 20)       // Deepest background
#define BG_DARK         rgb565(15, 20, 32)      // Main background
#define BG_MEDIUM       rgb565(25, 35, 50)      // Card background
#define BG_ELEVATED     rgb565(40, 50, 70)      // Raised elements
#define BG_HIGHLIGHT    rgb565(55, 70, 95)      // Highlighted areas

// 💎 Accent Colors - Vibrant Blue Gradient
#define ACCENT_PRIMARY  rgb565(0, 150, 255)     // Main bright blue
#define ACCENT_GLOW     rgb565(100, 200, 255)   // Light cyan glow
#define ACCENT_DEEP     rgb565(0, 100, 200)     // Deep blue
#define ACCENT_ELECTRIC rgb565(0, 255, 220)     // Electric cyan

// 📝 Text Colors - Clear Hierarchy
#define TEXT_BRIGHT     rgb565(255, 255, 255)   // Brightest text
#define TEXT_PRIMARY    rgb565(240, 245, 255)   // Main text
#define TEXT_SECONDARY  rgb565(180, 195, 220)   // Secondary text
#define TEXT_DIM        rgb565(120, 140, 170)   // Dimmed text
#define TEXT_SUBTLE     rgb565(80, 100, 130)    // Subtle hints

// 🌡️ Value Colors - Temperature-Based
#define VALUE_HOT       rgb565(255, 80, 60)     // Hot red
#define VALUE_WARM      rgb565(255, 160, 50)    // Warm orange
#define VALUE_NORMAL    rgb565(100, 255, 150)   // Normal green
#define VALUE_COOL      rgb565(80, 180, 255)    // Cool blue
#define VALUE_COLD      rgb565(120, 150, 255)   // Cold blue

// ✨ Glow & Highlight Colors
#define GLOW_YELLOW     rgb565(255, 255, 100)   // Yellow glow
#define GLOW_ORANGE     rgb565(255, 180, 50)    // Orange glow  
#define GLOW_CYAN       rgb565(100, 255, 255)   // Cyan glow
#define GLOW_GREEN      rgb565(100, 255, 150)   // Green glow
#define GLOW_BLUE       rgb565(100, 200, 255)   // Blue glow

// 🎯 Status & Alert Colors
#define STATUS_OK       rgb565(50, 255, 150)    // Success green
#define STATUS_WARNING  rgb565(255, 200, 50)    // Warning yellow
#define STATUS_ERROR    rgb565(255, 70, 70)     // Error red
#define STATUS_INFO     rgb565(100, 180, 255)   // Info blue

// 🎨 UI Element Colors
#define CARD_BG         rgb565(30, 40, 60)      // Card background
#define MENU_BG         rgb565(20, 28, 42)      // Menu background
#define SELECTED_BG     rgb565(0, 120, 220)     // Selected state
#define HOVER_BG        rgb565(50, 80, 130)     // Hover state
#define PRESSED_BG      rgb565(0, 80, 160)      // Pressed state
#define BORDER_BRIGHT   rgb565(100, 150, 220)   // Bright border
#define BORDER_NORMAL   rgb565(60, 80, 110)     // Normal border
#define BORDER_DIM      rgb565(40, 50, 70)      // Dim border

// 🌈 Legacy Compatibility
#define ORANGE          rgb565(255, 165, 0)
#define MAGENTA         rgb565(255, 0, 255)
#define DARK_BLUE       BG_DARK
#define LIGHT_BLUE      ACCENT_GLOW
#define ACCENT_BLUE     ACCENT_PRIMARY
#define BORDER_COLOR    BORDER_NORMAL
#define SUCCESS_GREEN   STATUS_OK
#define WARNING_ORANGE  STATUS_WARNING
#define ERROR_RED       STATUS_ERROR

// Display update intervals
#define MENU_UPDATE_INTERVAL_MS     20
#define ENCODER_POLL_INTERVAL_MS    50     // Fast encoder polling for responsive UI
#define SENSOR_UPDATE_INTERVAL_MS   2000   // Sensor reading interval

// Setting limits
#define BRIGHTNESS_MIN    10
#define BRIGHTNESS_MAX    100
#define BRIGHTNESS_STEP   5
#define TIMEOUT_MIN       5
#define TIMEOUT_MAX       60
#define TIMEOUT_STEP      5
#define TEMP_OFFSET_MIN   -5.0
#define TEMP_OFFSET_MAX   5.0
#define TEMP_OFFSET_STEP  0.1
#define HUMIDITY_OFFSET_MIN   -10.0
#define HUMIDITY_OFFSET_MAX   10.0
#define HUMIDITY_OFFSET_STEP  0.5

#endif // CONFIG_H
