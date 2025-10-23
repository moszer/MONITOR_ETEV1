#include "display_utils.h"
#include "config.h"
#include "fontx.h"
#include "ete_logo.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Font handles
static FontxFile fx16[2];
static FontxFile fx24[2];
static bool fonts_initialized = false;

// Static variables for tracking previous values to avoid unnecessary redraws
static float prev_temperature = -999.0;
static float prev_humidity = -999.0;
static bool prev_sensor_ok = false;
static uint32_t prev_read_count = 0;
static uint32_t prev_error_count = 0;

// Initialize fonts
void init_fonts(void) {
    if (!fonts_initialized) {
        InitFontx(fx16, "/spiffs/ILGH16XB.FNT", "");
        InitFontx(fx24, "/spiffs/ILGH24XB.FNT", "");
        fonts_initialized = true;
    }
}

// Cyberpunk color palette
#define CYBER_CYAN      rgb565(0, 255, 255)
#define CYBER_MAGENTA   rgb565(255, 0, 255)
#define CYBER_YELLOW    rgb565(255, 255, 0)
#define CYBER_RED       rgb565(255, 50, 50)
#define CYBER_GREEN     rgb565(0, 255, 100)
#define CYBER_BLUE      rgb565(0, 150, 255)
#define CYBER_DARK      rgb565(10, 10, 30)
#define CYBER_GRID      rgb565(0, 100, 150)

// Static variable to track boot log lines
static int boot_log_line = 0;

/**
 * @brief Show ETE logo splash screen - OPTIMIZED with bulk transfer (240x240)
 */
void show_logo_splash(TFT_t *dev, uint32_t duration_ms) {
    // Logo is 240x240 - full screen, no background needed
    // OPTIMIZED: Use bulk transfer for maximum speed
    // Draw logo line by line using lcdDrawMultiPixels
    
    for (int y = 0; y < ETE_LOGO_HEIGHT; y++) {
        // Get pointer to this line's data
        const uint16_t* line_data = &ete_logo_data[y * ETE_LOGO_WIDTH];
        
        // Draw entire line at once (MUCH faster than pixel-by-pixel)
        // lcdDrawMultiPixels signature: (dev, x, y, size, colors)
        lcdDrawMultiPixels(dev, 0, y, ETE_LOGO_WIDTH, (uint16_t*)line_data);
    }
    
    // Hold the logo on screen
    vTaskDelay(pdMS_TO_TICKS(duration_ms));
}

/**
 * @brief Initialize cyberpunk-style boot screen
 */
void init_boot_screen(TFT_t *dev) {
    // Fill with dark cyberpunk background
    lcdFillScreen(dev, CYBER_DARK);
    
    // Draw glitch-style header with multiple colors
    const char* title = "MONITOR_ETEV1";
    draw_simple_text(dev, 60, 10, title, CYBER_CYAN, 0xFFFF);
    draw_simple_text(dev, 61, 10, title, CYBER_MAGENTA, 0xFFFF); // Glitch offset
    
    // Draw version/subtitle
    draw_simple_text(dev, 50, 25, "ESP32-C6 WEATHER STATION", CYBER_YELLOW, 0xFFFF);
    
    // Draw decorative lines (cyberpunk grid)
    for (int i = 0; i < 240; i += 20) {
        lcdDrawPixel(dev, i, 40, CYBER_GRID);
        lcdDrawPixel(dev, i+1, 40, CYBER_GRID);
    }
    lcdDrawLine(dev, 0, 41, 239, 41, CYBER_CYAN);
    
    // Draw "INITIALIZING..." with brackets
    draw_simple_text(dev, 50, 50, "[ INITIALIZING... ]", CYBER_GREEN, 0xFFFF);
    
    // Draw decorative corner brackets
    lcdDrawLine(dev, 5, 5, 15, 5, CYBER_CYAN);
    lcdDrawLine(dev, 5, 5, 5, 15, CYBER_CYAN);
    lcdDrawLine(dev, 224, 5, 234, 5, CYBER_CYAN);
    lcdDrawLine(dev, 234, 5, 234, 15, CYBER_CYAN);
    lcdDrawLine(dev, 5, 224, 15, 224, CYBER_CYAN);
    lcdDrawLine(dev, 5, 224, 5, 234, CYBER_CYAN);
    lcdDrawLine(dev, 224, 224, 234, 224, CYBER_CYAN);
    lcdDrawLine(dev, 234, 224, 234, 234, CYBER_CYAN);
    
    boot_log_line = 0;
}

/**
 * @brief Draw cyberpunk-style boot log message
 */
void draw_boot_log(TFT_t *dev, const char* message, int line_number, bool is_error) {
    // Calculate Y position (start at y=70, 15 pixels per line)
    int y = 70 + (line_number % 11) * 15;
    
    // Scroll effect: if we're past line 10, clear the oldest line
    if (line_number > 10) {
        lcdDrawFillRect(dev, 10, 70, 229, 84, CYBER_DARK);
    }
    
    // Choose color based on message type
    uint16_t color = is_error ? CYBER_RED : CYBER_CYAN;
    
    // Draw prefix with brackets
    char prefix[8];
    snprintf(prefix, sizeof(prefix), "[%02d]", line_number);
    draw_simple_text(dev, 10, y, prefix, CYBER_YELLOW, 0xFFFF);
    
    // Draw the message (truncate if too long)
    char truncated[30];
    snprintf(truncated, sizeof(truncated), "%.26s", message);
    draw_simple_text(dev, 40, y, truncated, color, 0xFFFF);
    
    // Draw animated cursor/indicator
    if (!is_error) {
        lcdDrawFillRect(dev, 5, y, 7, y+10, CYBER_GREEN);
    } else {
        // Blinking error indicator
        lcdDrawFillRect(dev, 5, y, 7, y+10, CYBER_RED);
    }
    
    boot_log_line++;
}

