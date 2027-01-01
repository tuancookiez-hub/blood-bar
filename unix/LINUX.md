# Linux notes for Blood Bar

The Linux backend lives in this folder with the macOS one. On X11 it is a dock: a borderless window, `_NET_WM_WINDOW_TYPE_DOCK`, `_NET_WM_STATE_ABOVE`, and `_NET_WM_STRUT_PARTIAL`. On Wayland compositors that offer `zwlr_layer_shell_v1` it is a layer surface anchored to the bottom, with an exclusive zone.

The shared Blood UI in `unix/src` draws the panels. This backend fills the calls in [NATIVE.md](NATIVE.md).

## Build

You need Blood 0.0.28, Clang, and development headers for X11, Xcomposite, Xfixes, D-Bus, GdkPixbuf, Wayland, EGL, FreeType, and Fontconfig.

```sh
sudo apt install libx11-dev libxcomposite-dev libxfixes-dev libdbus-1-dev libgdk-pixbuf-2.0-dev librsvg2-common libwayland-dev libegl-dev libgl-dev libfreetype-dev libfontconfig1-dev
curl -fsSL https://blood-lang.org/install.sh | sh
export PATH="$HOME/.blood/bin:$PATH"
cd unix
blood check
blood test --all-reaching
blood build --release -o ../dist/bloodbar
../dist/bloodbar --list
../dist/bloodbar
```

`BLOODBAR_X11=1` forces the X11 dock even when `WAYLAND_DISPLAY` is set.

## What works

Tried on Ubuntu 24.04 with Blood 0.0.28.

### X11, xfwm4

- The bar builds and docks. With a compositor selection (`_NET_WM_CM_S0`) it uses a 32-bit ARGB visual and writes premultiplied alpha, so the desktop shows through around the liquid. Without a compositor it falls back to the default visual and paints transparent pixels black.
- On this VM, picom owns the compositor selection but paints the redirected desktop black (no DRM device). The bar window itself is 32-bit with alpha 0 outside the liquid. A software composite of that buffer over the desktop shows the translucent result.
- Start lists installed `.desktop` applications. Choosing one runs its `Exec` line. Running windows are matched to desktop files, and theme icons are drawn on the app island.
- Pins are kept by the shared store under `~/.local/share/BloodBar/pins.txt`.
- The tray owns `org.kde.StatusNotifierWatcher` when that name is free, and falls back to the XEmbed `_NET_SYSTEM_TRAY_S0` selection. A test `bloodtray` icon docked and appeared in the Tray panel.
- Alt+Tab is grabbed with `XGrabKey` and opens the window switcher. xfwm4 also grabs Alt+Tab; the test session released that shortcut so the bar could take it.
- Hovering an app asks XComposite for the window pixmap and shows a thumbnail.
- Clipboard text is tracked with XFixes. Super+V opens the history. The shared store keeps `clips.txt`.
- Quick settings read PulseAudio/PipeWire volume, backlight or logind brightness, NetworkManager, and BlueZ. This VM has a PulseAudio null sink, no backlight, no Wi-Fi device, and no Bluetooth controller.
- The dock surface is 720 px tall, the same as the macOS bar, so the shared Start and quick-settings panels fit above the liquid. The strut reserves that height.

### Wayland

- Headless Sway and headless labwc both accepted the layer-shell surface. The bar drew, and the compositor background showed around the liquid.
- Window lists, tray docking, XComposite previews, and XGrabKey need an X11 connection. On a pure Wayland session those stay empty unless XWayland is also running.
- Global Alt+Tab on Wayland needs a compositor shortcut. The layer surface receives keys while it has keyboard focus.
- GNOME Shell 46 started headless. It does not offer `zwlr_layer_shell_v1`, and this headless session had no XWayland `DISPLAY`, so the bar refused to start.
- KWin 5.27 started headless on a virtual output. The bar was tried there as well; see the session log in the report.

## Look

Linux compiles `unix/native/blood.vert` and `blood.frag` with OpenGL and reads the picture back, the same distance field and lighting as the Windows shader. If OpenGL cannot start, `paint.c` draws the software fallback. The GLSL needed a few Linux compile fixes: constructor casts, a `main` entry, and vector lanes that Mesa accepts.

The shared unix UI keeps the Windows measures. Marks come from the user's icon theme, as described in [NATIVE.md](NATIVE.md). The Start mark is a blood drop with the same drips. Text is FreeType with Fontconfig at 13 px demibold. It asks for Segoe UI, then Segoe UI Variable Text, Inter, and Noto Sans. App icons come from the desktop files.

## What Linux cannot do the same way

1. Other apps' tray menus: StatusNotifier Activate is sent, but a full DBusMenu popup is not drawn.
2. Notification history: there is no public desktop-wide store like the macOS one.
3. Mail: no session-wide unread API. The call reports a local Evolution store only when that folder exists.
4. Replacing every desktop panel: the bar reserves a strut or exclusive zone. It does not unload GNOME Shell, Plasma, or xfce4-panel.
5. Brightness, Wi-Fi, and Bluetooth need the matching hardware and daemons. Missing ones return -1 or an empty list.

## Gaps shared with the unix bar

Windows 11 still has the full Direct3D bar. macOS and Linux share the unix UI. Music uses MPRIS when a player is on the session bus. Weather fetch is limited to Open-Meteo.
