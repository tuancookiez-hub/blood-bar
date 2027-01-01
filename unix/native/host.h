#ifndef BLOODBAR_HOST_H
#define BLOODBAR_HOST_H

#include <stdint.h>

int bb_open(int32_t *w, int32_t *h, double *scale);
void bb_close(void);
int bb_poll(int32_t *kind, double *x, double *y, int32_t *key);
void bb_pointer(double *x, double *y, int32_t *down);
void bb_sleep(uint32_t ms);
double bb_now(void);
int bb_screen(int32_t *sw, int32_t *sh);
int bb_apps(uint8_t *buf, uint64_t cap);
int bb_activate(int32_t pid);
int bb_launch(const uint8_t *path, uint64_t n);
int bb_clock(uint8_t *buf, uint64_t cap);
int bb_date(uint8_t *buf, uint64_t cap);
void bb_paint(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, const float *g, uint64_t gn);
void bb_text(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, const uint8_t *s, uint64_t n, uint32_t color);
int bb_text_width(const uint8_t *s, uint64_t n);
void bb_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t pid, uint32_t tint);
int bb_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h);
int bb_save_ppm(const uint8_t *path, uint64_t n, const uint8_t *rgba, uint64_t rn, int32_t w, int32_t h);

#endif
