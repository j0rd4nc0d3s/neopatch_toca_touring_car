#ifndef TF_RACE_H
#define TF_RACE_H
#include "patchtab.h"

typedef struct {
    int64_t start, last, total;
    unsigned frames, steps, submits, animation_ticks, air_ticks;
    unsigned high_peak, rain_calls;
    int64_t rain_total;
} RaceWindow;
int32_t race_rain_step(int32_t step, int32_t dt);
void race_rain(TfRegs *r);
void race_log_rain(TfRegs *r);
void race_log_grid(TfRegs *r);
int race_tick(RaceWindow *w, int64_t now, int64_t hz);
void race_count_step(RaceWindow *w, int32_t dt);
void race_update(TfRegs *r);
int32_t race_safe_dt(int32_t dt);
int32_t race_far(uint32_t ret, int32_t near_z, int32_t far_z, unsigned mode);
void race_set_distance(unsigned mode);
int race_animation_due(unsigned *phase, int32_t dt);
int race_car_valid(int car, int count);
int race_air_tick(TfRegs *r, unsigned *phase, int32_t dt);
void race_air(TfRegs *r);
void race_flags(TfRegs *r);
void race_wiper(TfRegs *r);
void race_guard_dt(TfRegs *r);
void race_projection(TfRegs *r);
void race_present(TfRegs *r);
void race_sample(TfRegs *r);
#endif
