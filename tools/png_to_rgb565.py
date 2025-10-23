#!/usr/bin/env python3
"""
Convert PNG image to RGB565 C array for ST7789 display
Usage: python png_to_rgb565.py input.png output.h
"""

import sys
from PIL import Image
import os

def rgb888_to_rgb565(r, g, b):
    """Convert RGB888 to RGB565"""
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

def png_to_rgb565_array(png_path, output_path, var_name="logo"):
    """Convert PNG to RGB565 C array"""
    
    # Open and convert image
    img = Image.open(png_path)
    img = img.convert('RGBA')  # Ensure RGBA format
    
    width, height = img.size
    print(f"Image size: {width}x{height}")
    
    # Get pixel data
    pixels = img.load()
    
    # Generate C header file
    with open(output_path, 'w') as f:
        f.write(f"// Auto-generated from {os.path.basename(png_path)}\n")
        f.write(f"// Image size: {width}x{height}\n\n")
        f.write(f"#ifndef {var_name.upper()}_H\n")
        f.write(f"#define {var_name.upper()}_H\n\n")
        f.write("#include <stdint.h>\n\n")
        
        # Write dimensions
        f.write(f"#define {var_name.upper()}_WIDTH  {width}\n")
        f.write(f"#define {var_name.upper()}_HEIGHT {height}\n\n")
        
        # Write pixel data
        f.write(f"const uint16_t {var_name}_data[{width * height}] = {{\n")
        
        pixel_count = 0
        for y in range(height):
            f.write("    ")
            for x in range(width):
                r, g, b, a = pixels[x, y]
                
                # Handle transparency - use dark background for transparent pixels
                if a < 128:
                    rgb565 = 0x0147  # CYBER_DARK color
                else:
                    rgb565 = rgb888_to_rgb565(r, g, b)
                
                f.write(f"0x{rgb565:04X}")
                
                pixel_count += 1
                if pixel_count < width * height:
                    f.write(", ")
                
                if (pixel_count % 12 == 0) and (pixel_count < width * height):
                    f.write("\n    ")
            
            if y < height - 1:
                f.write("\n")
        
        f.write("\n};\n\n")
        f.write(f"#endif // {var_name.upper()}_H\n")
    
    print(f"Generated: {output_path}")
    print(f"Total pixels: {pixel_count}")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python png_to_rgb565.py input.png output.h [var_name]")
        sys.exit(1)
    
    input_png = sys.argv[1]
    output_h = sys.argv[2]
    var_name = sys.argv[3] if len(sys.argv) > 3 else "logo"
    
    if not os.path.exists(input_png):
        print(f"Error: {input_png} not found")
        sys.exit(1)
    
    png_to_rgb565_array(input_png, output_h, var_name)
    print("Done!")
