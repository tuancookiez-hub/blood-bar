/* Linux desktop services behind unix/NATIVE.md: tray, Alt+Tab, previews,
   clipboard, quick settings, stats, and power. The shared Blood UI draws panels. */
#define _GNU_SOURCE
#include "linux_priv.h"
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/Xcomposite.h>
#include <X11/extensions/Xfixes.h>
#include <dbus/dbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/statvfs.h>
#include <time.h>
#include <dirent.h>

static int inited;
static DBusConnection *dbus;
static int xfixes_event;
static Window tray_win;
static Window tray_icons[32];
static char tray_names[32][64];
static int ntray;
static char sni_items[32][160];
static int nsni;
static int menu_open;
static int menu_ids[16];
static char menu_labels[16][80];
static int nmenu;
static char menu_dest[128];
static char menu_path[160];
static char clip_now[4096];
static char clip_offer[4096];
static int clip_seq;
static int switch_held;
static int ev_kind[16], ev_key[16], ev_n;
static int cached_vol = -1, cached_bri = -1, cached_mute;
static time_t cached_quick_at;

void bb_linux_queue_event(int32_t kind, int32_t key) {
    if (ev_n >= 16) return;
    ev_kind[ev_n] = kind;
    ev_key[ev_n] = key;
    ev_n++;
}

int bb_linux_take_event(int32_t *kind, int32_t *key) {
    if (ev_n <= 0) return 0;
    *kind = ev_kind[0];
    *key = ev_key[0];
    memmove(ev_kind, ev_kind + 1, (size_t)(ev_n - 1) * sizeof ev_kind[0]);
    memmove(ev_key, ev_key + 1, (size_t)(ev_n - 1) * sizeof ev_key[0]);
    ev_n--;
    return 1;
}

static void ensure_pulse(void) {
    static int tried;
    if (tried) return;
    tried = 1;
    if (system("timeout 0.4 pactl info >/dev/null 2>&1") == 0) return;
    const char *cands[] = {
        "/tmp/weston-runtime/pulse/native",
        NULL
    };
    for (int i = 0; cands[i]; i++) {
        if (access(cands[i], R_OK) != 0) continue;
        char server[280];
        snprintf(server, sizeof server, "unix:%s", cands[i]);
        setenv("PULSE_SERVER", server, 1);
        if (system("timeout 0.4 pactl info >/dev/null 2>&1") == 0) return;
    }
    const char *runtime = getenv("XDG_RUNTIME_DIR");
    if (runtime) {
        char sock[256];
        snprintf(sock, sizeof sock, "%s/pulse/native", runtime);
        if (access(sock, R_OK) == 0) setenv("PULSE_SERVER", sock, 1);
    }
}

static int run_cmd(const char *cmd, char *out, size_t cap) {
    ensure_pulse();
    char timed[640];
    snprintf(timed, sizeof timed, "timeout 0.6 %s", cmd);
    FILE *p = popen(timed, "r");
    if (!p) return -1;
    if (out && cap) {
        size_t n = fread(out, 1, cap - 1, p);
        out[n] = 0;
        while (n && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = 0;
    } else {
        char sink[128];
        while (fread(sink, 1, sizeof sink, p) > 0) {}
    }
    return pclose(p);
}

static int copy_out(uint8_t *buf, uint64_t cap, const char *s) {
    if (!buf || cap < 2) return 0;
    if (!s) s = "";
    size_t n = strlen(s);
    if (n + 1 > cap) n = cap - 1;
    memcpy(buf, s, n);
    buf[n] = 0;
    return (int)n;
}

static int append_line(uint8_t *buf, uint64_t cap, int at, const char *line) {
    int n = (int)strlen(line);
    if ((uint64_t)at + (uint64_t)n + 1 >= cap) return at;
    memcpy(buf + at, line, (size_t)n);
    return at + n;
}

static void clip_set_now(const char *text) {
    if (!text) text = "";
    if (strcmp(clip_now, text) == 0) return;
    snprintf(clip_now, sizeof clip_now, "%s", text);
    clip_seq++;
}

static void clip_read_selection(void) {
    Display *dpy = bb_x_display();
    Window win = bb_x_window();
    if (!dpy || !win) return;
    XConvertSelection(dpy, bb_x_atom("CLIPBOARD"), bb_x_atom("UTF8_STRING"),
                      bb_x_atom("BLOODBAR_CLIP"), win, CurrentTime);
    XFlush(dpy);
}

static void clip_take_property(void) {
    Display *dpy = bb_x_display();
    Window win = bb_x_window();
    if (!dpy || !win) return;
    Atom actual; int fmt; unsigned long n = 0, after; unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, win, bb_x_atom("BLOODBAR_CLIP"), 0, 2048, True, AnyPropertyType,
                           &actual, &fmt, &n, &after, &data) == Success && data) {
        clip_set_now((char *)data);
        XFree(data);
    }
}

static void clip_answer_request(XEvent *e) {
    Display *dpy = bb_x_display();
    if (!dpy || e->type != SelectionRequest) return;
    XSelectionRequestEvent *req = &e->xselectionrequest;
    XEvent reply;
    memset(&reply, 0, sizeof reply);
    reply.xselection.type = SelectionNotify;
    reply.xselection.requestor = req->requestor;
    reply.xselection.selection = req->selection;
    reply.xselection.target = req->target;
    reply.xselection.property = None;
    reply.xselection.time = req->time;
    Atom utf8 = bb_x_atom("UTF8_STRING");
    Atom targets = bb_x_atom("TARGETS");
    if (req->target == targets) {
        Atom list[3] = { targets, utf8, XA_STRING };
        XChangeProperty(dpy, req->requestor, req->property, XA_ATOM, 32, PropModeReplace, (unsigned char *)list, 3);
        reply.xselection.property = req->property;
    } else if (clip_offer[0] && (req->target == utf8 || req->target == XA_STRING)) {
        XChangeProperty(dpy, req->requestor, req->property, req->target, 8, PropModeReplace,
                        (unsigned char *)clip_offer, (int)strlen(clip_offer));
        reply.xselection.property = req->property;
    }
    XSendEvent(dpy, req->requestor, False, 0, &reply);
    XFlush(dpy);
}

int bb_linux_clip_seq(void) { return clip_seq; }

int bb_linux_clip_get(uint8_t *buf, uint64_t cap) {
    Display *dpy = bb_x_display();
    Window win = bb_x_window();
    if (dpy && win) {
        clip_read_selection();
        for (int i = 0; i < 20; i++) {
            if (XPending(dpy)) {
                XEvent e;
                XNextEvent(dpy, &e);
                if (e.type == SelectionNotify) { clip_take_property(); break; }
                bb_linux_features_poll(&e);
            } else {
                usleep(5000);
            }
        }
    }
    return copy_out(buf, cap, clip_now);
}

int bb_linux_clip_set(const uint8_t *s, uint64_t n) {
    Display *dpy = bb_x_display();
    Window win = bb_x_window();
    if (!s) return -1;
    if (n >= sizeof clip_offer) n = sizeof clip_offer - 1;
    memcpy(clip_offer, s, n);
    clip_offer[n] = 0;
    clip_set_now(clip_offer);
    if (dpy && win) {
        XSetSelectionOwner(dpy, bb_x_atom("CLIPBOARD"), win, CurrentTime);
        XFlush(dpy);
    }
    return 0;
}

static int vol_percent(void) {
    char line[256] = {0};
    if (run_cmd("pactl get-sink-volume @DEFAULT_SINK@ 2>/dev/null", line, sizeof line) == 0) {
        char *p = strchr(line, '%');
        if (p) {
            while (p > line && p[-1] >= '0' && p[-1] <= '9') p--;
            return atoi(p);
        }
    }
    if (run_cmd("wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null", line, sizeof line) == 0) {
        float v = 0;
        if (sscanf(line, "Volume: %f", &v) == 1) return (int)(v * 100.f + 0.5f);
    }
    return -1;
}

static int vol_muted(void) {
    char line[128] = {0};
    if (run_cmd("pactl get-sink-mute @DEFAULT_SINK@ 2>/dev/null", line, sizeof line) == 0)
        return strstr(line, "yes") != NULL;
    return 0;
}

int bb_linux_volume_get(void) {
    time_t now = time(NULL);
    if (!cached_quick_at || now - cached_quick_at >= 2) {
        cached_vol = vol_percent();
        cached_mute = vol_muted();
        cached_bri = bb_linux_bright_get();
        cached_quick_at = now;
    }
    if (cached_mute) return 0;
    return cached_vol < 0 ? 0 : cached_vol;
}

int bb_linux_volume_set(int32_t v) {
    char cmd[192];
    if (v < 0) {
        snprintf(cmd, sizeof cmd, "timeout 0.6 pactl set-sink-mute @DEFAULT_SINK@ toggle >/dev/null 2>&1");
        if (system(cmd) != 0) system("timeout 0.6 wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle >/dev/null 2>&1");
    } else {
        if (v > 100) v = 100;
        snprintf(cmd, sizeof cmd, "timeout 0.6 pactl set-sink-mute @DEFAULT_SINK@ 0 >/dev/null 2>&1; timeout 0.6 pactl set-sink-volume @DEFAULT_SINK@ %d%% >/dev/null 2>&1", v);
        if (system(cmd) != 0) {
            snprintf(cmd, sizeof cmd, "timeout 0.6 wpctl set-volume @DEFAULT_AUDIO_SINK@ %.2f >/dev/null 2>&1", v / 100.0);
            system(cmd);
        }
    }
    cached_quick_at = 0;
    return 0;
}

