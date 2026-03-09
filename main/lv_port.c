#include "lv_port.h"

#include "esp_heap_caps.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "lvgl.h"
#include "bsp_board.h"
#include "bsp_lcd.h"
#include "indev/indev.h"
#include "sdkconfig.h"

static const char *TAG = "lv_port";

/* Buffer allocation from PSRAM for display */
#define LV_PORT_BUFFER_MALLOC   (MALLOC_CAP_SPIRAM)
#define LV_PORT_TASK_DELAY_MS   (5)
#define LV_PORT_TASK_STACK      (4096 * 4)

#ifndef CONFIG_LCD_TASK_PRIORITY
#define CONFIG_LCD_TASK_PRIORITY 5
#endif

static lv_disp_drv_t    s_disp_drv;
static SemaphoreHandle_t s_lvgl_mutex = NULL;
static TaskHandle_t      s_lvgl_task_handle = NULL;

/* Forward declarations */
static void lv_port_disp_init(void);
static void lv_port_indev_init(void);
static void lv_port_tick_init(void);
static void lvgl_task(void *args);

/* ── Public API ─────────────────────────────────────────── */

void lv_port_init(void)
{
    /* Initialize BSP board and LCD hardware */
    bsp_board_init();

    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();
    lv_port_tick_init();

    s_lvgl_mutex = xSemaphoreCreateMutex();
    xTaskCreate(lvgl_task, "lvgl_task", LV_PORT_TASK_STACK, NULL,
                CONFIG_LCD_TASK_PRIORITY, &s_lvgl_task_handle);

    ESP_LOGI(TAG, "LVGL port initialized");
}

void lv_port_sem_take(void)
{
    TaskHandle_t task = xTaskGetCurrentTaskHandle();
    if (s_lvgl_task_handle != task) {
        xSemaphoreTake(s_lvgl_mutex, portMAX_DELAY);
    }
}

void lv_port_sem_give(void)
{
    TaskHandle_t task = xTaskGetCurrentTaskHandle();
    if (s_lvgl_task_handle != task) {
        xSemaphoreGive(s_lvgl_mutex);
    }
}

/* ── LCD flush callback ─────────────────────────────────── */

static bool lv_port_flush_ready(void)
{
    lv_disp_flush_ready(&s_disp_drv);
    return false;
}

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area,
                        lv_color_t *color_p)
{
    (void)drv;
    bsp_lcd_flush(area->x1, area->y1, area->x2 + 1, area->y2 + 1,
                  (uint8_t *)color_p);
}

/* ── Display driver init ────────────────────────────────── */

static void lv_port_disp_init(void)
{
    static lv_disp_draw_buf_t disp_buf;
    const board_res_desc_t *brd = bsp_board_get_description();

    void *buf1 = NULL;
    void *buf2 = NULL;
    int buffer_size;

#if CONFIG_LCD_AVOID_TEAR
    buffer_size = brd->LCD_WIDTH * brd->LCD_HEIGHT;
    bsp_lcd_get_frame_buffer(&buf1, &buf2);
#else
    buffer_size = brd->LCD_WIDTH * brd->LCD_HEIGHT;
    buf1 = heap_caps_malloc((size_t)buffer_size * sizeof(lv_color_t),
                            LV_PORT_BUFFER_MALLOC);
    assert(buf1);
#endif

    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, buffer_size);

    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res   = brd->LCD_WIDTH;
    s_disp_drv.ver_res   = brd->LCD_HEIGHT;
    s_disp_drv.flush_cb  = disp_flush;
    s_disp_drv.draw_buf  = &disp_buf;

#if CONFIG_LCD_LVGL_FULL_REFRESH
    s_disp_drv.full_refresh = 1;
#elif CONFIG_LCD_LVGL_DIRECT_MODE
    s_disp_drv.direct_mode = 1;
#endif

    bsp_lcd_set_cb(lv_port_flush_ready, NULL);

    lv_disp_drv_register(&s_disp_drv);
}

/* ── Touch input driver init ────────────────────────────── */

static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    (void)indev_drv;
    static uint16_t last_x = 0, last_y = 0;

    indev_data_t indev_data;
    if (ESP_OK != indev_get_major_value(&indev_data)) {
        data->state = LV_INDEV_STATE_REL;
        data->point.x = last_x;
        data->point.y = last_y;
        return;
    }

    if (indev_data.pressed) {
        data->state   = LV_INDEV_STATE_PR;
        data->point.x = CONFIG_LCD_EVB_SCREEN_WIDTH - indev_data.x;
        data->point.y = CONFIG_LCD_EVB_SCREEN_HEIGHT - indev_data.y;
        last_x = data->point.x;
        last_y = data->point.y;
    } else {
        data->state   = LV_INDEV_STATE_REL;
        data->point.x = last_x;
        data->point.y = last_y;
    }
}

static void lv_port_indev_init(void)
{
    const board_res_desc_t *brd = bsp_board_get_description();

    if (brd->BSP_INDEV_IS_TP) {
        static lv_indev_drv_t indev_drv_tp;
        lv_indev_drv_init(&indev_drv_tp);
        indev_drv_tp.type    = LV_INDEV_TYPE_POINTER;
        indev_drv_tp.read_cb = touchpad_read;
        lv_indev_drv_register(&indev_drv_tp);
        ESP_LOGI(TAG, "Touchpad input registered");
    }
}

/* ── LVGL tick timer ────────────────────────────────────── */

static void lv_tick_inc_cb(void *data)
{
    uint32_t tick_ms = *((uint32_t *)data);
    lv_tick_inc(tick_ms);
}

static void lv_port_tick_init(void)
{
    static uint32_t tick_inc_period_ms = 2;
    const esp_timer_create_args_t timer_args = {
        .callback       = lv_tick_inc_cb,
        .name           = "lv_tick",
        .arg            = &tick_inc_period_ms,
        .dispatch_method = ESP_TIMER_TASK,
        .skip_unhandled_events = true,
    };

    esp_timer_handle_t timer;
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, tick_inc_period_ms * 1000));
}

/* ── LVGL task ──────────────────────────────────────────── */

static void lvgl_task(void *args)
{
    (void)args;
    for (;;) {
        xSemaphoreTake(s_lvgl_mutex, portMAX_DELAY);
        lv_task_handler();
        xSemaphoreGive(s_lvgl_mutex);
        vTaskDelay(pdMS_TO_TICKS(LV_PORT_TASK_DELAY_MS));
    }
}
