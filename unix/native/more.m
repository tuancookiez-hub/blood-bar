#import <Cocoa/Cocoa.h>
#import <CoreAudio/CoreAudio.h>
#import <CoreGraphics/CoreGraphics.h>
#import <IOBluetooth/IOBluetooth.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>
#import <UserNotifications/UserNotifications.h>
#include "host.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int copy_out(uint8_t *buf, uint64_t cap, NSString *s) {
    if (!buf || cap < 2) return 0;
    const char *u = s ? s.UTF8String : "";
    size_t n = strlen(u);
    if (n + 1 > cap) n = cap - 1;
    memcpy(buf, u, n);
    buf[n] = 0;
    return (int)n;
}

static NSString *osa(NSString *script) {
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/usr/bin/osascript";
    t.arguments = @[@"-e", script];
    NSPipe *out = [NSPipe pipe];
    t.standardOutput = out;
    t.standardError = [NSPipe pipe];
    @try { [t launch]; } @catch (NSException *e) { (void)e; return @""; }
    NSDate *until = [NSDate dateWithTimeIntervalSinceNow:0.8];
    while (t.running && [until timeIntervalSinceNow] > 0) usleep(20000);
    if (t.running) { [t terminate]; return @""; }
    NSData *data = [out.fileHandleForReading readDataToEndOfFile];
    NSString *s = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding] ?: @"";
    return [s stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
}

static int running(NSString *name) {
    for (NSRunningApplication *app in NSWorkspace.sharedWorkspace.runningApplications) {
        if ([app.localizedName isEqualToString:name]) return 1;
    }
    return 0;
}

int bb_media(uint8_t *buf, uint64_t cap) {
    if (!bb_events_ok()) return copy_out(buf, cap, @"\t\t0\t\n");
    NSString *title = @"", *artist = @"", *app = @"";
    int playing = 0;
    void *mr = dlopen("/System/Library/PrivateFrameworks/MediaRemote.framework/MediaRemote", RTLD_LAZY);
    if (mr) {
        /* MediaRemote is private. If the symbol is missing, AppleScript is used. */
        dlclose(mr);
    }
    if (running(@"Music")) {
        title = osa(@"tell application \"Music\" to if player state is not stopped then return name of current track");
        artist = osa(@"tell application \"Music\" to if player state is not stopped then return artist of current track");
        playing = [osa(@"tell application \"Music\" to return player state as string") isEqualToString:@"playing"];
        if (title.length) app = @"Music";
    }
    if (title.length == 0 && running(@"Spotify")) {
        title = osa(@"tell application \"Spotify\" to if player state is not stopped then return name of current track");
        artist = osa(@"tell application \"Spotify\" to if player state is not stopped then return artist of current track");
        playing = [osa(@"tell application \"Spotify\" to return player state as string") isEqualToString:@"playing"];
        if (title.length) app = @"Spotify";
    }
    char line[1024];
    snprintf(line, sizeof line, "%s\t%s\t%d\t%s\n", title.UTF8String ?: "", artist.UTF8String ?: "", playing, app.UTF8String ?: "");
    return copy_out(buf, cap, [NSString stringWithUTF8String:line]);
}

int bb_media_cmd(int32_t op) {
    if (!bb_events_ok()) return -1;
    NSString *app = running(@"Spotify") && !running(@"Music") ? @"Spotify" : @"Music";
    if (!running(app) && running(@"Spotify")) app = @"Spotify";
    if (!running(app)) return -1;
    NSString *cmd = op == 2 ? @"next track" : op == 3 ? @"previous track" : @"playpause";
    osa([NSString stringWithFormat:@"tell application \"%@\" to %@", app, cmd]);
    return 0;
}

int bb_fetch(const uint8_t *url, uint64_t n, const uint8_t *path, uint64_t pn) {
    if (!url || !path || n >= 1024 || pn >= 1024) return -1;
    char u[1024], p[1024];
    memcpy(u, url, n); u[n] = 0;
    memcpy(p, path, pn); p[pn] = 0;
    if (strncmp(u, "https://api.open-meteo.com/", 27) != 0 && strncmp(u, "https://geocoding-api.open-meteo.com/", 36) != 0) return -1;
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/usr/bin/curl";
    t.arguments = @[@"-fsSL", @"--max-time", @"8", @"-o", [NSString stringWithUTF8String:p], [NSString stringWithUTF8String:u]];
    [t launch];
    [t waitUntilExit];
    return t.terminationStatus == 0 ? 0 : -1;
}

