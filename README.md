# 🌦️ ESP32-C6 Advanced Weather Station

Complete weather station with ST7789 display, SHT30 sensor, rotary encoder, RGB LED feedback, and buzzer alerts.

## ✨ Features

- 📊 **Real-time Weather Display** - Temperature, humidity with SHT30 sensor
- 🌐 **Online Weather** - OpenWeatherMap API integration
- 📈 **Statistics** - Min/Max/Average tracking with visual graphs
- ⏰ **Clock & Alarms** - NTP time sync with configurable alarms
- ⚙️ **Settings** - Calibration, brightness, timeouts
- 🎮 **Rotary Encoder** - Smooth page navigation
- 🎨 **RGB LED Feedback** - Color-coded visual feedback for all actions
- 🔊 **Buzzer Alerts** - Audio feedback and alarm notifications
- 🎨 **Modern UI** - Cyberpunk-inspired boot screen, gradient cards
- 🚀 **Optimized** - 80MHz SPI, DMA acceleration, zero flicker

---

## 📋 Hardware Components

| Component | Model | Purpose |
|-----------|-------|---------|
| **Microcontroller** | ESP32-C6 Super-Mini | Main controller |
| **Display** | ST7789 240x240 TFT | Visual interface |
| **Sensor** | SHT30 I2C | Temperature & humidity |
| **Input** | Rotary Encoder (KY-040) | Navigation & settings |
| **LED** | WS2812B RGB | Visual feedback |
| **Buzzer** | Passive Buzzer | Audio alerts |

---

## 🔌 Complete Wiring Guide

### 📺 ST7789 Display (240x240 TFT - SPI)

| ST7789 Pin | ESP32-C6 Pin | Description |
|------------|--------------|-------------|
| **GND** | GND | Ground |
| **VCC** | 3.3V | Power (3.3V) |
| **SCL** | **GPIO 2** | SPI Clock (SCLK) |
| **SDA** | **GPIO 4** | SPI Data (MOSI) |
| **RES** | **GPIO 0** | Reset |
| **DC** | **GPIO 1** | Data/Command |
| **CS** | NC | Chip Select (not used) |
| **BLK** | **GPIO 18** | Backlight (PWM) |

**SPI Configuration:** 80MHz, DMA enabled for maximum performance

---

### 🌡️ SHT30 Temperature & Humidity Sensor (I2C)

| SHT30 Pin | ESP32-C6 Pin | Description |
|-----------|--------------|-------------|
| **VCC** | 3.3V | Power (3.3V) |
| **GND** | GND | Ground |
| **SDA** | **GPIO 19** | I2C Data |
| **SCL** | **GPIO 20** | I2C Clock |

**I2C Address:** 0x44 (default)  
**Pull-up Resistors:** 4.7kΩ recommended on SDA and SCL lines

---

### 🎮 Rotary Encoder (KY-040 Module)

| Encoder Pin | ESP32-C6 Pin | Description |
|-------------|--------------|-------------|
| **+** (VCC) | 3.3V | Power (3.3V) |
| **GND** | GND | Ground |
| **CLK** | **GPIO 6** | Rotary Channel A |
| **DT** | **GPIO 9** | Rotary Channel B |
| **SW** | **GPIO 14** | Push Button |

**Features:**
- Ultra-fast 3ms debouncing
- Press: Select/Confirm
- Long press (1s): Return to home page
- Rotate: Navigate pages/adjust values

---

### 💡 WS2812B RGB LED (Addressable LED)

| WS2812 Pin | Connection | Description |
|------------|------------|-------------|
| **VCC** | **5V Power** | ⚠️ Requires 5V (not 3.3V!) |
| **GND** | **GND** | ⚠️ Common ground with ESP32 |
| **DIN** | **GPIO 8** | Data input (via 330Ω resistor) |

**Important Notes:**
- ⚠️ **5V Power Required** - WS2812B needs 5V for reliable operation
- ⚠️ **Common Ground Essential** - ESP32 GND must connect to LED GND
- ✅ **Recommended:** 330Ω resistor between GPIO 8 and DIN
- ✅ **Recommended:** 1000µF capacitor across 5V and GND

**Color Feedback:**
- 🔴 RED = Page 1 (Weather)
- 🟢 GREEN = Page 2 (Online Weather)
- 🔵 BLUE = Page 3 (Statistics) / Clockwise rotation
- 🟡 YELLOW = Page 4 (Clock/Alarms)
- 🟣 MAGENTA = Page 5 (Settings)
- 🔷 CYAN = Counter-clockwise rotation
- ⚪ WHITE = Button press

