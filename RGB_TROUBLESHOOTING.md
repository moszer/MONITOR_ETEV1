# 🔧 RGB LED (WS2812) Troubleshooting Guide

## Quick Diagnostics

### Step 1: Check Serial Monitor Output
After flashing, look for these messages during boot:

```
RGB_LED: Initializing RGB LED on GPIO8...
RGB_LED: Testing RGB LED...
RGB_LED: Test: RED
RGB_LED: RGB: R=255 G=0 B=0
RGB_LED: Test: GREEN
RGB_LED: RGB: R=0 G=255 B=0
RGB_LED: Test: BLUE
RGB_LED: RGB: R=0 G=0 B=255
RGB_LED: Test: OFF
RGB_LED: RGB LED initialized successfully on GPIO8
```

**If you see these messages but NO LED light:**
→ Hardware/power issue (see Step 2)

**If you see error messages:**
→ Software/initialization issue (see Step 3)

---

## Step 2: Hardware Checklist

### ⚡ Power Requirements
WS2812 LEDs are **very sensitive** to power issues:

1. **Voltage: 5V Required**
   - ❌ 3.3V will NOT work reliably
   - ✅ Use 5V power supply
   - ✅ ESP32-C6 GPIO can drive 5V LED (3.3V signal is usually OK)

2. **Current: 60mA per LED at full white**
   - Single LED: USB power is fine
   - Multiple LEDs: Use external 5V power supply

3. **Common Ground: CRITICAL**
   - ESP32-C6 GND must connect to LED GND
   - This is the #1 cause of "not working" issues

### 🔌 Wiring Verification

```
ESP32-C6          WS2812 LED
--------          ----------
GPIO 8   -------> DIN (Data In)
GND      -------> GND
                  VCC -----> 5V Power Supply
                  
Power Supply
------------
5V       -------> LED VCC
GND      -------> LED GND + ESP32 GND (common ground!)
```

**Test with Multimeter:**
- VCC to GND: Should read ~5V
- GPIO8 to GND: Should toggle between 0V and 3.3V when transmitting

### 🛡️ Protection Components (Recommended)

```
                    330Ω
ESP32 GPIO8 ----[Resistor]----> WS2812 DIN

                  1000µF
5V Power    ----[Capacitor]---- GND
```

- **330Ω resistor**: Protects data line from voltage spikes
- **1000µF capacitor**: Smooths power supply, prevents brownouts

---

## Step 3: Software Diagnostics

### Check GPIO Configuration
In `config.h`:
```c
#define RGB_LED_GPIO       8   // Must match your wiring
```

### Verify CMakeLists.txt
In `main/CMakeLists.txt`:
```cmake
idf_component_register(SRCS "main.c" ... "rgb_led.c" "led_strip_encoder.c"
                    REQUIRES ... driver)
```

### Check for Conflicts
GPIO 8 must not be used by anything else:
- Not used for SPI, I2C, or other peripherals
- Not configured as input elsewhere

---

## Step 4: Test with Simple Code

Add this to `app_main()` after RGB init for continuous testing:

```c
// Continuous RGB test loop
while (1) {
    ESP_LOGI(TAG, "RED");
    rgb_led_set_color(RGB_COLOR_RED);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    ESP_LOGI(TAG, "GREEN");
    rgb_led_set_color(RGB_COLOR_GREEN);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    ESP_LOGI(TAG, "BLUE");
    rgb_led_set_color(RGB_COLOR_BLUE);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    ESP_LOGI(TAG, "OFF");
    rgb_led_off();
    vTaskDelay(pdMS_TO_TICKS(1000));
}
```

---

## Step 5: Common Issues & Solutions

### Issue: LED Not Lighting At All

**Possible Causes:**
1. ❌ **No 5V power** → Check power supply
2. ❌ **No common ground** → Connect ESP32 GND to LED GND
3. ❌ **Wrong GPIO** → Verify GPIO 8 is connected to DIN
4. ❌ **Dead LED** → Test LED with Arduino/known working setup
5. ❌ **Reversed polarity** → Check VCC/GND not swapped

**Solution:**
- Use multimeter to verify 5V on LED VCC pin
- Check continuity between ESP32 GND and LED GND
- Swap with a known working WS2812 LED

---

### Issue: LED Shows Wrong Colors

**Possible Causes:**
1. ❌ **Wrong LED type** → Some LEDs use RGB instead of GRB
2. ❌ **Voltage too low** → Colors distorted below 4.5V
3. ❌ **Data line noise** → Add 330Ω resistor

**Solution:**
Try changing color order in `rgb_led.c`:
```c
// Current (GRB for WS2812):
uint8_t led_data[3] = {color.g, color.r, color.b};

// Try RGB if colors are wrong:
uint8_t led_data[3] = {color.r, color.g, color.b};
```

