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

int bb_place(int32_t top, int32_t hide_dock);
void bb_restore(void);
int bb_installed(uint8_t *buf, uint64_t cap);
int bb_windows(uint8_t *buf, uint64_t cap);
int bb_activate_window(int32_t wid);
int bb_close_window(int32_t wid);
int bb_preview(int32_t wid, uint8_t *rgba, uint64_t rn, int32_t w, int32_t h);
int bb_tray(uint8_t *buf, uint64_t cap);
int bb_tray_click(int32_t id);
int bb_clip_seq(void);
int bb_clip_get(uint8_t *buf, uint64_t cap);
int bb_clip_set(const uint8_t *s, uint64_t n);
int bb_home(uint8_t *buf, uint64_t cap);
int bb_read(const uint8_t *path, uint64_t n, uint8_t *buf, uint64_t cap);
int bb_write(const uint8_t *path, uint64_t n, const uint8_t *buf, uint64_t cap);
int bb_volume_get(void);
int bb_volume_set(int32_t v);
int bb_bright_get(void);
int bb_bright_set(int32_t v);
int bb_wifi(uint8_t *buf, uint64_t cap);
int bb_wifi_power(int32_t on);
int bb_bt(uint8_t *buf, uint64_t cap);
int bb_bt_power(int32_t on);
int bb_dark_get(void);
int bb_dark_set(int32_t on);
int bb_stats(uint8_t *buf, uint64_t cap);
int bb_power(int32_t op);
void bb_blit(uint8_t *dst, uint64_t dn, int32_t dw, int32_t dh, const uint8_t *src, uint64_t sn, int32_t sw, int32_t sh, int32_t x, int32_t y);

int bb_media(uint8_t *buf, uint64_t cap);
int bb_media_cmd(int32_t op);
int bb_fetch(const uint8_t *url, uint64_t n, const uint8_t *path, uint64_t pn);
int bb_search(const uint8_t *q, uint64_t n, uint8_t *buf, uint64_t cap);
int bb_notes(uint8_t *buf, uint64_t cap);
int bb_mail(uint8_t *buf, uint64_t cap);
int bb_limits(uint8_t *buf, uint64_t cap);
int bb_output(uint8_t *buf, uint64_t cap);
int bb_ymd(uint8_t *buf, uint64_t cap);
int bb_dock(uint8_t *buf, uint64_t cap);
int bb_permit(uint8_t *buf, uint64_t cap);
int bb_permit_ask(int32_t kind);
int bb_permit_open(int32_t kind);
int bb_relaunch(void);
int bb_events_ok(void);
int bb_prompt_up(void);

#ifdef __OBJC__
@class NSGraphicsContext;
NSGraphicsContext *bb_bitmap_begin(uint8_t *rgba, int32_t w, int32_t h);
#endif

void bb_block(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double round, uint32_t color);
void bb_line(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x0, double y0, double x1, double y1, double thick, uint32_t color);
void bb_mark(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, int32_t kind);
void bb_icon_file(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, const uint8_t *path, uint64_t n);
void bb_tray_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t id);
void bb_sign(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, uint32_t code);

#endif
