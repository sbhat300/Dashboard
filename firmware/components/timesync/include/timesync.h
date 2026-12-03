#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t timesync_init(const char *tz);

esp_err_t timesync_set_timezone(const char* tz);
bool timesync_wait(uint32_t timeout_ms);
bool timesync_is_synced(void);


#ifdef __cplusplus
}
#endif