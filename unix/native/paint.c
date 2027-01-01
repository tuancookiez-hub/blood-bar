/* Software picture of the liquid bar. Same idea as src/liquid/blood.hlsl: one distance field, wet red, a lamp above. */
#include "host.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float smooth(float a, float b, float x) {
    float t = clampf((x - a) / (b - a + 1e-6f), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

static float box_sdf(float px, float py, float cx, float cy, float hx, float hy, float r) {
    r = fminf(r, fminf(hx, hy));
    float qx = fabsf(px - cx) - hx + r;
    float qy = fabsf(py - cy) - hy + r;
    float ox = fmaxf(qx, 0.f), oy = fmaxf(qy, 0.f);
    return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.f) - r;
}

static float join_sdf(float a, float b, float k) {
    float h = fmaxf(k - fabsf(a - b), 0.f) / fmaxf(k, 0.001f);
    return fminf(a, b) - h * h * k * 0.25f;
}

static float strand_sdf(float px, float py, float ax, float ay, float bx, float by, float ra, float rb) {
    float dx = bx - ax, dy = by - ay;
    float h = clampf(((px - ax) * dx + (py - ay) * dy) / fmaxf(dx * dx + dy * dy, 0.001f), 0.f, 1.f);
    float qx = px - ax - dx * h, qy = py - ay - dy * h;
    return sqrtf(qx * qx + qy * qy) - lerpf(ra, rb, h);
}

/* g layout:
   0 y of the bar, 1 round, 2 goo, 3 clot, 4 film, 5 nblobs
   6 ax, 7 ay, 8 ar, 9 fx
   10 foot, 11 tipx, 12 tipy, 13 dentx, 14 dent, 15 pulled
   16 beatx, 17 beatt, 18 beat
   then blobs: x, half, deep
*/
static float field(float px, float py, const float *g) {
    float y = g[0], round = g[1], goo = g[2], film = g[4];
    int n = (int)g[5];
    float d = 1e5f;
    for (int i = 0; i < n && i < 10; i++) {
        float bx = g[19 + i * 3], half = g[20 + i * 3], deep = g[21 + i * 3];
        if (half < 1.f) continue;
        d = fminf(d, box_sdf(px, py, bx, y, half, deep, round));
    }
    float ax = g[6], ay = g[7], ar = g[8], fx = g[9];
    if (film > 0.05f) {
        float along = fmaxf(fminf(ax, fx) - px, px - fmaxf(ax, fx));
        d -= film * smooth(34.f, -10.f, along) * (d < 12.f ? 1.f : 0.f);
    }
    if (ar > -20.f) d = join_sdf(d, sqrtf((px - ax) * (px - ax) + (py - ay) * (py - ay)) - ar, goo);
    if (g[15] > 0.5f && g[12] < y - 18.f) {
        float top = y - 24.f;
        d = join_sdf(d, strand_sdf(px, py, g[10], top + 8.f, g[11], g[12], 14.f, 5.f), 16.f);
    }
    if (fabsf(g[14]) > 0.05f) d += g[14] * expf(-powf((px - g[13]) / 52.f, 2.f));
    if (g[18] > 0.f) {
        float t = g[17], w = fabsf(px - g[16]) - t * 950.f;
        if (t > 0.f) d -= 3.6f * g[18] * expf(-w * w / 5200.f) * expf(-t * 2.6f);
    }
    return d;
}

int bb_paint_gpu(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, const float *g, uint64_t gn);

/* Island `i` in the 324-float shader layout. Same places as Goo.numbers. */
static int blob_at(int i) {
    if (i < 7) return 8 + i * 4;
    if (i == 7) return 92;
    if (i == 8) return 100;
    return 248;
}

