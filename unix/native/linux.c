/* Linux host: an X11 dock with EWMH hints, or native Wayland layer-shell.
   Extra desktop features live in linux_apps.c, linux_features.c, and linux_wl.c. */
#include "host.h"
#include "linux_priv.h"
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/shape.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static Display *dpy;
static Window win;
static GC gc;
static XImage *img;
static Colormap cmap;
static Visual *visual;
static int depth;
static int win_w, win_h, screen_w, screen_h;
static int use_argb;
static struct timespec t0;
static char *pixbuf;
static int hold_down;
static int use_wayland;
static int bar_top;
static int strut_on = 1;
static int strut_px = 56;

static Atom atom(const char *n) { return XInternAtom(dpy, n, False); }

Display *bb_x_display(void) { return dpy; }
Window bb_x_window(void) { return win; }
int bb_x_width(void) { return win_w; }
int bb_x_height(void) { return win_h; }
int bb_x_screen_w(void) { return screen_w; }
int bb_x_screen_h(void) { return screen_h; }
int bb_x_argb(void) { return use_argb; }
int bb_x_top(void) { return bar_top; }
Atom bb_x_atom(const char *name) { return dpy ? atom(name) : None; }

static int compositor_present(int scr) {
    char sel[32];
    snprintf(sel, sizeof sel, "_NET_WM_CM_S%d", scr);
    return XGetSelectionOwner(dpy, XInternAtom(dpy, sel, True)) != None;
}

static int pick_argb_visual(int scr, XVisualInfo *out) {
    XVisualInfo tmpl;
    int n = 0;
    tmpl.screen = scr;
    tmpl.depth = 32;
    tmpl.class = TrueColor;
    XVisualInfo *list = XGetVisualInfo(dpy, VisualScreenMask | VisualDepthMask | VisualClassMask, &tmpl, &n);
    if (!list || n <= 0) {
        if (list) XFree(list);
        return 0;
    }
    *out = list[0];
    XFree(list);
    return 1;
}

static int x_error(Display *d, XErrorEvent *e) {
    (void)d;
    (void)e;
    return 0;
}

static int ensure_display_ex(int quiet) {
    if (dpy) return 0;
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        if (!quiet) fprintf(stderr, "Blood Bar needs an X11 display. On Wayland, start it with XWayland (DISPLAY set).\n");
        return 1;
    }
    XSetErrorHandler(x_error);
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int scr = DefaultScreen(dpy);
    screen_w = DisplayWidth(dpy, scr);
    screen_h = DisplayHeight(dpy, scr);
    return 0;
}

static int ensure_display(void) { return ensure_display_ex(use_wayland); }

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
    const char *force_x11 = getenv("BLOODBAR_X11");
    if (!force_x11 && bb_wl_available() && bb_wl_open(w, h, scale) == 0) {
        use_wayland = 1;
        /* XWayland, when present, still supplies the client list, tray, and clipboard. */
        ensure_display_ex(1);
        /* Clipboard and tray need an X window. The bar itself is a Wayland surface. */
        if (dpy && !win) {
            int scr = DefaultScreen(dpy);
            win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), -40, -40, 1, 1, 0, 0, 0);
            XSelectInput(dpy, win, PropertyChangeMask | StructureNotifyMask);
            XFlush(dpy);
        }
        bb_linux_apps_init();
        bb_linux_features_init();
        return 0;
    }
    if (ensure_display() != 0) return 1;
    int scr = DefaultScreen(dpy);
    screen_w = DisplayWidth(dpy, scr);
    screen_h = DisplayHeight(dpy, scr);
    win_w = screen_w;
    /* Shared panels draw above the liquid and need the same tall surface as macOS. */
    /* Match the macOS bar height so the shared Start and quick-settings panels fit. */
    win_h = screen_h < 720 ? screen_h : 720;
    int y = bar_top ? 0 : screen_h - win_h;
    visual = DefaultVisual(dpy, scr);
    depth = DefaultDepth(dpy, scr);
    cmap = DefaultColormap(dpy, scr);
    use_argb = 0;
    XVisualInfo argb;
    if (compositor_present(scr) && pick_argb_visual(scr, &argb)) {
        visual = argb.visual;
        depth = argb.depth;
        cmap = XCreateColormap(dpy, RootWindow(dpy, scr), visual, AllocNone);
        use_argb = 1;
    }
    XSetWindowAttributes attr;
    memset(&attr, 0, sizeof attr);
    attr.colormap = cmap;
    attr.background_pixel = 0;
    attr.border_pixel = 0;
    attr.event_mask = ExposureMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | LeaveWindowMask | KeyPressMask | StructureNotifyMask;
    win = XCreateWindow(dpy, RootWindow(dpy, scr), 0, y, (unsigned)win_w, (unsigned)win_h, 0,
                        depth, InputOutput, visual, CWColormap | CWBackPixel | CWBorderPixel | CWEventMask, &attr);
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
    if (bar_top) {
        strut[2] = strut_px;
        strut[8] = 0;
        strut[9] = screen_w - 1;
    } else {
        strut[3] = strut_px; /* bottom: only the bar, not the tall panel surface */
        strut[10] = 0;
        strut[11] = screen_w - 1;
    }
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
    img = XCreateImage(dpy, visual, (unsigned)depth, ZPixmap, 0, pixbuf, (unsigned)win_w, (unsigned)win_h, 32, 0);
    if (!pixbuf || !img) {
        fprintf(stderr, "Blood Bar could not allocate the X11 image.\n");
        return 1;
    }
    *w = win_w; *h = win_h; *scale = 1.0;
    bb_linux_apps_init();
    bb_linux_features_init();
    XFlush(dpy);
    return 0;
}

