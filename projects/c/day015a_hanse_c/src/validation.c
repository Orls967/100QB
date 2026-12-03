#include "validation.h"

#include <stdio.h>
#include <string.h>

HsValidationSummary hs_run_full_validation(const char *out_dir, uint32_t expected_rows) {
    HsValidationSummary v;
    memset(&v, 0, sizeof(v));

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

    for (uint32_t i = 0U; i < 4370U; ++i) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%04u.svg", out_dir, (unsigned)i);
        FILE *sf = fopen(path, "rb");
        if (!sf) continue;
        fseek(sf, 0, SEEK_END);
        long sz = ftell(sf);
        fseek(sf, 0, SEEK_SET);
        char head[64] = {0};
        size_t nr = fread(head, 1, sizeof(head) - 1U, sf);
        fclose(sf);
        if (nr > 4U && strstr(head, "<svg") != NULL) v.svg_valid_xml++;
        if (sz > 15360L) v.svg_oversized++;
    }

    v.valid_schema = (v.csv_rows == expected_rows) && (v.csv_columns == 22U) &&
                     (v.svg_valid_xml == 4370U) && (v.svg_oversized == 0U);
    return v;
}
