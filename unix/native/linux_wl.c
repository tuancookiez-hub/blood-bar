/* Native Wayland layer-shell backend. Used when WAYLAND_DISPLAY is set and the
   compositor offers zwlr_layer_shell_v1. GNOME does not; that session falls back
   to XWayland when DISPLAY is set. */
#include "linux_priv.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <wayland-client.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <linux/input-event-codes.h>

static struct wl_display *wl_dpy;
static struct wl_registry *registry;
static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct wl_output *output;
static struct wl_seat *seat;
static int out_w, out_h;
static struct wl_pointer *pointer;
static struct wl_keyboard *keyboard;
static struct zwlr_layer_shell_v1 *layer_shell;
static struct wl_surface *surface;
static struct zwlr_layer_surface_v1 *layer;
static struct wl_buffer *buffer;
static uint8_t *shm_data;
static int shm_fd = -1;
static int buf_w, buf_h, stride;
static int configured;
static int active;
static double ptr_x = -9, ptr_y = -9;
static int ptr_down;
static int ptr_hold;
static int pending_kind, pending_key;
static double pending_x, pending_y;
static int closed;
static uint32_t mods_depressed;
static int switch_held_wl;
static int alt_held;
static int super_held;
static const struct wl_seat_listener seat_listener;
static const struct wl_output_listener output_listener;

static void registry_global(void *data, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t version) {
    (void)data; (void)version;
    if (strcmp(iface, wl_compositor_interface.name) == 0)
        compositor = wl_registry_bind(reg, name, &wl_compositor_interface, 4);
    else if (strcmp(iface, wl_shm_interface.name) == 0)
        shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    else if (strcmp(iface, zwlr_layer_shell_v1_interface.name) == 0)
        layer_shell = wl_registry_bind(reg, name, &zwlr_layer_shell_v1_interface, version < 4 ? version : 4);
    else if (strcmp(iface, wl_seat_interface.name) == 0) {
        seat = wl_registry_bind(reg, name, &wl_seat_interface, 5);
        /* Capabilities arrive with the bind. Listen before the next dispatch or the first click is lost. */
        wl_seat_add_listener(seat, &seat_listener, NULL);
    } else if (strcmp(iface, wl_output_interface.name) == 0 && !output) {
        output = wl_registry_bind(reg, name, &wl_output_interface, 2);
        wl_output_add_listener(output, &output_listener, NULL);
    }
}

static void output_geometry(void *d, struct wl_output *o, int32_t x, int32_t y, int32_t pw, int32_t ph, int32_t sub, const char *make, const char *model, int32_t tr) {
    (void)d; (void)o; (void)x; (void)y; (void)pw; (void)ph; (void)sub; (void)make; (void)model; (void)tr;
}
static void output_mode(void *d, struct wl_output *o, uint32_t flags, int32_t w, int32_t h, int32_t refresh) {
    (void)d; (void)o; (void)refresh;
    if (flags & WL_OUTPUT_MODE_CURRENT) { out_w = w; out_h = h; }
}
static void output_done(void *d, struct wl_output *o) { (void)d; (void)o; }
static void output_scale(void *d, struct wl_output *o, int32_t f) { (void)d; (void)o; (void)f; }
static const struct wl_output_listener output_listener = { output_geometry, output_mode, output_done, output_scale };

static void registry_remove(void *data, struct wl_registry *reg, uint32_t name) {
    (void)data; (void)reg; (void)name;
}

static const struct wl_registry_listener registry_listener = { registry_global, registry_remove };

static void layer_configure(void *data, struct zwlr_layer_surface_v1 *surf, uint32_t serial, uint32_t w, uint32_t h) {
    (void)data;
    if (w) buf_w = (int)w;
    if (h) buf_h = (int)h;
    zwlr_layer_surface_v1_ack_configure(surf, serial);
    configured = 1;
}

static void layer_closed(void *data, struct zwlr_layer_surface_v1 *surf) {
    (void)data; (void)surf;
    closed = 1;
}

static const struct zwlr_layer_surface_v1_listener layer_listener = { layer_configure, layer_closed };

