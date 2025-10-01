#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

// ST7789 240x240 TFT Display Driver for ESP32 with bit-banging SPI
// Pin configuration - matching your working setup
#define TFT_CS    -1   // Not connected (display has no CS pin)
#define TFT_RST   4    // Reset pin
#define TFT_DC    2    // Data/Command pin  
#define TFT_MOSI  23   // SDA pin (MOSI)
#define TFT_SCLK  18   // SCK pin
#define TFT_BLK   15   // Backlight pin

// ST7789 Commands
#define ST7789_SWRESET 0x01
#define ST7789_SLPOUT  0x11
#define ST7789_COLMOD  0x3A
#define ST7789_MADCTL  0x36
#define ST7789_INVON   0x21
#define ST7789_NORON   0x13
#define ST7789_DISPON  0x29
#define ST7789_CASET   0x2A
#define ST7789_RASET   0x2B
#define ST7789_RAMWR   0x2C

static const char* TAG = "ST7789";

// Bit-banging SPI functions for maximum compatibility
    void digitalWrite(int pin, int value) {
    gpio_set_level((gpio_num_t)pin, value);
}

void spi_write_byte_bitbang(uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        // Set data bit on MOSI
        digitalWrite(TFT_MOSI, (data >> i) & 1);
        
        // Clock pulse
        digitalWrite(TFT_SCLK, 0);
        esp_rom_delay_us(1); // Small delay for stability
        digitalWrite(TFT_SCLK, 1);
        esp_rom_delay_us(1);
    }
}

void spi_write_word_bitbang(uint16_t data) {
    spi_write_byte_bitbang(data >> 8);   // High byte first
    spi_write_byte_bitbang(data & 0xFF); // Low byte
}

// TFT_eSPI style transaction management
void begin_tft_write() {
    // In TFT_eSPI, this starts an SPI transaction
    // For bit-banging, just ensure pins are ready
}

void end_tft_write() {
    // In TFT_eSPI, this ends an SPI transaction
    // For bit-banging, just a placeholder
}

void tft_command(uint8_t cmd) {
    ESP_LOGD(TAG, "Sending command: 0x%02X", cmd);
    begin_tft_write();
    digitalWrite(TFT_DC, 0);   // DC_C - Command mode (LOW)
    spi_write_byte_bitbang(cmd);
    digitalWrite(TFT_DC, 1);   // DC_D - Ready for data mode (HIGH)
    end_tft_write();
}

void tft_data(uint8_t data) {
    ESP_LOGD(TAG, "Sending data: 0x%02X", data);
    begin_tft_write();
    digitalWrite(TFT_DC, 1);   // DC_D - Data mode (should already be HIGH)
    spi_write_byte_bitbang(data);
    end_tft_write();
}

void tft_data16(uint16_t data) {
    ESP_LOGD(TAG, "Sending 16-bit data: 0x%04X", data);
    begin_tft_write();
    digitalWrite(TFT_DC, 1);   // DC_D - Data mode
    spi_write_word_bitbang(data);
    end_tft_write();
}

class ST7789Display {
private:
    bool initialized;

public:
    ST7789Display() : initialized(false) {}

