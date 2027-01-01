/* Linux text: FreeType with fontconfig. Asks for Segoe UI semibold at 13 px,
   the Windows bar face and size, and falls back to the closest installed face. */
#include "host.h"
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static FT_Library ft;
static FT_Face face;
static int font_px = 13;

static int family_matches(FcPattern *got, const char *want) {
    if (!got || !want) return 0;
    for (int i = 0; ; i++) {
        FcChar8 *fam = NULL;
        if (FcPatternGetString(got, FC_FAMILY, i, &fam) != FcResultMatch || !fam) break;
        if (strcasecmp((const char *)fam, want) == 0) return 1;
    }
    return 0;
}

static int open_face(void) {
    if (face) return 1;
    if (!ft && FT_Init_FreeType(&ft)) return 0;
    FcConfig *cfg = FcInitLoadConfigAndFonts();
    const char *names[] = { "Segoe UI", "Segoe UI Variable Text", "Inter", "Noto Sans", "Liberation Sans", "DejaVu Sans", NULL };
    char *file = NULL;
    for (int i = 0; names[i] && !file; i++) {
        FcPattern *pat = FcPatternCreate();
        FcPatternAddString(pat, FC_FAMILY, (const FcChar8 *)names[i]);
        FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_DEMIBOLD);
        FcPatternAddInteger(pat, FC_SLANT, FC_SLANT_ROMAN);
        FcPatternAddDouble(pat, FC_PIXEL_SIZE, (double)font_px);
        FcConfigSubstitute(cfg, pat, FcMatchPattern);
        FcDefaultSubstitute(pat);
        FcResult res;
        FcPattern *got = FcFontMatch(cfg, pat, &res);
        /* FcFontMatch always returns a face. Keep it only when the family is the one asked for. */
        if (got && family_matches(got, names[i])) {
            FcChar8 *path = NULL;
            if (FcPatternGetString(got, FC_FILE, 0, &path) == FcResultMatch && path) file = strdup((char *)path);
        }
        if (got) FcPatternDestroy(got);
        FcPatternDestroy(pat);
    }
    if (cfg) FcConfigDestroy(cfg);
    if (!file) return 0;
    int ok = FT_New_Face(ft, file, 0, &face) == 0;
    free(file);
    if (!ok) return 0;
    FT_Set_Pixel_Sizes(face, 0, (FT_UInt)font_px);
    return 1;
}

static unsigned utf8_next(const uint8_t *s, uint64_t n, uint64_t *i) {
    if (*i >= n || !s[*i]) return 0;
    unsigned c = s[*i];
    if (c < 0x80) { (*i)++; return c; }
    int more = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    unsigned cp = c & (more == 3 ? 0x07 : more == 2 ? 0x0F : more == 1 ? 0x1F : 0x7F);
    (*i)++;
    for (int k = 0; k < more && *i < n && (s[*i] & 0xC0) == 0x80; k++, (*i)++) cp = (cp << 6) | (s[*i] & 0x3F);
    return cp;
}

static void blend(uint8_t *rgba, int w, int h, int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= w || y >= h || a == 0) return;
    uint8_t *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
    float t = a / 255.f, ia = 1.f - t;
    p[0] = (uint8_t)(r * t + p[0] * ia);
    p[1] = (uint8_t)(g * t + p[1] * ia);
    p[2] = (uint8_t)(b * t + p[2] * ia);
    p[3] = (uint8_t)(a + p[3] * ia > 255 ? 255 : a + p[3] * ia);
}

void bb_text(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, const uint8_t *s, uint64_t n, uint32_t color) {
    if (!rgba || !s || rn < (uint64_t)w * (uint64_t)h * 4) return;
    if (!open_face()) return;
    uint8_t cr = (uint8_t)(color >> 16), cg = (uint8_t)(color >> 8), cb = (uint8_t)color, ca = (uint8_t)(color >> 24);
    if (ca == 0) ca = 255;
    int pen = x;
    int baseline = y + font_px;
    uint64_t i = 0;
    while (i < n && s[i]) {
        unsigned cp = utf8_next(s, n, &i);
        if (!cp) break;
        if (FT_Load_Char(face, cp, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL)) continue;
        FT_GlyphSlot g = face->glyph;
        for (unsigned row = 0; row < g->bitmap.rows; row++) {
            for (unsigned col = 0; col < g->bitmap.width; col++) {
                uint8_t a = g->bitmap.buffer[row * (unsigned)g->bitmap.pitch + col];
                blend(rgba, w, h, pen + g->bitmap_left + (int)col, baseline - g->bitmap_top + (int)row, cr, cg, cb, (uint8_t)((a * ca) / 255));
            }
        }
        pen += (int)(g->advance.x >> 6);
    }
}

int bb_text_width(const uint8_t *s, uint64_t n) {
    if (!s || !open_face()) return 0;
    int pen = 0;
    uint64_t i = 0;
    while (i < n && s[i]) {
        unsigned cp = utf8_next(s, n, &i);
        if (!cp) break;
        if (FT_Load_Char(face, cp, FT_LOAD_DEFAULT)) continue;
        pen += (int)(face->glyph->advance.x >> 6);
    }
    return pen;
}
