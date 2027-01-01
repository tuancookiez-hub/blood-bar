#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#include "host.h"
#include <mach/mach_time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static NSWindow *win;
static NSImageView *view;
static int win_w, win_h;
static double win_scale = 1.0;
static int origin_x, origin_y;
static mach_timebase_info_data_t tb;
static uint64_t t0;

static void ensure_app(void) {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
    [NSApp finishLaunching];
}

int bb_open(int32_t *w, int32_t *h, double *scale) {
    ensure_app();
    mach_timebase_info(&tb);
    t0 = mach_absolute_time();
    NSScreen *screen = [NSScreen mainScreen];
    NSRect vis = [screen visibleFrame];
    NSRect full = [screen frame];
    int width = (int)full.size.width;
    int height = 240;
    int x = (int)full.origin.x;
    int y = (int)vis.origin.y;
    NSRect r = NSMakeRect(x, y, width, height);
    win = [[NSWindow alloc] initWithContentRect:r
                                      styleMask:NSWindowStyleMaskBorderless
                                        backing:NSBackingStoreBuffered
                                          defer:NO];
    [win setLevel:NSFloatingWindowLevel];
    [win setOpaque:NO];
    [win setBackgroundColor:[NSColor clearColor]];
    [win setHasShadow:NO];
    [win setIgnoresMouseEvents:NO];
    [win setCollectionBehavior:NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary];
    [win setAcceptsMouseMovedEvents:YES];
    view = [[NSImageView alloc] initWithFrame:NSMakeRect(0, 0, width, height)];
    [view setImageScaling:NSImageScaleAxesIndependently];
    [win setContentView:view];
    [win makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    win_scale = [win backingScaleFactor];
    win_w = (int)(width * win_scale);
    win_h = (int)(height * win_scale);
    origin_x = x;
    origin_y = y;
    *w = win_w;
    *h = win_h;
    *scale = win_scale;
    return 0;
}

void bb_close(void) {
    [win close];
    win = nil;
}

static void point_of(NSEvent *e, double *x, double *y) {
    NSPoint p = [e locationInWindow];
    *x = p.x * win_scale;
    *y = ((double)win_h / win_scale - p.y) * win_scale;
}

int bb_poll(int32_t *kind, double *x, double *y, int32_t *key) {
    *kind = 0; *key = 0;
    NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny
                                    untilDate:[NSDate date]
                                       inMode:NSDefaultRunLoopMode
                                      dequeue:YES];
    if (!e) return 0;
    NSEventType t = [e type];
    if (t == NSEventTypeMouseMoved || t == NSEventTypeLeftMouseDragged || t == NSEventTypeRightMouseDragged) {
        *kind = 1; point_of(e, x, y);
    } else if (t == NSEventTypeMouseExited) {
        *kind = 2;
    } else if (t == NSEventTypeLeftMouseDown) {
        *kind = 3; point_of(e, x, y);
    } else if (t == NSEventTypeLeftMouseUp) {
        *kind = 4; point_of(e, x, y);
    } else if (t == NSEventTypeRightMouseDown) {
        *kind = 17; point_of(e, x, y);
    } else if (t == NSEventTypeKeyDown) {
        *kind = 13; *key = (int32_t)[e keyCode];
        if ([[e charactersIgnoringModifiers] isEqualToString:@"q"]) *kind = 6;
    } else if (t == NSEventTypeApplicationDefined && [e subtype] == 0) {
        *kind = 6;
    }
    [NSApp sendEvent:e];
    return *kind ? 1 : 0;
}

void bb_pointer(double *x, double *y, int32_t *down) {
    NSPoint p = [NSEvent mouseLocation];
    NSRect f = win ? [win frame] : NSZeroRect;
    *x = (p.x - f.origin.x) * win_scale;
    *y = (f.origin.y + f.size.height - p.y) * win_scale;
    *down = ([NSEvent pressedMouseButtons] & 1) ? 1 : 0;
    if (*x < 0 || *y < 0 || *x > win_w || *y > win_h) { *x = -9; *y = -9; }
}