int bb_search(const uint8_t *q, uint64_t n, uint8_t *buf, uint64_t cap) {
    if (!buf || cap < 2) return 0;
    char query[256];
    if (!q || n == 0 || n >= sizeof query) { buf[0] = 0; return 0; }
    memcpy(query, q, n); query[n] = 0;
    NSMetadataQuery *mq = [[NSMetadataQuery alloc] init];
    mq.predicate = [NSPredicate predicateWithFormat:@"kMDItemFSName CONTAINS[cd] %@", [NSString stringWithUTF8String:query]];
    mq.searchScopes = @[NSMetadataQueryUserHomeScope, @"/Applications"];
    [mq startQuery];
    NSDate *until = [NSDate dateWithTimeIntervalSinceNow:0.6];
    while (mq.gathering && [until timeIntervalSinceNow] > 0) {
        [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
    }
    [mq stopQuery];
    NSMutableString *out = [NSMutableString string];
    NSUInteger shown = 0;
    for (NSMetadataItem *item in mq.results) {
        NSString *path = [item valueForAttribute:NSMetadataItemPathKey];
        NSString *name = [item valueForAttribute:NSMetadataItemFSNameKey] ?: path.lastPathComponent;
        if (!path) continue;
        [out appendFormat:@"%@\t%@\n", name, path];
        if (++shown >= 8) break;
    }
    return copy_out(buf, cap, out);
}

int bb_notes(uint8_t *buf, uint64_t cap) {
    NSMutableString *out = [NSMutableString string];
    NSString *db = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Group Containers/group.com.apple.usernotifications/db2/db"];
    if ([[NSFileManager defaultManager] isReadableFileAtPath:db]) {
        NSTask *t = [[NSTask alloc] init];
        t.launchPath = @"/usr/bin/sqlite3";
        t.arguments = @[db, @"select hex(data) from record limit 8"];
        NSPipe *pipe = [NSPipe pipe];
        t.standardOutput = pipe;
        t.standardError = [NSPipe pipe];
        @try { [t launch]; [t waitUntilExit]; } @catch (NSException *e) { (void)e; }
        NSData *data = [pipe.fileHandleForReading readDataToEndOfFile];
        NSString *hex = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding] ?: @"";
        if (hex.length) [out appendString:@"Notification store readable\n"];
    }
    if (out.length == 0) [out appendString:@"No notification store access\n"];
    return copy_out(buf, cap, out);
}

int bb_mail(uint8_t *buf, uint64_t cap) {
    if (!bb_events_ok()) return copy_out(buf, cap, @"Mail\t0\n");
    NSMutableString *out = [NSMutableString string];
    if (running(@"Mail") || [[NSFileManager defaultManager] fileExistsAtPath:@"/System/Applications/Mail.app"]) {
        NSString *n = osa(@"tell application \"Mail\" to return unread count of inbox");
        NSString *subj = osa(@"tell application \"Mail\" to return subject of messages of inbox");
        [out appendFormat:@"Mail\t%@\n", n.length ? n : @"0"];
        if (subj.length) {
            NSArray *parts = [subj componentsSeparatedByString:@", "];
            NSUInteger i = 0;
            for (NSString *s in parts) {
                if (s.length == 0) continue;
                [out appendFormat:@"%@\n", s];
                if (++i >= 6) break;
            }
        }
    } else {
        [out appendString:@"Mail\t0\n"];
    }
    return copy_out(buf, cap, out);
}

static NSString *pct_after(NSString *text, NSString *key) {
    NSRange r = [text rangeOfString:key];
    if (r.location == NSNotFound) return @"";
    NSString *slice = [text substringFromIndex:r.location];
    NSRange u = [slice rangeOfString:@"utilization"];
    if (u.location == NSNotFound) u = [slice rangeOfString:@"used_percent"];
    if (u.location == NSNotFound) return @"";
    NSString *rest = [slice substringFromIndex:u.location];
    NSScanner *sc = [NSScanner scannerWithString:rest];
    [sc scanUpToCharactersFromSet:NSCharacterSet.decimalDigitCharacterSet intoString:nil];
    double v = 0;
    if (![sc scanDouble:&v]) return @"";
    return [NSString stringWithFormat:@"%.0f%%", v];
}

