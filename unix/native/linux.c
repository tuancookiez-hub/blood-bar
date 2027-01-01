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
#include <dirent.h>
#include <ctype.h>

static Display *dpy;
static Window win;
static GC gc;
static XImage *img;
static int win_w, win_h, screen_w, screen_h;
static struct timespec t0;
static char *pixbuf;

static Atom atom(const char *n) { return XInternAtom(dpy, n, False); }

int bb_open(int32_t *w, int32_t *h, double *scale) {
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Blood Bar needs an X11 display. On Wayland, start it with XWayland (DISPLAY set).\n");
        return 1;
    }
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int scr = DefaultScreen(dpy);
    screen_w = DisplayWidth(dpy, scr);
    screen_h = DisplayHeight(dpy, scr);
    win_w = screen_w;
    win_h = 240;
    int y = screen_h - win_h;
    win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, y, win_w, win_h, 0, 0, 0);
    XSetWindowAttributes attr;
    attr.override_redirect = False;
    XSelectInput(dpy, win, ExposureMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | LeaveWindowMask | KeyPressMask | StructureNotifyMask);
    Atom type = atom("_NET_WM_WINDOW_TYPE");
    Atom dock = atom("_NET_WM_WINDOW_TYPE_DOCK");
    XChangeProperty(dpy, win, type, XA_ATOM, 32, PropModeReplace, (unsigned char *)&dock, 1);
    Atom state = atom("_NET_WM_STATE");
    Atom above = atom("_NET_WM_STATE_ABOVE");
    Atom sticky = atom("_NET_WM_STATE_STICKY");
    Atom states[2] = { above, sticky };
    XChangeProperty(dpy, win, state, XA_ATOM, 32, PropModeReplace, (unsigned char *)states, 2);
    long strut[12] = {0};
    strut[3] = win_h; /* bottom */
    strut[10] = 0;
    strut[11] = screen_w - 1;
    XChangeProperty(dpy, win, atom("_NET_WM_STRUT_PARTIAL"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)strut, 12);
    XStoreName(dpy, win, "Blood Bar");
    XMapRaised(dpy, win);
    gc = XCreateGC(dpy, win, 0, NULL);
    pixbuf = calloc((size_t)win_w * (size_t)win_h, 4);
    img = XCreateImage(dpy, DefaultVisual(dpy, scr), DefaultDepth(dpy, scr), ZPixmap, 0, pixbuf, win_w, win_h, 32, 0);
    *w = win_w; *h = win_h; *scale = 1.0;
    XFlush(dpy);
    return 0;
}

void bb_close(void) {
    if (!dpy) return;
    if (img) { img->data = NULL; XDestroyImage(img); img = NULL; }
    free(pixbuf); pixbuf = NULL;
    if (win) XDestroyWindow(dpy, win);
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
        if (e.type == ButtonPress && e.xbutton.button == 1) { *kind = 3; *x = e.xbutton.x; *y = e.xbutton.y; return 1; }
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
        if (e.type == DestroyNotify) { *kind = 6; return 1; }
    }
    return 0;
}

void bb_pointer(double *x, double *y, int32_t *down) {
    *x = -9; *y = -9; *down = 0;
    if (!dpy) return;
    Window root, child; int rx, ry, wx, wy; unsigned mask;
    if (XQueryPointer(dpy, win, &root, &child, &rx, &ry, &wx, &wy, &mask)) {
        *x = wx; *y = wy; *down = (mask & Button1Mask) ? 1 : 0;
        if (wx < 0 || wy < 0 || wx > win_w || wy > win_h) { *x = -9; *y = -9; }
    }
}

void bb_sleep(uint32_t ms) { usleep(ms * 1000); }

double bb_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - t0.tv_sec) + (t.tv_nsec - t0.tv_nsec) / 1e9;
}

int bb_screen(int32_t *sw, int32_t *sh) { *sw = screen_w; *sh = screen_h; return 0; }

static int read_file(const char *path, char *out, int cap) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    int n = (int)fread(out, 1, cap - 1, f);
    fclose(f);
    if (n < 0) n = 0;
    out[n] = 0;
    return n;
}