// Beautiful 7-segment digital font (8x12 pixels per character)
static void draw_segment_char(TFT_t *dev, uint16_t x, uint16_t y, char c, uint16_t color) {
    switch (c) {
        case '0':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case '1':
            lcdDrawFillRect(dev, x+3, y, x+5, y+12, color);
            lcdDrawFillRect(dev, x+2, y+1, x+3, y+3, color);
            break;
        case '2':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+5, color);
            lcdDrawFillRect(dev, x+1, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x, y+7, x+2, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case '3':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+5, color);
            lcdDrawFillRect(dev, x+2, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case '4':
            lcdDrawFillRect(dev, x, y, x+2, y+7, color);
            lcdDrawFillRect(dev, x+2, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x+5, y, x+7, y+12, color);
            break;
        case '5':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+5, color);
            lcdDrawFillRect(dev, x+1, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case '6':
            lcdDrawFillRect(dev, x+2, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
            lcdDrawFillRect(dev, x+2, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case '7':
            lcdDrawFillRect(dev, x, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x+5, y+2, x+7, y+12, color);
            break;
        case '8':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+5, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+5, color);
            lcdDrawFillRect(dev, x+1, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x, y+7, x+2, y+10, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case '9':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+5, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+10, color);
            lcdDrawFillRect(dev, x+2, y+5, x+7, y+7, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case 'A': case 'a':
            lcdDrawFillRect(dev, x+2, y, x+6, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+12, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+12, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            break;
        case 'B': case 'b':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y, x+6, y+2, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+5, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+10, color);
            lcdDrawFillRect(dev, x+2, y+10, x+6, y+12, color);
            break;
        case 'C': case 'c':
            lcdDrawFillRect(dev, x+2, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
            lcdDrawFillRect(dev, x+2, y+10, x+8, y+12, color);
            break;
        case 'D': case 'd':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y, x+6, y+2, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+10, color);
            lcdDrawFillRect(dev, x+2, y+10, x+6, y+12, color);
            break;
        case 'E': case 'e':
            lcdDrawFillRect(dev, x, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x, y+10, x+8, y+12, color);
            break;
        case 'F': case 'f':
            lcdDrawFillRect(dev, x, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            break;
        case 'G': case 'g':
            lcdDrawFillRect(dev, x+2, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
            lcdDrawFillRect(dev, x+2, y+10, x+8, y+12, color);
            lcdDrawFillRect(dev, x+5, y+6, x+8, y+10, color);
            lcdDrawFillRect(dev, x+5, y+5, x+8, y+7, color);
            break;
        case 'H': case 'h':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+12, color);
            break;
        case 'I': case 'i':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x+3, y+2, x+5, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case 'L': case 'l':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y+10, x+8, y+12, color);
            break;
        case 'M': case 'm':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y, x+4, y+4, color);
            lcdDrawFillRect(dev, x+4, y, x+6, y+4, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+12, color);
            break;
        case 'N': case 'n':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+12, color);
            break;
        case 'O': case 'o':
            lcdDrawFillRect(dev, x+2, y, x+6, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+10, color);
            lcdDrawFillRect(dev, x+2, y+10, x+6, y+12, color);
            break;
        case 'P': case 'p':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+6, color);
            lcdDrawFillRect(dev, x+2, y+5, x+7, y+7, color);
            break;
        case 'R': case 'r':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+2, y, x+6, y+2, color);
            lcdDrawFillRect(dev, x+6, y+2, x+8, y+6, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x+5, y+7, x+8, y+12, color);
            break;
        case 'S': case 's':
            lcdDrawFillRect(dev, x+1, y, x+7, y+2, color);
            lcdDrawFillRect(dev, x, y+2, x+2, y+5, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+10, color);
            lcdDrawFillRect(dev, x+1, y+10, x+7, y+12, color);
            break;
        case 'T': case 't':
            lcdDrawFillRect(dev, x, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x+3, y+2, x+5, y+12, color);
            break;
        case 'U': case 'u':
            lcdDrawFillRect(dev, x, y, x+2, y+10, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+10, color);
            lcdDrawFillRect(dev, x+2, y+10, x+6, y+12, color);
            break;
        case 'V': case 'v':
            lcdDrawFillRect(dev, x, y, x+2, y+9, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+9, color);
            lcdDrawFillRect(dev, x+2, y+9, x+6, y+12, color);
            break;
        case 'W': case 'w':
            lcdDrawFillRect(dev, x, y, x+2, y+12, color);
            lcdDrawFillRect(dev, x+3, y+6, x+5, y+12, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+12, color);
            break;
        case 'X': case 'x':
            lcdDrawFillRect(dev, x, y, x+2, y+5, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+5, color);
            lcdDrawFillRect(dev, x+3, y+5, x+5, y+7, color);
            lcdDrawFillRect(dev, x, y+7, x+2, y+12, color);
            lcdDrawFillRect(dev, x+6, y+7, x+8, y+12, color);
            break;
        case 'Y': case 'y':
            lcdDrawFillRect(dev, x, y, x+2, y+6, color);
            lcdDrawFillRect(dev, x+6, y, x+8, y+6, color);
            lcdDrawFillRect(dev, x+2, y+5, x+6, y+7, color);
            lcdDrawFillRect(dev, x+3, y+7, x+5, y+12, color);
            break;
        case 'Z': case 'z':
            lcdDrawFillRect(dev, x, y, x+8, y+2, color);
            lcdDrawFillRect(dev, x+5, y+2, x+8, y+5, color);
            lcdDrawFillRect(dev, x+3, y+5, x+5, y+7, color);
            lcdDrawFillRect(dev, x, y+7, x+3, y+10, color);
            lcdDrawFillRect(dev, x, y+10, x+8, y+12, color);
            break;
        case ' ':
            break;
        case ':':
            lcdDrawFillRect(dev, x+3, y+3, x+5, y+5, color);
            lcdDrawFillRect(dev, x+3, y+7, x+5, y+9, color);
            break;
        case '.':
            lcdDrawFillRect(dev, x+3, y+10, x+5, y+12, color);
            break;
        case '%':
            lcdDrawFillRect(dev, x+1, y+1, x+3, y+3, color);
            lcdDrawFillRect(dev, x+2, y+4, x+6, y+5, color);
            lcdDrawFillRect(dev, x+5, y+9, x+7, y+11, color);
            break;
        case '-':
            lcdDrawFillRect(dev, x+1, y+5, x+7, y+7, color);
            break;
        case '+':
            lcdDrawFillRect(dev, x+3, y+3, x+5, y+9, color);
            lcdDrawFillRect(dev, x+1, y+5, x+7, y+7, color);
            break;
        case '=':
            lcdDrawFillRect(dev, x+1, y+4, x+7, y+5, color);
            lcdDrawFillRect(dev, x+1, y+7, x+7, y+8, color);
            break;
        case '/':
            lcdDrawLine(dev, x+1, y+10, x+6, y+1, color);
            break;
        case '(':
            lcdDrawFillRect(dev, x+4, y+1, x+5, y+11, color);
            lcdDrawFillRect(dev, x+2, y+3, x+4, y+4, color);
            lcdDrawFillRect(dev, x+2, y+8, x+4, y+9, color);
            break;
        case ')':
            lcdDrawFillRect(dev, x+3, y+1, x+4, y+11, color);
            lcdDrawFillRect(dev, x+4, y+3, x+6, y+4, color);
            lcdDrawFillRect(dev, x+4, y+8, x+6, y+9, color);
            break;
        case '<':
            lcdDrawLine(dev, x+5, y+3, x+2, y+6, color);
            lcdDrawLine(dev, x+2, y+6, x+5, y+9, color);
            break;
        case '>':
            lcdDrawLine(dev, x+2, y+3, x+5, y+6, color);
            lcdDrawLine(dev, x+5, y+6, x+2, y+9, color);
            break;
        default:
            lcdDrawFillRect(dev, x+3, y+10, x+5, y+12, color);
            break;
    }
}

