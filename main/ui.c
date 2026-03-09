#include "ui.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "ui";

/* ── Colors ─────────────────────────────────────────────── */
#define COLOR_BG         lv_color_hex(0x1A1A2E)   /* Dark navy background */
#define COLOR_PANEL      lv_color_hex(0x16213E)   /* Panel background */
#define COLOR_TITLE      lv_color_hex(0xE94560)   /* Red accent for title */
#define COLOR_TEXT       lv_color_hex(0xEEEEEE)   /* Light text */
#define COLOR_TEXT_DIM   lv_color_hex(0x888888)   /* Dimmed text */
#define COLOR_GOOD       lv_color_hex(0x00C853)   /* Green */
#define COLOR_FAIR       lv_color_hex(0xFFD600)   /* Yellow */
#define COLOR_POOR       lv_color_hex(0xFF1744)   /* Red */
#define COLOR_CLOSED     lv_color_hex(0x555555)   /* Dark gray */
#define COLOR_INDEX_BG   lv_color_hex(0x0F3460)   /* Index box background */
#define COLOR_BAND_HDR   lv_color_hex(0x533483)   /* Band header purple */
#define COLOR_BTN        lv_color_hex(0x0F3460)   /* Button background */

/* ── Widget handles ─────────────────────────────────────── */
static lv_obj_t *s_prop_scr = NULL; /* Propagation screen object */
static lv_obj_t *lbl_clock;
static lv_obj_t *lbl_updated;
static lv_obj_t *lbl_sfi_val;
static lv_obj_t *lbl_sn_val;
static lv_obj_t *lbl_a_val;
static lv_obj_t *lbl_k_val;
static lv_obj_t *lbl_xray;
static lv_obj_t *lbl_geomag;
static lv_obj_t *lbl_wind;
static lv_obj_t *lbl_signal_noise;
static lv_obj_t *lbl_status;

/* Band condition cells: [band][time_period] */
static lv_obj_t *band_cells[NUM_BANDS][NUM_TIME_PERIODS];

/* Settings button callback */
static ui_settings_cb_t s_settings_cb = NULL;

