# Blood bar: feature checklist against Smooth

Checked against Smooth 0.4.0, commit bb7839b: its README, changelog, settings, list of actions, menus and panel texts.

**Mockup**: shown = visible with sample behaviour, partly = some of it, no = not drawn yet. Done: x = tried and works in the Blood version, ~ = built, but not all of it tried yet.

**Stages**: 1 = beside the normal taskbar, 2 = replaces the taskbar safely, 3 = Start, keys, music and quick settings, 4 = extras. "left out" = not planned for now.

## Rule: local only

The app never connects to the internet. No updater, weather, GitHub, online calendars or web addresses as sources, and no tracking.
- Data comes from Windows and from files on this PC, and stays on this PC.
- Web searches and links are only handed to the default browser, when the user clicks one.
- Each release is checked: the program must not contain Windows' internet libraries (winhttp, wininet, ws2_32), and must show no connections while running.

Reading notifications, clipboard history and login codes start switched off (Smooth has them on).

Total: 111 feature lines, 105 planned and 6 left out.

## Look and layout, decided

- One row in the middle of the screen, islands close together like Smooth. Nothing at the screen's edges.
- Blood, not slime: it wells up and beads, clings a little and breaks into a drop that falls back, leaves a wet film that drains,
  passes a click on as a double heartbeat, and clots dark when left alone. Hardly any bounce.
- Pulled blood is part of the bar: its own edge stretches, the bar sinks beside it, it breaks, and the hollow fills. Never drops from behind.
- Clear space above the icons (bar 48 high, icons 24). Order: disk, memory, processor, apps, music with Spotifast in it, Claude, clock.
- The tray and the speaker are an island of their own, after the processor. The clock has a wide panel with the month beside the rest.

## Bar and layout

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Separate blobs: PC stats, apps, music, Claude, system and clock | shown | 1 |
| [x] | Bottom or top of the screen | no | 2 |
| [x] | Shown on every screen, or only one | no | 2 |
| [~] | Never hide / hide when a window is in the way / always hide; edge touch brings it back | no | 2 |
| [x] | Keep space so maximised windows stop above the bar | no | 2 |
| [~] | Drag blobs to reorder them, switch each one on or off | no | 4 |
| [x] | Four sizes | no | 4 |
| [x] | Icons grow under the pointer, name shown on hover (each can be switched off) | partly | 1 |
| [~] | Right-click the bar: settings, what is on the bar, Task Manager, restart Explorer, quit | no | 2 |
| [~] | Steps aside for full-screen games and videos, own list of games | no | 2 |

## Apps

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [x] | Pinned and open apps, taken from the taskbar's pins at first | shown | 1 |
| [x] | Click to open, switch or minimise; mark for open and active | shown | 1 |
| [~] | Icon hops until the app's window appears | no | 1 |
| [x] | App that wants attention flashes orange, until it is opened | no | 1 |
| [x] | The count or dot a program has on its taskbar icon, such as unread messages. Not Smooth's | no | 1 |
| [~] | Live window previews on hover, close from there | no | 2 |
| [~] | Drag a preview to move that window, also to another screen | no | 4 |
| [~] | Drag apps to reorder | no | 2 |
| [~] | Middle click opens a new window | no | 1 |
| [x] | Overflow for apps that do not fit | no | 2 |
| [~] | Right-click: open, new window, run as administrator, file location, all windows, pin, change or reset icon, hide, close, end task | no | 2 |
| [x] | Steam games recognised | no | 3 |

## System blobs

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Memory, with the apps using the most | partly | 1 |
| [~] | Processor, with the apps working hardest | partly | 1 |
| [~] | Disks, with free space and a clean-up link | partly | 1 |
| [~] | Network speed, up and down | no | 4 |
| [~] | Clock and date, automatic / 12h / 24h | shown | 1 |
| - | Weather beside the clock, with forecast panel (Open-Meteo) | no | left out: online |
| [~] | Screen time per app and per day | no | 4 |
| - | GitHub contributions | no | left out: online |
| [x] | Wallpaper changer | no | 4 |

## Music and live messages (Smooth's pill)

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Song, artist, cover, moving sound wave | shown | 3 |
| [~] | Play, pause, next, previous, position, several players | partly | 3 |
| [~] | Bar colour from the album cover, scrolling long titles | no | 4 |
| [~] | Volume shown in the bar when it changes, instead of the Windows bubble | no | 3 |
| [x] | Running timer, in its own island, with pause | no | 3 |
| [x] | Next calendar event | no | 4 |
| [~] | New notification | no | 3 |
| [~] | Microphone or camera in use | no | 3 |
| [~] | Login code with one-click copy | no | 4 |
| - | Screenshot waits there: drag it out, look closer, draw on it | no | left out |
| [~] | Greeting, and passing messages such as Copied | no | 4 |

## Home panel

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Timer, and focus mode that quiets alerts | no | 3 |
| [x] | To-do list | no | 4 |
| [~] | Notification list: open, dismiss, clear all | no | 3 |
| [~] | Month calendar | shown | 3 |
| [~] | Day agenda: add and delete own events | no | 4 |
| [~] | Calendars from .ics files on this PC (no web addresses) | no | 4 |
| [x] | Choose which parts the panel shows | no | 4 |