int bb_apps(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    int at = 0;
    Window root = DefaultRootWindow(dpy);
    Atom list = atom("_NET_CLIENT_LIST");
    Atom actual; int fmt; unsigned long n = 0, after; unsigned char *data = NULL;
    Window active = 0;
    unsigned char *adata = NULL;
    if (XGetWindowProperty(dpy, root, atom("_NET_ACTIVE_WINDOW"), 0, 1, False, XA_WINDOW, &actual, &fmt, &n, &after, &adata) == Success && adata) {
        active = *(Window *)adata;
        XFree(adata);
    }
    n = 0;
    if (XGetWindowProperty(dpy, root, list, 0, 4096, False, XA_WINDOW, &actual, &fmt, &n, &after, &data) != Success || !data) {
        buf[0] = 0; return 0;
    }
    Window *wins = (Window *)data;
    for (unsigned long i = 0; i < n; i++) {
        XClassHint hint = {0};
        char *name = NULL;
        XFetchName(dpy, wins[i], &name);
        XGetClassHint(dpy, wins[i], &hint);
        const char *label = hint.res_name ? hint.res_name : (name ? name : "window");
        /* pid */
        unsigned long pid = 0, pn = 0;
        unsigned char *pdata = NULL;
        if (XGetWindowProperty(dpy, wins[i], atom("_NET_WM_PID"), 0, 1, False, XA_CARDINAL, &actual, &fmt, &pn, &after, &pdata) == Success && pdata) {
            pid = *(unsigned long *)pdata;
            XFree(pdata);
        }
        char line[512];
        int front = wins[i] == active ? 1 : 0;
        int wrote = snprintf(line, sizeof line, "%lu\t%d\t%s\t%s\n", pid ? pid : (unsigned long)wins[i], front, label, label);
        if (wrote > 0 && (uint64_t)at + (uint64_t)wrote + 1 < cap) {
            memcpy(buf + at, line, (size_t)wrote);
            at += wrote;
        }
        if (name) XFree(name);
        if (hint.res_name) XFree(hint.res_name);
        if (hint.res_class) XFree(hint.res_class);
        (void)read_file;
    }
    XFree(data);
    buf[at] = 0;
    return at;
}

int bb_activate(int32_t pid) {
    if (!dpy) return -1;
    Window root = DefaultRootWindow(dpy);
    Atom list = atom("_NET_CLIENT_LIST");
    Atom actual; int fmt; unsigned long n = 0, after; unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, root, list, 0, 4096, False, XA_WINDOW, &actual, &fmt, &n, &after, &data) != Success || !data) return -1;
    Window *wins = (Window *)data;
    int ok = -1;
    for (unsigned long i = 0; i < n; i++) {
        unsigned long wp = 0, pn = 0, aft; unsigned char *pdata = NULL; Atom act; int f;
        if (XGetWindowProperty(dpy, wins[i], atom("_NET_WM_PID"), 0, 1, False, XA_CARDINAL, &act, &f, &pn, &aft, &pdata) == Success && pdata) {
            wp = *(unsigned long *)pdata; XFree(pdata);
        }
        if ((int32_t)wp == pid || (int32_t)wins[i] == pid) {
            XEvent ev; memset(&ev, 0, sizeof ev);
            ev.xclient.type = ClientMessage;
            ev.xclient.window = wins[i];
            ev.xclient.message_type = atom("_NET_ACTIVE_WINDOW");
            ev.xclient.format = 32;
            ev.xclient.data.l[0] = 1;
            ev.xclient.data.l[1] = CurrentTime;
            XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
            XMapRaised(dpy, wins[i]);
            XFlush(dpy);
            ok = 0;
            break;
        }
    }
    XFree(data);
    return ok;
}

int bb_launch(const uint8_t *path, uint64_t n) {
    if (!path || n == 0 || n > 1000) return -1;
    char cmd[1100];
    memcpy(cmd, path, n); cmd[n] = 0;
    if (fork() == 0) {
        setsid();
        execlp(cmd, cmd, (char *)NULL);
        _exit(127);
    }
    return 0;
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

int bb_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h) {
    if (!dpy || !img || !rgba || n < (uint64_t)w * (uint64_t)h * 4) return -1;
    int depth = DefaultDepth(dpy, DefaultScreen(dpy));
    for (int y = 0; y < h && y < win_h; y++) {
        for (int x = 0; x < w && x < win_w; x++) {
            const uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
            unsigned long pixel;
            if (depth >= 24) pixel = ((unsigned long)p[0] << 16) | ((unsigned long)p[1] << 8) | p[2];
            else pixel = p[0];
            XPutPixel(img, x, y, pixel);
        }
    }
    XPutImage(dpy, win, gc, img, 0, 0, 0, 0, win_w, win_h);
    XFlush(dpy);
    return 0;
}
