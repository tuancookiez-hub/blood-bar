# Blood Bar

A taskbar for Windows 11 made of liquid blood, written in [Blood](https://github.com/anomalyco/blood). It can stand beside the Windows
taskbar or take its place. The only other language in here is the shader, `win/blood.hlsl`.

**State: 0.2, early.** It has run on one computer so far. [FEATURES.md](FEATURES.md) lists every feature and which of them were tried.

## What it does

**The bar**
- Islands for disks, memory, processor, apps, music, AI limits, the tray and the clock. Drag them into any order, or switch them off.
- The first start puts the bar together with you: tick an island, and a tendril of blood runs down and forms it. Right-click the bar and choose Onboarding to do it again.
- At the bottom or the top, on every screen, hiding by itself if you like. It steps aside for full-screen programs and for games you choose.
- Live previews of windows. Pull an icon up out of the bar, or a window out of its preview or Alt+Tab, and drop it on any screen. An outline shows where it will stand; Escape leaves it where it was.
- At a side it takes half of the screen, in a corner a quarter, at the top all of it. A strip of layouts at the top of the screen offers halves, thirds and quarters.
  The part that is still empty then shows your other windows: click the one that goes there.
- All windows as live pictures, open until you are done putting them in order: right-click the bar, All windows, or Win+Alt+Tab. Win+Tab and its desktops stay with Windows.
- The onboarding has a tab for each section and can be left at any time. It puts the bar together by dragging: the order of the islands, and which apps live on the apps or the music island.
- The pencil in the quick settings opens the tiles you do not use beside them: drag tiles in, out, or into order.
- Hiding the taskbar, the Windows key, Alt+Tab and Win+Alt+Tab are separate switches in the first setup and under Settings, Shortcuts. All are off until you want them.
- Right-click an app to pin it, end it, hide it or give it another icon. Ctrl + right-click does the same for tray icons.

**Start and search**
- A grid of programs with your own pins, and search through programs, Windows settings and your files by name.
- Sums (`15% of 80`), timers (`timer 10`), quiet time (`focus 25`), a colour picker (`colour`) and web searches, which open in your browser.

**Clock, messages and music**
- A calendar with your own appointments and `.ics` files, reminders, a to-do list and timers.
- Messages part the islands, and tendrils of blood fill the gap. Right-click a message to quiet its app.
- The song with its place in time, a list of players, and volume for every program.

**Tools**
- A running timer has its own island, with pause. The song and its buttons are at the top of the clock's panel.
- Quick settings as tiles and thick sliders: volume, microphone, brightness, dark mode, power, Wi-Fi and Bluetooth where the PC has them.
- Clipboard history, opened from Start, the quick settings or Win+V, for texts, and for pictures and files if you want.
- Limits of Claude and Codex, and of your own `limits.json`, as numbers or rings. Screen time per program and day.
- Alt+Tab with live windows, in the middle of the screen and there at once, without an animation. Win+B puts the keyboard on the bar, and screen readers get names for everything on it.

**Looks**
- Four colours of blood, one of your own, or glass over your blurred wallpaper. Dark and light, four sizes, other typefaces, three kinds of motion.

These are off until you switch them on: reading notifications, login codes, clipboard history, recent files, Codex, screen time, the Windows key, Win+V, the
volume keys, Alt+Tab and hiding. File names are read from your user folder while Start is open and kept in memory; that can be switched off.

## Your taskbar comes back

What the Windows taskbar was like is written down before it is hidden, and a second small process brings it back when the bar ends or
crashes. By hand: `bloodbar --restore`.

## Local only

The bar never goes online: it has no updater and no account, and links no network library.

## Size and use

One file of 2 MB that needs nothing besides Windows. At rest the main bar takes about 1% of one core: 1.0 and 1.3% on average in two runs of 200 seconds, counted
in processor cycles on 26 December 2026 with nobody at the mouse or keyboard (12 threads, two screens, two bars). While the blood moves it uses more: a message that slides in
takes 20 to 30% of one core for a second or two.

## Build

There is no download yet. You need Windows 11, Blood 0.0.24, LLVM 21 and the Visual Studio 2022 build tools. `b.ps1` holds the folders of the author's PC;
change them to yours.

```
powershell -ExecutionPolicy Bypass -File b.ps1 dist
dist\bloodbar.exe
```

It is not signed, so Windows may warn about an unknown publisher when the file comes from somewhere else.

The welcome offers to put it with your programs, and so does `bloodbar --install`: with an entry in Start and in Installed apps, where you can remove it again.
No administrator is needed. `bloodbar --try` starts it beside the normal taskbar, and `bloodbar --quit` ends it.

## Thanks and licence

The idea, the list of features and the layout of several panels come from [Smooth](https://github.com/fursonek/smooth) by fursonek, which is
under the GPL 3.0. So is this: see [LICENSE](LICENSE). An independent project, not connected with Smooth or Microsoft.

## Support

<a href="https://ko-fi.com/tuandev"><img src="https://raw.githubusercontent.com/tuancookiez-hub/.github/main/assets/kofi.png" width="640" alt="Buy me a coffee: scan the code or click to open ko-fi.com/tuandev"></a>
