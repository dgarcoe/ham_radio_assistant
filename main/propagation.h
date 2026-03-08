#ifndef PROPAGATION_H
#define PROPAGATION_H

#include <stdint.h>

/* Number of HF band groups reported by hamqsl.com */
#define NUM_BANDS 4

/* Band condition severity levels */
typedef enum {
    BAND_UNKNOWN = 0,
    BAND_GOOD,
    BAND_FAIR,
    BAND_POOR,
    BAND_CLOSED
} band_condition_t;

/* Day/night index for band conditions array */
#define TIME_DAY   0
#define TIME_NIGHT 1
#define NUM_TIME_PERIODS 2

/* Band index constants */
#define BAND_80_40  0
#define BAND_30_20  1
#define BAND_17_15  2
#define BAND_12_10  3

/* Human-readable band names */
static const char *const band_names[NUM_BANDS] = {
    "80m-40m",
    "30m-20m",
    "17m-15m",
    "12m-10m"
};

static const char *const time_names[NUM_TIME_PERIODS] = {
    "Day",
    "Night"
};

/* Solar and geomagnetic data from hamqsl.com */
typedef struct {
    int  sfi;                   /* Solar Flux Index */
    int  sunspots;              /* Sunspot number */
    int  a_index;               /* A-Index */
    int  k_index;               /* K-Index */
    char xray[16];              /* X-Ray background level e.g. "B2.3" */
    char geomag_field[24];      /* Geomagnetic field e.g. "Quiet" */
    float solar_wind;           /* Solar wind speed km/s */
    char signal_noise[16];      /* Signal noise level e.g. "S0-S1" */
    char updated[48];           /* Last update timestamp from feed */
} solar_data_t;

/* Band conditions: 4 bands x 2 time periods (day/night) */
typedef struct {
    band_condition_t conditions[NUM_BANDS][NUM_TIME_PERIODS];
} band_conditions_t;

#endif /* PROPAGATION_H */