static int sysfs_brightness(int *pct) {
    DIR *d = opendir("/sys/class/backlight");
    if (!d) return 0;
    struct dirent *de;
    char name[64] = {0};
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.') continue;
        snprintf(name, sizeof name, "%s", de->d_name);
        break;
    }
    closedir(d);
    if (!name[0]) return 0;
    char path[192], buf[32];
    snprintf(path, sizeof path, "/sys/class/backlight/%s/brightness", name);
    FILE *b = fopen(path, "r");
    if (!b || !fgets(buf, sizeof buf, b)) { if (b) fclose(b); return 0; }
    fclose(b);
    int cur = atoi(buf);
    snprintf(path, sizeof path, "/sys/class/backlight/%s/max_brightness", name);
    b = fopen(path, "r");
    if (!b || !fgets(buf, sizeof buf, b)) { if (b) fclose(b); return 0; }
    fclose(b);
    int max = atoi(buf);
    if (max <= 0) return 0;
    *pct = (cur * 100) / max;
    return 1;
}

int bb_linux_bright_get(void) {
    char line[128] = {0};
    if (run_cmd("brightnessctl -m 2>/dev/null", line, sizeof line) == 0) {
        int pct = -1;
        sscanf(line, "%*[^,],%*[^,],%*[^,],%d%%", &pct);
        if (pct >= 0) return pct;
    }
    int pct = -1;
    if (sysfs_brightness(&pct)) return pct;
    return -1;
}

int bb_linux_bright_set(int32_t v) {
    if (v < 1) v = 1;
    if (v > 100) v = 100;
    char cmd[256];
    snprintf(cmd, sizeof cmd, "timeout 0.6 brightnessctl set %d%% >/dev/null 2>&1", v);
    if (system(cmd) != 0) {
        DIR *d = opendir("/sys/class/backlight");
        char name[64] = {0};
        if (d) {
            struct dirent *de;
            while ((de = readdir(d))) {
                if (de->d_name[0] == '.') continue;
                snprintf(name, sizeof name, "%s", de->d_name);
                break;
            }
            closedir(d);
        }
        if (name[0]) {
            snprintf(cmd, sizeof cmd,
                     "timeout 0.6 busctl call org.freedesktop.login1 /org/freedesktop/login1/session/auto "
                     "org.freedesktop.login1.Session SetBrightness ssu backlight %s %u >/dev/null 2>&1",
                     name, (unsigned)v);
            system(cmd);
        }
    }
    cached_quick_at = 0;
    return 0;
}

int bb_linux_wifi(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    char power[32] = {0};
    if (run_cmd("nmcli -t -f WIFI g 2>/dev/null", power, sizeof power) != 0)
        snprintf(power, sizeof power, "unknown");
    int on = strcasecmp(power, "enabled") == 0 ? 1 : 0;
    char scan[4096] = {0};
    run_cmd("nmcli -t -f ACTIVE,SSID,SIGNAL dev wifi list 2>/dev/null", scan, sizeof scan);
    char ssid[128] = "";
    int rssi = 0;
    char nearby[3072] = {0};
    int nat = 0;
    char *save = NULL;
    for (char *line = strtok_r(scan, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        char *a = line;
        char *b = strchr(a, ':');
        if (!b) continue;
        *b++ = 0;
        char *c = strrchr(b, ':');
        int sig = 0;
        if (c) { *c++ = 0; sig = atoi(c); }
        if (!b[0]) continue;
        if (strcmp(a, "yes") == 0) {
            snprintf(ssid, sizeof ssid, "%s", b);
            rssi = sig;
        }
        char row[192];
        int n = snprintf(row, sizeof row, "%s\t%d\n", b, sig);
        if (n > 0 && nat + n < (int)sizeof nearby) {
            memcpy(nearby + nat, row, (size_t)n);
            nat += n;
        }
    }
    nearby[nat] = 0;
    char out[4096];
    snprintf(out, sizeof out, "%d\t%s\t%d\n%s", on, ssid, rssi, nearby);
    return copy_out(buf, cap, out);
}

int bb_linux_wifi_power(int32_t on) {
    char cmd[96];
    snprintf(cmd, sizeof cmd, "timeout 1.5 nmcli radio wifi %s >/dev/null 2>&1", on ? "on" : "off");
    return system(cmd) == 0 ? 0 : -1;
}

int bb_linux_bt(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    char show[1024] = {0};
    run_cmd("bluetoothctl show 2>/dev/null", show, sizeof show);
    int on = strstr(show, "Powered: yes") ? 1 : 0;
    char devices[2048] = {0};
    run_cmd("bluetoothctl devices 2>/dev/null", devices, sizeof devices);
    char out[4096];
    int at = snprintf(out, sizeof out, "%d\n", on);
    char *save = NULL;
    for (char *line = strtok_r(devices, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        if (strncmp(line, "Device ", 7) != 0) continue;
        char *mac = line + 7;
        char *name = strchr(mac, ' ');
        if (!name) continue;
        *name++ = 0;
        char info[512] = {0};
        char cmd[96];
        snprintf(cmd, sizeof cmd, "bluetoothctl info %s 2>/dev/null", mac);
        run_cmd(cmd, info, sizeof info);
        int connected = strstr(info, "Connected: yes") ? 1 : 0;
        char row[192];
        int n = snprintf(row, sizeof row, "%s\t%d\n", name, connected);
        if (n > 0 && at + n < (int)sizeof out) {
            memcpy(out + at, row, (size_t)n);
            at += n;
        }
    }
    out[at] = 0;
    return copy_out(buf, cap, out);
}

int bb_linux_bt_power(int32_t on) {
    char cmd[96];
    snprintf(cmd, sizeof cmd, "timeout 1.5 bluetoothctl power %s >/dev/null 2>&1", on ? "on" : "off");
    return system(cmd) == 0 ? 0 : -1;
}

int bb_linux_dark_get(void) {
    char line[128] = {0};
    if (run_cmd("gsettings get org.gnome.desktop.interface color-scheme 2>/dev/null", line, sizeof line) == 0) {
        if (strstr(line, "prefer-dark")) return 1;
        if (strstr(line, "prefer-light") || strstr(line, "default")) return 0;
    }
    if (run_cmd("gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null", line, sizeof line) == 0) {
        if (strcasestr(line, "dark")) return 1;
    }
    return 1;
}

int bb_linux_dark_set(int32_t on) {
    char cmd[192];
    snprintf(cmd, sizeof cmd,
             "timeout 0.8 gsettings set org.gnome.desktop.interface color-scheme '%s' >/dev/null 2>&1",
             on ? "prefer-dark" : "prefer-light");
    return system(cmd) == 0 ? 0 : -1;
}

int bb_linux_stats(uint8_t *buf, uint64_t cap) {
    static unsigned long long prev_idle, prev_total;
    unsigned long long idle = 0, total = 0;
    FILE *f = fopen("/proc/stat", "r");
    if (f) {
        unsigned long long u = 0, n = 0, s = 0, i = 0, io = 0, irq = 0, sirq = 0;
        if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu", &u, &n, &s, &i, &io, &irq, &sirq) >= 4) {
            idle = i + io;
            total = u + n + s + i + io + irq + sirq;
        }
        fclose(f);
    }
    int cpu = 0;
    if (prev_total && total > prev_total) {
        unsigned long long dt = total - prev_total;
        unsigned long long di = idle - prev_idle;
        cpu = (int)(100 - (di * 100) / dt);
    }
    prev_idle = idle;
    prev_total = total;
    int mem = 0;
    f = fopen("/proc/meminfo", "r");
    if (f) {
        unsigned long mt = 0, ma = 0;
        char key[64];
        unsigned long val;
        while (fscanf(f, "%63s %lu %*s", key, &val) == 2) {
            if (strcmp(key, "MemTotal:") == 0) mt = val;
            if (strcmp(key, "MemAvailable:") == 0) ma = val;
        }
        fclose(f);
        if (mt) mem = (int)(((mt - ma) * 100) / mt);
    }
    int disk = 0;
    struct statvfs st;
    if (statvfs("/", &st) == 0 && st.f_blocks) {
        disk = (int)(((st.f_blocks - st.f_bfree) * 100) / st.f_blocks);
    }
    int battery = -1, charging = 0;
    DIR *d = opendir("/sys/class/power_supply");
    if (d) {
        struct dirent *de;
        while ((de = readdir(d))) {
            if (de->d_name[0] == '.') continue;
            char path[192], buf2[32];
            snprintf(path, sizeof path, "/sys/class/power_supply/%s/capacity", de->d_name);
            FILE *b = fopen(path, "r");
            if (b && fgets(buf2, sizeof buf2, b)) battery = atoi(buf2);
            if (b) fclose(b);
            snprintf(path, sizeof path, "/sys/class/power_supply/%s/status", de->d_name);
            b = fopen(path, "r");
            if (b && fgets(buf2, sizeof buf2, b) && strncmp(buf2, "Charging", 8) == 0) charging = 1;
            if (b) fclose(b);
            if (battery >= 0) break;
        }
        closedir(d);
    }
    static unsigned long long prev_net;
    unsigned long long netb = 0;
    f = fopen("/proc/net/dev", "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof line, f)) {
            char *p = strchr(line, ':');
            if (!p) continue;
            unsigned long long rx = 0, tx = 0;
            if (sscanf(p + 1, "%llu %*u %*u %*u %*u %*u %*u %*u %llu", &rx, &tx) == 2) netb += rx + tx;
        }
        fclose(f);
    }
    int net = 0;
    if (prev_net && netb > prev_net) net = (int)((netb - prev_net) / 1024);
    prev_net = netb;
    char out[128];
    int free_gb = 0;
    if (statvfs("/", &st) == 0) free_gb = (int)((unsigned long long)st.f_bavail * st.f_frsize / 1000000000ull);
    snprintf(out, sizeof out, "%d\t%d\t%d\t%d\t%d\t%d\t%d\n", cpu, mem, disk, battery, charging, net, free_gb);
    return copy_out(buf, cap, out);
}

