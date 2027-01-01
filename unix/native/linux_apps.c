/* Desktop files, icon theme lookup, launch, and persisted pins. */
#define _GNU_SOURCE
#include "linux_priv.h"
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/stat.h>

#define MAX_APPS 256

typedef struct {
    char id[128];
    char name[128];
    char icon[256];
    char exec[512];
    char path[512];
} DeskApp;

static DeskApp apps[MAX_APPS];
static int napps;
static char pin_ids[64][128];
static int npins;
static int ready;

static void cfg_dir(char *out, size_t cap) {
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (xdg && xdg[0]) snprintf(out, cap, "%s/bloodbar", xdg);
    else snprintf(out, cap, "%s/.config/bloodbar", home ? home : "/tmp");
    mkdir(out, 0755);
}

static void pins_path(char *out, size_t cap) {
    char dir[512];
    cfg_dir(dir, sizeof dir);
    snprintf(out, cap, "%s/pins.txt", dir);
}

static void load_pins(void) {
    npins = 0;
    char path[640];
    pins_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[128];
    while (npins < 64 && fgets(line, sizeof line, f)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (n) snprintf(pin_ids[npins++], sizeof pin_ids[0], "%s", line);
    }
    fclose(f);
}

static void save_pins(void) {
    char path[640];
    pins_path(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f) return;
    for (int i = 0; i < npins; i++) fprintf(f, "%s\n", pin_ids[i]);
    fclose(f);
}

static int pinned(const char *id) {
    for (int i = 0; i < npins; i++) if (strcmp(pin_ids[i], id) == 0) return 1;
    return 0;
}

static int theme_dir_exists(const char *theme);
static int take_theme_name(char *out, size_t cap, const char *name);
static int theme_from_xfce(char *out, size_t cap);
static int theme_from_gsettings(char *out, size_t cap);

static void trim(char *s) {
    char *e;
    while (*s == ' ' || *s == '\t') memmove(s, s + 1, strlen(s));
    e = s + strlen(s);
    while (e > s && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ')) *--e = 0;
}

static int read_desktop(const char *path, DeskApp *a) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    memset(a, 0, sizeof *a);
    snprintf(a->path, sizeof a->path, "%s", path);
    const char *base = strrchr(path, '/');
    snprintf(a->id, sizeof a->id, "%s", base ? base + 1 : path);
    int in_entry = 0, nodisplay = 0, hidden = 0, application = 1;
    char line[768];
    while (fgets(line, sizeof line, f)) {
        trim(line);
        if (line[0] == '[') {
            in_entry = strcmp(line, "[Desktop Entry]") == 0;
            continue;
        }
        if (!in_entry || !strchr(line, '=')) continue;
        char *eq = strchr(line, '=');
        *eq = 0;
        char *k = line, *v = eq + 1;
        if (strcmp(k, "Name") == 0 && !a->name[0]) snprintf(a->name, sizeof a->name, "%s", v);
        else if (strcmp(k, "Icon") == 0) snprintf(a->icon, sizeof a->icon, "%s", v);
        else if (strcmp(k, "Exec") == 0) snprintf(a->exec, sizeof a->exec, "%s", v);
        else if (strcmp(k, "NoDisplay") == 0 && strcasecmp(v, "true") == 0) nodisplay = 1;
        else if (strcmp(k, "Hidden") == 0 && strcasecmp(v, "true") == 0) hidden = 1;
        else if (strcmp(k, "Type") == 0 && strcmp(v, "Application") != 0) application = 0;
    }
    fclose(f);
    if (!application || nodisplay || hidden || !a->name[0] || !a->exec[0]) return 0;
    return 1;
}

static void scan_dir(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) && napps < MAX_APPS) {
        size_t n = strlen(de->d_name);
        if (n < 9 || strcmp(de->d_name + n - 8, ".desktop") != 0) continue;
        char path[640];
        snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
        DeskApp a;
        if (!read_desktop(path, &a)) continue;
        int dup = 0;
        for (int i = 0; i < napps; i++) if (strcmp(apps[i].id, a.id) == 0) { dup = 1; break; }
        if (!dup) apps[napps++] = a;
    }
    closedir(d);
}