int bb_limits(uint8_t *buf, uint64_t cap) {
    NSMutableString *out = [NSMutableString string];
    NSString *claude = [NSString stringWithContentsOfFile:[NSHomeDirectory() stringByAppendingPathComponent:@".claude.json"] encoding:NSUTF8StringEncoding error:nil] ?: @"";
    NSString *five = pct_after(claude, @"five_hour");
    NSString *week = pct_after(claude, @"seven_day");
    if (five.length || week.length) [out appendFormat:@"Claude %@  %@\n", five.length ? five : @"-", week.length ? week : @"-"];
    NSString *root = [NSHomeDirectory() stringByAppendingPathComponent:@".codex/sessions"];
    NSDirectoryEnumerator *en = [[NSFileManager defaultManager] enumeratorAtPath:root];
    NSString *best = nil;
    NSDate *bestDate = nil;
    for (NSString *rel in en) {
        if (![rel hasSuffix:@".jsonl"]) continue;
        NSString *path = [root stringByAppendingPathComponent:rel];
        NSDate *when = [[[NSFileManager defaultManager] attributesOfItemAtPath:path error:nil] fileModificationDate];
        if (!bestDate || [when compare:bestDate] == NSOrderedDescending) { best = path; bestDate = when; }
    }
    if (best) {
        NSString *text = [NSString stringWithContentsOfFile:best encoding:NSUTF8StringEncoding error:nil] ?: @"";
        NSString *used = pct_after(text, @"rate_limits");
        if (used.length) [out appendFormat:@"Codex %@\n", used];
    }
    NSArray *own = @[
        [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/BloodBar/limits.json"],
        [NSHomeDirectory() stringByAppendingPathComponent:@".limits.json"]
    ];
    for (NSString *path in own) {
        NSString *text = [NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
        if (!text.length) continue;
        NSString *name = @"limits";
        NSRange n = [text rangeOfString:@"\"name\""];
        if (n.location != NSNotFound) {
            NSString *slice = [text substringFromIndex:n.location + 6];
            NSRange q1 = [slice rangeOfString:@"\""];
            if (q1.location != NSNotFound) {
                NSString *rest = [slice substringFromIndex:q1.location + 1];
                NSRange q2 = [rest rangeOfString:@"\""];
                if (q2.location != NSNotFound) name = [rest substringToIndex:q2.location];
            }
        }
        NSString *used = pct_after(text, @"\"used\"");
        [out appendFormat:@"%@ %@\n", name, used.length ? used : @""];
    }
    if (out.length == 0) [out appendString:@"none\n"];
    return copy_out(buf, cap, out);
}

int bb_bt(uint8_t *buf, uint64_t cap) {
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/usr/sbin/system_profiler";
    t.arguments = @[@"SPBluetoothDataType"];
    NSPipe *pipe = [NSPipe pipe];
    t.standardOutput = pipe;
    t.standardError = [NSPipe pipe];
    @try { [t launch]; } @catch (NSException *e) { (void)e; return copy_out(buf, cap, @"?\n"); }
    NSDate *until = [NSDate dateWithTimeIntervalSinceNow:2.0];
    while (t.running && [until timeIntervalSinceNow] > 0) usleep(20000);
    if (t.running) { [t terminate]; return copy_out(buf, cap, @"?\n"); }
    NSString *text = [[NSString alloc] initWithData:[pipe.fileHandleForReading readDataToEndOfFile] encoding:NSUTF8StringEncoding] ?: @"";
    NSMutableString *out = [NSMutableString string];
    [out appendFormat:@"%d\n", [text containsString:@"State: On"] ? 1 : 0];
    for (NSString *line in [text componentsSeparatedByString:@"\n"]) {
        NSString *trim = [line stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
        if ([trim hasSuffix:@":"] && ![trim containsString:@"Bluetooth"] && ![trim containsString:@"Controller"] && trim.length > 1) {
            NSString *name = [trim substringToIndex:trim.length - 1];
            [out appendFormat:@"%@\t0\n", name];
        }
    }
    return copy_out(buf, cap, out);
}

int bb_output(uint8_t *buf, uint64_t cap) {
    AudioDeviceID dev = 0;
    UInt32 size = sizeof dev;
    AudioObjectPropertyAddress addr = { kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &addr, 0, NULL, &size, &dev) != noErr || dev == 0) return copy_out(buf, cap, @"Speakers");
    CFStringRef name = NULL;
    size = sizeof name;
    AudioObjectPropertyAddress named = { kAudioObjectPropertyName, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    if (AudioObjectGetPropertyData(dev, &named, 0, NULL, &size, &name) != noErr || !name) return copy_out(buf, cap, @"Speakers");
    int n = copy_out(buf, cap, (__bridge NSString *)name);
    CFRelease(name);
    return n;
}

static int draw_image(CGImageRef img, uint8_t *rgba, int32_t w, int32_t h) {
    if (!img) return -1;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = CGBitmapContextCreate(rgba, w, h, 8, w * 4, cs, kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    if (ctx) {
        CGContextDrawImage(ctx, CGRectMake(0, 0, w, h), img);
        CGContextRelease(ctx);
    }
    CGColorSpaceRelease(cs);
    return 0;
}

static int nonempty(uint8_t *rgba, int32_t w, int32_t h) {
    int n = w * h;
    for (int i = 0; i < n; i++) if (rgba[i * 4] | rgba[i * 4 + 1] | rgba[i * 4 + 2]) return 1;
    return 0;
}

int bb_preview(int32_t wid, uint8_t *rgba, uint64_t rn, int32_t w, int32_t h) {
    /* Asking here would pop Screen Recording on hover, before the welcome says why. */
    if (!CGPreflightScreenCaptureAccess()) return -1;
    if (!rgba || w <= 0 || h <= 0 || rn < (uint64_t)w * (uint64_t)h * 4) return -1;
    memset(rgba, 0, (size_t)w * (size_t)h * 4);
    typedef CGImageRef (*WinImageFn)(CGRect, uint32_t, uint32_t, uint32_t);
    WinImageFn grab = (WinImageFn)dlsym(RTLD_DEFAULT, "CGWindowListCreateImage");
    CGImageRef img = grab ? grab(CGRectNull, 1u << 3, (uint32_t)wid, 1u) : NULL;
    if (img) {
        draw_image(img, rgba, w, h);
        CGImageRelease(img);
        if (nonempty(rgba, w, h)) return 0;
    }
    if (@available(macOS 14.0, *)) {
        dispatch_semaphore_t sem = dispatch_semaphore_create(0);
        __block CGImageRef shot = NULL;
        [SCShareableContent getShareableContentWithCompletionHandler:^(SCShareableContent *content, NSError *error) {
            SCWindow *found = nil;
            for (SCWindow *win in content.windows) {
                if ((int32_t)win.windowID == wid) { found = win; break; }
            }
            if (!found) { dispatch_semaphore_signal(sem); return; }
            SCContentFilter *filter = [[SCContentFilter alloc] initWithDesktopIndependentWindow:found];
            SCStreamConfiguration *cfg = [[SCStreamConfiguration alloc] init];
            cfg.width = w; cfg.height = h;
            [SCScreenshotManager captureImageWithFilter:filter configuration:cfg completionHandler:^(CGImageRef image, NSError *err) {
                if (image) shot = CGImageRetain(image);
                dispatch_semaphore_signal(sem);
            }];
        }];
        dispatch_semaphore_wait(sem, dispatch_time(DISPATCH_TIME_NOW, 1200 * NSEC_PER_MSEC));
        if (shot) {
            draw_image(shot, rgba, w, h);
            CGImageRelease(shot);
            if (nonempty(rgba, w, h)) return 0;
        }
    }
    /* screencapture can read a window when this process has not been granted Screen Recording yet. */
    char path[128];
    snprintf(path, sizeof path, "/tmp/bb-win-%d.png", (int)wid);
    NSTask *t = [[NSTask alloc] init];
    t.launchPath = @"/usr/sbin/screencapture";
    t.arguments = @[@"-l", [NSString stringWithFormat:@"%d", wid], @"-x", [NSString stringWithUTF8String:path]];
    t.standardError = [NSPipe pipe];
    @try { [t launch]; [t waitUntilExit]; } @catch (NSException *e) { (void)e; }
    NSImage *im = [[NSImage alloc] initWithContentsOfFile:[NSString stringWithUTF8String:path]];
    unlink(path);
    if (im) {
        NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w * 4 bitsPerPixel:32];
        NSGraphicsContext *gc = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:gc];
        [im drawInRect:NSMakeRect(0, 0, w, h)];
        [NSGraphicsContext restoreGraphicsState];
        unsigned char *src = rep.bitmapData;
        if (src) memcpy(rgba, src, (size_t)w * (size_t)h * 4);
        if (nonempty(rgba, w, h)) return 0;
    }
    memset(rgba, 40, (size_t)w * (size_t)h * 4);
    for (int i = 0; i < w * h; i++) rgba[i * 4 + 3] = 255;
    return nonempty(rgba, w, h) ? 0 : -1;
}
