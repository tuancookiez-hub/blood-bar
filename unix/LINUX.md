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

## What should work

- The liquid bar draws, sticks to the pointer, and shows Start, open windows, and the clock.
- `--list` prints `_NET_CLIENT_LIST` windows.
- Clicking an icon sends `_NET_ACTIVE_WINDOW`.
- Clicking Start lists those windows. Clicking the clock shows the date.
- Right-click or `q` ends the bar.

## What still needs a real Linux run

This backend was type-checked on macOS. The C file could not be compiled here: the Mac has no `X11/Xlib.h`. Please check:

1. The window appears above other windows and the strut is honoured.
2. Pointer coordinates match the drawn islands (X11 origin is top-left of the window).
3. Window names from `XFetchName` / `XGetClassHint` are readable.
4. Activating a window works under the desktop's window manager (GNOME, KDE, a tiling WM).
5. Launching: `bb_launch` currently `execlp`s the path. Desktop files and `gtk-launch` are not wired yet.
6. Native Wayland layer-shell (`zwlr_layer_shell_v1`) is not implemented. XWayland is the path for now.
7. Transparency: the X11 present path writes opaque pixels. A compositor with a 32-bit visual would look better; that is untried.
8. Tray / StatusNotifier, system stats, and replacing a desktop panel are not in this first Linux bar.

## Gaps shared with macOS

Windows 11 still has the full bar: tray icons, taskbar replacement, Alt+Tab, clipboard, Start search, quick settings, and the Direct3D shader. macOS and Linux share a smaller bar that reuses the liquid simulation (`goo.blood`, `fluid.blood`, `waves.blood`) and draws it in software.
