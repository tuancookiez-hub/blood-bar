#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#import <CoreBluetooth/CoreBluetooth.h>
#import <CoreGraphics/CoreGraphics.h>
#import <sqlite3.h>
#import <CoreAudio/CoreAudio.h>
#import <CoreWLAN/CoreWLAN.h>
#import <IOKit/ps/IOPowerSources.h>
#import <IOKit/ps/IOPSKeys.h>
#include "host.h"
#include <dlfcn.h>
#include <mach/mach_time.h>
#include <mach/mach_host.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/mount.h>
#include <unistd.h>
#include <dirent.h>

static NSWindow *win;
static NSImageView *view;
static uint8_t *hit_rgba;
static int hit_w, hit_h;
static char permit_cache[256];
static double permit_at;
static int bar_shown;
static int bar_placed;
static int bar_frame_ready;
static double bar_guard_until;
static int bt_seen = -2;
static CBCentralManager *radio;
static id radio_watch;

@interface BBBarView : NSImageView
@end
static NSStatusItem *status;
static int win_w, win_h;
static double win_scale = 1.0;
static mach_timebase_info_data_t tb;
static uint64_t t0;
static int pending_kind, pending_key;
static int dock_hidden, dock_was = -1;
static int level_dropped, saw_inactive;
static double dropped_at;
static int bar_top;
static CFMachPortRef tap;
static int switch_held;

@implementation BBBarView
- (NSView *)hitTest:(NSPoint)point {
    if (!hit_rgba || hit_w <= 0 || hit_h <= 0) return nil;
    NSPoint local = [self convertPoint:point fromView:nil];
    CGFloat vw = self.bounds.size.width;
    CGFloat vh = self.bounds.size.height;
    if (local.x < 0 || local.y < 0 || local.x >= vw || local.y >= vh) return nil;
    int px = (int)(local.x * win_scale);
    int py = (int)((vh - local.y) * win_scale);
    if (px < 0 || py < 0 || px >= hit_w || py >= hit_h) return nil;
    /* Empty glass must not steal clicks from a permission sheet or System Settings. */
    if (hit_rgba[((size_t)py * (size_t)hit_w + (size_t)px) * 4 + 3] < 12) return nil;
    return self;
}
@end

static void permit_forget(void) {
    permit_cache[0] = 0;
    permit_at = 0;
}

static int bluetooth_state(void);
static void bluetooth_poll(void);

@interface BBRadioWatch : NSObject <CBCentralManagerDelegate>
@end
@implementation BBRadioWatch
- (void)centralManagerDidUpdateState:(CBCentralManager *)central {
    (void)central;
    /* The prompt just finished. Drop the welcome cache and remember the new grant. */
    bt_seen = bluetooth_state();
    permit_forget();
}
@end