static void settings_btn_cb(lv_event_t *e)
{
    (void)e;
    if (s_settings_cb != NULL) {
        s_settings_cb();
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

/* ── Helper: create an index box (SFI, SN, A, K) ───────── */
static lv_obj_t *create_index_box(lv_obj_t *parent, const char *title,
                                  lv_obj_t **value_label)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_set_size(box, 105, 70);
    lv_obj_set_style_bg_color(box, COLOR_INDEX_BG, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(box, 8, 0);
    lv_obj_set_style_border_width(box, 0, 0);
    lv_obj_set_style_pad_all(box, 4, 0);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);

    create_label(box, title, &lv_font_montserrat_12, COLOR_TEXT_DIM);

    *value_label = create_label(box, "--", &lv_font_montserrat_28, COLOR_TEXT);

    return box;
}

/* ── Helper: get color for a band condition ─────────────── */
static lv_color_t condition_color(band_condition_t cond)
{
    switch (cond) {
    case BAND_GOOD:   return COLOR_GOOD;
    case BAND_FAIR:   return COLOR_FAIR;
    case BAND_POOR:   return COLOR_POOR;
    case BAND_CLOSED: return COLOR_CLOSED;
    default:          return COLOR_TEXT_DIM;
    }
}

/* ── Helper: get text for a band condition ──────────────── */
static const char *condition_text(band_condition_t cond)
{
    switch (cond) {
    case BAND_GOOD:   return "Good";
    case BAND_FAIR:   return "Fair";
    case BAND_POOR:   return "Poor";
    case BAND_CLOSED: return "Closed";
    default:          return "---";
    }
}

/* ── Create a band condition cell ───────────────────────── */
static lv_obj_t *create_band_cell(lv_obj_t *parent, int width)
{
    lv_obj_t *cell = lv_obj_create(parent);
    lv_obj_set_size(cell, width, 38);
    lv_obj_set_style_bg_color(cell, COLOR_CLOSED, 0);
    lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(cell, 6, 0);
    lv_obj_set_style_border_width(cell, 0, 0);
    lv_obj_set_style_pad_all(cell, 0, 0);

    lv_obj_t *lbl = create_label(cell, "---", &lv_font_montserrat_16, COLOR_TEXT);
    lv_obj_center(lbl);

    return cell;
}

/* ── UI INIT ────────────────────────────────────────────── */
void ui_init(ui_settings_cb_t on_settings)
{
    s_settings_cb = on_settings;

    /* Create propagation screen */
    s_prop_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_prop_scr, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(s_prop_scr, LV_OPA_COVER, 0);

    lv_obj_t *scr = s_prop_scr;

    /* Content container */
    lv_obj_t *cont = lv_obj_create(scr);
    lv_obj_set_size(cont, 470, 470);
    lv_obj_center(cont);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_style_pad_all(cont, 5, 0);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(cont, 4, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

    /* ── Row 1: Title ───────────────────────────────────── */
    lv_obj_t *lbl_title = create_label(cont, "HF PROPAGATION",
                                       &lv_font_montserrat_24, COLOR_TITLE);
    lv_obj_set_width(lbl_title, LV_PCT(100));
    lv_obj_set_style_text_align(lbl_title, LV_TEXT_ALIGN_CENTER, 0);

    /* ── Row 2: Clock + Updated ─────────────────────────── */
    lv_obj_t *row_time = lv_obj_create(cont);
    lv_obj_set_size(row_time, LV_PCT(100), 30);
    lv_obj_set_style_bg_opa(row_time, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row_time, 0, 0);
    lv_obj_set_style_pad_all(row_time, 0, 0);
    lv_obj_clear_flag(row_time, LV_OBJ_FLAG_SCROLLABLE);

    lbl_clock = create_label(row_time, "UTC: --:--:--",
                             &lv_font_montserrat_16, COLOR_TEXT);
    lv_obj_align(lbl_clock, LV_ALIGN_LEFT_MID, 0, 0);

    lbl_updated = create_label(row_time, "Updated: ---",
                               &lv_font_montserrat_12, COLOR_TEXT_DIM);
    lv_obj_align(lbl_updated, LV_ALIGN_RIGHT_MID, 0, 0);

    /* ── Row 3: Solar Indices (SFI, SN, A, K) ───────────── */
    lv_obj_t *row_indices = lv_obj_create(cont);
    lv_obj_set_size(row_indices, LV_PCT(100), 78);
    lv_obj_set_style_bg_opa(row_indices, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row_indices, 0, 0);
    lv_obj_set_style_pad_all(row_indices, 0, 0);
    lv_obj_set_flex_flow(row_indices, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row_indices, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(row_indices, LV_OBJ_FLAG_SCROLLABLE);

    create_index_box(row_indices, "SFI", &lbl_sfi_val);
    create_index_box(row_indices, "SN",  &lbl_sn_val);
    create_index_box(row_indices, "A",   &lbl_a_val);
    create_index_box(row_indices, "K",   &lbl_k_val);

    /* ── Row 4: X-Ray, GeoMag, Solar Wind ───────────────── */
    lv_obj_t *row_extra = lv_obj_create(cont);
    lv_obj_set_size(row_extra, LV_PCT(100), 30);
    lv_obj_set_style_bg_color(row_extra, COLOR_PANEL, 0);
    lv_obj_set_style_bg_opa(row_extra, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row_extra, 6, 0);
    lv_obj_set_style_border_width(row_extra, 0, 0);
    lv_obj_set_style_pad_all(row_extra, 2, 0);
    lv_obj_set_flex_flow(row_extra, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row_extra, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(row_extra, LV_OBJ_FLAG_SCROLLABLE);

    lbl_xray   = create_label(row_extra, "X-Ray: ---",
                              &lv_font_montserrat_12, COLOR_TEXT);
    lbl_geomag = create_label(row_extra, "GeoMag: ---",
                              &lv_font_montserrat_12, COLOR_TEXT);
    lbl_wind   = create_label(row_extra, "Wind: ---",
                              &lv_font_montserrat_12, COLOR_TEXT);

    /* ── Row 5: Band Conditions Title ───────────────────── */
    lv_obj_t *lbl_band_title = create_label(cont, "BAND CONDITIONS",
                                            &lv_font_montserrat_18, COLOR_TEXT);
    lv_obj_set_width(lbl_band_title, LV_PCT(100));
    lv_obj_set_style_text_align(lbl_band_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(lbl_band_title, 4, 0);

    /* ── Row 6: Band header (Band / Day / Night) ────────── */
    lv_obj_t *row_band_hdr = lv_obj_create(cont);
    lv_obj_set_size(row_band_hdr, LV_PCT(100), 28);
    lv_obj_set_style_bg_color(row_band_hdr, COLOR_BAND_HDR, 0);
    lv_obj_set_style_bg_opa(row_band_hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row_band_hdr, 6, 0);
    lv_obj_set_style_border_width(row_band_hdr, 0, 0);
    lv_obj_set_style_pad_all(row_band_hdr, 0, 0);
    lv_obj_clear_flag(row_band_hdr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *h1 = create_label(row_band_hdr, "Band",
                                &lv_font_montserrat_14, COLOR_TEXT);
    lv_obj_align(h1, LV_ALIGN_LEFT_MID, 30, 0);

    lv_obj_t *h2 = create_label(row_band_hdr, "Day",
                                &lv_font_montserrat_14, COLOR_TEXT);
    lv_obj_align(h2, LV_ALIGN_CENTER, -50, 0);

    lv_obj_t *h3 = create_label(row_band_hdr, "Night",
                                &lv_font_montserrat_14, COLOR_TEXT);
    lv_obj_align(h3, LV_ALIGN_CENTER, 100, 0);

    /* ── Rows 7-10: Band condition rows ─────────────────── */
    for (int i = 0; i < NUM_BANDS; i++) {
        lv_obj_t *row = lv_obj_create(cont);
        lv_obj_set_size(row, LV_PCT(100), 42);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(row, 0, 0);
        lv_obj_set_style_pad_all(row, 2, 0);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        /* Band name label */
        lv_obj_t *lbl_name = create_label(row, band_names[i],
                                          &lv_font_montserrat_16, COLOR_TEXT);
        lv_obj_align(lbl_name, LV_ALIGN_LEFT_MID, 10, 0);

        /* Day cell */
        band_cells[i][TIME_DAY] = create_band_cell(row, 140);
        lv_obj_align(band_cells[i][TIME_DAY], LV_ALIGN_CENTER, -50, 0);

        /* Night cell */
        band_cells[i][TIME_NIGHT] = create_band_cell(row, 140);
        lv_obj_align(band_cells[i][TIME_NIGHT], LV_ALIGN_CENTER, 100, 0);
    }

    /* ── Row 11: Signal Noise ───────────────────────────── */
    lbl_signal_noise = create_label(cont, "Signal Noise: ---",
                                    &lv_font_montserrat_14, COLOR_TEXT_DIM);
    lv_obj_set_width(lbl_signal_noise, LV_PCT(100));
    lv_obj_set_style_text_align(lbl_signal_noise, LV_TEXT_ALIGN_CENTER, 0);

    /* ── Row 12: Attribution ────────────────────────────── */
    lv_obj_t *lbl_credit = create_label(cont, "Data: hamqsl.com / N0NBH",
                                        &lv_font_montserrat_10, COLOR_TEXT_DIM);
    lv_obj_set_width(lbl_credit, LV_PCT(100));
    lv_obj_set_style_text_align(lbl_credit, LV_TEXT_ALIGN_CENTER, 0);

    /* ── Status label (overlaid at bottom) ──────────────── */
    lbl_status = create_label(scr, "", &lv_font_montserrat_14, COLOR_FAIR);
    lv_obj_align(lbl_status, LV_ALIGN_BOTTOM_MID, 0, -5);

    /* ── WiFi settings button (top-right corner) ────────── */
    if (on_settings != NULL) {
        lv_obj_t *btn_wifi = lv_btn_create(scr);
        lv_obj_set_size(btn_wifi, 60, 30);
        lv_obj_align(btn_wifi, LV_ALIGN_TOP_RIGHT, -5, 5);
        lv_obj_set_style_bg_color(btn_wifi, COLOR_BTN, 0);
        lv_obj_set_style_bg_opa(btn_wifi, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(btn_wifi, 6, 0);
        lv_obj_add_event_cb(btn_wifi, settings_btn_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t *btn_lbl = create_label(btn_wifi, "WiFi",
                                         &lv_font_montserrat_12, COLOR_TEXT);
        lv_obj_center(btn_lbl);
    }

    ESP_LOGI(TAG, "UI initialized");
}

void ui_show(void)
{
    if (s_prop_scr != NULL) {
        lv_scr_load(s_prop_scr);
    }
}

/* ── Update Functions ───────────────────────────────────── */

void ui_update_solar_data(const solar_data_t *data)
{
    char buf[64];

    snprintf(buf, sizeof(buf), "%d", data->sfi);
    lv_label_set_text(lbl_sfi_val, buf);

    snprintf(buf, sizeof(buf), "%d", data->sunspots);
    lv_label_set_text(lbl_sn_val, buf);

    snprintf(buf, sizeof(buf), "%d", data->a_index);
    lv_label_set_text(lbl_a_val, buf);

    snprintf(buf, sizeof(buf), "%d", data->k_index);
    lv_label_set_text(lbl_k_val, buf);

    /* Color K-index based on severity */
    lv_color_t k_color = COLOR_GOOD;
    if (data->k_index >= 5) {
        k_color = COLOR_POOR;
    } else if (data->k_index >= 3) {
        k_color = COLOR_FAIR;
    }
    lv_obj_set_style_text_color(lbl_k_val, k_color, 0);

    /* Color A-index */
    lv_color_t a_color = COLOR_GOOD;
    if (data->a_index >= 30) {
        a_color = COLOR_POOR;
    } else if (data->a_index >= 15) {
        a_color = COLOR_FAIR;
    }
    lv_obj_set_style_text_color(lbl_a_val, a_color, 0);

    snprintf(buf, sizeof(buf), "X-Ray: %s", data->xray);
    lv_label_set_text(lbl_xray, buf);

    snprintf(buf, sizeof(buf), "GeoMag: %s", data->geomag_field);
    lv_label_set_text(lbl_geomag, buf);

    snprintf(buf, sizeof(buf), "Wind: %.0f", data->solar_wind);
    lv_label_set_text(lbl_wind, buf);

    snprintf(buf, sizeof(buf), "Signal Noise: %s", data->signal_noise);
    lv_label_set_text(lbl_signal_noise, buf);

    snprintf(buf, sizeof(buf), "Updated: %s", data->updated);
    lv_label_set_text(lbl_updated, buf);
}

void ui_update_band_conditions(const band_conditions_t *bands)
{
    for (int b = 0; b < NUM_BANDS; b++) {
        for (int t = 0; t < NUM_TIME_PERIODS; t++) {
            band_condition_t cond = bands->conditions[b][t];
            lv_obj_t *cell = band_cells[b][t];

            /* Update background color */
            lv_obj_set_style_bg_color(cell, condition_color(cond), 0);

            /* Update text in the child label (first child) */
            lv_obj_t *lbl = lv_obj_get_child(cell, 0);
            if (lbl != NULL) {
                lv_label_set_text(lbl, condition_text(cond));

                /* Use dark text on bright backgrounds for readability */
                if (cond == BAND_GOOD || cond == BAND_FAIR) {
                    lv_obj_set_style_text_color(lbl, lv_color_hex(0x1A1A1A), 0);
                } else {
                    lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
                }
            }
        }
    }
}

void ui_update_clock(void)
{
    time_t now;
    struct tm timeinfo;
    char buf[32];

    time(&now);
    gmtime_r(&now, &timeinfo);

    if (timeinfo.tm_year > (2020 - 1900)) {
        snprintf(buf, sizeof(buf), "UTC: %02d:%02d:%02d",
                 timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    } else {
        snprintf(buf, sizeof(buf), "UTC: --:--:--");
    }

    lv_label_set_text(lbl_clock, buf);
}

void ui_set_status(const char *msg)
{
    if (msg != NULL && msg[0] != '\0') {
        lv_label_set_text(lbl_status, msg);
        lv_obj_clear_flag(lbl_status, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(lbl_status, LV_OBJ_FLAG_HIDDEN);
    }
}
