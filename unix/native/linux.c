/* Linux host: an X11 dock with EWMH hints. Wayland compositors that offer XWayland
   can run this through DISPLAY. Native layer-shell is noted in unix/LINUX.md. */
#include "host.h"
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static Display *dpy;
static Window win;
static GC gc;
static XImage *img;
static int win_w, win_h, screen_w, screen_h;
static struct timespec t0;
static char *pixbuf;
static int hold_down;

static Atom atom(const char *n) { return XInternAtom(dpy, n, False); }

static int x_error(Display *d, XErrorEvent *e) {
    (void)d;
    (void)e;
    return 0;
}

static int ensure_display(void) {
    if (dpy) return 0;
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Blood Bar needs an X11 display. On Wayland, start it with XWayland (DISPLAY set).\n");
        return 1;
    }
    XSetErrorHandler(x_error);
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int scr = DefaultScreen(dpy);
    screen_w = DisplayWidth(dpy, scr);
    screen_h = DisplayHeight(dpy, scr);
    return 0;
}

static void sanitize(char *s) {
    for (; *s; s++) {
        if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' ';
    }
}

static int prop_window(Window w, Atom prop, Window *out) {
    Atom actual;
    int fmt;
    unsigned long n = 0, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_WINDOW, &actual, &fmt, &n, &after, &data) != Success || !data) {
        if (data) XFree(data);
        return 0;
    }
    *out = *(Window *)data;
    XFree(data);
    return n > 0;
}

static unsigned long prop_cardinal(Window w, Atom prop) {
    Atom actual;
    int fmt;
    unsigned long n = 0, after, v = 0;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_CARDINAL, &actual, &fmt, &n, &after, &data) == Success && data) {
        v = *(unsigned long *)data;
        XFree(data);
    }
    return v;
}

static int has_atom(Window w, Atom prop, Atom want) {
    Atom actual;
    int fmt;
    unsigned long n = 0, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, prop, 0, 64, False, XA_ATOM, &actual, &fmt, &n, &after, &data) != Success || !data) {
        if (data) XFree(data);
        return 0;
    }
    Atom *atoms = (Atom *)data;
    int found = 0;
    for (unsigned long i = 0; i < n; i++) {
        if (atoms[i] == want) { found = 1; break; }
    }
    XFree(data);
    return found;
}

static int skip_window(Window w) {
    if (win && w == win) return 1;
    unsigned long pid = prop_cardinal(w, atom("_NET_WM_PID"));
    if (pid && pid == (unsigned long)getpid()) return 1;
    if (has_atom(w, atom("_NET_WM_STATE"), atom("_NET_WM_STATE_SKIP_TASKBAR"))) return 1;
    Atom type = 0;
    Atom actual;
    int fmt;
    unsigned long n = 0, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, atom("_NET_WM_WINDOW_TYPE"), 0, 8, False, XA_ATOM, &actual, &fmt, &n, &after, &data) == Success && data) {
        if (n > 0) type = ((Atom *)data)[0];
        XFree(data);
    }
    if (type == atom("_NET_WM_WINDOW_TYPE_DESKTOP") || type == atom("_NET_WM_WINDOW_TYPE_DOCK") ||
        type == atom("_NET_WM_WINDOW_TYPE_SPLASH") || type == atom("_NET_WM_WINDOW_TYPE_NOTIFICATION")) {
        return 1;
    }
    return 0;
}