int bb_linux_power(int32_t op) {
    if (op == 1) return system("timeout 1 loginctl lock-session >/dev/null 2>&1") == 0 ? 0 : -1;
    if (op == 2) return system("timeout 1 systemctl suspend >/dev/null 2>&1") == 0 ? 0 : -1;
    if (op == 3) return system("timeout 1 loginctl terminate-session self >/dev/null 2>&1") == 0 ? 0 : -1;
    return -1;
}

static char media_player[128];

static int find_mpris(char *dest, size_t cap) {
    if (!dbus) return 0;
    DBusError err;
    dbus_error_init(&err);
    DBusMessage *msg = dbus_message_new_method_call("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                                    "org.freedesktop.DBus", "ListNames");
    if (!msg) return 0;
    DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, msg, 200, &err);
    dbus_message_unref(msg);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return 0;
    }
    DBusMessageIter it, arr;
    int found = 0;
    if (dbus_message_iter_init(rep, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_ARRAY) {
        dbus_message_iter_recurse(&it, &arr);
        while (dbus_message_iter_get_arg_type(&arr) == DBUS_TYPE_STRING) {
            const char *name = NULL;
            dbus_message_iter_get_basic(&arr, &name);
            if (name && strncmp(name, "org.mpris.MediaPlayer2.", 23) == 0) {
                snprintf(dest, cap, "%s", name);
                found = 1;
                break;
            }
            dbus_message_iter_next(&arr);
        }
    }
    dbus_message_unref(rep);
    return found;
}

static int mpris_prop_string(const char *dest, const char *prop, char *out, size_t cap) {
    out[0] = 0;
    if (!dbus) return 0;
    DBusError err;
    dbus_error_init(&err);
    DBusMessage *msg = dbus_message_new_method_call(dest, "/org/mpris/MediaPlayer2",
                                                    "org.freedesktop.DBus.Properties", "Get");
    if (!msg) return 0;
    const char *iface = "org.mpris.MediaPlayer2.Player";
    dbus_message_append_args(msg, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID);
    DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, msg, 200, &err);
    dbus_message_unref(msg);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return 0;
    }
    DBusMessageIter it, var;
    if (dbus_message_iter_init(rep, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
        dbus_message_iter_recurse(&it, &var);
        if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_STRING) {
            const char *s = NULL;
            dbus_message_iter_get_basic(&var, &s);
            snprintf(out, cap, "%s", s ? s : "");
        }
    }
    dbus_message_unref(rep);
    return out[0] != 0;
}

int bb_linux_media(uint8_t *buf, uint64_t cap) {
    char title[256] = "", artist[256] = "", status[64] = "", app[128] = "";
    media_player[0] = 0;
    if (find_mpris(media_player, sizeof media_player)) {
        mpris_prop_string(media_player, "PlaybackStatus", status, sizeof status);
        /* Metadata is a dict; fall back to playerctl when the variant walk is more than this host needs. */
        char line[512] = {0};
        run_cmd("playerctl metadata --format '{{title}}\t{{artist}}\t{{status}}\t{{playerName}}' 2>/dev/null", line, sizeof line);
        if (line[0]) return copy_out(buf, cap, line);
        snprintf(app, sizeof app, "%s", media_player + 23);
        char out[512];
        snprintf(out, sizeof out, "%s\t%s\t%d\t%s\n", title, artist, strcmp(status, "Playing") == 0, app);
        return copy_out(buf, cap, out);
    }
    return copy_out(buf, cap, "\t\t0\t\n");
}

int bb_linux_media_cmd(int32_t op) {
    const char *cmd = op == 2 ? "next" : op == 3 ? "previous" : "play-pause";
    char line[160];
    snprintf(line, sizeof line, "timeout 0.8 playerctl %s >/dev/null 2>&1", cmd);
    if (system(line) == 0) return 0;
    if (!media_player[0] && !find_mpris(media_player, sizeof media_player)) return -1;
    const char *method = op == 2 ? "Next" : op == 3 ? "Previous" : "PlayPause";
    DBusMessage *msg = dbus_message_new_method_call(media_player, "/org/mpris/MediaPlayer2",
                                                    "org.mpris.MediaPlayer2.Player", method);
    if (!msg) return -1;
    dbus_connection_send(dbus, msg, NULL);
    dbus_connection_flush(dbus);
    dbus_message_unref(msg);
    return 0;
}

int bb_linux_fetch(const uint8_t *url, uint64_t n, const uint8_t *path, uint64_t pn) {
    if (!url || !path || n >= 1024 || pn >= 1024) return -1;
    char u[1024], p[1024], cmd[2200];
    memcpy(u, url, n); u[n] = 0;
    memcpy(p, path, pn); p[pn] = 0;
    if (strncmp(u, "https://api.open-meteo.com/", 27) != 0 &&
        strncmp(u, "https://geocoding-api.open-meteo.com/", 36) != 0) return -1;
    snprintf(cmd, sizeof cmd, "timeout 8 curl -fsSL --max-time 8 -o '%s' '%s'", p, u);
    return system(cmd) == 0 ? 0 : -1;
}

