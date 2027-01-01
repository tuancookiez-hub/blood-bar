/* Linux marks from the user's icon theme. The shared UI still passes the Windows
   code points; this file maps each one to a freedesktop symbolic name, looks it up
   in the theme, and falls back to the bundled SVGs in unix/native/icons. */
#define _GNU_SOURCE
#include "host.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *icon_of(uint32_t code) {
    switch (code) {
        case 0xEDA2: return "drive-harddisk-symbolic";
        case 0xEEA1: return "computer-symbolic";
        case 0xE950: return "media-memory-symbolic";
        case 0xE715: return "mail-unread-symbolic";
        case 0xE701: return "network-wireless-symbolic";
        case 0xE702: return "bluetooth-active-symbolic";
        case 0xE767: return "audio-volume-high-symbolic";
        case 0xE74F: return "audio-volume-muted-symbolic";
        case 0xE9E9: return "preferences-system-symbolic";
        case 0xE70E: return "pan-up-symbolic";
        case 0xE70D: return "pan-down-symbolic";
        case 0xE76C: return "pan-end-symbolic";
        case 0xE76B: return "pan-start-symbolic";
        case 0xE721: return "system-search-symbolic";
        case 0xE7E8: return "system-shutdown-symbolic";
        case 0xE77B: return "avatar-default-symbolic";
        case 0xE83F: case 0xE850: case 0xE859: case 0xEA93: return "battery-good-symbolic";
        case 0xE706: return "display-brightness-symbolic";
        case 0xE793: return "weather-clear-night-symbolic";
        case 0xE77F: return "edit-paste-symbolic";
        case 0xE713: return "emblem-system-symbolic";
        case 0xE72E: return "changes-prevent-symbolic";
        case 0xEA8F: return "notifications-disabled-symbolic";
        case 0xE916: return "media-record-symbolic";
        case 0xE790: return "applications-graphics-symbolic";
        case 0xEF3C: return "color-select-symbolic";
        case 0xE91B: return "image-x-generic-symbolic";
        case 0xE70F: return "document-edit-symbolic";
        case 0xE777: return "view-refresh-symbolic";
        case 0xF3B1: return "system-log-out-symbolic";
        case 0xE765: return "input-keyboard-symbolic";
        case 0xE71D: return "view-paged-symbolic";
        case 0xE823: return "preferences-system-time-symbolic";
        case 0xEA18: return "security-high-symbolic";
        case 0xE946: return "dialog-information-symbolic";
        case 0xE945: return "utilities-system-monitor-symbolic";
        case 0xE720: return "audio-input-microphone-symbolic";
        case 0xE708: return "weather-clear-night-symbolic";
        case 0xEC15: return "video-display-symbolic";
        case 0xE776: return "preferences-desktop-accessibility-symbolic";
        case 0xEC4A: return "battery-good-charging-symbolic";
        case 0xE712: return "view-more-symbolic";
        case 0xE8D6: return "audio-x-generic-symbolic";
        case 0xE768: return "media-playback-start-symbolic";
        case 0xE892: return "media-skip-backward-symbolic";
        case 0xE893: return "media-skip-forward-symbolic";
        default: return "dialog-question-symbolic";
    }
}

static int readable(const char *path) { return path && path[0] && access(path, R_OK) == 0; }

static int try_named(const char *dir, const char *name, char *out, size_t cap) {
    const char *exts[] = { ".svg", ".png", NULL };
    for (int i = 0; exts[i]; i++) {
        snprintf(out, cap, "%s/%s%s", dir, name, exts[i]);
        if (readable(out)) return 1;
    }
    return 0;
}

static int search_theme_dir(const char *theme_dir, const char *name, char *out, size_t cap) {
    const char *sizes[] = { "symbolic", "16x16", "22x22", "24x24", "32x32", "scalable", "scalable-up-to-32", NULL };
    const char *cats[] = { "status", "devices", "actions", "apps", "places", "categories", "mimetypes", NULL };
    for (int s = 0; sizes[s]; s++) {
        for (int c = 0; cats[c]; c++) {
            char dir[768];
            snprintf(dir, sizeof dir, "%s/%s/%s", theme_dir, sizes[s], cats[c]);
            if (try_named(dir, name, out, cap)) return 1;
            snprintf(dir, sizeof dir, "%s/%s/%s", theme_dir, cats[c], sizes[s]);
            if (try_named(dir, name, out, cap)) return 1;
        }
        char dir[768];
        snprintf(dir, sizeof dir, "%s/%s", theme_dir, sizes[s]);
        if (try_named(dir, name, out, cap)) return 1;
    }
    return try_named(theme_dir, name, out, cap);
}

static void theme_name(char *out, size_t cap) {
    const char *env = getenv("BLOODBAR_ICON_THEME");
    if (env && env[0]) { snprintf(out, cap, "%s", env); return; }
    FILE *p = popen("gsettings get org.gnome.desktop.interface icon-theme 2>/dev/null", "r");
    if (p) {
        char line[128] = {0};
        if (fgets(line, sizeof line, p)) {
            char *a = strchr(line, '\'');
            char *b = a ? strchr(a + 1, '\'') : NULL;
            if (a && b && b > a + 1) {
                *b = 0;
                snprintf(out, cap, "%s", a + 1);
                pclose(p);
                return;
            }
        }
        pclose(p);
    }
    snprintf(out, cap, "Adwaita");
}