void bb_close(void) {
    bb_linux_features_shutdown();
    bb_linux_apps_shutdown();
    if (use_wayland) {
        bb_wl_close();
        use_wayland = 0;
        if (dpy) {
            if (win) { XDestroyWindow(dpy, win); win = 0; }
            XCloseDisplay(dpy);
            dpy = NULL;
        }
        return;
    }
    if (!dpy) return;
    if (img) { img->data = NULL; XDestroyImage(img); img = NULL; }
    free(pixbuf); pixbuf = NULL;
    if (win) { XDestroyWindow(dpy, win); win = 0; }
    if (use_argb && cmap) { XFreeColormap(dpy, cmap); cmap = 0; }
    XCloseDisplay(dpy);
    dpy = NULL;
}

int bb_poll(int32_t *kind, double *x, double *y, int32_t *key) {
    *kind = 0; *key = 0;
    if (use_wayland) {
        bb_linux_features_tick();
        if (dpy) {
            while (XPending(dpy)) {
                XEvent e;
                XNextEvent(dpy, &e);
                bb_linux_features_poll(&e);
            }
        }
        if (bb_linux_take_event(kind, key)) return 1;
        if (bb_wl_poll(kind, x, y, key)) return 1;
        return bb_linux_take_event(kind, key);
    }
    if (!dpy) return 0;
    bb_linux_features_tick();
    if (bb_linux_take_event(kind, key)) return 1;
    if (bb_linux_take_event(kind, key)) return 1;
    while (XPending(dpy)) {
        XEvent e;
        XNextEvent(dpy, &e);
        bb_linux_features_poll(&e);
        if (bb_linux_take_event(kind, key)) return 1;
        if (e.type == SelectionRequest || e.type == SelectionNotify || e.type == KeyRelease) continue;
        if (e.type == ClientMessage && e.xclient.message_type == atom("_NET_SYSTEM_TRAY_OPCODE")) continue;
        if (e.type == MotionNotify) { *kind = 1; *x = e.xmotion.x; *y = e.xmotion.y; return 1; }
        if (e.type == LeaveNotify) {
            /* Ignore the leave that fires when the pointer crosses a child, or a grab ends. */
            if (e.xcrossing.mode != NotifyNormal || e.xcrossing.detail == NotifyInferior) continue;
            *kind = 2;
            return 1;
        }
        if (e.type == ButtonPress && e.xbutton.button == 1) {
            hold_down = 3; /* so a short click is still seen by the 16 ms frame loop */
            *kind = 3; *x = e.xbutton.x; *y = e.xbutton.y; return 1;
        }
        if (e.type == ButtonRelease && e.xbutton.button == 1) {
            hold_down = 0;
            *kind = 4; *x = e.xbutton.x; *y = e.xbutton.y; return 1;
        }
        if (e.type == ButtonPress && (e.xbutton.button == 4 || e.xbutton.button == 5)) {
            *kind = 11; *key = e.xbutton.button == 4 ? 1 : -1; *x = e.xbutton.x; *y = e.xbutton.y; return 1;
        }
        if (e.type == ButtonPress && e.xbutton.button == 3) { *kind = 17; *x = e.xbutton.x; *y = e.xbutton.y; return 1; }
        if (e.type == KeyPress) {
            if (bb_linux_features_key(&e.xkey)) {
                if (bb_linux_take_event(kind, key)) return 1;
                return 0;
            }
            *kind = 13; *key = (int)e.xkey.keycode;
            char buf[8] = {0};
            KeySym ks;
            XLookupString(&e.xkey, buf, sizeof buf, &ks, NULL);
            if (ks == XK_BackSpace) *key = 51; /* shared Start panel uses the macOS backspace code */
            if (buf[0] == 'q') *kind = 6;
            return 1;
        }
        if (e.type == ClientMessage) {
            Atom wm_delete = atom("WM_DELETE_WINDOW");
            if ((Atom)e.xclient.data.l[0] == wm_delete) { *kind = 6; return 1; }
        }
        if (e.type == DestroyNotify && e.xdestroywindow.window == win) { *kind = 6; return 1; }
        if (e.xany.window != win) continue;
    }
    return 0;
}