static NSString *bt_flag_path(void) {
    NSString *dir = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/BloodBar"];
    [[NSFileManager defaultManager] createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
    return [dir stringByAppendingPathComponent:@"bluetooth.txt"];
}

static int bt_flag_read(void) {
    NSString *text = [NSString stringWithContentsOfFile:bt_flag_path() encoding:NSUTF8StringEncoding error:nil];
    if ([text hasPrefix:@"yes"]) return 1;
    if ([text hasPrefix:@"no"]) return -1;
    return 0;
}

static void bt_flag_write(int state) {
    if (state == 0) return;
    NSString *text = state > 0 ? @"yes\n" : @"no\n";
    [text writeToFile:bt_flag_path() atomically:YES encoding:NSUTF8StringEncoding error:nil];
}

static int bt_tcc_state(void) {
    /* CBManager.authorization can stay NotDetermined after the grant on some
       Macs. The user TCC row still records BluetoothAlways, and reading it
       does not present the prompt. */
    NSString *path = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/com.apple.TCC/TCC.db"];
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(path.fileSystemRepresentation, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return 0;
    }
    sqlite3_stmt *stmt = NULL;
    int state = 0;
    if (sqlite3_prepare_v2(db, "SELECT auth_value FROM access WHERE client=? AND service='kTCCServiceBluetoothAlways' ORDER BY last_modified DESC LIMIT 1", -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, "org.bloodbar.BloodBar", -1, SQLITE_STATIC);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int value = sqlite3_column_int(stmt, 0);
            if (value == 2) state = 1;
            else if (value == 0) state = -1;
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    sqlite3_close(db);
    return state;
}

static int bluetooth_answered(void) {
    if (@available(macOS 10.15, *)) {
        if (CBCentralManager.authorization != CBManagerAuthorizationNotDetermined) return 1;
    }
    if (bt_flag_read() != 0) return 1;
    if (bt_tcc_state() != 0) return 1;
    return 0;
}

static void bluetooth_listen(void) {
    if (radio) {
        bluetooth_poll();
        return;
    }
    /* Creating a manager while authorization is still undecided pops the prompt.
       Listen only after the user has already answered, or when the welcome asks. */
    if (!bluetooth_answered()) return;
    radio_watch = [BBRadioWatch new];
    radio = [[CBCentralManager alloc] initWithDelegate:radio_watch queue:nil];
    bluetooth_poll();
}

static void bluetooth_ask(void) {
    if (!radio) {
        radio_watch = [BBRadioWatch new];
        radio = [[CBCentralManager alloc] initWithDelegate:radio_watch queue:nil];
    }
    permit_forget();
}

static void bluetooth_poll(void) {
    int now = bluetooth_state();
    if (now != bt_seen) {
        bt_seen = now;
        permit_forget();
    }
}

static int dock_showing(void);
static void dock_pause(void);

static void conceal_bar(void) {
    if (!win) return;
    [win setAlphaValue:0];
    [win orderOut:nil];
}

static int dock_settled_hidden(void) {
    int hidden = 0;
    for (int i = 0; i < 50; i++) {
        if (!dock_showing()) {
            hidden++;
            if (hidden >= 8) return 1;
        } else {
            hidden = 0;
        }
        dock_pause();
    }
    return !dock_showing();
}

static void show_bar(void) {
    if (!win || bar_shown || !bar_placed || !bar_frame_ready) return;
    /* The first Metal frame is already in the window. Keep it ordered out until
       Dock autohide has taken the system strip away. */
    if (dock_hidden && !dock_settled_hidden()) {
        conceal_bar();
        return;
    }
    bar_shown = 1;
    bar_guard_until = bb_now() + 1.8;
    [win setAlphaValue:0];
    [win orderFrontRegardless];
    [win displayIfNeeded];
    /* Ordering the overlay front can slide the Dock up again. Stay invisible
       until that strip leaves, then reveal the frame that is already drawn. */
    if (dock_hidden && !dock_settled_hidden()) {
        bar_shown = 0;
        conceal_bar();
        return;
    }
    [win setAlphaValue:1];
    [win makeKeyAndOrderFront:nil];
}

static void ensure_app(void) {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
    [NSApp finishLaunching];
    [[NSNotificationCenter defaultCenter] addObserverForName:NSApplicationDidBecomeActiveNotification
                                                      object:nil
                                                       queue:nil
                                                  usingBlock:^(NSNotification *note) {
        (void)note;
        permit_forget();
        bluetooth_listen();
        bluetooth_poll();
    }];
}

static int copy_out(uint8_t *buf, uint64_t cap, NSString *s) {
    if (!buf || cap < 2) return 0;
    const char *u = s ? [s UTF8String] : "";
    size_t n = strlen(u);
    if (n + 1 > cap) n = cap - 1;
    memcpy(buf, u, n);
    buf[n] = 0;
    return (int)n;
}

static int append(uint8_t *buf, uint64_t cap, int at, const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    if ((uint64_t)at + n + 1 >= cap) return at;
    memcpy(buf + at, s, n);
    return at + (int)n;
}

static int prompt_or_settings_up(void);
static void dock_keep_hidden(void);

static void place_window(void) {
    if (!win) return;
    NSScreen *screen = [NSScreen mainScreen];
    NSRect vis = [screen visibleFrame];
    NSRect full = [screen frame];
    int width = (int)full.size.width;
    int height = 720;
    int x = (int)full.origin.x;
    int y = bar_top ? (int)(full.origin.y + full.size.height - height) : (int)vis.origin.y;
    if (dock_hidden) y = bar_top ? (int)(full.origin.y + full.size.height - height) : (int)full.origin.y;
    /* display:YES on a still-hidden overlay can flash an empty frame. */
    [win setFrame:NSMakeRect(x, y, width, height) display:bar_shown ? YES : NO];
    [view setFrame:NSMakeRect(0, 0, width, height)];
    win_scale = [win backingScaleFactor];
    win_w = (int)(width * win_scale);
    win_h = (int)(height * win_scale);
}

static CGEventRef tap_cb(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *info) {
    (void)proxy; (void)info;
    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        if (tap) CGEventTapEnable(tap, true);
        return event;
    }
    if (type != kCGEventKeyDown && type != kCGEventFlagsChanged) return event;
    CGEventFlags flags = CGEventGetFlags(event);
    int64_t key = CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
    int cmd = (flags & kCGEventFlagMaskCommand) != 0;
    if (cmd && key == 48) { pending_kind = 18; pending_key = (flags & kCGEventFlagMaskShift) ? 1 : 0; switch_held = 1; return NULL; }
    if (type == kCGEventFlagsChanged && switch_held && !cmd) { pending_kind = 18; pending_key = 2; switch_held = 0; }
    if (cmd && key == 49 && (flags & kCGEventFlagMaskShift)) { pending_kind = 19; return NULL; }
    if (cmd && key == 9 && (flags & kCGEventFlagMaskShift)) { pending_kind = 20; return NULL; }
    return event;
}

static void install_tap(void) {
    if (tap) return;
    CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventFlagsChanged);
    tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionDefault, mask, tap_cb, NULL);
    if (!tap) return;
    CFRunLoopSourceRef src = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, tap, 0);
    CFRunLoopAddSource(CFRunLoopGetMain(), src, kCFRunLoopCommonModes);
    CGEventTapEnable(tap, true);
    CFRelease(src);
}

int bb_open(int32_t *w, int32_t *h, double *scale) {
    ensure_app();
    mach_timebase_info(&tb);
    t0 = mach_absolute_time();
    NSScreen *screen = [NSScreen mainScreen];
    NSRect full = [screen frame];
    win = [[NSWindow alloc] initWithContentRect:NSMakeRect(full.origin.x, full.origin.y, full.size.width, 720)
                                      styleMask:NSWindowStyleMaskBorderless
                                        backing:NSBackingStoreBuffered
                                          defer:YES];
    /* Stay invisible from the first moment the window exists. */
    [win setAlphaValue:0];
    [win orderOut:nil];
    bar_frame_ready = 0;
    bar_guard_until = 0;
    [win setLevel:NSFloatingWindowLevel];
    [win setOpaque:NO];
    [win setBackgroundColor:[NSColor clearColor]];
    [win setHasShadow:NO];
    [win setCollectionBehavior:NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary];
    [win setAcceptsMouseMovedEvents:YES];
    view = [[BBBarView alloc] initWithFrame:NSMakeRect(0, 0, full.size.width, 720)];
    [view setImageScaling:NSImageScaleAxesIndependently];
    [win setContentView:view];
    /* Stay invisible until the Dock is hidden and the first real frame is drawn. */
    [win setAlphaValue:0];
    [win orderOut:nil];
    bar_shown = 0;
    bar_placed = 0;
    bar_frame_ready = 0;
    place_window();
    bluetooth_listen();
    status = [[NSStatusBar systemStatusBar] statusItemWithLength:NSVariableStatusItemLength];
    status.button.title = @"Blood";
    NSMenu *menu = [[NSMenu alloc] init];
    [menu addItemWithTitle:@"Quit Blood Bar" action:@selector(terminate:) keyEquivalent:@"q"];
    status.menu = menu;
    /* Asking here pops Accessibility before the welcome can say why. */
    if (AXIsProcessTrusted()) install_tap();
    *w = win_w; *h = win_h; *scale = win_scale;
    return 0;
}