static void scan_apps(void) {
    napps = 0;
    const char *home = getenv("HOME");
    char local[512];
    if (home) {
        snprintf(local, sizeof local, "%s/.local/share/applications", home);
        scan_dir(local);
    }
    scan_dir("/usr/local/share/applications");
    scan_dir("/usr/share/applications");
}

void bb_linux_apps_init(void) {
    if (ready) return;
    scan_apps();
    load_pins();
    if (npins == 0) {
        /* First run: pin a few common launchers if they are installed. */
        const char *seed[] = { "debian-xterm.desktop", "xterm.desktop", "firefox.desktop",
                               "google-chrome.desktop", "com.google.Chrome.desktop", NULL };
        for (int s = 0; seed[s] && npins < 8; s++) {
            for (int i = 0; i < napps; i++) {
                if (strcmp(apps[i].id, seed[s]) == 0) {
                    snprintf(pin_ids[npins++], sizeof pin_ids[0], "%s", apps[i].id);
                    break;
                }
            }
        }
        if (npins) save_pins();
    }
    ready = 1;
}

void bb_linux_apps_shutdown(void) { ready = 0; }

static DeskApp *find_app(const char *spec) {
    for (int i = 0; i < napps; i++) {
        if (strcmp(apps[i].id, spec) == 0 || strcmp(apps[i].path, spec) == 0 ||
            strcmp(apps[i].name, spec) == 0) return &apps[i];
    }
    return NULL;
}

static void strip_field_codes(char *exec) {
    char out[512];
    int o = 0;
    for (int i = 0; exec[i] && o < (int)sizeof out - 1; i++) {
        if (exec[i] == '%' && exec[i + 1]) { i++; continue; }
        out[o++] = exec[i];
    }
    out[o] = 0;
    snprintf(exec, 512, "%s", out);
}

int bb_linux_launch(const char *spec) {
    if (!spec || !spec[0]) return -1;
    bb_linux_apps_init();
    DeskApp *a = find_app(spec);
    char cmd[640];
    if (a) {
        snprintf(cmd, sizeof cmd, "%s", a->exec);
        strip_field_codes(cmd);
    } else if (strstr(spec, ".desktop")) {
        DeskApp tmp;
        if (!read_desktop(spec, &tmp)) return -1;
        snprintf(cmd, sizeof cmd, "%s", tmp.exec);
        strip_field_codes(cmd);
    } else {
        snprintf(cmd, sizeof cmd, "%s", spec);
    }
    pid_t child = fork();
    if (child == 0) {
        setsid();
        execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
        _exit(127);
    }
    return child > 0 ? 0 : -1;
}

static int try_image(const char *path, uint8_t *out, int size) {
    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(path, size, size, TRUE, &err);
    if (!pb) {
        if (err) g_error_free(err);
        return 0;
    }
    int w = gdk_pixbuf_get_width(pb), h = gdk_pixbuf_get_height(pb);
    int stride = gdk_pixbuf_get_rowstride(pb);
    int ch = gdk_pixbuf_get_n_channels(pb);
    int has_a = gdk_pixbuf_get_has_alpha(pb);
    const guchar *pix = gdk_pixbuf_get_pixels(pb);
    memset(out, 0, (size_t)size * (size_t)size * 4);
    int ox = (size - w) / 2, oy = (size - h) / 2;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const guchar *s = pix + y * stride + x * ch;
            uint8_t *d = out + ((oy + y) * size + (ox + x)) * 4;
            d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = has_a ? s[3] : 255;
        }
    }
    g_object_unref(pb);
    return 1;
}

static int readable_file(const char *path) {
    return path && path[0] && access(path, R_OK) == 0;
}

static void strip_icon_ext(char *bare) {
    char *dot = strrchr(bare, '.');
    if (!dot) return;
    if (strcmp(dot, ".png") == 0 || strcmp(dot, ".svg") == 0 || strcmp(dot, ".xpm") == 0 ||
        strcmp(dot, ".svgz") == 0)
        *dot = 0;
}

static int try_icon_path(const char *path, uint8_t *out, int size) {
    return readable_file(path) && try_image(path, out, size);
}