static void window_label(Window w, char *out, int cap) {
    out[0] = 0;
    Atom actual;
    int fmt;
    unsigned long n = 0, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, w, atom("_NET_WM_NAME"), 0, 256, False, atom("UTF8_STRING"), &actual, &fmt, &n, &after, &data) == Success && data && n > 0) {
        int take = (int)n < cap - 1 ? (int)n : cap - 1;
        memcpy(out, data, (size_t)take);
        out[take] = 0;
        XFree(data);
        sanitize(out);
        if (out[0]) return;
    } else if (data) {
        XFree(data);
    }
    char *name = NULL;
    if (XFetchName(dpy, w, &name) && name && name[0]) {
        snprintf(out, (size_t)cap, "%s", name);
        XFree(name);
        sanitize(out);
        if (out[0]) return;
    }
    if (name) XFree(name);
    XClassHint hint = {0};
    if (XGetClassHint(dpy, w, &hint)) {
        const char *label = hint.res_name ? hint.res_name : hint.res_class;
        if (label) snprintf(out, (size_t)cap, "%s", label);
        if (hint.res_name) XFree(hint.res_name);
        if (hint.res_class) XFree(hint.res_class);
        sanitize(out);
        if (out[0]) return;
    }
    snprintf(out, (size_t)cap, "window");
}

