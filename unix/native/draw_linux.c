/* Linux 2D marks for the shared unix UI. Same shapes as the macOS host:
   rounded blocks, thick lines, the Windows bar glyphs, and theme icons. */
#include "host.h"
#include "linux_priv.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

static void blend(uint8_t *rgba, int w, int h, int x, int y, uint32_t color, float cover) {
    if (!rgba || cover <= 0.f || x < 0 || y < 0 || x >= w || y >= h) return;
    uint8_t ca = (uint8_t)(color >> 24);
    if (ca == 0) ca = 255;
    float t = (ca / 255.f) * clampf(cover, 0.f, 1.f);
    if (t <= 0.f) return;
    uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
    float ia = 1.f - t;
    p[0] = (uint8_t)(((color >> 16) & 255) * t + p[0] * ia);
    p[1] = (uint8_t)(((color >> 8) & 255) * t + p[1] * ia);
    p[2] = (uint8_t)((color & 255) * t + p[2] * ia);
    p[3] = (uint8_t)fminf(255.f, t * 255.f + p[3] * ia);
}

static float box_sdf(float px, float py, float x, float y, float bw, float bh, float round) {
    float hx = bw * 0.5f, hy = bh * 0.5f;
    float cx = x + hx, cy = y + hy;
    float r = fminf(round, fminf(hx, hy));
    float qx = fabsf(px - cx) - hx + r;
    float qy = fabsf(py - cy) - hy + r;
    float ox = fmaxf(qx, 0.f), oy = fmaxf(qy, 0.f);
    return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.f) - r;
}

void bb_block(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double round, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || bw <= 0.0 || bh <= 0.0) return;
    int x0 = (int)floor(x) - 1, y0 = (int)floor(y) - 1;
    int x1 = (int)ceil(x + bw) + 1, y1 = (int)ceil(y + bh) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > w) x1 = w;
    if (y1 > h) y1 = h;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            float d = box_sdf((float)px + 0.5f, (float)py + 0.5f, (float)x, (float)y, (float)bw, (float)bh, (float)round);
            blend(rgba, w, h, px, py, color, 0.5f - d);
        }
    }
}

void bb_line(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x0, double y0, double x1, double y1, double thick, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    float rad = (float)fmax(thick, 0.6) * 0.5f;
    int xa = (int)floor(fmin(x0, x1) - rad) - 1, ya = (int)floor(fmin(y0, y1) - rad) - 1;
    int xb = (int)ceil(fmax(x0, x1) + rad) + 1, yb = (int)ceil(fmax(y0, y1) + rad) + 1;
    if (xa < 0) xa = 0;
    if (ya < 0) ya = 0;
    if (xb > w) xb = w;
    if (yb > h) yb = h;
    float dx = (float)(x1 - x0), dy = (float)(y1 - y0);
    float len2 = dx * dx + dy * dy;
    for (int py = ya; py < yb; py++) {
        for (int px = xa; px < xb; px++) {
            float qx = (float)px + 0.5f - (float)x0, qy = (float)py + 0.5f - (float)y0;
            float t = len2 > 1e-6f ? clampf((qx * dx + qy * dy) / len2, 0.f, 1.f) : 0.f;
            float ex = qx - dx * t, ey = qy - dy * t;
            float d = sqrtf(ex * ex + ey * ey) - rad;
            blend(rgba, w, h, px, py, color, 0.5f - d);
        }
    }
}

static void stroke_box(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double round, double thick, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    int x0 = (int)floor(x) - 2, y0 = (int)floor(y) - 2;
    int x1 = (int)ceil(x + bw) + 2, y1 = (int)ceil(y + bh) + 2;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > w) x1 = w;
    if (y1 > h) y1 = h;
    float rad = (float)thick * 0.5f;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            float d = fabsf(box_sdf((float)px + 0.5f, (float)py + 0.5f, (float)x, (float)y, (float)bw, (float)bh, (float)round)) - rad;
            blend(rgba, w, h, px, py, color, 0.5f - d);
        }
    }
}

static void fill_oval(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, uint32_t color) {
    bb_block(rgba, rn, w, h, x, y, bw, bh, fmin(bw, bh) * 0.5, color);
}