void bb_sleep(uint32_t ms) { usleep(ms * 1000); }

double bb_now(void) {
    uint64_t n = mach_absolute_time() - t0;
    return (double)n * (double)tb.numer / (double)tb.denom / 1e9;
}

int bb_screen(int32_t *sw, int32_t *sh) {
    NSRect f = [[NSScreen mainScreen] frame];
    *sw = (int)f.size.width;
    *sh = (int)f.size.height;
    return 0;
}

static int append(uint8_t *buf, uint64_t cap, int at, const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    if ((uint64_t)at + n + 1 >= cap) return at;
    memcpy(buf + at, s, n);
    return at + (int)n;
}

int bb_apps(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    int at = 0;
    NSArray *apps = [[NSWorkspace sharedWorkspace] runningApplications];
    pid_t front = 0;
    NSRunningApplication *fa = [[NSWorkspace sharedWorkspace] frontmostApplication];
    if (fa) front = [fa processIdentifier];
    for (NSRunningApplication *app in apps) {
        if ([app activationPolicy] != NSApplicationActivationPolicyRegular) continue;
        pid_t pid = [app processIdentifier];
        if (pid == getpid()) continue;
        NSString *name = [app localizedName] ?: @"App";
        NSURL *url = [app bundleURL];
        NSString *path = url ? [url path] : @"";
        char line[1024];
        snprintf(line, sizeof line, "%d\t%d\t%s\t%s\n", (int)pid, pid == front ? 1 : 0,
                 [name UTF8String], [path UTF8String]);
        at = append(buf, cap, at, line);
    }
    buf[at] = 0;
    return at;
}

int bb_activate(int32_t pid) {
    NSRunningApplication *app = [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
    if (!app) return -1;
    [app activateWithOptions:NSApplicationActivateIgnoringOtherApps];
    return 0;
}

int bb_launch(const uint8_t *path, uint64_t n) {
    if (!path || n == 0) return -1;
    char name[1024];
    if (n >= sizeof name) return -1;
    memcpy(name, path, n);
    name[n] = 0;
    NSString *p = [NSString stringWithUTF8String:name];
    NSURL *url = [NSURL fileURLWithPath:p];
    NSError *err = nil;
    NSRunningApplication *app = [[NSWorkspace sharedWorkspace] launchApplicationAtURL:url
                                                                              options:NSWorkspaceLaunchDefault
                                                                        configuration:@{}
                                                                                error:&err];
    return app ? 0 : -1;
}

static int fill_time(uint8_t *buf, uint64_t cap, const char *fmt) {
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    char tmp[64];
    strftime(tmp, sizeof tmp, fmt, &local);
    size_t n = strlen(tmp);
    if (n + 1 > cap) return 0;
    memcpy(buf, tmp, n);
    buf[n] = 0;
    return (int)n;
}

int bb_clock(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%H:%M"); }
int bb_date(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%a %d %b"); }

int bb_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h) {
    if (!view || !rgba || n < (uint64_t)w * (uint64_t)h * 4) return -1;
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc]
        initWithBitmapDataPlanes:NULL
                      pixelsWide:w
                      pixelsHigh:h
                   bitsPerSample:8
                 samplesPerPixel:4
                        hasAlpha:YES
                        isPlanar:NO
                  colorSpaceName:NSDeviceRGBColorSpace
                     bytesPerRow:w * 4
                    bitsPerPixel:32];
    memcpy([rep bitmapData], rgba, (size_t)w * (size_t)h * 4);
    NSImage *img = [[NSImage alloc] initWithSize:NSMakeSize(w / win_scale, h / win_scale)];
    [img addRepresentation:rep];
    [view setImage:img];
    [win displayIfNeeded];
    return 0;
}
