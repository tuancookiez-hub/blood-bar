# Blood bar: feature checklist against Smooth

Checked against Smooth 0.4.0, commit bb7839b: its README, changelog, settings, list of actions, menus and panel texts.

x = tried and works, ~ = built, but not all of it tried, ! = built and never tried, because the author's PC has no such part. "left out" = not planned for now.

## Rule: local only

The app connects to the internet for two things, the weather and the lyrics, which are off until the user switches them on. With the weather on, Windows' own `curl.exe` asks open-meteo.com, only while the calendar is open, with nothing but the name you search for or the rough place you chose. No updater, GitHub, online calendars or web addresses as sources, and no tracking. The lyrics of a song are off until you switch them on as well: then `curl.exe` sends the title and artist of what plays to lrclib.net.
- Data comes from Windows and from files on this PC, and stays on this PC.
- Web searches and links are only handed to the default browser, when the user clicks one.
- Each release is checked: the program must not contain Windows' internet libraries (winhttp, wininet, ws2_32, urlmon). The build stops if it does.

Reading notifications, clipboard history and login codes start switched off (Smooth has them on). Claude's limits are read from Claude Code's own file on this PC, when there is one.

Total: 131 feature lines, 126 planned and 5 left out. Of the 126, 36 are tried, 87 are built but not fully tried, and 3 are untried.

## Look and layout, decided

- One row in the middle of the screen, islands close together like Smooth. Nothing at the screen's edges.
- Blood, not slime: it wells up and beads, clings a little and breaks into a drop that falls back, leaves a wet film that drains,
  passes a click on as a double heartbeat, and clots dark when left alone. Hardly any bounce.
- Pulled blood is part of the bar: its own edge stretches, the bar sinks beside it, it breaks, and the hollow fills. Never drops from behind.
- Clear space above the icons (bar 48 high, icons 24). Order: disk, memory, processor, apps, music with Spotifast in it, Claude, clock.
- The tray and the speaker are an island of their own, after the processor. The clock has a wide panel with the month beside the rest.

## Bar and layout

| Done | Feature |
|---|---|
| [~] | Separate blobs: PC stats, apps, music, Claude, system and clock |
| [x] | Bottom or top of the screen |
| [x] | Shown on every screen, or only one |
| [~] | Each screen shows only its own apps, or every bar shows them all |
| [~] | Never hide / hide when a window is in the way / always hide; edge touch brings it back |
| [x] | Keep space so maximised windows stop above the bar |
| [~] | Drag blobs to reorder them, switch each one on or off |
| [x] | Four sizes |
| [x] | Icons grow under the pointer, name shown on hover (each can be switched off) |
| [~] | Right-click the bar: settings, all windows, onboarding, Task Manager, restart Explorer, quit |
| [~] | Steps aside for full-screen games and videos, own list of games |

## Apps

| Done | Feature |
|---|---|
| [x] | Pinned and open apps, taken from the taskbar's pins at first |
| [x] | Click to open, switch or minimise; mark for open and active |
| [~] | Icon hops until the app's window appears |
| [x] | App that wants attention flashes orange, until it is opened |
| [x] | The count or dot a program has on its taskbar icon, such as unread messages. Not Smooth's |
| [~] | Live window previews on hover, close from there |
| [~] | Drag a preview to move that window, also to another screen |
| [~] | Pull a window out of its icon, and drop it on an edge, a corner or a layout at the top of the screen |
| [~] | Fill what is left of the screen with the other windows |
| [x] | A plate behind the icon of the front app, stacked when it has several windows. Not Smooth's |
| [~] | Drag apps to reorder |
| [~] | Middle click opens a new window |
| [x] | Overflow for apps that do not fit: the wheel turns them sideways, the dots list them, with close and their menus; the app in front comes into sight by itself |
| [~] | Right-click: open, new window, run as administrator, file location, pin, change or reset icon, hide, hide the bar while it is in front, close, end task |
| [x] | Steam games recognised |

## System blobs

| Done | Feature |
|---|---|
| [~] | Memory, with the apps using the most |
| [~] | Processor, with the apps working hardest |
| [~] | Disks, with free space and a clean-up link |
| [~] | Network speed, up and down |
| [~] | Clock and date, automatic / 12h / 24h |
| [~] | Weather with forecast (Open-Meteo): under the month in the calendar, off at first; not beside the clock |
| [~] | Screen time per app and per day |
| - | GitHub contributions (left out: online) |
| [x] | Wallpaper changer |