void bb_pointer(double *x, double *y, int32_t *down) {
    *x = -9; *y = -9; *down = 0;
    if (use_wayland) { bb_wl_pointer(x, y, down); return; }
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
    char path[512];
    snprintf(path, sizeof path, "%s", label);
    XClassHint hint = {0};
    if (XGetClassHint(dpy, w, &hint)) {
        const char *cls = hint.res_class ? hint.res_class : hint.res_name;
        char desk[512], icon[128];
        if (cls && bb_linux_desktop_for_class(cls, desk, sizeof desk, icon, sizeof icon))
            snprintf(path, sizeof path, "%s", desk);
        if (hint.res_name) XFree(hint.res_name);
        if (hint.res_class) XFree(hint.res_class);
    }
    char line[768];
    int front = w == active ? 1 : 0;
    int wrote = snprintf(line, sizeof line, "%lu\t%d\t%s\t%s\n", pid ? pid : (unsigned long)w, front, label, path);
    if (wrote > 0 && (uint64_t)at + (uint64_t)wrote + 1 < cap) {
        memcpy(buf + at, line, (size_t)wrote);
        at += wrote;
    }
    return at;
}

static int sway_session(void);
static int sway_append_apps(uint8_t *buf, uint64_t cap, int at);
static int sway_focus_pid(int32_t pid);

int bb_apps(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    buf[0] = 0;
    if (sway_session()) {
        int at = sway_append_apps(buf, cap, 0);
        buf[at] = 0;
        if (at > 0) return at;
    }
    if (ensure_display() != 0) return 0;
    if (!dpy) return 0;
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
    if (sway_session() && sway_focus_pid(pid) == 0) return 0;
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
    return bb_linux_launch(cmd);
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

static void put_pixel32(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    unsigned char *row = (unsigned char *)img->data + (size_t)y * (size_t)img->bytes_per_line;
    unsigned char *p = row + (size_t)x * 4;
    if (use_argb) {
        /* Premultiply so a compositor can blend the dock over the desktop. */
        uint8_t pr = (uint8_t)((r * a) / 255), pg = (uint8_t)((g * a) / 255), pb = (uint8_t)((b * a) / 255);
        if (img->byte_order == LSBFirst) {
            p[0] = pb; p[1] = pg; p[2] = pr; p[3] = a;
        } else {
            p[0] = a; p[1] = pr; p[2] = pg; p[3] = pb;
        }
        return;
    }
    if (img->byte_order == LSBFirst) {
        p[0] = b; p[1] = g; p[2] = r; p[3] = 0;
    } else {
        p[0] = 0; p[1] = r; p[2] = g; p[3] = b;
    }
}

static int shaped_top = -1;

static void shape_input(const uint8_t *rgba, int w, int h) {
    if (!dpy || !win || !rgba) return;
    int top = h;
    int bar = h > strut_px ? h - strut_px : 0;
    for (int y = 0; y < bar && top == h; y++) {
        for (int x = 0; x < w; x++) {
            if (rgba[((size_t)y * (size_t)w + (size_t)x) * 4 + 3] > 12) { top = y; break; }
        }
    }
    if (top > bar) top = bar;
    if (top == shaped_top) return;
    shaped_top = top;
    XRectangle rect = { 0, (short)top, (unsigned short)w, (unsigned short)(h - top) };
    XserverRegion region = XFixesCreateRegion(dpy, &rect, 1);
    XFixesSetWindowShapeRegion(dpy, win, ShapeInput, 0, 0, region);
    XFixesDestroyRegion(dpy, region);
}

int bb_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h) {
    if (use_wayland) return bb_wl_present(rgba, n, w, h);
    if (!dpy || !img || !rgba || n < (uint64_t)w * (uint64_t)h * 4) return -1;
    shape_input(rgba, w, h);
    int fast = img->bits_per_pixel == 32 &&
               img->red_mask == 0xff0000 && img->green_mask == 0xff00 && img->blue_mask == 0xff;
    for (int y = 0; y < h && y < win_h; y++) {
        for (int x = 0; x < w && x < win_w; x++) {
            const uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
            uint8_t r = p[0], g = p[1], b = p[2], a = p[3];
            if (!use_argb && a < 16) { r = g = b = 0; }
            if (fast) {
                put_pixel32(x, y, r, g, b, use_argb ? a : 255);
            } else {
                unsigned long pixel;
                if (depth >= 24) pixel = ((unsigned long)r << 16) | ((unsigned long)g << 8) | b;
                else pixel = r;
                XPutPixel(img, x, y, pixel);
            }
        }
    }
    XPutImage(dpy, win, gc, img, 0, 0, 0, 0, (unsigned)win_w, (unsigned)win_h);
    XFlush(dpy);
    return 0;
}