// Beautiful segment font text rendering
// bg_color: 0xFFFF = no clear, any other = clear with that color (including BLACK/0x0000)
void draw_simple_text(TFT_t *dev, uint16_t x, uint16_t y, const char* text, uint16_t color, uint16_t bg_color) {
    // Clear background area first if needed (0xFFFF means "no clear")
    if (bg_color != 0xFFFF) {
        int text_len = strlen(text);
        int clear_width = text_len * 9 + 4;
        lcdDrawFillRect(dev, x, y, x + clear_width, y + 13, bg_color);
    }
    
    // Draw each character using beautiful 7-segment font
    uint16_t current_x = x;
    for (int i = 0; text[i] != '\0'; i++) {
        draw_segment_char(dev, current_x, y, text[i], color);
        current_x += 9; // 8px width + 1px spacing
    }
}

// Legacy character rendering (kept for reference but not used)
void draw_simple_text_legacy(TFT_t *dev, uint16_t x, uint16_t y, const char* text, uint16_t color, uint16_t bg_color) {
    // Clear background area first if needed
    if (bg_color != 0) {
        int text_len = strlen(text);
        lcdDrawFillRect(dev, x, y, x + text_len * 6, y + 7, bg_color);
    }
    
    // Use simple block characters for speed - much faster than pixel-by-pixel
    int char_x = x;
    for (int i = 0; text[i] != '\0' && char_x < 230; i++) {
        char c = text[i];
        
        // Draw simplified characters using rectangles for speed
        switch (c) {
            case 'A': case 'a':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case 'B': case 'b':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                lcdDrawFillRect(dev, char_x+3, y+4, char_x+4, y+5, color);
                break;
            case 'C': case 'c':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case 'D': case 'd':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                break;
            case 'E': case 'e':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                break;
            case 'F': case 'f':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case 'G': case 'g':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+3, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+2, y+3, char_x+4, y+4, color);
                break;
            case 'H': case 'h':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case 'I': case 'i':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+2, char_x+3, y+5, color);
                break;
            case 'J': case 'j':
                lcdDrawFillRect(dev, char_x+2, y+1, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+2, y+6, color);
                lcdDrawPixel(dev, char_x, y+4, color);
                break;
            case 'K': case 'k':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawPixel(dev, char_x+3, y+1, color);
                lcdDrawPixel(dev, char_x+2, y+2, color);
                lcdDrawPixel(dev, char_x+1, y+3, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                lcdDrawPixel(dev, char_x+3, y+5, color);
                break;
            case 'L': case 'l':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                break;
            case 'Q': case 'q':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawPixel(dev, char_x+3, y+5, color);
                break;
            case 'M': case 'm':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+2, color);
                break;
            case 'N': case 'n':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                break;
            case 'O': case 'o':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case 'P': case 'p':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                break;
            case 'R': case 'r':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+2, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                lcdDrawPixel(dev, char_x+3, y+5, color);
                break;
            case 'S': case 's':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+3, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+4, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x, y+5, char_x+3, y+6, color);
                break;
            case 'T': case 't':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+2, char_x+3, y+6, color);
                break;
            case 'U': case 'u':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case 'V': case 'v':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+4, char_x+3, y+6, color);
                break;
            case 'W': case 'w':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                break;
            case 'X': case 'x':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+2, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+2, color);
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                lcdDrawPixel(dev, char_x+1, y+4, color);
                lcdDrawFillRect(dev, char_x, y+5, char_x+1, y+6, color);
                lcdDrawFillRect(dev, char_x+3, y+5, char_x+4, y+6, color);
                break;
            case 'Y': case 'y':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+2, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+2, color);
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+6, color);
                break;
            case 'Z': case 'z':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                lcdDrawFillRect(dev, char_x, y+5, char_x+4, y+6, color);
                break;
            case '0':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case '1':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+6, color);
                lcdDrawPixel(dev, char_x, y+2, color);
                break;
            case '2':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+3, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x, y+4, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+4, y+6, color);
                break;
            case '3':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case '4':
                lcdDrawFillRect(dev, char_x, y+1, char_x+1, y+3, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+4, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+1, char_x+4, y+6, color);
                break;
            case '5':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+3, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+4, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x, y+5, char_x+3, y+6, color);
                break;
            case '6':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+3, y+4, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case '7':
                lcdDrawFillRect(dev, char_x, y+1, char_x+4, y+2, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+4, color);
                lcdDrawFillRect(dev, char_x+2, y+4, char_x+3, y+6, color);
                break;
            case '8':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+5, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case '9':
                lcdDrawFillRect(dev, char_x+1, y+1, char_x+3, y+2, color);
                lcdDrawFillRect(dev, char_x, y+2, char_x+1, y+3, color);
                lcdDrawFillRect(dev, char_x+3, y+2, char_x+4, y+5, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+3, y+6, color);
                break;
            case '.':
                lcdDrawFillRect(dev, char_x+1, y+5, char_x+2, y+6, color);
                break;
            case ':':
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+1, y+4, color);
                break;
            case '/':
                lcdDrawPixel(dev, char_x+3, y+1, color);
                lcdDrawPixel(dev, char_x+2, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                lcdDrawPixel(dev, char_x+1, y+4, color);
                lcdDrawPixel(dev, char_x, y+5, color);
                break;
            case '+':
                lcdDrawFillRect(dev, char_x+1, y+2, char_x+3, y+3, color);
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+2, y+5, color);
                break;
            case '<':
                lcdDrawPixel(dev, char_x+2, y+2, color);
                lcdDrawPixel(dev, char_x+1, y+3, color);
                lcdDrawPixel(dev, char_x+2, y+4, color);
                break;
            case '>':
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                lcdDrawPixel(dev, char_x+1, y+4, color);
                break;
            case '%':
                lcdDrawPixel(dev, char_x, y+1, color);
                lcdDrawPixel(dev, char_x+1, y+2, color);
                lcdDrawPixel(dev, char_x+2, y+3, color);
                lcdDrawPixel(dev, char_x+3, y+4, color);
                lcdDrawPixel(dev, char_x+3, y+1, color);
                lcdDrawPixel(dev, char_x, y+5, color);
                break;
            case '-':
                lcdDrawFillRect(dev, char_x+1, y+3, char_x+3, y+4, color);
                break;
            case ' ':
            default:
                // Space - do nothing
                break;
        }
        char_x += 6; // 5 pixels + 1 space
    }
}