int bb_linux_search(const uint8_t *q, uint64_t n, uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    buf[0] = 0;
    if (!q || n == 0 || n >= 120) return 0;
    char query[128];
    memcpy(query, q, n); query[n] = 0;
    for (char *p = query; *p; p++) {
        if (*p == '\'' || *p == '"' || *p == ';' || *p == '|' || *p == '&' || *p == '$' || *p == '`') *p = ' ';
    }
    const char *home = getenv("HOME");
    char cmd[512];
    snprintf(cmd, sizeof cmd, "timeout 0.8 find '%s' -maxdepth 3 -iname '*%s*' 2>/dev/null | head -8",
             home ? home : "/tmp", query);
    FILE *f = popen(cmd, "r");
    if (!f) return 0;
    char out[4096];
    int at = 0, shown = 0;
    char line[512];
    while (shown < 8 && fgets(line, sizeof line, f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
        const char *base = strrchr(line, '/');
        char row[640];
        int w = snprintf(row, sizeof row, "%s\t%s\n", base ? base + 1 : line, line);
        if (w > 0 && at + w < (int)sizeof out) {
            memcpy(out + at, row, (size_t)w);
            at += w;
            shown++;
        }
    }
    pclose(f);
    out[at] = 0;
    return copy_out(buf, cap, out);
}

int bb_linux_notes(uint8_t *buf, uint64_t cap) {
    /* No public desktop-wide notification history on Linux. */
    return copy_out(buf, cap, "No notification store on this Linux session\n");
}

int bb_linux_mail(uint8_t *buf, uint64_t cap) {
    const char *home = getenv("HOME");
    char path[512];
    snprintf(path, sizeof path, "%s/.local/share/evolution/mail/local", home ? home : "/tmp");
    if (access(path, R_OK) == 0) return copy_out(buf, cap, "Mail\tlocal store present\n");
    return copy_out(buf, cap, "Mail\t0\n");
}

int bb_linux_limits(uint8_t *buf, uint64_t cap) {
    const char *home = getenv("HOME");
    char path[512];
    snprintf(path, sizeof path, "%s/.claude.json", home ? home : "/tmp");
    FILE *f = fopen(path, "r");
    if (!f) return copy_out(buf, cap, "none\n");
    char text[8192];
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = 0;
    char out[512];
    int at = 0;
    char *a = strstr(text, "five_hour");
    char *b = strstr(text, "seven_day");
    if (a) at += snprintf(out + at, sizeof out - (size_t)at, "five\t%.180s\n", a);
    if (b && at < (int)sizeof out) at += snprintf(out + at, sizeof out - (size_t)at, "week\t%.180s\n", b);
    if (at == 0) return copy_out(buf, cap, "none\n");
    return copy_out(buf, cap, out);
}

static void tray_scan_xembed(void) {
    Display *dpy = bb_x_display();
    if (!dpy) return;
    ntray = 0;
    Window root = DefaultRootWindow(dpy);
    Window rr, parent, *kids = NULL;
    unsigned n = 0;
    if (!XQueryTree(dpy, root, &rr, &parent, &kids, &n) || !kids) return;
    Atom xembed = bb_x_atom("_XEMBED_INFO");
    Window scan[64];
    unsigned ns = 0;
    for (unsigned i = 0; i < n && ns < 64; i++) scan[ns++] = kids[i];
    XFree(kids);
    if (tray_win) {
        Window r2, p2, *tk = NULL;
        unsigned tn = 0;
        if (XQueryTree(dpy, tray_win, &r2, &p2, &tk, &tn) && tk) {
            for (unsigned i = 0; i < tn && ns < 64; i++) scan[ns++] = tk[i];
            XFree(tk);
        }
    }
    for (unsigned i = 0; i < ns && ntray < 32; i++) {
        Atom actual; int fmt; unsigned long nn = 0, after; unsigned char *data = NULL;
        if (XGetWindowProperty(dpy, scan[i], xembed, 0, 2, False, AnyPropertyType, &actual, &fmt, &nn, &after, &data) == Success && data) {
            tray_icons[ntray] = scan[i];
            snprintf(tray_names[ntray], sizeof tray_names[0], "tray");
            XClassHint hint = {0};
            if (XGetClassHint(dpy, scan[i], &hint)) {
                if (hint.res_name) snprintf(tray_names[ntray], sizeof tray_names[0], "%s", hint.res_name);
                if (hint.res_name) XFree(hint.res_name);
                if (hint.res_class) XFree(hint.res_class);
            }
            ntray++;
            XFree(data);
        } else if (data) XFree(data);
    }
}

static void sni_add(const char *id) {
    if (!id || !id[0] || nsni >= 32) return;
    for (int i = 0; i < nsni; i++) if (strcmp(sni_items[i], id) == 0) return;
    snprintf(sni_items[nsni++], sizeof sni_items[0], "%s", id);
}

static void tray_scan_sni(void) {
    if (!dbus) return;
    DBusError err;
    dbus_error_init(&err);
    if (!dbus_bus_name_has_owner(dbus, "org.kde.StatusNotifierWatcher", &err)) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return;
    }
    if (dbus_bus_name_has_owner(dbus, "org.kde.StatusNotifierWatcher", NULL) &&
        dbus_bus_get_unique_name(dbus) &&
        strcmp(dbus_bus_get_unique_name(dbus), "") != 0) {
        /* If we own the watcher, items are already in sni_items. */
        char *owner = NULL;
        DBusMessage *msg = dbus_message_new_method_call("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                                        "org.freedesktop.DBus", "GetNameOwner");
        const char *name = "org.kde.StatusNotifierWatcher";
        if (msg) {
            dbus_message_append_args(msg, DBUS_TYPE_STRING, &name, DBUS_TYPE_INVALID);
            DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, msg, 150, &err);
            dbus_message_unref(msg);
            if (rep) {
                dbus_message_get_args(rep, NULL, DBUS_TYPE_STRING, &owner, DBUS_TYPE_INVALID);
                int mine = owner && dbus_bus_get_unique_name(dbus) && strcmp(owner, dbus_bus_get_unique_name(dbus)) == 0;
                dbus_message_unref(rep);
                if (mine) return;
            } else if (dbus_error_is_set(&err)) dbus_error_free(&err);
        }
    }
    DBusMessage *msg = dbus_message_new_method_call("org.kde.StatusNotifierWatcher",
                                                    "/StatusNotifierWatcher",
                                                    "org.freedesktop.DBus.Properties",
                                                    "Get");
    if (!msg) return;
    const char *iface = "org.kde.StatusNotifierWatcher";
    const char *prop = "RegisteredStatusNotifierItems";
    dbus_message_append_args(msg, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID);
    DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, msg, 200, &err);
    dbus_message_unref(msg);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return;
    }
    DBusMessageIter it, var, arr;
    if (dbus_message_iter_init(rep, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
        dbus_message_iter_recurse(&it, &var);
        if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_ARRAY) {
            dbus_message_iter_recurse(&var, &arr);
            while (dbus_message_iter_get_arg_type(&arr) == DBUS_TYPE_STRING) {
                const char *id = NULL;
                dbus_message_iter_get_basic(&arr, &id);
                sni_add(id);
                dbus_message_iter_next(&arr);
            }
        }
    }
    dbus_message_unref(rep);
}

static DBusHandlerResult watcher_msg(DBusConnection *c, DBusMessage *m, void *u) {
    (void)u;
    if (dbus_message_is_method_call(m, "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem") ||
        dbus_message_is_method_call(m, "org.freedesktop.StatusNotifierWatcher", "RegisterStatusNotifierItem")) {
        const char *svc = NULL;
        dbus_message_get_args(m, NULL, DBUS_TYPE_STRING, &svc, DBUS_TYPE_INVALID);
        char id[160];
        if (svc && svc[0] == '/') snprintf(id, sizeof id, "%s%s", dbus_message_get_sender(m), svc);
        else snprintf(id, sizeof id, "%s", svc ? svc : dbus_message_get_sender(m));
        sni_add(id);
        DBusMessage *rep = dbus_message_new_method_return(m);
        if (rep) { dbus_connection_send(c, rep, NULL); dbus_message_unref(rep); }
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(m, "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierHost")) {
        DBusMessage *rep = dbus_message_new_method_return(m);
        if (rep) { dbus_connection_send(c, rep, NULL); dbus_message_unref(rep); }
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(m, "org.freedesktop.DBus.Properties", "Get") &&
        dbus_message_has_path(m, "/StatusNotifierWatcher")) {
        const char *iface = NULL, *prop = NULL;
        dbus_message_get_args(m, NULL, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID);
        DBusMessage *rep = dbus_message_new_method_return(m);
        if (!rep) return DBUS_HANDLER_RESULT_HANDLED;
        DBusMessageIter it, var;
        dbus_message_iter_init_append(rep, &it);
        if (prop && strcmp(prop, "RegisteredStatusNotifierItems") == 0) {
            dbus_message_iter_open_container(&it, DBUS_TYPE_VARIANT, "as", &var);
            DBusMessageIter arr;
            dbus_message_iter_open_container(&var, DBUS_TYPE_ARRAY, "s", &arr);
            for (int i = 0; i < nsni; i++) {
                const char *id = sni_items[i];
                dbus_message_iter_append_basic(&arr, DBUS_TYPE_STRING, &id);
            }
            dbus_message_iter_close_container(&var, &arr);
            dbus_message_iter_close_container(&it, &var);
        } else if (prop && strcmp(prop, "IsStatusNotifierHostRegistered") == 0) {
            dbus_bool_t yes = 1;
            dbus_message_iter_open_container(&it, DBUS_TYPE_VARIANT, "b", &var);
            dbus_message_iter_append_basic(&var, DBUS_TYPE_BOOLEAN, &yes);
            dbus_message_iter_close_container(&it, &var);
        } else {
            dbus_int32_t ver = 0;
            dbus_message_iter_open_container(&it, DBUS_TYPE_VARIANT, "i", &var);
            dbus_message_iter_append_basic(&var, DBUS_TYPE_INT32, &ver);
            dbus_message_iter_close_container(&it, &var);
        }
        dbus_connection_send(c, rep, NULL);
        dbus_message_unref(rep);
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    if (dbus_message_is_method_call(m, "org.freedesktop.DBus.Introspectable", "Introspect")) {
        static const char *xml =
            "<node><interface name='org.kde.StatusNotifierWatcher'>"
            "<method name='RegisterStatusNotifierItem'><arg type='s' direction='in'/></method>"
            "<method name='RegisterStatusNotifierHost'><arg type='s' direction='in'/></method>"
            "<property name='RegisteredStatusNotifierItems' type='as' access='read'/>"
            "<property name='IsStatusNotifierHostRegistered' type='b' access='read'/>"
            "<property name='ProtocolVersion' type='i' access='read'/>"
            "</interface></node>";
        DBusMessage *rep = dbus_message_new_method_return(m);
        if (rep) {
            dbus_message_append_args(rep, DBUS_TYPE_STRING, &xml, DBUS_TYPE_INVALID);
            dbus_connection_send(c, rep, NULL);
            dbus_message_unref(rep);
        }
        return DBUS_HANDLER_RESULT_HANDLED;
    }
    return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

static void plain_label(char *dst, size_t cap, const char *src) {
    size_t n = 0;
    if (!src) src = "";
    for (; *src && n + 1 < cap; src++) {
        if (*src == '_') continue;
        dst[n++] = *src;
    }
    dst[n] = 0;
}

static int menu_prop_text(DBusMessageIter *props, const char *key, char *out, size_t cap) {
    DBusMessageIter dict;
    if (dbus_message_iter_get_arg_type(props) != DBUS_TYPE_ARRAY) return 0;
    dbus_message_iter_recurse(props, &dict);
    while (dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY) {
        DBusMessageIter entry, var;
        const char *name = NULL;
        dbus_message_iter_recurse(&dict, &entry);
        if (dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_STRING) dbus_message_iter_get_basic(&entry, &name);
        dbus_message_iter_next(&entry);
        if (name && strcmp(name, key) == 0 && dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_VARIANT) {
            dbus_message_iter_recurse(&entry, &var);
            if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_STRING) {
                const char *text = NULL;
                dbus_message_iter_get_basic(&var, &text);
                plain_label(out, cap, text);
                return out[0] != 0;
            }
            if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_BOOLEAN) {
                dbus_bool_t flag = 0;
                dbus_message_iter_get_basic(&var, &flag);
                return flag ? 1 : 0;
            }
        }
        dbus_message_iter_next(&dict);
    }
    (void)cap;
    return 0;
}