static int try_icon_in_dir(const char *dir, const char *bare, uint8_t *out, int size) {
    const char *exts[] = { ".png", ".svg", ".xpm", ".svgz", NULL };
    char path[768];
    for (int e = 0; exts[e]; e++) {
        snprintf(path, sizeof path, "%s/%s%s", dir, bare, exts[e]);
        if (try_icon_path(path, out, size)) return 1;
    }
    return 0;
}

static void gtk_icon_theme(char *out, size_t cap) {
    static char cached[128];
    static int have;
    if (have) { snprintf(out, cap, "%s", cached); return; }
    const char *forced = getenv("BLOODBAR_ICON_THEME");
    if (forced && take_theme_name(cached, sizeof cached, forced)) { have = 1; snprintf(out, cap, "%s", cached); return; }
    const char *home = getenv("HOME");
    const char *files[] = { "/.config/gtk-4.0/settings.ini", "/.config/gtk-3.0/settings.ini", NULL };
    for (int i = 0; home && files[i]; i++) {
        char path[640];
        snprintf(path, sizeof path, "%s%s", home, files[i]);
        FILE *f = fopen(path, "r");
        if (!f) continue;
        char line[256];
        while (fgets(line, sizeof line, f)) {
            char *eq = strstr(line, "gtk-icon-theme-name");
            if (!eq) continue;
            eq = strchr(line, '=');
            if (!eq) continue;
            eq++;
            while (*eq == ' ' || *eq == '\t') eq++;
            trim(eq);
            if (take_theme_name(cached, sizeof cached, eq)) { fclose(f); have = 1; snprintf(out, cap, "%s", cached); return; }
        }
        fclose(f);
    }
    if (theme_from_xfce(cached, sizeof cached) || theme_from_gsettings(cached, sizeof cached) ||
        take_theme_name(cached, sizeof cached, "Adwaita")) {
        have = 1;
        snprintf(out, cap, "%s", cached);
        return;
    }
    snprintf(cached, sizeof cached, "hicolor");
    have = 1;
    snprintf(out, cap, "%s", cached);
}

static int theme_inherits(const char *theme_dir, char *out, size_t cap) {
    char path[768];
    snprintf(path, sizeof path, "%s/index.theme", theme_dir);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[512];
    int ok = 0;
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "Inherits=", 9) != 0) continue;
        snprintf(out, cap, "%s", line + 9);
        trim(out);
        ok = out[0] != 0;
        break;
    }
    fclose(f);
    return ok;
}

static int theme_dir_exists(const char *theme) {
    if (!theme || !theme[0]) return 0;
    const char *home = getenv("HOME");
    char path[640];
    if (home) {
        snprintf(path, sizeof path, "%s/.icons/%s/index.theme", home, theme);
        if (access(path, R_OK) == 0) return 1;
        snprintf(path, sizeof path, "%s/.local/share/icons/%s/index.theme", home, theme);
        if (access(path, R_OK) == 0) return 1;
    }
    snprintf(path, sizeof path, "/usr/local/share/icons/%s/index.theme", theme);
    if (access(path, R_OK) == 0) return 1;
    snprintf(path, sizeof path, "/usr/share/icons/%s/index.theme", theme);
    return access(path, R_OK) == 0;
}

static int take_theme_name(char *out, size_t cap, const char *name) {
    if (!name) return 0;
    while (*name == ' ' || *name == '\t' || *name == '\'' || *name == '"') name++;
    char buf[128];
    snprintf(buf, sizeof buf, "%s", name);
    trim(buf);
    size_t n = strlen(buf);
    while (n && (buf[n - 1] == '\'' || buf[n - 1] == '"' || buf[n - 1] == ' ')) buf[--n] = 0;
    if (!buf[0] || !theme_dir_exists(buf)) return 0;
    snprintf(out, cap, "%s", buf);
    return 1;
}

static int theme_from_xfce(char *out, size_t cap) {
    const char *home = getenv("HOME");
    if (!home) return 0;
    char path[640];
    snprintf(path, sizeof path, "%s/.config/xfce4/xfconf/xfce-perchannel-xml/xsettings.xml", home);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[512];
    int ok = 0;
    while (fgets(line, sizeof line, f)) {
        char *at = strstr(line, "IconThemeName");
        if (!at) continue;
        char *val = strstr(at, "value=\"");
        if (!val) continue;
        val += 7;
        char *end = strchr(val, '"');
        if (end) *end = 0;
        ok = take_theme_name(out, cap, val);
        break;
    }
    fclose(f);
    return ok;
}