// Enhanced 7-segment display for better readability
void draw_7segment_digit(TFT_t *dev, uint16_t x, uint16_t y, uint8_t digit, uint16_t color) {
    // Segment positions for a 16x24 digit
    uint16_t seg_width = 2;
    (void)seg_width; // Suppress unused warning
    
    // Clear digit area with slight padding
    lcdDrawFillRect(dev, x-1, y-1, x+17, y+25, BLACK);
    
    // Define segments: a=top, b=top-right, c=bottom-right, d=bottom, e=bottom-left, f=top-left, g=middle
    bool segments[10][7] = {
        {1,1,1,1,1,1,0}, // 0
        {0,1,1,0,0,0,0}, // 1
        {1,1,0,1,1,0,1}, // 2
        {1,1,1,1,0,0,1}, // 3
        {0,1,1,0,0,1,1}, // 4
        {1,0,1,1,0,1,1}, // 5
        {1,0,1,1,1,1,1}, // 6
        {1,1,1,0,0,0,0}, // 7
        {1,1,1,1,1,1,1}, // 8
        {1,1,1,1,0,1,1}  // 9
    };
    
    if (digit > 9) return;
    
    // Draw segments
    if (segments[digit][0]) // top (a)
        lcdDrawFillRect(dev, x+2, y, x+14, y+seg_width, color);
    if (segments[digit][1]) // top-right (b)
        lcdDrawFillRect(dev, x+14, y+2, x+16, y+10, color);
    if (segments[digit][2]) // bottom-right (c)
        lcdDrawFillRect(dev, x+14, y+14, x+16, y+22, color);
    if (segments[digit][3]) // bottom (d)
        lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);
    if (segments[digit][4]) // bottom-left (e)
        lcdDrawFillRect(dev, x, y+14, x+2, y+22, color);
    if (segments[digit][5]) // top-left (f)
        lcdDrawFillRect(dev, x, y+2, x+2, y+10, color);
    if (segments[digit][6]) // middle (g)
        lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);
}

void draw_large_number(TFT_t *dev, uint16_t x, uint16_t y, float number, uint16_t color) {
    char str[10];
    snprintf(str, sizeof(str), "%.1f", number);
    
    uint16_t pos_x = x;
    for (int i = 0; str[i] != '\0' && pos_x < (x + 120); i++) {
        if (str[i] >= '0' && str[i] <= '9') {
            draw_7segment_digit(dev, pos_x, y, str[i] - '0', color);
            pos_x += 20;
        } else if (str[i] == '.') {
            lcdDrawFillRect(dev, pos_x + 2, y + 20, pos_x + 5, y + 23, color);
            pos_x += 8;
        }
    }
}

// Draw temperature icon
void draw_temp_icon(TFT_t *dev, uint16_t x, uint16_t y, uint16_t color) {
    // Thermometer bulb
    lcdDrawFillCircle(dev, x+6, y+20, 4, color);
    // Thermometer tube
    lcdDrawFillRect(dev, x+4, y+5, x+8, y+18, color);
    // Temperature marks
    lcdDrawFillRect(dev, x+9, y+8, x+12, y+9, color);
    lcdDrawFillRect(dev, x+9, y+12, x+12, y+13, color);
    lcdDrawFillRect(dev, x+9, y+16, x+12, y+17, color);
}

// Draw humidity icon
void draw_humidity_icon(TFT_t *dev, uint16_t x, uint16_t y, uint16_t color) {
    // Water drop shape
    lcdDrawFillCircle(dev, x+6, y+15, 5, color);
    lcdDrawFillRect(dev, x+4, y+10, x+8, y+15, color);
    lcdDrawFillRect(dev, x+5, y+8, x+7, y+12, color);
    lcdDrawPixel(dev, x+6, y+6, color);
    
    // Highlight
    lcdDrawPixel(dev, x+4, y+13, WHITE);
    lcdDrawPixel(dev, x+4, y+14, WHITE);
}

// Draw connection status icon
void draw_wifi_icon(TFT_t *dev, uint16_t x, uint16_t y, bool connected, uint16_t color) {
    if (connected) {
        // Connected - solid bars
        lcdDrawFillRect(dev, x, y+8, x+2, y+10, color);
        lcdDrawFillRect(dev, x+3, y+6, x+5, y+10, color);
        lcdDrawFillRect(dev, x+6, y+4, x+8, y+10, color);
        lcdDrawFillRect(dev, x+9, y+2, x+11, y+10, color);
    } else {
        // Disconnected - outline bars
        lcdDrawRect(dev, x, y+8, x+2, y+10, color);
        lcdDrawRect(dev, x+3, y+6, x+5, y+10, color);
        lcdDrawRect(dev, x+6, y+4, x+8, y+10, color);
        lcdDrawRect(dev, x+9, y+2, x+11, y+10, color);
    }
}

