/* macOS marks from SF Symbols. The shared UI still passes the Windows code points;
   this file maps each one to a system symbol and draws it at the bar's size. */
#import <AppKit/AppKit.h>
#include "host.h"

static NSString *symbol_of(uint32_t code) {
    switch (code) {
        case 0xEDA2: return @"internaldrive";
        case 0xEEA1: return @"cpu";
        case 0xE950: return @"memorychip";
        case 0xE715: return @"envelope";
        case 0xE701: return @"wifi";
        case 0xE702: return @"bluetooth";
        case 0xE767: return @"speaker.wave.2";
        case 0xE74F: return @"speaker.slash";
        case 0xE9E9: return @"slider.horizontal.3";
        case 0xE70E: return @"chevron.up";
        case 0xE70D: return @"chevron.down";
        case 0xE76C: return @"chevron.right";
        case 0xE76B: return @"chevron.left";
        case 0xE721: return @"magnifyingglass";
        case 0xE7E8: return @"power";
        case 0xE77B: return @"person.crop.circle";
        case 0xE83F: case 0xE850: case 0xE859: case 0xEA93: return @"battery.75";
        case 0xE706: return @"sun.max";
        case 0xE793: return @"circle.lefthalf.filled";
        case 0xE77F: return @"doc.on.clipboard";
        case 0xE713: return @"gearshape";
        case 0xE72E: return @"lock.fill";
        case 0xEA8F: return @"bell.slash";
        case 0xE916: return @"moon.zzz";
        case 0xE790: return @"paintbrush";
        case 0xEF3C: return @"eyedropper";
        case 0xE91B: return @"photo";
        case 0xE70F: return @"pencil";
        case 0xE777: return @"arrow.clockwise";
        case 0xF3B1: return @"rectangle.portrait.and.arrow.right";
        case 0xE765: return @"keyboard";
        case 0xE71D: return @"menubar.rectangle";
        case 0xE823: return @"clock";
        case 0xEA18: return @"lock.shield";
        case 0xE946: return @"info.circle";
        case 0xE945: return @"gauge";
        case 0xE720: return @"mic";
        case 0xE708: return @"moon.fill";
        case 0xEC15: return @"airplayaudio";
        case 0xE776: return @"figure.roll";
        case 0xEC4A: return @"bolt.fill";
        case 0xE712: return @"ellipsis";
        case 0xE8D6: return @"music.note";
        case 0xE768: return @"play.fill";
        case 0xE892: return @"backward.fill";
        case 0xE893: return @"forward.fill";
        default: return @"questionmark";
    }
}

/* macOS 26 keeps the Bluetooth glyph in the private catalog, and the public
   NSImage call returns nil for it. Draw the same rune so the tile is not blank. */
static void draw_bluetooth(uint8_t *rgba, int32_t w, int32_t h, double x, double y, double size, uint32_t color) {
    NSGraphicsContext *gc = bb_bitmap_begin(rgba, w, h);
    if (!gc) return;
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:gc];
    NSColor *tint = [NSColor colorWithCalibratedRed:((color >> 16) & 255) / 255.0
                                             green:((color >> 8) & 255) / 255.0
                                              blue:(color & 255) / 255.0
                                             alpha:((color >> 24) & 255) / 255.0];
    [tint setStroke];
    CGFloat top = h - y - size;
    CGFloat cx = x + size * 0.50;
    NSBezierPath *p = [NSBezierPath bezierPath];
    p.lineWidth = fmax(1.2, size * 0.09);
    p.lineJoinStyle = NSLineJoinStyleRound;
    p.lineCapStyle = NSLineCapStyleRound;
    [p moveToPoint:NSMakePoint(cx, top + size * 0.12)];
    [p lineToPoint:NSMakePoint(cx, top + size * 0.88)];
    [p moveToPoint:NSMakePoint(cx, top + size * 0.88)];
    [p lineToPoint:NSMakePoint(x + size * 0.74, top + size * 0.66)];
    [p lineToPoint:NSMakePoint(cx, top + size * 0.50)];
    [p lineToPoint:NSMakePoint(x + size * 0.74, top + size * 0.34)];
    [p lineToPoint:NSMakePoint(cx, top + size * 0.12)];
    [p moveToPoint:NSMakePoint(cx, top + size * 0.50)];
    [p lineToPoint:NSMakePoint(x + size * 0.26, top + size * 0.66)];
    [p moveToPoint:NSMakePoint(cx, top + size * 0.50)];
    [p lineToPoint:NSMakePoint(x + size * 0.26, top + size * 0.34)];
    [p stroke];
    [NSGraphicsContext restoreGraphicsState];
}

static NSMutableDictionary *sign_cache;

void bb_sign(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, uint32_t code) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size < 4.0) return;
    @autoreleasepool {
    if (!sign_cache) sign_cache = [NSMutableDictionary dictionary];
    NSString *key = [NSString stringWithFormat:@"%u-%.1f-%u", code, size, color];
    NSImage *drawn = sign_cache[key];
    if (!drawn) {
        NSString *name = symbol_of(code);
        NSImage *base = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
        if (!base) {
            if (code == 0xE702) draw_bluetooth(rgba, w, h, x, y, size, color);
            return;
        }
        CGFloat point = size < 15.0 ? size * 0.86 : size * 0.92;
        NSFontWeight weight = size <= 14.0 ? NSFontWeightMedium : NSFontWeightRegular;
        NSImageSymbolConfiguration *cfg = [NSImageSymbolConfiguration configurationWithPointSize:point weight:weight scale:NSImageSymbolScaleMedium];
        NSImage *symbol = [base imageWithSymbolConfiguration:cfg] ?: base;
        NSColor *tint = [NSColor colorWithCalibratedRed:((color >> 16) & 255) / 255.0
                                                 green:((color >> 8) & 255) / 255.0
                                                  blue:(color & 255) / 255.0
                                                 alpha:((color >> 24) & 255) / 255.0];
        drawn = [NSImage imageWithSize:NSMakeSize(size, size) flipped:NO drawingHandler:^BOOL(NSRect rect) {
            NSSize natural = symbol.size;
            CGFloat scale = fmin(rect.size.width / fmax(natural.width, 1.0), rect.size.height / fmax(natural.height, 1.0));
            NSSize fit = NSMakeSize(natural.width * scale, natural.height * scale);
            NSRect dest = NSMakeRect((rect.size.width - fit.width) * 0.5, (rect.size.height - fit.height) * 0.5, fit.width, fit.height);
            [symbol drawInRect:dest fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
            [tint set];
            NSRectFillUsingOperation(rect, NSCompositingOperationSourceIn);
            return YES;
        }];
        if (drawn) sign_cache[key] = drawn;
    }
    if (!drawn) return;
    @autoreleasepool {
        NSGraphicsContext *gc = bb_bitmap_begin(rgba, w, h);
        if (!gc) return;
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:gc];
        [drawn drawInRect:NSMakeRect(x, h - y - size, size, size) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
        [NSGraphicsContext restoreGraphicsState];
    }
    }
}
