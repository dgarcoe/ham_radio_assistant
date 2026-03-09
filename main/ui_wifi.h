#ifndef UI_WIFI_H
#define UI_WIFI_H

/**
 * Callback type for when the user taps "Connect" on the WiFi setup screen.
 * Called with the SSID and password entered by the user.
 */
typedef void (*wifi_connect_cb_t)(const char *ssid, const char *pass);

/**
 * Show the WiFi setup screen (SSID + password text areas + keyboard).
 * Creates a new screen and loads it. The propagation screen remains in memory.
 *
 * @param on_connect  Callback invoked when the user presses Connect.
 */
void ui_wifi_show(wifi_connect_cb_t on_connect);

/**
 * Show an error message on the WiFi setup screen (e.g. "Connection failed").
 *
 * @param msg  Error text to display. Pass NULL or "" to clear.
 */
void ui_wifi_set_error(const char *msg);

/**
 * Destroy the WiFi setup screen and switch back to the propagation screen.
 */
void ui_wifi_destroy(void);

#endif /* UI_WIFI_H */
