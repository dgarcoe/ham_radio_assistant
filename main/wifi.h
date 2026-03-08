#ifndef WIFI_H
#define WIFI_H

#include "esp_err.h"

/**
 * Initialize WiFi in station mode and connect to the configured AP.
 * Blocks until connected or max retries exceeded.
 * WiFi SSID and password are set via menuconfig (Kconfig).
 *
 * @return ESP_OK on successful connection, ESP_FAIL otherwise.
 */
esp_err_t wifi_init_sta(void);

#endif /* WIFI_H */
