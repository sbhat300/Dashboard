#include "status_led.h"
#include "led_strip.h"
#include "esp_log.h"
#include "esp_check.h"

const char* TAG = "status_led";
static led_strip_handle_t s_strip = NULL;

esp_err_t status_led_init(int gpio) 
{
    led_strip_config_t strip_cfg = 
    {
        .strip_gpio_num = gpio,
        .max_leds = 1,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    led_strip_rmt_config_t rmt_cfg = 
    {
        .resolution_hz = 10 * 1000 * 1000, //10 MHz
    };

    esp_err_t err = led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &s_strip);
    if(err != ESP_OK) 
    {
        ESP_RETURN_ON_ERROR(led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &s_strip), TAG, "init failed");
    }

    ESP_LOGI(TAG, "ready on GPIO %d", gpio);
    return status_led_off();
}

esp_err_t status_led_set(uint8_t r, uint8_t g, uint8_t b) 
{
    if(!s_strip) return ESP_ERR_INVALID_STATE;

    esp_err_t err = led_strip_set_pixel(s_strip, 0, r, g, b);
    if(err != ESP_OK) return err;

    return led_strip_refresh(s_strip);  
}

esp_err_t status_led_off(void) 
{
    if(!s_strip) return ESP_ERR_INVALID_STATE;
    return led_strip_clear(s_strip);
}