# System Architecture

## Module Dependency Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                          main.c                             │
│                  (Application Orchestrator)                 │
│  ┌──────────────────────────────────────────────────────┐  │
│  │ • app_main()                                         │  │
│  │ • init_tft_display()                                 │  │
│  │ • init_rotary_encoder()                              │  │
│  │ • init_sht30_sensor()                                │  │
│  │ • Main event loop                                    │  │
│  └──────────────────────────────────────────────────────┘  │
└────────────┬──────────────────┬──────────────────┬─────────┘
             │                  │                  │
             ▼                  ▼                  ▼
┌──────────────────┐  ┌──────────────────┐  ┌──────────────┐
│  display_utils   │  │   menu_system    │  │   config.h   │
│                  │  │                  │  │              │
│ • Text rendering │  │ • Menu state     │  │ • Constants  │
│ • Icon drawing   │  │ • Navigation     │  │ • Pin defs   │
│ • 7-seg display  │  │ • Event handler  │  │ • Colors     │
│ • Smart updates  │  │ • Settings mgmt  │  │ • Limits     │
└──────────────────┘  └──────────────────┘  └──────────────┘
         │                     │
         └─────────┬───────────┘
                   ▼
         ┌──────────────────┐
         │   External Libs  │
         │                  │
         │ • st7789 (TFT)   │
         │ • sht30 (Sensor) │
         │ • rotary_encoder │
         └──────────────────┘
```

## Data Flow

### Sensor Reading Flow
```
Sensor (SHT30)
      │
      ├─→ read_sensor_data()  ← Apply calibration offsets
      │                         (from menu_state)
      ▼
  Main Loop
      │
      ├─→ update_temperature_display()  ← Only if changed ≥0.1°C
      ├─→ update_humidity_display()     ← Only if changed ≥0.1%
      └─→ update_status_bar()           ← Sensor status
```

### Menu Navigation Flow
```
Rotary Encoder
      │
      ├─→ ISR generates events
      │   (in rotary_encoder library)
      ▼
Event Queue
      │
      ├─→ handle_encoder_events()
      │
      ▼
menu_handle_encoder_event()
      │
      ├─→ Navigation mode:
      │   • Rotate: Change selection
      │   • Press: Select item
      │   • Long press: Go back
      │
      └─→ Edit mode:
          • Rotate: Adjust value
          • Press: Save & exit
          • Long press: Cancel
