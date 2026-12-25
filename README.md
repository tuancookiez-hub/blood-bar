# Blood Bar

A taskbar for Windows 11 made of liquid blood, written in [Blood](https://github.com/anomalyco/blood). It can stand beside the Windows
taskbar or take its place. The only other language in here is the shader, `win/blood.hlsl`.

**State: 0.1, early.** It has run on one computer so far. [FEATURES.md](FEATURES.md) lists what is finished, what is partly there and what is missing.

## What it does

- Islands for disks, memory, processor, apps, music, Claude limits and the clock. A click opens the details.
- Live window previews, pinning, and dragging apps into another order.
- Start with a grid of programs, search, your own files by name, sums (`15% of 80`), timers (`timer 10`, `timer 1h 30`) and web searches, which open in your browser.
- Messages: the islands part, tendrils of blood reach out of them and fill the gap. A click goes to the program that sent it.
- The clock opens a timer, your notifications, a to-do list with reminders and a calendar.
- Appointments from `.ics` files in `%LOCALAPPDATA%\BloodBar\calendars`, the next one beside the date. Simple repeats are understood; times that
  name a time zone are taken as local.
- A right click in Start pins a program to the bar, runs it as administrator or shows its file.
- At the bottom of the screen or at the top, where the blood falls instead.
- Win+B puts the keyboard on the bar: arrows, Enter and Escape reach everything, and screen readers get names for it.
- Pull a preview off the bar to move its window, or a copied text out of the clipboard list into another program.
- Wi-Fi in quick settings on a PC that has it.
- Four colours of blood, dark and light, and music in the colour of its album.
- Limits of Claude, of Codex if you want, and of your own `limits.json`.
- Screen time per program, a wallpaper picker, and Steam games in Start.
- Quick settings: volume, brightness, Bluetooth, dark mode, do not disturb and power plan.
- Clipboard history for texts, in memory only. What password managers mark as private is skipped.
- Volume for every app, the icons of the notification area, a bar on every screen, hiding by itself, and Alt+Tab with live windows.

Reading notifications, login codes, Codex, screen time, clipboard history, the Windows key, Win+V, the volume keys, Alt+Tab and hiding are off until you switch them on.
File names are read from your user folder while Start is open and kept in memory; that can be switched off.

## Your taskbar comes back

What the Windows taskbar was like is written down before it is hidden, and a second small process brings it back when the bar ends or
crashes. By hand: `bloodbar --restore`.

## Local only

The bar never goes online: it has no updater and no account, and links no network library.

## Size and use

Measured on 26 December 2026 with two bars (3440x1440 and 1920x1080) on a 12-thread PC, with reading notifications on:

| | Main bar | Second screen | Guard |
|---|---|---|---|
| Processor, share of one core | 0.26 to 1.04% | 0.31% | 0% |
| Memory of its own | 77.5 MB | 71.3 MB | 6.2 MB |

Main bar: five rounds of 12 seconds. The other two: one round of 20 seconds. The program is one file of 1.4 MB. While the blood moves it
uses more: these numbers are for a bar nobody touches.

## Build

Blood 0.0.22, LLVM and the Visual Studio 2022 build tools. `b.ps1` holds the folders of the author's PC; change them to yours.

```
powershell -ExecutionPolicy Bypass -File b.ps1 check
powershell -ExecutionPolicy Bypass -File b.ps1 build --release -o bloodbar.exe
```

`bloodbar --install` copies it to your own programs, with an entry in Start and in Installed apps, and `--uninstall` undoes that. No
administrator is needed.

`bloodbar --try` starts it beside the normal taskbar. `bloodbar --quit` ends it.

## Thanks and licence

The idea, the list of features and the layout of several panels come from [Smooth](https://github.com/fursonek/smooth) by fursonek, which is
under the GPL 3.0. So is this: see [LICENSE](LICENSE). An independent project, not connected with Smooth or Microsoft.