void bb_close(void) {
    bb_restore();
    if (tap) { CGEventTapEnable(tap, false); CFRelease(tap); tap = NULL; }
    if (status) { [[NSStatusBar systemStatusBar] removeStatusItem:status]; status = nil; }
    [win close];
    win = nil;
    bar_shown = 0;
    bar_placed = 0;
    bar_frame_ready = 0;
}

static void point_of(NSEvent *e, double *x, double *y) {
    NSPoint p = [e locationInWindow];
    *x = p.x * win_scale;
    *y = ((double)win_h / win_scale - p.y) * win_scale;
}

int bb_poll(int32_t *kind, double *x, double *y, int32_t *key) {
    @autoreleasepool {
    *kind = 0; *key = 0;
    if (pending_kind) { *kind = pending_kind; *key = pending_key; pending_kind = 0; pending_key = 0; return 1; }
    /* A permission sheet sits under this overlay. Let every click reach it. */
    [win setIgnoresMouseEvents:prompt_or_settings_up() ? YES : NO];
    dock_keep_hidden();
    bluetooth_poll();
    /* Showing the overlay can slide an autohidden Dock back up for a moment.
       Keep the bar invisible until that strip leaves again. */
    if (bar_shown && dock_hidden && bb_now() < bar_guard_until) {
        if (dock_showing()) {
            [win setAlphaValue:0];
        } else if ([win alphaValue] < 1) {
            [win setAlphaValue:1];
            [win orderFrontRegardless];
        }
    }
    if (level_dropped) {
        /* Accessory apps often never become inactive, so waiting for that
           left the welcome stuck behind Finder after Settings closed. */
        if (!prompt_or_settings_up() && bb_now() - dropped_at > 0.6) {
            [win setLevel:NSFloatingWindowLevel];
            if (bar_shown) [win orderFrontRegardless];
            level_dropped = 0;
            saw_inactive = 0;
        }
    }
    NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate date] inMode:NSDefaultRunLoopMode dequeue:YES];
    if (!e) return 0;
    if (level_dropped && ([e type] == NSEventTypeLeftMouseDown || [e type] == NSEventTypeRightMouseDown)) {
        [win setLevel:NSFloatingWindowLevel];
        if (bar_shown) [win makeKeyAndOrderFront:nil];
        level_dropped = 0;
    }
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
    } else if (t == NSEventTypeScrollWheel) {
        *kind = 11; *key = (int32_t)[e scrollingDeltaY]; point_of(e, x, y);
    } else if (t == NSEventTypeKeyDown) {
        *kind = 13; *key = (int32_t)[e keyCode];
        if ([[e charactersIgnoringModifiers] isEqualToString:@"q"] && !([e modifierFlags] & NSEventModifierFlagCommand)) *kind = 6;
    }
    [NSApp sendEvent:e];
    return *kind ? 1 : 0;
    }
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
    *sw = (int)f.size.width; *sh = (int)f.size.height;
    return 0;
}