/* The software field still reads the older, shorter layout. Translate when the GPU path is unavailable. */
static void from_shader(const float *g, float *s) {
    memset(s, 0, 64 * sizeof(float));
    s[0] = g[9];
    s[1] = g[77] > 1.f ? g[77] : 14.f;
    s[2] = g[3];
    s[3] = g[6];
    s[4] = g[7];
    s[5] = 10.f;
    s[6] = g[40]; s[7] = g[41]; s[8] = g[42]; s[9] = g[44];
    s[10] = g[60]; s[11] = g[62]; s[12] = g[63];
    s[13] = g[65]; s[14] = g[66]; s[15] = g[67];
    s[16] = g[52]; s[17] = g[53]; s[18] = g[54];
    for (int i = 0; i < 10; i++) {
        int at = blob_at(i);
        s[19 + i * 3] = g[at];
        s[20 + i * 3] = g[at + 2];
        s[21 + i * 3] = g[at + 3];
    }
}

void bb_paint(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, const float *g, uint64_t gn) {
    if (gn >= 324 && bb_paint_gpu(rgba, rn, w, h, g, gn) == 0) return;
    if (!rgba || !g || gn < 19 || w <= 0 || h <= 0) return;
    if (rn < (uint64_t)w * (uint64_t)h * 4) return;
    const float *shader = gn >= 324 ? g : NULL;
    float translated[64];
    if (shader) {
        from_shader(shader, translated);
        g = translated;
        gn = 49;
    }
    memset(rgba, 0, (size_t)w * (size_t)h * 4);
    float dry = g[3];
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float px = (float)x + 0.5f, py = (float)y + 0.5f;
            float d = field(px, py, g);
            /* The software field used to drop the open panel, so letters sat on the wallpaper. */
            if (shader && shader[5] > 0.04f && shader[38] > 2.f && shader[39] > 2.f) {
                float pd = box_sdf(px, py, shader[36], shader[37], shader[38], shader[39], 18.f);
                d = join_sdf(d, pd, 16.f);
            }
            if (d > 28.f) continue;
            float dx = field(px + 0.7f, py, g) - field(px - 0.7f, py, g);
            float dy = field(px, py + 0.7f, g) - field(px, py - 0.7f, g);
            float gl = sqrtf(dx * dx + dy * dy);
            if (gl < 1e-4f) gl = 1.f;
            dx /= gl; dy /= gl;
            float t = fmaxf(-d, 0.f), u = 1.f - fminf(t / 14.f, 1.f);
            float nz = sqrtf(fmaxf(1.f - u * u, 0.03f));
            float nx = dx * u, ny = dy * u;
            float near = expf(-powf((px - g[6]) / 150.f, 2.f)) * clampf(g[8] / 24.f + 0.6f, 0.f, 1.f);
            float dried = dry * (1.f - near);
            float r = lerpf(0.105f, 0.235f, smooth(0.f, 11.f, t));
            float gg = lerpf(0.001f, 0.004f, smooth(0.f, 11.f, t));
            float b = lerpf(0.004f, 0.012f, smooth(0.f, 11.f, t));
            r += 0.07f * clampf(dy, 0.f, 1.f) * u;
            r += 0.10f * near * clampf(g[8] / 24.f, 0.f, 1.f);
            r = lerpf(r, 0.105f, dried * 0.85f);
            gg = lerpf(gg, 0.012f, dried * 0.85f);
            b = lerpf(b, 0.011f, dried * 0.85f);
            float lx = -0.12f, ly = -0.72f, lz = 0.9f;
            float ll = sqrtf(lx * lx + ly * ly + lz * lz);
            float s = fmaxf((nx * lx + ny * ly + nz * lz) / ll, 0.f);
            float spec = powf(s, 80.f) * lerpf(0.80f, 0.04f, dried);
            r += spec; gg += spec * 0.86f; b += spec * 0.84f;
            float fill = powf(fmaxf((nx * 0.36f + ny * 0.80f + nz * 0.45f) / 1.0f, 0.f), 8.f);
            r += 0.42f * fill * 0.22f; gg += 0.03f * fill * 0.22f; b += 0.05f * fill * 0.22f;
            float m = clampf(0.5f - d, 0.f, 1.f);
            float shade = 0.42f * expf(-fmaxf(d, 0.f) / 9.f);
            float solid = 0.985f;
            float a = lerpf(shade, solid, m);
            uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
            p[0] = (uint8_t)(clampf(r, 0.f, 1.f) * solid * m * 255.f);
            p[1] = (uint8_t)(clampf(gg, 0.f, 1.f) * solid * m * 255.f);
            p[2] = (uint8_t)(clampf(b, 0.f, 1.f) * solid * m * 255.f);
            p[3] = (uint8_t)(clampf(a, 0.f, 1.f) * 255.f);
        }
    }
}

