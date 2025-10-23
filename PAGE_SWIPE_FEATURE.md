# 🎯 Page Swipe Navigation Feature

## Overview

Your ESP32-C3 Weather Station now supports **swipe-style page navigation** using the rotary encoder! Rotate the encoder to swipe between different display pages.

---

## 🎨 Available Pages

### 1. **Weather View** (Page 1/3)
- Large 7-segment temperature display
- Large 7-segment humidity display
- Sensor status indicators
- Trend animation
- Temperature/humidity icons

### 2. **Statistics View** (Page 2/3)
- **Temperature Statistics:**
  - Minimum recorded
  - Maximum recorded
  - Running average
- **Humidity Statistics:**
  - Minimum recorded
  - Maximum recorded
  - Running average
- Sample count display

### 3. **Settings View** (Page 3/3)
- Temperature offset display
- Humidity offset display
- Brightness level
- Menu timeout setting
- Auto-return status
- Press button to edit settings (opens menu)

---

## 🎮 Navigation Controls

### When Menu is **CLOSED** (Normal View)

| Action | Result |
|--------|--------|
| **Rotate Clockwise** → | Swipe to next page |
| **Rotate Counter-clockwise** ← | Swipe to previous page |
| **Short Press** (< 1.5s) | Open menu system |
| **Long Press** (> 1.5s) | Reset statistics (on stats page) |

### When Menu is **OPEN**

| Action | Result |
|--------|--------|
| **Rotate Clockwise** | Navigate menu down |
| **Rotate Counter-clockwise** | Navigate menu up |
| **Short Press** | Select item / Exit edit mode |
| **Long Press** | Go back / Exit menu |

---

## 🔄 Page Indicator

At the top of each page, you'll see **3 dots**:
```
○ ● ○   ← Currently on page 2 (middle dot is white/bright)
```

- **White/Bright dot** = Current page
- **Gray/Dim dots** = Other pages
- Automatically updates when you swipe

---

## 📊 Statistics Feature

### How Statistics Work

1. **Automatic Collection**: Stats are collected every time sensor reads successfully
2. **Min/Max Tracking**: Tracks minimum and maximum values
3. **Running Average**: Calculates average across all samples
4. **Sample Count**: Shows total number of readings

### Resetting Statistics

- Navigate to **Statistics View** (page 2)
- **Long press** the encoder button (hold for 1.5 seconds)
- Statistics will reset to initial values
- Useful for tracking daily min/max values

---

## 🎨 Visual Design

### Page Transitions
- Full screen redraw when switching pages
- Smooth indicator animation
- Page title updates
- Consistent color scheme

### Color Coding
- **Temperature**: Red/orange tones
- **Humidity**: Blue/cyan tones  
- **Min values**: Green
- **Max values**: Red
- **Average**: Gray/white

---

## 💡 Usage Scenarios

### Daily Monitoring
1. Start on **Weather View** for live readings
2. Swipe to **Statistics View** to check daily min/max
3. Long press to reset stats at start of new day

### Settings Check
1. Swipe to **Settings View**
2. Verify current calibration offsets
3. Check brightness and timeout
4. Press button to edit if needed

### Menu Access
1. From any page, press button
2. Full menu system opens
3. Access all settings and calibration
4. Long press to return to pages

---

## 🏗️ Technical Implementation

### New Files Created

1. **`page_manager.h`** (100 lines)
   - Page management API
   - Statistics data structure
   - Page navigation functions

2. **`page_manager.c`** (350 lines)
   - Page rendering logic
   - Statistics calculation
   - Page indicator drawing
   - State management

### Architecture

```
┌─────────────────────────────┐
│         main.c              │
│    (Application Loop)       │
└──────────┬──────────────────┘
           │
           ├─→ encoder event?
           │   ├─→ menu open? → menu_system
           │   └─→ menu closed? → page_manager
           │
           └─→ page_manager_draw_page()
               ├─→ PAGE_WEATHER → display_utils
               ├─→ PAGE_STATISTICS → draw stats
               └─→ PAGE_SETTINGS_VIEW → draw settings
```

### State Management

```c
// Page state tracked internally
static display_page_t current_page;
static bool needs_redraw;

// Statistics tracked automatically
static stats_data_t stats {
    .temp_min, .temp_max, .temp_avg,
    .humidity_min, .humidity_max, .humidity_avg,
    .sample_count
};
```

---

## 📈 Performance

### Update Strategy

| Component | Update Frequency |
|-----------|------------------|
| Page swipe | Immediate (on rotation) |
| Weather display | 0.1°C/0.1% threshold |
| Statistics | Every valid sensor reading |
| Menu | 20ms when open |

### Memory Usage

- Page state: ~50 bytes
- Statistics: ~30 bytes
- **Total overhead**: ~80 bytes (minimal!)

---

## 🔧 Customization

### Adding a New Page

1. **Edit `page_manager.h`:**
```c
typedef enum {
    PAGE_WEATHER = 0,
    PAGE_STATISTICS,
    PAGE_SETTINGS_VIEW,
    PAGE_YOUR_NEW_PAGE,  // Add here
    PAGE_COUNT
} display_page_t;
```

2. **Edit `page_manager.c`:**
```c
// Add title
static const char* page_titles[] = {
    "WEATHER", "STATISTICS", "SETTINGS", "YOUR PAGE"
};

// Add rendering function
static void draw_your_page(TFT_t *dev) {
    // Your drawing code here
}

// Add to switch statement
case PAGE_YOUR_NEW_PAGE:
    draw_your_page(dev);
    break;
```

3. **Rebuild:**
```bash
idf.py build flash
```

### Modifying Statistics

Edit `page_manager_update_stats()` to add new tracked values:
```c
void page_manager_update_stats(float temp, float humidity) {
    // Add your custom statistics here
    stats.your_custom_stat = calculate_value();
}
```

---

## 🐛 Troubleshooting

### Pages Not Changing
- **Check**: Encoder events are being generated
- **Solution**: Verify encoder is connected properly
- **Log**: Check console for "Swipe left/right" messages

### Statistics Not Updating
- **Check**: Sensor readings are successful
- **Solution**: Verify SHT30 is working (check Weather View)
- **Log**: Look for "read failed" errors

### Display Flicker
- **Normal**: Full redraw on page change (intentional)
- **If excessive**: Check redraw logic in page_manager

### Menu Not Opening
- **Check**: Press button (not rotate)
- **Solution**: Verify short press vs long press timing

---

## 🎓 Tips & Tricks

### Quick Reset
Long press on statistics page to reset all stats quickly

### Daily Tracking
Reset stats each morning to track daily min/max temperatures

### Settings Quick View
Use Settings View page instead of opening full menu for quick reference

### Navigation Pattern
Clockwise = "forward", Counter-clockwise = "back" (intuitive direction)

---

## 📝 Summary

**New Capabilities:**
- ✅ 3 swipeable pages
- ✅ Automatic statistics tracking
- ✅ Quick settings overview
- ✅ Visual page indicator
- ✅ Smooth navigation

**Controls:**
- 🔄 Rotate = Swipe pages
- ⏺ Press = Open menu
- ⏸ Long press = Reset stats

**Benefits:**
- More information accessible
- Intuitive gesture navigation
- No menu needed for stats
- Professional user experience

---

## 🚀 Build Status

✅ **Build verified successfully!**
✅ **Ready to flash and use**

```bash
cd /Users/pattaraponprakodchue/Desktop/esp32-c3-st7789
idf.py flash monitor
```

**Enjoy your enhanced weather station with page swipe navigation! 🎉**
