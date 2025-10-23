# 🔬 RGB LED Diagnostic Test

## Quick Hardware Test

If your RGB LED is not responding to rotary encoder actions, follow these steps:

### Step 1: Check Serial Monitor During Boot

After flashing, you should see:

```
RGB_LED: Initializing RGB LED on GPIO8...
RGB_LED: Testing RGB LED...
RGB_LED: Test: RED
RGB_LED: RGB: R=255 G=0 B=0
  ← LED should be RED for 500ms

RGB_LED: Test: GREEN
RGB_LED: RGB: R=0 G=255 B=0
  ← LED should be GREEN for 500ms

RGB_LED: Test: BLUE
RGB_LED: RGB: R=0 G=0 B=255
  ← LED should be BLUE for 500ms

RGB_LED: Test: OFF
  ← LED should turn OFF

RGB_LED: RGB LED initialized successfully on GPIO8
RGB_LED: WS2812B Ready
```

### Step 2: Check Initial Page Color

After boot completes:

```
MAIN: Setting RGB LED to current page color...
RGB_LED: Page change to 1 (Weather) - LED color: RED
RGB_LED: RGB: R=255 G=0 B=0
  ← LED should turn RED and STAY ON
```

### Step 3: Test Encoder Rotation

When you rotate the encoder:

```
MAIN: Swipe right to next page
RGB_LED: Page change to 2 (Online Weather) - LED color: GREEN
RGB_LED: RGB: R=0 G=255 B=0
  ← LED should turn GREEN and STAY ON
```

---

## If LED Not Working

### Issue 1: No Light During Boot Test

**Symptom:** Serial shows messages but LED doesn't light up

**Diagnosis:**
```
✓ Messages appear → Software is working
✗ LED not lighting → Hardware problem
```

**Solutions:**
1. **Check Power**
   - WS2812 needs 5V (not 3.3V)
   - Measure voltage with multimeter: LED VCC should be ~5V
   
2. **Check Ground**
   - ESP32 GND must connect to LED GND
   - Use multimeter continuity test
   
3. **Check Wiring**
   ```
   ESP32-C6 GPIO8 → LED DIN
   LED GND → ESP32 GND (CRITICAL!)
   LED VCC → 5V Power
   ```

4. **Test LED**
   - Try LED with Arduino
   - Replace with known working LED
   - Check for reversed VCC/GND

---

### Issue 2: LED Works During Boot, But Not With Encoder

**Symptom:** LED shows RED-GREEN-BLUE during boot, then stops

**Diagnosis:**
```
✓ Boot test works → Hardware is OK
✓ RMT driver working → Software is OK
✗ Not responding to encoder → Integration issue
```

**Check Serial Monitor When Rotating:**
Should see:
```
MAIN: Swipe right to next page
RGB_LED: Page change to 2 (Online Weather) - LED color: GREEN
RGB_LED: RGB: R=0 G=255 B=0
```

**If you see these messages but NO LED:**
- LED might be damaged (first boot test may have burned it out)
- Try a fresh WS2812 LED

**If you DON'T see these messages:**
- Encoder not generating events
- Check encoder wiring
- See encoder troubleshooting

---

### Issue 3: LED Shows Only One Color

**Symptom:** LED lights up but doesn't change colors

**Possible Causes:**
1. Wrong LED type (RGB instead of GRB)
2. Damaged LED (one color channel broken)
3. Voltage too low

**Test:**
```c
// In rgb_led.c, try changing color order:
// From GRB:
uint8_t led_data[3] = {color.g, color.r, color.b};

// To RGB:
uint8_t led_data[3] = {color.r, color.g, color.b};
```

---

## Verification Checklist

Use this checklist to verify everything is working:

### Boot Sequence
- [ ] RED LED during boot test (500ms)
- [ ] GREEN LED during boot test (500ms)
- [ ] BLUE LED during boot test (500ms)
- [ ] Rainbow effect after boot (500ms)
- [ ] RED LED after boot complete (stays on)

### Page Navigation
- [ ] Rotate CW → Page 2 → GREEN LED (stays on)
- [ ] Rotate CW → Page 3 → BLUE LED (stays on)
- [ ] Rotate CW → Page 4 → YELLOW LED (stays on)
- [ ] Rotate CW → Page 5 → MAGENTA LED (stays on)
- [ ] Rotate CCW → Page 4 → YELLOW LED (stays on)