## Music and live messages (Smooth's pill)

| Done | Feature |
|---|---|
| [~] | Song, artist, cover, moving sound wave on the cover, as bars along the edge, or as blood that rises with the beat |
| [x] | Your microphone beside the speaker while a program uses it, and that island moves with your voice, off at first |
| [~] | Play, pause, next, previous, position, several players |
| [~] | Bar colour from the album cover, scrolling long titles |
| [~] | Volume shown in the bar when it changes, instead of the Windows bubble |
| [x] | Running timer, in its own island, with pause |
| [x] | Next calendar event |
| [~] | New notification |
| [~] | Microphone or camera in use |
| [~] | Login code with one-click copy |
| - | Screenshot waits there: drag it out, look closer, draw on it (left out) |
| [~] | Greeting, and passing messages such as Copied |

## Home panel

| Done | Feature |
|---|---|
| [~] | Timer, and focus mode that quiets alerts |
| [x] | To-do list |
| [~] | Notification list: open, dismiss, clear all |
| [~] | Mail on the clock: the notifications of Gmail, QQ Mail, Outlook and mail apps in an inbox of their own, off until switched on. Gmail and QQ Mail only while their page is open in the browser |
| [~] | Month calendar |
| [~] | Day agenda: add and delete own events |
| [~] | Calendars from .ics files on this PC (no web addresses) |
| [x] | Choose which parts the panel shows |

## Start and search

| Done | Feature |
|---|---|
| [~] | Windows key opens it |
| [~] | Pinned apps and all apps |
| [x] | Fuzzy app search, also by the name of the file (`cmd`) and with one letter wrong |
| [~] | What you use comes first: by how often and how lately, and by what you chose for the same letters; can be switched off |
| [~] | The best match large, the others by kind, with tabs for apps, files, settings and web |
| [~] | At the right what can be done with the chosen one: open, as administrator, show its file, pin, uninstall |
| [~] | Search files, recent files |
| [x] | Search Windows settings and its old tools, also by other words ("dark mode") |
| [~] | Sums; typed web addresses and web searches open in the browser |
| [~] | Words: timer (offers a few lengths), timer 10, 5 min, focus 25, colour, yt, gh, wiki, maps, so, crates |
| [~] | Right-click: pin, administrator, file location, uninstall after a question |
| [x] | A power button with a menu, as in Windows: lock, sleep, sign out, restart, shut down |
| [x] | Your picture and name with a menu, as in Windows: account settings, switch user, sign out |
| [x] | Account settings link |

## Quick settings

| Done | Feature |
|---|---|
| [~] | The speaker opens a mixer: every app with its own volume, mute and what it plays just now, and the output |
| [~] | Each sign beside the clock opens its own panel: network, volume, quick settings; with a name when pointed at |
| [~] | The network beside the speaker: cable, Wi-Fi with its strength, mobile data, no internet; can be switched off |
| [!] | Wi-Fi: on/off, list, join with password, disconnect |
| [!] | Bluetooth: on/off, paired devices |
| [~] | Sound: volume, output device, mute |
| [~] | Volume for each app |
| [x] | Volume of the player in the panel of the song, by dragging, with the wheel, or muted with a press on its sign |
| [~] | Microphone state |
| [~] | Brightness, external monitors too |
| [~] | Power mode and power plan |
| [~] | Tiles for the colour picker, clipboard, wallpaper, night light, cast, accessibility, settings and lock; choose and order them |
| [x] | Dark/light and do-not-disturb switches |
| [~] | Tray icons of other programs: click, double click, right-click, end task |

## Alt+Tab

| Done | Feature |
|---|---|
| [~] | Live windows, as large as fits; pull one out to move it |
| [~] | Type to filter, number to jump, Delete to close |
| [~] | All windows, a list that stays open: Win+Alt+Tab |

## Clipboard (Win+V)

