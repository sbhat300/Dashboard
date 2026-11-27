#pragma once
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t net_init(const char *ssid, const char *password);
bool net_wait_connected(uint32_t timeout_ms);
bool net_is_connected(void);

#ifdef __cplusplus
}
#endif