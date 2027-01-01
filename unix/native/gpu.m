#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#include "host.h"
#include <stdio.h>
#include <string.h>

static id<MTLDevice> device;
static id<MTLCommandQueue> queue;
static id<MTLRenderPipelineState> pipeline;
static id<MTLTexture> target, free_tex, wall_tex;
static int tw, th;
static int ready;

static NSString *shader_source(void) {
    NSArray *tries = @[
        @"native/blood.metal",
        @"unix/native/blood.metal",
        [[[NSBundle mainBundle] bundlePath] stringByAppendingPathComponent:@"Contents/Resources/blood.metal"],
        @"/Users/lume/agent/repos/blood-bar/unix/native/blood.metal"
    ];
    for (NSString *path in tries) {
        NSString *text = [NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
        if (text.length) return text;
    }
    return nil;
}

static id<MTLTexture> blank(MTLPixelFormat format) {
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:1 height:1 mipmapped:NO];
    d.usage = MTLTextureUsageShaderRead;
    id<MTLTexture> t = [device newTextureWithDescriptor:d];
    if (format == MTLPixelFormatR32Float) {
        float z = 0;
        [t replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:&z bytesPerRow:4];
    } else {
        float px[4] = {0.10f, 0.22f, 0.30f, 1};
        [t replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:px bytesPerRow:16];
    }
    return t;
}

static int gpu_ready(int w, int h) {
    if (!device) device = MTLCreateSystemDefaultDevice();
    if (!device) return 0;
    if (!queue) queue = [device newCommandQueue];
    if (!pipeline) {
        NSString *src = shader_source();
        if (!src) return 0;
        NSError *err = nil;
        id<MTLLibrary> lib = [device newLibraryWithSource:src options:nil error:&err];
        if (!lib) { fprintf(stderr, "metal: %s\n", err.localizedDescription.UTF8String); return 0; }
        MTLRenderPipelineDescriptor *pd = [[MTLRenderPipelineDescriptor alloc] init];
        pd.vertexFunction = [lib newFunctionWithName:@"vs"];
        pd.fragmentFunction = [lib newFunctionWithName:@"ps"];
        pd.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
        pipeline = [device newRenderPipelineStateWithDescriptor:pd error:&err];
        if (!pipeline) { fprintf(stderr, "pipeline: %s\n", err.localizedDescription.UTF8String); return 0; }
        free_tex = blank(MTLPixelFormatR32Float);
        wall_tex = blank(MTLPixelFormatRGBA32Float);
    }
    if (!target || tw != w || th != h) {
        MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];
        d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        d.storageMode = MTLStorageModeShared;
        target = [device newTextureWithDescriptor:d];
        tw = w; th = h;
    }
    ready = target != nil;
    return ready;
}

int bb_paint_gpu(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, const float *g, uint64_t gn) {
    if (!rgba || !g || gn < 324 || w <= 0 || h <= 0 || rn < (uint64_t)w * (uint64_t)h * 4) return -1;
    if (!gpu_ready(w, h)) return -1;
    MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
    rp.colorAttachments[0].texture = target;
    rp.colorAttachments[0].loadAction = MTLLoadActionClear;
    rp.colorAttachments[0].storeAction = MTLStoreActionStore;
    rp.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
    id<MTLCommandBuffer> cb = [queue commandBuffer];
    id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
    [enc setRenderPipelineState:pipeline];
    [enc setFragmentBytes:g length:324 * sizeof(float) atIndex:0];
    [enc setFragmentTexture:free_tex atIndex:0];
    [enc setFragmentTexture:wall_tex atIndex:1];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [enc endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
    [target getBytes:rgba bytesPerRow:(NSUInteger)w * 4 fromRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0];
    return 0;
}

/* One bitmap context for the frame buffer. Creating a new one per draw call
   leaked an NSBitmapImageRep on every text, icon, and mark, because the Blood
   loop never drains the Cocoa autorelease pool. */
static unsigned char *draw_planes[5];
static NSBitmapImageRep *draw_rep;
static NSGraphicsContext *draw_gc;
static int draw_w, draw_h;

NSGraphicsContext *bb_bitmap_begin(uint8_t *rgba, int32_t w, int32_t h) {
    if (!rgba || w <= 0 || h <= 0) return nil;
    if (!draw_gc || draw_planes[0] != rgba || draw_w != w || draw_h != h) {
        draw_planes[0] = rgba;
        draw_planes[1] = draw_planes[2] = draw_planes[3] = draw_planes[4] = NULL;
        draw_rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:draw_planes pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w * 4 bitsPerPixel:32];
        draw_gc = [NSGraphicsContext graphicsContextWithBitmapImageRep:draw_rep];
        draw_w = w;
        draw_h = h;
    }
    return draw_gc;
}