static void apply_struts(void) {
    if (!dpy || !win) return;
    long strut[12] = {0};
    if (strut_on) {
        if (bar_top) { strut[2] = strut_px; strut[8] = 0; strut[9] = screen_w - 1; }
        else { strut[3] = strut_px; strut[10] = 0; strut[11] = screen_w - 1; }
    }
    XChangeProperty(dpy, win, atom("_NET_WM_STRUT_PARTIAL"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)strut, 12);
    XChangeProperty(dpy, win, atom("_NET_WM_STRUT"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)strut, 4);
    int y = bar_top ? 0 : screen_h - win_h;
    XMoveResizeWindow(dpy, win, 0, y, (unsigned)win_w, (unsigned)win_h);
    XFlush(dpy);
}

int bb_place(int32_t top, int32_t hide_dock) {
    (void)hide_dock; /* Linux has no Dock to hide; the strut is the work-area reservation. */
    bar_top = top ? 1 : 0;
    strut_on = 1;
    if (use_wayland) return bb_wl_place(bar_top);
    apply_struts();
    return 0;
}

void bb_restore(void) {
    strut_on = 0;
    if (!use_wayland) apply_struts();
}

int bb_installed(uint8_t *buf, uint64_t cap) { return bb_linux_installed(buf, cap); }

static int append_window(uint8_t *buf, uint64_t cap, int at, Window w, Window active) {
    if (skip_window(w)) return at;
    char label[256];
    window_label(w, label, (int)sizeof label);
    unsigned long pid = prop_cardinal(w, atom("_NET_WM_PID"));
    int mini = has_atom(w, atom("_NET_WM_STATE"), atom("_NET_WM_STATE_HIDDEN")) ? 1 : 0;
    char line[512];
    int wrote = snprintf(line, sizeof line, "%d\t%lu\t%d\t%d\t%s\n",
                         (int32_t)w, pid ? pid : (unsigned long)w, w == active ? 1 : 0, mini, label);
    if (wrote > 0 && (uint64_t)at + (uint64_t)wrote + 1 < cap) {
        memcpy(buf + at, line, (size_t)wrote);
        at += wrote;
    }
    return at;
}

/* Sway lists native windows over its IPC socket. XWayland does not see them. */
static char *sway_request(uint32_t type, const char *payload) {
    const char *path = getenv("SWAYSOCK");
    if (!path || !path[0]) return NULL;
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return NULL;
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    snprintf(addr.sun_path, sizeof addr.sun_path, "%s", path);
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) != 0) { close(fd); return NULL; }
    uint32_t len = payload ? (uint32_t)strlen(payload) : 0;
    unsigned char hdr[14];
    memcpy(hdr, "i3-ipc", 6);
    memcpy(hdr + 6, &len, 4);
    memcpy(hdr + 10, &type, 4);
    if (write(fd, hdr, 14) != 14 || (len && write(fd, payload, len) != (ssize_t)len)) { close(fd); return NULL; }
    unsigned char rh[14];
    if (read(fd, rh, 14) != 14) { close(fd); return NULL; }
    uint32_t rlen = 0;
    memcpy(&rlen, rh + 6, 4);
    if (rlen > 4u * 1024u * 1024u) { close(fd); return NULL; }
    char *body = malloc(rlen + 1);
    if (!body) { close(fd); return NULL; }
    uint32_t got = 0;
    while (got < rlen) {
        ssize_t n = read(fd, body + got, rlen - got);
        if (n <= 0) { free(body); close(fd); return NULL; }
        got += (uint32_t)n;
    }
    body[rlen] = 0;
    close(fd);
    return body;
}

static const char *json_string_after(const char *from, const char *key, char *out, int cap) {
    const char *p = strstr(from, key);
    if (!p) return NULL;
    p = strchr(p + strlen(key), '"');
    if (!p) return NULL;
    p++;
    int n = 0;
    while (*p && *p != '"' && n + 1 < cap) {
        if (*p == '\\' && p[1]) p++;
        out[n++] = *p++;
    }
    out[n] = 0;
    return p;
}