static void inherit_of(const char *theme_dir, char *out, size_t cap) {
    out[0] = 0;
    char path[768];
    snprintf(path, sizeof path, "%s/index.theme", theme_dir);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "Inherits=", 9) == 0) {
            char *v = line + 9;
            char *comma = strchr(v, ',');
            if (comma) *comma = 0;
            char *nl = strchr(v, '\n');
            if (nl) *nl = 0;
            snprintf(out, cap, "%s", v);
            break;
        }
    }
    fclose(f);
}

static int find_in_roots(const char *theme, const char *name, char *out, size_t cap) {
    const char *home = getenv("HOME");
    char roots[4][512];
    int n = 0;
    if (home) {
        snprintf(roots[n++], sizeof roots[0], "%s/.icons", home);
        snprintf(roots[n++], sizeof roots[0], "%s/.local/share/icons", home);
    }
    snprintf(roots[n++], sizeof roots[0], "/usr/local/share/icons");
    snprintf(roots[n++], sizeof roots[0], "/usr/share/icons");
    char current[128];
    snprintf(current, sizeof current, "%s", theme);
    for (int depth = 0; depth < 4 && current[0]; depth++) {
        for (int r = 0; r < n; r++) {
            char dir[768];
            snprintf(dir, sizeof dir, "%s/%s", roots[r], current);
            if (search_theme_dir(dir, name, out, cap)) return 1;
        }
        char next[128] = {0};
        for (int r = 0; r < n && !next[0]; r++) {
            char dir[768];
            snprintf(dir, sizeof dir, "%s/%s", roots[r], current);
            inherit_of(dir, next, sizeof next);
        }
        if (!next[0] || strcmp(next, current) == 0) break;
        snprintf(current, sizeof current, "%s", next);
    }
    for (int r = 0; r < n; r++) {
        char dir[768];
        snprintf(dir, sizeof dir, "%s/hicolor", roots[r]);
        if (search_theme_dir(dir, name, out, cap)) return 1;
    }
    return 0;
}

static int find_bundled(const char *name, char *out, size_t cap) {
    char exe[1024] = {0};
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) exe[n] = 0;
    char *slash = strrchr(exe, '/');
    if (slash) slash[1] = 0;
    char beside[1200], up[1200], repo[1200];
    snprintf(beside, sizeof beside, "%snative/icons", exe);
    snprintf(up, sizeof up, "%s../native/icons", exe);
    snprintf(repo, sizeof repo, "%s../unix/native/icons", exe);
    const char *dirs[] = { "native/icons", "unix/native/icons", "icons", beside, up, repo, NULL };
    for (int i = 0; dirs[i]; i++) if (try_named(dirs[i], name, out, cap)) return 1;
    return 0;
}

static int load_icon(const char *path, uint8_t *rgba, int w, int h, int x, int y, int size, uint32_t color) {
    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(path, size, size, TRUE, &err);
    if (!pb) { if (err) g_error_free(err); return 0; }
    int iw = gdk_pixbuf_get_width(pb), ih = gdk_pixbuf_get_height(pb);
    int stride = gdk_pixbuf_get_rowstride(pb);
    int ch = gdk_pixbuf_get_n_channels(pb);
    int has_a = gdk_pixbuf_get_has_alpha(pb);
    const guchar *pix = gdk_pixbuf_get_pixels(pb);
    int ox = x + (size - iw) / 2, oy = y + (size - ih) / 2;
    uint8_t cr = (uint8_t)((color >> 16) & 255), cg = (uint8_t)((color >> 8) & 255), cb = (uint8_t)(color & 255);
    uint8_t ca = (uint8_t)((color >> 24) & 255);
    if (ca == 0) ca = 255;
    for (int py = 0; py < ih; py++) {
        int dy = oy + py;
        if (dy < 0 || dy >= h) continue;
        for (int px = 0; px < iw; px++) {
            int dx = ox + px;
            if (dx < 0 || dx >= w) continue;
            const guchar *s = pix + py * stride + px * ch;
            int cover = has_a ? s[3] : 255;
            if (cover < 8) continue;
            int a = cover * ca / 255;
            uint8_t *d = rgba + ((size_t)dy * (size_t)w + (size_t)dx) * 4;
            int ia = 255 - a;
            d[0] = (uint8_t)((cr * a + d[0] * ia) / 255);
            d[1] = (uint8_t)((cg * a + d[1] * ia) / 255);
            d[2] = (uint8_t)((cb * a + d[2] * ia) / 255);
            d[3] = (uint8_t)(a + d[3] * ia / 255);
        }
    }
    g_object_unref(pb);
    return 1;
}

void bb_sign(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, uint32_t code) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size < 4.0) return;
    const char *name = icon_of(code);
    char theme[128], path[1024];
    theme_name(theme, sizeof theme);
    if (!find_in_roots(theme, name, path, sizeof path) && !find_bundled(name, path, sizeof path)) return;
    load_icon(path, rgba, w, h, (int)x, (int)y, (int)(size + 0.5), color);
}
