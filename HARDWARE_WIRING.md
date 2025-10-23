# 🔌 Hardware Wiring Guide - ESP32-C6 Weather Station

Complete wiring diagram for all components in the weather station project.

---

## 📋 Components List

1. **ESP32-C6** - Main microcontroller
2. **ST7789 Display** - 240x240 TFT LCD
3. **SHT30 Sensor** - Temperature & Humidity sensor (I2C)
4. **Rotary Encoder** - Navigation control (with push button)
5. **WS2812 RGB LED** - Visual feedback indicator
6. **Passive Buzzer** - Audio feedback

---

## 🎯 Complete Pin Assignment Table

| Component | Pin Name | ESP32-C6 GPIO | Notes |
|-----------|----------|---------------|-------|
| **ST7789 Display** | MOSI | GPIO 4 | SPI Data Out |
| | SCLK | GPIO 2 | SPI Clock |
| | CS | -1 (Not used) | Chip Select (tied to GND) |
| | DC | GPIO 1 | Data/Command |
| | RST | GPIO 0 | Reset |
| | BL | GPIO 18 | Backlight |
| | VCC | 3.3V | Power |
| | GND | GND | Ground |
| **SHT30 Sensor** | SDA | GPIO 19 | I2C Data |
| | SCL | GPIO 20 | I2C Clock |
| | VCC | 3.3V | Power |
| | GND | GND | Ground |
| **Rotary Encoder** | CLK (A) | GPIO 6 | Encoder Clock |
| | DT (B) | GPIO 9 | Encoder Data |
| | SW | GPIO 14 | Push Button |
| | + | 3.3V | Power |
| | GND | GND | Ground |
| **WS2812 RGB LED** | DIN | GPIO 8 | Data Input |
| | VCC | 5V | Power (external recommended) |
| | GND | GND | Common Ground |
| **Buzzer** | + | GPIO 15 | PWM Signal |
| | - | GND | Ground |

---

## 🔧 Detailed Wiring Diagrams

### 1️⃣ ST7789 Display (240x240 TFT)

```
ST7789 Display          ESP32-C6
--------------          --------
VCC         --------→   3.3V
GND         --------→   GND
MOSI        --------→   GPIO 4
SCLK        --------→   GPIO 2
CS          --------→   GND (or leave unconnected)
DC          --------→   GPIO 1
RST         --------→   GPIO 0
BL          --------→   GPIO 18
```

**Notes:**
- Uses SPI interface for fast display updates (80MHz)
- CS pin can be tied to GND if it's the only SPI device
- Backlight (BL) is PWM controlled for brightness adjustment
- 240x240 resolution, 16-bit color (RGB565)

---

### 2️⃣ SHT30 Temperature & Humidity Sensor

```
SHT30 Sensor            ESP32-C6
------------            --------
VCC         --------→   3.3V
GND         --------→   GND
SDA         --------→   GPIO 19
SCL         --------→   GPIO 20
```

**Notes:**
- I2C interface (100kHz)
- I2C address: 0x44 or 0x45 (check your module)
- Pull-up resistors (4.7kΩ) usually included on module
- Operating voltage: 2.4V - 5.5V (3.3V recommended)
- Measurement range: -40°C to 125°C, 0-100% RH

---

### 3️⃣ Rotary Encoder (KY-040 or similar)

```
Rotary Encoder          ESP32-C6
--------------          --------
CLK (A)     --------→   GPIO 6
DT (B)      --------→   GPIO 9
SW          --------→   GPIO 14
+           --------→   3.3V
GND         --------→   GND
```

**Notes:**
- CLK and DT pins detect rotation direction
- SW is the push button (active LOW)
- Internal pull-ups enabled in software
- Debouncing: 3ms for rotation, 30ms for button
- Long press threshold: 1000ms

**Encoder Actions:**
- Rotate clockwise → Next page
- Rotate counter-clockwise → Previous page
- Short press → Select/Confirm
- Long press → Return to main page

---

### 4️⃣ WS2812 RGB LED

```
WS2812 LED              ESP32-C6 / Power
----------              ----------------
DIN         --------→   GPIO 8
VCC         --------→   5V (external power recommended)
GND         --------→   GND (common ground with ESP32)
```