// Initialize the weather station display layout (OPTIMIZED - 240x240)
void init_weather_display(TFT_t *dev) {
    // Note: Background and title bar already drawn by page_manager_init_display()
    // Only draw weather-specific cards here
    
    // Temperature card with gradient background (compact for 240x240)
    draw_card(dev, 10, 45, 220, 55, CARD_BG, ACCENT_PRIMARY);
    draw_gradient_v(dev, 11, 46, 229, 48, ACCENT_PRIMARY, CARD_BG);
    
    // Humidity card with gradient background (compact for 240x240)
    draw_card(dev, 10, 110, 220, 55, CARD_BG, rgb565(100, 200, 255));
    draw_gradient_v(dev, 11, 111, 229, 113, rgb565(100, 200, 255), CARD_BG);
    
    // Status bar with modern design (compact for 240x240)
    lcdDrawFillRect(dev, 10, 175, 230, 200, rgb565(30, 35, 45));
    lcdDrawRect(dev, 10, 175, 230, 200, BORDER_BRIGHT);
    lcdDrawFillRect(dev, 11, 176, 229, 177, ACCENT_GLOW); // Top accent
}

// Update temperature display (240x240 optimized)
void update_temperature_display(TFT_t *dev, float temperature) {
    // Only update temperature if it changed significantly (0.1°C threshold)
    if (fabs(temperature - prev_temperature) >= 0.1) {
        // Clear only temperature number area
        lcdDrawFillRect(dev, 45, 50, 225, 95, CARD_BG);
        
        // Draw enhanced temperature icon with dynamic color
        draw_temp_icon_enhanced(dev, 15, 52, temperature);
        
        // Draw temperature value with dynamic color
        uint16_t temp_color = get_temperature_color(temperature);
        draw_large_number(dev, 50, 58, temperature, temp_color);
        
        // Draw °C symbol (smaller)
        lcdDrawFillCircle(dev, 165, 63, 2, TEXT_SECONDARY);
        lcdDrawFillRect(dev, 173, 58, 185, 60, TEXT_SECONDARY);
        lcdDrawFillRect(dev, 173, 73, 185, 75, TEXT_SECONDARY);
        lcdDrawFillRect(dev, 173, 60, 175, 73, TEXT_SECONDARY);
        
        // Add temperature label (smaller)
        draw_simple_text(dev, 15, 87, "TEMP", TEXT_DIM, CARD_BG);
        
        prev_temperature = temperature;
    }
}

// Update humidity display (240x240 optimized)
void update_humidity_display(TFT_t *dev, float humidity) {
    // Only update humidity if it changed significantly (0.1% threshold)
    if (fabs(humidity - prev_humidity) >= 0.1) {
        // Clear only humidity number area
        lcdDrawFillRect(dev, 45, 115, 225, 160, CARD_BG);
        
        // Draw enhanced humidity icon with dynamic color
        draw_humidity_icon_enhanced(dev, 15, 117, humidity);
        
        // Draw humidity value with dynamic color
        uint16_t humid_color = get_humidity_color(humidity);
        draw_large_number(dev, 50, 123, humidity, humid_color);
        
        // Draw % symbol (smaller)
        lcdDrawFillCircle(dev, 165, 128, 2, TEXT_SECONDARY);
        lcdDrawFillCircle(dev, 178, 140, 2, TEXT_SECONDARY);
        lcdDrawLine(dev, 168, 131, 175, 137, TEXT_SECONDARY);
        
        // Add humidity label (smaller)
        draw_simple_text(dev, 15, 152, "HUMID", TEXT_DIM, CARD_BG);
        
        prev_humidity = humidity;
    }
}

// Update status bar (240x240 optimized)
void update_status_bar(TFT_t *dev, bool sensor_ok, uint32_t read_count, uint32_t error_count) {
    // Only update status if it changed
    if (sensor_ok != prev_sensor_ok || read_count != prev_read_count || error_count != prev_error_count) {
        // Clear only status area
        lcdDrawFillRect(dev, 15, 180, 225, 195, rgb565(30, 35, 45));
        
        // Enhanced status indicators (compact)
        draw_wifi_icon(dev, 20, 182, sensor_ok, sensor_ok ? GREEN : RED);
        
        // Status dots for read/error counts (fewer dots for space)
        for (int i = 0; i < 4; i++) {
            uint16_t dot_color = (i < (read_count % 8) / 2) ? GREEN : rgb565(50, 50, 50);
            lcdDrawFillCircle(dev, 50 + i*7, 187, 2, dot_color);
        }
        
        for (int i = 0; i < 4; i++) {
            uint16_t dot_color = (i < (error_count % 8) / 2) ? RED : rgb565(50, 50, 50);
            lcdDrawFillCircle(dev, 100 + i*7, 187, 2, dot_color);
        }
        
        prev_sensor_ok = sensor_ok;
        prev_read_count = read_count;
        prev_error_count = error_count;
    }
}

// Draw alarm icon (bell)
void draw_alarm_icon(TFT_t *dev, uint16_t x, uint16_t y, bool enabled, uint16_t color) {
    if (!enabled) {
        color = rgb565(80, 80, 80);  // Dim color when disabled
    }
    
    // Bell body
    lcdDrawLine(dev, x+4, y+2, x+6, y+2, color);
    lcdDrawLine(dev, x+3, y+3, x+7, y+3, color);
    lcdDrawLine(dev, x+2, y+4, x+8, y+4, color);
    lcdDrawLine(dev, x+2, y+5, x+8, y+5, color);
    lcdDrawLine(dev, x+1, y+6, x+9, y+6, color);
    lcdDrawLine(dev, x+1, y+7, x+9, y+7, color);
    
    // Bell bottom
    lcdDrawLine(dev, x+1, y+8, x+9, y+8, color);
    
    // Clapper
    lcdDrawPixel(dev, x+5, y+9, color);
    lcdDrawPixel(dev, x+5, y+10, color);
    
    // Top knob
    lcdDrawPixel(dev, x+5, y, color);
    lcdDrawPixel(dev, x+5, y+1, color);
}

// Draw clock display with time and date
static char prev_time_str[16] = "";
static char prev_date_str[16] = "";
static uint8_t prev_alarm_count = 255;

