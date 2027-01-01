/* Marks from Fluent System Icons, the open icon font closest to Segoe Fluent Icons.
   Segoe code points stay the same as on Windows; this file maps each one to a Fluent glyph. */
#include "host.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

static stbtt_fontinfo font;
static unsigned char *font_bytes;
static int font_ready;

static int try_font(const char *path) {
    if (!path || !path[0]) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return 0; }
    font_bytes = (unsigned char *)malloc((size_t)n);
    if (!font_bytes || fread(font_bytes, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(font_bytes); font_bytes = NULL; return 0; }
    fclose(f);
    if (stbtt_InitFont(&font, font_bytes, stbtt_GetFontOffsetForIndex(font_bytes, 0))) return 1;
    free(font_bytes); font_bytes = NULL;
    return 0;
}

static int load_font(void) {
    if (font_ready) return font_ready > 0;
    char exe[1024];
    char beside[1024], up[1024], repo[1024];
    exe[0] = beside[0] = up[0] = repo[0] = 0;
#ifdef __APPLE__
    uint32_t cap = sizeof exe;
    if (_NSGetExecutablePath(exe, &cap) != 0) exe[0] = 0;
#elif defined(__linux__)
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) exe[n] = 0; else exe[0] = 0;
#endif
    char *slash = strrchr(exe, '/');
    if (slash) {
        slash[1] = 0;
        snprintf(beside, sizeof beside, "%snative/fonts/FluentSystemIcons-Regular.ttf", exe);
        snprintf(up, sizeof up, "%s../native/fonts/FluentSystemIcons-Regular.ttf", exe);
        snprintf(repo, sizeof repo, "%s../unix/native/fonts/FluentSystemIcons-Regular.ttf", exe);
    }
    const char *tries[] = {
        "native/fonts/FluentSystemIcons-Regular.ttf",
        "unix/native/fonts/FluentSystemIcons-Regular.ttf",
        "fonts/FluentSystemIcons-Regular.ttf",
        beside, up, repo,
        NULL
    };
    for (int i = 0; tries[i]; i++) {
        if (try_font(tries[i])) { font_ready = 1; return 1; }
    }
    font_ready = -1;
    return 0;
}

static int fluent_of(uint32_t code) {
    switch (code) {
        case 0xEDA2: return 0xE6E3; /* HardDrive */
        case 0xEEA1: return 0xE4AC; /* DeveloperBoard */
        case 0xE950: return 0xE9F3; /* Ram */
        case 0xE715: return 0xF506; /* Mail */
        case 0xE701: return 0xF8AC; /* Wifi1; Wifi4 in this font is a broken glyph */
        case 0xE702: return 0xF1DE; /* Bluetooth */
        case 0xE767: return 0xEB42; /* Speaker2 */
        case 0xE74F: return 0xEB4A; /* SpeakerMute */
        case 0xE9E9: return 0xF587; /* Options */
        case 0xE70E: return 0xF2B6; /* ChevronUp */
        case 0xE70D: return 0xF2A3; /* ChevronDown */
        case 0xE76C: return 0xF2B0; /* ChevronRight */
        case 0xE76B: return 0xF2AA; /* ChevronLeft */
        case 0xE721: return 0xF68F; /* Search */
        case 0xE7E8: return 0xF60E; /* Power */
        case 0xE77B: return 0xE928; /* PersonCircle */
        case 0xE83F: case 0xE850: case 0xE859: case 0xEA93: return 0xE143; /* Battery10 */
        case 0xE706: return 0xF8A1; /* WeatherSunny */
        case 0xE793: return 0xE452; /* DarkTheme */
        case 0xE77F: return 0xF2C9; /* Clipboard */
        case 0xE713: return 0xF6A9; /* Settings */
        case 0xE72E: return 0xE78F; /* LockClosed */
        case 0xEA8F: return 0xF118; /* AlertOff */
        case 0xE916: return 0xF781; /* Target, Focus */
        case 0xE790: case 0xEF3C: return 0xE5FD; /* Eyedropper */
        case 0xE91B: return 0xF488; /* Image */
        case 0xE70F: return 0xF3DD; /* Edit */
        case 0xE777: return 0xF13D; /* ArrowClockwise */
        case 0xF3B1: return 0xEAFA; /* SignOut */
        case 0xE765: return 0xF4B8; /* Keyboard */
        case 0xE71D: return 0xE8AC; /* PanelBottom */
        case 0xE823: return 0xF2DD; /* Clock */
        case 0xEA18: return 0xF6BE; /* Shield */
        case 0xE946: return 0xF4A3; /* Info */
        case 0xE945: return 0xF4C7; /* Gauge */
        case 0xE720: return 0xE7F9; /* Mic */
        case 0xE708: return 0xF87D; /* WeatherMoon, Night light and Sleep */
        case 0xEC15: return 0xF26C; /* Cast */
        case 0xE776: return 0xF103; /* Accessibility */
        case 0xEC4A: return 0xE618; /* Flash, Power plan */
        case 0xE712: return 0xE824; /* MoreHorizontal */
        case 0xE768: return 0xF605; /* Play */
        case 0xE892: return 0xF628; /* Previous */
        case 0xE893: return 0xF569; /* Next */
        default: return 0xF4A3;
    }
}