static void stroke_oval(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double thick, uint32_t color) {
    stroke_box(rgba, rn, w, h, x, y, bw, bh, fmin(bw, bh) * 0.5, thick, color);
}

static void arc(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double cx, double cy, double radius, double a0, double a1, double thick, uint32_t color) {
    int steps = (int)fmax(8.0, fabs(a1 - a0) * radius / 4.0);
    double prevx = cx + cos(a0) * radius, prevy = cy + sin(a0) * radius;
    for (int i = 1; i <= steps; i++) {
        double a = a0 + (a1 - a0) * i / steps;
        double x = cx + cos(a) * radius, y = cy + sin(a) * radius;
        bb_line(rgba, rn, w, h, prevx, prevy, x, y, thick, color);
        prevx = x; prevy = y;
    }
}

void bb_mark(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, int32_t kind) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size <= 0.0) return;
    if (kind == 1) { /* disk */
        stroke_box(rgba, rn, w, h, x + size * 0.12, y + size * 0.22, size * 0.76, size * 0.56, 2.0, 1.3, color);
        bb_block(rgba, rn, w, h, x + size * 0.28, y + size * 0.44, size * 0.18, size * 0.18, 1.0, color);
    } else if (kind == 2) { /* cpu */
        stroke_box(rgba, rn, w, h, x + size * 0.22, y + size * 0.22, size * 0.56, size * 0.56, 1.5, 1.3, color);
        for (int i = 0; i < 3; i++) {
            double o = size * (0.32 + i * 0.18);
            bb_block(rgba, rn, w, h, x + o, y + size * 0.08, size * 0.08, size * 0.14, 0.4, color);
            bb_block(rgba, rn, w, h, x + o, y + size * 0.78, size * 0.08, size * 0.14, 0.4, color);
        }
    } else if (kind == 3) { /* battery */
        stroke_box(rgba, rn, w, h, x, y + size * 0.28, size * 0.78, size * 0.44, 2.0, 1.3, color);
        bb_block(rgba, rn, w, h, x + size * 0.80, y + size * 0.40, size * 0.12, size * 0.20, 0.6, color);
        bb_block(rgba, rn, w, h, x + size * 0.08, y + size * 0.36, size * 0.50, size * 0.28, 0.8, color);
    } else if (kind == 4) { /* mail */
        stroke_box(rgba, rn, w, h, x + 1.0, y + size * 0.28, size - 2.0, size * 0.48, 0.6, 1.2, color);
        bb_line(rgba, rn, w, h, x + 1.0, y + size * 0.28, x + size / 2.0, y + size * 0.52, 1.2, color);
        bb_line(rgba, rn, w, h, x + size / 2.0, y + size * 0.52, x + size - 1.0, y + size * 0.28, 1.2, color);
    } else if (kind == 5) { /* wifi */
        for (int i = 1; i <= 3; i++) {
            arc(rgba, rn, w, h, x + size / 2.0, y + size * 0.72, size * 0.16 * i, 220.0 * 3.14159265 / 180.0, 320.0 * 3.14159265 / 180.0, 1.4, color);
        }
        fill_oval(rgba, rn, w, h, x + size / 2.0 - 1.2, y + size * 0.72 - 1.2, 2.4, 2.4, color);
    } else if (kind == 6) { /* speaker */
        bb_block(rgba, rn, w, h, x + size * 0.18, y + size * 0.38, size * 0.20, size * 0.24, 0.6, color);
        bb_line(rgba, rn, w, h, x + size * 0.38, y + size * 0.38, x + size * 0.58, y + size * 0.22, 1.4, color);
        bb_line(rgba, rn, w, h, x + size * 0.58, y + size * 0.22, x + size * 0.58, y + size * 0.78, 1.4, color);
        bb_line(rgba, rn, w, h, x + size * 0.58, y + size * 0.78, x + size * 0.38, y + size * 0.62, 1.4, color);
        bb_line(rgba, rn, w, h, x + size * 0.38, y + size * 0.62, x + size * 0.38, y + size * 0.38, 1.4, color);
        arc(rgba, rn, w, h, x + size * 0.58, y + size * 0.50, size * 0.16, -0.7, 0.7, 1.3, color);
        arc(rgba, rn, w, h, x + size * 0.58, y + size * 0.50, size * 0.28, -0.7, 0.7, 1.3, color);
    } else if (kind == 7) { /* sliders */
        for (int i = 0; i < 3; i++) {
            double yy = y + size * (0.28 + i * 0.22);
            bb_block(rgba, rn, w, h, x + size * 0.15, yy, size * 0.70, 1.4, 0.6, color);
            bb_block(rgba, rn, w, h, x + size * (0.28 + i * 0.16), yy - 2.2, 3.2, 6.0, 1.0, color);
        }
    } else if (kind == 8) { /* chevron up */
        bb_line(rgba, rn, w, h, x + size * 0.28, y + size * 0.58, x + size * 0.50, y + size * 0.36, 1.6, color);
        bb_line(rgba, rn, w, h, x + size * 0.50, y + size * 0.36, x + size * 0.72, y + size * 0.58, 1.6, color);
    } else if (kind == 9) { /* search */
        stroke_oval(rgba, rn, w, h, x + size * 0.18, y + size * 0.18, size * 0.46, size * 0.46, 1.4, color);
        bb_line(rgba, rn, w, h, x + size * 0.58, y + size * 0.58, x + size * 0.82, y + size * 0.82, 1.6, color);
    } else if (kind == 10) { /* power */
        /* Gap at the top, stem down from the top, same mark as the macOS host. */
        arc(rgba, rn, w, h, x + size / 2.0, y + size * 0.54, size * 0.32, 200.0 * 3.14159265 / 180.0, 520.0 * 3.14159265 / 180.0, 1.6, color);
        bb_line(rgba, rn, w, h, x + size * 0.50, y + size * 0.12, x + size * 0.50, y + size * 0.48, 1.6, color);
    } else if (kind == 11) { /* Blood Bar drop, same outline and drips as the macOS mark */
        /* macOS draws this in a y-up bitmap. Linux y grows downward, so the tip sits at the small y. */
        double px[48], py[48];
        int n = 0;
        double cx = x + size * 0.50;
        double tip = y + size * 0.04;
        double bot = y + size * 0.70;
        double left = x + size * 0.16;
        double right = x + size * 0.84;
        double mid = y + size * 0.48;
        /* Sample the same four cubics as gpu.m, flipped into Linux coordinates. */
        struct { double x0,y0,x1,y1,x2,y2,x3,y3; } curves[4] = {
            { cx, tip, cx, y + size * 0.22, left, y + size * 0.32, left, mid },
            { left, mid, left, y + size * 0.64, x + size * 0.32, bot, cx, bot },
            { cx, bot, x + size * 0.68, bot, right, y + size * 0.64, right, mid },
            { right, mid, right, y + size * 0.32, cx, y + size * 0.22, cx, tip },
        };
        for (int c = 0; c < 4; c++) {
            for (int s = 0; s < 12; s++) {
                double t = s / 12.0, u = 1.0 - t;
                double bx = u*u*u*curves[c].x0 + 3*u*u*t*curves[c].x1 + 3*u*t*t*curves[c].x2 + t*t*t*curves[c].x3;
                double by = u*u*u*curves[c].y0 + 3*u*u*t*curves[c].y1 + 3*u*t*t*curves[c].y2 + t*t*t*curves[c].y3;
                if (n < 48) { px[n] = bx; py[n] = by; n++; }
            }
        }
        int x0 = (int)floor(x) - 1, y0 = (int)floor(y) - 1;
        int x1 = (int)ceil(x + size) + 1, y1 = (int)ceil(y + size) + 1;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > w) x1 = w;
        if (y1 > h) y1 = h;
        for (int iy = y0; iy < y1; iy++) {
            for (int ix = x0; ix < x1; ix++) {
                double qx = ix + 0.5, qy = iy + 0.5;
                int inside = 0;
                for (int i = 0, j = n - 1; i < n; j = i++) {
                    if (((py[i] > qy) != (py[j] > qy)) &&
                        (qx < (px[j] - px[i]) * (qy - py[i]) / (py[j] - py[i] + 1e-9) + px[i]))
                        inside = !inside;
                }
                if (inside) blend(rgba, w, h, ix, iy, color, 1.f);
            }
        }
        /* Same three drips as the macOS mark: long, short, medium. */
        bb_block(rgba, rn, w, h, x + size * 0.14, y + size * 0.66, size * 0.12, size * 0.34, size * 0.06, color);
        bb_block(rgba, rn, w, h, x + size * 0.34, y + size * 0.68, size * 0.09, size * 0.24, size * 0.045, color);
        bb_block(rgba, rn, w, h, x + size * 0.72, y + size * 0.68, size * 0.11, size * 0.28, size * 0.055, color);
    }
}