void draw_clock_display(TFT_t *dev, const char *time_str, const char *date_str, uint8_t alarm_count) {
    // Clock area position (below title bar, above temperature)
    // Note: This function is kept for compatibility but not actively used on weather page
    
    // Only update if time or alarms changed
    bool time_changed = strcmp(time_str, prev_time_str) != 0;
    bool date_changed = strcmp(date_str, prev_date_str) != 0;
    bool alarm_changed = alarm_count != prev_alarm_count;
    
    if (time_changed || date_changed || alarm_changed) {
        // Clear clock area
        lcdDrawFillRect(dev, 15, 235, 225, 280, rgb565(25, 30, 40));
        lcdDrawRect(dev, 15, 235, 225, 280, rgb565(80, 100, 140));
        
        // Draw time (large, centered)
        lcdDrawFillRect(dev, 16, 236, 224, 237, rgb565(80, 100, 140)); // Top accent
        
        // Time string - larger and centered
        uint16_t time_x = 50;
        draw_simple_text(dev, time_x, 245, time_str, rgb565(255, 255, 100), 0xFFFF);
        
        // Date string - smaller, below time
        uint16_t date_x = 60;
        draw_simple_text(dev, date_x, 263, date_str, rgb565(180, 180, 200), 0xFFFF);
        
        // Alarm indicator
        if (alarm_count > 0) {
            draw_alarm_icon(dev, 180, 245, true, rgb565(255, 200, 0));
            char count_str[4];
            snprintf(count_str, sizeof(count_str), "%d", alarm_count);
            draw_simple_text(dev, 195, 248, count_str, rgb565(255, 200, 0), 0xFFFF);
        } else {
            draw_alarm_icon(dev, 180, 245, false, rgb565(80, 80, 80));
        }
        
        // Save previous values
        strncpy(prev_time_str, time_str, sizeof(prev_time_str) - 1);
        strncpy(prev_date_str, date_str, sizeof(prev_date_str) - 1);
        prev_alarm_count = alarm_count;
    }
}

// Clear clock display area (used when switching away from weather page)
void clear_clock_display_area(TFT_t *dev) {
    // Clear the area where clock was previously displayed
    lcdDrawFillRect(dev, 15, 235, 225, 280, BLACK);
}

// 7-segment display font for clock display (16x24 pixels)
void draw_large_digit(TFT_t *dev, uint16_t x, uint16_t y, char digit, uint16_t color) {
    // 7-segment positions (each segment is 2 pixels thick)
    // Segment layout:
    //  AAA
    // F   B
    // F   B
    //  GGG
    // E   C
    // E   C
    //  DDD
    
    switch (digit) {
        case '0':
            // Segments: A, B, C, D, E, F (no G)
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            lcdDrawFillRect(dev, x, y+13, x+2, y+22, color);     // E - Bottom left
            lcdDrawFillRect(dev, x, y+2, x+2, y+11, color);      // F - Top left
            break;
            
        case '1':
            // Segments: B, C
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            break;
            
        case '2':
            // Segments: A, B, G, E, D
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            lcdDrawFillRect(dev, x, y+13, x+2, y+22, color);     // E - Bottom left
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            break;
            
        case '3':
            // Segments: A, B, G, C, D
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            break;
            
        case '4':
            // Segments: F, G, B, C
            lcdDrawFillRect(dev, x, y+2, x+2, y+11, color);      // F - Top left
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            break;
            
        case '5':
            // Segments: A, F, G, C, D
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x, y+2, x+2, y+11, color);      // F - Top left
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            break;
            
        case '6':
            // Segments: A, F, G, E, D, C
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x, y+2, x+2, y+11, color);      // F - Top left
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            lcdDrawFillRect(dev, x, y+13, x+2, y+22, color);     // E - Bottom left
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            break;
            
        case '7':
            // Segments: A, B, C
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            break;
            
        case '8':
            // Segments: A, B, C, D, E, F, G (all segments)
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            lcdDrawFillRect(dev, x, y+13, x+2, y+22, color);     // E - Bottom left
            lcdDrawFillRect(dev, x, y+2, x+2, y+11, color);      // F - Top left
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            break;
            
        case '9':
            // Segments: A, B, C, D, F, G
            lcdDrawFillRect(dev, x+2, y, x+14, y+2, color);      // A - Top
            lcdDrawFillRect(dev, x+14, y+2, x+16, y+11, color);  // B - Top right
            lcdDrawFillRect(dev, x+14, y+13, x+16, y+22, color); // C - Bottom right
            lcdDrawFillRect(dev, x+2, y+22, x+14, y+24, color);  // D - Bottom
            lcdDrawFillRect(dev, x, y+2, x+2, y+11, color);      // F - Top left
            lcdDrawFillRect(dev, x+2, y+11, x+14, y+13, color);  // G - Middle
            break;
            
        case ':':
            // Draw colon as two square dots
            lcdDrawFillRect(dev, x+6, y+6, x+10, y+10, color);   // Top dot
            lcdDrawFillRect(dev, x+6, y+14, x+10, y+18, color);  // Bottom dot
            break;
            
        default:
            // Unknown character - draw nothing
            break;
    }
}

// Draw large time string using custom font
void draw_large_time(TFT_t *dev, uint16_t x, uint16_t y, const char* time_str, uint16_t color) {
    uint16_t current_x = x;
    
    for (int i = 0; time_str[i] != '\0'; i++) {
        draw_large_digit(dev, current_x, y, time_str[i], color);
        
        if (time_str[i] == ':') {
            current_x += 12; // Colon is narrower
        } else {
            current_x += 18; // Regular digit width + spacing
        }
    }
}

// Get width of large time string
uint16_t get_large_time_width(const char* time_str) {
    uint16_t width = 0;
    
    for (int i = 0; time_str[i] != '\0'; i++) {
        if (time_str[i] == ':') {
            width += 12; // Colon width
        } else {
            width += 18; // Digit width + spacing
        }
    }
    
    return width > 0 ? width - 2 : 0; // Remove last spacing
}

// ═══════════════════════════════════════════════════════════════════
// 🎨 BEAUTIFUL VISUAL EFFECTS - Premium UI Elements
// ═══════════════════════════════════════════════════════════════════