    esp_err_t init() {
        ESP_LOGI(TAG, "Initializing ST7789 display with bit-banging SPI");

        // Configure GPIO pins for bit-banging
        gpio_config_t io_conf = {};
        
        // Configure MOSI pin
        io_conf.intr_type = GPIO_INTR_DISABLE;
        io_conf.mode = GPIO_MODE_OUTPUT;
        io_conf.pin_bit_mask = (1ULL << TFT_MOSI);
        io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
        gpio_config(&io_conf);
        
        // Configure SCLK pin
        io_conf.pin_bit_mask = (1ULL << TFT_SCLK);
        gpio_config(&io_conf);
        
        // Configure DC pin
        io_conf.pin_bit_mask = (1ULL << TFT_DC);
        gpio_config(&io_conf);
        
        // Configure RST pin
        io_conf.pin_bit_mask = (1ULL << TFT_RST);
        gpio_config(&io_conf);
        
        // Configure backlight pin
        io_conf.pin_bit_mask = (1ULL << TFT_BLK);
        gpio_config(&io_conf);

        // Set initial pin states
        digitalWrite(TFT_SCLK, 1);  // SPI Mode 0: CLK idle high
        digitalWrite(TFT_MOSI, 0);  // MOSI idle low
        digitalWrite(TFT_DC, 1);    // Data mode default
        digitalWrite(TFT_BLK, 1);   // Turn on backlight

        // Hardware reset sequence
        ESP_LOGI(TAG, "Performing hardware reset");
        digitalWrite(TFT_RST, 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        digitalWrite(TFT_RST, 1);
        vTaskDelay(pdMS_TO_TICKS(120));

        // Exact TFT_eSPI initialization sequence
        ESP_LOGI(TAG, "Starting TFT_eSPI compatible initialization");
        
        // Software reset
        tft_command(ST7789_SWRESET);
        vTaskDelay(pdMS_TO_TICKS(150));
        
        // Sleep out
        tft_command(ST7789_SLPOUT);
        vTaskDelay(pdMS_TO_TICKS(255));
        
        // Color mode - 16-bit color
        tft_command(ST7789_COLMOD);
        tft_data(0x55);  // 16-bit color
        vTaskDelay(pdMS_TO_TICKS(10));
        
        // Memory access control
        tft_command(ST7789_MADCTL);
        tft_data(0x00);  // RGB order, normal orientation
        
        // Inversion on (typical for ST7789)
        tft_command(ST7789_INVON);
        vTaskDelay(pdMS_TO_TICKS(10));
        
        // Normal display mode on
        tft_command(ST7789_NORON);
        vTaskDelay(pdMS_TO_TICKS(10));
        
        // Display on
        tft_command(ST7789_DISPON);
        vTaskDelay(pdMS_TO_TICKS(100));

        ESP_LOGI(TAG, "ST7789 initialization complete");
        initialized = true;
        return ESP_OK;
    }

    void setAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
        // Column address set
        tft_command(ST7789_CASET);
        tft_data16(x0);
        tft_data16(x1);
        
        // Row address set  
        tft_command(ST7789_RASET);
        tft_data16(y0);
        tft_data16(y1);
        
        // Memory write
        tft_command(ST7789_RAMWR);
    }

    void fillScreen(uint16_t color) {
        ESP_LOGI(TAG, "Filling screen with color 0x%04X", color);
        setAddressWindow(0, 0, 239, 239);
        
        begin_tft_write();
        digitalWrite(TFT_DC, 1); // Data mode
        
        for (int i = 0; i < 240 * 240; i++) {
            spi_write_word_bitbang(color);
        }
        
        end_tft_write();
        ESP_LOGI(TAG, "Screen fill complete");
    }

    void drawPixel(uint16_t x, uint16_t y, uint16_t color) {
        if (x >= 240 || y >= 240) return;
        
        setAddressWindow(x, y, x, y);
        tft_data16(color);
    }

    void drawTestPattern() {
        ESP_LOGI(TAG, "Drawing test pattern");
        
        // Red screen
        fillScreen(0xF800);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // Green screen
        fillScreen(0x07E0);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // Blue screen
        fillScreen(0x001F);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // White screen
        fillScreen(0xFFFF);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // Black screen
        fillScreen(0x0000);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    bool isInitialized() const {
        return initialized;
    }
};

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "ESP32 ST7789 TFT Display Test - Bit-banging SPI");
    ESP_LOGI(TAG, "Pin configuration: RST=%d, DC=%d, MOSI=%d, SCLK=%d, BLK=%d", 
             TFT_RST, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_BLK);

    ST7789Display display;
    
    // Initialize display
    esp_err_t ret = display.init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Display initialization failed: %s", esp_err_to_name(ret));
        return;
    }

    ESP_LOGI(TAG, "Display initialized successfully!");

    // Run test pattern
    display.drawTestPattern();

    // Continuous color cycling
    uint16_t hue = 0;
    while (true) {
        // Simple HSV to RGB conversion for color cycling
        uint16_t color;
        if (hue < 21845) {        // Red to Green
            color = ((31 - (hue * 31) / 21845) << 11) | (((hue * 63) / 21845) << 5);
        } else if (hue < 43690) { // Green to Blue
            uint16_t h = hue - 21845;
            color = (((h * 31) / 21845) << 0) | ((31 - (h * 63) / 21845) << 5);
        } else {                  // Blue to Red
            uint16_t h = hue - 43690;
            color = (((h * 31) / 21845) << 11) | ((31 - (h * 31) / 21845) << 0);
        }
        
        display.fillScreen(color);
        hue += 1000;
        if (hue >= 65535) hue = 0;
        
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}