#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "status_led.h"
#include "board.h"
#include "storage.h"
#include "net.h"
#include "secrets.h"
#include "timesync.h"

#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#define HAVE_WIFI_SEED 1
#endif

static const char *TAG = "main";
constexpr const char *DEFAULT_TZ = "EST5EDT,M3.2.0,M11.1.0"; //TODO: Move this to a settings component

static void seed_dev_secrets(void) //TODO: Move this to a setup thing
{
#ifdef HAVE_WIFI_SEED
    if(!secrets_exists(SECRET_WIFI_SSID)) 
    {
        ESP_LOGW(TAG, "seeding WiFi credentials from wifi_secrets.h");
        ESP_ERROR_CHECK(secrets_set(SECRET_WIFI_SSID, WIFI_SSID));
        ESP_ERROR_CHECK(secrets_set(SECRET_WIFI_PASS, WIFI_PASS));
    }
#endif
}

extern "C" void app_main(void) 
{
    ESP_ERROR_CHECK(status_led_init(PIN_RGB_LED));
    status_led_set(0, 0, 8); //Setting up

    board_log_info();
    ESP_ERROR_CHECK(storage_init());
    ESP_ERROR_CHECK(secrets_init());
    seed_dev_secrets();

    char ssid[33];
    char pass[65];
    bool setup_success = false;

    if(secrets_get(SECRET_WIFI_SSID, ssid, sizeof ssid) == ESP_OK &&
        secrets_get(SECRET_WIFI_PASS, pass, sizeof pass) == ESP_OK) 
    {
        ESP_ERROR_CHECK(net_init(ssid, pass));
        ESP_ERROR_CHECK(timesync_init(DEFAULT_TZ));
        if (net_wait_connected(15000)) 
        {
            ESP_LOGI(TAG, "online");
            if(!timesync_wait(10000)) 
            {
                setup_success = true;
                ESP_LOGW(TAG, "time not synced yet, still trying");
            }
        }
        else ESP_LOGW(TAG, "no WiFi yet, continuing but retrying");
    }
    else
    {
        ESP_LOGW(TAG, "no WiFi credentials stored"); 
    }
    if(!setup_success) status_led_set(8, 4, 0); //Set up no wifi
    else status_led_set(0, 8, 0); //Set up
}