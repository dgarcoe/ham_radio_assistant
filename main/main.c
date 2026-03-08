#include <stdio.h>
#include <string.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_sntp.h"
#include "nvs_flash.h"
#include "lvgl.h"
#include "bsp/esp-bsp.h"

#include "wifi.h"
#include "http_fetch.h"
#include "ui.h"
#include "propagation.h"

static const char *TAG = "main";

/* Data refresh interval: 30 minutes */
#define FETCH_INTERVAL_MS (30 * 60 * 1000)

/* Shared propagation data (written by fetch task, read by UI) */
static solar_data_t      s_solar_data;
static band_conditions_t s_band_conditions;
static SemaphoreHandle_t s_data_mutex;

/**
 * Initialize SNTP for UTC time synchronization.
 */
static void init_sntp(void)
{
    ESP_LOGI(TAG, "Initializing SNTP");
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "pool.ntp.org");
    esp_sntp_setservername(1, "time.nist.gov");
    esp_sntp_init();
}

/**
 * LVGL timer callback to update the clock every second.
 */
static void clock_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    ui_update_clock();
}

/**
 * Task that periodically fetches propagation data from hamqsl.com.
 */
static void fetch_task(void *arg)
{
    (void)arg;

    /* Initial delay to let WiFi and SNTP settle */
    vTaskDelay(pdMS_TO_TICKS(5000));

    while (1) {
        ESP_LOGI(TAG, "Fetching propagation data...");

        bsp_display_lock(0);
        ui_set_status("Fetching data...");
        bsp_display_unlock();

        solar_data_t      new_solar;
        band_conditions_t new_bands;

        esp_err_t err = fetch_propagation_data(&new_solar, &new_bands);

        if (err == ESP_OK) {
            /* Update shared data under mutex */
            xSemaphoreTake(s_data_mutex, portMAX_DELAY);
            memcpy(&s_solar_data, &new_solar, sizeof(solar_data_t));
            memcpy(&s_band_conditions, &new_bands, sizeof(band_conditions_t));
            xSemaphoreGive(s_data_mutex);

            /* Update UI */
            bsp_display_lock(0);
            ui_update_solar_data(&s_solar_data);
            ui_update_band_conditions(&s_band_conditions);
            ui_set_status("");
            bsp_display_unlock();

            ESP_LOGI(TAG, "Display updated successfully");
        } else {
            bsp_display_lock(0);
            ui_set_status("Fetch failed - retrying...");
            bsp_display_unlock();

            ESP_LOGE(TAG, "Failed to fetch data: %s", esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(FETCH_INTERVAL_MS));
    }
}

void app_main(void)
{
    /* Initialize NVS (required for WiFi) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Create data mutex */
    s_data_mutex = xSemaphoreCreateMutex();

    /* Initialize display via BSP */
    bsp_display_cfg_t disp_cfg = {
        .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG(),
    };
    bsp_display_start_with_config(&disp_cfg);
    bsp_display_backlight_on();

    /* Initialize UI */
    bsp_display_lock(0);
    ui_init();
    ui_set_status("Connecting to WiFi...");

    /* Create clock update timer (1 second) */
    lv_timer_create(clock_timer_cb, 1000, NULL);
    bsp_display_unlock();

    /* Connect to WiFi */
    ESP_LOGI(TAG, "Connecting to WiFi...");
    ret = wifi_init_sta();
    if (ret != ESP_OK) {
        bsp_display_lock(0);
        ui_set_status("WiFi connection failed!");
        bsp_display_unlock();
        ESP_LOGE(TAG, "WiFi failed, continuing without data");
    } else {
        /* Start time sync */
        init_sntp();

        bsp_display_lock(0);
        ui_set_status("WiFi connected");
        bsp_display_unlock();
    }

    /* Start the data fetch task */
    xTaskCreate(fetch_task, "fetch_task", 8192, NULL, 5, NULL);
}
