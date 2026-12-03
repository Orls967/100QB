#include "validation.h"
#include "registry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool ep_validate_reference_trace(const char *out_dir, uint32_t expected_steps,
                                 uint32_t *valid_rows, uint32_t *unbalanced) {
    *valid_rows = 0U;
    *unbalanced = 0U;
    char path[512];
    snprintf(path, sizeof(path), "%s/traces/trace_all_015e.csv", out_dir);
    FILE *fp = fopen(path, "r");
    if (!fp) return false;

    char line[1024];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return false;
    }

    uint32_t row_idx = 0U;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\0' || line[0] == '\n') continue;
        unsigned sc = 0U, st = 0U, rr = 0U;
        char src_id[32] = {0}, dst_id[32] = {0}, src_eco[48] = {0}, dst_eco[48] = {0};
        long long off = 0, txo = 0, txi = 0, trl = 0, ret = 0, rej = 0, lst = 0, qrn = 0;
        int parsed = sscanf(line, "%u,%u,%31[^,],%31[^,],%47[^,],%47[^,],%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%u",
                            &sc, &st, src_id, dst_id, src_eco, dst_eco,
                            &off, &txo, &txi, &trl, &ret, &rej, &lst, &qrn, &rr);
        if (parsed == 15 && st < expected_steps && strcmp(src_id, dst_id) != 0) {
            (*valid_rows)++;
            if (off != (txo + ret + rej + lst + qrn) || txo != (txi + trl)) {
                (*unbalanced)++;
            }
        }
        row_idx++;
    }
    fclose(fp);
    return (*valid_rows == expected_steps && *unbalanced == 0U && row_idx == expected_steps);
}

EpValidation ep_validate_outputs(const char *out_dir, uint32_t expected_rows,
                                 uint32_t expected_svgs) {
    EpValidation v = {0};
    char path[512];
    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(path, "r");
    if (fp) {
        char line[2048];
        if (fgets(line, sizeof(line), fp)) {
            uint32_t cols = 1U;
            for (char *p = line; *p; ++p) {
                if (*p == ',') cols++;
            }
            v.csv_columns = cols;
        }
        while (fgets(line, sizeof(line), fp)) {
            if (line[0] != '\0' && line[0] != '\n') v.csv_rows++;
        }
        fclose(fp);
    }

    for (uint32_t s = 0U; s < expected_svgs; ++s) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%04u.svg", out_dir, (unsigned)s);
        FILE *sf = fopen(path, "rb");
        if (!sf) continue;
        fseek(sf, 0, SEEK_END);
        long sz = ftell(sf);
        fseek(sf, 0, SEEK_SET);
        char head[128] = {0};
        size_t nr = fread(head, 1, sizeof(head) - 1U, sf);
        fclose(sf);
        if (nr > 4U && strstr(head, "<svg") != NULL) v.svg_valid_xml++;
        if (sz > 15360L) v.svg_oversized++;
    }

    bool trace_ok = ep_validate_reference_trace(out_dir, EP_NUM_STEPS,
                                                &v.trace_rows_valid, &v.trace_unbalanced);
    v.valid_schema = (v.csv_rows == expected_rows) && (v.csv_columns == 25U) &&
                     (v.svg_valid_xml == expected_svgs) && (v.svg_oversized == 0U) && trace_ok;
    return v;
}
