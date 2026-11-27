#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t status_led_init(int gpio);
esp_err_t status_led_set(uint8_t r, uint8_t g, uint8_t b);
esp_err_t status_led_off(void);

#ifdef __cplusplus
}
#endif