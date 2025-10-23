# 🎮 RGB LED + Rotary Encoder Interactive Guide

Complete guide to RGB LED visual feedback for every rotary encoder action.

---

## 🌈 RGB LED Behavior Overview

The RGB LED provides **instant visual feedback** for every action you take with the rotary encoder. The LED **stays on** to show your current state, making it easy to know where you are without looking at the screen.

---

## 📄 Page Navigation (LED Shows Current Page)

When you rotate the encoder to change pages, the RGB LED changes color and **stays on** to indicate which page you're viewing:

```
┌─────────────────────────────────────────────────────────┐
│  ROTATE ENCODER → CHANGE PAGE → RGB SHOWS PAGE COLOR   │
└─────────────────────────────────────────────────────────┘

🔴 Page 1: Weather           → RED LED (stays on)
🟢 Page 2: Online Weather    → GREEN LED (stays on)
🔵 Page 3: Statistics        → BLUE LED (stays on)
🟡 Page 4: Clock/Alarms      → YELLOW LED (stays on)
🟣 Page 5: Settings          → MAGENTA LED (stays on)
```

### How It Works:
1. **Rotate clockwise** → Next page → LED changes to new page color
2. **Rotate counter-clockwise** → Previous page → LED changes to new page color
3. **LED stays lit** → Always shows which page you're on

**Example:**
```
Start: Page 1 (RED LED)
  ↓ Rotate clockwise
Page 2 (GREEN LED) ← LED stays green
  ↓ Rotate clockwise  
Page 3 (BLUE LED) ← LED stays blue
  ↓ Rotate counter-clockwise
Page 2 (GREEN LED) ← LED back to green
```

---

## 🔄 Encoder Rotation Feedback

While navigating **within** a page (Clock or Settings), the LED shows rotation direction:

```
┌─────────────────────────────────────────────────────────┐
│         ROTATE → RGB SHOWS DIRECTION (STAYS ON)         │
└─────────────────────────────────────────────────────────┘

🔵 Rotate Clockwise         → BLUE LED (stays on)
🔷 Rotate Counter-Clockwise → CYAN LED (stays on)
```

### When This Happens:
- **Page 4 (Clock/Alarms)**: Navigating through alarms or editing time
- **Page 5 (Settings)**: Navigating through settings or adjusting values

**Example on Clock Page:**
```
Alarm 1 selected
  ↓ Rotate clockwise (BLUE LED)
Alarm 2 selected (LED stays BLUE)
  ↓ Rotate clockwise (BLUE LED)
Alarm 3 selected (LED stays BLUE)
  ↓ Rotate counter-clockwise (CYAN LED)
Alarm 2 selected (LED stays CYAN)
```

---

## 🔘 Button Press Feedback

### Short Press (100ms flash)
```
┌─────────────────────────────────────────────────────────┐
│           PRESS BUTTON → WHITE FLASH → OFF              │
└─────────────────────────────────────────────────────────┘

⚪ Short Press → WHITE flash (100ms) → Returns to previous color
```

**What It Does:**
- Confirms button press
- Selects menu items
- Confirms settings
- Quick visual acknowledgment

**Example:**
```
Page 4 (YELLOW LED)
  ↓ Press button
WHITE flash (100ms)
  ↓
Back to YELLOW LED
```

---

## ⏱️ Long Press (Return to Home)

### Long Press = Go Back to Page 1
```
┌─────────────────────────────────────────────────────────┐
│      HOLD BUTTON (1 sec) → RETURN HOME → RED LED       │
└─────────────────────────────────────────────────────────┘

🔴 Hold Button → Returns to Page 1 → RED LED (stays on)
```

**From Any Page:**
- Hold button for 1 second
- Automatically returns to Page 1 (Weather)
- LED changes to RED and stays on

**Example:**
```
Page 5 Settings (MAGENTA LED)
  ↓ Hold button 1 second
Page 1 Weather (RED LED) ← LED changes to red and stays on
```

