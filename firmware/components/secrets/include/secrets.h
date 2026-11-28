#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SECRET_WIFI_SSID "wifi_ssid"
#define SECRET_WIFI_PASS "wifi_pass"

esp_err_t secrets_init(void);

esp_err_t secrets_get(const char *key, char *out, size_t out_len);

esp_err_t secrets_set(const char *key, const char *value);
esp_err_t secrets_erase(const char *key);
esp_err_t secrets_erase_all(void);
bool secrets_exists(const char *key);

#ifdef __cplusplus
}
#endif