void bb_text(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, const uint8_t *s, uint64_t n, uint32_t color) {
    if (!rgba || !s || rn < (uint64_t)w * (uint64_t)h * 4) return;
    @autoreleasepool {
        char tmp[512];
        if (n >= sizeof tmp) n = sizeof tmp - 1;
        memcpy(tmp, s, n); tmp[n] = 0;
        NSString *text = [NSString stringWithUTF8String:tmp] ?: @"";
        CGFloat r = ((color >> 16) & 255) / 255.0, g = ((color >> 8) & 255) / 255.0, b = (color & 255) / 255.0, a = ((color >> 24) & 255) / 255.0;
        NSDictionary *attrs = @{
            NSFontAttributeName: [NSFont systemFontOfSize:13 weight:NSFontWeightSemibold],
            NSForegroundColorAttributeName: [NSColor colorWithCalibratedRed:r green:g blue:b alpha:a]
        };
        NSGraphicsContext *gc = bb_bitmap_begin(rgba, w, h);
        if (!gc) return;
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:gc];
        [text drawAtPoint:NSMakePoint(x, h - y - 16) withAttributes:attrs];
        [NSGraphicsContext restoreGraphicsState];
    }
}

int bb_text_width(const uint8_t *s, uint64_t n) {
    char tmp[512];
    if (!s) return 0;
    if (n >= sizeof tmp) n = sizeof tmp - 1;
    memcpy(tmp, s, n); tmp[n] = 0;
    @autoreleasepool {
        NSString *text = [NSString stringWithUTF8String:tmp] ?: @"";
        NSDictionary *attrs = @{ NSFontAttributeName: [NSFont systemFontOfSize:13 weight:NSFontWeightSemibold] };
        return (int)ceil([text sizeWithAttributes:attrs].width);
    }
}

static void with_bitmap(uint8_t *rgba, int w, int h, void (^draw)(void)) {
    @autoreleasepool {
        NSGraphicsContext *gc = bb_bitmap_begin(rgba, w, h);
        if (!gc) return;
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:gc];
        draw();
        [NSGraphicsContext restoreGraphicsState];
    }
}

static NSColor *rgba_color(uint32_t color) {
    return [NSColor colorWithCalibratedRed:((color >> 16) & 255) / 255.0 green:((color >> 8) & 255) / 255.0 blue:(color & 255) / 255.0 alpha:((color >> 24) & 255) / 255.0];
}

void bb_block(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double bw, double bh, double round, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    with_bitmap(rgba, w, h, ^{
        [rgba_color(color) setFill];
        NSRect r = NSMakeRect(x, h - y - bh, bw, bh);
        [[NSBezierPath bezierPathWithRoundedRect:r xRadius:round yRadius:round] fill];
    });
}

void bb_line(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x0, double y0, double x1, double y1, double thick, uint32_t color) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    with_bitmap(rgba, w, h, ^{
        NSBezierPath *p = [NSBezierPath bezierPath];
        [p moveToPoint:NSMakePoint(x0, h - y0)];
        [p lineToPoint:NSMakePoint(x1, h - y1)];
        p.lineWidth = thick;
        p.lineCapStyle = NSLineCapStyleRound;
        [rgba_color(color) setStroke];
        [p stroke];
    });
}

