#ifndef TF_RACE_H
#define TF_RACE_H
#include "patchtab.h"

typedef struct {
    int64_t start, last, total;
    unsigned frames, steps, submits;
} RaceWindow;
int race_tick(RaceWindow *w, int64_t now, int64_t hz);
void race_count_step(RaceWindow *w, int32_t dt);
void race_update(TfRegs *r);
int32_t race_safe_dt(int32_t dt);
int32_t race_far(uint32_t ret, int32_t near_z, int32_t far_z);
void race_guard_dt(TfRegs *r);
void race_projection(TfRegs *r);
void race_present(TfRegs *r);
void race_sample(TfRegs *r);
#endif