static void ptr_enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t x, wl_fixed_t y) {
    (void)d; (void)p; (void)serial; (void)s;
    ptr_x = wl_fixed_to_double(x); ptr_y = wl_fixed_to_double(y);
    pending_kind = 1; pending_x = ptr_x; pending_y = ptr_y;
}
static void ptr_leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s) {
    (void)d; (void)p; (void)serial; (void)s;
    /* Keep the last point while a click is still down, so the release is not lost. */
    if (!ptr_down && ptr_hold <= 0) ptr_x = ptr_y = -9;
    pending_kind = 2;
}
static void ptr_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    (void)d; (void)p; (void)t;
    ptr_x = wl_fixed_to_double(x); ptr_y = wl_fixed_to_double(y);
    pending_kind = 1; pending_x = ptr_x; pending_y = ptr_y;
}
static void ptr_button(void *d, struct wl_pointer *p, uint32_t serial, uint32_t t, uint32_t button, uint32_t state) {
    (void)d; (void)p; (void)serial; (void)t;
    if (button == BTN_LEFT) {
        ptr_down = state == WL_POINTER_BUTTON_STATE_PRESSED;
        /* A press and release can land in one 16 ms frame. Hold the down state so the click is still seen. */
        if (ptr_down) ptr_hold = 2;
        else ptr_hold = 0;
        pending_kind = ptr_down ? 3 : 4;
        pending_x = ptr_x; pending_y = ptr_y;
    } else if (button == BTN_RIGHT && state == WL_POINTER_BUTTON_STATE_PRESSED) {
        pending_kind = 17;
        pending_x = ptr_x; pending_y = ptr_y;
    }
}
static void ptr_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis, wl_fixed_t v) {
    (void)d; (void)p; (void)t; (void)axis; (void)v;
}
static void ptr_frame(void *d, struct wl_pointer *p) { (void)d; (void)p; }
static void ptr_axis_source(void *d, struct wl_pointer *p, uint32_t src) { (void)d; (void)p; (void)src; }
static void ptr_axis_stop(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis) { (void)d; (void)p; (void)t; (void)axis; }
static void ptr_axis_discrete(void *d, struct wl_pointer *p, uint32_t axis, int32_t discrete) { (void)d; (void)p; (void)axis; (void)discrete; }
static const struct wl_pointer_listener pointer_listener = {
    ptr_enter, ptr_leave, ptr_motion, ptr_button, ptr_axis,
    ptr_frame, ptr_axis_source, ptr_axis_stop, ptr_axis_discrete
};

static void kb_keymap(void *d, struct wl_keyboard *k, uint32_t fmt, int fd, uint32_t size) {
    (void)d; (void)k; (void)fmt; (void)size; close(fd);
}
static void kb_enter(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *surf, struct wl_array *keys) {
    (void)d; (void)k; (void)s; (void)surf; (void)keys;
}
static void kb_leave(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *surf) {
    (void)d; (void)k; (void)s; (void)surf;
}
static unsigned wl_x_state(void) {
    unsigned state = 0;
    if (mods_depressed & 1u) state |= 1u;   /* ShiftMask */
    if ((mods_depressed & 8u) || alt_held) state |= 8u;   /* Mod1Mask, Alt */
    if ((mods_depressed & 64u) || super_held) state |= 64u; /* Mod4Mask, Super */
    return state;
}
static void kb_key(void *d, struct wl_keyboard *k, uint32_t serial, uint32_t t, uint32_t key, uint32_t state) {
    (void)d; (void)k; (void)serial; (void)t;
    if (key == KEY_LEFTALT || key == KEY_RIGHTALT) alt_held = state == WL_KEYBOARD_KEY_STATE_PRESSED;
    if (key == KEY_LEFTMETA || key == KEY_RIGHTMETA) super_held = state == WL_KEYBOARD_KEY_STATE_PRESSED;
    if (state != WL_KEYBOARD_KEY_STATE_PRESSED) {
        if ((key == KEY_LEFTALT || key == KEY_RIGHTALT) && switch_held_wl) {
            switch_held_wl = 0;
            bb_linux_queue_event(18, 2);
        }
        return;
    }
    pending_kind = 13; pending_key = (int)key;
    if (key == KEY_Q) pending_kind = 6;
    {
        unsigned long ks = 0;
        unsigned mods = wl_x_state();
        if (key == KEY_TAB) ks = 0xff09;
        else if (key == KEY_ESC) ks = 0xff1b;
        else if (key == KEY_ENTER) ks = 0xff0d;
        else if (key == KEY_UP) ks = 0xff52;
        else if (key == KEY_DOWN) ks = 0xff54;
        else if (key == KEY_F6) ks = 0xffc3;
        else if (key == KEY_F7) ks = 0xffc4;
        else if (key == KEY_F8) ks = 0xffc5;
        else if (key == KEY_F9) ks = 0xffc6;
        else if (key == KEY_F10) ks = 0xffc7;
        else if (key == KEY_LEFTMETA || key == KEY_RIGHTMETA) ks = 0xffeb;
        else if (key >= KEY_1 && key <= KEY_9) ks = (unsigned long)('1' + (key - KEY_1));
        else if (key == KEY_P) ks = 'p';
        else if (key == KEY_V) ks = 'v';
        else if (key == KEY_EQUAL) ks = '=';
        else if (key == KEY_MINUS) ks = '-';
        if (ks && bb_linux_features_hotkey(ks, mods)) {
            if (ks == 0xff09) switch_held_wl = 1;
            pending_kind = 0;
        }
    }
}
static void kb_mods(void *d, struct wl_keyboard *k, uint32_t s, uint32_t dep, uint32_t lat, uint32_t lock, uint32_t grp) {
    (void)d; (void)k; (void)s; (void)lat; (void)lock; (void)grp;
    mods_depressed = dep;
}
static void kb_repeat(void *d, struct wl_keyboard *k, int32_t rate, int32_t delay) { (void)d; (void)k; (void)rate; (void)delay; }
static const struct wl_keyboard_listener keyboard_listener = {
    kb_keymap, kb_enter, kb_leave, kb_key, kb_mods, kb_repeat
};