// Draw a beautiful card with subtle shadow effect
void draw_card(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
               uint16_t bg_color, uint16_t border_color) {
    // Shadow effect (darker area behind card)
    lcdDrawFillRect(dev, x+2, y+2, x+width+2, y+height+2, rgb565(5, 8, 12));
    
    // Main card background
    lcdDrawFillRect(dev, x, y, x+width, y+height, bg_color);
    
    // Bright top border for depth
    lcdDrawFillRect(dev, x, y, x+width, y+1, border_color);
    
    // Left border
    lcdDrawFillRect(dev, x, y, x+1, y+height, border_color);
    
    // Bottom and right borders (slightly darker)
    uint8_t r = (border_color >> 11) & 0x1F;
    uint8_t g = (border_color >> 5) & 0x3F;
    uint8_t b = border_color & 0x1F;
    uint16_t dark_border = rgb565((r * 7) >> 4, (g * 7) >> 4, (b * 7) >> 4);
    lcdDrawFillRect(dev, x, y+height-1, x+width, y+height, dark_border);
    lcdDrawFillRect(dev, x+width-1, y, x+width, y+height, dark_border);
}

// Draw vertical gradient for smooth color transitions
void draw_gradient_v(TFT_t *dev, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                     uint16_t color_top, uint16_t color_bottom) {
    uint16_t height = y2 - y1;
    if (height == 0) return;
    
    // Extract RGB components
    uint8_t r1 = (color_top >> 11) & 0x1F;
    uint8_t g1 = (color_top >> 5) & 0x3F;
    uint8_t b1 = color_top & 0x1F;
    
    uint8_t r2 = (color_bottom >> 11) & 0x1F;
    uint8_t g2 = (color_bottom >> 5) & 0x3F;
    uint8_t b2 = color_bottom & 0x1F;
    
    // Draw gradient line by line
    for (uint16_t i = 0; i < height; i++) {
        uint8_t r = r1 + ((r2 - r1) * i) / height;
        uint8_t g = g1 + ((g2 - g1) * i) / height;
        uint8_t b = b1 + ((b2 - b1) * i) / height;
        
        uint16_t color = rgb565(r << 3, g << 2, b << 3);
        lcdDrawFillRect(dev, x1, y1 + i, x2, y1 + i + 1, color);
    }
}

// Draw glowing text with halo effect
void draw_glow_text(TFT_t *dev, uint16_t x, uint16_t y, const char* text, 
                    uint16_t color, uint16_t glow_color) {
    // Draw glow layers (dimmed copies offset slightly) - 30% brightness
    uint8_t r = (glow_color >> 11) & 0x1F;
    uint8_t g = (glow_color >> 5) & 0x3F;
    uint8_t b = glow_color & 0x1F;
    uint16_t dim_glow = rgb565((r * 3) >> 4, (g * 3) >> 4, (b * 3) >> 4);
    
    // Outer glow
    draw_simple_text(dev, x-1, y-1, text, dim_glow, 0xFFFF);
    draw_simple_text(dev, x+1, y-1, text, dim_glow, 0xFFFF);
    draw_simple_text(dev, x-1, y+1, text, dim_glow, 0xFFFF);
    draw_simple_text(dev, x+1, y+1, text, dim_glow, 0xFFFF);
    
    // Main text on top
    draw_simple_text(dev, x, y, text, color, 0xFFFF);
}

// ═══════════════════════════════════════════════════════════════════
// 🎨 ENHANCED UI ELEMENTS - Modern Visual Components
// ═══════════════════════════════════════════════════════════════════

// Draw progress bar with gradient fill
void draw_progress_bar(TFT_t *dev, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       uint8_t percentage, uint16_t color_start, uint16_t color_end) {
    if (percentage > 100) percentage = 100;
    
    // Draw background (dark border)
    lcdDrawRect(dev, x, y, x+width, y+height, BORDER_NORMAL);
    lcdDrawFillRect(dev, x+1, y+1, x+width-1, y+height-1, BG_DARK);
    
    // Calculate fill width
    uint16_t fill_width = ((width - 2) * percentage) / 100;
    
    if (fill_width > 0) {
        // Draw gradient fill
        for (uint16_t i = 0; i < fill_width; i++) {
            uint8_t r1 = (color_start >> 11) & 0x1F;
            uint8_t g1 = (color_start >> 5) & 0x3F;
            uint8_t b1 = color_start & 0x1F;
            
            uint8_t r2 = (color_end >> 11) & 0x1F;
            uint8_t g2 = (color_end >> 5) & 0x3F;
            uint8_t b2 = color_end & 0x1F;
            
            uint8_t r = r1 + ((r2 - r1) * i) / fill_width;
            uint8_t g = g1 + ((g2 - g1) * i) / fill_width;
            uint8_t b = b1 + ((b2 - b1) * i) / fill_width;
            
            uint16_t color = rgb565(r << 3, g << 2, b << 3);
            lcdDrawFillRect(dev, x+1+i, y+1, x+2+i, y+height-1, color);
        }
        
        // Add highlight on top edge
        lcdDrawFillRect(dev, x+1, y+1, x+1+fill_width, y+2, WHITE);
    }
}

// Draw circular gauge/meter
void draw_gauge(TFT_t *dev, uint16_t x, uint16_t y, uint16_t radius,
                uint8_t percentage, uint16_t color) {
    if (percentage > 100) percentage = 100;
    
    // Draw outer circle (border)
    lcdDrawCircle(dev, x, y, radius, BORDER_BRIGHT);
    lcdDrawCircle(dev, x, y, radius-1, BORDER_NORMAL);
    
    // Draw background
    lcdDrawFillCircle(dev, x, y, radius-2, BG_MEDIUM);
    
    // Draw filled arc for percentage
    int angle_end = (percentage * 360) / 100;
    
    // Simple arc approximation using filled circle segments
    for (int angle = 0; angle < angle_end; angle += 10) {
        float rad = (angle * 3.14159) / 180.0;
        int x1 = x + (int)((radius-3) * cos(rad));
        int y1 = y + (int)((radius-3) * sin(rad));
        lcdDrawFillCircle(dev, x1, y1, 2, color);
    }
    
    // Draw center dot
    lcdDrawFillCircle(dev, x, y, 3, color);
    lcdDrawFillCircle(dev, x, y, 1, WHITE);
}

// Get dynamic color based on temperature
uint16_t get_temperature_color(float temperature) {
    if (temperature >= 35.0) {
        return VALUE_HOT;  // Hot red
    } else if (temperature >= 28.0) {
        return VALUE_WARM;  // Warm orange
    } else if (temperature >= 20.0) {
        return VALUE_NORMAL;  // Normal green
    } else if (temperature >= 15.0) {
        return VALUE_COOL;  // Cool blue
    } else {
        return VALUE_COLD;  // Cold blue
    }
}

