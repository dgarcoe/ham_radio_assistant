#include "http_fetch.h"

#include <string.h>
#include <stdlib.h>
#include "esp_log.h"
#include "esp_http_client.h"

static const char *TAG = "http_fetch";

#define HAMQSL_URL      "http://www.hamqsl.com/solarxml.php"
#define MAX_RESPONSE_LEN 8192

/**
 * Extract text content between <tag> and </tag>.
 * Returns the number of characters copied (excluding null), or 0 if not found.
 */
static int extract_tag_value(const char *xml, const char *tag,
                             char *out, size_t out_len)
{
    char open_tag[64];
    char close_tag[64];

    snprintf(open_tag, sizeof(open_tag), "<%s>", tag);
    snprintf(close_tag, sizeof(close_tag), "</%s>", tag);

    const char *start = strstr(xml, open_tag);
    if (start == NULL) {
        return 0;
    }
    start += strlen(open_tag);

    const char *end = strstr(start, close_tag);
    if (end == NULL) {
        return 0;
    }

    size_t len = (size_t)(end - start);
    if (len >= out_len) {
        len = out_len - 1;
    }

    memcpy(out, start, len);
    out[len] = '\0';
    return (int)len;
}

/**
 * Extract an integer value from a tag. Returns 0 if not found.
 */
static int extract_tag_int(const char *xml, const char *tag)
{
    char buf[32];
    if (extract_tag_value(xml, tag, buf, sizeof(buf)) > 0) {
        return atoi(buf);
    }
    return 0;
}

/**
 * Extract a float value from a tag. Returns 0.0f if not found.
 */
static float extract_tag_float(const char *xml, const char *tag)
{
    char buf[32];
    if (extract_tag_value(xml, tag, buf, sizeof(buf)) > 0) {
        return (float)atof(buf);
    }
    return 0.0f;
}

/**
 * Convert a condition string to band_condition_t enum.
 */
static band_condition_t parse_condition_string(const char *str)
{
    if (strcasecmp(str, "Good") == 0) {
        return BAND_GOOD;
    } else if (strcasecmp(str, "Fair") == 0) {
        return BAND_FAIR;
    } else if (strcasecmp(str, "Poor") == 0) {
        return BAND_POOR;
    } else if (strstr(str, "Closed") != NULL) {
        return BAND_CLOSED;
    }
    return BAND_UNKNOWN;
}

/**
 * Map a band name string from the XML to our band index.
 * Returns -1 if not recognized.
 */
static int band_name_to_index(const char *name)
{
    if (strstr(name, "80") != NULL || strstr(name, "40") != NULL) {
        return BAND_80_40;
    } else if (strstr(name, "30") != NULL || strstr(name, "20") != NULL) {
        return BAND_30_20;
    } else if (strstr(name, "17") != NULL || strstr(name, "15") != NULL) {
        return BAND_17_15;
    } else if (strstr(name, "12") != NULL || strstr(name, "10") != NULL) {
        return BAND_12_10;
    }
    return -1;
}

/**
 * Parse <band name="XXm-YYm" time="day|night">Condition</band> elements
 * within the <calculatedconditions> section.
 */