---

### Issue: LED Flickers or Glitches

**Possible Causes:**
1. ❌ **Power supply noise** → Add capacitor
2. ❌ **Long wires** → Keep data wire < 1 meter
3. ❌ **No resistor** → Add 330Ω on data line
4. ❌ **Weak power supply** → Use better 5V supply

**Solution:**
- Add 1000µF capacitor across 5V and GND (close to LED)
- Add 330Ω resistor between GPIO8 and DIN
- Use shorter, twisted pair wires for data line
- Use dedicated 5V power supply (not USB)

---

### Issue: LED Works Once Then Stops

**Possible Causes:**
1. ❌ **Overheating** → LED getting too hot
2. ❌ **Power brownout** → Voltage drops when LED turns on
3. ❌ **First LED damaged** → In a chain, first LED must work

**Solution:**
- Add heatsink or improve ventilation
- Use larger power supply (2A minimum)
- Test with a fresh WS2812 LED

---

## Step 6: Alternative Test Setup

### Test with Arduino First
If you have an Arduino, test the LED with this code:

```cpp
#include <Adafruit_NeoPixel.h>

#define PIN 8
#define NUMPIXELS 1

Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  pixels.begin();
}

void loop() {
  pixels.setPixelColor(0, pixels.Color(255, 0, 0)); // RED
  pixels.show();
  delay(1000);
  
  pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // GREEN
  pixels.show();
  delay(1000);
  
  pixels.setPixelColor(0, pixels.Color(0, 0, 255)); // BLUE
  pixels.show();
  delay(1000);
}
```

If it works with Arduino but not ESP32:
→ ESP32 code or timing issue

If it doesn't work with Arduino either:
→ LED is damaged or wiring is wrong

---

## Step 7: Verify LED Type

### WS2812 vs WS2812B vs SK6812
Different LED types have slightly different timing:

| LED Type | Timing | Color Order |
|----------|--------|-------------|
| WS2812 | 400kHz | GRB |
| WS2812B | 800kHz | GRB |
| SK6812 | 800kHz | GRB |
| WS2811 | 400kHz | RGB |

**Current code is optimized for WS2812B (800kHz, GRB)**

If you have WS2811 or different LED, you may need to adjust timing in `led_strip_encoder.c`.

---

## Step 8: Enable RMT Debug Logging

Add to `sdkconfig` or menuconfig:
```
CONFIG_LOG_DEFAULT_LEVEL_DEBUG=y
CONFIG_RMT_DEBUG=y
```

Rebuild and check for RMT-specific errors.

---

## Step 9: Minimal Test Circuit

**Breadboard Test Setup:**
```
1. Connect ESP32-C6 to USB (powers ESP32)
2. Connect separate 5V power supply to breadboard
3. Connect LED:
   - LED VCC → 5V rail
   - LED GND → GND rail
   - LED DIN → ESP32 GPIO8
4. Connect ESP32 GND → GND rail (CRITICAL!)
5. Optional: 330Ω resistor between GPIO8 and DIN
6. Optional: 1000µF capacitor across 5V and GND
```

---

## Step 10: Last Resort - Replace LED

If nothing works:
1. ✅ Try a different WS2812 LED (they can be damaged by static)
2. ✅ Try a WS2812 strip/ring (sometimes more reliable)
3. ✅ Order from a different supplier (quality varies)

**Recommended WS2812B sources:**
- Adafruit NeoPixels (high quality)
- BTF-LIGHTING (good quality strips)
- Official Worldsemi WS2812B

---

## Success Checklist

When everything works, you should see:

✅ LED lights up during boot test (RED → GREEN → BLUE)
✅ LED changes color when you change pages
✅ LED shows blue/cyan when rotating encoder
✅ LED shows page color (RED for page 1, etc.)
✅ No flickering or glitching
✅ Colors are accurate (not shifted)
✅ Serial monitor shows successful transmissions

---

## Still Not Working?

### Post Debug Information:
1. Serial monitor output during boot
2. Photo of your wiring
3. LED type/model number
4. Power supply voltage (measured with multimeter)
5. Any error messages

### Quick Hardware Test:
```bash
# Check if GPIO8 is toggling
# Connect oscilloscope or logic analyzer to GPIO8
# Should see data pulses when LED updates
```

---

## Contact & Support

If you've tried everything and it still doesn't work:
- Check ESP32 forum: https://esp32.com
- Check WS2812 datasheet for your specific LED model
- Try ESP-IDF examples: `examples/peripherals/rmt/led_strip`

**Most common fix: Check common ground between ESP32 and LED!**