static int sway_append_windows(uint8_t *buf, uint64_t cap, int at) {
    char *tree = sway_request(4, NULL);
    if (!tree) return at;
    const char *p = tree;
    while ((p = strstr(p, "\"id\":")) != NULL) {
        const char *next = strstr(p + 5, "\"id\":");
        char slice[4096];
        size_t n = next ? (size_t)(next - p) : strlen(p);
        if (n >= sizeof slice) n = sizeof slice - 1;
        memcpy(slice, p, n);
        slice[n] = 0;
        p += 5;
        if (!strstr(slice, "xdg_shell") && !strstr(slice, "\"xwayland\"")) continue;
        long id = strtol(strstr(slice, "\"id\":") + 5, NULL, 10);
        long pid = 0;
        const char *pidp = strstr(slice, "\"pid\":");
        if (pidp) pid = strtol(pidp + 6, NULL, 10);
        int front = (strstr(slice, "\"focused\":true") || strstr(slice, "\"focused\": true")) ? 1 : 0;
        char title[256];
        title[0] = 0;
        if (!json_string_after(slice, "\"name\":", title, (int)sizeof title) || !title[0])
            json_string_after(slice, "\"app_id\":", title, (int)sizeof title);
        if (!title[0]) snprintf(title, sizeof title, "window");
        sanitize(title);
        char line[512];
        int wrote = snprintf(line, sizeof line, "%ld\t%ld\t%d\t0\t%s\n", id, pid ? pid : id, front, title);
        if (wrote > 0 && (uint64_t)at + (uint64_t)wrote + 1 < cap) {
            memcpy(buf + at, line, (size_t)wrote);
            at += wrote;
        }
    }
    free(tree);
    return at;
}

static int sway_focus(int32_t id);

int bb_sway_class_for_pid(int32_t pid, char *cls, int cap) {
    if (!cls || cap < 2 || !getenv("SWAYSOCK")) return 0;
    cls[0] = 0;
    char *tree = sway_request(4, NULL);
    if (!tree) return 0;
    const char *p = tree;
    int found = 0;
    while ((p = strstr(p, "\"id\":")) != NULL) {
        const char *next = strstr(p + 5, "\"id\":");
        char slice[4096];
        size_t n = next ? (size_t)(next - p) : strlen(p);
        if (n >= sizeof slice) n = sizeof slice - 1;
        memcpy(slice, p, n);
        slice[n] = 0;
        p += 5;
        if (!strstr(slice, "xdg_shell") && !strstr(slice, "\"xwayland\"")) continue;
        const char *pidp = strstr(slice, "\"pid\":");
        long got = pidp ? strtol(pidp + 6, NULL, 10) : 0;
        if (got != (long)pid) continue;
        if (!json_string_after(slice, "\"app_id\":", cls, cap) || !cls[0])
            json_string_after(slice, "\"window_properties\":", cls, cap);
        if (!cls[0]) json_string_after(slice, "\"class\":", cls, cap);
        found = cls[0] != 0;
        break;
    }
    free(tree);
    return found;
}

static int sway_append_apps(uint8_t *buf, uint64_t cap, int at) {
    char *tree = sway_request(4, NULL);
    if (!tree) return at;
    const char *p = tree;
    while ((p = strstr(p, "\"id\":")) != NULL) {
        const char *next = strstr(p + 5, "\"id\":");
        char slice[4096];
        size_t n = next ? (size_t)(next - p) : strlen(p);
        if (n >= sizeof slice) n = sizeof slice - 1;
        memcpy(slice, p, n);
        slice[n] = 0;
        p += 5;
        if (!strstr(slice, "xdg_shell") && !strstr(slice, "\"xwayland\"")) continue;
        long id = strtol(slice + 5, NULL, 10);
        long pid = 0;
        const char *pidp = strstr(slice, "\"pid\":");
        if (pidp) pid = strtol(pidp + 6, NULL, 10);
        int front = (strstr(slice, "\"focused\":true") || strstr(slice, "\"focused\": true")) ? 1 : 0;
        char title[256], app[128], path[512];
        title[0] = 0;
        app[0] = 0;
        if (!json_string_after(slice, "\"name\":", title, (int)sizeof title) || !title[0])
            json_string_after(slice, "\"app_id\":", title, (int)sizeof title);
        if (!title[0]) snprintf(title, sizeof title, "window");
        sanitize(title);
        json_string_after(slice, "\"app_id\":", app, (int)sizeof app);
        if (!app[0]) json_string_after(slice, "\"class\":", app, (int)sizeof app);
        snprintf(path, sizeof path, "%s", app[0] ? app : title);
        char desk[512], icon[128];
        if (app[0] && bb_linux_desktop_for_class(app, desk, sizeof desk, icon, sizeof icon))
            snprintf(path, sizeof path, "%s", desk);
        char line[768];
        int wrote = snprintf(line, sizeof line, "%ld\t%d\t%s\t%s\n", pid ? pid : id, front, title, path);
        if (wrote > 0 && (uint64_t)at + (uint64_t)wrote + 1 < cap) {
            memcpy(buf + at, line, (size_t)wrote);
            at += wrote;
        }
    }
    free(tree);
    return at;
}