static void blit_icon(uint8_t *rgba, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, const uint8_t *icon) {
    for (int py = 0; py < size; py++) {
        int dy = y + py;
        if (dy < 0 || dy >= h) continue;
        for (int px = 0; px < size; px++) {
            int dx = x + px;
            if (dx < 0 || dx >= w) continue;
            const uint8_t *s = icon + ((size_t)py * (size_t)size + (size_t)px) * 4;
            if (s[3] < 8) continue;
            uint32_t c = ((uint32_t)s[3] << 24) | ((uint32_t)s[0] << 16) | ((uint32_t)s[1] << 8) | s[2];
            blend(rgba, w, h, dx, dy, c, 1.f);
        }
    }
}

void bb_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t pid, uint32_t tint) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size <= 0) return;
    uint8_t *icon = malloc((size_t)size * (size_t)size * 4);
    if (!icon) return;
    if (bb_linux_icon_rgba(pid, icon, size) == 0) blit_icon(rgba, w, h, x, y, size, icon);
    else if (bb_linux_icon_named("application-x-executable", icon, size) == 0) blit_icon(rgba, w, h, x, y, size, icon);
    else {
        /* Last resort: a simple app tile, never a blank square. */
        bb_block(rgba, rn, w, h, x + 2, y + 2, size - 4, size - 4, 5.0, tint ? tint : 0xffc8262cu);
        bb_block(rgba, rn, w, h, x + size * 0.28, y + size * 0.30, size * 0.44, size * 0.40, 2.0, 0xfff3e6d8u);
    }
    free(icon);
}