static int open_sni_menu(const char *dest, const char *item_path) {
    DBusError err;
    dbus_error_init(&err);
    DBusMessage *get = dbus_message_new_method_call(dest, item_path, "org.freedesktop.DBus.Properties", "Get");
    if (!get) return -1;
    const char *iface = "org.kde.StatusNotifierItem";
    const char *prop = "Menu";
    dbus_message_append_args(get, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID);
    DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, get, 400, &err);
    dbus_message_unref(get);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return -1;
    }
    const char *path = NULL;
    DBusMessageIter it, var;
    if (dbus_message_iter_init(rep, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
        dbus_message_iter_recurse(&it, &var);
        if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_OBJECT_PATH) dbus_message_iter_get_basic(&var, &path);
    }
    if (!path || !path[0] || strcmp(path, "/") == 0) {
        dbus_message_unref(rep);
        return -1;
    }
    snprintf(menu_dest, sizeof menu_dest, "%s", dest);
    snprintf(menu_path, sizeof menu_path, "%s", path);
    dbus_message_unref(rep);

    DBusMessage *about = dbus_message_new_method_call(menu_dest, menu_path, "com.canonical.dbusmenu", "AboutToShow");
    if (about) {
        dbus_int32_t root = 0;
        dbus_message_append_args(about, DBUS_TYPE_INT32, &root, DBUS_TYPE_INVALID);
        DBusMessage *shown = dbus_connection_send_with_reply_and_block(dbus, about, 400, &err);
        dbus_message_unref(about);
        if (shown) dbus_message_unref(shown);
        else if (dbus_error_is_set(&err)) dbus_error_free(&err);
    }

    DBusMessage *layout = dbus_message_new_method_call(menu_dest, menu_path, "com.canonical.dbusmenu", "GetLayout");
    if (!layout) return -1;
    dbus_int32_t parent = 0, depth = 1;
    dbus_message_iter_init_append(layout, &it);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &parent);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &depth);
    DBusMessageIter names;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "s", &names);
    const char *want[] = { "label", "visible", "enabled", "type" };
    for (int i = 0; i < 4; i++) dbus_message_iter_append_basic(&names, DBUS_TYPE_STRING, &want[i]);
    dbus_message_iter_close_container(&it, &names);
    rep = dbus_connection_send_with_reply_and_block(dbus, layout, 600, &err);
    dbus_message_unref(layout);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return -1;
    }
    nmenu = 0;
    DBusMessageIter rev, node, props, kids;
    if (dbus_message_iter_init(rep, &rev) && dbus_message_iter_next(&rev) &&
        dbus_message_iter_get_arg_type(&rev) == DBUS_TYPE_STRUCT) {
        dbus_message_iter_recurse(&rev, &node);
        dbus_message_iter_next(&node); /* id */
        if (dbus_message_iter_get_arg_type(&node) == DBUS_TYPE_ARRAY) {
            dbus_message_iter_next(&node);
        }
        if (dbus_message_iter_get_arg_type(&node) == DBUS_TYPE_ARRAY) {
            dbus_message_iter_recurse(&node, &kids);
            while (dbus_message_iter_get_arg_type(&kids) == DBUS_TYPE_VARIANT && nmenu < 16) {
                DBusMessageIter child, body, child_props;
                dbus_message_iter_recurse(&kids, &child);
                body = child;
                if (dbus_message_iter_get_arg_type(&child) == DBUS_TYPE_STRUCT) dbus_message_iter_recurse(&child, &body);
                dbus_int32_t id = 0;
                if (dbus_message_iter_get_arg_type(&body) == DBUS_TYPE_INT32) dbus_message_iter_get_basic(&body, &id);
                dbus_message_iter_next(&body);
                child = body;
                char label[80] = {0};
                char type[32] = {0};
                int visible = 1;
                if (dbus_message_iter_get_arg_type(&child) == DBUS_TYPE_ARRAY) {
                    child_props = child;
                    menu_prop_text(&child_props, "label", label, sizeof label);
                    if (menu_prop_text(&child_props, "type", type, sizeof type) && strcmp(type, "separator") == 0) label[0] = 0;
                    /* visible defaults true when the property is absent */
                    DBusMessageIter scan = child;
                    int saw_visible = 0;
                    DBusMessageIter dict;
                    dbus_message_iter_recurse(&scan, &dict);
                    while (dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY) {
                        DBusMessageIter entry;
                        const char *name = NULL;
                        dbus_message_iter_recurse(&dict, &entry);
                        if (dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_STRING) dbus_message_iter_get_basic(&entry, &name);
                        if (name && strcmp(name, "visible") == 0) { saw_visible = 1; visible = menu_prop_text(&child, "visible", type, sizeof type); }
                        dbus_message_iter_next(&dict);
                    }
                    if (!saw_visible) visible = 1;
                }
                if (visible && label[0]) {
                    menu_ids[nmenu] = id;
                    snprintf(menu_labels[nmenu], sizeof menu_labels[0], "%s", label);
                    nmenu++;
                }
                dbus_message_iter_next(&kids);
            }
        }
    }
    dbus_message_unref(rep);
    menu_open = nmenu > 0;
    return menu_open ? 0 : -1;
}

static int sni_split(const char *item, char *dest, size_t dcap, char *path, size_t pcap) {
    if (!item || !item[0]) return 0;
    const char *slash = strchr(item, '/');
    if (slash) {
        snprintf(dest, dcap, "%.*s", (int)(slash - item), item);
        snprintf(path, pcap, "%s", slash);
    } else {
        snprintf(dest, dcap, "%s", item);
        snprintf(path, pcap, "/StatusNotifierItem");
    }
    return dest[0] != 0;
}

static int sni_prop_string(const char *dest, const char *path, const char *prop, char *out, size_t cap) {
    if (!dbus || !out || cap < 2) return 0;
    out[0] = 0;
    DBusError err;
    dbus_error_init(&err);
    DBusMessage *get = dbus_message_new_method_call(dest, path, "org.freedesktop.DBus.Properties", "Get");
    if (!get) return 0;
    const char *iface = "org.kde.StatusNotifierItem";
    dbus_message_append_args(get, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID);
    DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, get, 250, &err);
    dbus_message_unref(get);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return 0;
    }
    DBusMessageIter it, var;
    int ok = 0;
    if (dbus_message_iter_init(rep, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
        dbus_message_iter_recurse(&it, &var);
        int type = dbus_message_iter_get_arg_type(&var);
        if (type == DBUS_TYPE_STRING || type == DBUS_TYPE_OBJECT_PATH) {
            const char *text = NULL;
            dbus_message_iter_get_basic(&var, &text);
            if (text && text[0]) { snprintf(out, cap, "%s", text); ok = 1; }
        } else if (type == DBUS_TYPE_BOOLEAN) {
            dbus_bool_t flag = 0;
            dbus_message_iter_get_basic(&var, &flag);
            ok = flag ? 1 : 0;
        }
    }
    dbus_message_unref(rep);
    return ok;
}

static int scale_rgba_cover(const uint8_t *src, int sw, int sh, uint8_t *out, int size) {
    if (!src || sw <= 0 || sh <= 0 || !out || size <= 0) return 0;
    memset(out, 0, (size_t)size * (size_t)size * 4);
    double scale = (double)size / sw;
    if ((double)size / sh > scale) scale = (double)size / sh;
    double ox = (sw * scale - size) * 0.5;
    double oy = (sh * scale - size) * 0.5;
    for (int y = 0; y < size; y++) {
        int sy = (int)((y + oy) / scale);
        if (sy < 0) sy = 0;
        if (sy >= sh) sy = sh - 1;
        for (int x = 0; x < size; x++) {
            int sx = (int)((x + ox) / scale);
            if (sx < 0) sx = 0;
            if (sx >= sw) sx = sw - 1;
            memcpy(out + ((size_t)y * (size_t)size + (size_t)x) * 4,
                   src + ((size_t)sy * (size_t)sw + (size_t)sx) * 4, 4);
        }
    }
    return 1;
}