/* 5x7 ASCII, bit 4 is the left pixel. */
static const uint8_t FONT[96][7] = {
    {0,0,0,0,0,0,0},{4,4,4,4,0,4,0},{10,10,0,0,0,0,0},{10,31,10,31,10,0,0},
    {4,15,20,14,5,30,4},{24,25,2,4,8,19,3},{8,20,8,21,18,13,0},{4,4,0,0,0,0,0},
    {2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,10,4,31,4,10,0},{0,4,4,31,4,4,0},
    {0,0,0,0,4,4,8},{0,0,0,31,0,0,0},{0,0,0,0,0,4,0},{1,2,4,8,16,0,0},
    {14,17,19,21,25,14,0},{4,12,4,4,4,14,0},{14,17,1,6,8,31,0},{14,17,1,6,1,17,14},
    {2,6,10,18,31,2,0},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,0},
    {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{0,4,0,0,4,0,0},{0,4,0,0,4,4,8},
    {2,4,8,16,8,4,2},{0,0,31,0,31,0,0},{8,4,2,1,2,4,8},{14,17,1,2,4,0,4},
    {14,17,23,21,23,16,14},{14,17,17,31,17,17,0},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,14},
    {17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{1,1,1,1,17,17,14},{17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{14,17,16,14,1,17,14},
    {31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},{14,8,8,8,8,8,14},
    {16,8,4,2,1,0,0},{14,2,2,2,2,2,14},{4,10,17,0,0,0,0},{0,0,0,0,0,0,31},
    {8,4,0,0,0,0,0},{0,0,14,1,15,17,15},{16,16,30,17,17,17,30},{0,0,14,17,16,17,14},
    {1,1,15,17,17,17,15},{0,0,14,17,31,16,14},{6,8,8,30,8,8,8},{0,0,15,17,15,1,14},
    {16,16,30,17,17,17,17},{4,0,12,4,4,4,14},{2,0,6,2,2,18,12},{16,16,18,20,24,20,18},
    {12,4,4,4,4,4,14},{0,0,26,21,21,21,21},{0,0,30,17,17,17,17},{0,0,14,17,17,17,14},
    {0,0,30,17,30,16,16},{0,0,15,17,15,1,1},{0,0,22,25,16,16,16},{0,0,15,16,14,1,30},
    {8,8,30,8,8,8,6},{0,0,17,17,17,17,15},{0,0,17,17,17,10,4},{0,0,17,17,21,21,10},
    {0,0,17,10,4,10,17},{0,0,17,17,15,1,14},{0,0,31,2,4,8,31},{2,4,4,8,4,4,2},
    {4,4,4,4,4,4,4},{8,4,4,2,4,4,8},{0,0,8,21,2,0,0},{0,0,0,0,0,0,0}
};

static void put(uint8_t *rgba, int w, int h, int x, int y, uint32_t c) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
    uint8_t a = (uint8_t)(c >> 24), r = (uint8_t)(c >> 16), g = (uint8_t)(c >> 8), b = (uint8_t)c;
    if (a == 255) { p[0] = r; p[1] = g; p[2] = b; p[3] = 255; return; }
    float t = a / 255.f, ia = 1.f - t;
    p[0] = (uint8_t)(r * t + p[0] * ia);
    p[1] = (uint8_t)(g * t + p[1] * ia);
    p[2] = (uint8_t)(b * t + p[2] * ia);
    p[3] = (uint8_t)fminf(255.f, a + p[3] * ia);
}