static void put_px(uint8_t *rgba, int w, int h, int x, int y, uint32_t color, int cover) {
    if (x < 0 || y < 0 || x >= w || y >= h || cover <= 0) return;
    uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
    int a = (int)(((color >> 24) & 255) * cover / 255);
    int r = (int)((color >> 16) & 255), g = (int)((color >> 8) & 255), b = (int)(color & 255);
    int ia = 255 - a;
    p[0] = (uint8_t)((r * a + p[0] * ia) / 255);
    p[1] = (uint8_t)((g * a + p[1] * ia) / 255);
    p[2] = (uint8_t)((b * a + p[2] * ia) / 255);
    p[3] = (uint8_t)(a + p[3] * ia / 255);
}

void bb_sign(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, uint32_t code) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size < 4.0) return;
    if (!load_font()) return;
    int cp = fluent_of(code);
    float scale = stbtt_ScaleForMappingEmToPixels(&font, (float)(size * 1.15));
    int x0, y0, x1, y1;
    stbtt_GetCodepointBitmapBox(&font, cp, scale, scale, &x0, &y0, &x1, &y1);
    int gw = x1 - x0, gh = y1 - y0;
    if (gw <= 0 || gh <= 0 || gw > 256 || gh > 256) return;
    unsigned char *bmp = (unsigned char *)malloc((size_t)gw * (size_t)gh);
    if (!bmp) return;
    stbtt_MakeCodepointBitmap(&font, bmp, gw, gh, gw, scale, scale, cp);
    int dx = (int)(x + (size - gw) * 0.5);
    int dy = (int)(y + (size - gh) * 0.5);
    for (int row = 0; row < gh; row++) {
        for (int col = 0; col < gw; col++) put_px(rgba, w, h, dx + col, dy + row, color, bmp[row * gw + col]);
    }
    free(bmp);
}

#if !defined(__APPLE__) && !defined(__linux__)
static float cover_round(double px, double py, double x, double y, double bw, double bh, double round) {
    double r = round;
    if (r > bw * 0.5) r = bw * 0.5;
    if (r > bh * 0.5) r = bh * 0.5;
    double cx = px < x + r ? x + r : (px > x + bw - r ? x + bw - r : px);
    double cy = py < y + r ? y + r : (py > y + bh - r ? y + bh - r : py);
    double dx = px - cx, dy = py - cy;
    double d = sqrt(dx * dx + dy * dy) - r;
    if (px < x || py < y || px > x + bw || py > y + bh) {
        if (d > 0.6) return 0.f;
    }
    if (d <= -0.6) return 1.f;
    if (d >= 0.6) return 0.f;
    return (float)(0.5 - d / 1.2);
}

void bb_block(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double round, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    int x0 = (int)floor(x) - 1, y0 = (int)floor(y) - 1;
    int x1 = (int)ceil(x + bw) + 1, y1 = (int)ceil(y + bh) + 1;
    for (int py = y0; py <= y1; py++) {
        for (int px = x0; px <= x1; px++) {
            float c = cover_round(px + 0.5, py + 0.5, x, y, bw, bh, round);
            if (c > 0.f) put_px(rgba, w, h, px, py, color, (int)(c * 255.f));
        }
    }
}

void bb_line(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x0, double y0, double x1, double y1, double thick, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    double dx = x1 - x0, dy = y1 - y0;
    double len = sqrt(dx * dx + dy * dy);
    int steps = (int)(len * 2.0) + 1;
    double rad = thick * 0.5;
    for (int i = 0; i <= steps; i++) {
        double t = steps ? (double)i / steps : 0.0;
        double cx = x0 + dx * t, cy = y0 + dy * t;
        int xa = (int)floor(cx - rad) - 1, ya = (int)floor(cy - rad) - 1;
        int xb = (int)ceil(cx + rad) + 1, yb = (int)ceil(cy + rad) + 1;
        for (int py = ya; py <= yb; py++) {
            for (int px = xa; px <= xb; px++) {
                double d = sqrt((px + 0.5 - cx) * (px + 0.5 - cx) + (py + 0.5 - cy) * (py + 0.5 - cy)) - rad;
                float c = d <= -0.5 ? 1.f : (d >= 0.5 ? 0.f : (float)(0.5 - d));
                if (c > 0.f) put_px(rgba, w, h, px, py, color, (int)(c * 255.f));
            }
        }
    }
}
#endif