---

### 🔊 Passive Buzzer (Audio Feedback)

| Buzzer Pin | ESP32-C6 Pin | Description |
|------------|--------------|-------------|
| **+** (VCC) | **GPIO 15** | PWM signal |
| **-** (GND) | GND | Ground |

**Features:**
- Different tones for different actions
- Page change beeps
- Alarm notifications (5 beeps)
- Success/error sounds
- Menu navigation feedback

---

## 📊 Complete Pin Assignment Table

| GPIO Pin | Component | Function | Type |
|----------|-----------|----------|------|
| **GPIO 0** | ST7789 | Reset | Output |
| **GPIO 1** | ST7789 | DC (Data/Command) | Output |
| **GPIO 2** | ST7789 | SCLK (SPI Clock) | SPI |
| **GPIO 4** | ST7789 | MOSI (SPI Data) | SPI |
| **GPIO 6** | Rotary Encoder | CLK (Channel A) | Input |
| **GPIO 8** | WS2812B LED | DIN (Data) | RMT Output |
| **GPIO 9** | Rotary Encoder | DT (Channel B) | Input |
| **GPIO 14** | Rotary Encoder | SW (Button) | Input |
| **GPIO 15** | Passive Buzzer | PWM Signal | PWM Output |
| **GPIO 18** | ST7789 | Backlight | PWM Output |
| **GPIO 19** | SHT30 | SDA (I2C Data) | I2C |
| **GPIO 20** | SHT30 | SCL (I2C Clock) | I2C |

---

## 🔋 Power Requirements

| Component | Voltage | Current | Notes |
|-----------|---------|---------|-------|
| ESP32-C6 | 3.3V | ~200mA | Via USB (5V regulated to 3.3V) |
| ST7789 Display | 3.3V | ~50mA | Backlight adds ~20mA |
| SHT30 Sensor | 3.3V | ~1.5mA | Very low power |
| Rotary Encoder | 3.3V | ~1mA | Minimal consumption |
| WS2812B LED | **5V** | ~60mA | Per LED at full white |
| Passive Buzzer | 3.3V | ~10mA | PWM driven |
| **Total** | Mixed | ~350mA | USB power sufficient |

**Power Supply Options:**
- ✅ **USB Power (5V)** - Standard USB provides up to 500mA (sufficient)
- ✅ **ESP32-C6 3.3V** - Powers display, sensor, encoder, buzzer
- ⚠️ **WS2812B** - Must use 5V (connect to USB 5V pin or external 5V supply)

---

## 🎨 Breadboard/PCB Layout

```
                    ESP32-C6 Super-Mini
                    ┌─────────────────┐
                    │                 │
        3.3V ───────┤ 3V3         USB ├──── 5V Power
        GND ────────┤ GND         GND ├──── Common GND
                    │                 │
   Display SCLK ────┤ GPIO 2      5V  ├──── WS2812 VCC
   Display DC ──────┤ GPIO 1          │
   Display MOSI ────┤ GPIO 4          │
   Display RST ─────┤ GPIO 0          │
   Display BL ──────┤ GPIO 18         │
                    │                 │
   Encoder CLK ─────┤ GPIO 6          │
   Encoder DT ──────┤ GPIO 9          │
   Encoder SW ──────┤ GPIO 14         │
                    │                 │
RGB LED DIN ────────┤ GPIO 8          │
   (via 330Ω)       │                 │
                    │                 │
   Buzzer (+) ──────┤ GPIO 15         │
                    │                 │
   SHT30 SDA ───────┤ GPIO 19         │
   SHT30 SCL ───────┤ GPIO 20         │
                    │                 │
                    └─────────────────┘

NOTES:
• All 3.3V devices → ESP32 3.3V pin
• WS2812 VCC → USB 5V or external 5V
• All GND pins → Common ground
• Add 330Ω resistor on WS2812 data line
• Add 1000µF cap on WS2812 power (optional but recommended)
• Add 4.7kΩ pull-ups on I2C lines (if not on module)
```

---

## 🛠️ Build and Flash

### Prerequisites

```bash
# ESP-IDF v5.0 or later required
# Install from: https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/get-started/

# Source ESP-IDF environment
. $HOME/esp/esp-idf/export.sh
```

### WiFi Configuration

Before building, configure your WiFi credentials in `main/config.h`:

```c
#define WIFI_SSID "YourWiFiName"
#define WIFI_PASSWORD "YourPassword"
```

### OpenWeatherMap API (Optional)

For online weather, get a free API key from [OpenWeatherMap](https://openweathermap.org/api) and add to `main/config.h`:

```c
#define OPENWEATHERMAP_API_KEY "your_api_key_here"
#define OPENWEATHERMAP_CITY "Bangkok"  // Your city
```

### Build Steps

```bash
# 1. Set target (first time only)
idf.py set-target esp32c6

# 2. Build the project
idf.py build

# 3. Flash to ESP32-C6
idf.py flash

# 4. Monitor serial output
idf.py monitor

# Or combine flash + monitor
idf.py flash monitor
```

**Exit monitor:** Press `Ctrl+]`

---

## 🎮 User Guide

### Boot Sequence
1. **Logo Splash** - 2 seconds
2. **Cyberpunk Boot** - Initialization logs with RGB test (RED→GREEN→BLUE→Rainbow)
3. **Main UI** - Weather page (RED LED)

### Navigation

**Page Switching:**
- Rotate encoder → Change pages
- RGB LED shows page color

**Within Page (Clock/Settings):**
- Rotate → Navigate items / Adjust values
- Press → Select / Confirm
- Long press (1s) → Return to Page 1

### Page Overview

| Page | Name | LED Color | Function |
|------|------|-----------|----------|
| **1** | Weather | 🔴 RED | Local sensor data with trend indicators |
| **2** | Online Weather | 🟢 GREEN | OpenWeatherMap data (WiFi required) |
| **3** | Statistics | 🔵 BLUE | Min/Max/Average graphs |
| **4** | Clock & Alarms | 🟡 YELLOW | Time, date, 5 configurable alarms |
| **5** | Settings | 🟣 MAGENTA | Calibration, brightness, timeouts |

---

## 🔧 Troubleshooting

### Display Issues

**Black Screen:**
- Check all display wiring
- Verify 3.3V power
- Connect backlight (GPIO 18 or direct to 3.3V)

**Garbled Display:**
- Reduce SPI speed in `components/st7789/st7789.c`
- Check SCLK and MOSI connections
- Verify common ground

**Flickering:**
- Normal! Anti-flicker optimizations are already implemented
- Check power supply quality

### RGB LED Not Working

**LED Not Lighting:**
- ⚠️ Check 5V power (not 3.3V!)
- ⚠️ Verify common ground ESP32↔LED
- Check GPIO 8 connection to DIN
- Add 330Ω resistor on data line
- See `RGB_TROUBLESHOOTING.md` for detailed diagnostics

**Wrong Colors:**
- Try different color order in `rgb_led.c`
- Check LED type (WS2812 vs WS2812B vs SK6812)

### Sensor Issues

**SHT30 Not Found:**
- Check I2C wiring (SDA=GPIO19, SCL=GPIO20)
- Verify 3.3V power
- Check I2C address (default 0x44)
- Add 4.7kΩ pull-up resistors if needed

**Wrong Readings:**
- Use calibration in Settings page
- Adjust temperature/humidity offsets
- Wait for sensor to stabilize (2-3 minutes)

### Encoder Issues

**Multiple Events Per Click:**
- Debouncing already optimized (3ms)
- Check encoder quality
- Verify pull-up resistors on module

**Not Responding:**
- Check CLK=GPIO6, DT=GPIO9, SW=GPIO14
- Verify 3.3V power
- Test with multimeter

### WiFi/Weather Issues

**Not Connecting:**
- Check WiFi credentials in `config.h`
- Verify 2.4GHz WiFi (5GHz not supported)
- Check router settings

**No Weather Data:**
- Verify API key in `config.h`
- Check internet connection
- Confirm city name is correct

---

## 📁 Project Structure

```
esp32-c6-st7789/
├── CMakeLists.txt
├── README.md
├── main/
│   ├── main.c                    # Main application logic
│   ├── config.h                  # Pin definitions & WiFi config
│   ├── display_utils.c/h         # Display drawing functions
│   ├── page_manager.c/h          # Page navigation & rendering
│   ├── ui_elements.c/h           # UI components (cards, graphs)
│   ├── menu_system.c/h           # Settings menu
│   ├── clock_manager.c/h         # NTP & alarms
│   ├── wifi_manager.c/h          # WiFi connection
│   ├── weather_api.c/h           # OpenWeatherMap integration
│   ├── rgb_led.c/h               # WS2812B RGB LED driver
│   ├── led_strip_encoder.c/h    # RMT encoder for WS2812
│   ├── buzzer.c/h                # Buzzer control
│   └── CMakeLists.txt
├── components/
│   ├── st7789/                   # Display driver (80MHz SPI + DMA)
│   ├── sht30/                    # Temperature sensor driver
│   └── rotary_encoder/           # Encoder with 3ms debouncing
└── fonts/                        # Custom bitmap fonts
```

---

## 🎨 Customization

### Change Page Colors

Edit `main/rgb_led.c` around line 268:

```c
rgb_color_t colors[] = {
    RGB_COLOR_RED,      // Page 1
    RGB_COLOR_GREEN,    // Page 2
    RGB_COLOR_BLUE,     // Page 3
    RGB_COLOR_YELLOW,   // Page 4
    RGB_COLOR_MAGENTA   // Page 5
};
```

### Adjust Sensor Calibration

- Go to Page 5 (Settings)
- Adjust Temperature Offset (-5.0 to +5.0°C)
- Adjust Humidity Offset (-20 to +20%)

### Change Timezone

Edit `main/clock_manager.c`:

```c
clock_manager_set_timezone("ICT-7");  // UTC+7 for Thailand
// For other timezones: "EST5EDT" (US East), "PST8PDT" (US West), etc.
```

### Modify Alarm Count

Edit `main/clock_manager.h`:

```c
#define MAX_ALARMS 5  // Change to desired number (1-10)
```

---

## 📚 Additional Documentation

- **HARDWARE_WIRING.md** - Detailed wiring diagrams with ASCII art
- **RGB_LED_FEATURES.md** - Complete RGB LED documentation
- **RGB_ROTARY_INTERACTION.md** - Interactive guide for RGB + encoder
- **RGB_TROUBLESHOOTING.md** - Hardware debugging guide
- **RGB_DIAGNOSTIC_TEST.md** - Step-by-step testing procedures
- **RGB_SETUP_COMPLETE.md** - Integration overview
- **PERFORMANCE.md** - Optimization details
- **CYBERPUNK_BOOT_SCREEN.md** - Boot sequence documentation

---

## ⚡ Performance Features

- **80MHz SPI** - Maximum display update speed for ESP32-C6
- **DMA Acceleration** - Hardware-accelerated transfers
- **Zero Flicker** - Smart redraw system with state tracking
- **3ms Debouncing** - Ultra-fast encoder response
- **50ms Polling** - Instant encoder feedback
- **Smart Updates** - Only redraws when data changes
- **Batched Operations** - Minimized SPI transactions

---

## 🎯 Key Specifications

| Feature | Specification |
|---------|--------------|
| **Display** | 240x240 TFT ST7789, 80MHz SPI, DMA |
| **Sensor** | SHT30 I2C (±0.3°C, ±2%RH accuracy) |
| **Encoder** | KY-040, 3ms debounce, 50ms polling |
| **RGB LED** | WS2812B, 10MHz RMT, GRB color order |
| **Buzzer** | Passive, PWM-driven, multiple tones |
| **WiFi** | 2.4GHz 802.11 b/g/n |
| **Power** | USB 5V, ~350mA typical |
| **Update Rate** | Sensor: 2s, Display: smart, Encoder: 50ms |

---

## 🌟 Credits

Built with:
- **ESP-IDF** - Espressif IoT Development Framework
- **ST7789 Driver** - Custom high-performance SPI driver
- **SHT30 Component** - I2C temperature/humidity sensor
- **WS2812B Driver** - Custom RMT-based LED controller
- **OpenWeatherMap API** - Weather data service

---

## 📝 License

This project is provided as-is for educational purposes.

---

## 🚀 Quick Start Summary

```bash
# 1. Clone and navigate
cd esp32-c6-st7789

# 2. Configure WiFi in main/config.h
# Edit WIFI_SSID and WIFI_PASSWORD

# 3. Source ESP-IDF
. $HOME/esp/esp-idf/export.sh

# 4. Build and flash
idf.py build flash monitor
```

**That's it!** Your weather station should boot with a cyberpunk screen, test the RGB LED (RED→GREEN→BLUE→Rainbow), and start displaying weather data! 🎉

---

## 📞 Support

For issues or questions:
- Check troubleshooting section above
- Review additional documentation files
- Check ESP-IDF documentation: https://docs.espressif.com
- ESP32 Forum: https://esp32.com

---

**Enjoy your ESP32-C6 Advanced Weather Station! 🌦️✨**