int bb_open(int32_t *w, int32_t *h, double *scale) {
    if (ensure_display() != 0) return 1;
    int scr = DefaultScreen(dpy);
    screen_w = DisplayWidth(dpy, scr);
    screen_h = DisplayHeight(dpy, scr);
    win_w = screen_w;
    win_h = screen_h < 240 ? screen_h : 240;
    int y = screen_h - win_h;
    win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, y, (unsigned)win_w, (unsigned)win_h, 0, 0, 0);
    XSelectInput(dpy, win, ExposureMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | LeaveWindowMask | KeyPressMask | StructureNotifyMask);
    Atom type = atom("_NET_WM_WINDOW_TYPE");
    Atom dock = atom("_NET_WM_WINDOW_TYPE_DOCK");
    XChangeProperty(dpy, win, type, XA_ATOM, 32, PropModeReplace, (unsigned char *)&dock, 1);
    Atom state = atom("_NET_WM_STATE");
    Atom above = atom("_NET_WM_STATE_ABOVE");
    Atom sticky = atom("_NET_WM_STATE_STICKY");
    Atom skip_taskbar = atom("_NET_WM_STATE_SKIP_TASKBAR");
    Atom skip_pager = atom("_NET_WM_STATE_SKIP_PAGER");
    Atom states[4] = { above, sticky, skip_taskbar, skip_pager };
    XChangeProperty(dpy, win, state, XA_ATOM, 32, PropModeReplace, (unsigned char *)states, 4);
    /* Ask for no title bar. Some XWayland window managers otherwise frame the dock. */
    Atom motif = atom("_MOTIF_WM_HINTS");
    long mwm[5] = { 2, 0, 0, 0, 0 }; /* flags = decorations, decorations = none */
    XChangeProperty(dpy, win, motif, motif, 32, PropModeReplace, (unsigned char *)mwm, 5);
    long strut[12] = {0};
    strut[3] = win_h; /* bottom */
    strut[10] = 0;
    strut[11] = screen_w - 1;
    XChangeProperty(dpy, win, atom("_NET_WM_STRUT_PARTIAL"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)strut, 12);
    XChangeProperty(dpy, win, atom("_NET_WM_STRUT"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)strut, 4);
    long pid = (long)getpid();
    XChangeProperty(dpy, win, atom("_NET_WM_PID"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&pid, 1);
    XStoreName(dpy, win, "Blood Bar");
    XClassHint cls;
    cls.res_name = "bloodbar";
    cls.res_class = "BloodBar";
    XSetClassHint(dpy, win, &cls);
    Atom wm_delete = atom("WM_DELETE_WINDOW");
    XSetWMProtocols(dpy, win, &wm_delete, 1);
    XWMHints hints;
    memset(&hints, 0, sizeof hints);
    hints.flags = InputHint | StateHint;
    hints.input = True;
    hints.initial_state = NormalState;
    XSetWMHints(dpy, win, &hints);
    XSizeHints size;
    memset(&size, 0, sizeof size);
    size.flags = PPosition | PSize | PMinSize | PMaxSize;
    size.x = 0;
    size.y = y;
    size.width = size.min_width = size.max_width = win_w;
    size.height = size.min_height = size.max_height = win_h;
    XSetWMNormalHints(dpy, win, &size);
    XMapRaised(dpy, win);
    XMoveResizeWindow(dpy, win, 0, y, (unsigned)win_w, (unsigned)win_h);
    {
        XEvent ev;
        memset(&ev, 0, sizeof ev);
        ev.xclient.type = ClientMessage;
        ev.xclient.window = win;
        ev.xclient.message_type = atom("_NET_WM_STATE");
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = 1; /* add */
        ev.xclient.data.l[1] = (long)above;
        ev.xclient.data.l[2] = (long)sticky;
        XSendEvent(dpy, RootWindow(dpy, scr), False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    }
    gc = XCreateGC(dpy, win, 0, NULL);
    pixbuf = calloc((size_t)win_w * (size_t)win_h, 4);
    img = XCreateImage(dpy, DefaultVisual(dpy, scr), (unsigned)DefaultDepth(dpy, scr), ZPixmap, 0, pixbuf, (unsigned)win_w, (unsigned)win_h, 32, 0);
    if (!pixbuf || !img) {
        fprintf(stderr, "Blood Bar could not allocate the X11 image.\n");
        return 1;
    }
    *w = win_w; *h = win_h; *scale = 1.0;
    XFlush(dpy);
    return 0;
}

void bb_close(void) {
    if (!dpy) return;
    if (img) { img->data = NULL; XDestroyImage(img); img = NULL; }
    free(pixbuf); pixbuf = NULL;
    if (win) { XDestroyWindow(dpy, win); win = 0; }
    XCloseDisplay(dpy);
    dpy = NULL;
}

int bb_poll(int32_t *kind, double *x, double *y, int32_t *key) {
    *kind = 0; *key = 0;
    if (!dpy) return 0;
    while (XPending(dpy)) {
        XEvent e;
        XNextEvent(dpy, &e);
        if (e.type == MotionNotify) { *kind = 1; *x = e.xmotion.x; *y = e.xmotion.y; return 1; }
        if (e.type == LeaveNotify) { *kind = 2; return 1; }
        if (e.type == ButtonPress && e.xbutton.button == 1) {
            hold_down = 3; /* so a short click is still seen by the 16 ms frame loop */
            *kind = 3; *x = e.xbutton.x; *y = e.xbutton.y; return 1;
        }
        if (e.type == ButtonRelease && e.xbutton.button == 1) { *kind = 4; *x = e.xbutton.x; *y = e.xbutton.y; return 1; }
        if (e.type == ButtonPress && e.xbutton.button == 3) { *kind = 17; *x = e.xbutton.x; *y = e.xbutton.y; return 1; }
        if (e.type == KeyPress) {
            *kind = 13; *key = (int)e.xkey.keycode;
            char buf[8] = {0};
            KeySym ks;
            XLookupString(&e.xkey, buf, sizeof buf, &ks, NULL);
            if (buf[0] == 'q') *kind = 6;
            return 1;
        }
        if (e.type == ClientMessage) {
            Atom wm_delete = atom("WM_DELETE_WINDOW");
            if ((Atom)e.xclient.data.l[0] == wm_delete) { *kind = 6; return 1; }
        }
        if (e.type == DestroyNotify) { *kind = 6; return 1; }
    }
    return 0;
}

void bb_pointer(double *x, double *y, int32_t *down) {
    *x = -9; *y = -9; *down = 0;
    if (!dpy || !win) return;
    Window root, child; int rx, ry, wx, wy; unsigned mask;
    if (XQueryPointer(dpy, win, &root, &child, &rx, &ry, &wx, &wy, &mask)) {
        *x = wx; *y = wy;
        *down = ((mask & Button1Mask) || hold_down > 0) ? 1 : 0;
        if (hold_down > 0) hold_down--;
        if (wx < 0 || wy < 0 || wx > win_w || wy > win_h) { *x = -9; *y = -9; }
    }
}

void bb_sleep(uint32_t ms) { usleep(ms * 1000); }

double bb_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - t0.tv_sec) + (t.tv_nsec - t0.tv_nsec) / 1e9;
}

