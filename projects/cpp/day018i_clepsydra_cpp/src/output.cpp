#include "output.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <cstdio>
#include <fstream>
#include <vector>

namespace clepsydra {

const char* CSV_HEADER =
    "_scenario,disruption,demand_regime,energy_regime,cap_level,rule,policy,"
    "delivered_water_unit,unmet_demand_unit,desalinated_water_unit,recycled_water_unit,"
    "consumed_energy_unit,energy_cost_unit,brine_discharge_unit,treatment_energy_unit,"
    "peak_demand_unit,equity_gap_ratio,storage_utilization_ratio,median_recovery_tick,"
    "pair_flux_index,water_residual,energy_residual,brine_residual,"
    "observed_pairs,missing_pairs,self_pairs\n";

void format_scenario_row(const ScenarioRow& r, std::string& buf) {
    buf.clear();
    char head[256];
    const int hn = std::snprintf(
        head, sizeof(head), "sc_%05zu,%s,%s,%s,%s,%s,%s,",
        r.scenario_id,
        disruption_name(r.disruption),
        demand_regime_name(r.demand_regime),
        energy_regime_name(r.energy_regime),
        cap_level_name(r.cap_level),
        rule_name(r.rule),
        policy_name(r.policy));
    buf.append(head, static_cast<std::size_t>(hn));

    append_f64(buf, r.delivered_water_unit, 2); buf.push_back(',');
    append_f64(buf, r.unmet_demand_unit, 2); buf.push_back(',');
    append_f64(buf, r.desalinated_water_unit, 2); buf.push_back(',');
    append_f64(buf, r.recycled_water_unit, 2); buf.push_back(',');
    append_f64(buf, r.consumed_energy_unit, 2); buf.push_back(',');
    append_f64(buf, r.energy_cost_unit, 4); buf.push_back(',');
    append_f64(buf, r.brine_discharge_unit, 2); buf.push_back(',');
    append_f64(buf, r.treatment_energy_unit, 2); buf.push_back(',');
    append_f64(buf, r.peak_demand_unit, 2); buf.push_back(',');
    append_f64(buf, r.equity_gap_ratio, 6); buf.push_back(',');
    append_f64(buf, r.storage_utilization_ratio, 6); buf.push_back(',');
    append_f64(buf, r.median_recovery_tick, 4); buf.push_back(',');
    append_f64(buf, r.pair_flux_index, 4);

    char tail[192];
    const int tn = std::snprintf(
        tail, sizeof(tail), ",%lld,%lld,%lld,%zu,%zu,%zu\n",
        static_cast<long long>(r.water_residual),
        static_cast<long long>(r.energy_residual),
        static_cast<long long>(r.brine_residual),
        r.observed_pairs, r.missing_pairs, r.self_pairs);
    buf.append(tail, static_cast<std::size_t>(tn));
}

std::string hash_scenarios_csv(const std::vector<ScenarioRow>& rows) {
    Fnv1a h;
    std::string hdr(CSV_HEADER);
    h.update_str(hdr);
    std::string line;
    line.reserve(512);
    for (const auto& r : rows) {
        format_scenario_row(r, line);
        h.update_str(line);
    }
    return h.hex();
}

std::string write_scenarios_csv(const std::string& out_dir, const std::vector<ScenarioRow>& rows, bool write_samples) {
    const std::string csv_path = out_dir + "/scenarios_all.csv";
    std::ofstream ofs(csv_path, std::ios::binary);
    std::vector<char> io_buf(1U << 20);
    ofs.rdbuf()->pubsetbuf(io_buf.data(), static_cast<std::streamsize>(io_buf.size()));

    std::string hdr(CSV_HEADER);
    ofs.write(hdr.data(), static_cast<std::streamsize>(hdr.size()));

    Fnv1a h;
    h.update_str(hdr);

    const std::size_t comma_pos = hdr.find(',');
    const std::string hdr_no_sc = (comma_pos != std::string::npos) ? hdr.substr(comma_pos + 1) : hdr;

    std::string line;
    line.reserve(512);
    for (std::size_t idx = 0; idx < rows.size(); ++idx) {
        format_scenario_row(rows[idx], line);
        ofs.write(line.data(), static_cast<std::streamsize>(line.size()));
        h.update_str(line);

        if (write_samples && idx < 60) {
            char spath[256];
            std::snprintf(spath, sizeof(spath), "%s/samples/sc_%05zu.csv", out_dir.c_str(), idx);
            std::ofstream sfs(spath, std::ios::binary);
            sfs.write(hdr_no_sc.data(), static_cast<std::streamsize>(hdr_no_sc.size()));
            const std::size_t lc = line.find(',');
            const std::string lno = (lc != std::string::npos) ? line.substr(lc + 1) : line;
            sfs.write(lno.data(), static_cast<std::streamsize>(lno.size()));
        }
    }
    ofs.flush();
    return h.hex();
}

void write_traces_csv(const std::string& out_dir, const std::vector<TraceEntry>& traces) {
    const std::string tpath = out_dir + "/traces/trace_sentinel_018i.csv";
    std::ofstream ofs(tpath, std::ios::binary);
    ofs << "scenario_id,tick,eco_id,tank_water,battery_energy,brine_stock,event_tag\n";
    for (const auto& t : traces) {
        ofs << t.scenario_id << ',' << t.tick << ',' << t.eco_id << ','
            << t.tank_water << ',' << t.battery_energy << ',' << t.brine_stock << ','
            << t.event_tag << '\n';
    }
}

} // namespace clepsydra
