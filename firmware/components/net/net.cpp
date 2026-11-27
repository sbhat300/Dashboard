#include "net.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_check.h"
#include <cstring>
#include <atomic>
#include <algorithm>

namespace 
{
    constexpr const char *TAG = "net";

    constexpr EventBits_t WIFI_UP_BIT = BIT0;
    constexpr int RETRY_MIN_MS = 1000;
    constexpr int RETRY_MAX_MS = 30000;

    EventGroupHandle_t s_bits = nullptr;
    esp_timer_handle_t s_retry_timer = nullptr;
    std::atomic<int> s_retry_ms{RETRY_MIN_MS};

    bool s_initialized = false;
    const char *reason_str(uint8_t r) 
    {
        switch (r) 
        {
            case WIFI_REASON_NO_AP_FOUND: return "no AP found (wrong SSID or 5GHz-only)";
            case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
            case WIFI_REASON_HANDSHAKE_TIMEOUT: return "handshake failed (wrong password?)";
            case WIFI_REASON_AUTH_FAIL: return "auth failed";
            case WIFI_REASON_ASSOC_FAIL: return "association failed";
            case WIFI_REASON_BEACON_TIMEOUT: return "lost signal";
            case WIFI_REASON_ASSOC_LEAVE: return "left (disconnected)";
            case WIFI_REASON_CONNECTION_FAIL: return "connection failed";
            case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD: return "AP security weaker than threshold";
            default: return "other";
        }
    }

    void schedule_retry() 
    {
        int delay = s_retry_ms;
        esp_timer_stop(s_retry_timer); 
        esp_err_t err = esp_timer_start_once(s_retry_timer, static_cast<uint64_t>(delay) * 1000);
        if(err != ESP_OK) 
        {
            ESP_LOGE(TAG, "retry timer: %s (no reconnect scheduled)", esp_err_to_name(err));
        }
        int cur = s_retry_ms;
        s_retry_ms.compare_exchange_strong(cur, std::min(cur * 2, RETRY_MAX_MS));
    }

    void retry_cb(void *) 
    {    
        esp_err_t err = esp_wifi_connect();
        if(err != ESP_OK) 
        {
            ESP_LOGW(TAG, "connect: %s, retrying in %d ms", esp_err_to_name(err), s_retry_ms.load());
            schedule_retry();
        }
    }

    void on_event(void *, esp_event_base_t base, int32_t id, void *data)
    {
        if(base == WIFI_EVENT && id == WIFI_EVENT_STA_START)
        {
            esp_err_t err = esp_wifi_connect();
            if(err != ESP_OK) 
            {
                ESP_LOGW(TAG, "connect: %s", esp_err_to_name(err));
                schedule_retry();
            }
        }
        else if(base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) 
        {
            auto *d = static_cast<wifi_event_sta_disconnected_t*>(data);
            xEventGroupClearBits(s_bits, WIFI_UP_BIT);
            ESP_LOGW(TAG, "disconnected: %s (reason %d), retrying in %d ms", reason_str(d->reason), d->reason, s_retry_ms.load());
            schedule_retry();
        }
        else if(base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) 
        {
            auto *e = static_cast<ip_event_got_ip_t*>(data);
            ESP_LOGI(TAG, "got IP " IPSTR, IP2STR(&e->ip_info.ip));
            s_retry_ms = RETRY_MIN_MS;
            xEventGroupSetBits(s_bits, WIFI_UP_BIT);
        }
    }
}

esp_err_t net_init(const char *ssid, const char *password) 
{
    if(s_initialized) return ESP_ERR_INVALID_STATE;
    s_bits = xEventGroupCreate();
    if(s_bits == NULL) return ESP_ERR_NO_MEM;

    esp_timer_create_args_t targs = {};
    targs.callback = retry_cb;
    targs.name = "wifi_retry";
    ESP_RETURN_ON_ERROR(esp_timer_create(&targs, &s_retry_timer), TAG, "retry timer");

    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif init");
    esp_err_t err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) 
    {
        ESP_LOGE(TAG, "event loop: %s", esp_err_to_name(err));
        return err;
    }

    esp_netif_t *sta = esp_netif_create_default_wifi_sta();
    ESP_RETURN_ON_FALSE(sta != nullptr, ESP_FAIL, TAG, "create sta netif");
    ESP_RETURN_ON_ERROR(esp_netif_set_hostname(sta, "dashboard"), TAG, "hostname");

    wifi_init_config_t icfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&icfg), TAG, "wifi init");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "storage");

    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, nullptr, nullptr), TAG, "wifi events");
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, nullptr, nullptr), TAG, "ip events");

    wifi_config_t wc = {};
    size_t ssid_len = strlen(ssid);
    size_t pass_len = strlen(password);
    ESP_RETURN_ON_FALSE(ssid_len <= sizeof(wc.sta.ssid), ESP_ERR_INVALID_ARG, TAG, "ssid too long");
    ESP_RETURN_ON_FALSE(pass_len <= sizeof(wc.sta.password), ESP_ERR_INVALID_ARG, TAG, "password too long");
    memcpy(wc.sta.ssid, ssid, ssid_len);
    memcpy(wc.sta.password, password, pass_len);
    wc.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wc), TAG, "config");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start");

    s_initialized = true;
    return ESP_OK;
}

bool net_wait_connected(uint32_t timeout_ms) 
{
    EventBits_t b = xEventGroupWaitBits(s_bits, WIFI_UP_BIT, pdFALSE, pdTRUE, pdMS_TO_TICKS(timeout_ms));
    return (b & WIFI_UP_BIT) != 0;
}

bool net_is_connected(void) 
{
    return (xEventGroupGetBits(s_bits) & WIFI_UP_BIT) != 0;
}