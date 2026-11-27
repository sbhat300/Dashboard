#include "board.h"
#include <inttypes.h>
#include "sdkconfig.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_psram.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_idf_version.h"
#include "esp_app_desc.h"
#include "esp_mac.h"
#include "esp_ota_ops.h"

static const char* TAG = "board";

static const char *reset_reason_str(esp_reset_reason_t r) 
{
    switch(r) 
    {
        case ESP_RST_UNKNOWN: return "unknown";
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_EXT: return "external pin";
        case ESP_RST_SW: return "software via esp_restart";
        case ESP_RST_PANIC: return "software due to exception/panic";
        case ESP_RST_INT_WDT: return "interrupt watchdog";
        case ESP_RST_TASK_WDT: return "task watchdog";
        case ESP_RST_WDT: return "other watchdog";
        case ESP_RST_DEEPSLEEP: return "exited deep sleep mode";
        case ESP_RST_BROWNOUT: return "brownout";
        case ESP_RST_SDIO: return "sdio";
        case ESP_RST_USB: return "usb";
        case ESP_RST_JTAG: return "jtag";
        case ESP_RST_EFUSE: return "efuse error";
        case ESP_RST_PWR_GLITCH: return "power glitch";
        case ESP_RST_CPU_LOCKUP: return "CPU lockup";
        default: return "unknown";
    }
}

void board_log_info(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    
    uint32_t flash_size = 0;
    esp_flash_get_size(NULL, &flash_size);

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);

    const esp_app_desc_t *app = esp_app_get_description();
    const esp_partition_t *part = esp_ota_get_running_partition();

    ESP_LOGI(TAG, "---------------- board info ----------------");
    ESP_LOGI(TAG, "App: %s %s (built %s %s)", app->project_name, app->version, app->date, app->time);
    ESP_LOGI(TAG, "ESP-IDF: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "Chip: %s rev v%d.%d, %d cores @ %d MHz",
             CONFIG_IDF_TARGET, chip.revision / 100, chip.revision % 100,
             chip.cores, CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ);
    ESP_LOGI(TAG, "Radio: %s%s",
             (chip.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi " : "",
             (chip.features & CHIP_FEATURE_BLE) ? "BLE" : "");
    ESP_LOGI(TAG, "Flash: %" PRIu32 " MiB", flash_size / (1024 * 1024));
    ESP_LOGI(TAG, "PSRAM: %u MiB", (unsigned)(esp_psram_get_size() / (1024 * 1024)));
    ESP_LOGI(TAG, "Heap: internal %u / %u KiB free, PSRAM %u / %u KiB free",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_total_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
             (unsigned)(heap_caps_get_total_size(MALLOC_CAP_SPIRAM) / 1024));
    ESP_LOGI(TAG, "MAC: " MACSTR, MAC2STR(mac));
    ESP_LOGI(TAG, "Partition: %s at 0x%" PRIx32 " (%" PRIu32 " KiB)",
             part->label, part->address, part->size / 1024);
    ESP_LOGI(TAG, "Reset: %s", reset_reason_str(esp_reset_reason()));
    ESP_LOGI(TAG, "--------------------------------------------");
}