## Start and search

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Windows key opens it | no | 3 |
| [~] | Pinned apps and all apps | partly | 3 |
| [x] | Fuzzy app search | partly | 3 |
| [~] | Search files, recent files | no | 3 |
| [x] | Search Windows settings | no | 3 |
| [~] | Sums; typed web addresses and web searches open in the browser | no | 3 |
| [~] | Words: timer 10, yt, gh, wiki, maps, so, crates | no | 3 |
| [~] | Right-click: pin, administrator, file location, uninstall after a question | no | 3 |
| [~] | Lock, sleep, sign out, restart, shut down | no | 3 |
| [x] | Account settings link | no | 3 |

## Quick settings

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Wi-Fi: on/off, list, join with password, disconnect | partly | 3 |
| [~] | Bluetooth: on/off, paired devices | no | 3 |
| [~] | Sound: volume, output device, mute | partly | 3 |
| [~] | Volume for each app | no | 3 |
| [~] | Microphone state | partly | 3 |
| [~] | Brightness, external monitors too | no | 3 |
| [~] | Power mode, power plan; battery in the clock blob, hidden on a PC without one | partly | 3 |
| [~] | Colour picker, screenshot, night light, cast, accessibility tiles | no | 4 |
| [x] | Dark/light and do-not-disturb switches | no | 3 |
| [~] | Tray icons of other programs: click, double click, right-click, end task | no | 2 |

## Alt+Tab

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Live windows, as large as fits, with a gliding frame; pull one out to move it | no | 3 |
| [~] | Type to filter, number to jump, Delete to close | no | 3 |

## Clipboard (Win+V)

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Texts, links, colours, files, pictures; search and filter | no | 4 |
| [~] | Paste where you were typing, copy only, keep, delete, clear | no | 4 |
| [~] | Drag items into any program | no | 4 |
| [~] | Skips what password managers mark private | no | 4 |

## AI limits

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [x] | Claude limit in words on the bar | shown | 3 |
| [~] | Session and week, reset time, will it last at this pace | partly | 3 |
| [~] | Codex limits, several accounts | no | 4 |
| [~] | Own JSON file on this PC (no web addresses) | no | 4 |
| [~] | Warning when nearly used up, and when it is back | no | 4 |
| [~] | Choose left/used, which limit, rings/numbers/names, where each account shows | no | 4 |
| - | T3 Code agents: done, question, permission | no | left out |

## Look and settings

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Blood and Glass themes | shown | 1 |
| [x] | Dark and light | no | 4 |
| [~] | Live blur / wallpaper blur / solid, tint strength | no | 4 |
| [~] | Accent colour, typeface | no | 4 |
| [~] | Springy or calm, three speeds; follows Windows' no-animation setting | partly | 2 |
| [~] | Settings window: general, bar, look, AI limits, privacy | partly | 1 |
| [~] | First-run welcome | no | 4 |
| - | Polish language | no | left out |
| [~] | Start with Windows | partly | 2 |

## Keys and access

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Win+1 to 9, with Shift for a new window | no | 3 |
| [~] | Win+A, Win+B, Win+S | no | 3 |
| [x] | Each key can be handed back to Windows | no | 3 |
| [~] | Full keyboard control | partly | 2 |
| [~] | Names and values for screen readers | no | 2 |

## Safety and upkeep

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [x] | Taskbar state saved before hiding | no | 2 |
| [x] | Guard process brings the taskbar back after quit, crash or kill | no | 2 |
| [x] | Trial, restore and quit, as commands and in settings | partly | 1 |
| [~] | Recovers when Explorer restarts | no | 2 |
| [x] | Install and uninstall | no | 4 |
| - | Update check with checksum and roll-back | no | left out: online |

## Smaller choices

| Done | Feature | Mockup | Stage |
|---|---|---|---|
| [~] | Battery on the clock's island, told at 20% and 10% | no | 3 |
| [~] | Hide an app from the bar | no | 4 |
| [~] | Quiet one app's messages: right-click a message | no | 4 |
| [~] | How long messages stay, how long `focus` lasts | no | 4 |
| [~] | Search with Google, Bing or DuckDuckGo | no | 4 |
| [~] | Own pins in Start, all apps there or not | no | 4 |
| [~] | Own colour: as Windows, or picked from the screen | no | 4 |
| [~] | Slider for how solid the glass is | no | 4 |
| [~] | Switches: growing icons, previews, room for the bar, full screen, greeting by name | no | 4 |
| [~] | Which AI accounts stand on the bar | no | 4 |

## Not possible or left out

- Live blur of the windows behind the bar: Windows offers no public way for this kind of window. The wallpaper is blurred instead.
- Ctrl + right-click on a tray icon opens the bar's own menu for it, because a plain right-click belongs to the program.

## Limits Smooth has too

- Win+Tab and virtual desktops stay with Windows.
- Night light and cast only open the Windows page.
- While an administrator program is in front, Windows keeps the Windows key and Alt+Tab.
