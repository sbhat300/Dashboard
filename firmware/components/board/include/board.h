#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// SPI (display)
#define PIN_SPI_MOSI 11
#define PIN_SPI_SCK 12
#define PIN_SPI_MISO 13
#define PIN_LCD_CS 10
#define PIN_LCD_DC 9
#define PIN_LCD_RST 14
#define PIN_LCD_BL 21
#define PIN_SD_CS 15
// I2C (touch + SHT40)
#define PIN_I2C_SDA 8
#define PIN_I2C_SCL 18
#define PIN_TP_RST 16
#define PIN_TP_INT 17
// I2S (amp)
#define PIN_I2S_BCLK 5
#define PIN_I2S_LRC 6
#define PIN_I2S_DIN 7
#define PIN_AMP_SD 42
// Buttons
#define PIN_BTN1 39
#define PIN_BTN2 40
#define PIN_BTN3 41
#define PIN_BTN4 47
// Battery
#define PIN_BAT_SENSE 1
#define PIN_RGB_LED 48

void board_log_info(void);

#ifdef __cplusplus
}
#endif