void bb_mark(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, double x, double y, double size, uint32_t color, int32_t kind) {
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4) return;
    with_bitmap(rgba, w, h, ^{
        NSColor *c = rgba_color(color);
        [c setStroke];
        [c setFill];
        CGFloat top = h - y - size;
        NSRect box = NSMakeRect(x, top, size, size);
        if (kind == 1) { /* disk */
            [[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(box, size * 0.12, size * 0.22) xRadius:2 yRadius:2] stroke];
            NSRectFill(NSMakeRect(x + size * 0.28, top + size * 0.38, size * 0.18, size * 0.18));
        } else if (kind == 2) { /* cpu */
            [[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(box, size * 0.22, size * 0.22) xRadius:1.5 yRadius:1.5] stroke];
            for (int i = 0; i < 3; i++) {
                CGFloat o = size * (0.32 + i * 0.18);
                NSRectFill(NSMakeRect(x + o, top + size * 0.08, size * 0.08, size * 0.14));
                NSRectFill(NSMakeRect(x + o, top + size * 0.78, size * 0.08, size * 0.14));
            }
        } else if (kind == 3) { /* battery */
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, top + size * 0.28, size * 0.78, size * 0.44) xRadius:2 yRadius:2] stroke];
            NSRectFill(NSMakeRect(x + size * 0.80, top + size * 0.40, size * 0.12, size * 0.20));
            NSRectFill(NSMakeRect(x + size * 0.08, top + size * 0.36, size * 0.50, size * 0.28));
        } else if (kind == 4) { /* mail */
            NSBezierPath *p = [NSBezierPath bezierPathWithRect:NSMakeRect(x + 1, top + size * 0.28, size - 2, size * 0.48)];
            [p stroke];
            [p moveToPoint:NSMakePoint(x + 1, top + size * 0.28)];
            [p lineToPoint:NSMakePoint(x + size / 2, top + size * 0.52)];
            [p lineToPoint:NSMakePoint(x + size - 1, top + size * 0.28)];
            [p stroke];
        } else if (kind == 5) { /* wifi */
            for (int i = 1; i <= 3; i++) {
                NSBezierPath *p = [NSBezierPath bezierPath];
                [p appendBezierPathWithArcWithCenter:NSMakePoint(x + size / 2, top + size * 0.72) radius:size * 0.16 * i startAngle:40 endAngle:140];
                p.lineWidth = 1.4;
                [p stroke];
            }
        } else if (kind == 6) { /* speaker */
            NSBezierPath *p = [NSBezierPath bezierPath];
            [p moveToPoint:NSMakePoint(x + size * 0.18, top + size * 0.38)];
            [p lineToPoint:NSMakePoint(x + size * 0.38, top + size * 0.38)];
            [p lineToPoint:NSMakePoint(x + size * 0.58, top + size * 0.22)];
            [p lineToPoint:NSMakePoint(x + size * 0.58, top + size * 0.78)];
            [p lineToPoint:NSMakePoint(x + size * 0.38, top + size * 0.62)];
            [p lineToPoint:NSMakePoint(x + size * 0.18, top + size * 0.62)];
            [p closePath];
            [p fill];
        } else if (kind == 7) { /* sliders */
            for (int i = 0; i < 3; i++) {
                CGFloat yy = top + size * (0.28 + i * 0.22);
                NSRectFill(NSMakeRect(x + size * 0.15, yy, size * 0.70, 1.4));
                NSRectFill(NSMakeRect(x + size * (0.28 + i * 0.16), yy - 2.2, 3.2, 6));
            }
        } else if (kind == 8) { /* chevron up */
            NSBezierPath *p = [NSBezierPath bezierPath];
            [p moveToPoint:NSMakePoint(x + size * 0.28, top + size * 0.58)];
            [p lineToPoint:NSMakePoint(x + size * 0.50, top + size * 0.36)];
            [p lineToPoint:NSMakePoint(x + size * 0.72, top + size * 0.58)];
            p.lineWidth = 1.6;
            [p stroke];
        } else if (kind == 9) { /* search */
            [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x + size * 0.18, top + size * 0.18, size * 0.46, size * 0.46)] stroke];
            bb_line(rgba, rn, w, h, x + size * 0.58, y + size * 0.58, x + size * 0.82, y + size * 0.82, 1.6, color);
        } else if (kind == 10) { /* power */
            NSBezierPath *p = [NSBezierPath bezierPath];
            [p appendBezierPathWithArcWithCenter:NSMakePoint(x + size / 2, top + size / 2) radius:size * 0.32 startAngle:40 endAngle:320];
            p.lineWidth = 1.6;
            [p stroke];
            NSRectFill(NSMakeRect(x + size * 0.46, top + size * 0.12, size * 0.08, size * 0.34));
        } else if (kind == 11) { /* Blood Bar drop, with the same drips as the old mark */
            NSBezierPath *drop = [NSBezierPath bezierPath];
            CGFloat cx = x + size * 0.50;
            /* Bitmap y grows upward, so the tip sits at the large y. */
            [drop moveToPoint:NSMakePoint(cx, top + size * 0.96)];
            [drop curveToPoint:NSMakePoint(x + size * 0.16, top + size * 0.52)
                 controlPoint1:NSMakePoint(cx, top + size * 0.78)
                 controlPoint2:NSMakePoint(x + size * 0.16, top + size * 0.68)];
            [drop curveToPoint:NSMakePoint(cx, top + size * 0.30)
                 controlPoint1:NSMakePoint(x + size * 0.16, top + size * 0.36)
                 controlPoint2:NSMakePoint(x + size * 0.32, top + size * 0.30)];
            [drop curveToPoint:NSMakePoint(x + size * 0.84, top + size * 0.52)
                 controlPoint1:NSMakePoint(x + size * 0.68, top + size * 0.30)
                 controlPoint2:NSMakePoint(x + size * 0.84, top + size * 0.36)];
            [drop curveToPoint:NSMakePoint(cx, top + size * 0.96)
                 controlPoint1:NSMakePoint(x + size * 0.84, top + size * 0.68)
                 controlPoint2:NSMakePoint(cx, top + size * 0.78)];
            [drop closePath];
            [drop fill];
            /* Same three drips as the Windows mark: long, short, medium. */
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x + size * 0.14, top + size * 0.00, size * 0.12, size * 0.34) xRadius:size * 0.06 yRadius:size * 0.06] fill];
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x + size * 0.34, top + size * 0.08, size * 0.09, size * 0.24) xRadius:size * 0.045 yRadius:size * 0.045] fill];
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x + size * 0.72, top + size * 0.04, size * 0.11, size * 0.28) xRadius:size * 0.055 yRadius:size * 0.055] fill];
        }
    });
}