int bb_screen(int32_t *sw, int32_t *sh) {
    if (ensure_display() != 0) return 1;
    *sw = screen_w; *sh = screen_h;
    return 0;
}

static int looks_like_client(Window w) {
    XWindowAttributes attr;
    if (!XGetWindowAttributes(dpy, w, &attr) || attr.map_state != IsViewable || attr.override_redirect) return 0;
    char *name = NULL;
    int named = XFetchName(dpy, w, &name) && name && name[0];
    if (name) XFree(name);
    if (named) return 1;
    XClassHint hint = {0};
    int klass = XGetClassHint(dpy, w, &hint) && (hint.res_name || hint.res_class);
    if (hint.res_name) XFree(hint.res_name);
    if (hint.res_class) XFree(hint.res_class);
    return klass;
}

static void walk_clients(Window w, Window *out, unsigned *n, unsigned cap) {
    if (*n >= cap) return;
    if (w != DefaultRootWindow(dpy) && looks_like_client(w)) {
        out[(*n)++] = w;
        return;
    }
    Window root, parent, *kids = NULL;
    unsigned nk = 0;
    if (!XQueryTree(dpy, w, &root, &parent, &kids, &nk) || !kids) {
        if (kids) XFree(kids);
        return;
    }
    for (unsigned i = 0; i < nk; i++) walk_clients(kids[i], out, n, cap);
    XFree(kids);
}

static int append_app(uint8_t *buf, uint64_t cap, int at, Window w, Window active) {
    if (skip_window(w)) return at;
    char label[256];
    window_label(w, label, (int)sizeof label);
    unsigned long pid = prop_cardinal(w, atom("_NET_WM_PID"));
    char line[512];
    int front = w == active ? 1 : 0;
    int wrote = snprintf(line, sizeof line, "%lu\t%d\t%s\t%s\n", pid ? pid : (unsigned long)w, front, label, label);
    if (wrote > 0 && (uint64_t)at + (uint64_t)wrote + 1 < cap) {
        memcpy(buf + at, line, (size_t)wrote);
        at += wrote;
    }
    return at;
}

int bb_apps(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    buf[0] = 0;
    if (ensure_display() != 0) return 0;
    int at = 0;
    Window root = DefaultRootWindow(dpy);
    Atom list = atom("_NET_CLIENT_LIST");
    Atom actual; int fmt; unsigned long n = 0, after; unsigned char *data = NULL;
    Window active = 0;
    prop_window(root, atom("_NET_ACTIVE_WINDOW"), &active);
    n = 0;
    if (XGetWindowProperty(dpy, root, list, 0, 4096, False, XA_WINDOW, &actual, &fmt, &n, &after, &data) == Success && data) {
        Window *wins = (Window *)data;
        for (unsigned long i = 0; i < n; i++) at = append_app(buf, cap, at, wins[i], active);
        XFree(data);
    } else {
        /* XWayland WMs such as Weston may omit _NET_CLIENT_LIST. Walk the tree. */
        if (data) XFree(data);
        Window wins[256];
        unsigned count = 0;
        walk_clients(root, wins, &count, 256);
        for (unsigned i = 0; i < count; i++) at = append_app(buf, cap, at, wins[i], active);
    }
    buf[at] = 0;
    return at;
}