int bb_apps(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    int at = 0;
    pid_t front = 0;
    NSRunningApplication *fa = [[NSWorkspace sharedWorkspace] frontmostApplication];
    if (fa) front = [fa processIdentifier];
    for (NSRunningApplication *app in [[NSWorkspace sharedWorkspace] runningApplications]) {
        if ([app activationPolicy] != NSApplicationActivationPolicyRegular) continue;
        pid_t pid = [app processIdentifier];
        if (pid == getpid()) continue;
        NSString *name = [app localizedName] ?: @"App";
        NSString *path = app.bundleURL.path ?: @"";
        char line[1024];
        snprintf(line, sizeof line, "%d\t%d\t%s\t%s\n", (int)pid, pid == front ? 1 : 0, name.UTF8String, path.UTF8String);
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
    memcpy(name, path, n); name[n] = 0;
    NSString *file = [NSString stringWithUTF8String:name];
    NSURL *url = [NSURL fileURLWithPath:file];
    if (![[NSWorkspace sharedWorkspace] openURL:url]) return -1;
    /* openURL starts the app and can leave it behind the front window. Raise it. */
    for (int i = 0; i < 20; i++) {
        for (NSRunningApplication *app in NSWorkspace.sharedWorkspace.runningApplications) {
            if ([app.bundleURL.path isEqualToString:file] || [app.bundleURL.path isEqualToString:url.path]) {
                [app activateWithOptions:NSApplicationActivateIgnoringOtherApps];
                return 0;
            }
        }
        usleep(50000);
    }
    return 0;
}

static int fill_time(uint8_t *buf, uint64_t cap, const char *fmt) {
    time_t now = time(NULL);
    struct tm local; localtime_r(&now, &local);
    char tmp[64]; strftime(tmp, sizeof tmp, fmt, &local);
    return copy_out(buf, cap, [NSString stringWithUTF8String:tmp]);
}
int bb_clock(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%H:%M"); }
int bb_date(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%a %-d %b"); }
int bb_ymd(uint8_t *buf, uint64_t cap) { return fill_time(buf, cap, "%Y\t%m\t%d"); }

int bb_present(const uint8_t *rgba, uint64_t n, int32_t w, int32_t h) {
    if (!view || !rgba || n < (uint64_t)w * (uint64_t)h * 4) return -1;
    @autoreleasepool {
        NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w * 4 bitsPerPixel:32];
        memcpy([rep bitmapData], rgba, (size_t)w * (size_t)h * 4);
        if (!hit_rgba || hit_w != w || hit_h != h) {
            free(hit_rgba);
            hit_rgba = malloc((size_t)w * (size_t)h * 4);
            hit_w = w;
            hit_h = h;
        }
        if (hit_rgba) memcpy(hit_rgba, rgba, (size_t)w * (size_t)h * 4);
        NSImage *img = [[NSImage alloc] initWithSize:NSMakeSize(w / win_scale, h / win_scale)];
        [img addRepresentation:rep];
        [view setImage:img];
        [view display];
        [win displayIfNeeded];
        bar_frame_ready = 1;
        if (!bar_shown) conceal_bar();
        show_bar();
    }
    return 0;
}

static double dock_delay_was = -1;
static double dock_checked_at;

static void dock_defaults(NSString *key, NSString *flag, NSString *value) {
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/usr/bin/defaults";
    t.arguments = @[@"write", @"com.apple.dock", key, flag, value];
    [t launch]; [t waitUntilExit];
}

static void dock_autohide(int hide) {
    dock_defaults(@"autohide", @"-bool", hide ? @"true" : @"false");
    /* Autohide alone still slides the Dock up when the pointer hits the bottom edge, including while an app launches. */
    if (hide) dock_defaults(@"autohide-delay", @"-float", @"1000");
    else if (dock_delay_was >= 0) dock_defaults(@"autohide-delay", @"-float", [NSString stringWithFormat:@"%.3f", dock_delay_was]);
    NSTask *k = [[NSTask alloc] init];
    k.launchPath = @"/usr/bin/killall";
    k.arguments = @[@"Dock"];
    [k launch]; [k waitUntilExit];
}

static int dock_showing(void) {
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, kCGNullWindowID);
    if (!list) return 0;
    int shown = 0;
    CFIndex n = CFArrayGetCount(list);
    for (CFIndex i = 0; i < n; i++) {
        NSDictionary *info = (__bridge NSDictionary *)CFArrayGetValueAtIndex(list, i);
        if (![info[(id)kCGWindowOwnerName] isEqualToString:@"Dock"]) continue;
        /* The icon strip is a full-screen Dock window on current macOS. The wallpaper
           window stays up after autohide, so height alone cannot tell them apart. */
        int layer = [info[(id)kCGWindowLayer] intValue];
        NSString *name = info[(id)kCGWindowName] ?: @"";
        if (layer == 20 || [name isEqualToString:@"Dock"]) { shown = 1; break; }
    }
    CFRelease(list);
    return shown;
}

static void dock_keep_hidden(void) {
    if (!dock_hidden) return;
    double now = bb_now();
    if (now - dock_checked_at < 0.4) return;
    dock_checked_at = now;
    if (dock_showing()) dock_autohide(1);
}

static int dock_running(void) {
    return [NSRunningApplication runningApplicationsWithBundleIdentifier:@"com.apple.dock"].count > 0 ? 1 : 0;
}

static void dock_pause(void) {
    [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.04]];
}

static void dock_wait_hidden(void) {
    /* killall returns when the old Dock dies. The replacement often appears for a
       moment before autohide takes effect, so wait until that strip stays gone. */
    for (int i = 0; i < 40 && !dock_running(); i++) dock_pause();
    int saw = 0;
    int hidden = 0;
    for (int i = 0; i < 80; i++) {
        if (!dock_running()) {
            hidden = 0;
            dock_pause();
            continue;
        }
        if (dock_showing()) {
            saw = 1;
            hidden = 0;
        } else {
            hidden++;
            /* Either the Dock flashed and then hid, or it stayed hidden after launch. */
            if (hidden >= 8 && (saw || i >= 24)) return;
        }
        dock_pause();
    }
}

int bb_place(int32_t top, int32_t hide_dock) {
    bar_top = top;
    if (hide_dock && !dock_hidden) {
        NSDictionary *dock = [[NSUserDefaults standardUserDefaults] persistentDomainForName:@"com.apple.dock"];
        dock_was = [dock[@"autohide"] boolValue] ? 1 : 0;
        dock_delay_was = dock[@"autohide-delay"] ? [dock[@"autohide-delay"] doubleValue] : 0.5;
        /* Restarting Dock while it is already hidden flashes a black frame. */
        if (!(dock_was && dock_delay_was >= 999.0 && !dock_showing())) dock_autohide(1);
        dock_hidden = 1;
        dock_wait_hidden();
    } else if (!hide_dock && dock_hidden) {
        bb_restore();
    }
    place_window();
    bar_placed = 1;
    if (!bar_shown) conceal_bar();
    show_bar();
    return 0;
}

void bb_restore(void) {
    if (!dock_hidden) return;
    dock_autohide(dock_was > 0);
    dock_hidden = 0;
    place_window();
}

static void scan_apps(NSString *dir, uint8_t *buf, uint64_t cap, int *at) {
    NSArray *items = [[NSFileManager defaultManager] contentsOfDirectoryAtPath:dir error:nil];
    for (NSString *name in items) {
        if (![name.pathExtension.lowercaseString isEqualToString:@"app"]) continue;
        NSString *path = [dir stringByAppendingPathComponent:name];
        NSString *label = [name stringByDeletingPathExtension];
        char line[1024];
        snprintf(line, sizeof line, "%s\t%s\n", label.UTF8String, path.UTF8String);
        *at = append(buf, cap, *at, line);
    }
}

