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

void bb_text(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, const uint8_t *s, uint64_t n, uint32_t color) {
    if (!rgba || !s || rn < (uint64_t)w * (uint64_t)h * 4) return;
    char tmp[512];
    if (n >= sizeof tmp) n = sizeof tmp - 1;
    memcpy(tmp, s, n); tmp[n] = 0;
    NSString *text = [NSString stringWithUTF8String:tmp] ?: @"";
    CGFloat r = ((color >> 16) & 255) / 255.0, g = ((color >> 8) & 255) / 255.0, b = (color & 255) / 255.0, a = ((color >> 24) & 255) / 255.0;
    NSDictionary *attrs = @{
        NSFontAttributeName: [NSFont systemFontOfSize:13 weight:NSFontWeightSemibold],
        NSForegroundColorAttributeName: [NSColor colorWithCalibratedRed:r green:g blue:b alpha:a]
    };
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:&rgba pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w * 4 bitsPerPixel:32];
    NSGraphicsContext *gc = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:gc];
    [text drawAtPoint:NSMakePoint(x, h - y - 16) withAttributes:attrs];
    [NSGraphicsContext restoreGraphicsState];
}

int bb_text_width(const uint8_t *s, uint64_t n) {
    char tmp[512];
    if (!s) return 0;
    if (n >= sizeof tmp) n = sizeof tmp - 1;
    memcpy(tmp, s, n); tmp[n] = 0;
    NSString *text = [NSString stringWithUTF8String:tmp] ?: @"";
    NSDictionary *attrs = @{ NSFontAttributeName: [NSFont systemFontOfSize:13 weight:NSFontWeightSemibold] };
    return (int)ceil([text sizeWithAttributes:attrs].width);
}

void bb_icon(uint8_t *rgba, uint64_t rn, int32_t w, int32_t h, int32_t x, int32_t y, int32_t size, int32_t pid, uint32_t tint) {
    (void)tint;
    if (!rgba || rn < (uint64_t)w * (uint64_t)h * 4 || size <= 0) return;
    NSImage *icon = nil;
    NSRunningApplication *app = [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
    if (app) icon = app.icon;
    if (!icon) return;
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:&rgba pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w * 4 bitsPerPixel:32];
    NSGraphicsContext *gc = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:gc];
    [icon drawInRect:NSMakeRect(x, h - y - size, size, size) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1.0];
    [NSGraphicsContext restoreGraphicsState];
}