static NSMutableDictionary *file_icons;
static NSMutableDictionary *pid_icons;

static NSImage *cached_file_icon(NSString *path) {
    if (!file_icons) file_icons = [NSMutableDictionary dictionary];
    NSImage *icon = file_icons[path];
    if (!icon) {
        icon = [[NSWorkspace sharedWorkspace] iconForFile:path];
        if (icon) file_icons[path] = icon;
    }
    return icon;
}

void bb_icon_file(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, const uint8_t *path, uint64_t n) {
    if (!rgba || !path || rn < (uint64_t)w * (uint64_t)h * 4 || n >= 1024) return;
    char name[1024];
    memcpy(name, path, n); name[n] = 0;
    NSImage *icon = cached_file_icon([NSString stringWithUTF8String:name]);
    if (!icon) return;
    with_bitmap(rgba, w, h, ^{
        [icon drawInRect:NSMakeRect(x, h - y - size, size, size) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
    });
}

void bb_tray_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t id) {
    (void)rgba; (void)rn; (void)w; (void)h; (void)x; (void)y; (void)size; (void)id;
}

void bb_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t pid, uint32_t tint) {
    (void)tint;
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size <= 0) return;
    if (!pid_icons) pid_icons = [NSMutableDictionary dictionary];
    NSNumber *key = @(pid);
    NSImage *icon = pid_icons[key];
    if (!icon) {
        NSRunningApplication *app = [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
        if (app) icon = app.icon;
        if (icon) pid_icons[key] = icon;
    }
    if (!icon) return;
    with_bitmap(rgba, w, h, ^{
        [icon drawInRect:NSMakeRect(x, h - y - size, size, size) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
    });
}