static int theme_from_gsettings(char *out, size_t cap) {
    FILE *p = popen("gsettings get org.gnome.desktop.interface icon-theme 2>/dev/null", "r");
    if (!p) return 0;
    char line[128] = {0};
    int ok = 0;
    if (fgets(line, sizeof line, p)) ok = take_theme_name(out, cap, line);
    pclose(p);
    return ok;
}

static int search_theme_dirs(const char *theme_dir, const char *bare, uint8_t *out, int size) {
    char index[768];
    snprintf(index, sizeof index, "%s/index.theme", theme_dir);
    FILE *f = fopen(index, "r");
    if (f) {
        /* hicolor's Directories= line is longer than 4 KiB. A short buffer splits it
           and the rest of the theme is never searched. */
        char line[16384];
        while (fgets(line, sizeof line, f)) {
            size_t n = strlen(line);
            if (n == sizeof line - 1 && line[n - 1] != '\n') {
                int c;
                while ((c = fgetc(f)) != EOF && c != '\n') {}
            }
            if (strncmp(line, "Directories=", 12) != 0) continue;
            char *list = line + 12;
            trim(list);
            char *save = NULL;
            for (char *dir = strtok_r(list, ",", &save); dir; dir = strtok_r(NULL, ",", &save)) {
                while (*dir == ' ') dir++;
                char full[768];
                snprintf(full, sizeof full, "%s/%s", theme_dir, dir);
                if (try_icon_in_dir(full, bare, out, size)) { fclose(f); return 1; }
            }
        }
        fclose(f);
    }
    const char *sizes[] = { "48x48", "32x32", "64x64", "24x24", "22x22", "16x16", "128x128", "256x256", "scalable", "symbolic", NULL };
    const char *cats[] = { "apps", "applications", "devices", "status", "places", "categories", "mimetypes", "actions", "preferences", NULL };
    for (int s = 0; sizes[s]; s++) {
        for (int c = 0; cats[c]; c++) {
            char full[768];
            snprintf(full, sizeof full, "%s/%s/%s", theme_dir, sizes[s], cats[c]);
            if (try_icon_in_dir(full, bare, out, size)) return 1;
            snprintf(full, sizeof full, "%s/%s/%s", theme_dir, cats[c], sizes[s]);
            if (try_icon_in_dir(full, bare, out, size)) return 1;
        }
    }
    return 0;
}

static int search_theme_name(const char *theme, const char *bare, uint8_t *out, int size, int depth) {
    if (!theme || !theme[0] || depth > 6) return 0;
    const char *home = getenv("HOME");
    char roots[8][512];
    int nr = 0;
    if (home) {
        snprintf(roots[nr++], sizeof roots[0], "%s/.icons", home);
        snprintf(roots[nr++], sizeof roots[0], "%s/.local/share/icons", home);
    }
    snprintf(roots[nr++], sizeof roots[0], "/usr/local/share/icons");
    snprintf(roots[nr++], sizeof roots[0], "/usr/share/icons");
    char inherit[256] = {0};
    for (int i = 0; i < nr; i++) {
        char theme_dir[640];
        snprintf(theme_dir, sizeof theme_dir, "%s/%s", roots[i], theme);
        if (search_theme_dirs(theme_dir, bare, out, size)) return 1;
        if (!inherit[0]) theme_inherits(theme_dir, inherit, sizeof inherit);
    }
    if (!inherit[0] || depth > 5) return 0;
    char *save = NULL;
    for (char *parent = strtok_r(inherit, ",", &save); parent; parent = strtok_r(NULL, ",", &save)) {
        while (*parent == ' ') parent++;
        trim(parent);
        if (!parent[0] || strcmp(parent, theme) == 0) continue;
        if (search_theme_name(parent, bare, out, size, depth + 1)) return 1;
    }
    return 0;
}