---

## 🟣 Menu Mode (When Enabled)

If menu system is active:

```
┌─────────────────────────────────────────────────────────┐
│        IN MENU → PURPLE LED (STAYS ON)                  │
└─────────────────────────────────────────────────────────┘

🟣 Menu Active → PURPLE LED (stays on)
```

**Menu Navigation:**
- Rotate encoder → PURPLE LED stays on
- Press to select → WHITE flash → Back to PURPLE
- Exit menu → Returns to page color

---

## 🎯 Complete Interaction Map

### Page Switching Mode (Pages 1, 2, 3)
```
Action                  → RGB LED Response
──────────────────────────────────────────────────
Rotate CW              → Next page color (stays on)
Rotate CCW             → Previous page color (stays on)
Press button           → WHITE flash (100ms)
Hold button (1 sec)    → RED (return to page 1)
```

### Clock Page (Page 4)
```
Action                  → RGB LED Response
──────────────────────────────────────────────────
Rotate CW              → BLUE (stays on)
Rotate CCW             → CYAN (stays on)
Press button           → WHITE flash (100ms)
Hold button (1 sec)    → RED (return to page 1)
Current page           → YELLOW (when idle)
```

### Settings Page (Page 5)
```
Action                  → RGB LED Response
──────────────────────────────────────────────────
Rotate CW              → BLUE (stays on)
Rotate CCW             → CYAN (stays on)
Press button           → WHITE flash (100ms)
Hold button (1 sec)    → RED (return to page 1)
Current page           → MAGENTA (when idle)
```

---

## 🎨 RGB Color Reference

### Page Colors (Persistent)
```
🔴 RED     → Page 1 (Weather)
🟢 GREEN   → Page 2 (Online Weather)
🔵 BLUE    → Page 3 (Statistics)
🟡 YELLOW  → Page 4 (Clock/Alarms)
🟣 MAGENTA → Page 5 (Settings)
```

### Action Colors (Temporary or Persistent)
```
🔵 BLUE    → Clockwise rotation (stays on)
🔷 CYAN    → Counter-clockwise rotation (stays on)
⚪ WHITE   → Button press (100ms flash)
🟣 PURPLE  → Menu mode (stays on)
```

### System Colors (Special Events)
```
🌈 RAINBOW → Startup sequence (500ms)
🟢 GREEN   → Success (NTP sync, pulse 400ms)
🔴 RED     → Error (flash 3x)
```

---

## 💡 LED Behavior Summary

### Persistent Colors (Stay On)
The LED **stays lit** to show your current state:
- ✅ Page colors (RED, GREEN, BLUE, YELLOW, MAGENTA)
- ✅ Rotation direction (BLUE, CYAN)
- ✅ Menu mode (PURPLE)

### Temporary Colors (Flash Then Off/Return)
The LED **flashes briefly** then returns:
- ⚡ Button press (WHITE 100ms)
- ⚡ Success/Error events

---

## 🎬 Real-World Usage Examples

### Example 1: Navigate to Clock Page
```
1. Start on Page 1 (RED LED)
2. Rotate clockwise → Page 2 (GREEN LED stays on)
3. Rotate clockwise → Page 3 (BLUE LED stays on)
4. Rotate clockwise → Page 4 (YELLOW LED stays on) ✓
```

### Example 2: Edit Alarm Time
```
1. On Page 4 (YELLOW LED)
2. Rotate to select alarm → BLUE LED (stays on)
3. Press to edit → WHITE flash → Back to BLUE
4. Rotate to adjust hour → BLUE LED (stays on)
5. Press to confirm → WHITE flash
6. Hold to exit → RED LED (back to Page 1)
```

