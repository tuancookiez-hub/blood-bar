# Native interface for the unix bar

Blood in `unix/src` talks to the system only through `Host` in `unix/src/host.blood`. Every `bb_*` function is declared in `unix/native/host.h`.

## Liquid shader

The Windows bar draws `src/liquid/blood.hlsl`. The unix bar uses the same distance field and lighting.

- `unix/native/blood.metal` is that shader in Metal. macOS compiles it at runtime and `bb_paint` reads the picture back.
- `unix/native/blood.vert` and `unix/native/blood.frag` are the same shader in GLSL 330, for a Linux OpenGL or Vulkan path.
- The numbers are the 324 floats from `Goo.numbers`, laid out as `Bar` in the HLSL.
- If the GPU path cannot start, `unix/native/paint.c` still draws a software picture. That fallback is not the Windows look.

The shared UI still names marks with the Windows code points, so the layout stays one file. The glyph itself is chosen by the host:

- **macOS** `bb_sign` in `unix/native/signs_mac.m` draws the matching SF Symbol with `NSImage systemSymbolName`, at a size and weight that fit the bar. Text stays the Apple system font. macOS 26 does not vend the public `bluetooth` symbol, so that one mark is the Bluetooth rune when the symbol is missing.
- **Linux** `bb_sign` in `unix/native/signs_linux.c` maps the same code to a freedesktop symbolic name, such as `network-wireless-symbolic`, `audio-volume-high-symbolic`, `battery-good-symbolic`, `bluetooth-active-symbolic`, `mail-unread-symbolic`, and `pan-down-symbolic`. It looks the name up in the user's icon theme, then `hicolor`. If no theme has it, it draws the bundled fallback in `unix/native/icons`. Those fallbacks are original GPL-3.0 drawings. gdk-pixbuf loads the SVG, so the Linux build needs the SVG pixbuf loader (`librsvg2-common` on Debian and Ubuntu).

The Start mark on macOS and Linux is a blood drop with drips, drawn by `bb_mark` kind 11. The four-pane Windows logo stays only on Windows.

Linux can keep `bb_paint` and feed it the same 324 numbers.

- **macOS** implements the host calls in `unix/native/mac.m`, `unix/native/more.m`, `unix/native/gpu.m`, and `unix/native/signs_mac.m`.
- **Linux** implements the window, apps, clock, paint, and icon-theme calls in `unix/native/linux.c`, `unix/native/linux_apps.c`, `unix/native/draw_linux.c`, and `unix/native/signs_linux.c`. A missing icon draws nothing and must not crash.

Text lists are UTF-8 lines, fields separated by tabs, written into a caller buffer. The return value is the byte count, or `-1` on failure.

## Window and input

| Call | Meaning |
|---|---|
| `bb_open`, `bb_close`, `bb_present` | The bar window |
| `bb_poll` | One event: 1 move, 2 leave, 3 down, 4 up, 6 quit, 11 wheel, 13 key, 17 right, 18 switcher, 19 start key, 20 clipboard key |
| `bb_pointer` | Pointer in window pixels, and whether the left button is down |
| `bb_place(top, hide_dock)` | Bottom or top; on macOS, hide or show the Dock |
| `bb_restore` | Put the Dock (or Linux work area) back |

## Apps and windows

| Call | Meaning |
|---|---|
| `bb_apps` | Running apps: `pid, front, name, path` |
| `bb_installed` | Installed apps: `name, path` |
| `bb_windows` | Windows: `id, pid, front, mini, title` |
| `bb_activate(pid)` | Bring that app forward |
| `bb_activate_window(id)` | Bring that window forward |
| `bb_launch(path)` | Open an app or file |
| `bb_close_window(id)` | Close a window |
| `bb_preview(id, rgba, w, h)` | Fill a thumbnail, RGBA |

## Tray, clipboard, settings

| Call | Meaning |
|---|---|
| `bb_tray` | Menu-bar extras the host can see: `id, name` |
| `bb_tray_click(id)` | Activate that extra |
| `bb_clip_seq` | Pasteboard change count |
| `bb_clip_get` / `bb_clip_set` | Read or write plain text |
| `bb_home` | Folder for pins and settings |
| `bb_read` / `bb_write` | Whole-file read and write |

## Quick settings and stats

| Call | Meaning |
|---|---|
| `bb_volume_get` / `bb_volume_set` | Output volume 0..100, mute with a negative set |
| `bb_bright_get` / `bb_bright_set` | Main display brightness 0..100 |
| `bb_wifi` | `power, ssid, rssi` then nearby `ssid, rssi` lines |
| `bb_wifi_power(on)` | Turn Wi-Fi on or off |
| `bb_bt` | `power` then `name, connected` lines |
| `bb_bt_power(on)` | Turn Bluetooth on or off |
| `bb_dark_get` / `bb_dark_set` | Dark appearance |
| `bb_stats` | `cpu, mem, disk, battery, charging, net` as numbers |
| `bb_power(op)` | 1 lock, 2 sleep, 3 log out |
| `bb_media` | `title, artist, playing, app` from Music or Spotify |
| `bb_media_cmd(op)` | 1 play/pause, 2 next, 3 previous |
| `bb_fetch(url, path)` | curl to open-meteo only, writes a file |
| `bb_search(query)` | Spotlight files: `name, path` |
| `bb_notes` | notification store, if readable |
| `bb_mail` | Mail unread count and subjects |
| `bb_limits` | Claude Code `~/.claude.json` slices |
| `bb_dock` | Dock (or first-run) pin paths, one per line |
| `bb_permit` | `os` (`mac` or `linux`), then `accessibility`, `screen`, `events`, `bluetooth`, each `yes`, `no`, or `ask` |
| `bb_permit_ask(kind)` | Ask for permission 1 Accessibility, 2 Screen Recording, 3 Apple Events, 4 Bluetooth |
| `bb_permit_open(kind)` | Open that Privacy pane in System Settings |
| `bb_relaunch` | Open this app again, used after Screen Recording asks for a fresh start |
| `bb_prompt_up` | 1 while a permission sheet or System Settings is on screen |

## Permissions on macOS

- **Accessibility:** the Cmd+Tab switcher (`CGEventTap`) and raising some windows.
- **Screen Recording:** live window previews (`CGWindowListCreateImage`).
- **Bluetooth:** listing devices on recent macOS. Run `unix/macos/bundle.sh` so the app has `NSBluetoothAlwaysUsageDescription`.
- **Apple Events:** Music, Spotify and Mail. The check uses `AEDeterminePermissionToAutomateTarget` with `askUserIfNeeded` false. `procNotFound` means the grant is there and the app is closed.
- **Dock:** while Hide the Dock is on, autohide delay stays long so the Dock does not slide up at the bottom edge or during an app launch. The wallpaper window is not treated as the Dock.
- **Full Disk Access:** the notification store under `~/Library/Group Containers/group.com.apple.usernotifications`.

Without those grants the bar still runs. Previews say that Screen Recording is needed, and the switcher does not steal Cmd+Tab. The music island and other extra islands stay closed until the welcome is finished, including while a permission sheet is up. A panel stays hidden until it is large enough for its contents, so Start does not flash an empty red square.

## What macOS cannot do

- Other apps' menu-bar extras cannot be clicked through a public API the way Windows tray icons can. The bar lists accessory apps and its own status item.
- Per-app volume needs private audio APIs or a HAL plugin. The bar controls the system output.
- Replacing the Dock completely is not a public API. The setting hides the Dock and puts the bar in its place; a guard restores the Dock when the bar ends.