static int search_other_themes(const char *skip_a, const char *skip_b, const char *bare, uint8_t *out, int size) {
    const char *roots[] = { "/usr/share/icons", "/usr/local/share/icons", NULL };
    for (int r = 0; roots[r]; r++) {
        DIR *d = opendir(roots[r]);
        if (!d) continue;
        struct dirent *de;
        while ((de = readdir(d))) {
            if (de->d_name[0] == '.') continue;
            if (skip_a && strcmp(de->d_name, skip_a) == 0) continue;
            if (skip_b && strcmp(de->d_name, skip_b) == 0) continue;
            if (strstr(de->d_name, "cursor")) continue;
            char theme_dir[640];
            snprintf(theme_dir, sizeof theme_dir, "%s/%s", roots[r], de->d_name);
            if (search_theme_dirs(theme_dir, bare, out, size)) { closedir(d); return 1; }
        }
        closedir(d);
    }
    return 0;
}

static int load_icon_name(const char *name, uint8_t *out, int size) {
    if (!name || !name[0] || !out || size <= 0) return 0;
    const char *spec = name;
    if (strncmp(spec, "file://", 7) == 0) spec += 7;
    if (spec[0] == '/' && try_icon_path(spec, out, size)) return 1;
    char bare[256];
    snprintf(bare, sizeof bare, "%s", spec);
    const char *slash = strrchr(bare, '/');
    if (slash && spec[0] != '/') snprintf(bare, sizeof bare, "%s", slash + 1);
    strip_icon_ext(bare);
    if (!bare[0]) return 0;
    char theme[128];
    gtk_icon_theme(theme, sizeof theme);
    if (search_theme_name(theme, bare, out, size, 0)) return 1;
    if (strcmp(theme, "hicolor") != 0 && search_theme_name("hicolor", bare, out, size, 0)) return 1;
    const char *pix[] = { "/usr/share/pixmaps", "/usr/local/share/pixmaps", NULL };
    for (int i = 0; pix[i]; i++) {
        if (try_icon_in_dir(pix[i], bare, out, size)) return 1;
        char path[768];
        snprintf(path, sizeof path, "%s/%s", pix[i], spec);
        if (try_icon_path(path, out, size)) return 1;
    }
    /* The named theme and hicolor can omit an app icon that another installed theme has. */
    if (search_other_themes(theme, "hicolor", bare, out, size)) return 1;
    return 0;
}

static int window_pid_matches(Display *dpy, Window w, int32_t pid) {
    Atom actual; int fmt; unsigned long nn = 0, after; unsigned char *data = NULL;
    unsigned long wp = 0;
    if (XGetWindowProperty(dpy, w, bb_x_atom("_NET_WM_PID"), 0, 1, False, XA_CARDINAL,
                           &actual, &fmt, &nn, &after, &data) == Success && data) {
        wp = *(unsigned long *)data;
        XFree(data);
    }
    return (int32_t)wp == pid || (int32_t)w == pid;
}

static const char *icon_from_window(Display *dpy, Window w) {
    static char icon_hold[256];
    XClassHint hint = {0};
    if (!XGetClassHint(dpy, w, &hint)) return NULL;
    const char *cls = hint.res_class ? hint.res_class : hint.res_name;
    const char *found = NULL;
    if (cls) {
        for (int a = 0; a < napps; a++) {
            if (strcasestr(apps[a].id, cls) || strcasestr(apps[a].exec, cls) ||
                strcasecmp(apps[a].name, cls) == 0) {
                snprintf(icon_hold, sizeof icon_hold, "%s", apps[a].icon[0] ? apps[a].icon : cls);
                found = icon_hold;
                break;
            }
        }
        if (!found) {
            snprintf(icon_hold, sizeof icon_hold, "%s", cls);
            found = icon_hold;
        }
    }
    if (hint.res_name) XFree(hint.res_name);
    if (hint.res_class) XFree(hint.res_class);
    return found;
}

static const char *walk_icon(Display *dpy, Window w, int32_t pid) {
    if (window_pid_matches(dpy, w, pid)) {
        const char *icon = icon_from_window(dpy, w);
        if (icon) return icon;
    }
    Window root, parent, *kids = NULL;
    unsigned n = 0;
    if (!XQueryTree(dpy, w, &root, &parent, &kids, &n) || !kids) {
        if (kids) XFree(kids);
        return NULL;
    }
    const char *found = NULL;
    for (unsigned i = 0; i < n && !found; i++) found = walk_icon(dpy, kids[i], pid);
    XFree(kids);
    return found;
}

