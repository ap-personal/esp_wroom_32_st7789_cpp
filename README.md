# ESP32-WROOM-32 ST7789 TFT Display Project

This project demonstrates how to control a 240x240 ST7789 TFT display using ESP32-WROOM-32 with native ESP-IDF components and bit-banging SPI communication.

## Hardware Configuration

- **Display**: ST7789 240x240 TFT
- **Microcontroller**: ESP32-WROOM-32
- **Pin Connections**:
  - SCK (Clock): GPIO 18
  - SDA (MOSI): GPIO 23  
  - RST (Reset): GPIO 4
  - DC (Data/Command): GPIO 2
  - BLK (Backlight): GPIO 15
  - CS: Not connected (display has no CS pin)
  - Power: 3.3V
  - Ground: GND

## Framework

This project uses pure ESP-IDF (no external frameworks) with native C++ implementation for maximum compatibility and control.

## How main.cpp Works

The main.cpp implements a complete ST7789 display driver using bit-banging SPI communication:

### Key Components:

1. **Bit-banging SPI Implementation**: 
   - Custom SPI communication functions (`spi_write_byte_bitbang`, `spi_write_word_bitbang`)
   - Manual GPIO control for clock and data lines
   - Ensures compatibility across different ESP32 variants

2. **ST7789Display Class**:
   - Encapsulates all display functionality
   - Handles initialization sequence compatible with ST7789 specifications
   - Provides drawing functions (fillScreen, drawPixel, setAddressWindow)

3. **Display Initialization Sequence**:
   - GPIO configuration for all required pins (MOSI, SCLK, DC, RST, BLK)
   - Hardware reset using RST pin
   - ST7789 command sequence: software reset, sleep out, color mode setup, display on
   - 16-bit RGB565 color mode configuration

4. **Test Pattern Functionality**:
   - Solid color fills (red, green, blue, white, black)
   - Continuous HSV color cycling with smooth transitions
   - Demonstrates full 240x240 pixel addressing

5. **FreeRTOS Integration**:
   - Uses FreeRTOS tasks and delays
   - ESP logging system for debugging
   - Non-blocking operation with proper task delays

### Program Flow:
1. Initialize ESP logging and display configuration
2. Configure GPIO pins for bit-banging SPI
3. Perform hardware reset and ST7789 initialization
4. Run test pattern sequence
5. Enter continuous color cycling loop

## Building and Flashing

```bash
# Set up ESP-IDF environment
. $HOME/esp/esp-idf/export.sh  # Linux/Mac
# or
C:\Espressif\frameworks\esp-idf-v5.5\export.bat  # Windows

# Build the project
idf.py build

# Flash to ESP32
idf.py -p COMx flash  # Replace COMx with your port

# Monitor serial output
idf.py monitor
```

## Dependencies

- ESP-IDF framework (native components only)
- FreeRTOS (included with ESP-IDF)
- ESP GPIO driver
- ESP logging system

## Features

- Pure ESP-IDF C++ implementation
- Bit-banging SPI for maximum compatibility
- Full-color 16-bit RGB565 display support
- Test patterns and color cycling
- Hardware-based reset sequence
- Comprehensive logging and error handling