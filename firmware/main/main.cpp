#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "status_led.h"
#include "board.h"
#include "storage.h"
#include "net.h"
#include "wifi_secrets.h"

static const char *TAG = "main";

extern "C" void app_main(void) 
{
    ESP_ERROR_CHECK(status_led_init(48));
    status_led_set(0, 0, 8); //Setting up

    board_log_info();
    ESP_ERROR_CHECK(storage_init());

    ESP_ERROR_CHECK(net_init(WIFI_SSID, WIFI_PASS));
    if (net_wait_connected(15000)) ESP_LOGI(TAG, "online");
    else ESP_LOGW(TAG, "no WiFi yet, continuing but retrying");
    status_led_set(0, 8, 0); //Set up
}