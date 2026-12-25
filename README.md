# Blood Bar

A taskbar for Windows 11 made of liquid blood, written in [Blood](https://github.com/anomalyco/blood). It can stand beside the Windows
taskbar or take its place. The only other language in here is the shader, `win/blood.hlsl`.

**State: 0.1, early.** It has run on one computer so far. [FEATURES.md](FEATURES.md) lists what is finished, what is partly there and what is missing.

## What it does

- Islands for disks, memory, processor, apps, music, Claude limits and the clock. A click opens the details.
- Live window previews, pinning, and dragging apps into another order.
- Start with a grid of programs, search, sums (`15% of 80`), timers (`timer 10`) and web searches, which open in your browser.
- The clock opens a timer, your notifications and a calendar.
- Volume for every app, the icons of the notification area, a bar on every screen, hiding by itself, and Alt+Tab with live windows.

Reading notifications, the Windows key, Alt+Tab and hiding are off until you switch them on.

## Your taskbar comes back

What the Windows taskbar was like is written down before it is hidden, and a second small process brings it back when the bar ends or
crashes. By hand: `bloodbar --restore`.

## Local only

The bar never goes online: it has no updater and no account, and links no network library.

## Size and use

Measured on 26 December 2026 with two bars (3440x1440 and 1920x1080) on a 12-thread PC in normal use, five rounds of 20 seconds:

| | Main bar | Second screen | Guard |
|---|---|---|---|
| Processor, share of one core | 0.55 to 0.86% | 0.39 to 0.78% | 0% |
| Memory of its own | 75.7 MB | 74.0 MB | 6.2 MB |

The program is one file of 1.06 MB. While the blood moves it uses more: these numbers are for a bar nobody touches.

## Build

Blood 0.0.22, LLVM and the Visual Studio 2022 build tools. `b.ps1` holds the folders of the author's PC; change them to yours.

```
powershell -ExecutionPolicy Bypass -File b.ps1 check
powershell -ExecutionPolicy Bypass -File b.ps1 build --release -o bloodbar.exe
```

`bloodbar --try` starts it beside the normal taskbar. `bloodbar --quit` ends it.

## Thanks and licence

The idea, the list of features and the layout of several panels come from [Smooth](https://github.com/fursonek/smooth) by fursonek, which is
under the GPL 3.0. So is this: see [LICENSE](LICENSE). An independent project, not connected with Smooth or Microsoft.