int bb_installed(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    int at = 0;
    scan_apps(@"/Applications", buf, cap, &at);
    scan_apps(@"/System/Applications", buf, cap, &at);
    scan_apps([NSHomeDirectory() stringByAppendingPathComponent:@"Applications"], buf, cap, &at);
    buf[at] = 0;
    return at;
}

int bb_windows(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    int at = 0;
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    NSArray *wins = CFBridgingRelease(list);
    pid_t front = [[NSWorkspace sharedWorkspace] frontmostApplication].processIdentifier;
    for (NSDictionary *w in wins) {
        int layer = [w[(id)kCGWindowLayer] intValue];
        if (layer != 0) continue;
        int pid = [w[(id)kCGWindowOwnerPID] intValue];
        if (pid == getpid()) continue;
        int wid = [w[(id)kCGWindowNumber] intValue];
        NSString *title = w[(id)kCGWindowName] ?: w[(id)kCGWindowOwnerName] ?: @"Window";
        if (title.length == 0) title = w[(id)kCGWindowOwnerName] ?: @"Window";
        char line[1024];
        snprintf(line, sizeof line, "%d\t%d\t%d\t0\t%s\n", wid, pid, pid == front ? 1 : 0, title.UTF8String);
        at = append(buf, cap, at, line);
    }
    buf[at] = 0;
    return at;
}

int bb_activate_window(int32_t wid) {
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionIncludingWindow, (CGWindowID)wid);
    NSArray *wins = CFBridgingRelease(list);
    if (wins.count == 0) return -1;
    int pid = [wins[0][(id)kCGWindowOwnerPID] intValue];
    return bb_activate(pid);
}

int bb_close_window(int32_t wid) {
    /* Public API cannot close another app's window without Accessibility AX. Try activate then Cmd+W is unsafe.
       Fall back to activating the owner; closing is done when AX is available. */
    return bb_activate_window(wid);
}

/* bb_preview lives in more.m */

int bb_tray(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    int at = 0;
    for (NSRunningApplication *app in [[NSWorkspace sharedWorkspace] runningApplications]) {
        if ([app activationPolicy] != NSApplicationActivationPolicyAccessory) continue;
        if (app.processIdentifier == getpid()) continue;
        NSString *name = app.localizedName ?: @"Menu";
        char line[512];
        snprintf(line, sizeof line, "%d\t%s\n", (int)app.processIdentifier, name.UTF8String);
        at = append(buf, cap, at, line);
    }
    buf[at] = 0;
    return at;
}

int bb_tray_click(int32_t id) { return bb_activate(id); }

int bb_clip_seq(void) { return (int)[NSPasteboard generalPasteboard].changeCount; }

int bb_clip_get(uint8_t *buf, uint64_t cap) {
    NSString *s = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString] ?: @"";
    return copy_out(buf, cap, s);
}

int bb_clip_set(const uint8_t *s, uint64_t n) {
    if (!s) return -1;
    char tmp[8192];
    if (n >= sizeof tmp) n = sizeof tmp - 1;
    memcpy(tmp, s, n); tmp[n] = 0;
    NSPasteboard *pb = [NSPasteboard generalPasteboard];
    [pb clearContents];
    [pb setString:[NSString stringWithUTF8String:tmp] forType:NSPasteboardTypeString];
    return 0;
}