static void parse_band_conditions(const char *xml, band_conditions_t *bands)
{
    /* Initialize all to unknown */
    memset(bands, 0, sizeof(band_conditions_t));

    const char *section = strstr(xml, "<calculatedconditions>");
    if (section == NULL) {
        ESP_LOGW(TAG, "No <calculatedconditions> found in XML");
        return;
    }

    const char *section_end = strstr(section, "</calculatedconditions>");
    if (section_end == NULL) {
        return;
    }

    /* Walk through each <band ...> element */
    const char *pos = section;
    while (pos < section_end) {
        pos = strstr(pos, "<band ");
        if (pos == NULL || pos >= section_end) {
            break;
        }

        /* Extract name attribute: name="XXm-YYm" */
        const char *name_start = strstr(pos, "name=\"");
        if (name_start == NULL || name_start >= section_end) {
            break;
        }
        name_start += 6; /* skip past name=" */
        const char *name_end = strchr(name_start, '"');
        if (name_end == NULL) {
            break;
        }

        char band_name[32];
        size_t name_len = (size_t)(name_end - name_start);
        if (name_len >= sizeof(band_name)) {
            name_len = sizeof(band_name) - 1;
        }
        memcpy(band_name, name_start, name_len);
        band_name[name_len] = '\0';

        /* Extract time attribute: time="day|night" */
        const char *time_start = strstr(pos, "time=\"");
        if (time_start == NULL || time_start >= section_end) {
            break;
        }
        time_start += 6; /* skip past time=" */
        const char *time_end = strchr(time_start, '"');
        if (time_end == NULL) {
            break;
        }

        int time_idx;
        if (strncmp(time_start, "day", 3) == 0) {
            time_idx = TIME_DAY;
        } else {
            time_idx = TIME_NIGHT;
        }

        /* Extract condition text between > and </band> */
        const char *val_start = strchr(time_end, '>');
        if (val_start == NULL) {
            break;
        }
        val_start++; /* skip past > */

        const char *val_end = strstr(val_start, "</band>");
        if (val_end == NULL) {
            break;
        }

        char condition[32];
        size_t val_len = (size_t)(val_end - val_start);
        if (val_len >= sizeof(condition)) {
            val_len = sizeof(condition) - 1;
        }
        memcpy(condition, val_start, val_len);
        condition[val_len] = '\0';

        /* Map to our data structure */
        int band_idx = band_name_to_index(band_name);
        if (band_idx >= 0) {
            bands->conditions[band_idx][time_idx] = parse_condition_string(condition);
            ESP_LOGD(TAG, "Band %s %s: %s", band_name,
                     time_idx == TIME_DAY ? "day" : "night", condition);
        }

        pos = val_end + 7; /* skip past </band> */
    }
}

/**
 * Parse all solar data fields from the XML response.
 */
static void parse_solar_data(const char *xml, solar_data_t *data)
{
    memset(data, 0, sizeof(solar_data_t));

    data->sfi      = extract_tag_int(xml, "solarflux");
    data->sunspots = extract_tag_int(xml, "sunspots");
    data->a_index  = extract_tag_int(xml, "aindex");
    data->k_index  = extract_tag_int(xml, "kindex");
    data->solar_wind = extract_tag_float(xml, "solarwind");

    extract_tag_value(xml, "xray",        data->xray,         sizeof(data->xray));
    extract_tag_value(xml, "geomagfield", data->geomag_field, sizeof(data->geomag_field));
    extract_tag_value(xml, "signalnoise", data->signal_noise, sizeof(data->signal_noise));
    extract_tag_value(xml, "updated",     data->updated,      sizeof(data->updated));

    ESP_LOGI(TAG, "SFI=%d SN=%d A=%d K=%d X-Ray=%s GeoMag=%s Wind=%.0f",
             data->sfi, data->sunspots, data->a_index, data->k_index,
             data->xray, data->geomag_field, data->solar_wind);
}

/* Buffer to receive HTTP response */
static char *s_response_buf = NULL;
static int s_response_len = 0;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
    case HTTP_EVENT_ON_DATA:
        if (s_response_buf != NULL) {
            int space = MAX_RESPONSE_LEN - s_response_len - 1;
            if (evt->data_len <= space) {
                memcpy(s_response_buf + s_response_len, evt->data, (size_t)evt->data_len);
                s_response_len += evt->data_len;
                s_response_buf[s_response_len] = '\0';
            }
        }
        break;
    default:
        break;
    }
    return ESP_OK;
}

esp_err_t fetch_propagation_data(solar_data_t *data, band_conditions_t *bands)
{
    if (data == NULL || bands == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Allocate response buffer */
    s_response_buf = (char *)malloc(MAX_RESPONSE_LEN);
    if (s_response_buf == NULL) {
        ESP_LOGE(TAG, "Failed to allocate response buffer");
        return ESP_ERR_NO_MEM;
    }
    s_response_len = 0;
    s_response_buf[0] = '\0';

    esp_http_client_config_t config = {
        .url = HAMQSL_URL,
        .event_handler = http_event_handler,
        .timeout_ms = 15000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        free(s_response_buf);
        s_response_buf = NULL;
        return ESP_FAIL;
    }

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP GET status=%d, len=%d", status, s_response_len);

        if (status == 200 && s_response_len > 0) {
            parse_solar_data(s_response_buf, data);
            parse_band_conditions(s_response_buf, bands);
        } else {
            ESP_LOGE(TAG, "Bad HTTP response: status=%d len=%d", status, s_response_len);
            err = ESP_FAIL;
        }
    } else {
        ESP_LOGE(TAG, "HTTP GET failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    free(s_response_buf);
    s_response_buf = NULL;
    s_response_len = 0;

    return err;
}
