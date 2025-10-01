# ESP32 ST7789 TFT Display Project

This project demonstrates how to control a 240x240 ST7789 TFT display using ESP32 with Arduino framework in ESP-IDF.

## Hardware Configuration

- **Display**: ST7789 240x240 TFT
- **Microcontroller**: ESP32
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

This project uses ESP-IDF with Arduino as a component, allowing Arduino-style C++ programming while maintaining access to ESP-IDF features.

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

## Libraries Used

- Arduino framework for ESP32
- Arduino SPI library
- Custom ST7789 display driver

## Features

- Arduino-style C++ programming
- Hardware SPI communication
- Full-color 16-bit RGB565 display support
- Test patterns and graphics functions