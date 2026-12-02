#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double ambient_temp_c;
    double wind_gust_ms;
    double solar_rad_wm2;
    double precip_mm_hr;
} WeatherSnapshot;

static void eval_dynamic_line_rating(const WeatherSnapshot *w, double *out_sag_pct,
                                     double *out_therm_derate) {
    /* IEEE 738 simplified convective/radiative ampacity proxy */
    double t_cond_max = 75.0;
    double dt = t_cond_max - w->ambient_temp_c;
    if (dt < 10.0) dt = 10.0;
    double wind_cool = sqrt(w->wind_gust_ms > 0.6 ? w->wind_gust_ms : 0.6);
    double solar_heat = w->solar_rad_wm2 * 0.015;
    double amp_ratio = sqrt((dt * wind_cool - solar_heat * 0.1) / 55.0);
    if (amp_ratio < 0.60) amp_ratio = 0.60;
    if (amp_ratio > 1.08) amp_ratio = 1.08;

    *out_sag_pct = ph_clamp_f64(amp_ratio * 100.0, 65.0, 100.0);
    *out_therm_derate = (w->ambient_temp_c > 28.0) ? ((w->ambient_temp_c - 28.0) * 0.85) : 0.0;
}

static double eval_storm_corridor_trip(const WeatherSnapshot *w, const PhDisruptionProfile *dp) {
    double gust_excess = (w->wind_gust_ms > 18.0) ? ((w->wind_gust_ms - 18.0) / 25.0) : 0.0;
    double ice_load = (w->ambient_temp_c < 2.0 && w->precip_mm_hr > 5.0) ? 0.12 : 0.0;
    double base_p = 0.015 + gust_excess * 0.42 + ice_load + 0.035 * (dp->outage_mult - 1.0);
    return ph_clamp_f64(base_p, 0.0, 0.85);
}

void ph_weather_extremes_derate_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m,
                                     PhWeatherDerateResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    (void)reg;

    double sum_therm = 0.0, sum_sag = 0.0, sum_storm = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        WeatherSnapshot w;
        double diurn = sin(((double)hr - 8.0) / 24.0 * 6.283185307);
        w.ambient_temp_c = ((d == 3) ? 38.0 : ((d == 4) ? 12.0 : 21.0)) + 5.0 * diurn;
        w.wind_gust_ms = ((d == 4) ? 26.0 : 7.5) + 3.0 * cos((double)hr / 6.0);
        w.solar_rad_wm2 = (hr >= 6 && hr <= 18) ? (850.0 * sin((double)(hr - 6) / 12.0 * 3.14159265)) : 0.0;
        w.precip_mm_hr = (d == 4) ? 14.0 : 0.5;

        double sag = 100.0, th = 0.0;
        eval_dynamic_line_rating(&w, &sag, &th);
        sum_sag += sag;
        sum_therm += th;
        sum_storm += eval_storm_corridor_trip(&w, dp);
    }

    double drought_loss = (1.0 - dp->hydro_mult) * 42.0 +
                          ((double)mr->variability_bps / 3500.0) * 3.0;
    out->heatwave_thermal_derate_pct = ph_clamp_f64(sum_therm / 24.0, 0.0, 25.0);
    out->line_sag_limit_pct = ph_clamp_f64(sum_sag / 24.0, 65.0, 100.0);
    out->storm_trip_prob = ph_clamp_f64(sum_storm / 24.0, 0.0, 0.85);
    out->drought_head_loss_pct = ph_clamp_f64(drought_loss, 0.0, 60.0);
}