static const char *icon_for_pid(int32_t pid) {
    Display *dpy = bb_x_display();
    if (dpy) {
        const char *name = walk_icon(dpy, DefaultRootWindow(dpy), pid);
        if (name) return name;
    }
    static char sway_icon[128];
    char cls[128], desk[512];
    if (bb_sway_class_for_pid(pid, cls, (int)sizeof cls) &&
        bb_linux_desktop_for_class(cls, desk, sizeof desk, sway_icon, sizeof sway_icon) && sway_icon[0])
        return sway_icon;
    return NULL;
}

int bb_linux_icon_rgba(int32_t pid, uint8_t *out, int size) {
    bb_linux_apps_init();
    const char *name = icon_for_pid(pid);
    if (name && load_icon_name(name, out, size)) return 0;
    if (load_icon_name("application-x-executable", out, size)) return 0;
    return -1;
}

int bb_linux_icon_named(const char *name, uint8_t *out, int size) {
    if (load_icon_name(name, out, size)) return 0;
    if (name && strcmp(name, "application-x-executable") != 0 &&
        load_icon_name("application-x-executable", out, size)) return 0;
    return -1;
}

int bb_linux_icon_for_desktop(const char *desktop, uint8_t *out, int size) {
    bb_linux_apps_init();
    if (!desktop || !out || size <= 0) return -1;
    for (int i = 0; i < napps; i++) {
        if (strcmp(apps[i].path, desktop) == 0 || strcmp(apps[i].id, desktop) == 0)
            return bb_linux_icon_named(apps[i].icon[0] ? apps[i].icon : "application-x-executable", out, size);
    }
    DeskApp tmp;
    if (read_desktop(desktop, &tmp))
        return bb_linux_icon_named(tmp.icon[0] ? tmp.icon : "application-x-executable", out, size);
    return bb_linux_icon_named(desktop, out, size);
}

static int append_line(uint8_t *buf, uint64_t cap, int at, const char *line) {
    int n = (int)strlen(line);
    if ((uint64_t)at + (uint64_t)n + 1 >= cap) return at;
    memcpy(buf + at, line, (size_t)n);
    return at + n;
}

int bb_linux_installed(uint8_t *buf, uint64_t cap) {
    bb_linux_apps_init();
    if (!buf || cap < 2) return 0;
    int at = 0;
    for (int i = 0; i < napps; i++) {
        char line[768];
        /* Shared UI expects name, path. Path is the desktop file so launch can read Exec=. */
        snprintf(line, sizeof line, "%s\t%s\n", apps[i].name, apps[i].path);
        at = append_line(buf, cap, at, line);
    }
    buf[at] = 0;
    return at;
}

static int desktop_exact(const DeskApp *a, const char *cls) {
    if (strcasecmp(a->name, cls) == 0) return 1;
    if (strcasecmp(a->id, cls) == 0) return 1;
    /* Exec may be "xterm" or "xterm %u". Compare the program name only. */
    char prog[128];
    size_t n = 0;
    while (a->exec[n] && a->exec[n] != ' ' && n + 1 < sizeof prog) { prog[n] = a->exec[n]; n++; }
    prog[n] = 0;
    const char *base = strrchr(prog, '/');
    base = base ? base + 1 : prog;
    return strcasecmp(base, cls) == 0;
}

int bb_linux_desktop_for_class(const char *cls, char *path, size_t cap, char *icon, size_t icap) {
    bb_linux_apps_init();
    if (!cls || !cls[0]) return 0;
    int loose = -1;
    for (int i = 0; i < napps; i++) {
        if (desktop_exact(&apps[i], cls)) {
            if (path && cap) snprintf(path, cap, "%s", apps[i].path);
            if (icon && icap) snprintf(icon, icap, "%s", apps[i].icon);
            return 1;
        }
        if (loose < 0 && (strcasestr(apps[i].id, cls) || strcasestr(apps[i].name, cls))) loose = i;
    }
    if (loose < 0) return 0;
    if (path && cap) snprintf(path, cap, "%s", apps[loose].path);
    if (icon && icap) snprintf(icon, icap, "%s", apps[loose].icon);
    return 1;
}