static int sni_icon_pixmap(const char *dest, const char *path, uint8_t *out, int size) {
    if (!dbus) return 0;
    DBusError err;
    dbus_error_init(&err);
    DBusMessage *get = dbus_message_new_method_call(dest, path, "org.freedesktop.DBus.Properties", "Get");
    if (!get) return 0;
    const char *iface = "org.kde.StatusNotifierItem";
    const char *prop = "IconPixmap";
    dbus_message_append_args(get, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID);
    DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, get, 300, &err);
    dbus_message_unref(get);
    if (!rep) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return 0;
    }
    int best_w = 0, best_h = 0;
    uint8_t *best = NULL;
    DBusMessageIter it, var, arr;
    if (dbus_message_iter_init(rep, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
        dbus_message_iter_recurse(&it, &var);
        if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_ARRAY) {
            dbus_message_iter_recurse(&var, &arr);
            while (dbus_message_iter_get_arg_type(&arr) == DBUS_TYPE_STRUCT) {
                DBusMessageIter st, bytes;
                dbus_message_iter_recurse(&arr, &st);
                dbus_int32_t iw = 0, ih = 0;
                if (dbus_message_iter_get_arg_type(&st) == DBUS_TYPE_INT32) dbus_message_iter_get_basic(&st, &iw);
                dbus_message_iter_next(&st);
                if (dbus_message_iter_get_arg_type(&st) == DBUS_TYPE_INT32) dbus_message_iter_get_basic(&st, &ih);
                dbus_message_iter_next(&st);
                if (iw > 0 && ih > 0 && iw <= 512 && ih <= 512 &&
                    dbus_message_iter_get_arg_type(&st) == DBUS_TYPE_ARRAY) {
                    dbus_message_iter_recurse(&st, &bytes);
                    int nbytes = 0;
                    const uint8_t *raw = NULL;
                    dbus_message_iter_get_fixed_array(&bytes, &raw, &nbytes);
                    if (raw && nbytes >= iw * ih * 4) {
                        int score = abs(iw - size);
                        int best_score = best ? abs(best_w - size) : 9999;
                        if (!best || score < best_score) {
                            uint8_t *next = realloc(best, (size_t)iw * (size_t)ih * 4);
                            if (next) {
                                best = next;
                                best_w = iw;
                                best_h = ih;
                                for (int i = 0; i < iw * ih; i++) {
                                    /* IconPixmap is ARGB32 in network byte order. */
                                    best[i * 4 + 0] = raw[i * 4 + 1];
                                    best[i * 4 + 1] = raw[i * 4 + 2];
                                    best[i * 4 + 2] = raw[i * 4 + 3];
                                    best[i * 4 + 3] = raw[i * 4 + 0];
                                }
                            }
                        }
                    }
                }
                dbus_message_iter_next(&arr);
            }
        }
    }
    dbus_message_unref(rep);
    int ok = best && scale_rgba_cover(best, best_w, best_h, out, size);
    free(best);
    return ok;
}

static void put_preview_pixel(XImage *im, unsigned long pix, uint8_t *d);

static int icon_has_picture(const uint8_t *rgba, int size) {
    int lit = 0, diff = 0, n = size * size;
    int r0 = rgba[0], g0 = rgba[1], b0 = rgba[2];
    for (int i = 0; i < n; i++) {
        const uint8_t *p = rgba + (size_t)i * 4;
        if (p[3] < 16) continue;
        if (p[0] > 18 || p[1] > 18 || p[2] > 18) lit++;
        if (abs(p[0] - r0) > 18 || abs(p[1] - g0) > 18 || abs(p[2] - b0) > 18) diff++;
    }
    return lit > 4 && diff > 4;
}

static int xembed_theme_icon(Window icon, uint8_t *out, int size) {
    Display *dpy = bb_x_display();
    if (!dpy || !icon) return 0;
    XClassHint hint = {0};
    if (!XGetClassHint(dpy, icon, &hint)) return 0;
    const char *cls = hint.res_class && hint.res_class[0] ? hint.res_class : hint.res_name;
    char desk[512], named[256];
    int ok = 0;
    if (cls && bb_linux_desktop_for_class(cls, desk, sizeof desk, named, sizeof named) && named[0])
        ok = bb_linux_icon_named(named, out, size) == 0;
    if (!ok && cls && cls[0]) ok = bb_linux_icon_named(cls, out, size) == 0;
    if (!ok && hint.res_name && hint.res_name[0]) ok = bb_linux_icon_named(hint.res_name, out, size) == 0;
    /* nm-applet's desktop icon is the generic wireless mark. The live state icon is better when the theme has it. */
    if (!ok && cls && strcasestr(cls, "nm-applet")) {
        ok = bb_linux_icon_named("nm-no-connection", out, size) == 0 ||
             bb_linux_icon_named("nm-device-wireless", out, size) == 0 ||
             bb_linux_icon_named("network-wireless", out, size) == 0;
    }
    if (hint.res_name) XFree(hint.res_name);
    if (hint.res_class) XFree(hint.res_class);
    return ok;
}

static int xembed_icon(Window icon, uint8_t *out, int size) {
    Display *dpy = bb_x_display();
    if (!dpy || !icon) return 0;
    XWindowAttributes attr;
    if (!XGetWindowAttributes(dpy, icon, &attr) || attr.width <= 1 || attr.height <= 1) return 0;
    /* An unmapped tray window returns BadMatch or a flat sheet. The theme icon is the real picture. */
    if (attr.map_state != IsViewable) return 0;
    XImage *im = XGetImage(dpy, icon, 0, 0, (unsigned)attr.width, (unsigned)attr.height, AllPlanes, ZPixmap);
    if (!im) return 0;
    uint8_t *tmp = malloc((size_t)attr.width * (size_t)attr.height * 4);
    if (!tmp) {
        XDestroyImage(im);
        return 0;
    }
    for (int y = 0; y < attr.height; y++) {
        for (int x = 0; x < attr.width; x++) {
            unsigned long pix = XGetPixel(im, x, y);
            uint8_t *d = tmp + ((size_t)y * (size_t)attr.width + (size_t)x) * 4;
            put_preview_pixel(im, pix, d);
        }
    }
    XDestroyImage(im);
    int ok = scale_rgba_cover(tmp, attr.width, attr.height, out, size) && icon_has_picture(out, size);
    free(tmp);
    return ok;
}

int bb_linux_tray_icon(int32_t id, uint8_t *out, int size) {
    if (!out || size <= 0) return -1;
    if (id > 0) {
        Window icon = (Window)(uint32_t)id;
        if (xembed_theme_icon(icon, out, size)) return 0;
        if (xembed_icon(icon, out, size)) return 0;
        return -1;
    }
    if (id >= 0 || id <= -1000) return -1;
    int i = -id - 1;
    if (i < 0 || i >= nsni) return -1;
    char dest[128], path[160], icon[256], theme[512];
    if (!sni_split(sni_items[i], dest, sizeof dest, path, sizeof path)) return -1;
    if (sni_prop_string(dest, path, "IconName", icon, sizeof icon)) {
        if (sni_prop_string(dest, path, "IconThemePath", theme, sizeof theme) && theme[0] && icon[0] != '/') {
            char guess[768];
            snprintf(guess, sizeof guess, "%s/%s.png", theme, icon);
            if (bb_linux_icon_named(guess, out, size) == 0) return 0;
            snprintf(guess, sizeof guess, "%s/%s.svg", theme, icon);
            if (bb_linux_icon_named(guess, out, size) == 0) return 0;
        }
        if (bb_linux_icon_named(icon, out, size) == 0) return 0;
    }
    if (sni_icon_pixmap(dest, path, out, size)) return 0;
    if (bb_linux_icon_named("network-wireless", out, size) == 0 &&
        (strstr(sni_items[i], "nm") || strstr(sni_items[i], "Network")))
        return 0;
    return -1;
}

static void pointer_root(int *rx, int *ry) {
    *rx = 0;
    *ry = 0;
    Display *dpy = bb_x_display();
    if (!dpy) return;
    Window root, child;
    int wx, wy;
    unsigned mask;
    XQueryPointer(dpy, DefaultRootWindow(dpy), &root, &child, rx, ry, &wx, &wy, &mask);
}

int bb_linux_tray(uint8_t *buf, uint64_t cap) {
    tray_scan_xembed();
    tray_scan_sni();
    if (!buf || cap < 2) return 0;
    int at = 0;
    if (menu_open) {
        for (int i = 0; i < nmenu; i++) {
            char line[128];
            snprintf(line, sizeof line, "%d\t%s\n", -1000 - i, menu_labels[i]);
            at = append_line(buf, cap, at, line);
        }
        buf[at] = 0;
        return at;
    }
    for (int i = 0; i < ntray; i++) {
        /* nm-applet registers both an XEmbed window and a StatusNotifier item. Show the item once. */
        int dup = 0;
        for (int s = 0; s < nsni && !dup; s++) {
            char dest[128], path[160], ident[80] = {0};
            if (!sni_split(sni_items[s], dest, sizeof dest, path, sizeof path)) continue;
            if (!sni_prop_string(dest, path, "Id", ident, sizeof ident)) {
                const char *slash = strrchr(sni_items[s], '/');
                snprintf(ident, sizeof ident, "%s", slash && slash[1] ? slash + 1 : sni_items[s]);
            }
            if (tray_names[i][0] && ident[0] &&
                (strcasecmp(tray_names[i], ident) == 0 || strcasestr(ident, tray_names[i]) || strcasestr(tray_names[i], ident)))
                dup = 1;
        }
        if (dup) continue;
        char line[128];
        snprintf(line, sizeof line, "%d\t%s\n", (int32_t)tray_icons[i], tray_names[i]);
        at = append_line(buf, cap, at, line);
    }
    for (int i = 0; i < nsni; i++) {
        char line[192];
        /* Negative ids mark StatusNotifier items so click can tell them apart. */
        const char *label = sni_items[i];
        const char *slash = strrchr(label, '/');
        if (slash && slash[1]) label = slash + 1;
        char title[80] = {0};
        char dest[128], path[160];
        if (sni_split(sni_items[i], dest, sizeof dest, path, sizeof path)) {
            if (!sni_prop_string(dest, path, "Title", title, sizeof title))
                sni_prop_string(dest, path, "Id", title, sizeof title);
        }
        if (title[0]) label = title;
        else if (strcmp(label, "nm_applet") == 0 || strcmp(label, "nm-applet") == 0) label = "Network";
        snprintf(line, sizeof line, "%d\t%s\n", -(i + 1), label);
        at = append_line(buf, cap, at, line);
    }
    buf[at] = 0;
    return at;
}

