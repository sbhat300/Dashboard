#include "storage.h"
#include "nvs_flash.h"
#include "esp_log.h"

static const char *TAG = "storage";

esp_err_t storage_init(void)
{
    esp_err_t err = nvs_flash_init();
    if(err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) 
    {
        ESP_LOGW(TAG, "NVS partition unusable (%s), erasing", esp_err_to_name(err));
        esp_err_t erase_err = nvs_flash_erase();
        if (erase_err != ESP_OK) return erase_err;
        err = nvs_flash_init();
    }
    if(err == ESP_OK) 
    {
        nvs_stats_t st;
        if(nvs_get_stats(NULL, &st) == ESP_OK) 
        {
            ESP_LOGI(TAG, "NVS: %u of %u entries used",
                     (unsigned)st.used_entries, (unsigned)st.total_entries);
        }
    }
    return err;

}