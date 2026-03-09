#ifndef WIFI_H
#define WIFI_H

#include "esp_err.h"
#include <stddef.h>

/**
 * Initialize the WiFi driver and networking stack (netif, event loop).
 * Must be called once before wifi_connect(). Does NOT start a connection.
 */
void wifi_init_base(void);

/**
 * Connect to a WiFi AP with the given credentials.
 * Blocks until connected or max retries exceeded.
 *
 * @param ssid  AP name (null-terminated, max 32 chars)
 * @param pass  AP password (null-terminated, max 64 chars)
 * @return ESP_OK on success, ESP_FAIL on connection failure.
 */
esp_err_t wifi_connect(const char *ssid, const char *pass);

/**
 * Save WiFi credentials to NVS for persistent storage.
 *
 * @param ssid  AP name
 * @param pass  AP password
 * @return ESP_OK on success, or NVS error code.
 */
esp_err_t wifi_save_credentials(const char *ssid, const char *pass);

/**
 * Load WiFi credentials from NVS.
 *
 * @param ssid      Output buffer for SSID
 * @param ssid_len  Size of ssid buffer
 * @param pass      Output buffer for password
 * @param pass_len  Size of pass buffer
 * @return ESP_OK if credentials found, ESP_ERR_NVS_NOT_FOUND if not set.
 */
esp_err_t wifi_load_credentials(char *ssid, size_t ssid_len,
                                char *pass, size_t pass_len);

#endif /* WIFI_H */
