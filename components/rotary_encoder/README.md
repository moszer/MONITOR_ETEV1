# Rotary Encoder Component

A comprehensive ESP-IDF component for handling rotary encoders with push button functionality.

## Features

- **Quadrature Decoding**: Accurate position tracking using Gray code state machine
- **Button Support**: Built-in push button handling with press/release/long-press events
- **Event System**: Queue-based event notification system
- **Interrupt Driven**: Efficient ISR-based implementation
- **Configurable**: Half-step mode, long press timing, custom event queues
- **Debounced**: Hardware and software debouncing for reliable operation

## Hardware Connection

```
Rotary Encoder    ESP32-C3/C6
┌─────────────┐   ┌──────────┐
│ CLK (A)     │──→│ GPIO_X   │
│ DT  (B)     │──→│ GPIO_Y   │  
│ SW  (Button)│──→│ GPIO_Z   │
│ VCC         │──→│ 3.3V     │
│ GND         │──→│ GND      │
└─────────────┘   └──────────┘
```

## API Usage

### Basic Initialization

```c
#include "rotary_encoder.h"

// Create event queue (optional)
QueueHandle_t encoder_queue = xQueueCreate(10, sizeof(rotary_encoder_event_t));

// Configure encoder
rotary_encoder_config_t config = {
    .clk_pin = GPIO_NUM_5,
    .dt_pin = GPIO_NUM_6,
    .sw_pin = GPIO_NUM_7,
    .enable_half_steps = false,
    .long_press_ms = 1000,  // 1 second long press
    .event_queue = encoder_queue
};

// Initialize encoder
rotary_encoder_handle_t encoder;
esp_err_t ret = rotary_encoder_init(&encoder, &config);
if (ret != ESP_OK) {
    ESP_LOGE("APP", "Failed to initialize encoder: %s", esp_err_to_name(ret));
}
```

### Reading Position

```c
// Get current position
int32_t position = rotary_encoder_get_position(&encoder);
ESP_LOGI("APP", "Encoder position: %ld", position);

// Reset position to zero
rotary_encoder_reset_position(&encoder);

// Set specific position
rotary_encoder_set_position(&encoder, 100);
```

### Button Handling

```c
// Check if button is currently pressed
if (rotary_encoder_is_button_pressed(&encoder)) {
    ESP_LOGI("APP", "Button is pressed");
}
```

### Event-Based Handling

```c
void encoder_task(void *pvParameters) {
    rotary_encoder_event_t event;
    
    while (1) {
        // Wait for events (blocking)
        if (rotary_encoder_wait_event(&encoder, &event, portMAX_DELAY) == ESP_OK) {
            switch (event) {
                case ROTARY_ENCODER_EVENT_CLOCKWISE:
                    ESP_LOGI("APP", "Rotated clockwise");
                    break;
                    
                case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                    ESP_LOGI("APP", "Rotated counter-clockwise");
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_PRESSED:
                    ESP_LOGI("APP", "Button pressed");
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                    ESP_LOGI("APP", "Button released");
                    break;
                    
                case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                    ESP_LOGI("APP", "Button long pressed");
                    break;
            }
        }
    }
}

// Create task to handle events
xTaskCreate(encoder_task, "encoder_task", 2048, NULL, 5, NULL);
```

### Non-Blocking Event Check

```c
rotary_encoder_event_t event;
if (rotary_encoder_get_event(&encoder, &event) == ESP_OK) {
    // Handle event
    ESP_LOGI("APP", "Got event: %d", event);
}
```

## Configuration Options

### Half-Step Mode
- `enable_half_steps = true`: Higher resolution, 4 steps per detent
- `enable_half_steps = false`: Standard resolution, 1 step per detent

### Long Press Detection
- `long_press_ms = 0`: Disable long press detection
- `long_press_ms > 0`: Enable with specified threshold in milliseconds

### Event Queue
- `event_queue = NULL`: No event notifications
- `event_queue = queue_handle`: Enable event-based notifications

## Example: Menu Navigation

```c
typedef struct {
    int menu_index;
    int max_items;
} menu_t;

void handle_encoder_events(menu_t *menu) {
    rotary_encoder_event_t event;
    
    if (rotary_encoder_get_event(&encoder, &event) == ESP_OK) {
        switch (event) {
            case ROTARY_ENCODER_EVENT_CLOCKWISE:
                menu->menu_index = (menu->menu_index + 1) % menu->max_items;
                update_display(menu);
                break;
                
            case ROTARY_ENCODER_EVENT_COUNTER_CLOCKWISE:
                menu->menu_index = (menu->menu_index - 1 + menu->max_items) % menu->max_items;
                update_display(menu);
                break;
                
            case ROTARY_ENCODER_EVENT_BUTTON_RELEASED:
                select_menu_item(menu->menu_index);
                break;
                
            case ROTARY_ENCODER_EVENT_BUTTON_LONG_PRESS:
                exit_menu();
                break;
        }
    }
}
```

## Troubleshooting

### Encoder Not Responding
- Check wiring connections
- Verify GPIO pins are not used by other components
- Ensure pull-up resistors are enabled (done automatically)

### Missed Steps
- Enable half-step mode for better resolution
- Check for electrical noise on encoder lines
- Verify encoder mechanical quality

### Button Issues
- Check if button is active-low (most common)
- Adjust long press timing if needed
- Verify SW pin connection

### Performance Issues
- Use event queue instead of polling
- Process events in separate task
- Avoid blocking operations in event handlers

## Technical Details

- **Interrupt Driven**: Uses GPIO interrupts for immediate response
- **Gray Code Decoding**: Proper quadrature decoding with state machine
- **Debouncing**: Built-in debouncing for reliable operation
- **Thread Safe**: ISR-safe implementation with FreeRTOS queues
- **Memory Efficient**: Minimal RAM usage with static state machine

## Dependencies

- ESP-IDF driver component
- FreeRTOS (included in ESP-IDF)
- GPIO driver
- Timer driver (for timestamps)
