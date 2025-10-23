# 🎨 RGB LED Interactive Feedback System

## Hardware Setup
- **LED Type**: WS2812/WS2812B addressable RGB LED
- **GPIO Pin**: GPIO 8
- **Protocol**: RMT (Remote Control Transceiver)
- **Power**: 5V recommended (with common ground to ESP32)

## Wiring Diagram
```
ESP32-C6          WS2812
---------         -------
GPIO8    -------> DIN
GND      -------> GND
         -------> 5V (external power recommended)
```

**Optional but recommended:**
- 220-470Ω resistor on data line (GPIO8 -> DIN)
- 100-1000µF capacitor across 5V and GND

---

## 🌈 RGB LED Color Feedback

### **Page Navigation** (LED stays on with page color)
The LED shows which page you're on - it stays lit with the page color:
- 🔴 **Page 1 (Weather)** → RED (stays on)
- 🟢 **Page 2 (Online Weather)** → GREEN (stays on)
- 🔵 **Page 3 (Statistics)** → BLUE (stays on)
- 🟡 **Page 4 (Clock/Alarms)** → YELLOW (stays on)
- 🟣 **Page 5 (Settings)** → MAGENTA (stays on)

### **Rotary Encoder Actions**
- 🔵 **Clockwise rotation** → Blue (instant, stays on)
- 🔷 **Counter-clockwise rotation** → Cyan (instant, stays on)
- ⚪ **Button press** → White flash (100ms)
- 🟡 **Long press** → Yellow pulse (300ms fade)

### **Menu Navigation**
- 🟣 **Menu active** → Purple (stays on while in menu)
- ⚪ **Menu button press** → White flash (100ms)

### **System Events**
- 🟢 **Success** (NTP sync) → Green pulse (400ms fade in/out)
- 🔴 **Error** → Red flash 3x (100ms on, 100ms off)
- 🌈 **Startup** → Rainbow effect (500ms)
- 🔴 **Initialization test** → Red flash (200ms)

---

## 🎯 Function Reference

### Core Functions
```c
rgb_led_init()                          // Initialize WS2812 LED
rgb_led_set_color(rgb_color_t color)    // Set solid color
rgb_led_off()                           // Turn off LED
```

### Effect Functions
```c
rgb_led_flash(color, duration_ms)       // Quick flash
rgb_led_pulse(color, duration_ms)       // Fade in/out
rgb_led_rainbow(duration_ms)            // Rainbow cycle
```

### Feedback Functions
```c
rgb_led_encoder_rotation(clockwise)     // Rotation feedback
rgb_led_encoder_press()                 // Button press feedback
rgb_led_encoder_long_press()            // Long press feedback
rgb_led_page_change(page_number)        // Page change feedback
rgb_led_menu_navigation()               // Menu navigation feedback
rgb_led_success()                       // Success notification
rgb_led_error()                         // Error notification
```

### Predefined Colors
```c
RGB_COLOR_OFF       // Black (LED off)
RGB_COLOR_RED       // Red (255, 0, 0)
RGB_COLOR_GREEN     // Green (0, 255, 0)
RGB_COLOR_BLUE      // Blue (0, 0, 255)
RGB_COLOR_YELLOW    // Yellow (255, 255, 0)
RGB_COLOR_CYAN      // Cyan (0, 255, 255)
RGB_COLOR_MAGENTA   // Magenta (255, 0, 255)
RGB_COLOR_WHITE     // White (255, 255, 255)
RGB_COLOR_ORANGE    // Orange (255, 165, 0)
RGB_COLOR_PURPLE    // Purple (128, 0, 128)
RGB_COLOR_PINK      // Pink (255, 192, 203)
```

---

## 🔧 Troubleshooting

### LED Not Working?

1. **Check Serial Monitor** for debug messages:
   ```
   RGB_LED: Initializing RGB LED on GPIO8...
   RGB_LED: Testing LED with red flash...
   RGB_LED: Sending color: R=255 G=0 B=0 (GRB: 0,255,0)
   RGB_LED: LED data transmitted successfully
   ```

2. **Hardware Checklist**:
   - ✅ WS2812 powered with 5V (not 3.3V)
   - ✅ Common ground between ESP32 and LED
   - ✅ GPIO8 connected to DIN
   - ✅ LED is not damaged (test with Arduino first)

3. **Common Issues**:
   - **No power**: WS2812 needs 5V, won't work reliably on 3.3V
   - **No common ground**: ESP32 and LED must share GND
   - **Wrong GPIO**: Make sure GPIO8 is connected to DIN
   - **Damaged LED**: First LED in chain must work for others to work

4. **Test Code**:
   ```c
   // Simple test in main loop
   rgb_led_set_color(RGB_COLOR_RED);
   vTaskDelay(pdMS_TO_TICKS(1000));
   rgb_led_set_color(RGB_COLOR_GREEN);
   vTaskDelay(pdMS_TO_TICKS(1000));
   rgb_led_set_color(RGB_COLOR_BLUE);
   vTaskDelay(pdMS_TO_TICKS(1000));
   ```

---

## 📊 Performance

- **Response Time**: < 1ms for color change
- **Non-blocking**: All effects run without blocking main loop
- **Memory**: Minimal (< 1KB RAM)
- **CPU**: Uses hardware RMT peripheral (very efficient)
- **Compatibility**: Works with ultra-fast 50ms encoder polling

---

## 🎨 Customization

### Change Page Colors
Edit `rgb_led_page_change()` in `rgb_led.c`:
```c
rgb_color_t colors[] = {
    RGB_COLOR_RED,      // Page 1
    RGB_COLOR_GREEN,    // Page 2
    RGB_COLOR_BLUE,     // Page 3
    RGB_COLOR_YELLOW,   // Page 4
    RGB_COLOR_MAGENTA   // Page 5
};
```

### Adjust Flash Duration
```c
// Longer page change flash (default 300ms)
rgb_led_flash(colors[index], 500);  // 500ms

// Shorter rotation flash (default 50ms)
rgb_led_flash(color, 30);  // 30ms
```

### Add Custom Colors
```c
rgb_color_t my_color = {255, 128, 0};  // Orange
rgb_led_set_color(my_color);
```

---

## 📝 Integration Summary

The RGB LED system is fully integrated with:
- ✅ Rotary encoder events (rotation, press, long press)
- ✅ Page navigation (5 different colors)
- ✅ Menu system (purple feedback)
- ✅ System events (success, error, startup)
- ✅ Boot sequence (rainbow effect)
- ✅ Ultra-fast 50ms encoder polling (maintained)

**Build and flash** to see the RGB LED in action!
