use crate::assimilation::AssimilationStepOut;
use crate::scenarios::ScenarioParams;
use crate::sensing::SensingStepOut;

pub struct ForecastStepOut {
    pub forecast_error_unit: f64,
    pub forecast_delay_tick: f64,
    pub warning_lead_tick: f64,
}

pub fn update_forecast_and_warning(
    sc: &ScenarioParams,
    sens: &SensingStepOut,
    assim: &AssimilationStepOut,
) -> ForecastStepOut {
    let base_err = 18.0 * (1.0 - 0.45 * assim.coverage_ratio)
        + (assim.spurious_assimilated as f64) * 0.22
        + (assim.rejected_valid_extreme as f64) * 0.15
        + (sens.missed_event_obs as f64) * 0.35;

    let mut err_mult = 1.0;
    let mut delay = 2.0 + (sens.dropped_bw as f64) * 0.02 + (1.0 - assim.coverage_ratio) * 1.5;

    if sc.policy == 5 {
        err_mult = 0.74; // Ensemble reduces forecast error
        delay *= 1.58;   // Ensemble increases compute delay
    }

    let forecast_error = (base_err * err_mult).max(0.5);
    let warning_lead = (12.0 * assim.coverage_ratio - delay * 0.4).max(0.5);

    ForecastStepOut {
        forecast_error_unit: forecast_error,
        forecast_delay_tick: delay,
        warning_lead_tick: warning_lead,
    }
}
