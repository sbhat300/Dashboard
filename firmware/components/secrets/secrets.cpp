#include "secrets.h"
#include "nvs.h"
#include "esp_check.h"
#include "esp_log.h"

namespace 
{
    constexpr const char *TAG = "secrets";
    constexpr const char *NAMESPACE = "secrets";

    class NvsHandle 
    {
        public:
            explicit NvsHandle(nvs_open_mode_t mode) : err_(nvs_open(NAMESPACE, mode, &h_)) {}
            ~NvsHandle()
            {
                if(err_ == ESP_OK) nvs_close(h_);
            }

            NvsHandle(const NvsHandle&) = delete;
            NvsHandle &operator=(const NvsHandle &) = delete;

            esp_err_t err() const  { return err_; }
            nvs_handle_t get() const { return h_; }

        private:
            nvs_handle_t h_ = 0;
            esp_err_t err_;
    };
}

esp_err_t secrets_init(void)
{
    NvsHandle h(NVS_READWRITE);
    ESP_RETURN_ON_ERROR(h.err(), TAG, "open namespace");
    return ESP_OK;
}

esp_err_t secrets_get(const char *key, char *out, size_t out_len)
{
    NvsHandle h(NVS_READONLY);
    esp_err_t err = h.err();
    if(err == ESP_OK) 
    {
        size_t len = out_len;
        err = nvs_get_str(h.get(), key, out, &len);
    }

    if(err == ESP_ERR_NVS_NOT_FOUND) 
    {
        ESP_LOGD(TAG, "%s not stored", key);
    } 
    else if(err != ESP_OK) 
    {
        ESP_LOGE(TAG, "get %s: %s", key, esp_err_to_name(err));
    }
    return err;
}

bool secrets_exists(const char* key)
{
    NvsHandle h(NVS_READONLY);
    if(h.err() != ESP_OK) return false;
    size_t len = 0;
    return nvs_get_str(h.get(), key, nullptr, &len) == ESP_OK;
}

esp_err_t secrets_set(const char* key, const char* value)
{
    NvsHandle h(NVS_READWRITE);
    ESP_RETURN_ON_ERROR(h.err(), TAG, "open");
    ESP_RETURN_ON_ERROR(nvs_set_str(h.get(), key, value), TAG, "set %s", key);
    ESP_RETURN_ON_ERROR(nvs_commit(h.get()), TAG, "commit");
    ESP_LOGI(TAG, "stored %s", key);
    return ESP_OK;
}

esp_err_t secrets_erase(const char* key)
{
    NvsHandle h(NVS_READWRITE);
    ESP_RETURN_ON_ERROR(h.err(), TAG, "open");
    ESP_RETURN_ON_ERROR(nvs_erase_key(h.get(), key), TAG, "erase %s", key);
    ESP_RETURN_ON_ERROR(nvs_commit(h.get()), TAG, "commit");
    return ESP_OK;
}

esp_err_t secrets_erase_all(void)
{
    NvsHandle h(NVS_READWRITE);
    ESP_RETURN_ON_ERROR(h.err(), TAG, "open");
    ESP_RETURN_ON_ERROR(nvs_erase_all(h.get()), TAG, "erase all");
    ESP_RETURN_ON_ERROR(nvs_commit(h.get()), TAG, "commit");
    return ESP_OK;
}