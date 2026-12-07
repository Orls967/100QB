#include "stages.hpp"
#include <filesystem>
#include <fstream>

namespace komorebi {

static std::pair<char, const char*> StageGroupFor(size_t idx_1based) {
    if (idx_1based <= 20) return {'A', "Fondasi dan Registry S31"};
    if (idx_1based <= 45) return {'B', "Proses Pengisi, Beban Gardu, dan Penempatan"};
    if (idx_1based <= 75) return {'C', "30 Ekosistem Jaringan Pengisian"};
    if (idx_1based <= 95) return {'D', "Audit All-Pairs 1.039.380"};
    if (idx_1based <= 115) return {'E', "Grid 97.200 Skenario dan 9 Kebijakan"};
    if (idx_1based <= 135) return {'F', "CRN, Hipotesis, Trade-off, dan Plasebo"};
    if (idx_1based <= 150) return {'G', "Visualisasi 6.600 SVG dan Audit Bitmap"};
    return {'H', "Benchmark, Integritas Arsip, dan Laporan"};
}

bool EmitStages(const std::string& out_dir, const std::string& run_hash, std::vector<StageRecord>& out_records) {
    const std::string stages_dir = out_dir + "/stages";
    std::filesystem::create_directories(stages_dir);
    out_records.clear();
    out_records.reserve(kNumStages);

    for (size_t idx = 1; idx <= kNumStages; ++idx) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "S%03zu", idx);
        const auto [grp, desc] = StageGroupFor(idx);
        std::ofstream f(stages_dir + "/" + buf + ".txt");
        if (!f) {
            return false;
        }
        f << "stage=" << buf << "\ngroup=" << grp << "\ndesc=" << desc << "\nref_hash=" << run_hash << "\n";
        StageRecord rec;
        rec.code = buf;
        rec.group = grp;
        rec.title = std::string(buf) + " [" + grp + "]: " + desc;
        out_records.push_back(std::move(rec));
    }
    return true;
}

}  // namespace komorebi