static int sway_focus_pid(int32_t pid) {
    char *tree = sway_request(4, NULL);
    if (!tree) return -1;
    const char *p = tree;
    int found = -1;
    while ((p = strstr(p, "\"id\":")) != NULL) {
        const char *next = strstr(p + 5, "\"id\":");
        char slice[4096];
        size_t n = next ? (size_t)(next - p) : strlen(p);
        if (n >= sizeof slice) n = sizeof slice - 1;
        memcpy(slice, p, n);
        slice[n] = 0;
        p += 5;
        if (!strstr(slice, "xdg_shell") && !strstr(slice, "\"xwayland\"")) continue;
        long id = strtol(slice + 5, NULL, 10);
        const char *pidp = strstr(slice, "\"pid\":");
        long got = pidp ? strtol(pidp + 6, NULL, 10) : 0;
        if (got == (long)pid || id == (long)pid) {
            found = sway_focus((int32_t)id);
            break;
        }
    }
    free(tree);
    return found;
}

static int sway_focus(int32_t id) {
    char cmd[64];
    snprintf(cmd, sizeof cmd, "[con_id=%d] focus", id);
    char *reply = sway_request(0, cmd);
    if (!reply) return -1;
    int ok = strstr(reply, "\"success\":true") ? 0 : -1;
    free(reply);
    return ok;
}

static int sway_session(void) {
    return getenv("SWAYSOCK") && (use_wayland || getenv("WAYLAND_DISPLAY"));
}

static int json_int_after(const char *from, const char *key, int *out) {
    const char *p = strstr(from, key);
    if (!p) return 0;
    p += strlen(key);
    while (*p && *p != '-' && (*p < '0' || *p > '9')) p++;
    if (!*p) return 0;
    *out = atoi(p);
    return 1;
}