static void seat_caps(void *d, struct wl_seat *s, uint32_t caps) {
    (void)d;
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
        pointer = wl_seat_get_pointer(s);
        wl_pointer_add_listener(pointer, &pointer_listener, NULL);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && pointer) {
        wl_pointer_release(pointer);
        pointer = NULL;
    }
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
        keyboard = wl_seat_get_keyboard(s);
        wl_keyboard_add_listener(keyboard, &keyboard_listener, NULL);
    } else if (!(caps & WL_SEAT_CAPABILITY_KEYBOARD) && keyboard) {
        wl_keyboard_release(keyboard);
        keyboard = NULL;
    }
}
static void seat_name(void *d, struct wl_seat *s, const char *name) { (void)d; (void)s; (void)name; }
static const struct wl_seat_listener seat_listener = { seat_caps, seat_name };

static int make_shm(int w, int h) {
    stride = w * 4;
    int size = stride * h;
    char name[] = "/bloodbar-wl-XXXXXX";
    shm_fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (shm_fd < 0) return -1;
    shm_unlink(name);
    if (ftruncate(shm_fd, size) < 0) return -1;
    shm_data = mmap(NULL, (size_t)size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_data == MAP_FAILED) return -1;
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, shm_fd, size);
    buffer = wl_shm_pool_create_buffer(pool, 0, w, h, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    return buffer ? 0 : -1;
}

int bb_wl_available(void) {
    const char *wd = getenv("WAYLAND_DISPLAY");
    return wd && wd[0];
}

int bb_wl_active(void) { return active; }

