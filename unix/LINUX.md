# Linux notes for Blood Bar

The Linux backend lives in this folder with the macOS one. It is an X11 dock: a borderless window at the bottom of the screen, `_NET_WM_WINDOW_TYPE_DOCK`, `_NET_WM_STATE_ABOVE`, and `_NET_WM_STRUT_PARTIAL` so maximised windows can keep clear of it.

## Build

You need Blood 0.0.28, Clang, and the X11 development headers (`libx11-dev` on Debian/Ubuntu, `libX11-devel` on Fedora).

```sh
curl -fsSL https://blood-lang.org/install.sh | sh
export PATH="$HOME/.blood/bin:$PATH"
cd unix
blood check
blood test --all-reaching
blood build --release -o ../dist/bloodbar
../dist/bloodbar --list
../dist/bloodbar
```

On a Wayland session, this build talks to XWayland. `DISPLAY` must be set. A compositor with no XWayland will refuse to start and print that.

## What works

Tried on Ubuntu 24.04 with Blood 0.0.28, Xvfb, and xfwm4 (EWMH docks and struts):

- The bar builds, starts, and sits on the bottom edge of the screen.
- `_NET_WM_STRUT_PARTIAL` is honoured: `_NET_WORKAREA` shrinks by the 240 px dock, and a maximised xterm stops above it.
- The liquid bar draws, sticks to the pointer, and shows Start, open windows, and the clock.
- `--list` prints `_NET_CLIENT_LIST` windows. Window titles from `_NET_WM_NAME` / `XFetchName` are readable (`Term One`, `xclock`).
- Running apps show as icons. Hovering an icon shows the window name.
- Clicking an icon sends `_NET_ACTIVE_WINDOW` and raises that window.
- Clicking Start lists those windows. The clock shows the time and the date; clicking it shows the date above the island.
- Pointer coordinates match the drawn islands (X11 origin is top-left of the window).
- Right-click or `q` ends the bar.

`--list` opens the X display without mapping the dock. A short click is held for a few frames so the 16 ms loop still sees it.

## XWayland

Tried with headless Weston 13 and its XWayland (`DISPLAY` set):

- The bar starts and draws. `--shot` writes the liquid, Start, and the clock.
- Weston's XWM does not publish `_NET_CLIENT_LIST` or `_NET_WORKAREA`. The host then walks the X window tree, so `--list` still finds XWayland clients such as xterm.
- After mapping, the dock is moved to the bottom edge. Weston still reports frame extents and does not apply `_NET_WM_STATE_ABOVE` or a work area, so struts and "always above" are weaker than on xfwm4.
- Native Wayland layer-shell (`zwlr_layer_shell_v1`) is not implemented. XWayland is the path for now.

## What still does not work

1. Launching: `bb_launch` currently `execlp`s the path. Desktop files and `gtk-launch` are not wired yet.
2. Transparency: the X11 present path writes opaque pixels. The 240 px dock is a black band above the liquid. A compositor with a 32-bit visual would look better; that is untried.
3. Tray / StatusNotifier, system stats, and replacing a desktop panel are not in this first Linux bar.
4. GNOME and KDE were not in this run. xfwm4 was the EWMH window manager that was tried.

## Gaps shared with macOS

Windows 11 still has the full bar: tray icons, taskbar replacement, Alt+Tab, clipboard, Start search, quick settings, and the Direct3D shader. macOS and Linux share a smaller bar that reuses the liquid simulation (`goo.blood`, `fluid.blood`, `waves.blood`) and draws it in software.