**Important Notes:**
- ⚠️ **Power**: WS2812 requires 5V for reliable operation
- ⚠️ **Common Ground**: Must share GND with ESP32-C6
- **Optional**: 220-470Ω resistor between GPIO8 and DIN
- **Optional**: 100-1000µF capacitor across VCC and GND
- Uses RMT peripheral for precise timing
- GRB color format (not RGB)

**Recommended Wiring for Stability:**
```
ESP32-C6                WS2812
--------                ------
GPIO 8  ----[330Ω]--→   DIN
GND     ------------→   GND
                        
External 5V Power
-----------------
5V      ------------→   VCC
GND     ------------→   GND (common with ESP32)
        ---[1000µF]---  (capacitor across power)
```

**Color Codes:**
- 🔴 Red → Page 1 (Weather)
- 🟢 Green → Page 2 (Online Weather)
- 🔵 Blue → Page 3 (Statistics)
- 🟡 Yellow → Page 4 (Clock/Alarms)
- 🟣 Magenta → Page 5 (Settings)

---

### 5️⃣ Passive Buzzer

```
Buzzer                  ESP32-C6
------                  --------
+ (Signal)  --------→   GPIO 15
- (GND)     --------→   GND
```

**Notes:**
- Passive buzzer (requires PWM signal)
- Frequency: 2000 Hz (configurable)
- PWM duty cycle: 50%
- Different beep patterns for different actions:
  - Short beep: Rotation/selection
  - Medium beep: Button press
  - Long beep: Long press/back
  - Double beep: Page change
  - Success pattern: NTP sync
  - Error pattern: Alarm trigger

---

## 🔌 Power Distribution

### Power Requirements

| Component | Voltage | Current | Notes |
|-----------|---------|---------|-------|
| ESP32-C6 | 3.3V | ~200mA | Peak 500mA with WiFi |
| ST7789 Display | 3.3V | ~30mA | ~100mA with backlight |
| SHT30 Sensor | 3.3V | ~1.5mA | Very low power |
| Rotary Encoder | 3.3V | <1mA | Negligible |
| WS2812 LED | 5V | ~60mA | Per LED at full white |
| Buzzer | 3.3V | ~30mA | When active |

**Total Power Budget:**
- 3.3V Rail: ~400mA typical, ~700mA peak
- 5V Rail: ~60mA for WS2812

### Recommended Power Supply

**Option 1: USB Power (Recommended)**
```
USB 5V Input
    │
    ├──→ ESP32-C6 (has onboard 3.3V regulator)
    │        │
    │        └──→ 3.3V to all components except WS2812
    │
    └──→ WS2812 LED (5V direct)
```

**Option 2: External 5V Power**
```
5V Power Supply (1A minimum)
    │
    ├──→ 3.3V Regulator (AMS1117-3.3 or similar)
    │        │
    │        └──→ ESP32-C6 and all 3.3V components
    │
    └──→ WS2812 LED (5V direct)
```

---

## 🎨 Complete Breadboard Layout

```
                    ESP32-C6 Development Board
                    ==========================
                    
    ST7789 Display                          SHT30 Sensor
    ┌──────────┐                           ┌──────────┐
    │  240x240 │                           │   I2C    │
    │   TFT    │                           │  Temp/RH │
    └──────────┘                           └──────────┘
         │                                      │
    MOSI─┤GPIO4                          SDA───┤GPIO19
    SCLK─┤GPIO2                          SCL───┤GPIO20
    DC───┤GPIO1                          VCC───┤3.3V
    RST──┤GPIO0                          GND───┤GND
    BL───┤GPIO18
    VCC──┤3.3V
    GND──┤GND
    
    Rotary Encoder                        WS2812 RGB LED
    ┌──────────┐                         ┌──────────┐
    │  KY-040  │                         │ Neopixel │
    └──────────┘                         └──────────┘
         │                                    │
    CLK──┤GPIO6                          DIN──┤GPIO8
    DT───┤GPIO9                          VCC──┤5V
    SW───┤GPIO14                         GND──┤GND
    +────┤3.3V
    GND──┤GND
    
    Buzzer
    ┌──────────┐
    │ Passive  │
    └──────────┘
         │
    +────┤GPIO15
    -────┤GND
```

---

## ⚠️ Important Safety Notes

### ⚡ Electrical Safety
1. **Double-check connections** before powering on
2. **Never hot-plug** components while powered
3. **Use proper voltage levels** (3.3V vs 5V)
4. **Common ground** is essential for all components
5. **Avoid short circuits** - check for loose wires