| Done | Feature |
|---|---|
| [~] | Texts, links, code, colours, files, pictures; search, and tabs for the pinned ones, links, code and pictures |
| [~] | A view of the chosen one: its beginning or its picture, what it is, how long, and when it was copied |
| [~] | Paste where you were typing, copy only (with a button on each entry), keep, delete, clear |
| [~] | Choose how many are remembered (5, 10, 20 or 60), and whether pictures are, in the panel itself; on every screen |
| [~] | Drag items into any program |
| [~] | Skips what password managers mark private |

## AI limits

| Done | Feature |
|---|---|
| [x] | Claude limit in words on the bar |
| [~] | Session and week, reset time, will it last at this pace |
| [~] | Codex limits; more accounts through your own `limits.json` |
| [~] | Grok limit, from the log that the Grok CLI writes on the PC at every prompt; off at first |
| [~] | Own JSON file on this PC (no web addresses) |
| [~] | Warning when nearly used up, and when it is back |
| [~] | Choose left/used, which limit, rings/numbers/names, where each account shows |
| - | T3 Code agents: done, question, permission (left out) |

## Look and settings

| Done | Feature |
|---|---|
| [~] | Ten languages (English, Chinese, Spanish, Portuguese, German, French, Japanese, Korean, Russian, Polish) for onboarding, settings, taskbar menus, quick settings, system and usage panels, Start search, clipboard history, weather and timers |
| [~] | Seven themes: blood, ink, mercury, honey, lava, water and glass. Each liquid has a behaviour of its own: waves on water, a crust on lava, beads of mercury, threads of honey, wisps of ink |
| [~] | Glass in five tints |
| [~] | Graphics card: how busy it is, its memory and the apps that use it most; off at first |
| [~] | Stopwatch with laps, beside the clock |
| [~] | Lyrics of the song from lrclib.net, off at first |
| [~] | Files dropped on an app of the bar open with it; not with apps from the Store |
| [x] | Dark and light |
| [~] | Blurred wallpaper behind the glass, on or off |
| [~] | Accent colour, typeface, how round it is |
| [~] | Springy or calm, three speeds; follows Windows' no-animation setting |
| [~] | Settings window with 12 pages: general, appearance, bar, Start and search, notifications, shortcuts, AI limits, privacy, clock, motion and type, more, about |
| [~] | Onboarding: shortcuts, colours, islands, apps |
| - | Polish language (left out) |
| [x] | Start with Windows, by a task of its own |

## Keys and access

| Done | Feature |
|---|---|
| [~] | Win+1 to 9, with Shift for a new window |
| [~] | Win+A, Win+B, Win+S |
| [x] | Each key can be handed back to Windows |
| [~] | Full keyboard control |
| [~] | Names and values for screen readers |

## Safety and upkeep

| Done | Feature |
|---|---|
| [x] | Taskbar state saved before hiding |
| [x] | Guard process brings the taskbar back after quit, crash or kill |
| [x] | Trial, restore and quit, as commands and in settings |
| [x] | Recovers when Explorer restarts |
| [x] | Settings and lists are swapped in whole, so a crash never leaves half a file |
| [x] | Only one bar runs, however often it is started |
| [x] | Install and uninstall |
| - | Update check with checksum and roll-back (left out: online) |

## Smaller choices

| Done | Feature |
|---|---|
| [!] | Battery on the clock's island, told at 20% and 10% |
| [~] | Hide an app from the bar |
| [~] | Quiet one app's messages: right-click a message in the clock's panel |
| [~] | How long messages stay, how long `focus` lasts |
| [~] | Search with Google, Bing or DuckDuckGo |
| [~] | Own pins in Start, all apps there or not |
| [~] | Own colour: as Windows, or picked from the screen |
| [~] | Slider for how solid the glass is |
| [~] | Switches: growing icons, previews, room for the bar, full screen, greeting by name |
| [~] | Which AI accounts and which of their limits stand on the bar, with icons and tooltips, changed in the panel itself |
| [~] | Microphone on the bar: how loud, muted, which one |

## Not possible or left out

- Live blur of the windows behind the bar: Windows offers no public way for this kind of window. The wallpaper is blurred instead.
- Ctrl + right-click on a tray icon opens the bar's own menu for it, because a plain right-click belongs to the program.

## Limits Smooth has too

- Win+Tab and virtual desktops stay with Windows.
- Night light and cast only open the Windows page.
- While an administrator program is in front, Windows keeps the Windows key and Alt+Tab.
