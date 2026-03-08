#ifndef HTTP_FETCH_H
#define HTTP_FETCH_H

#include "esp_err.h"
#include "propagation.h"

/**
 * Fetch HF propagation data from hamqsl.com and parse the XML response.
 *
 * @param data  Output: solar/geomagnetic data
 * @param bands Output: HF band conditions
 * @return ESP_OK on success, error code on failure
 */
esp_err_t fetch_propagation_data(solar_data_t *data, band_conditions_t *bands);

#endif /* HTTP_FETCH_H */
