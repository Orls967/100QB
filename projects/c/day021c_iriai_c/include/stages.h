#ifndef IRIAI_STAGES_H
#define IRIAI_STAGES_H

#define IRIAI_TOTAL_STAGES 165

typedef struct {
    char id[8];
    const char* group;
    char title[96];
    const char* artifact;
    const char* status;
} IriaiStage;

void iriai_build_all_stages(IriaiStage out[IRIAI_TOTAL_STAGES]);

#endif