int bb_linux_tray_click(int32_t id) {
    Display *dpy = bb_x_display();
    if (id == -9999) {
        menu_open = 0;
        nmenu = 0;
        return 0;
    }
    if (id <= -1000) {
        int i = -1000 - id;
        if (!dbus || !menu_open || i < 0 || i >= nmenu) return -1;
        DBusMessage *ev = dbus_message_new_method_call(menu_dest, menu_path, "com.canonical.dbusmenu", "Event");
        if (!ev) return -1;
        dbus_int32_t item = menu_ids[i];
        const char *kind = "clicked";
        dbus_uint32_t stamp = 0;
        DBusMessageIter it, var;
        dbus_message_iter_init_append(ev, &it);
        dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &item);
        dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &kind);
        dbus_message_iter_open_container(&it, DBUS_TYPE_VARIANT, "i", &var);
        dbus_int32_t zero = 0;
        dbus_message_iter_append_basic(&var, DBUS_TYPE_INT32, &zero);
        dbus_message_iter_close_container(&it, &var);
        dbus_message_iter_append_basic(&it, DBUS_TYPE_UINT32, &stamp);
        DBusError err;
        dbus_error_init(&err);
        DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, ev, 600, &err);
        dbus_message_unref(ev);
        if (rep) dbus_message_unref(rep);
        else if (dbus_error_is_set(&err)) dbus_error_free(&err);
        menu_open = 0;
        nmenu = 0;
        return 0;
    }
    if (id < 0) {
        int i = -id - 1;
        if (!dbus || i < 0 || i >= nsni) return -1;
        const char *item = sni_items[i];
        char dest[128], path[128];
        const char *slash = strchr(item, '/');
        if (slash) {
            snprintf(dest, sizeof dest, "%.*s", (int)(slash - item), item);
            snprintf(path, sizeof path, "%s", slash);
        } else {
            snprintf(dest, sizeof dest, "%s", item);
            snprintf(path, sizeof path, "/StatusNotifierItem");
        }
        /* Prefer the item menu. Activate on nm-applet opens its own menu away from the bar. */
        char menu_path_prop[160] = {0};
        int item_is_menu = sni_prop_string(dest, path, "ItemIsMenu", menu_path_prop, sizeof menu_path_prop);
        int has_menu = sni_prop_string(dest, path, "Menu", menu_path_prop, sizeof menu_path_prop) &&
                       menu_path_prop[0] && strcmp(menu_path_prop, "/") != 0;
        if (item_is_menu || has_menu) {
            if (open_sni_menu(dest, path) == 0) return 0;
        }
        int rx = 0, ry = 0;
        pointer_root(&rx, &ry);
        DBusMessage *msg = dbus_message_new_method_call(dest, path, "org.kde.StatusNotifierItem", "Activate");
        if (!msg) return -1;
        dbus_int32_t px = rx, py = ry;
        dbus_message_append_args(msg, DBUS_TYPE_INT32, &px, DBUS_TYPE_INT32, &py, DBUS_TYPE_INVALID);
        DBusError err;
        dbus_error_init(&err);
        DBusMessage *rep = dbus_connection_send_with_reply_and_block(dbus, msg, 300, &err);
        dbus_message_unref(msg);
        if (rep) {
            dbus_message_unref(rep);
            return 0;
        }
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        /* If Activate is missing, ask the item to show its menu at the pointer. */
        DBusMessage *ctx = dbus_message_new_method_call(dest, path, "org.kde.StatusNotifierItem", "ContextMenu");
        if (ctx) {
            dbus_message_append_args(ctx, DBUS_TYPE_INT32, &px, DBUS_TYPE_INT32, &py, DBUS_TYPE_INVALID);
            DBusMessage *crep = dbus_connection_send_with_reply_and_block(dbus, ctx, 300, &err);
            dbus_message_unref(ctx);
            if (crep) { dbus_message_unref(crep); return 0; }
            if (dbus_error_is_set(&err)) dbus_error_free(&err);
        }
        return open_sni_menu(dest, path);
    }
    if (!dpy || !id) return -1;
    int rx = 0, ry = 0;
    pointer_root(&rx, &ry);
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xbutton.type = ButtonPress;
    ev.xbutton.window = (Window)id;
    ev.xbutton.root = DefaultRootWindow(dpy);
    ev.xbutton.button = 1;
    ev.xbutton.same_screen = True;
    ev.xbutton.x_root = rx;
    ev.xbutton.y_root = ry;
    ev.xbutton.x = 8;
    ev.xbutton.y = 8;
    XSendEvent(dpy, (Window)id, True, ButtonPressMask, &ev);
    ev.xbutton.type = ButtonRelease;
    XSendEvent(dpy, (Window)id, True, ButtonReleaseMask, &ev);
    XFlush(dpy);
    return 0;
}

static int mask_shift(unsigned long mask) {
    int s = 0;
    if (!mask) return 0;
    while ((mask & 1ul) == 0) { mask >>= 1; s++; }
    return s;
}

static unsigned long mask_bits(unsigned long mask) {
    unsigned long bits = 0;
    while (mask) { bits += mask & 1ul; mask >>= 1; }
    return bits ? ((1ul << bits) - 1ul) : 255ul;
}

static void put_preview_pixel(XImage *im, unsigned long pix, uint8_t *d) {
    unsigned long rm = mask_bits(im->red_mask), gm = mask_bits(im->green_mask), bm = mask_bits(im->blue_mask);
    unsigned long r = (pix & im->red_mask) >> mask_shift(im->red_mask);
    unsigned long g = (pix & im->green_mask) >> mask_shift(im->green_mask);
    unsigned long b = (pix & im->blue_mask) >> mask_shift(im->blue_mask);
    d[0] = (uint8_t)(rm ? r * 255ul / rm : 0);
    d[1] = (uint8_t)(gm ? g * 255ul / gm : 0);
    d[2] = (uint8_t)(bm ? b * 255ul / bm : 0);
    d[3] = 255;
}

static int image_mostly_blank(const uint8_t *rgba, int w, int h) {
    int lit = 0, diff = 0, n = w * h;
    int r0 = rgba[0], g0 = rgba[1], b0 = rgba[2];
    for (int i = 0; i < n; i++) {
        const uint8_t *p = rgba + (size_t)i * 4;
        if (p[0] > 12 || p[1] > 12 || p[2] > 12) lit++;
        if (abs(p[0] - r0) > 12 || abs(p[1] - g0) > 12 || abs(p[2] - b0) > 12) diff++;
    }
    /* A failed capture is a dark flat sheet. A light terminal stays mostly one
       colour after the preview is scaled down, and that is still a real window. */
    if (diff < 12 && r0 < 18 && g0 < 18 && b0 < 18) return 1;
    return lit * 40 < n;
}

static int scale_preview(XImage *im, int src_w, int src_h, uint8_t *out, int w, int h) {
    if (!im || src_w <= 0 || src_h <= 0 || w <= 0 || h <= 0) return -1;
    memset(out, 0, (size_t)w * (size_t)h * 4);
    /* Cover the preview box. Keep the window aspect so a tall window is not squashed into a strip. */
    double scale = (double)w / src_w;
    if ((double)h / src_h > scale) scale = (double)h / src_h;
    double ox = (src_w * scale - w) * 0.5;
    double oy = (src_h * scale - h) * 0.5;
    for (int y = 0; y < h; y++) {
        int sy = (int)((y + oy) / scale);
        if (sy < 0) sy = 0;
        if (sy >= src_h) sy = src_h - 1;
        for (int x = 0; x < w; x++) {
            int sx = (int)((x + ox) / scale);
            if (sx < 0) sx = 0;
            if (sx >= src_w) sx = src_w - 1;
            put_preview_pixel(im, XGetPixel(im, sx, sy), out + ((size_t)y * (size_t)w + (size_t)x) * 4);
        }
    }
    return 0;
}

static int preview_from_root(Display *dpy, Window target, const XWindowAttributes *attr, uint8_t *out, int w, int h) {
    if (attr->map_state != IsViewable) return -1;
    Window root = DefaultRootWindow(dpy);
    int rx = 0, ry = 0;
    Window child;
    if (!XTranslateCoordinates(dpy, target, root, 0, 0, &rx, &ry, &child)) return -1;
    int sw = DisplayWidth(dpy, DefaultScreen(dpy));
    int sh = DisplayHeight(dpy, DefaultScreen(dpy));
    int x = rx, y = ry, cw = attr->width, ch = attr->height;
    if (x < 0) { cw += x; x = 0; }
    if (y < 0) { ch += y; y = 0; }
    if (x + cw > sw) cw = sw - x;
    if (y + ch > sh) ch = sh - y;
    if (cw < 8 || ch < 8) return -1;
    XImage *im = XGetImage(dpy, root, x, y, (unsigned)cw, (unsigned)ch, AllPlanes, ZPixmap);
    if (!im) return -1;
    int ok = scale_preview(im, cw, ch, out, w, h);
    XDestroyImage(im);
    if (ok == 0 && !image_mostly_blank(out, w, h)) return 0;
    return -1;
}