void bb_linux_overlay_icons(uint8_t *rgba, int w, int h) {
    if (!rgba || w <= 0 || h <= 0) return;
    bb_linux_apps_init();
    /* Match the shared Blood layout so theme icons sit on the app island. */
    double start_half = 62.0, clock_half = 92.0, stats_half = 78.0, tray_half = 54.0;
    double used = 2.0 * (start_half + clock_half + stats_half + tray_half) + 80.0;
    double apps_half = (w - used) / 2.0;
    if (apps_half < 140.0) apps_half = 140.0;
    uint8_t apps_buf[8192];
    int an = bb_apps(apps_buf, sizeof apps_buf);
    int nrun = 0;
    for (int i = 0; i < an; i++) if (apps_buf[i] == '\n') nrun++;
    if (nrun <= 0) return;
    double left = w / 2.0 - apps_half + 24.0;
    double room = apps_half * 2.0 - 48.0;
    double step = 42.0 < room / nrun ? 42.0 : room / nrun;
    int bar_y = bb_x_top() ? 56 : h - 56;
    int idx = 0;
    char *line = (char *)apps_buf;
    while (*line && idx < nrun) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        int pid = atoi(line);
        uint8_t icon[24 * 24 * 4];
        if (bb_linux_icon_rgba(pid, icon, 24) == 0) {
            int cx = (int)(left + step * idx + step / 2.0);
            for (int py = 0; py < 24; py++) for (int px = 0; px < 24; px++) {
                uint8_t *s = icon + (py * 24 + px) * 4;
                if (s[3] < 8) continue;
                int dx = cx - 12 + px, dy = bar_y - 12 + py;
                if (dx < 0 || dy < 0 || dx >= w || dy >= h) continue;
                uint8_t *d = rgba + ((size_t)dy * (size_t)w + (size_t)dx) * 4;
                d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
            }
        }
        idx++;
        if (!nl) break;
        line = nl + 1;
    }
}

int bb_linux_pins_list(uint8_t *buf, uint64_t cap) {
    bb_linux_apps_init();
    if (!buf || cap < 2) return 0;
    int at = 0;
    for (int i = 0; i < npins; i++) {
        DeskApp *a = find_app(pin_ids[i]);
        char line[768];
        if (a) snprintf(line, sizeof line, "%s\t%s\t%s\t%s\n", a->id, a->name, a->icon, a->path);
        else snprintf(line, sizeof line, "%s\t%s\t\t\n", pin_ids[i], pin_ids[i]);
        at = append_line(buf, cap, at, line);
    }
    buf[at] = 0;
    return at;
}

int bb_linux_pin_toggle(const char *id) {
    bb_linux_apps_init();
    if (!id || !id[0]) return -1;
    for (int i = 0; i < npins; i++) {
        if (strcmp(pin_ids[i], id) == 0) {
            memmove(pin_ids[i], pin_ids[i + 1], (size_t)(npins - i - 1) * sizeof pin_ids[0]);
            npins--;
            save_pins();
            return 0;
        }
    }
    if (npins < 64) {
        snprintf(pin_ids[npins++], sizeof pin_ids[0], "%s", id);
        save_pins();
    }
    return 1;
}

int bb_linux_app_count(void) { bb_linux_apps_init(); return napps; }
const char *bb_linux_app_id(int i) { return (i >= 0 && i < napps) ? apps[i].id : ""; }
const char *bb_linux_app_name(int i) { return (i >= 0 && i < napps) ? apps[i].name : ""; }
const char *bb_linux_app_icon(int i) { return (i >= 0 && i < napps) ? apps[i].icon : ""; }
int bb_linux_pin_count(void) { bb_linux_apps_init(); return npins; }
const char *bb_linux_pin_id(int i) { return (i >= 0 && i < npins) ? pin_ids[i] : ""; }
int bb_linux_is_pinned(const char *id) { bb_linux_apps_init(); return pinned(id); }