int bb_activate(int32_t pid) {
    if (ensure_display() != 0) return -1;
    Window root = DefaultRootWindow(dpy);
    Atom list = atom("_NET_CLIENT_LIST");
    Atom actual; int fmt; unsigned long n = 0, after; unsigned char *data = NULL;
    Window wins[256];
    unsigned count = 0;
    if (XGetWindowProperty(dpy, root, list, 0, 4096, False, XA_WINDOW, &actual, &fmt, &n, &after, &data) == Success && data) {
        Window *from_prop = (Window *)data;
        count = n < 256 ? (unsigned)n : 256;
        for (unsigned i = 0; i < count; i++) wins[i] = from_prop[i];
        XFree(data);
    } else {
        if (data) XFree(data);
        walk_clients(root, wins, &count, 256);
    }
    int ok = -1;
    for (unsigned i = 0; i < count; i++) {
        unsigned long wp = prop_cardinal(wins[i], atom("_NET_WM_PID"));
        if ((int32_t)wp == pid || (int32_t)wins[i] == pid) {
            XEvent ev; memset(&ev, 0, sizeof ev);
            ev.xclient.type = ClientMessage;
            ev.xclient.window = wins[i];
            ev.xclient.message_type = atom("_NET_ACTIVE_WINDOW");
            ev.xclient.format = 32;
            ev.xclient.data.l[0] = 2; /* pager */
            ev.xclient.data.l[1] = CurrentTime;
            ev.xclient.data.l[2] = 0;
            XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
            XMapRaised(dpy, wins[i]);
            XSetInputFocus(dpy, wins[i], RevertToParent, CurrentTime);
            XFlush(dpy);
            ok = 0;
            break;
        }
    }
    return ok;
}

int bb_launch(const uint8_t *path, uint64_t n) {
    if (!path || n == 0 || n > 1000) return -1;
    char cmd[1100];
    memcpy(cmd, path, n); cmd[n] = 0;
    pid_t child = fork();
    if (child == 0) {
        setsid();
        execlp(cmd, cmd, (char *)NULL);
        _exit(127);
    }
    return child > 0 ? 0 : -1;
}

