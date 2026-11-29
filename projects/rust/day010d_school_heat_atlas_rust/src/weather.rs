use std::f64::consts::PI;

pub const N_STEPS: usize = 672; // 7 days * 96 steps/day (15-min)
pub const STEPS_PER_DAY: usize = 96;
pub const DT_SEC: f64 = 900.0;

#[derive(Clone, Debug)]
pub struct WeatherProfile {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub t_out: Vec<f64>,   // degC at each 15-min step
    pub i_sol: Vec<f64>,   // W/m2 horizontal/aperture irradiance
    pub wave_days: usize,
    pub night_hot: bool,
}

fn build_profile(
    idx: usize,
    code: &'static str,
    name: &'static str,
    base_mean_c: f64,
    diurnal_amp_c: f64,
    wave_peak_c: f64,
    wave_start_day: usize,
    wave_days: usize,
    night_hot: bool,
    solar_peak_w_m2: f64,
) -> WeatherProfile {
    let mut t_out = Vec::with_capacity(N_STEPS);
    let mut i_sol = Vec::with_capacity(N_STEPS);

    for step in 0..N_STEPS {
        let day = step / STEPS_PER_DAY;
        let tod_hr = ((step % STEPS_PER_DAY) as f64) * 0.25;

        // Diurnal curve peaking around 14:30
        let diurnal = ((tod_hr - 8.5) * 2.0 * PI / 24.0).sin();
        let in_wave = wave_days > 0 && day >= wave_start_day && day < (wave_start_day + wave_days);
        let wave_ramp = if in_wave {
            let rel = (day - wave_start_day) as f64 + (tod_hr / 24.0);
            let span = wave_days as f64;
            let edge = ((rel / span) * PI).sin().powf(0.45);
            wave_peak_c * edge.max(0.55)
        } else {
            0.0
        };

        // Hot-night retention shifts nocturnal floor up during heatwave
        let night_boost = if in_wave && night_hot && diurnal < 0.0 {
            3.8 * (-diurnal)
        } else {
            0.0
        };

        let temp = base_mean_c + diurnal_amp_c * diurnal + wave_ramp + night_boost;
        t_out.push(temp);

        let sol = if tod_hr >= 6.0 && tod_hr <= 18.0 {
            let s = ((tod_hr - 6.0) * PI / 12.0).sin().max(0.0);
            let cloud = if in_wave { 1.0 } else { 0.85 };
            solar_peak_w_m2 * s * cloud
        } else {
            0.0
        };
        i_sol.push(sol);
    }

    WeatherProfile {
        idx,
        code,
        name,
        t_out,
        i_sol,
        wave_days,
        night_hot,
    }
}

pub fn all_profiles() -> Vec<WeatherProfile> {
    vec![
        build_profile(0, "W0", "CoolBaseline_NoWave", 23.0, 4.2, 0.0, 0, 0, false, 620.0),
        build_profile(1, "W1", "ShortWave2d_CoolNight", 24.5, 5.2, 9.5, 2, 2, false, 780.0),
        build_profile(2, "W2", "ShortWave2d_HotNight", 25.0, 4.8, 9.5, 2, 2, true, 780.0),
        build_profile(3, "W3", "MidWave4d_CoolNight", 25.2, 5.5, 10.5, 1, 4, false, 840.0),
        build_profile(4, "W4", "MidWave4d_HotNight", 25.8, 4.9, 10.5, 1, 4, true, 840.0),
        build_profile(5, "W5", "LongWave6d_CoolNight", 25.6, 5.8, 11.2, 0, 6, false, 890.0),
        build_profile(6, "W6", "LongWave6d_HotNight", 26.2, 5.0, 11.2, 0, 6, true, 890.0),
        build_profile(7, "W7", "ExtremeDome7d_HotNight", 27.0, 5.2, 12.8, 0, 7, true, 950.0),
    ]
}