### 🔧 Best Practices
1. **Use quality jumper wires** - poor connections cause intermittent issues
2. **Keep wires short** - reduces noise and interference
3. **Add decoupling capacitors** - 0.1µF near each IC power pin
4. **Secure connections** - use breadboard or solder properly
5. **Label wires** - makes troubleshooting easier

### 🐛 Troubleshooting Tips

**Display not working?**
- Check SPI connections (MOSI, SCLK, DC, RST)
- Verify 3.3V power supply
- Check backlight connection (GPIO18)

**Sensor not detected?**
- Verify I2C address (0x44 or 0x45)
- Check SDA/SCL connections
- Ensure pull-up resistors present

**Encoder not responding?**
- Verify CLK, DT, SW connections
- Check for loose wires
- Test with multimeter (should see voltage changes)

**RGB LED not lighting?**
- WS2812 needs 5V power (not 3.3V)
- Check common ground connection
- Verify DIN connected to GPIO8
- Test LED separately with Arduino

**Buzzer not beeping?**
- Ensure passive buzzer (not active)
- Check GPIO15 connection
- Verify PWM signal with oscilloscope

---

## 📸 Connection Checklist

Before powering on, verify:

- [ ] All GND pins connected to common ground
- [ ] 3.3V components connected to 3.3V rail
- [ ] 5V components (WS2812) connected to 5V rail
- [ ] No short circuits between power and ground
- [ ] SPI pins (MOSI, SCLK, DC, RST) connected correctly
- [ ] I2C pins (SDA, SCL) connected correctly
- [ ] GPIO pins match configuration in code
- [ ] Rotary encoder pins correct (CLK, DT, SW)
- [ ] WS2812 DIN connected to GPIO8
- [ ] Buzzer polarity correct (+ to GPIO15)
- [ ] All connections secure and not loose

---

## 🎯 Quick Reference Card

**Print this section and keep it handy!**

```
╔════════════════════════════════════════════════════════╗
║         ESP32-C6 WEATHER STATION - PIN MAP            ║
╠════════════════════════════════════════════════════════╣
║ DISPLAY (ST7789)                                      ║
║   MOSI → GPIO4  │  DC   → GPIO1  │  VCC → 3.3V       ║
║   SCLK → GPIO2  │  RST  → GPIO0  │  GND → GND        ║
║   BL   → GPIO18 │  CS   → GND    │                   ║
╠════════════════════════════════════════════════════════╣
║ SENSOR (SHT30)                                        ║
║   SDA → GPIO19  │  VCC → 3.3V                        ║
║   SCL → GPIO20  │  GND → GND                         ║
╠════════════════════════════════════════════════════════╣
║ ENCODER (Rotary)                                      ║
║   CLK → GPIO6   │  SW  → GPIO14  │  VCC → 3.3V       ║
║   DT  → GPIO9   │  GND → GND                         ║
╠════════════════════════════════════════════════════════╣
║ RGB LED (WS2812)                                      ║
║   DIN → GPIO8   │  VCC → 5V      │  GND → GND        ║
╠════════════════════════════════════════════════════════╣
║ BUZZER (Passive)                                      ║
║   +   → GPIO15  │  -   → GND                         ║
╚════════════════════════════════════════════════════════╝
```

---

## 📚 Additional Resources

- **ESP32-C6 Datasheet**: [Espressif Official Docs](https://www.espressif.com/en/products/socs/esp32-c6)
- **ST7789 Datasheet**: Check display module documentation
- **SHT30 Datasheet**: [Sensirion Official](https://www.sensirion.com/en/environmental-sensors/humidity-sensors/digital-humidity-sensors-for-various-applications/)
- **WS2812 Datasheet**: [Adafruit NeoPixel Guide](https://learn.adafruit.com/adafruit-neopixel-uberguide)

---

## 🎉 Ready to Build!

Once all components are wired correctly:

1. **Double-check all connections** using the checklist above
2. **Power on** the ESP32-C6
3. **Build and flash** the firmware:
   ```bash
   . $HOME/esp/esp-idf/export.sh && idf.py build flash monitor
   ```
4. **Watch the boot sequence** - RGB LED shows rainbow, display shows cyberpunk boot screen
5. **Test all features** - rotate encoder, press buttons, check sensor readings

**Enjoy your ESP32-C6 Weather Station! 🌤️**