### Example 3: Adjust Settings
```
1. Navigate to Page 5 (MAGENTA LED)
2. Rotate to select setting → BLUE/CYAN LED (stays on)
3. Press to edit → WHITE flash
4. Rotate to adjust value → BLUE/CYAN LED (stays on)
5. Press to save → WHITE flash
6. Hold to exit → RED LED (back to Page 1)
```

### Example 4: Quick Page Check
```
Just look at the RGB LED color:
  🔴 RED     → You're on Weather page
  🟢 GREEN   → You're on Online Weather
  🔵 BLUE    → You're on Statistics
  🟡 YELLOW  → You're on Clock/Alarms
  🟣 MAGENTA → You're on Settings
```

---

## 🔧 Technical Details

### Response Time
- **Instant**: < 1ms from encoder event to LED change
- **Non-blocking**: Doesn't slow down UI or encoder
- **Maintains 50ms encoder polling**: Ultra-responsive

### LED State Management
```c
// LED stays on with last action color
rgb_led_set_color(color);  // Persistent

// LED flashes then turns off
rgb_led_flash(color, duration_ms);  // Temporary
```

### Integration Points
All encoder events trigger RGB feedback:
- `ROTARY_ENCODER_EVENT_CLOCKWISE`
- `ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE`
- `ROTARY_ENCODER_EVENT_BUTTON_RELEASED`
- `ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS`

---

## 🎯 Benefits

### Visual Feedback Without Looking
- ✅ Know which page you're on by LED color
- ✅ See rotation direction instantly
- ✅ Confirm button presses with flash
- ✅ Navigate in the dark

### Enhanced User Experience
- ✅ Instant feedback (no delay)
- ✅ Intuitive color coding
- ✅ Persistent state indicator
- ✅ Professional appearance

### Accessibility
- ✅ Visual confirmation for every action
- ✅ Color-coded navigation
- ✅ Works alongside buzzer feedback
- ✅ Helps users with hearing impairments

---

## 🎨 Customization

Want different colors? Edit `rgb_led.c`:

```c
// Change page colors
rgb_color_t colors[] = {
    RGB_COLOR_RED,      // Page 1
    RGB_COLOR_GREEN,    // Page 2
    RGB_COLOR_BLUE,     // Page 3
    RGB_COLOR_YELLOW,   // Page 4
    RGB_COLOR_MAGENTA   // Page 5
};

// Change rotation colors
rgb_color_t color = clockwise ? RGB_COLOR_BLUE : RGB_COLOR_CYAN;
```

---

## 📊 Quick Reference Card

```
╔═══════════════════════════════════════════════════════╗
║         RGB LED + ROTARY ENCODER GUIDE                ║
╠═══════════════════════════════════════════════════════╣
║ PAGE NAVIGATION                                       ║
║   Rotate CW/CCW  → Page color (stays on)              ║
║   🔴 Page 1  🟢 Page 2  🔵 Page 3  🟡 Page 4  🟣 Page 5 ║
╠═══════════════════════════════════════════════════════╣
║ WITHIN PAGE (Clock/Settings)                          ║
║   Rotate CW      → 🔵 BLUE (stays on)                 ║
║   Rotate CCW     → 🔷 CYAN (stays on)                 ║
╠═══════════════════════════════════════════════════════╣
║ BUTTON ACTIONS                                        ║
║   Press          → ⚪ WHITE flash (100ms)             ║
║   Hold (1 sec)   → 🔴 RED (return home)               ║
╠═══════════════════════════════════════════════════════╣
║ SPECIAL MODES                                         ║
║   Menu active    → 🟣 PURPLE (stays on)               ║
║   Startup        → 🌈 RAINBOW (500ms)                 ║
╚═══════════════════════════════════════════════════════╝
```

---

## 🎉 Enjoy Your Interactive RGB Feedback!

The RGB LED is now your visual companion, providing instant feedback for every action. Watch the colors change as you navigate through your weather station!

**Pro Tip**: In a dark room, you can navigate entirely by the RGB LED colors without even looking at the screen! 🌙