static int fill_time(uint8_t *buf, uint64_t cap, const char *fmt) {
    time_t now = time(NULL);
    struct tm local; localtime_r(&now, &local);
    char tmp[64];
    strftime(tmp, sizeof tmp, fmt, &local);
    size_t n = strlen(tmp);
    if (n + 1 > cap) return 0;
    memcpy(buf, tmp, n); buf[n] = 0;
    return (int)n;
}
int bb_clock(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%H:%M"); }
int bb_date(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%a %d %b"); }

static void put_pixel32(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    unsigned char *row = (unsigned char *)img->data + (size_t)y * (size_t)img->bytes_per_line;
    unsigned char *p = row + (size_t)x * 4;
    if (img->byte_order == LSBFirst) {
        p[0] = b; p[1] = g; p[2] = r; p[3] = 0;
    } else {
        p[0] = 0; p[1] = r; p[2] = g; p[3] = b;
    }
}

int bb_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h) {
    if (!dpy || !img || !rgba || n < (uint64_t)w * (uint64_t)h * 4) return -1;
    int depth = DefaultDepth(dpy, DefaultScreen(dpy));
    int fast = img->bits_per_pixel == 32 && depth >= 24 &&
               img->red_mask == 0xff0000 && img->green_mask == 0xff00 && img->blue_mask == 0xff;
    for (int y = 0; y < h && y < win_h; y++) {
        for (int x = 0; x < w && x < win_w; x++) {
            const uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
            if (fast) {
                put_pixel32(x, y, p[0], p[1], p[2]);
            } else {
                unsigned long pixel;
                if (depth >= 24) pixel = ((unsigned long)p[0] << 16) | ((unsigned long)p[1] << 8) | p[2];
                else pixel = p[0];
                XPutPixel(img, x, y, pixel);
            }
        }
    }
    XPutImage(dpy, win, gc, img, 0, 0, 0, 0, (unsigned)win_w, (unsigned)win_h);
    XFlush(dpy);
    return 0;
}

/* Stubs for the shared native interface. A Linux agent can replace these. */
int bb_place(int32_t top, int32_t hide_dock) { (void)top; (void)hide_dock; return 0; }
void bb_restore(void) {}
int bb_installed(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_windows(uint8_t *buf, uint64_t cap) { return bb_apps(buf, cap); }
int bb_activate_window(int32_t wid) { return bb_activate(wid); }
int bb_close_window(int32_t wid) { (void)wid; return -1; }
int bb_preview(int32_t wid, uint8_t *rgba, uint64_t rn, int32_t w, int32_t h) {
    (void)wid; if (rgba && w > 0 && h > 0 && rn >= (uint64_t)w * (uint64_t)h * 4) memset(rgba, 0, (size_t)w * (size_t)h * 4); return -1;
}
int bb_tray(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_tray_click(int32_t id) { (void)id; return -1; }
int bb_clip_seq(void) { return 0; }
int bb_clip_get(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_clip_set(const uint8_t *s, uint64_t n) { (void)s; (void)n; return -1; }
int bb_home(uint8_t *buf, uint64_t cap) {
    const char *h = getenv("HOME");
    if (!buf || cap < 2) return 0;
    snprintf((char *)buf, cap, "%s/.local/share/BloodBar", h ? h : "/tmp");
    return (int)strlen((char *)buf);
}
int bb_read(const uint8_t *path, uint64_t n, uint8_t *buf, uint64_t cap) {
    if (!path || !buf || cap < 2 || n >= 1024) return -1;
    char name[1024]; memcpy(name, path, n); name[n] = 0;
    FILE *f = fopen(name, "rb");
    if (!f) { buf[0] = 0; return 0; }
    size_t r = fread(buf, 1, cap - 1, f); fclose(f); buf[r] = 0; return (int)r;
}
int bb_write(const uint8_t *path, uint64_t n, const uint8_t *buf, uint64_t cap) {
    if (!path || n >= 1024) return -1;
    char name[1024]; memcpy(name, path, n); name[n] = 0;
    FILE *f = fopen(name, "wb"); if (!f) return -1;
    fwrite(buf, 1, cap, f); fclose(f); return 0;
}
int bb_volume_get(void) { return 50; }
int bb_volume_set(int32_t v) { (void)v; return -1; }
int bb_bright_get(void) { return 50; }
int bb_bright_set(int32_t v) { (void)v; return -1; }
int bb_wifi(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_wifi_power(int32_t on) { (void)on; return -1; }
int bb_bt(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_bt_power(int32_t on) { (void)on; return -1; }
int bb_dark_get(void) { return 1; }
int bb_dark_set(int32_t on) { (void)on; return -1; }
int bb_stats(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 16) return 0;
    snprintf((char *)buf, cap, "0\t0\t0\t-1\t0\t0\n");
    return (int)strlen((char *)buf);
}
int bb_power(int32_t op) { (void)op; return -1; }
int bb_media(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_media_cmd(int32_t op) { (void)op; return -1; }
int bb_fetch(const uint8_t *url, uint64_t n, const uint8_t *path, uint64_t pn) { (void)url; (void)n; (void)path; (void)pn; return -1; }
int bb_search(const uint8_t *q, uint64_t n, uint8_t *buf, uint64_t cap) { (void)q; (void)n; if (buf && cap) buf[0] = 0; return 0; }
int bb_notes(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_mail(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
int bb_limits(uint8_t *buf, uint64_t cap) { if (buf && cap) buf[0] = 0; return 0; }
void bb_block(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double round, uint32_t color) { (void)rgba; (void)rn; (void)w; (void)h; (void)x; (void)y; (void)bw; (void)bh; (void)round; (void)color; }
void bb_line(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x0, double y0, double x1, double y1, double thick, uint32_t color) { (void)rgba; (void)rn; (void)w; (void)h; (void)x0; (void)y0; (void)x1; (void)y1; (void)thick; (void)color; }
void bb_mark(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, int32_t kind) { (void)rgba; (void)rn; (void)w; (void)h; (void)x; (void)y; (void)size; (void)color; (void)kind; }
void bb_icon_file(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, const uint8_t *path, uint64_t n) { (void)rgba; (void)rn; (void)w; (void)h; (void)x; (void)y; (void)size; (void)path; (void)n; }