### Clock Page (Page 4)
- [ ] Start on Page 4 → YELLOW LED
- [ ] Rotate CW → BLUE LED (stays on)
- [ ] Rotate CCW → CYAN LED (stays on)
- [ ] Press button → WHITE flash (100ms)
- [ ] Hold button → Return to Page 1 → RED LED

### Settings Page (Page 5)
- [ ] Start on Page 5 → MAGENTA LED
- [ ] Rotate CW → BLUE LED (stays on)
- [ ] Rotate CCW → CYAN LED (stays on)
- [ ] Press button → WHITE flash (100ms)
- [ ] Hold button → Return to Page 1 → RED LED

---

## Expected Serial Output Examples

### Normal Page Change
```
I (45123) MAIN: Swipe right to next page
I (45123) RGB_LED: Page change to 2 (Online Weather) - LED color: GREEN
I (45123) RGB_LED: RGB: R=0 G=255 B=0
```

### Normal Rotation on Clock Page
```
I (52341) PAGE_MGR: Navigate to alarm 1
I (52341) RGB_LED: Encoder rotation: CW → LED BLUE
I (52341) RGB_LED: RGB: R=0 G=0 B=255
```

### Normal Button Press
```
I (55678) MAIN: Button pressed - Menu disabled
I (55678) RGB_LED: RGB: R=255 G=255 B=255
  ← WHITE flash
I (55778) RGB_LED: RGB: R=0 G=0 B=0
  ← Turns off after 100ms
```

### Long Press Return Home
```
I (60123) MAIN: Long press - Return to weather page
I (60123) RGB_LED: Page change to 1 (Weather) - LED color: RED
I (60123) RGB_LED: RGB: R=255 G=0 B=0
```

---

## Debug Mode

To get even more detailed logging, add this to `sdkconfig`:

```
CONFIG_LOG_DEFAULT_LEVEL_DEBUG=y
CONFIG_RMT_DEBUG=y
```

Then rebuild:
```bash
. $HOME/esp/esp-idf/export.sh && idf.py build flash monitor
```

---

## Hardware Double-Check

### Minimum Working Setup
```
Power Supply (USB)
    │
    ├──→ ESP32-C6 (powers ESP32)
    │
    └──→ 5V pin → WS2812 VCC
         GND pin → WS2812 GND + ESP32 GND (MUST be common!)
         GPIO 8 → WS2812 DIN
```

### With Protection (Recommended)
```
Power Supply (USB 5V)
    │
    ├──→ ESP32-C6
    │
    └──→ [1000µF Cap] ──→ WS2812 VCC
         GND ──────────→ WS2812 GND + ESP32 GND
         GPIO 8 ─[330Ω]─→ WS2812 DIN
```

---

## Common Mistakes

### ❌ Wrong Ground
```
ESP32 GND ──────┐
                │  ← NOT connected!
WS2812 GND ─────┘
```
**Fix:** Connect them together!

### ❌ Wrong Voltage
```
3.3V ───→ WS2812 VCC  ← Too low!
```
**Fix:** Use 5V

### ❌ No Common Ground
```
ESP32:  GND ───→ USB GND
WS2812: VCC ───→ 5V Supply
        GND ───→ 5V Supply GND  ← Different ground!
```
**Fix:** All grounds must be connected together

---

## Success Pattern

When everything works correctly, you'll see this behavior:

1. **Boot**: RED → GREEN → BLUE → Rainbow → RED (Page 1)
2. **Rotate**: LED changes to page colors and STAYS ON
3. **Within page**: LED shows BLUE/CYAN and STAYS ON
4. **Press**: WHITE flash then returns to previous color
5. **Hold**: Returns to Page 1, LED turns RED

---

## Still Not Working?

If you've tried everything:

1. **Swap WS2812 LED**
   - LEDs can be damaged by static
   - Try a fresh one from a different batch

2. **Try Different GPIO**
   - Temporarily change `RGB_LED_GPIO` to another pin
   - If it works, original pin may be damaged

3. **Use Logic Analyzer**
   - Check if GPIO 8 is sending data
   - Verify timing matches WS2812 specs

4. **Simplify Setup**
   - Use breadboard with short wires
   - Minimize interference
   - Use quality power supply

---

## Contact Information

If everything looks correct but still not working:
- Post on ESP32 forum with serial logs
- Include photo of your wiring
- Specify WS2812 LED model/source

**Most likely issue: Power or ground connection!**
