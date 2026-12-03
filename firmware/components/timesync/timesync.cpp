#include "timesync.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_netif_sntp.h"
#include <ctime>
#include <cstdlib>


namespace
{ 
    constexpr const char *TAG = "timesync";
    constexpr EventBits_t SYNCED_BIT = BIT0;

    StaticEventGroup_t s_bits_buf;
    EventGroupHandle_t s_bits = nullptr;

    void on_sync(struct timeval*)
    {
        xEventGroupSetBits(s_bits, SYNCED_BIT);

        time_t now = time(nullptr);
        struct tm local;
        localtime_r(&now, &local);
        char buf[40];
        strftime(buf, sizeof(buf), "%m-%d-%Y %H:%M:%S %Z", &local);
        ESP_LOGI(TAG, "time set: %s", buf);    
    }
}

esp_err_t timesync_set_timezone(const char *tz)
{
    ESP_RETURN_ON_FALSE(tz != nullptr && tz[0] != '\0', ESP_ERR_INVALID_ARG, TAG, "empty timezone");    
    if(setenv("TZ", tz, 1) != 0) return ESP_ERR_NO_MEM;
    tzset();
    return ESP_OK;
}

esp_err_t timesync_init(const char *tz)
{
    ESP_RETURN_ON_FALSE(s_bits == nullptr, ESP_ERR_INVALID_STATE, TAG, "already initialized");
    s_bits = xEventGroupCreateStatic(&s_bits_buf);
    ESP_RETURN_ON_ERROR(timesync_set_timezone(tz), TAG, "timezone");

    esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    cfg.sync_cb = on_sync;
    ESP_RETURN_ON_ERROR(esp_netif_sntp_init(&cfg), TAG, "sntp init");
    return ESP_OK;
}

bool timesync_wait(uint32_t timeout_ms)
{
    if(s_bits == nullptr) return false;
    EventBits_t b = xEventGroupWaitBits(s_bits, SYNCED_BIT, pdFALSE, pdTRUE, pdMS_TO_TICKS(timeout_ms));
    return (b & SYNCED_BIT) != 0;
}

bool timesync_is_synced(void)
{
    return s_bits != nullptr && (xEventGroupGetBits(s_bits) & SYNCED_BIT) != 0;
}