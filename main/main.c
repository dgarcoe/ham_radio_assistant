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

#include "lv_port.h"
#include "wifi.h"
#include "http_fetch.h"
#include "ui.h"
#include "ui_wifi.h"
#include "propagation.h"

static const char *TAG = "main";

/* Data refresh interval: 30 minutes */
#define FETCH_INTERVAL_MS (30 * 60 * 1000)

/* Shared propagation data (written by fetch task, read by UI) */
static solar_data_t      s_solar_data;
static band_conditions_t s_band_conditions;
static SemaphoreHandle_t s_data_mutex;
static TaskHandle_t      s_fetch_task_handle = NULL;

/* Forward declarations */
static void on_wifi_connect(const char *ssid, const char *pass);
static void on_settings_pressed(void);
static void start_data_fetching(void);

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
    vTaskDelay(pdMS_TO_TICKS(3000));

    while (1) {
        ESP_LOGI(TAG, "Fetching propagation data...");

        lv_port_sem_take();
        ui_set_status("Fetching data...");
        lv_port_sem_give();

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
            lv_port_sem_take();
            ui_update_solar_data(&s_solar_data);
            ui_update_band_conditions(&s_band_conditions);
            ui_set_status("");
            lv_port_sem_give();

            ESP_LOGI(TAG, "Display updated successfully");
        } else {
            lv_port_sem_take();
            ui_set_status("Fetch failed - retrying...");
            lv_port_sem_give();

            ESP_LOGE(TAG, "Failed to fetch data: %s", esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(FETCH_INTERVAL_MS));
    }
}

/**
 * Start the periodic data fetching task (only if not already running).
 */
static void start_data_fetching(void)
{
    if (s_fetch_task_handle == NULL) {
        xTaskCreate(fetch_task, "fetch_task", 8192, NULL, 5, &s_fetch_task_handle);
    }
}

/**
 * Called from WiFi setup screen when user taps "Connect".
 */
static void on_wifi_connect(const char *ssid, const char *pass)
{
    esp_err_t ret = wifi_connect(ssid, pass);

    if (ret == ESP_OK) {
        /* Save credentials for next boot */
        wifi_save_credentials(ssid, pass);

        /* Start time sync */
        init_sntp();

        /* Switch to propagation screen */
        lv_port_sem_take();
        ui_wifi_destroy();
        ui_show();
        ui_set_status("Connected!");
        lv_port_sem_give();

        /* Start fetching data */
        start_data_fetching();
    } else {
        lv_port_sem_take();
        ui_wifi_set_error("Connection failed. Check credentials.");
        lv_port_sem_give();
    }
}

/**
 * Called when the WiFi settings button on the propagation screen is pressed.
 */
static void on_settings_pressed(void)
{
    ui_wifi_show(on_wifi_connect);
}

void app_main(void)
{
    /* Initialize NVS (required for WiFi and credential storage) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Create data mutex */
    s_data_mutex = xSemaphoreCreateMutex();

    /* Initialize display + LVGL via lv_port */
    lv_port_init();

    /* Create the propagation screen (not loaded yet) */
    lv_port_sem_take();
    ui_init(on_settings_pressed);

    /* Create clock update timer (1 second) */
    lv_timer_create(clock_timer_cb, 1000, NULL);
    lv_port_sem_give();

    /* Initialize WiFi driver (does not connect yet) */
    wifi_init_base();

    /* Try to load saved WiFi credentials */
    char ssid[33] = {0};
    char pass[65] = {0};
    ret = wifi_load_credentials(ssid, sizeof(ssid), pass, sizeof(pass));

    if (ret == ESP_OK && ssid[0] != '\0') {
        /* Credentials found - try to connect */
        ESP_LOGI(TAG, "Saved credentials found for %s, connecting...", ssid);

        lv_port_sem_take();
        ui_show();
        ui_set_status("Connecting to WiFi...");
        lv_port_sem_give();

        ret = wifi_connect(ssid, pass);
        if (ret == ESP_OK) {
            init_sntp();

            lv_port_sem_take();
            ui_set_status("");
            lv_port_sem_give();

            start_data_fetching();
        } else {
            /* Saved credentials failed - show WiFi setup */
            ESP_LOGW(TAG, "Saved credentials failed, showing WiFi setup");

            lv_port_sem_take();
            ui_wifi_show(on_wifi_connect);
            lv_port_sem_give();
        }
    } else {
        /* No saved credentials - show WiFi setup screen */
        ESP_LOGI(TAG, "No saved credentials, showing WiFi setup");

        lv_port_sem_take();
        ui_wifi_show(on_wifi_connect);
        lv_port_sem_give();
    }
}