// Get dynamic color based on humidity
uint16_t get_humidity_color(float humidity) {
    if (humidity >= 70.0) {
        return rgb565(0, 150, 255);  // High humidity - deep blue
    } else if (humidity >= 50.0) {
        return rgb565(100, 200, 255);  // Normal - light blue
    } else if (humidity >= 30.0) {
        return rgb565(150, 220, 255);  // Low - very light blue
    } else {
        return rgb565(255, 200, 100);  // Very low - orange warning
    }
}

// Draw enhanced temperature icon with gradient and mercury
void draw_temp_icon_enhanced(TFT_t *dev, uint16_t x, uint16_t y, float temperature) {
    uint16_t temp_color = get_temperature_color(temperature);
    
    // Thermometer bulb (larger, with gradient)
    lcdDrawFillCircle(dev, x+6, y+22, 5, temp_color);
    lcdDrawFillCircle(dev, x+6, y+22, 4, temp_color);
    lcdDrawCircle(dev, x+6, y+22, 6, BORDER_BRIGHT);
    
    // Thermometer tube (glass outline)
    lcdDrawRect(dev, x+3, y+4, x+9, y+20, BORDER_BRIGHT);
    lcdDrawFillRect(dev, x+4, y+5, x+8, y+19, BG_ELEVATED);
    
    // Mercury column (dynamic based on temperature)
    int mercury_height = 12;  // Default height
    if (temperature > 25.0) mercury_height = 14;
    if (temperature > 30.0) mercury_height = 16;
    
    lcdDrawFillRect(dev, x+5, y+20-mercury_height, x+7, y+20, temp_color);
    
    // Temperature scale marks
    lcdDrawFillRect(dev, x+10, y+7, x+13, y+8, TEXT_DIM);
    lcdDrawFillRect(dev, x+10, y+11, x+13, y+12, TEXT_DIM);
    lcdDrawFillRect(dev, x+10, y+15, x+13, y+16, TEXT_DIM);
    
    // Highlight on bulb
    lcdDrawPixel(dev, x+5, y+21, WHITE);
    lcdDrawPixel(dev, x+4, y+22, WHITE);
}

// Draw enhanced humidity icon with gradient water drop
void draw_humidity_icon_enhanced(TFT_t *dev, uint16_t x, uint16_t y, float humidity) {
    uint16_t humid_color = get_humidity_color(humidity);
    
    // Water drop shape (larger and more detailed)
    lcdDrawFillCircle(dev, x+7, y+17, 6, humid_color);
    lcdDrawFillRect(dev, x+4, y+11, x+10, y+17, humid_color);
    lcdDrawFillRect(dev, x+5, y+8, x+9, y+13, humid_color);
    lcdDrawFillRect(dev, x+6, y+6, x+8, y+10, humid_color);
    lcdDrawPixel(dev, x+7, y+4, humid_color);
    lcdDrawPixel(dev, x+7, y+5, humid_color);
    
    // Outline for definition
    lcdDrawCircle(dev, x+7, y+17, 7, BORDER_BRIGHT);
    
    // Highlight (3D effect)
    lcdDrawFillCircle(dev, x+5, y+14, 2, WHITE);
    lcdDrawPixel(dev, x+5, y+15, WHITE);
    lcdDrawPixel(dev, x+6, y+15, WHITE);
    
    // Small droplets around main drop
    lcdDrawFillCircle(dev, x+2, y+10, 1, humid_color);
    lcdDrawFillCircle(dev, x+12, y+12, 1, humid_color);
}

// Draw weather condition icon
void draw_weather_icon(TFT_t *dev, uint16_t x, uint16_t y, const char* condition, uint16_t color) {
    // Simple weather icons based on condition string
    if (strstr(condition, "clear") || strstr(condition, "Clear")) {
        // Sun icon
        lcdDrawFillCircle(dev, x+10, y+10, 4, rgb565(255, 220, 0));
        // Sun rays
        for (int i = 0; i < 8; i++) {
            float angle = (i * 45 * 3.14159) / 180.0;
            int x1 = x+10 + (int)(7 * cos(angle));
            int y1 = y+10 + (int)(7 * sin(angle));
            int x2 = x+10 + (int)(9 * cos(angle));
            int y2 = y+10 + (int)(9 * sin(angle));
            lcdDrawLine(dev, x1, y1, x2, y2, rgb565(255, 220, 0));
        }
    } else if (strstr(condition, "cloud") || strstr(condition, "Cloud")) {
        // Cloud icon
        lcdDrawFillCircle(dev, x+6, y+12, 3, color);
        lcdDrawFillCircle(dev, x+10, y+10, 4, color);
        lcdDrawFillCircle(dev, x+14, y+12, 3, color);
        lcdDrawFillRect(dev, x+6, y+12, x+14, y+15, color);
    } else if (strstr(condition, "rain") || strstr(condition, "Rain")) {
        // Rain cloud
        lcdDrawFillCircle(dev, x+6, y+8, 3, color);
        lcdDrawFillCircle(dev, x+10, y+6, 4, color);
        lcdDrawFillCircle(dev, x+14, y+8, 3, color);
        lcdDrawFillRect(dev, x+6, y+8, x+14, y+11, color);
        // Rain drops
        lcdDrawLine(dev, x+7, y+13, x+7, y+16, rgb565(100, 180, 255));
        lcdDrawLine(dev, x+10, y+14, x+10, y+17, rgb565(100, 180, 255));
        lcdDrawLine(dev, x+13, y+13, x+13, y+16, rgb565(100, 180, 255));
    } else if (strstr(condition, "snow") || strstr(condition, "Snow")) {
        // Snowflake
        lcdDrawLine(dev, x+10, y+5, x+10, y+15, color);
        lcdDrawLine(dev, x+5, y+10, x+15, y+10, color);
        lcdDrawLine(dev, x+7, y+7, x+13, y+13, color);
        lcdDrawLine(dev, x+13, y+7, x+7, y+13, color);
    } else {
        // Default: simple circle
        lcdDrawFillCircle(dev, x+10, y+10, 5, color);
    }
}
