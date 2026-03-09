#include "ui_wifi.h"

#include <string.h>
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "ui_wifi";

/* ── Colors (matching propagation screen theme) ─────────── */
#define COLOR_BG        lv_color_hex(0x1A1A2E)
#define COLOR_PANEL     lv_color_hex(0x16213E)
#define COLOR_TITLE     lv_color_hex(0xE94560)
#define COLOR_TEXT      lv_color_hex(0xEEEEEE)
#define COLOR_TEXT_DIM  lv_color_hex(0x888888)
#define COLOR_BTN       lv_color_hex(0x0F3460)
#define COLOR_BTN_PR    lv_color_hex(0x533483)
#define COLOR_ERROR     lv_color_hex(0xFF1744)

/* ── Widget handles ─────────────────────────────────────── */
static lv_obj_t *s_wifi_scr     = NULL;
static lv_obj_t *s_ta_ssid      = NULL;
static lv_obj_t *s_ta_pass      = NULL;
static lv_obj_t *s_kb           = NULL;
static lv_obj_t *s_lbl_error    = NULL;
static lv_obj_t *s_btn_connect  = NULL;

static wifi_connect_cb_t s_connect_cb = NULL;

/* ── Textarea focus callback (link keyboard to active textarea) ── */
static void ta_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED) {
        if (s_kb != NULL) {
            lv_keyboard_set_textarea(s_kb, ta);
            lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
        }
    } else if (code == LV_EVENT_DEFOCUSED) {
        if (s_kb != NULL) {
            lv_keyboard_set_textarea(s_kb, NULL);
            lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/* ── Connect button callback ────────────────────────────── */
static void connect_btn_cb(lv_event_t *e)
{
    (void)e;

    if (s_ta_ssid == NULL || s_ta_pass == NULL || s_connect_cb == NULL) {
        return;
    }

    const char *ssid = lv_textarea_get_text(s_ta_ssid);
    const char *pass = lv_textarea_get_text(s_ta_pass);

    if (ssid == NULL || ssid[0] == '\0') {
        ui_wifi_set_error("Please enter SSID");
        return;
    }

    /* Clear error and disable button during connection */
    ui_wifi_set_error("");
    lv_obj_add_state(s_btn_connect, LV_STATE_DISABLED);

    /* Hide keyboard to show status better */
    if (s_kb != NULL) {
        lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    }

    ESP_LOGI(TAG, "Connect requested: SSID=%s", ssid);
    s_connect_cb(ssid, pass);

    /* Re-enable button in case connection failed and user stays on this screen */
    if (s_btn_connect != NULL) {
        lv_obj_clear_state(s_btn_connect, LV_STATE_DISABLED);
    }
}

/* ── Helper: create a styled label ──────────────────────── */
static lv_obj_t *create_label(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, font, 0);
    lv_obj_set_style_text_color(lbl, color, 0);
    return lbl;
}

/* ── Public: Show WiFi setup screen ─────────────────────── */
void ui_wifi_show(wifi_connect_cb_t on_connect)
{
    s_connect_cb = on_connect;

    /* If screen already exists, just load it */
    if (s_wifi_scr != NULL) {
        lv_scr_load(s_wifi_scr);
        return;
    }

    /* Create a new screen */
    s_wifi_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_wifi_scr, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(s_wifi_scr, LV_OPA_COVER, 0);

    /* Top container for form elements */
    lv_obj_t *cont = lv_obj_create(s_wifi_scr);
    lv_obj_set_size(cont, 460, 230);
    lv_obj_align(cont, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_style_pad_all(cont, 10, 0);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(cont, 6, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

    /* Title */
    lv_obj_t *lbl_title = create_label(cont, "WiFi Setup",
                                       &lv_font_montserrat_24, COLOR_TITLE);
    lv_obj_set_width(lbl_title, LV_PCT(100));
    lv_obj_set_style_text_align(lbl_title, LV_TEXT_ALIGN_CENTER, 0);

    /* SSID label */
    create_label(cont, "SSID:", &lv_font_montserrat_14, COLOR_TEXT);

    /* SSID text area */
    s_ta_ssid = lv_textarea_create(cont);
    lv_obj_set_size(s_ta_ssid, LV_PCT(100), 40);
    lv_textarea_set_max_length(s_ta_ssid, 32);
    lv_textarea_set_one_line(s_ta_ssid, true);
    lv_textarea_set_placeholder_text(s_ta_ssid, "Enter network name");
    lv_obj_set_style_bg_color(s_ta_ssid, COLOR_PANEL, 0);
    lv_obj_set_style_text_color(s_ta_ssid, COLOR_TEXT, 0);
    lv_obj_set_style_border_color(s_ta_ssid, COLOR_BTN, 0);
    lv_obj_add_event_cb(s_ta_ssid, ta_event_cb, LV_EVENT_ALL, NULL);

    /* Password label */
    create_label(cont, "Password:", &lv_font_montserrat_14, COLOR_TEXT);

    /* Password text area */
    s_ta_pass = lv_textarea_create(cont);
    lv_obj_set_size(s_ta_pass, LV_PCT(100), 40);
    lv_textarea_set_max_length(s_ta_pass, 64);
    lv_textarea_set_one_line(s_ta_pass, true);
    lv_textarea_set_password_mode(s_ta_pass, true);
    lv_textarea_set_placeholder_text(s_ta_pass, "Enter password");
    lv_obj_set_style_bg_color(s_ta_pass, COLOR_PANEL, 0);
    lv_obj_set_style_text_color(s_ta_pass, COLOR_TEXT, 0);
    lv_obj_set_style_border_color(s_ta_pass, COLOR_BTN, 0);
    lv_obj_add_event_cb(s_ta_pass, ta_event_cb, LV_EVENT_ALL, NULL);

    /* Connect button */
    s_btn_connect = lv_btn_create(cont);
    lv_obj_set_size(s_btn_connect, 200, 40);
    lv_obj_set_style_bg_color(s_btn_connect, COLOR_BTN, 0);
    lv_obj_set_style_bg_color(s_btn_connect, COLOR_BTN_PR, LV_STATE_PRESSED);
    lv_obj_set_style_radius(s_btn_connect, 8, 0);
    lv_obj_add_event_cb(s_btn_connect, connect_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_lbl = lv_label_create(s_btn_connect);
    lv_label_set_text(btn_lbl, "CONNECT");
    lv_obj_set_style_text_font(btn_lbl, &lv_font_montserrat_16, 0);
    lv_obj_center(btn_lbl);

    /* Error label */
    s_lbl_error = create_label(cont, "", &lv_font_montserrat_14, COLOR_ERROR);
    lv_obj_set_width(s_lbl_error, LV_PCT(100));
    lv_obj_set_style_text_align(s_lbl_error, LV_TEXT_ALIGN_CENTER, 0);

    /* Keyboard at the bottom */
    s_kb = lv_keyboard_create(s_wifi_scr);
    lv_obj_set_size(s_kb, 480, 220);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(s_kb, s_ta_ssid);
    lv_obj_set_style_bg_color(s_kb, COLOR_PANEL, 0);
    lv_obj_set_style_bg_color(s_kb, COLOR_BTN, LV_PART_ITEMS);
    lv_obj_set_style_text_color(s_kb, COLOR_TEXT, LV_PART_ITEMS);

    /* Load the WiFi screen */
    lv_scr_load(s_wifi_scr);

    ESP_LOGI(TAG, "WiFi setup screen shown");
}

void ui_wifi_set_error(const char *msg)
{
    if (s_lbl_error == NULL) {
        return;
    }
    if (msg != NULL && msg[0] != '\0') {
        lv_label_set_text(s_lbl_error, msg);
    } else {
        lv_label_set_text(s_lbl_error, "");
    }
}

void ui_wifi_destroy(void)
{
    if (s_wifi_scr == NULL) {
        return;
    }

    /* Switch back to the default (propagation) screen first */
    lv_scr_load(lv_obj_create(NULL)); /* temporary — main.c will load the real screen */

    /* Clean up */
    lv_obj_del(s_wifi_scr);
    s_wifi_scr    = NULL;
    s_ta_ssid     = NULL;
    s_ta_pass     = NULL;
    s_kb          = NULL;
    s_lbl_error   = NULL;
    s_btn_connect = NULL;
    s_connect_cb  = NULL;

    ESP_LOGI(TAG, "WiFi setup screen destroyed");
}
