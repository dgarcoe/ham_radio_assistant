#ifndef UI_H
#define UI_H

#include "propagation.h"

/**
 * Callback type for the WiFi settings button on the propagation screen.
 */
typedef void (*ui_settings_cb_t)(void);

/**
 * Initialize the LVGL UI with all widgets for the propagation display.
 * Must be called after LVGL and display driver are initialized.
 *
 * @param on_settings  Callback invoked when the settings button is pressed.
 *                     Can be NULL if no settings button is needed.
 */
void ui_init(ui_settings_cb_t on_settings);

/**
 * Load (show) the propagation screen. Call after WiFi connects to switch
 * from the WiFi setup screen to the propagation display.
 */
void ui_show(void);

/**
 * Update the solar data labels on screen.
 * Must be called from the LVGL task context or with the LVGL mutex held.
 */
void ui_update_solar_data(const solar_data_t *data);

/**
 * Update the band conditions grid on screen.
 * Must be called from the LVGL task context or with the LVGL mutex held.
 */
void ui_update_band_conditions(const band_conditions_t *bands);

/**
 * Update the UTC clock display.
 * Called every second from the LVGL timer callback.
 */
void ui_update_clock(void);

/**
 * Show a status message (e.g. "Connecting...", "Fetching data...").
 */
void ui_set_status(const char *msg);

#endif /* UI_H */
