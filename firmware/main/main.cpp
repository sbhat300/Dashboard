#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "status_led.h"
#include "board.h"

static const char *TAG = "main";

extern "C" void app_main(void) 
{
    ESP_ERROR_CHECK(status_led_init(48));

    board_log_info();

    const uint8_t colors[3][3] = {{16, 0, 0},{0, 16, 0},{0, 0, 16}};

    for(int i = 0;; i = (i + 1) % 3) 
    {
        status_led_set(colors[i][0], colors[i][1], colors[i][2]);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}