int bb_wl_open(int32_t *w, int32_t *h, double *scale) {
    wl_dpy = wl_display_connect(NULL);
    if (!wl_dpy) return 1;
    registry = wl_display_get_registry(wl_dpy);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(wl_dpy);
    if (output) wl_display_roundtrip(wl_dpy);
    if (!compositor || !shm || !layer_shell) {
        bb_wl_close();
        return 1;
    }
    buf_w = out_w > 0 ? out_w : 1280;
    buf_h = 720;
    surface = wl_compositor_create_surface(compositor);
    layer = zwlr_layer_shell_v1_get_layer_surface(layer_shell, surface, NULL,
                                                  ZWLR_LAYER_SHELL_V1_LAYER_TOP, "bloodbar");
    zwlr_layer_surface_v1_add_listener(layer, &layer_listener, NULL);
    zwlr_layer_surface_v1_set_anchor(layer, ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
                                            ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                                            ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    zwlr_layer_surface_v1_set_size(layer, 0, (uint32_t)buf_h);
    zwlr_layer_surface_v1_set_exclusive_zone(layer, 56);
    if (zwlr_layer_surface_v1_get_version(layer) >= 4)
        zwlr_layer_surface_v1_set_keyboard_interactivity(layer, 1);
    wl_surface_commit(surface);
    wl_display_roundtrip(wl_dpy);
    if (!configured) {
        bb_wl_close();
        return 1;
    }
    if (make_shm(buf_w, buf_h) != 0) {
        bb_wl_close();
        return 1;
    }
    active = 1;
    *w = buf_w; *h = buf_h; *scale = 1.0;
    return 0;
}

void bb_wl_close(void) {
    active = 0;
    if (buffer) { wl_buffer_destroy(buffer); buffer = NULL; }
    if (shm_data && shm_data != MAP_FAILED) { munmap(shm_data, (size_t)stride * (size_t)buf_h); shm_data = NULL; }
    if (shm_fd >= 0) { close(shm_fd); shm_fd = -1; }
    if (layer) { zwlr_layer_surface_v1_destroy(layer); layer = NULL; }
    if (surface) { wl_surface_destroy(surface); surface = NULL; }
    if (wl_dpy) { wl_display_disconnect(wl_dpy); wl_dpy = NULL; }
    compositor = NULL; shm = NULL; layer_shell = NULL; seat = NULL;
}

static void wl_pump(void) {
    struct pollfd pfd;
    if (!wl_dpy) return;
    wl_display_dispatch_pending(wl_dpy);
    wl_display_flush(wl_dpy);
    /* dispatch_pending never reads the socket, so clicks and keys would sit unread. */
    while (wl_display_prepare_read(wl_dpy) != 0) wl_display_dispatch_pending(wl_dpy);
    pfd.fd = wl_display_get_fd(wl_dpy);
    pfd.events = POLLIN;
    pfd.revents = 0;
    if (poll(&pfd, 1, 0) > 0) wl_display_read_events(wl_dpy);
    else wl_display_cancel_read(wl_dpy);
    wl_display_dispatch_pending(wl_dpy);
}

int bb_wl_poll(int32_t *kind, double *x, double *y, int32_t *key) {
    *kind = 0; *key = 0;
    if (!wl_dpy) return 0;
    wl_pump();
    if (closed) { *kind = 6; return 1; }
    if (bb_linux_take_event(kind, key)) return 1;
    if (pending_kind) {
        *kind = pending_kind; *x = pending_x; *y = pending_y; *key = pending_key;
        pending_kind = 0;
        return 1;
    }
    return 0;
}

int bb_wl_place(int32_t top) {
    if (!layer) return -1;
    uint32_t anchor = ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT |
                      (top ? ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP : ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM);
    zwlr_layer_surface_v1_set_anchor(layer, anchor);
    zwlr_layer_surface_v1_set_exclusive_zone(layer, 56);
    wl_surface_commit(surface);
    wl_display_flush(wl_dpy);
    return 0;
}

void bb_wl_pointer(double *x, double *y, int32_t *down) {
    *x = ptr_x; *y = ptr_y;
    *down = (ptr_down || ptr_hold > 0) ? 1 : 0;
    if (ptr_hold > 0) ptr_hold--;
}

int bb_wl_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h) {
    if (!active || !shm_data || !rgba || n < (uint64_t)w * (uint64_t)h * 4) return -1;
    int cw = w < buf_w ? w : buf_w;
    int ch = h < buf_h ? h : buf_h;
    for (int y = 0; y < ch; y++) {
        for (int x = 0; x < cw; x++) {
            const uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
            uint8_t *d = shm_data + y * stride + x * 4;
            /* The liquid shader and the text blend already store premultiplied colour. */
            d[0] = p[2];
            d[1] = p[1];
            d[2] = p[0];
            d[3] = p[3];
        }
    }
    {
        int top = buf_h;
        int bar = buf_h > 56 ? buf_h - 56 : 0;
        for (int y = 0; y < bar && top == buf_h; y++) {
            for (int x = 0; x < buf_w; x++) {
                if (rgba[((size_t)y * (size_t)w + (size_t)x) * 4 + 3] > 12) { top = y; break; }
            }
        }
        if (top > bar) top = bar;
        struct wl_region *region = wl_compositor_create_region(compositor);
        wl_region_add(region, 0, top, buf_w, buf_h - top);
        wl_surface_set_input_region(surface, region);
        wl_region_destroy(region);
    }
    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_damage_buffer(surface, 0, 0, buf_w, buf_h);
    wl_surface_commit(surface);
    wl_display_flush(wl_dpy);
    return 0;
}