```

## File Responsibilities

### config.h (Configuration Layer)
```
┌────────────────────────────────────┐
│ ROLE: Single source of truth       │
├────────────────────────────────────┤
│ • Hardware pin assignments         │
│ • Color palette (16 colors)        │
│ • Timing constants                 │
│ • Setting limits & steps           │
│ • No functions, only #defines      │
└────────────────────────────────────┘
```

### display_utils.c (Rendering Layer)
```
┌────────────────────────────────────┐
│ ROLE: All visual rendering         │
├────────────────────────────────────┤
│ • Draws text, numbers, icons       │
│ • Manages display layout           │
│ • Tracks previous values           │
│ • Smart threshold-based updates    │
│ • NO business logic                │
└────────────────────────────────────┘
```

### menu_system.c (Interaction Layer)
```
┌────────────────────────────────────┐
│ ROLE: User interaction & settings  │
├────────────────────────────────────┤
│ • Menu state machine               │
│ • Navigation logic                 │
│ • Settings management              │
│ • Encoder event processing         │
│ • Edit mode handling               │
│ • NO hardware I/O                  │
└────────────────────────────────────┘
```

### main.c (Application Layer)
```
┌────────────────────────────────────┐
│ ROLE: High-level coordination      │
├────────────────────────────────────┤
│ • Initialize all subsystems        │
│ • Coordinate data flow             │
│ • Read sensors                     │
│ • Update display                   │
│ • Handle menu overlay              │
│ • Main event loop                  │
└────────────────────────────────────┘
```

## State Management

### Display State (display_utils.c)
```c
static float prev_temperature = -999.0;   // Force first update
static float prev_humidity = -999.0;
static bool prev_sensor_ok = false;
static uint32_t prev_read_count = 0;
static uint32_t prev_error_count = 0;
```
**Purpose**: Avoid unnecessary screen updates

### Menu State (menu_system.c)
```c
static menu_state_t menu = {
    .current_page = MENU_MAIN,
    .selected_item = 0,
    .in_edit_mode = false,
    .temp_offset = 0.0,
    .humidity_offset = 0.0,
    .display_brightness = 80,
    // ... more settings
};
```
**Purpose**: Track navigation and user settings

## Performance Characteristics

### Update Frequencies
```
┌─────────────────────┬──────────┬─────────────────┐
│ Component           │ Interval │ Condition       │
├─────────────────────┼──────────┼─────────────────┤
│ Sensor reading      │ 2000 ms  │ Always          │
│ Menu updates        │ 20 ms    │ When menu shown │
│ Temperature display │ Variable │ Change ≥ 0.1°C │
│ Humidity display    │ Variable │ Change ≥ 0.1%  │
│ Status bar          │ Variable │ State changes   │
│ Trend indicator     │ 10 sec   │ Animation only  │
└─────────────────────┴──────────┴─────────────────┘
```

### Memory Footprint
```
┌─────────────────────┬──────────┬────────────────┐
│ Component           │ Type     │ Size           │
├─────────────────────┼──────────┼────────────────┤
│ Menu state          │ Static   │ ~100 bytes     │
│ Display prev values │ Static   │ ~20 bytes      │
│ Encoder queue       │ Dynamic  │ ~200 bytes     │
│ TFT device struct   │ Stack    │ ~50 bytes      │
│ Sensor handle       │ Stack    │ ~20 bytes      │
└─────────────────────┴──────────┴────────────────┘
Total: ~400 bytes (very efficient!)
```

## API Boundaries

### Public APIs (Clean Interfaces)

#### display_utils.h
```c
// High-level display management
void init_weather_display(TFT_t *dev);
void update_temperature_display(TFT_t *dev, float temperature);
void update_humidity_display(TFT_t *dev, float humidity);
void update_status_bar(TFT_t *dev, bool sensor_ok, ...);

// Low-level drawing primitives
void draw_simple_text(TFT_t *dev, ...);
void draw_large_number(TFT_t *dev, ...);
void draw_temp_icon(TFT_t *dev, ...);
```

#### menu_system.h
```c
// System management
void menu_system_init(void);
menu_state_t* menu_get_state(void);

// Display management
void menu_draw_overlay(TFT_t *dev);

// Event handling
void menu_handle_encoder_event(TFT_t *dev, int event, ...);

// Navigation
void menu_navigate_to_page(menu_page_t page);
```

## Extension Points

### Adding a New Display Element
```
1. Add constants to config.h (if needed)
2. Declare function in display_utils.h
3. Implement in display_utils.c
4. Call from main.c
```

### Adding a New Menu Page
```
1. Add enum value in menu_system.h
2. Add page definition in menu_pages[] array
3. Add navigation logic in menu_handle_selection()
4. Add rendering logic in menu_draw_item() (if needed)
```

### Adding a New Setting
```
1. Add limits to config.h
2. Add field to menu_state_t struct
3. Add adjustment logic to menu_adjust_setting()
4. Add display logic to menu_draw_setting_value()
5. Use in main.c application logic
```

## Design Patterns Used

### 1. **Separation of Concerns**
Each module has distinct responsibility

### 2. **State Machine**
Menu navigation implemented as state machine

### 3. **Threshold-Based Updates**
Display only updates on significant changes

### 4. **Static Singleton**
Menu state managed as static singleton

### 5. **Partial Rendering**
Menu uses dirty region tracking

### 6. **Encapsulation**
Internal state hidden, clean APIs exposed

## Build System

### CMakeLists.txt
```cmake
idf_component_register(
    SRCS 
        "main.c"           # Application logic
        "display_utils.c"  # Display rendering
        "menu_system.c"    # Menu navigation
    INCLUDE_DIRS "."
    REQUIRES 
        st7789             # TFT driver
        sht30              # Sensor driver
        rotary_encoder     # Input device
)
```

## Summary

This architecture provides:
- ✅ **Clear boundaries** between modules
- ✅ **Low coupling** between components
- ✅ **High cohesion** within modules
- ✅ **Easy testing** of individual parts
- ✅ **Simple extension** for new features
- ✅ **Professional structure** following best practices

**Result**: Maintainable, scalable, production-ready code! 🎉
