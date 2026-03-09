#ifndef LV_PORT_H
#define LV_PORT_H

#include "esp_err.h"

/**
 * Initialize LVGL, display driver, touch input, and start the LVGL task.
 * Must be called once at startup before any LVGL API calls.
 */
void lv_port_init(void);

/**
 * Take the LVGL mutex. Call before any LVGL API usage from outside the LVGL task.
 * Safe to call from the LVGL task itself (no-op in that case).
 */
void lv_port_sem_take(void);

/**
 * Give the LVGL mutex. Call after LVGL API usage from outside the LVGL task.
 * Safe to call from the LVGL task itself (no-op in that case).
 */
void lv_port_sem_give(void);

#endif /* LV_PORT_H */
