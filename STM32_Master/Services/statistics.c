#include "statistics.h"

void increment(u16 *v) {
    if (*v < 9999)
        (*v)++;
}
static inline void observe(Limits *l, int x) {
    if (!l->seen || x < l->low)
        l->low = x;
    if (!l->seen || x > l->high)
        l->high = x;
    l->seen = 1;
}
void record(Snapshot *v, const SensorData *f) {
    if (v->frames < 99999999u)
        v->frames++;
    if (f->valid & TEMP_OK)
        observe(&v->limits[0], f->temperature_x10);
    if (f->valid & RANGE_OK)
        observe(&v->limits[1], f->range_cm);
    if (f->valid & HZ_OK)
        observe(&v->limits[2], f->frequency_hz);
    if (f->valid & ADC_OK) {
        observe(&v->limits[3], f->light);
        observe(&v->limits[4], f->pot);
    }
}
