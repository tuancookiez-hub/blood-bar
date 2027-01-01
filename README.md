<h1 align="center">
<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/assets/banner.png">
  <img src="docs/assets/banner.webp" width="100%" alt="Blood Bar. A drop falls onto black glass, spreads into a pool, and the name stands up out of it in wet red letters.">
</picture>
</h1>

<p align="center">
  <img src="https://img.shields.io/badge/platforms-Windows%20%7C%20macOS%20%7C%20Linux-8B1A1A" alt="Platforms: Windows, macOS and Linux">
  <img src="https://img.shields.io/github/license/tuancookiez-hub/blood-bar?color=8B1A1A" alt="License: GPL-3.0">
  <img src="https://img.shields.io/badge/written%20in-Blood-8B1A1A" alt="Written in Blood">
  <img src="https://img.shields.io/github/v/release/tuancookiez-hub/blood-bar?color=8B1A1A" alt="Latest release">
  <img src="https://img.shields.io/github/last-commit/tuancookiez-hub/blood-bar?color=8B1A1A" alt="Last commit">
  <a href="https://github.com/tuancookiez-hub/blood-bar/actions/workflows/ci.yml"><img src="https://github.com/tuancookiez-hub/blood-bar/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
</p>

## Download

- **Windows:** [BloodBar-windows-x64.zip](https://github.com/tuancookiez-hub/blood-bar/releases/latest/download/BloodBar-windows-x64.zip). Unzip it and run `bloodbar.exe`. `bloodbar.exe --install` copies it to your programs.
- **macOS:** [BloodBar-macos.dmg](https://github.com/tuancookiez-hub/blood-bar/releases/latest/download/BloodBar-macos.dmg). Drag `BloodBar.app` to Applications. The first time, right-click the app and choose **Open**, because the build is ad-hoc signed.
- **Linux:** [BloodBar-linux-x86_64.AppImage](https://github.com/tuancookiez-hub/blood-bar/releases/latest/download/BloodBar-linux-x86_64.AppImage) or [BloodBar-linux-amd64.deb](https://github.com/tuancookiez-hub/blood-bar/releases/latest/download/BloodBar-linux-amd64.deb). `chmod +x` the AppImage and run it, or install the `.deb` with `sudo apt install ./BloodBar-linux-amd64.deb`.

**Blood Bar is a taskbar made of liquid blood.** On Windows 11 it sticks to your pointer, stretches, and snaps back. It opens up when a message comes, and melts shut again.
Use it beside the Windows taskbar, or in its place. macOS and Linux have a dock-style bar with the same liquid, open apps, Start, and the clock.
Not a fan of blood? On Windows, make it ink, mercury, honey, lava, water or clear glass.

One file of 3.3 MB. Free, open source, and it only goes online if you switch on the weather or the lyrics.

[Download](#download) · [Get it](#get-it) · [What it does](#what-it-does) · [Make it yours](#make-it-yours) · [Your taskbar comes back](#your-taskbar-comes-back) · [Local only](#local-only) · [Numbers](#numbers) · [Build it](#build-it) · [Not done yet](#not-done-yet) · [Credits](#credits)

<img src="docs/assets/stretch.webp" width="100%" alt="The pointer pulls a strand of blood out of the bar until it snaps back.">

<h2 id="get-it"><img src="docs/assets/get.webp" width="100%" alt="Get it"></h2>

**[Download bloodbar.exe](https://github.com/tuancookiez-hub/blood-bar/releases/latest/download/bloodbar.exe)**, then try it first. In a terminal, where you saved it:

```
.\bloodbar.exe --try        beside the Windows taskbar, no keys taken
.\bloodbar.exe              the real thing: an onboarding asks what it may take over
.\bloodbar.exe --install    copies it to your programs, with an entry in Start
.\bloodbar.exe --quit       ends it
```

A double-click works too. No administrator is needed, and nothing is replaced until you switch it on.

**Windows may warn you** about an unknown publisher, because the file is not signed: *More info*, then *Run anyway*. To check that you have the right file, compare
`Get-FileHash .\bloodbar.exe` with the checksum on the [release page](https://github.com/tuancookiez-hub/blood-bar/releases/latest).

To remove it, use *Installed apps* in Windows, or `bloodbar --uninstall`.

<h2 id="what-it-does"><img src="docs/assets/does.webp" width="100%" alt="What it does"></h2>

| | |
|---|---|
| <img src="docs/assets/message.webp" width="100%" alt="A message parts the islands of the bar."><br>**Messages part the bar.** Blood fills the gap. To quiet an app, right-click its message in the clock's panel. | <img src="docs/assets/quick.webp" width="100%" alt="Quick settings, with a volume slider that fills with blood."><br>**Quick settings, filled with blood.** Volume, brightness, dark mode, power, Wi-Fi and Bluetooth. |
| <img src="docs/assets/start.webp" width="100%" alt="Start finds a program and works out 15% of 80."><br>**Start finds and counts.** What you use most comes first: programs, settings, files, `15% of 80`, `timer 10`. | <img src="docs/assets/clips.webp" width="100%" alt="The clipboard history, opened from Start and searched."><br>**A clipboard that remembers.** Search what you copied. Off until you want it. |

**Need a window somewhere else? Just pull it out.** Pull an icon up out of the bar, or a window out of its preview or Alt+Tab. Pick a layout at the top of the screen, then click
what goes in the part that is still empty.

<img src="docs/assets/pull.webp" width="100%" alt="A window is pulled out of its icon on a neck of blood, bursts free, and lands in a layout. The empty part offers the other windows.">

- **Icons tell you:** the count or dot a program puts on its taskbar icon, and an orange light when it wants attention.
- **Alt+Tab** with live windows. Type to filter, `Delete` closes.
- **All windows** at once, open until you are done sorting: `Win+Alt+Tab`. `Win+Tab` and its desktops stay with Windows.
- **Your day:** calendar, the weather if you want it, your own appointments and `.ics` files, reminders, to-dos and timers.
- **Music:** the song, its place in time, the volume of its player, and of every other program. If you like, a wave that moves with it, on the cover, as bars along the edge, or as the blood of the island itself.
- **Your PC:** disks, memory, processor, and the programs that use the most.
- **Limits of Claude and Codex,** or any others from a `limits.json` of your own.
- **Every screen,** each with only its own apps or all of them, at the top or the bottom, hiding by itself if you like. It steps aside for games and full-screen films.
- **Keyboard and screen readers:** `Win+B` puts the keyboard on the bar, once you let it take that key, and everything on it has a name.
- **Starts with Windows** if you like, and is there soon after you sign in.

The features, and which of them were tried: [FEATURES.md](FEATURES.md).

<h2 id="make-it-yours"><img src="docs/assets/yours.webp" width="100%" alt="Make it yours"></h2>

Ten languages: English, 简体中文, Español, Português, Deutsch, Français, 日本語, 한국어, Русский and Polski (begun by [@Velosand](https://github.com/Velosand)). Choose one on the first onboarding page or in **Settings → Appearance → Language / 语言**. English is the default. Most of them were not yet read by native speakers, and some smaller texts are still in English. Corrections are welcome: the words are in `src/settings/words.blood`.

The first start puts the bar together with you. Tick an island, and a tendril of blood runs down and forms it. Drag it into any order. To do it again, right-click the bar and choose **Onboarding**.

<img src="docs/assets/islands.webp" width="100%" alt="The onboarding: islands drain from the bar, come back one by one, and are dragged into order.">

| | |
|---|---|
| <img src="docs/assets/glass.webp" width="100%" alt="The bar turns from blood to clear glass over a sunset."><br>**Or clear glass,** over your own wallpaper. | <img src="docs/assets/picker.webp" width="100%" alt="The bar opens in its middle and shows the colour under the pointer."><br>**Any colour you like,** even one picked from your screen. |
| <img src="docs/assets/tiles.webp" width="100%" alt="The pencil opens a second panel, and tiles are dragged out and into order."><br>**Tap the pencil** and drag quick settings in, out, or into order. | **And the rest:** dark or light, four sizes, how round it is, the typeface, and how much it moves. |

<h2 id="your-taskbar-comes-back"><img src="docs/assets/back.webp" width="100%" alt="Your taskbar comes back"></h2>

- Hiding the taskbar, the Windows key, Alt+Tab and Win+Alt+Tab are **separate switches**, all off at first.
- When you hide the taskbar, you have **30 seconds** to change your mind.
- A second small process **brings it back** when Blood Bar ends or crashes.
- By hand: `bloodbar --restore`. It ends the bar and puts the taskbar back.

<h2 id="local-only"><img src="docs/assets/local.webp" width="100%" alt="Local only"></h2>

**Your things stay on your PC.** No account, no tracking, no updater. Two things can go online, and both are off until you switch them on. The weather: Windows' own `curl.exe` asks open-meteo.com while the calendar is open, with nothing but the name you search for or the rough place you chose. The lyrics: `curl.exe` sends the title and artist of what plays to lrclib.net. The program itself links no network library, and a build that did would not be released. Web searches open in your
own browser, and only when you click one.

Off until you switch them on: the weather, reading notifications, mail on the clock, login codes, clipboard history, recent files, Codex, screen time, the level of your microphone and `Win+V`.

**Mail on the clock is optional and has a limit.** It has no login, so it only shows the notifications that reach Windows. Gmail and QQ Mail send them only while their page is open in your browser, in the background is fine, and with desktop notifications switched on in the mail's own settings. With the page closed, new mail is not counted. Gmail with inbox tabs tells only of mail in Primary. Mail programs that send Windows notifications do not need a browser.
The microphone is never opened and nothing is recorded: the bar reads only how loud it is, as one number from Windows, and that moves only while another program uses it.
If you use Claude Code, the bar reads your limits from its file on this PC.
Start shows your name and picture, which Windows keeps on this PC.
Its search puts first what you use: it reads how often Windows saw you open each program, and notes what you open from Start in `used.txt`. *What you use comes first* in the settings
switches both off and empties the file.
While Start is open it reads the names of files in your user folder, and keeps them in memory only. That can be switched off.

Its own files are in `%LOCALAPPDATA%\BloodBar`: settings, lists, your `limits.json`, and the folders `calendars` and `icons`.

There is no updater, so new versions are on the [releases page](https://github.com/tuancookiez-hub/blood-bar/releases).

<h2 id="numbers"><img src="docs/assets/numbers.webp" width="100%" alt="Numbers"></h2>

| | |
|---|---|
| Program | one file, 2.8 MB, nothing beside it |
| Processor at rest | about 1% of one core |
| While a message slides in | 20 to 30% of one core, for a second or two |

**Early numbers from one PC,** a Ryzen 5 5600X with two screens, on 26 December 2026 with version 0.2. At rest means two runs of 200 seconds with nobody at the mouse or keyboard.

<h2 id="build-it"><img src="docs/assets/build.webp" width="100%" alt="Build it"></h2>

It is written in [Blood](https://blood-lang.org), all but the shader that draws the liquid, `src/liquid/blood.hlsl`. No browser inside, no game engine. The Windows build uses no C. The macOS and Linux hosts call Cocoa and X11 from a small C layer in `unix/native`.

### Windows

You need Windows 11, Blood 0.0.28, LLVM, the Visual Studio 2022 build tools and the Windows SDK. `b.ps1` uses Blood on `PATH` or under `%USERPROFILE%\.blood`, and finds Visual Studio and LLVM. The author's PC folders are kept as a fallback.

```powershell
git clone https://github.com/tuancookiez-hub/blood-bar
cd blood-bar
powershell -ExecutionPolicy Bypass -File b.ps1 test
powershell -ExecutionPolicy Bypass -File b.ps1 dist
.\dist\bloodbar.exe --try
```

### macOS

You need macOS 15 or later on Apple silicon, Blood 0.0.28, and the Xcode command-line tools.

```sh
git clone https://github.com/tuancookiez-hub/blood-bar
cd blood-bar/unix
export PATH="$HOME/.blood/bin:$PATH"
blood test --all-reaching
blood build --release -o ../dist/bloodbar
../dist/bloodbar --list
../dist/bloodbar
```

The bar sits above the Dock. Start lists installed apps and, when you type, Spotlight files and System Settings. Icons pin and launch. Hover shows a window preview. The clock opens the date, weather, mail, notifications and AI limits. Music reads Music or Spotify. Tray lists menu-bar apps, and the stats island shows processor and memory. Right-click opens settings, including hiding the Dock. `Cmd+Tab` is the window switcher when Accessibility is granted. `Cmd+Shift+V` opens the clipboard. `--shot FILE` draws a few frames and writes a PPM. `unix/macos/bundle.sh` builds `BloodBar.app` with the Bluetooth, Screen Recording and Apple Events usage strings.

Grant **Accessibility** for the switcher, **Screen Recording** for live previews, **Bluetooth** for device names, and allow Apple Events for Music, Spotify and Mail. The native calls are listed in [unix/NATIVE.md](unix/NATIVE.md).

### Linux

You need Blood 0.0.28, Clang, and development headers for X11, D-Bus, GdkPixbuf, Wayland, FreeType, and Fontconfig. See [unix/LINUX.md](unix/LINUX.md) for X11, Sway, and labwc.

```sh
sudo apt install libx11-dev libxcomposite-dev libxfixes-dev libdbus-1-dev libgdk-pixbuf-2.0-dev librsvg2-common libwayland-dev libegl-dev libgl-dev libfreetype-dev libfontconfig1-dev
cd blood-bar/unix
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --all-reaching
blood build --release -o ../dist/bloodbar
../dist/bloodbar --list
../dist/bloodbar
```

On Sway, labwc, and other compositors with `zwlr_layer_shell_v1`, the bar uses a layer surface. GNOME has no layer-shell, so that session uses XWayland when `DISPLAY` is set.

### What each system has

| | Windows | macOS | Linux |
|---|---|---|---|
| Liquid bar, pointer stick and pull | yes | yes | yes |
| Open apps and windows | yes | yes | yes, EWMH client list |
| Switch or launch an app | yes | yes | yes, `.desktop` Exec |
| Clock and date | yes | yes | yes |
| Start / app list | yes, with search | apps, Spotlight files, and settings | installed apps, file search, theme icons |
| Tray / menu bar | Windows tray icons | own status item, accessory apps listed | StatusNotifier and XEmbed |
| Replace the system bar | yes, with a guard | setting hides the Dock and restores it on quit | X11 dock and strut, or layer-shell exclusive zone |
| Pins | yes | yes, kept in Application Support | yes, kept under the host home folder |
| Live window previews | yes | yes, Screen Recording or `screencapture -l` | XComposite thumbnails on X11 |
| Window switcher | Alt+Tab | Cmd+Tab, needs Accessibility | Alt+Tab with XGrabKey |
| Clipboard history | yes | text history and paste | text history and paste |
| Quick settings | volume, brightness, Wi-Fi, Bluetooth, dark | volume, brightness, Wi-Fi, Bluetooth, dark mode | PulseAudio, backlight, NetworkManager, BlueZ |
| System stats | yes | processor, memory, disk, battery | processor, memory, disk, battery, network |
| Music | Windows media session | Music and Spotify, play/pause/next/prev | MPRIS when a player is on the bus |
| Weather | Open-Meteo, off until wanted | Open-Meteo via curl, off until wanted | Open-Meteo via curl |
| Mail and notifications | Windows notification list | Mail unread count; notification store if readable | no session-wide store |
| AI limits | Claude `~/.claude.json`, Codex, `limits.json` | Claude `~/.claude.json` | Claude `~/.claude.json` |
| Direct3D liquid shader | yes | Metal port of the same shader | OpenGL port of the same GLSL, software fallback |

| Where | What |
|---|---|
| `src/bar` | the bar itself: `main` runs it, then apps, badges, previews, tray and keyboard walk |
| `src/liquid` | how the blood moves and looks, and its shader |
| `src/panels` | what opens above the bar: menus, quick settings, messages, clipboard, limits |
| `src/start` | Start, search and its answers |
| `src/day` | calendar, weather, appointments, to-dos and timers |
| `src/sound` | volume and music |
| `src/arrange` | Alt+Tab, layouts, and windows pulled out of the bar |
| `src/settings` | settings, colours and the onboarding |
| `src/system` | windows and files, the keys, the guard of the taskbar, installing and starting |
| `unix` | the macOS and Linux bar: shared liquid copies, Cocoa and X11 hosts |
| `tests` | `b.ps1 test` runs them |
| `tools` | trials with real clicks, for throwaway computers only |

<h2 id="not-done-yet"><img src="docs/assets/not-yet.webp" width="100%" alt="Not done yet"></h2>

**State: 0.3, early.** Expect rough edges.

- It is in daily use on one PC. Installing, trying, replacing the taskbar, crashing and removing it were also tried on two clean virtual machines: Windows 11 on ARM and
  Windows Server 2025.
- Wi-Fi, Bluetooth and battery are built, but untried.
- It is not signed.

Something broke? [Tell me](https://github.com/tuancookiez-hub/blood-bar/issues), with your version of Windows and how many screens you have.

<h2 id="credits"><img src="docs/assets/credits.webp" width="100%" alt="Credits"></h2>

The idea, the list of features and the layout of several panels come from [Smooth](https://github.com/fursonek/smooth) by fursonek, which is under the GPL 3.0, and so is
this. How programs send their tray icons was learned from Smooth and from [ManagedShell](https://github.com/cairoshell/ManagedShell) (Apache 2.0).
The album's colour in the pulled strand and the wave along the edge come from [yaoiyiXu](https://github.com/yaoiyiXu).
An independent project, not connected with any of them, with Microsoft or with the Blood team.

## Contributing

Bug reports, ideas and pull requests are welcome: [CONTRIBUTING.md](CONTRIBUTING.md) says how to build it and what to look out for. Found a security hole? Please tell it
[in private](SECURITY.md).

## Licence

Copyright (C) 2026 [tuancookiez-hub](https://github.com/tuancookiez-hub). Blood Bar is open source under the [GPL 3.0](LICENSE): use it, change it and sell it. If you hand out a changed version, it has to be under the GPL
too, with its source.

**Say where it comes from.** The licence asks you to keep the copyright notice in every copy, also when you take only a larger part of the code. A link to
[Blood Bar](https://github.com/tuancookiez-hub/blood-bar) where your users can see it is not required, but very welcome.

## Support

<a href="https://ko-fi.com/tuandev"><img src="https://raw.githubusercontent.com/tuancookiez-hub/.github/main/assets/kofi.png" width="640" alt="Buy me a coffee: scan the code or click to open ko-fi.com/tuandev"></a>
