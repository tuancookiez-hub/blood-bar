#ifndef BLOODBAR_LINUX_PRIV_H
#define BLOODBAR_LINUX_PRIV_H

#include "host.h"
#include <X11/Xlib.h>
#include <stdint.h>

Display *bb_x_display(void);
Window bb_x_window(void);
int bb_x_width(void);
int bb_x_height(void);
int bb_x_screen_w(void);
int bb_x_screen_h(void);
int bb_x_argb(void);
int bb_x_top(void);
Atom bb_x_atom(const char *name);

void bb_linux_apps_init(void);
void bb_linux_apps_shutdown(void);
int bb_linux_launch(const char *spec);
int bb_linux_icon_rgba(int32_t pid, uint8_t *out, int size);
int bb_linux_icon_named(const char *name, uint8_t *out, int size);
int bb_linux_icon_for_desktop(const char *desktop, uint8_t *out, int size);
int bb_linux_tray_icon(int32_t id, uint8_t *out, int size);
int bb_linux_installed(uint8_t *buf, uint64_t cap);
int bb_linux_pins_list(uint8_t *buf, uint64_t cap);
int bb_linux_desktop_for_class(const char *cls, char *path, size_t cap, char *icon, size_t icap);
void bb_linux_overlay_icons(uint8_t *rgba, int w, int h);

void bb_linux_features_init(void);
void bb_linux_features_shutdown(void);
void bb_linux_features_poll(XEvent *e);
void bb_linux_features_tick(void);
int bb_linux_features_key(XKeyEvent *e);
int bb_linux_features_hotkey(unsigned long keysym, unsigned state);
int bb_linux_take_event(int32_t *kind, int32_t *key);
void bb_linux_queue_event(int32_t kind, int32_t key);

int bb_linux_tray(uint8_t *buf, uint64_t cap);
int bb_linux_tray_click(int32_t id);
int bb_linux_clip_seq(void);
int bb_linux_clip_get(uint8_t *buf, uint64_t cap);
int bb_linux_clip_set(const uint8_t *s, uint64_t n);
int bb_linux_preview(int32_t wid, uint8_t *rgba, int w, int h);
int bb_sway_class_for_pid(int32_t pid, char *cls, int cap);
int bb_linux_volume_get(void);
int bb_linux_volume_set(int32_t v);
int bb_linux_bright_get(void);
int bb_linux_bright_set(int32_t v);
int bb_linux_wifi(uint8_t *buf, uint64_t cap);
int bb_linux_wifi_power(int32_t on);
int bb_linux_bt(uint8_t *buf, uint64_t cap);
int bb_linux_bt_power(int32_t on);
int bb_linux_dark_get(void);
int bb_linux_dark_set(int32_t on);
int bb_linux_stats(uint8_t *buf, uint64_t cap);
int bb_linux_power(int32_t op);
int bb_linux_media(uint8_t *buf, uint64_t cap);
int bb_linux_media_cmd(int32_t op);
int bb_linux_fetch(const uint8_t *url, uint64_t n, const uint8_t *path, uint64_t pn);
int bb_linux_search(const uint8_t *q, uint64_t n, uint8_t *buf, uint64_t cap);
int bb_linux_notes(uint8_t *buf, uint64_t cap);
int bb_linux_mail(uint8_t *buf, uint64_t cap);
int bb_linux_limits(uint8_t *buf, uint64_t cap);

int bb_wl_available(void);
int bb_wl_open(int32_t *w, int32_t *h, double *scale);
void bb_wl_close(void);
int bb_wl_poll(int32_t *kind, double *x, double *y, int32_t *key);
void bb_wl_pointer(double *x, double *y, int32_t *down);
int bb_wl_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h);
int bb_wl_place(int32_t top);
int bb_wl_active(void);

#endif