#if !defined(__APPLE__) && !defined(__linux__)
void bb_text(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, const uint8_t *s, uint64_t n, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    int cx = x;
    for (uint64_t i = 0; i < n && s[i]; i++) {
        unsigned ch = s[i];
        if (ch < 32 || ch > 127) ch = '?';
        const uint8_t *g = FONT[ch - 32];
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (g[row] & (1 << (4 - col))) {
                    put(rgba, w, h, cx + col, y + row, color);
                    put(rgba, w, h, cx + col + 1, y + row, color);
                }
            }
        }
        cx += 8;
    }
}

int bb_text_width(const uint8_t *s, uint64_t n) {
    int w = 0;
    for (uint64_t i = 0; i < n && s[i]; i++) w += 8;
    return w;
}

void bb_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t pid, uint32_t tint) {
    (void)pid;
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    int r = size / 2;
    int cx = x + r, cy = y + r;
    uint8_t tr = (uint8_t)(tint >> 16), tg = (uint8_t)(tint >> 8), tb = (uint8_t)tint;
    for (int py = y; py < y + size; py++) {
        for (int px = x; px < x + size; px++) {
            float dx = (float)(px - cx) + 0.5f, dy = (float)(py - cy) + 0.5f;
            float d = sqrtf(dx * dx + dy * dy) - (float)r + 1.5f;
            if (d > 1.f) continue;
            float a = clampf(0.5f - d, 0.f, 1.f);
            uint32_t c = ((uint32_t)(a * 230) << 24) | ((uint32_t)tr << 16) | ((uint32_t)tg << 8) | tb;
            put(rgba, w, h, px, py, c);
        }
    }
}
#endif

int bb_save_ppm(const uint8_t *path, uint64_t n, const uint8_t *rgba, uint64_t rn, int32_t w, int32_t h) {
    if (!path || !rgba || w <= 0 || h <= 0 || rn < (uint64_t)w * (uint64_t)h * 4) return -1;
    char name[1024];
    if (n >= sizeof name) return -1;
    memcpy(name, path, n);
    name[n] = 0;
    FILE *f = fopen(name, "wb");
    if (!f) return -1;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        uint8_t rgb[3] = { rgba[i * 4], rgba[i * 4 + 1], rgba[i * 4 + 2] };
        /* Composite onto near-black so the shot is readable. */
        float a = rgba[i * 4 + 3] / 255.f;
        rgb[0] = (uint8_t)(rgb[0] * a + 12 * (1 - a));
        rgb[1] = (uint8_t)(rgb[1] * a + 8 * (1 - a));
        rgb[2] = (uint8_t)(rgb[2] * a + 10 * (1 - a));
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return 0;
}

void bb_blit(uint8_t *dst, uint64_t dn, int32_t dw, int32_t dh, const uint8_t *src, uint64_t sn, int32_t sw, int32_t sh, int32_t x, int32_t y) {
    if (!dst || !src || dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
    if (dn < (uint64_t)dw * (uint64_t)dh * 4 || sn < (uint64_t)sw * (uint64_t)sh * 4) return;
    for (int py = 0; py < sh; py++) {
        int dy = y + py;
        if (dy < 0 || dy >= dh) continue;
        for (int px = 0; px < sw; px++) {
            int dx = x + px;
            if (dx < 0 || dx >= dw) continue;
            const uint8_t *s = src + ((size_t)py * (size_t)sw + (size_t)px) * 4;
            uint8_t *d = dst + ((size_t)dy * (size_t)dw + (size_t)dx) * 4;
            d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3] ? s[3] : 255;
        }
    }
}