int bb_home(uint8_t *buf, uint64_t cap) {
    NSString *dir = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/BloodBar"];
    [[NSFileManager defaultManager] createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
    return copy_out(buf, cap, dir);
}

static int path_of(const uint8_t *path, uint64_t n, char *out, size_t cap) {
    if (!path || n == 0 || n >= cap) return -1;
    memcpy(out, path, n); out[n] = 0;
    return 0;
}

int bb_read(const uint8_t *path, uint64_t n, uint8_t *buf, uint64_t cap) {
    char name[1024];
    if (path_of(path, n, name, sizeof name) != 0 || !buf || cap < 2) return -1;
    FILE *f = fopen(name, "rb");
    if (!f) { buf[0] = 0; return 0; }
    size_t r = fread(buf, 1, cap - 1, f);
    fclose(f);
    buf[r] = 0;
    return (int)r;
}

int bb_write(const uint8_t *path, uint64_t n, const uint8_t *buf, uint64_t cap) {
    char name[1024];
    if (path_of(path, n, name, sizeof name) != 0) return -1;
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", name);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    fwrite(buf, 1, cap, f);
    fclose(f);
    rename(tmp, name);
    return 0;
}

static AudioDeviceID default_out(void) {
    AudioDeviceID dev = 0; UInt32 size = sizeof dev;
    AudioObjectPropertyAddress addr = { kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    AudioObjectGetPropertyData(kAudioObjectSystemObject, &addr, 0, NULL, &size, &dev);
    return dev;
}

int bb_volume_get(void) {
    AudioDeviceID dev = default_out();
    Float32 vol = 0; UInt32 size = sizeof vol;
    AudioObjectPropertyAddress addr = { kAudioDevicePropertyVolumeScalar, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
    if (AudioObjectGetPropertyData(dev, &addr, 0, NULL, &size, &vol) != noErr) {
        addr.mElement = 1;
        AudioObjectGetPropertyData(dev, &addr, 0, NULL, &size, &vol);
    }
    return (int)(vol * 100.f + 0.5f);
}

int bb_volume_set(int32_t v) {
    AudioDeviceID dev = default_out();
    if (v < 0) {
        UInt32 mute = 1; UInt32 size = sizeof mute;
        AudioObjectPropertyAddress addr = { kAudioDevicePropertyMute, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
        AudioObjectSetPropertyData(dev, &addr, 0, NULL, size, &mute);
        return 0;
    }
    Float32 vol = v / 100.f; UInt32 size = sizeof vol;
    AudioObjectPropertyAddress addr = { kAudioDevicePropertyVolumeScalar, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
    if (AudioObjectSetPropertyData(dev, &addr, 0, NULL, size, &vol) != noErr) {
        addr.mElement = 1; AudioObjectSetPropertyData(dev, &addr, 0, NULL, size, &vol);
        addr.mElement = 2; AudioObjectSetPropertyData(dev, &addr, 0, NULL, size, &vol);
    }
    UInt32 mute = 0;
    AudioObjectPropertyAddress mad = { kAudioDevicePropertyMute, kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain };
    AudioObjectSetPropertyData(dev, &mad, 0, NULL, sizeof mute, &mute);
    return 0;
}

int bb_bright_get(void) {
    void *h = dlopen("/System/Library/PrivateFrameworks/DisplayServices.framework/DisplayServices", RTLD_LAZY);
    if (!h) return 50;
    float (*get)(CGDirectDisplayID, float *) = dlsym(h, "DisplayServicesGetBrightness");
    float v = 0.5f;
    if (get) get(CGMainDisplayID(), &v);
    dlclose(h);
    return (int)(v * 100.f + 0.5f);
}

int bb_bright_set(int32_t v) {
    void *h = dlopen("/System/Library/PrivateFrameworks/DisplayServices.framework/DisplayServices", RTLD_LAZY);
    if (!h) return -1;
    int (*set)(CGDirectDisplayID, float) = dlsym(h, "DisplayServicesSetBrightness");
    int ok = set ? set(CGMainDisplayID(), v / 100.f) : -1;
    dlclose(h);
    return ok == 0 ? 0 : -1;
}

int bb_wifi(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    CWWiFiClient *client = [CWWiFiClient sharedWiFiClient];
    CWInterface *iface = client.interface;
    int at = 0;
    char line[256];
    snprintf(line, sizeof line, "%d\t%s\t%d\n", iface.powerOn ? 1 : 0, iface.ssid.UTF8String ?: "", (int)iface.rssiValue);
    at = append(buf, cap, at, line);
    /* A live scan can block for many seconds. The current network is enough for the panel. */
    buf[at] = 0;
    return at;
}

int bb_wifi_power(int32_t on) {
    NSError *err = nil;
    return [[CWWiFiClient sharedWiFiClient].interface setPower:on ? YES : NO error:&err] ? 0 : -1;
}

/* bb_bt lives in more.m */

int bb_bt_power(int32_t on) {
    (void)on;
    /* Power toggle needs IOBluetooth private preference on modern macOS. */
    return -1;
}

int bb_dark_get(void) {
    NSString *style = [[NSUserDefaults standardUserDefaults] stringForKey:@"AppleInterfaceStyle"];
    return [style isEqualToString:@"Dark"] ? 1 : 0;
}

int bb_dark_set(int32_t on) {
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/usr/bin/osascript";
    t.arguments = @[@"-e", on ? @"tell application \"System Events\" to tell appearance preferences to set dark mode to true"
                              : @"tell application \"System Events\" to tell appearance preferences to set dark mode to false"];
    [t launch];
    return 0;
}

int bb_stats(uint8_t *buf, uint64_t cap) {
    host_cpu_load_info_data_t cpu; mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    static uint64_t last_busy, last_total;
    int cpu_pct = 0;
    if (host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO, (host_info_t)&cpu, &count) == KERN_SUCCESS) {
        uint64_t busy = cpu.cpu_ticks[CPU_STATE_USER] + cpu.cpu_ticks[CPU_STATE_SYSTEM] + cpu.cpu_ticks[CPU_STATE_NICE];
        uint64_t total = busy + cpu.cpu_ticks[CPU_STATE_IDLE];
        if (last_total && total > last_total) cpu_pct = (int)((busy - last_busy) * 100 / (total - last_total));
        last_busy = busy; last_total = total;
    }
    int64_t mem = 0; size_t sz = sizeof mem;
    sysctlbyname("hw.memsize", &mem, &sz, NULL, 0);
    vm_statistics64_data_t vm; mach_msg_type_number_t vc = HOST_VM_INFO64_COUNT;
    int mem_pct = 0;
    if (host_statistics64(mach_host_self(), HOST_VM_INFO64, (host_info64_t)&vm, &vc) == KERN_SUCCESS && mem > 0) {
        uint64_t used = ((uint64_t)vm.active_count + vm.wire_count + vm.compressor_page_count) * vm_page_size;
        mem_pct = (int)(used * 100 / (uint64_t)mem);
    }
    struct statfs st; int disk_pct = 0;
    if (statfs("/", &st) == 0 && st.f_blocks) disk_pct = (int)((st.f_blocks - st.f_bfree) * 100 / st.f_blocks);
    int battery = -1, charging = 0;
    CFTypeRef blob = IOPSCopyPowerSourcesInfo();
    CFArrayRef list = IOPSCopyPowerSourcesList(blob);
    if (list && CFArrayGetCount(list) > 0) {
        CFDictionaryRef d = IOPSGetPowerSourceDescription(blob, CFArrayGetValueAtIndex(list, 0));
        CFNumberRef n = d ? CFDictionaryGetValue(d, CFSTR(kIOPSCurrentCapacityKey)) : NULL;
        if (n) CFNumberGetValue(n, kCFNumberIntType, &battery);
        CFStringRef state = d ? CFDictionaryGetValue(d, CFSTR(kIOPSPowerSourceStateKey)) : NULL;
        charging = state && CFStringCompare(state, CFSTR(kIOPSACPowerValue), 0) == kCFCompareEqualTo;
    }
    if (list) CFRelease(list);
    if (blob) CFRelease(blob);
    char line[128];
    int free_gb = 0;
    if (statfs("/", &st) == 0) free_gb = (int)((uint64_t)st.f_bavail * st.f_bsize / 1000000000ull);
    snprintf(line, sizeof line, "%d\t%d\t%d\t%d\t%d\t0\t%d\n", cpu_pct, mem_pct, disk_pct, battery, charging, free_gb);
    return copy_out(buf, cap, [NSString stringWithUTF8String:line]);
}

int bb_dock(uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    NSDictionary *dock = [[NSUserDefaults standardUserDefaults] persistentDomainForName:@"com.apple.dock"];
    NSArray *apps = dock[@"persistent-apps"];
    NSMutableString *out = [NSMutableString string];
    for (NSDictionary *item in apps) {
        NSDictionary *tile = item[@"tile-data"];
        NSString *url = tile[@"file-data"][@"_CFURLString"];
        if (url.length == 0) continue;
        NSURL *u = [NSURL URLWithString:url];
        NSString *path = u.path ?: url;
        if ([path hasPrefix:@"file:"]) path = [NSURL URLWithString:path].path ?: path;
        if ([path hasSuffix:@"/"]) path = [path substringToIndex:path.length - 1];
        NSString *cryptex = @"/System/Volumes/Preboot/Cryptexes/App";
        if ([path hasPrefix:cryptex]) path = [path substringFromIndex:cryptex.length];
        if (![[NSFileManager defaultManager] fileExistsAtPath:path]) {
            NSString *name = path.lastPathComponent;
            NSString *sys = [@"/System/Applications" stringByAppendingPathComponent:name];
            NSString *apps = [@"/Applications" stringByAppendingPathComponent:name];
            if ([[NSFileManager defaultManager] fileExistsAtPath:sys]) path = sys;
            else if ([[NSFileManager defaultManager] fileExistsAtPath:apps]) path = apps;
        }
        if (path.length) [out appendFormat:@"%@\n", path];
    }
    return copy_out(buf, cap, out);
}

static const char *permit_word(int state) {
    if (state > 0) return "yes";
    if (state < 0) return "no";
    return "ask";
}

static void wake_target(NSString *bundle) {
    if ([NSRunningApplication runningApplicationsWithBundleIdentifier:bundle].count) return;
    NSURL *url = [[NSWorkspace sharedWorkspace] URLForApplicationWithBundleIdentifier:bundle];
    if (!url) return;
    NSWorkspaceOpenConfiguration *cfg = [NSWorkspaceOpenConfiguration configuration];
    cfg.activates = NO;
    cfg.addsToRecentItems = NO;
    dispatch_semaphore_t sem = dispatch_semaphore_create(0);
    [[NSWorkspace sharedWorkspace] openApplicationAtURL:url configuration:cfg completionHandler:^(NSRunningApplication *app, NSError *err) {
        (void)app; (void)err;
        dispatch_semaphore_signal(sem);
    }];
    dispatch_semaphore_wait(sem, dispatch_time(DISPATCH_TIME_NOW, 4 * NSEC_PER_SEC));
}

static int events_one(NSString *bundle, int ask) {
    /* The prompt does not appear while the target is closed. */
    if (ask) wake_target(bundle);
    NSAppleEventDescriptor *target = [NSAppleEventDescriptor descriptorWithBundleIdentifier:bundle];
    OSStatus st = AEDeterminePermissionToAutomateTarget(target.aeDesc, typeWildCard, typeWildCard, ask ? true : false);
    if (st == noErr) return 1;
    if (st == errAEEventNotPermitted) return -1;
    /* askUserIfNeeded is false here. A closed Music, Spotify, or Mail returns procNotFound: granted, and not running. */
    if (!ask && st == procNotFound) return 1;
    return 0;
}

static int events_state(int ask) {
    int music = events_one(@"com.apple.Music", ask);
    int mail = events_one(@"com.apple.mail", ask);
    int spotify = 1;
    if ([[NSWorkspace sharedWorkspace] URLForApplicationWithBundleIdentifier:@"com.spotify.client"]) {
        spotify = events_one(@"com.spotify.client", ask);
    }
    if (music > 0 && mail > 0 && spotify > 0) return 1;
    if (music < 0 || mail < 0 || spotify < 0) return -1;
    return 0;
}

int bb_events_ok(void) { return events_state(0) > 0 ? 1 : 0; }

static int bluetooth_state(void) {
    if (@available(macOS 10.15, *)) {
        /* Welcome status follows CBManager.authorization. After the prompt the
           class value can lag, so the manager and the saved grant fill in. */
        CBManagerAuthorization auth = CBCentralManager.authorization;
        int result = 0;
        if (auth == CBManagerAuthorizationAllowedAlways) result = 1;
        else if (auth == CBManagerAuthorizationDenied || auth == CBManagerAuthorizationRestricted) result = -1;
        else if (radio) {
            if (radio.state == CBManagerStateUnauthorized) result = -1;
            else if (radio.state == CBManagerStatePoweredOn || radio.state == CBManagerStatePoweredOff || radio.state == CBManagerStateResetting || radio.state == CBManagerStateUnsupported) result = 1;
        }
        if (result == 0) result = bt_tcc_state();
        if (result == 0) result = bt_flag_read();
        if (result != 0) bt_flag_write(result);
        return result;
    }
    return 1;
}

int bb_permit(uint8_t *buf, uint64_t cap) {
    if (AXIsProcessTrusted() && !tap) install_tap();
    bluetooth_poll();
    bluetooth_listen();
    /* Drop a cached welcome line as soon as Bluetooth changes, including while
       the prompt is still open, so Allow can flip the row on the next frame. */
    if (bluetooth_state() == bt_seen && bluetooth_state() != 0 && permit_cache[0] && bb_now() - permit_at < 0.4) return copy_out(buf, cap, [NSString stringWithUTF8String:permit_cache]);
    int access = AXIsProcessTrusted() ? 1 : 0;
    int screen = CGPreflightScreenCaptureAccess() ? 1 : 0;
    snprintf(permit_cache, sizeof permit_cache, "os\tmac\naccessibility\t%s\nscreen\t%s\nevents\t%s\nbluetooth\t%s\n",
             permit_word(access), permit_word(screen), permit_word(events_state(0)), permit_word(bluetooth_state()));
    permit_at = bb_now();
    return copy_out(buf, cap, [NSString stringWithUTF8String:permit_cache]);
}

int bb_prompt_up(void) { return prompt_or_settings_up(); }

static int prompt_bundle(NSString *bid) {
    if (bid.length == 0) return 0;
    if ([bid containsString:@"universalAccessAuthWarn"]) return 1;
    if ([bid containsString:@"UserNotificationCenter"] || [bid containsString:@"tccd"]) return 1;
    if ([bid isEqualToString:@"com.apple.systempreferences"] || [bid isEqualToString:@"com.apple.Settings"]) return 1;
    return 0;
}

static int prompt_or_settings_up(void) {
    NSString *front = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @"";
    if (prompt_bundle(front)) return 1;
    /* The sheet's process can linger after Deny, so only an on-screen window counts. */
    /* Without Screen Recording, window titles are empty. The owner pid still maps to a bundle. */
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, kCGNullWindowID);
    if (!list) return 0;
    int found = 0;
    CFIndex n = CFArrayGetCount(list);
    for (CFIndex i = 0; i < n; i++) {
        NSDictionary *info = (__bridge NSDictionary *)CFArrayGetValueAtIndex(list, i);
        pid_t pid = [info[(id)kCGWindowOwnerPID] intValue];
        NSString *bid = [NSRunningApplication runningApplicationWithProcessIdentifier:pid].bundleIdentifier ?: @"";
        NSString *owner = info[(id)kCGWindowOwnerName] ?: @"";
        if (prompt_bundle(bid) || [owner containsString:@"universalAccess"] || [owner containsString:@"UserNotificationCenter"] || [owner isEqualToString:@"System Settings"]) {
            found = 1;
            break;
        }
    }
    CFRelease(list);
    return found;
}

static void drop_front(void) {
    /* Keep the floating bar visible. Empty pixels pass clicks through to the
       permission sheet, so the sheet does not need the bar to step behind. */
    level_dropped = 0;
    [win setLevel:NSFloatingWindowLevel];
    if (bar_shown) [win orderFrontRegardless];
}

int bb_permit_ask(int32_t kind) {
    permit_forget();
    drop_front();
    /* The welcome steps aside on the frame just drawn. Show that frame before a
       permission call blocks the loop, or the sheet opens under the old panel. */
    [view display];
    [win displayIfNeeded];
    [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
    if (kind == 1) {
        NSDictionary *opts = @{(__bridge NSString *)kAXTrustedCheckOptionPrompt: @YES};
        AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)opts);
        if (AXIsProcessTrusted() && !tap) install_tap();
        return AXIsProcessTrusted() ? 1 : 0;
    }
    if (kind == 2) return CGRequestScreenCaptureAccess() ? 1 : 0;
    if (kind == 3) return events_state(1) > 0 ? 1 : 0;
    if (kind == 4) {
        bluetooth_ask();
        /* The prompt is asynchronous. Keep reading CBManager.authorization until
           the user answers, then drop the cached welcome text. */
        for (int i = 0; i < 200 && bluetooth_state() == 0; i++) {
            bluetooth_poll();
            [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
        }
        bluetooth_listen();
        bluetooth_poll();
        permit_forget();
        return bluetooth_state() > 0 ? 1 : 0;
    }
    return 0;
}

int bb_relaunch(void) {
    NSString *path = [[NSBundle mainBundle] bundlePath];
    if (path.length == 0) return -1;
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/bin/sh";
    t.arguments = @[@"-c", [NSString stringWithFormat:@"sleep 0.6; /usr/bin/open -n \"%@\"", path]];
    [t launch];
    return 0;
}

int bb_permit_open(int32_t kind) {
    permit_forget();
    drop_front();
    [view display];
    [win displayIfNeeded];
    NSString *pane = @"Privacy_Accessibility";
    if (kind == 2) pane = @"Privacy_ScreenCapture";
    else if (kind == 3) pane = @"Privacy_Automation";
    else if (kind == 4) pane = @"Privacy_Bluetooth";
    NSArray *tries = @[
        [NSString stringWithFormat:@"x-apple.systempreferences:com.apple.settings.PrivacySecurity.extension?%@", pane],
        [NSString stringWithFormat:@"x-apple.systempreferences:com.apple.preference.security?%@", pane]
    ];
    for (NSString *text in tries) {
        NSURL *url = [NSURL URLWithString:text];
        if (url && [[NSWorkspace sharedWorkspace] openURL:url]) {
            NSRunningApplication *settings = [NSRunningApplication runningApplicationsWithBundleIdentifier:@"com.apple.systempreferences"].firstObject;
            if (!settings) settings = [NSRunningApplication runningApplicationsWithBundleIdentifier:@"com.apple.Settings"].firstObject;
            [settings activateWithOptions:NSApplicationActivateIgnoringOtherApps];
            return 0;
        }
    }
    return -1;
}

int bb_power(int32_t op) {
    if (op == 1) {
        NSTask *t = [[NSTask alloc] init];
        t.launchPath = @"/System/Library/CoreServices/Menu Extras/User.menu/Contents/Resources/CGSession";
        t.arguments = @[@"-suspend"];
        [t launch];
        return 0;
    }
    if (op == 2) {
        NSTask *t = [[NSTask alloc] init];
        t.launchPath = @"/usr/bin/pmset";
        t.arguments = @[@"sleepnow"];
        [t launch];
        return 0;
    }
    return -1;
}