int bb_linux_preview(int32_t wid, uint8_t *out, int w, int h) {
    Display *dpy = bb_x_display();
    if (!dpy || !out || w <= 0 || h <= 0) return -1;
    Window target = (Window)(uint32_t)wid;
    XWindowAttributes attr;
    if (!XGetWindowAttributes(dpy, target, &attr) || attr.width <= 0 || attr.height <= 0) return -1;
    memset(out, 0, (size_t)w * (size_t)h * 4);
    /* Read the window first. With a compositor the named pixmap is often a flat sheet. */
    XImage *im = XGetImage(dpy, target, 0, 0, (unsigned)attr.width, (unsigned)attr.height, AllPlanes, ZPixmap);
    if (im) {
        int ok = scale_preview(im, attr.width, attr.height, out, w, h);
        XDestroyImage(im);
        if (ok == 0 && !image_mostly_blank(out, w, h)) return 0;
    }
    /* The scaled window can look flat when the text is thin. The root pixels still show it. */
    if (preview_from_root(dpy, target, &attr, out, w, h) == 0) return 0;
    int ev = 0, err = 0;
    if (XCompositeQueryExtension(dpy, &ev, &err)) {
        Pixmap pm = XCompositeNameWindowPixmap(dpy, target);
        if (pm) {
            XImage *cim = XGetImage(dpy, pm, 0, 0, (unsigned)attr.width, (unsigned)attr.height, AllPlanes, ZPixmap);
            XFreePixmap(dpy, pm);
            if (cim) {
                int ok = scale_preview(cim, attr.width, attr.height, out, w, h);
                XDestroyImage(cim);
                if (ok == 0 && !image_mostly_blank(out, w, h)) return 0;
            }
        }
    }
    return -1;
}

static void grab_one(Display *dpy, KeySym sym, unsigned mods) {
    int code = XKeysymToKeycode(dpy, sym);
    if (!code) return;
    Window root = DefaultRootWindow(dpy);
    XGrabKey(dpy, code, mods, root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(dpy, code, mods | Mod2Mask, root, True, GrabModeAsync, GrabModeAsync);
}

static void grab_keys(void) {
    Display *dpy = bb_x_display();
    if (!dpy) return;
    grab_one(dpy, XK_Tab, Mod1Mask);
    grab_one(dpy, XK_Tab, Mod1Mask | ShiftMask);
    grab_one(dpy, XK_Super_L, 0);
    grab_one(dpy, XK_Super_R, 0);
    grab_one(dpy, XK_v, Mod4Mask);
}

static void become_watcher(void) {
    DBusError err;
    dbus_error_init(&err);
    dbus = dbus_bus_get(DBUS_BUS_SESSION, &err);
    if (!dbus) {
        if (dbus_error_is_set(&err)) dbus_error_free(&err);
        return;
    }
    dbus_connection_set_exit_on_disconnect(dbus, 0);
    dbus_bus_request_name(dbus, "org.kde.StatusNotifierWatcher", DBUS_NAME_FLAG_DO_NOT_QUEUE, &err);
    if (dbus_error_is_set(&err)) dbus_error_free(&err);
    dbus_bus_request_name(dbus, "org.freedesktop.StatusNotifierWatcher", DBUS_NAME_FLAG_DO_NOT_QUEUE, &err);
    if (dbus_error_is_set(&err)) dbus_error_free(&err);
    dbus_connection_add_filter(dbus, watcher_msg, NULL, NULL);
}

static void own_xembed_tray(void) {
    Display *dpy = bb_x_display();
    if (!dpy) return;
    int scr = DefaultScreen(dpy);
    char sel[32];
    snprintf(sel, sizeof sel, "_NET_SYSTEM_TRAY_S%d", scr);
    Atom tray_atom = bb_x_atom(sel);
    if (XGetSelectionOwner(dpy, tray_atom) != None) return;
    tray_win = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), -1, -1, 1, 1, 0, 0, 0);
    XSelectInput(dpy, tray_win, StructureNotifyMask | SubstructureNotifyMask | PropertyChangeMask);
    long orient = 0;
    XChangeProperty(dpy, tray_win, bb_x_atom("_NET_SYSTEM_TRAY_ORIENTATION"), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&orient, 1);
    XSetSelectionOwner(dpy, tray_atom, tray_win, CurrentTime);
    if (XGetSelectionOwner(dpy, tray_atom) != tray_win) return;
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xclient.type = ClientMessage;
    ev.xclient.window = DefaultRootWindow(dpy);
    ev.xclient.message_type = bb_x_atom("MANAGER");
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = CurrentTime;
    ev.xclient.data.l[1] = (long)tray_atom;
    ev.xclient.data.l[2] = (long)tray_win;
    XSendEvent(dpy, DefaultRootWindow(dpy), False, StructureNotifyMask, &ev);
    XFlush(dpy);
}

static void dock_tray_icon(Window icon) {
    Display *dpy = bb_x_display();
    if (!dpy || !tray_win || !icon) return;
    XReparentWindow(dpy, icon, tray_win, 0, 0);
    XMapRaised(dpy, icon);
    if (ntray < 32) {
        tray_icons[ntray] = icon;
        snprintf(tray_names[ntray], sizeof tray_names[0], "tray");
        XClassHint hint = {0};
        if (XGetClassHint(dpy, icon, &hint)) {
            if (hint.res_name) snprintf(tray_names[ntray], sizeof tray_names[0], "%s", hint.res_name);
            if (hint.res_name) XFree(hint.res_name);
            if (hint.res_class) XFree(hint.res_class);
        }
        ntray++;
    }
    XFlush(dpy);
}

void bb_linux_features_init(void) {
    if (inited) return;
    become_watcher();
    Display *dpy = bb_x_display();
    if (dpy) {
        int err;
        if (XFixesQueryExtension(dpy, &xfixes_event, &err)) {
            Window watch = bb_x_window() ? bb_x_window() : DefaultRootWindow(dpy);
            XFixesSelectSelectionInput(dpy, watch, bb_x_atom("CLIPBOARD"),
                                       XFixesSetSelectionOwnerNotifyMask | XFixesSelectionWindowDestroyNotifyMask |
                                       XFixesSelectionClientCloseNotifyMask);
        }
        grab_keys();
        own_xembed_tray();
        clip_read_selection();
    }
    inited = 1;
}

void bb_linux_features_shutdown(void) {
    Display *dpy = bb_x_display();
    if (dpy) XUngrabKey(dpy, AnyKey, AnyModifier, DefaultRootWindow(dpy));
    if (dbus) { dbus_connection_unref(dbus); dbus = NULL; }
    inited = 0;
}

void bb_linux_features_poll(XEvent *e) {
    if (!e) return;
    if (e->type == SelectionNotify) clip_take_property();
    if (e->type == SelectionRequest) clip_answer_request(e);
    if (xfixes_event && e->type == xfixes_event + XFixesSelectionNotify) clip_read_selection();
    if (e->type == ClientMessage && tray_win) {
        Atom opcode = bb_x_atom("_NET_SYSTEM_TRAY_OPCODE");
        if (e->xclient.message_type == opcode && e->xclient.data.l[1] == 0)
            dock_tray_icon((Window)e->xclient.data.l[2]);
    }
    if (e->type == KeyRelease) {
        Display *dpy = bb_x_display();
        KeySym ks = dpy ? XLookupKeysym(&e->xkey, 0) : 0;
        if ((ks == XK_Alt_L || ks == XK_Alt_R) && switch_held) {
            switch_held = 0;
            bb_linux_queue_event(18, 2);
        }
    }
}

static int alt_down(Display *dpy) {
    char keys[32];
    XQueryKeymap(dpy, keys);
    int left = XKeysymToKeycode(dpy, XK_Alt_L);
    int right = XKeysymToKeycode(dpy, XK_Alt_R);
    int down = 0;
    if (left) down |= (keys[left / 8] >> (left % 8)) & 1;
    if (right) down |= (keys[right / 8] >> (right % 8)) & 1;
    return down;
}

void bb_linux_features_tick(void) {
    if (dbus) dbus_connection_read_write_dispatch(dbus, 0);
    Display *dpy = bb_x_display();
    /* On Wayland the Alt key never reaches X, so this check would close the switcher at once. */
    if (!bb_wl_active() && dpy && switch_held && !alt_down(dpy)) {
        switch_held = 0;
        bb_linux_queue_event(18, 2);
    }
}

int bb_linux_features_hotkey(unsigned long ks, unsigned state) {
    if (ks == XK_Tab && (state & Mod1Mask)) {
        switch_held = 1;
        bb_linux_queue_event(18, (state & ShiftMask) ? 1 : 0);
        return 1;
    }
    if (ks == XK_Super_L || ks == XK_Super_R) {
        bb_linux_queue_event(19, 0);
        return 1;
    }
    if ((ks == XK_v || ks == XK_V) && (state & Mod4Mask)) {
        bb_linux_queue_event(20, 0);
        return 1;
    }
    return 0;
}

int bb_linux_features_key(XKeyEvent *e) {
    if (!e) return 0;
    Display *dpy = bb_x_display();
    KeySym ks = dpy ? XLookupKeysym(e, 0) : (KeySym)e->keycode;
    return bb_linux_features_hotkey(ks, e->state);
}