/* Native Wayland windows have no X pixmap. Capture the Sway rectangle with grim. */
static int sway_preview(int32_t wid, uint8_t *out, int w, int h) {
    char *tree = sway_request(4, NULL);
    if (!tree) return -1;
    const char *p = tree;
    int found = 0, x = 0, y = 0, cw = 0, ch = 0;
    while ((p = strstr(p, "\"id\":")) != NULL) {
        const char *next = strstr(p + 5, "\"id\":");
        char slice[4096];
        size_t n = next ? (size_t)(next - p) : strlen(p);
        if (n >= sizeof slice) n = sizeof slice - 1;
        memcpy(slice, p, n);
        slice[n] = 0;
        p += 5;
        if (!strstr(slice, "xdg_shell") && !strstr(slice, "\"xwayland\"")) continue;
        long id = strtol(slice + 5, NULL, 10);
        if (id != (long)wid) continue;
        const char *rect = strstr(slice, "\"rect\":");
        if (!rect) break;
        if (!json_int_after(rect, "\"x\":", &x) || !json_int_after(rect, "\"y\":", &y) ||
            !json_int_after(rect, "\"width\":", &cw) || !json_int_after(rect, "\"height\":", &ch))
            break;
        found = 1;
        break;
    }
    free(tree);
    if (!found || cw < 8 || ch < 8) return -1;
    if (access("/usr/bin/grim", X_OK) != 0) return -1;
    char geom[64], path[128];
    snprintf(geom, sizeof geom, "%d,%d %dx%d", x, y, cw, ch);
    snprintf(path, sizeof path, "/tmp/bloodbar-preview-%d.png", (int)getpid());
    pid_t child = fork();
    if (child < 0) return -1;
    if (child == 0) {
        execl("/usr/bin/grim", "grim", "-g", geom, path, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    if (waitpid(child, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        unlink(path);
        return -1;
    }
    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file(path, &err);
    unlink(path);
    if (!pb) {
        if (err) g_error_free(err);
        return -1;
    }
    int pw = gdk_pixbuf_get_width(pb), ph = gdk_pixbuf_get_height(pb);
    int stride = gdk_pixbuf_get_rowstride(pb);
    int chn = gdk_pixbuf_get_n_channels(pb);
    const guchar *pix = gdk_pixbuf_get_pixels(pb);
    if (pw < 2 || ph < 2 || chn < 3) {
        g_object_unref(pb);
        return -1;
    }
    /* Cover the preview box and keep the window aspect. */
    double scale = (double)w / pw;
    if ((double)h / ph > scale) scale = (double)h / ph;
    double ox = (pw * scale - w) * 0.5;
    double oy = (ph * scale - h) * 0.5;
    memset(out, 0, (size_t)w * (size_t)h * 4);
    for (int row = 0; row < h; row++) {
        int sy = (int)((row + oy) / scale);
        if (sy < 0) sy = 0;
        if (sy >= ph) sy = ph - 1;
        const guchar *src = pix + sy * stride;
        for (int col = 0; col < w; col++) {
            int sx = (int)((col + ox) / scale);
            if (sx < 0) sx = 0;
            if (sx >= pw) sx = pw - 1;
            uint8_t *d = out + ((size_t)row * (size_t)w + (size_t)col) * 4;
            d[0] = src[sx * chn];
            d[1] = src[sx * chn + 1];
            d[2] = src[sx * chn + 2];
            d[3] = 255;
        }
    }
    g_object_unref(pb);
    return 0;
}

int bb_windows(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    buf[0] = 0;
    if (sway_session()) {
        int at = sway_append_windows(buf, cap, 0);
        buf[at] = 0;
        if (at > 0) return at;
    }
    if (ensure_display() != 0) return 0;
    int at = 0;
    Window root = DefaultRootWindow(dpy);
    Window active = 0;
    prop_window(root, atom("_NET_ACTIVE_WINDOW"), &active);
    Atom actual; int fmt; unsigned long n = 0, after; unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, root, atom("_NET_CLIENT_LIST"), 0, 4096, False, XA_WINDOW, &actual, &fmt, &n, &after, &data) == Success && data) {
        Window *wins = (Window *)data;
        for (unsigned long i = 0; i < n; i++) at = append_window(buf, cap, at, wins[i], active);
        XFree(data);
    } else {
        if (data) XFree(data);
        Window wins[256];
        unsigned count = 0;
        walk_clients(root, wins, &count, 256);
        for (unsigned i = 0; i < count; i++) at = append_window(buf, cap, at, wins[i], active);
    }
    buf[at] = 0;
    return at;
}

int bb_activate_window(int32_t wid) {
    if (sway_session() && sway_focus(wid) == 0) return 0;
    if (ensure_display() != 0) return -1;
    Window w = (Window)(uint32_t)wid;
    XEvent ev; memset(&ev, 0, sizeof ev);
    ev.xclient.type = ClientMessage;
    ev.xclient.window = w;
    ev.xclient.message_type = atom("_NET_ACTIVE_WINDOW");
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = 2;
    ev.xclient.data.l[1] = CurrentTime;
    XSendEvent(dpy, DefaultRootWindow(dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XMapRaised(dpy, w);
    XFlush(dpy);
    return 0;
}

int bb_close_window(int32_t wid) {
    if (ensure_display() != 0) return -1;
    XEvent ev; memset(&ev, 0, sizeof ev);
    ev.xclient.type = ClientMessage;
    ev.xclient.window = (Window)(uint32_t)wid;
    ev.xclient.message_type = atom("_NET_CLOSE_WINDOW");
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = CurrentTime;
    ev.xclient.data.l[1] = 2;
    XSendEvent(dpy, DefaultRootWindow(dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XFlush(dpy);
    return 0;
}

int bb_preview(int32_t wid, uint8_t *rgba, uint64_t rn, int32_t w, int32_t h) {
    if (!rgba || w <= 0 || h <= 0 || rn < (uint64_t)w * (uint64_t)h * 4) return -1;
    memset(rgba, 0, (size_t)w * (size_t)h * 4);
    /* Sway ids are compositor ids. An X window with the same number is a different window. */
    if (sway_session() && sway_preview(wid, rgba, w, h) == 0) return 0;
    if (bb_linux_preview(wid, rgba, w, h) == 0) return 0;
    return -1;
}
int bb_tray(uint8_t *buf, uint64_t cap) { return bb_linux_tray(buf, cap); }
int bb_tray_click(int32_t id) { return bb_linux_tray_click(id); }
int bb_clip_seq(void) { return bb_linux_clip_seq(); }
int bb_clip_get(uint8_t *buf, uint64_t cap) { return bb_linux_clip_get(buf, cap); }
int bb_clip_set(const uint8_t *s, uint64_t n) { return bb_linux_clip_set(s, n); }

static void mkdir_p(const char *path) {
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
    }
    mkdir(tmp, 0755);
}

int bb_home(uint8_t *buf, uint64_t cap) {
    const char *xdg = getenv("XDG_DATA_HOME");
    const char *h = getenv("HOME");
    if (!buf || cap < 2) return 0;
    if (xdg && xdg[0]) snprintf((char *)buf, cap, "%s/BloodBar", xdg);
    else snprintf((char *)buf, cap, "%s/.local/share/BloodBar", h ? h : "/tmp");
    mkdir_p((char *)buf);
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
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", name);
    char *slash = strrchr(dir, '/');
    if (slash) { *slash = 0; mkdir_p(dir); }
    FILE *f = fopen(name, "wb"); if (!f) return -1;
    if (buf && cap) fwrite(buf, 1, cap, f);
    fclose(f); return 0;
}
int bb_volume_get(void) { return bb_linux_volume_get(); }
int bb_volume_set(int32_t v) { return bb_linux_volume_set(v); }
int bb_bright_get(void) { return bb_linux_bright_get(); }
int bb_bright_set(int32_t v) { return bb_linux_bright_set(v); }
int bb_wifi(uint8_t *buf, uint64_t cap) { return bb_linux_wifi(buf, cap); }
int bb_wifi_power(int32_t on) { return bb_linux_wifi_power(on); }
int bb_bt(uint8_t *buf, uint64_t cap) { return bb_linux_bt(buf, cap); }
int bb_bt_power(int32_t on) { return bb_linux_bt_power(on); }
int bb_dark_get(void) { return bb_linux_dark_get(); }
int bb_dark_set(int32_t on) { return bb_linux_dark_set(on); }
int bb_stats(uint8_t *buf, uint64_t cap) { return bb_linux_stats(buf, cap); }
int bb_power(int32_t op) { return bb_linux_power(op); }
int bb_media(uint8_t *buf, uint64_t cap) { return bb_linux_media(buf, cap); }
int bb_media_cmd(int32_t op) { return bb_linux_media_cmd(op); }
int bb_fetch(const uint8_t *url, uint64_t n, const uint8_t *path, uint64_t pn) { return bb_linux_fetch(url, n, path, pn); }
int bb_search(const uint8_t *q, uint64_t n, uint8_t *buf, uint64_t cap) { return bb_linux_search(q, n, buf, cap); }
int bb_notes(uint8_t *buf, uint64_t cap) { return bb_linux_notes(buf, cap); }
int bb_mail(uint8_t *buf, uint64_t cap) { return bb_linux_mail(buf, cap); }
int bb_limits(uint8_t *buf, uint64_t cap) { return bb_linux_limits(buf, cap); }
int bb_output(uint8_t *buf, uint64_t cap) { if (!buf || cap < 2) return 0; snprintf((char *)buf, cap, "Speakers"); return (int)strlen((char *)buf); }
int bb_ymd(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 12) return 0;
    time_t t = time(NULL); struct tm *m = localtime(&t);
    snprintf((char *)buf, cap, "%d\t%d\t%d", m->tm_year + 1900, m->tm_mon + 1, m->tm_mday);
    return (int)strlen((char *)buf);
}
int bb_dock(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    uint8_t raw[8192];
    int n = bb_linux_pins_list(raw, sizeof raw);
    int at = 0, used = 0;
    if (n <= 0) n = bb_linux_installed(raw, sizeof raw);
    raw[n < 0 ? 0 : (n < (int)sizeof raw ? n : (int)sizeof raw - 1)] = 0;
    char *line = (char *)raw;
    while (line && *line && used < 12) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        char *path = strrchr(line, '\t');
        path = path ? path + 1 : line;
        if (path[0]) {
            int len = (int)strlen(path);
            if ((uint64_t)at + (uint64_t)len + 2 >= cap) break;
            memcpy(buf + at, path, (size_t)len);
            at += len;
            buf[at++] = '\n';
            used++;
        }
        line = nl ? nl + 1 : NULL;
    }
    buf[at] = 0;
    return at;
}
int bb_permit(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 8) return 0;
    const char *text = "os\tlinux\naccessibility\tyes\nscreen\tyes\nevents\tyes\nbluetooth\tyes\n";
    int n = (int)strlen(text);
    if ((uint64_t)n >= cap) n = (int)cap - 1;
    memcpy(buf, text, (size_t)n);
    buf[n] = 0;
    return n;
}
int bb_permit_ask(int32_t kind) { (void)kind; return 1; }
int bb_permit_open(int32_t kind) { (void)kind; return 0; }
int bb_relaunch(void) { return 0; }
int bb_events_ok(void) { return 1; }
int bb_prompt_up(void) { return 0; }