void bb_icon_file(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, const uint8_t *path, uint64_t n) {
    if (!rgba || !path || rn < (uint64_t)w * (uint64_t)h * 4 || size <= 0 || n >= 1024) return;
    char name[1024];
    memcpy(name, path, n);
    name[n] = 0;
    uint8_t *icon = malloc((size_t)size * (size_t)size * 4);
    if (!icon) return;
    if (bb_linux_icon_for_desktop(name, icon, size) == 0) blit_icon(rgba, w, h, x, y, size, icon);
    else if (bb_linux_icon_named("application-x-executable", icon, size) == 0) blit_icon(rgba, w, h, x, y, size, icon);
    else {
        bb_block(rgba, rn, w, h, x + 2, y + 2, size - 4, size - 4, 6.0, 0xff8a3030u);
        bb_block(rgba, rn, w, h, x + size * 0.28, y + size * 0.30, size * 0.44, size * 0.40, 2.0, 0xfff3e6d8u);
    }
    free(icon);
}

void bb_tray_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t id) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size <= 0) return;
    uint8_t *icon = malloc((size_t)size * (size_t)size * 4);
    if (!icon) return;
    if (bb_linux_tray_icon(id, icon, size) == 0) blit_icon(rgba, w, h, x, y, size, icon);
    else if (bb_linux_icon_named("application-x-executable", icon, size) == 0) blit_icon(rgba, w, h, x, y, size, icon);
    else {
        bb_block(rgba, rn, w, h, x + 2, y + 2, size - 4, size - 4, 4.0, 0xff8a3030u);
        bb_block(rgba, rn, w, h, x + size * 0.28, y + size * 0.30, size * 0.44, size * 0.40, 2.0, 0xfff3e6d8u);
    }
    free(icon);
}
